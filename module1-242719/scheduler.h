#ifndef SCHEDULER_H
#define SCHEDULER_H

#include <string>
#include <vector>

enum class SchedulingPolicy {
    FCFS,
    PRIORITY
};

struct ScheduledTask {
    int taskId;
    int deviceId;
    std::string deviceName;
    bool targetStatus;
    int priority;          // 1 = highest priority
    double arrivalTimeMs;
    double burstTimeMs;
};

struct ScheduleMetrics {
    std::string algorithmName;
    int taskCount = 0;
    double avgWaitingTimeMs = 0.0;
    double avgTurnaroundTimeMs = 0.0;
    double avgResponseTimeMs = 0.0;
    std::vector<int> executionOrder;
};

class TaskScheduler
{
public:
    static std::vector<ScheduledTask> generateWorkload(int taskCount);
    static ScheduleMetrics runFCFS(const std::vector<ScheduledTask> &tasks);
    static ScheduleMetrics runPriority(const std::vector<ScheduledTask> &tasks);
    static bool exportComparisonCsv(const std::string &csvPath,
                                    const std::vector<int> &taskCounts);
};

#endif // SCHEDULER_H
