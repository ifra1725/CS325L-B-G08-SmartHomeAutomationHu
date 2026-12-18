#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <cstdlib>
#include <cerrno>

int main(int argc, char* argv[])
{
    const char* workerPath =
        (argc > 1) ? argv[1] : "./sensor_worker";

    const char* fifoPath =
        (argc > 2) ? argv[2] : "./sensor_to_rule";

    std::cout << "Sensor Network Parent Started"
              << std::endl;

    // Create named FIFO
    if (mkfifo(fifoPath, 0666) == -1)
    {
        if (errno != EEXIST)
        {
            perror("FIFO creation failed");
            return 1;
        }

        struct stat info;

        if (lstat(fifoPath, &info) == -1 || !S_ISFIFO(info.st_mode))
        {
            std::cerr << "Existing path is not a FIFO!"
                      << std::endl;
            return 1;
        }
    }

    std::cout << "FIFO ready: " << fifoPath << std::endl;

    // Create child process
    pid_t pid = fork();

    if (pid < 0)
    {
        perror("Fork failed");
        return 1;
    }

    if (pid == 0)
    {
        std::cout << "SensorWorker child created. PID: "
                  << getpid() << std::endl;

        execl(workerPath, workerPath, fifoPath, (char*)nullptr);

        perror("Exec failed");
        _exit(127);
    }
    else
    {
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
            std::cout << "Child exit status: "
                      << WEXITSTATUS(status) << std::endl;
        }
    }

    return 0;
}
