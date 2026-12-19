#ifndef EMERGENCY_COORDINATOR_H
#define EMERGENCY_COORDINATOR_H

#include <QString>
#include <sys/types.h>
#include <vector>

struct EmergencyResult {
    bool success = false;
    pid_t pgid = -1;
    int respondersAcked = 0;
    double responseTimeMs = 0.0;
};

class EmergencyCoordinator
{
public:
    EmergencyCoordinator() = default;
    ~EmergencyCoordinator();

    bool startProcessGroup(const QString &binDir);
    EmergencyResult triggerEmergencySignal();
    void stopProcessGroup();

    pid_t processGroupId() const { return emergencyPgid; }
    bool isRunning() const { return emergencyPgid > 0 && !childPids.empty(); }

private:
    pid_t emergencyPgid = -1;
    std::vector<pid_t> childPids;
    int ackPipeReadFd = -1;
};

#endif // EMERGENCY_COORDINATOR_H
