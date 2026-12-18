#include <iostream>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <signal.h>
#include <cstdlib>
#include <cerrno>

volatile sig_atomic_t stopFlag = 0;

void handleSignal(int signal)
{
    stopFlag = 1;
}

int main(int argc, char* argv[])
{
    const char* workerPath =
        (argc > 1) ? argv[1] : "./sensor_worker";

    const char* fifoPath =
        (argc > 2) ? argv[2] : "./sensor_to_rule";

    signal(SIGINT, handleSignal);
    signal(SIGTERM, handleSignal);

    if (mkfifo(fifoPath, 0666) == -1)
    {
        if (errno != EEXIST)
        {
            perror("FIFO creation failed");
            return 1;
        }

        struct stat info;

        if (lstat(fifoPath, &info) == -1 ||
            !S_ISFIFO(info.st_mode))
        {
            std::cerr << "Invalid FIFO path!" << std::endl;
            return 1;
        }
    }

    std::cout << "Sensor Network Parent Started"
              << std::endl;

    pid_t pid = fork();

    if (pid < 0)
    {
        perror("Fork failed");
        return 1;
    }

    if (pid == 0)
    {
        execl(workerPath, workerPath,
              fifoPath, (char*)nullptr);

        perror("Exec failed");
        _exit(127);
    }

    std::cout << "SensorWorker PID: "
              << pid << std::endl;

    int status;
    pid_t result;

    do
    {
        result = waitpid(pid, &status, 0);

        if (result == -1 && errno == EINTR && stopFlag)
        {
            kill(pid, SIGTERM);
        }

    } while (result == -1 && errno == EINTR);

    if (result == -1)
    {
        perror("waitpid failed");
        return 1;
    }

    std::cout << "\nChild process stopped."
              << std::endl;

    if (WIFEXITED(status))
    {
        std::cout << "Exit status: "
                  << WEXITSTATUS(status) << std::endl;
    }

    std::cout << "Parent process shutting down."
              << std::endl;

    return 0;
}
