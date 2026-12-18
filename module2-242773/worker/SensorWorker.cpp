#include <iostream>
#include <unistd.h>

int main()
{
    std::cout << "SensorWorker child process started!"
              << std::endl;

    std::cout << "Sensor Network worker initialized."
              << std::endl;

    std::cout << "Worker process completed successfully."
              << std::endl;

    return 0;
}
