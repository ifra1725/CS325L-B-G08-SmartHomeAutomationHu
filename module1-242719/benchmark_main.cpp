#include "scheduler.h"

#include <iostream>
#include <string>
#include <vector>

int main(int argc, char *argv[])
{
    std::string csvPath = "graphs/device_scheduling_results.csv";
    if (argc > 1) {
        csvPath = argv[1];
    }

    std::vector<int> taskCounts = {5, 10, 20, 40, 80};
    if (!TaskScheduler::exportComparisonCsv(csvPath, taskCounts)) {
        std::cerr << "Failed to write CSV to: " << csvPath << std::endl;
        return 1;
    }

    std::cout << "\nSaved scheduling experiment data to: " << csvPath << std::endl;
    return 0;
}
