#include <iostream>
#include <string>
#include <fcntl.h>
#include <unistd.h>
#include <ctime>
#include <cerrno>
#include <csignal>

volatile sig_atomic_t stopFlag = 0;

void handleSignal(int signal)
{
    stopFlag = 1;
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        std::cerr << "FIFO path missing!" << std::endl;
        return 1;
    }

    signal(SIGINT, handleSignal);
    signal(SIGTERM, handleSignal);
    signal(SIGPIPE, SIG_IGN);

    std::string fifoPath = argv[1];

    int fd = open(fifoPath.c_str(), O_WRONLY);

    if (fd == -1)
    {
        perror("FIFO open failed");
        return 1;
    }

    std::cout << "SensorWorker started."
              << std::endl;

    int sensorCount = 0;

    while (!stopFlag)
    {
        std::string type;
        std::string value;
        int id;

        switch (sensorCount % 3)
        {
            case 0:
                id = 1;
                type = "TEMPERATURE";
                value = "28.5";
                break;

            case 1:
                id = 2;
                type = "MOTION";
                value = "1";
                break;

            default:
                id = 3;
                type = "LIGHT";
                value = "450";
                break;
        }

        std::string message =
            std::to_string(id) + "," +
            type + "," +
            value + "," +
            std::to_string(time(nullptr)) + "\n";

        ssize_t written = write(
            fd, message.c_str(), message.size()
        );

        if (written == -1)
        {
            if (errno == EINTR && stopFlag)
                break;

            perror("FIFO write failed");
            close(fd);
            return 1;
        }

        std::cout << "Sent: " << message;

        sensorCount++;

        sleep(1);
    }

    close(fd);

    std::cout << "\nSensorWorker stopped safely."
              << std::endl;

    return 0;
}
