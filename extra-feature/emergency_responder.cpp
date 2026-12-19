#include <csignal>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <iostream>
#include <string>
#include <unistd.h>

static volatile sig_atomic_t g_emergencyTriggered = 0;
static volatile sig_atomic_t g_terminate = 0;

static void handleEmergencySignal(int sig)
{
    if (sig == SIGUSR1) {
        g_emergencyTriggered = 1;
    } else if (sig == SIGTERM || sig == SIGINT) {
        g_terminate = 1;
    }
}

static void writeLineToFifo(const std::string &path, const std::string &line)
{
    int fd = ::open(path.c_str(), O_WRONLY | O_NONBLOCK);
    if (fd != -1) {
        ssize_t unused = ::write(fd, line.c_str(), line.size());
        (void)unused;
        ::close(fd);
    }
}

int main(int argc, char *argv[])
{
    if (argc < 3) {
        std::cerr << "Usage: EmergencyResponder <role: Sensor|Rule|Device> <binDir> [ackPipeWriteFd]\n";
        return 1;
    }

    std::string role = argv[1];
    std::string binDir = argv[2];
    int ackFd = (argc >= 4) ? std::atoi(argv[3]) : -1;

    struct sigaction sa{};
    sa.sa_handler = handleEmergencySignal;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGUSR1, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);
    sigaction(SIGINT, &sa, nullptr);

    struct sigaction saPipe{};
    saPipe.sa_handler = SIG_IGN;
    sigemptyset(&saPipe.sa_mask);
    sigaction(SIGPIPE, &saPipe, nullptr);

    std::cout << "[EmergencyResponder:" << role << "] PID=" << getpid()
              << " PGID=" << getpgrp() << " ready.\n"
              << std::flush;

    while (!g_terminate) {
        pause(); // Wait until group signal SIGUSR1 or SIGTERM arrives

        if (g_terminate) {
            break;
        }

        if (g_emergencyTriggered) {
            g_emergencyTriggered = 0;

            if (role == "Sensor") {
                std::string ts = std::to_string(std::time(nullptr));
                std::string emergencyEvent = "1,TEMPERATURE,62.0," + ts + "\n";
                writeLineToFifo(binDir + "/sensor_to_rule", emergencyEvent);
                writeLineToFifo(binDir + "/sensor_to_gui", emergencyEvent);
            } else if (role == "Rule") {
                writeLineToFifo(binDir + "/rule_to_device",
                                "1,Living Room Light,ON,1\n2,Bedroom Light,ON,1\n");
            } else if (role == "Device") {
                writeLineToFifo(binDir + "/rule_to_device",
                                "3,Smart Fan,ON,1\n5,Smart Door Lock,ON,1\n");
            }

            std::cout << "[EmergencyResponder:" << role << "] Handled SIGUSR1 in PGID "
                      << getpgrp() << "\n"
                      << std::flush;

            if (ackFd >= 0) {
                std::string ack = role + "\n";
                ssize_t unused = ::write(ackFd, ack.c_str(), ack.size());
                (void)unused;
            }
        }
    }

    if (ackFd >= 0) {
        ::close(ackFd);
    }
    return 0;
}
