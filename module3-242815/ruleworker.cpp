#include <iostream>
#include <unistd.h>

int main()
{
    std::cout << "Rule Worker started." << std::endl;
    std::cout << "Worker PID: " << getpid() << std::endl;

    // Sample rule evaluation
    int temperature = 35;

    if (temperature > 30)
        std::cout << "Rule matched: Turn AC ON" << std::endl;
    else
        std::cout << "No rule matched." << std::endl;

    return 0;
}
