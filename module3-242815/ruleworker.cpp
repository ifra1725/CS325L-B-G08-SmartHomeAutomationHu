#include <iostream>
#include <sstream>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <cstdio>
#include <cmath>

int main()
{
    std::string event;

    if (!std::getline(std::cin, event))
        return 1;

    std::stringstream data(event);

    std::string id, type, value, timestamp;

    if (!std::getline(data, id, ',') ||
        !std::getline(data, type, ',') ||
        !std::getline(data, value, ',') ||
        !std::getline(data, timestamp) ||
        id.empty() || timestamp.empty())
    {
        std::cerr << "Invalid sensor format.\n";
        return 1;
    }

    double reading;

    try
    {
        size_t used;
        reading = std::stod(value, &used);

        if (used != value.size() ||
            !std::isfinite(reading))
            return 1;
    }
    catch (...)
    {
        std::cerr << "Invalid sensor value.\n";
        return 1;
    }

    std::cout << "Received: " << event << std::endl;

    if (type == "light" && reading < 30)
    {
        std::string command =
            "1,Living Room Light,ON,2\n";

        int fd = open("rule_to_device",
                      O_WRONLY | O_NONBLOCK);

        if (fd == -1)
        {
            perror("Device Manager unavailable");
            return 1;
        }

        bool sent = write(fd, command.c_str(),
                          command.size()) ==
                    static_cast<ssize_t>(command.size());

        close(fd);

        if (!sent)
            return 1;

        std::cout << "Command sent: " << command;
    }
    else
    {
        std::cout << "No matching rule.\n";
    }

    return 0;
}
