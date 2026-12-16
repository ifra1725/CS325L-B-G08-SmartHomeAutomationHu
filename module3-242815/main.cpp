
#include <iostream>
#include <filesystem>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <cerrno>
#include <cstdio>
#include <csignal>
#include <fcntl.h>
#include <poll.h>

// M3: Signal handling
volatile sig_atomic_t stopRequested = 0;

void handleSignal(int)
{
    stopRequested = 1;
}

bool createFIFO(const char* name)
{
    if (mkfifo(name, 0600) == 0)
        return true;

    struct stat info{};

    return errno == EEXIST &&
           lstat(name, &info) == 0 &&
           S_ISFIFO(info.st_mode);
}

// Read sensor data without blocking shutdown
bool readSensor(std::string& event)
{
    int fd = open("sensor_to_rule",
                  O_RDONLY | O_NONBLOCK);

    if (fd == -1)
        return false;

    bool complete = false;

    while (!stopRequested)
    {
        struct pollfd input{fd, POLLIN, 0};

        int ready = poll(&input, 1, 100);

        if (ready == 0 ||
            (ready < 0 && errno == EINTR))
            continue;

        if (ready < 0 ||
            (input.revents & (POLLERR | POLLNVAL)))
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
        else if (count < 0 &&
                 (errno == EINTR || errno == EAGAIN))
            continue;
        else
            break;
    }

    close(fd);

    return complete && !stopRequested;
}

int main()
{
    // Register SIGINT handler
    struct sigaction sa{};
    sa.sa_handler = handleSignal;
    sigemptyset(&sa.sa_mask);

    if (sigaction(SIGINT, &sa, nullptr) == -1)
    {
        perror("sigaction");
        return 1;
    }

    namespace fs = std::filesystem;

    fs::current_path(
        fs::read_symlink("/proc/self/exe").parent_path()
    );

    if (!createFIFO("sensor_to_rule") ||
        !createFIFO("rule_to_device"))
    {
        std::cerr << "FIFO creation failed.\n";
        return 1;
    }

    std::cout << "Waiting for sensor data..." << std::endl;

    std::string event;

    if (!readSensor(event) || stopRequested)
    {
        if (stopRequested)
        {
            std::cout << "Rule Engine stopped safely.\n";
            return 130;
        }

        std::cerr << "Invalid or missing sensor data.\n";
        return 1;
    }

    int fd[2];

    if (pipe(fd) == -1)
    {
        perror("pipe failed");
        return 1;
    }

    pid_t pid = fork();

    if (pid < 0)
    {
        close(fd[0]);
        close(fd[1]);
        perror("fork failed");
        return 1;
    }

    if (pid == 0)
    {
        std::signal(SIGINT, SIG_DFL);

        close(fd[1]);

        if (dup2(fd[0], STDIN_FILENO) == -1)
            _exit(1);

        close(fd[0]);

        execl("./RuleWorker", "RuleWorker", nullptr);

        perror("exec failed");
        _exit(1);
    }

    close(fd[0]);

    std::signal(SIGPIPE, SIG_IGN);

    event += "\n";

    bool sent = !stopRequested &&
                write(fd[1], event.c_str(),
                      event.size()) ==
                static_cast<ssize_t>(event.size());

    close(fd[1]);

    int status;
    pid_t result;
    bool terminationSent = false;

    // M3: Stop and reap the child process
    while (true)
    {
        if (stopRequested && !terminationSent)
        {
            if (kill(pid, SIGTERM) == -1 &&
                errno != ESRCH)
                perror("kill failed");

            terminationSent = true;
        }

        result = waitpid(pid, &status, WNOHANG);

        if (result == pid)
            break;

        if (result == -1 && errno != EINTR)
        {
            perror("waitpid failed");
            return 1;
        }

        usleep(50000);
    }

    if (stopRequested)
    {
        std::cout << "Rule Engine stopped safely.\n";
        return 130;
    }

    if (!WIFEXITED(status))
        return 1;

    std::cout << "Worker exit status: "
              << WEXITSTATUS(status) << std::endl;

    return sent ? WEXITSTATUS(status) : 1;
}

