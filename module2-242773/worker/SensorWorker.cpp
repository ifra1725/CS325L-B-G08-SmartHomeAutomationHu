#include <iostream>
#include <string>
#include <vector>
#include <fcntl.h>
#include <unistd.h>
#include <ctime>
#include <cerrno>

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cerr << "FIFO path missing!" << std::endl;
        return 1;
    }

    std::string fifoPath = argv[1];

    std::cout << "SensorWorker started." << std::endl;

    int fd = open(fifoPath.c_str(), O_WRONLY);

    if (fd == -1)
    {
        perror("FIFO open failed");
        return 1;
    }

    std::vector<std::string> readings = {
        "1,TEMPERATURE,28.5,",
        "2,MOTION,1,",
        "3,LIGHT,450,"
    };

    for (const auto& reading : readings)
    {
        std::string message =
            reading + std::to_string(time(nullptr)) + "\n";

        ssize_t written = write(
            fd, message.c_str(), message.size()
        );

        if (written != static_cast<ssize_t>(message.size()))
        {
            perror("FIFO write failed");
            close(fd);
            return 1;
        }

        std::cout << "Sent: " << message;
    }

    close(fd);

    std::cout << "SensorWorker finished." << std::endl;

    return 0;
}
