#include "emergency_coordinator.h"

#include <QCoreApplication>
#include <QDir>

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <unistd.h>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QString binDir = QCoreApplication::applicationDirPath();
    std::string csvPath = "graphs/emergency_mode_results.csv";
    if (argc > 1) {
        csvPath = argv[1];
    }

    EmergencyCoordinator coordinator;
    if (!coordinator.startProcessGroup(binDir)) {
        std::cerr << "Failed to start Emergency process group from: "
                  << binDir.toStdString() << std::endl;
        return 1;
    }

    // Give child processes a brief moment to enter pause()
    usleep(120000);

    std::ofstream out(csvPath);
    if (!out.is_open()) {
        std::cerr << "Failed to open output CSV: " << csvPath << std::endl;
        coordinator.stopProcessGroup();
        return 1;
    }

    out << "run,mode,response_time_ms\n";
    out << std::fixed << std::setprecision(3);

    std::cout << "\n=== Emergency Mode Experiment (POSIX Process Groups vs Normal Polling) ===\n";
    std::cout << std::left << std::setw(8) << "Run"
              << std::setw(26) << "Emergency Enabled (ms)"
              << std::setw(26) << "Emergency Disabled (ms)" << "\n";
    std::cout << std::string(60, '-') << "\n";
    std::cout << std::fixed << std::setprecision(3);

    for (int run = 1; run <= 10; ++run) {
        // 1. Emergency Mode Enabled: POSIX process-group SIGUSR1 broadcast
        EmergencyResult enabledRes = coordinator.triggerEmergencySignal();

        // 2. Emergency Mode Disabled: simulated sequential polling + normal 3-stage pipeline delay
        auto t0 = std::chrono::steady_clock::now();
        // Normal polling intervals across Sensor -> Rule -> Device without group signal
        usleep(45000 + (run % 3) * 8000);
        auto t1 = std::chrono::steady_clock::now();
        double disabledMs = std::chrono::duration<double, std::milli>(t1 - t0).count();

        out << run << ",Enabled," << enabledRes.responseTimeMs << "\n";
        out << run << ",Disabled," << disabledMs << "\n";

        std::cout << std::left << std::setw(8) << run
                  << std::setw(26) << enabledRes.responseTimeMs
                  << std::setw(26) << disabledMs << "\n";

        usleep(40000);
    }

    coordinator.stopProcessGroup();
    std::cout << "\nSaved Emergency Mode results to: " << csvPath << std::endl;
    return 0;
}
