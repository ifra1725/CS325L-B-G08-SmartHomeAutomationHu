
#include "devicemanager.h"

Device* DeviceManager::getDevices()
{
    return devices;
}

int DeviceManager::getActiveDevices()
{
    int count = 0;

    for (int i = 0; i < 5; i++) {
        if (devices[i].status) {
            count++;
        }
    }

    return count;
}

void DeviceManager::setDeviceStatus(int index, bool status)
{
    if (index >= 0 && index < 5) {
        devices[index].status = status;
    }
}
