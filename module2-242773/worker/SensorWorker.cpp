#include <iostream>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <ctime>
#include <cerrno>
#include <csignal>
#include <pthread.h>
#include <cstring>

volatile sig_atomic_t stopFlag = 0;

pthread_mutex_t bufferMutex = PTHREAD_MUTEX_INITIALIZER;

pthread_cond_t bufferCondition = PTHREAD_COND_INITIALIZER;

std::string sharedBuffer;
bool bufferReady = false;

void handleSignal(int signal)
{
    stopFlag = 1;
}

void* samplingThread(void* arg)
{
    int sensorCount = 0;

    while (!stopFlag)
    {
        std::string type;
        std::string value;
        int id;

        switch (sensorCount % 3)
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

        pthread_cond_signal(&bufferCondition);

        pthread_mutex_unlock(&bufferMutex);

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
        pthread_mutex_lock(&bufferMutex);

        while (!bufferReady && !stopFlag)
        {
            pthread_cond_wait(&bufferCondition, &bufferMutex);
        }

        if (stopFlag && !bufferReady)
        {
            pthread_mutex_unlock(&bufferMutex);
            break;
        }

        std::string message = sharedBuffer + "\n";
        bufferReady = false;

        pthread_mutex_unlock(&bufferMutex);

        ssize_t written = write(fd, message.c_str(), message.size());

        if (written == -1)
        {
            perror("FIFO write failed");
            stopFlag = 1;
            break;
        }

        std::cout << "Sent: " << message;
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
    signal(SIGPIPE, SIG_IGN);

    std::string fifoPath = argv[1];

    int fd = open(fifoPath.c_str(), O_WRONLY);

    if (fd == -1)
    {
        perror("FIFO open failed");
        return 1;
    }

    pthread_attr_t attr;
    pthread_attr_init(&attr);

    // Custom stack size: 2 MB
    size_t customStackSize = 2 * 1024 * 1024;

    int attrResult = pthread_attr_setstacksize(
        &attr, customStackSize
    );

    if (attrResult != 0)
    {
        std::cerr << "Custom stack size error: "
                  << strerror(attrResult) << std::endl;

        pthread_attr_destroy(&attr);
        close(fd);
        return 1;
    }

    pthread_t sampling;
    pthread_t sender;

    int result1 = pthread_create(
        &sampling, &attr, samplingThread, nullptr
    );

    int result2 = pthread_create(
        &sender, nullptr, senderThread, &fd
    );

    pthread_attr_destroy(&attr);

    if (result1 != 0 || result2 != 0)
    {
        std::cerr << "Thread creation failed!" << std::endl;
        stopFlag = 1;
        pthread_cond_broadcast(&bufferCondition);

        if (result1 == 0)
            pthread_join(sampling, nullptr);

        if (result2 == 0)
            pthread_join(sender, nullptr);

        close(fd);
        return 1;
    }

    std::cout << "Sampling and Sender threads started."
              << std::endl;

    pthread_join(sampling, nullptr);

    pthread_mutex_lock(&bufferMutex);
    pthread_cond_broadcast(&bufferCondition);
    pthread_mutex_unlock(&bufferMutex);

    pthread_join(sender, nullptr);

    close(fd);

    pthread_mutex_destroy(&bufferMutex);
    pthread_cond_destroy(&bufferCondition);

    std::cout << "Both threads stopped safely." << std::endl;

    return 0;
}
