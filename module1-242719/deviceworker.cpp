
#include <iostream>
#include <string>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <cstring>
#include <csignal>
#include <cerrno>

static volatile sig_atomic_t g_workerStop = 0;

static void handleWorkerSigint(int signum)
{
    (void)signum;
    g_workerStop = 1;
    const char msg[] = "\n[DeviceWorker] SIGINT received. Exiting cleanly...\n";
    ssize_t unused = ::write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    (void)unused;
}

static void installWorkerSignals()
{
    struct sigaction sa;
    std::memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handleWorkerSigint;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, nullptr);

    struct sigaction saPipe;
    std::memset(&saPipe, 0, sizeof(saPipe));
    saPipe.sa_handler = SIG_IGN;
    sigemptyset(&saPipe.sa_mask);
    sigaction(SIGPIPE, &saPipe, nullptr);
}

int main(int argc, char *argv[])
{
    installWorkerSignals();

    std::string command;

    std::cout << "Device Worker Process Started!" << std::endl;

    std::cout << "Child Process ID: "
              << getpid() << std::endl;

    if (argc > 1 && std::string(argv[1]) == "FIFO")
    {
        int readFd = open("rule_to_device", O_RDONLY);

        if (readFd == -1)
        {
            if (g_workerStop || errno == EINTR) {
                return 0;
            }
            perror("FIFO read open failed");
            return 1;
        }

        char buffer[256] = {0};

        ssize_t bytesRead = read(
            readFd, buffer, sizeof(buffer) - 1
            );

        close(readFd);

        if (bytesRead > 0 && !g_workerStop)
        {
            command = buffer;

            std::cout << "Command received through FIFO: "
                      << command << std::endl;

            int writeFd = open("device_to_rule", O_WRONLY);

            if (writeFd == -1)
            {
                if (g_workerStop || errno == EINTR) {
                    return 0;
                }
                perror("FIFO write open failed");
                return 1;
            }

            std::string response = command + "\n";

            write(writeFd, response.c_str(), response.size());

            close(writeFd);

            std::cout << "Device status sent to Rule Engine!"
                      << std::endl;
        }
    }
    else
    {
        if (!g_workerStop && std::getline(std::cin, command))
        {
            std::cout << "Command received from Parent: "
                      << command << std::endl;
        }
        else
        {
            std::cout << "No command received!" << std::endl;
        }
    }

    std::cout << "Device Worker Process Finished!"
              << std::endl;

    return 0;
}
