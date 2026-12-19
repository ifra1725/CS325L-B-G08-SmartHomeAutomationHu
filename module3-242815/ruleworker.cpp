#include <iostream>
#include <sstream>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <cstdio>
#include <cmath>
#include "sensortype.h"
#include "emergencyrule.h"

int main(int argc, char* argv[])
{
    // Rule configuration comes from the parent's shared rule list.
    // Defaults preserve the original standalone M2 worker behavior.
    if (argc != 1 && argc != 4 && argc != 5)
        return 1;
    const std::string ruleType = argc >= 4 ? upperSensorType(argv[1]) : "LIGHT";
    const std::string limit = argc >= 4 ? argv[2] : "30";
    std::string command = argc >= 4 ? argv[3] : "1,Living Room Light,ON,2";
    const bool emergency = ruleType == "EMERGENCY_TEMPERATURE";
    if (emergency != (argc == 5))
        return 1;
    command += '\n';

    std::string event;
    if (!std::getline(std::cin, event))
        return 1;
    std::stringstream data(event);
    std::string id, type, value, timestamp;
    if (!std::getline(data, id, ',') ||
        !std::getline(data, type, ',') ||
        !std::getline(data, value, ',') ||
        !std::getline(data, timestamp) ||
        id.empty() || type.empty() || timestamp.empty() ||
        timestamp.find(',') != std::string::npos)
    {
        std::cerr << "Invalid sensor format.\n";
        return 1;
    }

    type = upperSensorType(type);
    double reading, threshold;
    try
    {
        size_t used;
        reading = std::stod(value, &used);
        if (used != value.size() || !std::isfinite(reading))
            return 1;
        threshold = std::stod(limit, &used);
        if (used != limit.size() || !std::isfinite(threshold))
            return 1;
    }
    catch (...)
    {
        std::cerr << "Invalid sensor value or rule threshold.\n";
        return 1;
    }

    std::cout << "Received: " << event << std::endl;
    const bool matches = type == "LIGHT"
        ? reading < threshold
        : reading > threshold;

    const bool emergencyMatch =
        emergency
        && type == "TEMPERATURE"
        && reading >= threshold;

    if (emergencyMatch || (type == ruleType && matches))
    {
        int fd = open("rule_to_device", O_WRONLY | O_NONBLOCK);
        if (fd == -1)
        {
            perror("Device Manager unavailable");
            return 1;
        }
        // The GUI can clear or replace the session while this worker starts.
        if (emergency && (!argv[4][0] || currentEmergencySession() != argv[4]))
        {
            close(fd);
            return emergencyCancelled;
        }
        bool sent = write(fd, command.c_str(), command.size()) ==
                    static_cast<ssize_t>(command.size());
        close(fd);
        if (!sent)
            return 1;
        std::cout << "Command sent: " << command;
    }
    else
        std::cout << "No matching rule.\n";
    return 0;
}
