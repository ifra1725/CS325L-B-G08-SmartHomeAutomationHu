#include <iostream>
#include <fstream>
#include <filesystem>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <cerrno>
#include <cstdio>
#include <csignal>

bool createFIFO(const char* name)
{
    if (mkfifo(name, 0600) == 0)
        return true;

    struct stat info{};

    return errno == EEXIST &&
           lstat(name, &info) == 0 &&
           S_ISFIFO(info.st_mode);
}

int main()
{
    // Use the executable's directory for FIFOs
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

    std::ifstream sensor("sensor_to_rule");
    std::string event;

    if (!std::getline(sensor, event) || event.size() > 500)
    {
        std::cerr << "Invalid or missing sensor data.\n";
        return 1;
    }

    sensor.close();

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

    bool sent = write(fd[1], event.c_str(),
                      event.size()) ==
                static_cast<ssize_t>(event.size());

    close(fd[1]);

    int status;
    pid_t result;

    do
    {
        result = waitpid(pid, &status, 0);
    } while (result == -1 && errno == EINTR);

    if (result == -1 || !WIFEXITED(status))
        return 1;

    std::cout << "Worker exit status: "
              << WEXITSTATUS(status) << std::endl;

    return sent ? WEXITSTATUS(status) : 1;
}
