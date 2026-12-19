#include <iostream>
#include <filesystem>
#include <string>
#include <atomic>
#include <pthread.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <cerrno>
#include <cstdio>
#include <csignal>
#include <fcntl.h>
#include <poll.h>
#include <semaphore.h>
#include <queue>
#include <fstream>
#include <sstream>
#include <vector>
#include <cmath>
#include "sensortype.h"
#include "emergencyrule.h"

std::atomic<bool> stopRequested{false};
static_assert(std::atomic<bool>::is_always_lock_free);

void handleSignal(int)
{
    stopRequested = true;
}

bool createFIFO(const char* name)
{
    if (mkfifo(name, 0600) == 0)
        return true;
    struct stat info{};
    return errno == EEXIST && lstat(name, &info) == 0 &&
           S_ISFIFO(info.st_mode);
}

int runWorker(std::string event, const char* type,
              const char* threshold, const char* command,
              const char* session = nullptr)
{
    if (stopRequested)
        return 130;
    event += '\n';
    int fd[2];
    if (pipe(fd) == -1)
        return 1;
    pid_t pid = fork();
    if (pid < 0)
    {
        close(fd[0]);
        close(fd[1]);
        return 1;
    }
    if (pid == 0)
    {
        close(fd[1]);
        if (dup2(fd[0], STDIN_FILENO) == -1)
            _exit(1);
        if (fd[0] != STDIN_FILENO)
            close(fd[0]);
        std::signal(SIGINT, SIG_DFL);
        // For ordinary rules the null session ends the argument list.
        execl("./RuleWorker", "RuleWorker", type, threshold,
              command, session, static_cast<char*>(nullptr));
        _exit(1);
    }
    close(fd[0]);
    bool sent = !stopRequested &&
        write(fd[1], event.c_str(), event.size()) ==
        static_cast<ssize_t>(event.size());
    close(fd[1]);
    int status;
    bool terminationSent = false;
    while (true)
    {
        if (stopRequested && !terminationSent)
        {
            if (kill(pid, SIGTERM) == -1 && errno != ESRCH)
                perror("kill failed");
            terminationSent = true;
        }
        pid_t result = waitpid(pid, &status, WNOHANG);
        if (result == pid)
            break;
        if (result == -1 && errno != EINTR)
            return 1;
        usleep(50000);
    }
    if (stopRequested)
        return 130;
    if (!WIFEXITED(status))
        return 1;
    std::cout << "Worker exit status: " << WEXITSTATUS(status) << '\n';
    return sent ? WEXITSTATUS(status) : 1;
}

// One default rule; the list can be extended in M7.
struct Rule
{
    std::string type;
    std::string threshold;
    std::string command;
    bool enabled;
};

struct SensorEvent
{
    std::string line;
    std::string session;
};

struct SharedData
{
    pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
    sem_t jobs;
    std::queue<SensorEvent> events;
    std::vector<Rule> rules{{"LIGHT", "30", "1,Living Room Light,ON,2", true}};
    int processed = 0;
    int failed = 0;
    int lastResult = 0;
    bool inputDone = false;
    bool inputFailed = false;
};

void enqueue(SharedData& data, const std::string& event)
{
    // A queued reading must not trigger lights in a later ON session.
    const auto session = currentEmergencySession();
    pthread_mutex_lock(&data.mutex);
    if (data.events.size() >= 1000)
    {
        pthread_mutex_unlock(&data.mutex);
        std::cerr << "Event queue full; event skipped.\n";
        return;
    }
    data.events.push({event, session});
    pthread_mutex_unlock(&data.mutex);
    sem_post(&data.jobs);
}

void finishInput(SharedData& data, bool failed)
{
    pthread_mutex_lock(&data.mutex);
    data.inputDone = true;
    data.inputFailed = failed;
    pthread_mutex_unlock(&data.mutex);
    // Wake evaluator once so it can exit even with no queued jobs.
    sem_post(&data.jobs);
}

void* inputThread(void* arg)
{
    auto& data = *static_cast<SharedData*>(arg);
    int fd = open("sensor_to_rule", O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd == -1)
    {
        perror("open sensor FIFO");
        finishInput(data, true);
        return nullptr;
    }

    std::cout << "Input thread: Waiting for sensor data..." << std::endl;
    std::string event;
    bool tooLong = false;
    bool failed = false;
    while (!stopRequested)
    {
        pollfd input{fd, POLLIN, 0};
        int ready = poll(&input, 1, 100);
        if (ready == 0 || (ready < 0 && errno == EINTR))
            continue;
        if (ready < 0 || (input.revents & (POLLERR | POLLNVAL)))
        {
            failed = true;
            break;
        }

        char buffer[256];
        ssize_t count = read(fd, buffer, sizeof(buffer));
        if (count == 0)
        {
            // A writer disconnected. Keep listening for new writers.
            event.clear();
            tooLong = false;
            usleep(50000);
            continue;
        }
        if (count < 0)
        {
            if (errno == EAGAIN || errno == EINTR)
                continue;
            failed = true;
            break;
        }
        for (ssize_t i = 0; i < count && !stopRequested; ++i)
        {
            char ch = buffer[i];
            if (ch == '\n')
            {
                if (!tooLong && !event.empty())
                    enqueue(data, event);
                else
                    std::cerr << "Invalid sensor event skipped.\n";
                event.clear();
                tooLong = false;
            }
            else if (!tooLong)
            {
                if (event.size() == 500)
                    tooLong = true;
                else
                    event += ch;
            }
        }
    }
    close(fd);
    finishInput(data, failed);
    return nullptr;
}

// Return the uppercase type, or an empty string for an invalid event.
std::string sensorType(const std::string& event)
{
    std::istringstream row(event);
    std::string id, type, value, time;
    if (!std::getline(row, id, ',') || id.empty() ||
        !std::getline(row, type, ',') || type.empty() ||
        !std::getline(row, value, ',') ||
        !std::getline(row, time) || time.empty() ||
        time.find(',') != std::string::npos)
        return {};

    try
    {
        size_t used;
        double reading = std::stod(value, &used);
        if (used != value.size() || !std::isfinite(reading))
            return {};
    }
    catch (const std::exception&)
    {
        return {};
    }
    return upperSensorType(type);
}

void* evaluatorThread(void* arg)
{
    auto& data = *static_cast<SharedData*>(arg);
    bool livingRoomSent = false;
    bool bedroomSent = false;
    std::string previousSession;

    while (!stopRequested)
    {
        // Sleep until there is a job or the input thread finishes.
        if (sem_wait(&data.jobs) == -1)
        {
            if (errno == EINTR)
                continue;
            perror("sem_wait");
            stopRequested = true;
            break;
        }
        if (stopRequested)
            break;

        pthread_mutex_lock(&data.mutex);
        if (data.events.empty())
        {
            bool done = data.inputDone;
            pthread_mutex_unlock(&data.mutex);
            if (done)
                break;
            continue;
        }
        const SensorEvent reading = data.events.front();
        data.events.pop();
        pthread_mutex_unlock(&data.mutex);
        const auto& event = reading.line;
        const auto& session = reading.session;
        std::cout << "Sensor: " << event << std::endl;
        // The widget replaces this file atomically; read one snapshot per event.
        std::ifstream config("rule-settings.txt");
        std::vector<Rule> updated;
        std::string type, limit, command;
        int enabled;
        while (config >> enabled >> type >> limit && std::getline(config >> std::ws, command))
            updated.push_back({upperSensorType(type), limit, command, enabled != 0});

        pthread_mutex_lock(&data.mutex);
        if (!updated.empty())
            data.rules = updated;
        auto rules = data.rules;
        pthread_mutex_unlock(&data.mutex);

        if (session != previousSession)
        {
            livingRoomSent = false;
            bedroomSent = false;
            previousSession = session;
        }

        const auto eventType = sensorType(event);
        int result = eventType.empty() ? 1 : 0;

        if (eventType == "TEMPERATURE")
        {
            std::istringstream row(event);
            std::string id, type, value;

            std::getline(row, id, ',');
            std::getline(row, type, ',');
            std::getline(row, value, ',');

            if (isEmergencyReading(type, std::stod(value)))
            {
                std::cout << "Emergency detected: "
                          << value << " C" << std::endl;

                if (!session.empty())
                {
                    auto sendLight = [&](bool& sent, const char* command) {
                        if (sent || stopRequested || currentEmergencySession() != session)
                            return;
                        int status = runWorker(event, "EMERGENCY_TEMPERATURE", "60",
                                               command, session.c_str());
                        if (status == 0)
                            sent = true;
                        else if (status != emergencyCancelled)
                            result = 1;
                    };
                    sendLight(livingRoomSent, "1,Living Room Light,ON,1");
                    sendLight(bedroomSent, "2,Bedroom Light,ON,1");
                }
            }
        }
        if (eventType.empty())
            std::cerr << "Invalid sensor event skipped.\n";
        for (const Rule& rule : rules)
        {
            if (stopRequested)
                break;
            if (rule.enabled && eventType == rule.type)
            {
                std::cout << "Evaluator thread: Evaluating rule..." << std::endl;
                int status = runWorker(event, rule.type.c_str(),
                                       rule.threshold.c_str(), rule.command.c_str());
                if (status != 0)
                    result = status;
            }
        }
        if (stopRequested)
            break;

        pthread_mutex_lock(&data.mutex);
        ++data.processed;
        if (result != 0)
            ++data.failed;
        data.lastResult = result;
        int processed = data.processed;
        int failed = data.failed;
        pthread_mutex_unlock(&data.mutex);
        std::cout << "Events processed: " << processed
                  << " | Failed: " << failed << std::endl;
    }
    return nullptr;
}

int main()
{
    struct sigaction sa{};
    sa.sa_handler = handleSignal;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGINT, &sa, nullptr) == -1)
        return 1;
    std::signal(SIGPIPE, SIG_IGN);
    namespace fs = std::filesystem;
    fs::current_path(fs::read_symlink("/proc/self/exe").parent_path());
    if (!createFIFO("sensor_to_rule") || !createFIFO("rule_to_device"))
        return 1;

    SharedData data;
    if (sem_init(&data.jobs, 0, 0) == -1)
    {
        perror("sem_init");
        pthread_mutex_destroy(&data.mutex);
        return 1;
    }
    pthread_t input, evaluator;
    pthread_attr_t attr;
    bool inputStarted = false;
    bool evaluatorStarted = false;
    if (pthread_attr_init(&attr) == 0)
    {
        const size_t stackSize = 1024 * 1024;
        if (pthread_attr_setstacksize(&attr, stackSize) == 0)
        {
            std::cout << "Evaluator stack size: " << stackSize << " bytes" << std::endl;
            inputStarted = pthread_create(&input, nullptr, inputThread, &data) == 0;
            if (inputStarted)
                evaluatorStarted = pthread_create(&evaluator, &attr, evaluatorThread, &data) == 0;
        }
        pthread_attr_destroy(&attr);
    }
    if (!evaluatorStarted)
        stopRequested = true;
    if (inputStarted)
        pthread_join(input, nullptr);
    if (evaluatorStarted)
        pthread_join(evaluator, nullptr);
    sem_destroy(&data.jobs);
    pthread_mutex_destroy(&data.mutex);

    if (!evaluatorStarted || data.inputFailed)
    {
        std::cerr << "Rule Engine startup or input failed.\n";
        return 1;
    }
    if (stopRequested)
    {
        std::cout << "Rule Engine stopped safely.\n";
        return 130;
    }
    return 0;
}
