
#include <iostream>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <ctime>
#include <cerrno>
#include <csignal>
#include <pthread.h>
#include <semaphore.h>
#include <cstring>
#include <cstdlib>
#include <climits>

volatile sig_atomic_t stopFlag = 0;
volatile sig_atomic_t emergencyFlag = 0;

pthread_mutex_t bufferMutex = PTHREAD_MUTEX_INITIALIZER;

sem_t sampleAvailable;
sem_t bufferEmpty;

std::string sharedBuffer;
bool bufferReady = false;

std::string guiFifoPath;
int guiFd = -1;
int parentPipeFd = -1;

void handleSignal(int signal)
{
    if (signal == SIGUSR1)
        emergencyFlag = 1;
    else
        stopFlag = 1;
}

bool writeToParentPipe(const std::string& message)
{
    if (parentPipeFd == -1)
        return true;

    size_t offset = 0;

    while (offset < message.size())
    {
        ssize_t written = write(
            parentPipeFd,
            message.data() + offset,
            message.size() - offset
        );

        if (written > 0)
            offset += static_cast<size_t>(written);
        else if (written == -1 && errno == EINTR)
            continue;
        else
            return false;
    }

    return true;
}

bool waitSemaphore(sem_t* semaphore)
{
    while (sem_wait(semaphore) == -1)
    {
        if (errno == EINTR && !stopFlag)
            continue;

        return false;
    }

    return true;
}

void* samplingThread(void* arg)
{
    int sensorCount = 0;

    while (!stopFlag)
    {
        if (!waitSemaphore(&bufferEmpty))
            break;

        if (stopFlag)
            break;

        std::string type;
        std::string value;
        int id;

        if (emergencyFlag)
        {
            emergencyFlag = 0;
            id = 1;
            type = "TEMPERATURE";
            value = "62.0";
            std::cout << "[SensorWorker] Emergency temperature event generated.\n";
        }
        else switch (sensorCount % 3)
        {
            case 0:
                id = 1;
                type = "TEMPERATURE";
                value = "28.5";
                break;

            case 1:
                id = 2;
                type = "MOTION";
                value = "1";
                break;

            default:
                id = 3;
                type = "LIGHT";
                value = "450";
                break;
        }

        std::string message =
            std::to_string(id) + "," +
            type + "," +
            value + "," +
            std::to_string(time(nullptr));

        pthread_mutex_lock(&bufferMutex);

        sharedBuffer = message;
        bufferReady = true;

        pthread_mutex_unlock(&bufferMutex);

        sem_post(&sampleAvailable);

        sensorCount++;
        sleep(1);
    }

    return nullptr;
}

void* senderThread(void* arg)
{
    int fd = *static_cast<int*>(arg);

    while (true)
    {
        if (!waitSemaphore(&sampleAvailable))
            break;

        pthread_mutex_lock(&bufferMutex);

        if (!bufferReady && stopFlag)
        {
            pthread_mutex_unlock(&bufferMutex);
            break;
        }

        if (!bufferReady)
        {
            pthread_mutex_unlock(&bufferMutex);
            continue;
        }

        std::string message = sharedBuffer + "\n";
        bufferReady = false;

        pthread_mutex_unlock(&bufferMutex);

        ssize_t written = write(fd, message.c_str(), message.size());

        if (written == -1 || written != (ssize_t)message.size())
        {
            perror("Rule Engine FIFO write failed");
            stopFlag = 1;
            sem_post(&bufferEmpty);
            break;
        }

        std::cout << "Sent to Rule Engine: " << message;

        // Report the same sensor message to Sensor Parent through
        // the inherited unnamed-pipe write descriptor.
        if (parentPipeFd != -1 &&
            !writeToParentPipe(message))
        {
            perror("Unnamed pipe write failed");
            close(parentPipeFd);
            parentPipeFd = -1;
        }

        if (!guiFifoPath.empty())
        {
            if (guiFd == -1)
            {
                guiFd = open(
                    guiFifoPath.c_str(),
                    O_WRONLY | O_NONBLOCK
                );
            }

            if (guiFd != -1)
            {
                ssize_t guiWritten =
                    write(guiFd, message.c_str(), message.size());

                if (guiWritten == -1 ||
                    guiWritten != (ssize_t)message.size())
                {
                    close(guiFd);
                    guiFd = -1;
                }
            }
        }

        sem_post(&bufferEmpty);
    }

    return nullptr;
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cerr << "FIFO path missing!" << std::endl;
        return 1;
    }

    signal(SIGINT, handleSignal);
    signal(SIGTERM, handleSignal);
    signal(SIGUSR1, handleSignal);
    signal(SIGPIPE, SIG_IGN);

    std::string fifoPath = argv[1];

    if (argc >= 3)
    {
        guiFifoPath = argv[2];
    }

    if (argc >= 4)
    {
        char* end = nullptr;
        long parsed = std::strtol(argv[3], &end, 10);

        if (end != argv[3] && *end == '\0' &&
            parsed >= 0 && parsed <= INT_MAX)
        {
            parentPipeFd = static_cast<int>(parsed);
        }
        else
        {
            std::cerr << "Invalid parent pipe descriptor." << std::endl;
            return 1;
        }
    }

    int fd = open(fifoPath.c_str(), O_WRONLY);

    if (fd == -1)
    {
        perror("FIFO open failed");
        return 1;
    }

    if (sem_init(&sampleAvailable, 0, 0) == -1)
    {
        perror("sampleAvailable initialization failed");
        close(fd);
        return 1;
    }

    if (sem_init(&bufferEmpty, 0, 1) == -1)
    {
        perror("bufferEmpty initialization failed");
        sem_destroy(&sampleAvailable);
        close(fd);
        return 1;
    }

    pthread_attr_t attr;
    pthread_attr_init(&attr);

    size_t customStackSize = 2 * 1024 * 1024;

    int attrResult =
        pthread_attr_setstacksize(&attr, customStackSize);

    if (attrResult != 0)
    {
        std::cerr << "Custom stack size error: "
                  << strerror(attrResult) << std::endl;

        pthread_attr_destroy(&attr);
        sem_destroy(&sampleAvailable);
        sem_destroy(&bufferEmpty);
        close(fd);
        return 1;
    }

    pthread_t sampling;
    pthread_t sender;

    int result1 = pthread_create(
        &sampling, &attr, samplingThread, nullptr
    );

    int result2 = 0;

    if (result1 == 0)
    {
        result2 = pthread_create(
            &sender, nullptr, senderThread, &fd
        );
    }

    pthread_attr_destroy(&attr);

    if (result1 != 0 || result2 != 0)
    {
        std::cerr << "Thread creation failed!" << std::endl;
        stopFlag = 1;

        if (result1 == 0)
        {
            sem_post(&bufferEmpty);
            pthread_join(sampling, nullptr);
        }

        if (result2 == 0)
        {
            sem_post(&sampleAvailable);
            pthread_join(sender, nullptr);
        }

        sem_destroy(&sampleAvailable);
        sem_destroy(&bufferEmpty);
        close(fd);

        if (guiFd != -1)
        {
            close(guiFd);
            guiFd = -1;
        }

        return 1;
    }

    std::cout << "M5: Sampling and Sender threads started."
              << std::endl;

    std::cout << "Semaphore and Mutex synchronization active."
              << std::endl;

    pthread_join(sampling, nullptr);

    sem_post(&sampleAvailable);

    pthread_join(sender, nullptr);

    close(fd);

    if (guiFd != -1)
    {
        close(guiFd);
        guiFd = -1;
    }

    if (parentPipeFd != -1)
    {
        close(parentPipeFd);
        parentPipeFd = -1;
    }

    pthread_mutex_destroy(&bufferMutex);

    sem_destroy(&sampleAvailable);
    sem_destroy(&bufferEmpty);

    std::cout << "Both threads stopped safely." << std::endl;

    return 0;
}
