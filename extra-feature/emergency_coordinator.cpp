#include "emergency_coordinator.h"

#include <QByteArray>

#include <cerrno>
#include <chrono>
#include <cstdio>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

EmergencyCoordinator::~EmergencyCoordinator()
{
    stopProcessGroup();
}

bool EmergencyCoordinator::startProcessGroup(const QString &binDir)
{
    if (isRunning()) {
        return true;
    }

    int ackPipe[2];
    if (pipe(ackPipe) == -1) {
        perror("emergency ack pipe failed");
        return false;
    }

    // Make read end non-blocking with CLOEXEC
    int flags = fcntl(ackPipe[0], F_GETFL, 0);
    if (flags != -1) {
        fcntl(ackPipe[0], F_SETFL, flags | O_NONBLOCK);
    }
    fcntl(ackPipe[0], F_SETFD, FD_CLOEXEC);

    const char *roles[3] = {"Sensor", "Rule", "Device"};
    QByteArray exePath = (binDir + "/EmergencyResponder").toLocal8Bit();
    QByteArray binDirBytes = binDir.toLocal8Bit();
    QByteArray writeFdStr = QByteArray::number(ackPipe[1]);

    emergencyPgid = -1;
    childPids.clear();

    for (int i = 0; i < 3; ++i) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork EmergencyResponder failed");
            ::close(ackPipe[0]);
            ::close(ackPipe[1]);
            stopProcessGroup();
            return false;
        }

        if (pid == 0) {
            ::close(ackPipe[0]);
            pid_t targetPgid = (i == 0) ? 0 : emergencyPgid;
            setpgid(0, targetPgid);

            execl(exePath.constData(),
                  "EmergencyResponder",
                  roles[i],
                  binDirBytes.constData(),
                  writeFdStr.constData(),
                  static_cast<char*>(nullptr));

            perror("execl EmergencyResponder failed");
            _exit(127);
        }

        if (i == 0) {
            emergencyPgid = pid;
        }
        // Set PGID in parent too to prevent race with child setpgid
        setpgid(pid, emergencyPgid);
        childPids.push_back(pid);
    }

    ::close(ackPipe[1]);
    ackPipeReadFd = ackPipe[0];

    printf("[ExtraFeature] Emergency process group started (PGID=%d, members=%zu)\n",
           emergencyPgid, childPids.size());
    std::fflush(stdout);
    return true;
}

EmergencyResult EmergencyCoordinator::triggerEmergencySignal()
{
    EmergencyResult res;
    res.pgid = emergencyPgid;

    if (!isRunning()) {
        return res;
    }

    // Drain any stale ack bytes
    if (ackPipeReadFd != -1) {
        char drain[128];
        while (::read(ackPipeReadFd, drain, sizeof(drain)) > 0) {}
    }

    auto tStart = std::chrono::steady_clock::now();

    // Send one group signal (SIGUSR1) to every module process in -emergencyPgid
    if (::kill(-emergencyPgid, SIGUSR1) == -1) {
        perror("kill(-pgid, SIGUSR1) failed");
        return res;
    }

    int ackCount = 0;
    if (ackPipeReadFd != -1) {
        char buf[256];
        auto deadline = tStart + std::chrono::milliseconds(500);

        while (ackCount < static_cast<int>(childPids.size())) {
            auto now = std::chrono::steady_clock::now();
            if (now >= deadline) {
                break;
            }
            int remainingMs = static_cast<int>(
                std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count());
            pollfd pfd{ackPipeReadFd, POLLIN, 0};
            int rc = ::poll(&pfd, 1, remainingMs);
            if (rc <= 0) {
                if (rc == -1 && errno == EINTR) {
                    continue;
                }
                break;
            }
            ssize_t n = ::read(ackPipeReadFd, buf, sizeof(buf));
            if (n > 0) {
                for (ssize_t k = 0; k < n; ++k) {
                    if (buf[k] == '\n') {
                        ackCount++;
                    }
                }
            }
        }
    }

    auto tEnd = std::chrono::steady_clock::now();
    res.responseTimeMs =
        std::chrono::duration<double, std::milli>(tEnd - tStart).count();
    res.respondersAcked = ackCount;
    res.success = (ackCount > 0);

    printf("[ExtraFeature] Group signal SIGUSR1 sent to PGID=%d -> %d/3 acks in %.2f ms\n",
           emergencyPgid, res.respondersAcked, res.responseTimeMs);
    std::fflush(stdout);
    return res;
}

void EmergencyCoordinator::stopProcessGroup()
{
    if (emergencyPgid > 0 && !childPids.empty()) {
        ::kill(-emergencyPgid, SIGTERM);
        for (pid_t pid : childPids) {
            int status = 0;
            while (::waitpid(pid, &status, 0) == -1 && errno == EINTR) {}
        }
        printf("[ExtraFeature] Emergency process group (PGID=%d) stopped and reaped.\n",
               emergencyPgid);
        std::fflush(stdout);
    }

    childPids.clear();
    emergencyPgid = -1;

    if (ackPipeReadFd != -1) {
        ::close(ackPipeReadFd);
        ackPipeReadFd = -1;
    }
}
