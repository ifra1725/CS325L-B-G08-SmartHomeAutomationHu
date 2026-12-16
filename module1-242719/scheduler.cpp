#include "scheduler.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>

std::vector<ScheduledTask> TaskScheduler::generateWorkload(int taskCount)
{
    static const char *deviceNames[5] = {
        "Living Room Light",
        "Bedroom Light",
        "Smart Fan",
        "Air Conditioner",
        "Smart Door Lock"
    };

    // Mixed priority pattern (1 = highest urgent alert/toggle, 4 = lowest background cycle)
    static const int priorityPattern[8] = {4, 3, 1, 2, 4, 1, 3, 1};
    // Urgent Priority-1 tasks are quick (6-8 ms) while low-priority heavy cycles take longer (26-28 ms),
    // demonstrating how Priority Scheduling avoids FCFS's convoy effect.
    static const double burstByPriority[5] = {0.0, 6.0, 12.0, 18.0, 28.0};

    std::vector<ScheduledTask> workload;
    workload.reserve(taskCount);

    for (int i = 0; i < taskCount; ++i) {
        int deviceIdx = i % 5;
        int prio = priorityPattern[i % 8];

        ScheduledTask task;
        task.taskId = i + 1;
        task.deviceId = deviceIdx + 1;
        task.deviceName = deviceNames[deviceIdx];
        task.targetStatus = (i % 2 == 0);
        task.priority = prio;
        // Staggered arrivals every 4 ms so ready-queue contention occurs realistically
        task.arrivalTimeMs = static_cast<double>(i * 4);
        task.burstTimeMs = burstByPriority[prio] + static_cast<double>(i % 3);
        workload.push_back(task);
    }

    return workload;
}

ScheduleMetrics TaskScheduler::runFCFS(const std::vector<ScheduledTask> &tasks)
{
    ScheduleMetrics metrics;
    metrics.algorithmName = "FCFS";
    metrics.taskCount = static_cast<int>(tasks.size());

    if (tasks.empty()) {
        return metrics;
    }

    std::vector<ScheduledTask> sorted = tasks;
    std::sort(sorted.begin(), sorted.end(), [](const ScheduledTask &a, const ScheduledTask &b) {
        if (a.arrivalTimeMs != b.arrivalTimeMs) {
            return a.arrivalTimeMs < b.arrivalTimeMs;
        }
        return a.taskId < b.taskId;
    });

    double currentTime = 0.0;
    double totalWaiting = 0.0;
    double totalTurnaround = 0.0;
    double totalResponse = 0.0;

    for (const auto &task : sorted) {
        if (currentTime < task.arrivalTimeMs) {
            currentTime = task.arrivalTimeMs;
        }

        double startTime = currentTime;
        double waiting = startTime - task.arrivalTimeMs;
        double response = startTime - task.arrivalTimeMs;
        double completion = startTime + task.burstTimeMs;
        double turnaround = completion - task.arrivalTimeMs;

        totalWaiting += waiting;
        totalResponse += response;
        totalTurnaround += turnaround;
        metrics.executionOrder.push_back(task.taskId);

        currentTime = completion;
    }

    double n = static_cast<double>(sorted.size());
    metrics.avgWaitingTimeMs = totalWaiting / n;
    metrics.avgTurnaroundTimeMs = totalTurnaround / n;
    metrics.avgResponseTimeMs = totalResponse / n;

    return metrics;
}

ScheduleMetrics TaskScheduler::runPriority(const std::vector<ScheduledTask> &tasks)
{
    ScheduleMetrics metrics;
    metrics.algorithmName = "Priority";
    metrics.taskCount = static_cast<int>(tasks.size());

    if (tasks.empty()) {
        return metrics;
    }

    const int n = static_cast<int>(tasks.size());
    std::vector<bool> completed(n, false);

    double currentTime = 0.0;
    int finishedCount = 0;
    double totalWaiting = 0.0;
    double totalTurnaround = 0.0;
    double totalResponse = 0.0;

    while (finishedCount < n) {
        int bestIdx = -1;

        for (int i = 0; i < n; ++i) {
            if (completed[i] || tasks[i].arrivalTimeMs > currentTime) {
                continue;
            }
            if (bestIdx == -1) {
                bestIdx = i;
            } else if (tasks[i].priority < tasks[bestIdx].priority) {
                // Lower numerical value = higher priority (1 is highest)
                bestIdx = i;
            } else if (tasks[i].priority == tasks[bestIdx].priority) {
                // Tie-break by FCFS arrival order, then taskId
                if (tasks[i].arrivalTimeMs < tasks[bestIdx].arrivalTimeMs ||
                    (tasks[i].arrivalTimeMs == tasks[bestIdx].arrivalTimeMs &&
                     tasks[i].taskId < tasks[bestIdx].taskId)) {
                    bestIdx = i;
                }
            }
        }

        if (bestIdx == -1) {
            // Advance time to the earliest arriving remaining task
            double nextArrival = std::numeric_limits<double>::max();
            for (int i = 0; i < n; ++i) {
                if (!completed[i] && tasks[i].arrivalTimeMs < nextArrival) {
                    nextArrival = tasks[i].arrivalTimeMs;
                }
            }
            currentTime = nextArrival;
            continue;
        }

        const ScheduledTask &task = tasks[bestIdx];
        double startTime = currentTime;
        double waiting = startTime - task.arrivalTimeMs;
        double response = startTime - task.arrivalTimeMs;
        double completion = startTime + task.burstTimeMs;
        double turnaround = completion - task.arrivalTimeMs;

        totalWaiting += waiting;
        totalResponse += response;
        totalTurnaround += turnaround;
        metrics.executionOrder.push_back(task.taskId);

        currentTime = completion;
        completed[bestIdx] = true;
        finishedCount++;
    }

    double countDouble = static_cast<double>(n);
    metrics.avgWaitingTimeMs = totalWaiting / countDouble;
    metrics.avgTurnaroundTimeMs = totalTurnaround / countDouble;
    metrics.avgResponseTimeMs = totalResponse / countDouble;

    return metrics;
}

bool TaskScheduler::exportComparisonCsv(const std::string &csvPath,
                                        const std::vector<int> &taskCounts)
{
    std::ofstream out(csvPath);
    if (!out.is_open()) {
        return false;
    }

    out << "task_count,algorithm,avg_waiting_ms,avg_turnaround_ms,avg_response_ms\n";
    out << std::fixed << std::setprecision(2);

    std::cout << "\n=== M6 Scheduling Experiment: FCFS vs Priority (Priority 1 = Highest) ===\n";
    std::cout << std::left
              << std::setw(10) << "Tasks"
              << std::setw(12) << "Algorithm"
              << std::setw(16) << "AvgWait(ms)"
              << std::setw(20) << "AvgTurnaround(ms)"
              << std::setw(16) << "AvgResponse(ms)" << "\n";
    std::cout << std::string(74, '-') << "\n";
    std::cout << std::fixed << std::setprecision(2);

    for (int count : taskCounts) {
        std::vector<ScheduledTask> workload = generateWorkload(count);
        ScheduleMetrics fcfs = runFCFS(workload);
        ScheduleMetrics prio = runPriority(workload);

        out << count << ",FCFS,"
            << fcfs.avgWaitingTimeMs << ","
            << fcfs.avgTurnaroundTimeMs << ","
            << fcfs.avgResponseTimeMs << "\n";

        out << count << ",Priority,"
            << prio.avgWaitingTimeMs << ","
            << prio.avgTurnaroundTimeMs << ","
            << prio.avgResponseTimeMs << "\n";

        std::cout << std::left
                  << std::setw(10) << count
                  << std::setw(12) << fcfs.algorithmName
                  << std::setw(16) << fcfs.avgWaitingTimeMs
                  << std::setw(20) << fcfs.avgTurnaroundTimeMs
                  << std::setw(16) << fcfs.avgResponseTimeMs << "\n";

        std::cout << std::left
                  << std::setw(10) << count
                  << std::setw(12) << prio.algorithmName
                  << std::setw(16) << prio.avgWaitingTimeMs
                  << std::setw(20) << prio.avgTurnaroundTimeMs
                  << std::setw(16) << prio.avgResponseTimeMs << "\n";
    }

    return true;
}
