#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <cstdlib>
#include <cerrno>

int main(int argc, char* argv[])
{
    const char* workerPath =
        (argc > 1) ? argv[1] : "./sensor_worker";

    std::cout << "Sensor Network Parent Process Started"
              << std::endl;

    pid_t pid = fork();

    if (pid < 0)
    {
        perror("Fork failed");
        return 1;
    }

    if (pid == 0)
    {
        // Child process
        std::cout << "Child process created. PID: "
                  << getpid() << std::endl;

        execl(workerPath, workerPath, (char*)nullptr);

        perror("Exec failed");
        _exit(127);
    }
    else
    {
        // Parent process
        std::cout << "Parent PID: " << getpid() << std::endl;
        std::cout << "Child PID: " << pid << std::endl;

        int status;
        pid_t result;

        do
        {
            result = waitpid(pid, &status, 0);
        }
        while (result == -1 && errno == EINTR);

        if (result == -1)
        {
            perror("waitpid failed");
            return 1;
        }

        if (WIFEXITED(status))
        {
            std::cout << "Child exited with status: "
                      << WEXITSTATUS(status) << std::endl;
        }
        else
        {
            std::cout << "Child did not exit normally."
                      << std::endl;
        }
    }

    return 0;
}

