
#include <iostream>
#include <string>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <cstring>

int main(int argc, char *argv[])
{
    std::string command;

    std::cout << "Device Worker Process Started!" << std::endl;

    std::cout << "Child Process ID: "
              << getpid() << std::endl;

    if (argc > 1 && std::string(argv[1]) == "FIFO")
    {
        int readFd = open("rule_to_device", O_RDONLY);

        if (readFd == -1)
        {
            perror("FIFO read open failed");
            return 1;
        }

        char buffer[256] = {0};

        ssize_t bytesRead = read(
            readFd, buffer, sizeof(buffer) - 1
            );

        close(readFd);

        if (bytesRead > 0)
        {
            command = buffer;

            std::cout << "Command received through FIFO: "
                      << command << std::endl;

            int writeFd = open("device_to_rule", O_WRONLY);

            if (writeFd == -1)
            {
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
        if (std::getline(std::cin, command))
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
