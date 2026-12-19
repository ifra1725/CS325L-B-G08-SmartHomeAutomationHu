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

bool ensureFifo(const char* path)
{
    if (mkfifo(path, 0666) == 0)
        return true;

    if (errno != EEXIST)
    {
        perror("FIFO creation failed");
        return false;
    }

    struct stat info;

    if (lstat(path, &info) == -1 || !S_ISFIFO(info.st_mode))
    {
        std::cerr << "Invalid FIFO path: " << path << std::endl;
        return false;
    }

    return true;
}

int main(int argc, char* argv[])
{
    const char* workerPath =
        (argc > 1) ? argv[1] : "./sensor_worker";

    const char* fifoPath =
        (argc > 2) ? argv[2] : "./sensor_to_rule";

    const char* guiFifoPath =
        (argc > 3) ? argv[3] : "./sensor_to_gui";

    pid_t emergencyPgid =
        (argc > 4) ? static_cast<pid_t>(std::strtol(argv[4], nullptr, 10)) : -1;

    signal(SIGINT, handleSignal);
    signal(SIGTERM, handleSignal);

    if (!ensureFifo(fifoPath))
        return 1;

    if (!ensureFifo(guiFifoPath))
        return 1;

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
        if (emergencyPgid > 1 && setpgid(0, emergencyPgid) == -1)
        {
            perror("SensorWorker process-group join failed");
            _exit(1);
        }

        execl(workerPath, workerPath,
              fifoPath, guiFifoPath, (char*)nullptr);

        perror("Exec failed");
        _exit(127);
    }

    if (emergencyPgid > 1)
    {
        if (setpgid(pid, emergencyPgid) == -1 &&
            errno != EACCES && errno != ESRCH)
            perror("Parent could not set SensorWorker process group");
    }

    std::cout << "SensorWorker PID: "
              << pid << " PGID: " << emergencyPgid << std::endl;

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
