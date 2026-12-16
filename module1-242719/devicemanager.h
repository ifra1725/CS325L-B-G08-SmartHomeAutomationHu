
#ifndef DEVICEMANAGER_H
#define DEVICEMANAGER_H

#include <string>
#include <pthread.h>

struct Device {
    std::string name;
    bool status;
};

class DeviceManager
{
private:
    Device devices[5] = {
        {"Living Room Light", false},
        {"Bedroom Light", false},
        {"Smart Fan", false},
        {"Air Conditioner", false},
        {"Smart Door Lock", false}
    };
    pthread_mutex_t devicesMutex{};

public:
    DeviceManager();
    ~DeviceManager();

    Device* getDevices();
    std::string getDeviceName(int index);
    int getActiveDevices();
    void setDeviceStatus(int index, bool status);
    void getDeviceSnapshot(bool outStatuses[5], int &outActiveCount);
};

#endif
