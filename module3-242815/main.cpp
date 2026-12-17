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

bool readSensor(std::string& event)
{
    int fd = open("sensor_to_rule", O_RDONLY | O_NONBLOCK);
    if (fd == -1)
        return false;
    bool complete = false;
    while (!stopRequested)
    {
        pollfd input{fd, POLLIN, 0};
        int ready = poll(&input, 1, 100);
        if (ready == 0 || (ready < 0 && errno == EINTR))
            continue;
        if (ready < 0 || (input.revents & (POLLERR | POLLNVAL)))
            break;
        char ch;
        ssize_t count = read(fd, &ch, 1);
        if (count == 1)
        {
            if (ch == '\n')
            {
                complete = !event.empty();
                break;
            }
            event += ch;
            if (event.size() > 500)
                break;
        }
        else if (count < 0 && (errno == EINTR || errno == EAGAIN))
            continue;
        else
            break;
    }
    close(fd);
    return complete && !stopRequested;
}

int runWorker(std::string event)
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
        execl("./RuleWorker", "RuleWorker", nullptr);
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

struct ThreadData
{
    pthread_t input{};
    std::string event;
    bool valid = false;
    int result = 1;
};

void* inputThread(void* arg)
{
    auto& data = *static_cast<ThreadData*>(arg);
    std::cout << "Input thread: Waiting for sensor data..." << std::endl;
    data.valid = readSensor(data.event);
    return nullptr;
}

void* evaluatorThread(void* arg)
{
    auto& data = *static_cast<ThreadData*>(arg);
    if (pthread_join(data.input, nullptr) != 0)
        return nullptr;
    if (data.valid && !stopRequested)
    {
        std::cout << "Evaluator thread: Evaluating rule..." << std::endl;
        data.result = runWorker(data.event);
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
    ThreadData data;
    pthread_t evaluator;
    pthread_attr_t attr;
    if (pthread_attr_init(&attr) != 0)
        return 1;
    const size_t stackSize = 1024 * 1024;
    std::cout << "Evaluator stack size: " << stackSize << " bytes" << std::endl;
    if (pthread_attr_setstacksize(&attr, stackSize) != 0 ||
        pthread_create(&data.input, nullptr, inputThread, &data) != 0)
    {
        pthread_attr_destroy(&attr);
        return 1;
    }
    int error = pthread_create(&evaluator, &attr, evaluatorThread, &data);
    pthread_attr_destroy(&attr);
    if (error != 0)
    {
        stopRequested = true;
        pthread_join(data.input, nullptr);
        return 1;
    }
    if (pthread_join(evaluator, nullptr) != 0)
        return 1;
    if (stopRequested)
    {
        std::cout << "Rule Engine stopped safely.\n";
        return 130;
    }
    if (!data.valid)
        std::cerr << "Invalid or missing sensor data.\n";
    return data.result;
}
