
#ifndef DEVICEMANAGER_H
#define DEVICEMANAGER_H

#include <string>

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

public:
    Device* getDevices();
    int getActiveDevices();
    void setDeviceStatus(int index, bool status);
};

#endif
