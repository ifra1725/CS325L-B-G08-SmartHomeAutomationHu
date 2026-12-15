#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <cerrno>
#include <cstdio>

int main()
{
    std::cout << "Rule Engine started." << std::endl;
    std::cout << "Parent PID: " << getpid() << std::endl;

    pid_t pid = fork();

    if (pid < 0)
    {
        perror("fork failed");
        return 1;
    }

    if (pid == 0)
    {
        execl("./RuleWorker", "RuleWorker", nullptr);

        perror("exec failed");
        _exit(1);
    }

    int status;
    pid_t result;

    do
    {
        result = waitpid(pid, &status, 0);
    } while (result == -1 && errno == EINTR);

    if (result == -1)
    {
        perror("waitpid failed");
        return 1;
    }

    if (WIFEXITED(status))
    {
        std::cout << "Worker exit status: "
                  << WEXITSTATUS(status) << std::endl;

        return WEXITSTATUS(status);
    }

    std::cerr << "Worker terminated abnormally." << std::endl;
    return 1;
}
