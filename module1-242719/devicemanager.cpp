
#include "devicemanager.h"

DeviceManager::DeviceManager()
{
    pthread_mutex_init(&devicesMutex, nullptr);
}

DeviceManager::~DeviceManager()
{
    pthread_mutex_destroy(&devicesMutex);
}

Device* DeviceManager::getDevices()
{
    return devices;
}

std::string DeviceManager::getDeviceName(int index)
{
    std::string result;
    pthread_mutex_lock(&devicesMutex);
    if (index >= 0 && index < 5) {
        result = devices[index].name;
    }
    pthread_mutex_unlock(&devicesMutex);
    return result;
}

int DeviceManager::getActiveDevices()
{
    int count = 0;

    pthread_mutex_lock(&devicesMutex);
    for (int i = 0; i < 5; i++) {
        if (devices[i].status) {
            count++;
        }
    }
    pthread_mutex_unlock(&devicesMutex);

    return count;
}

void DeviceManager::setDeviceStatus(int index, bool status)
{
    pthread_mutex_lock(&devicesMutex);
    if (index >= 0 && index < 5) {
        devices[index].status = status;
    }
    pthread_mutex_unlock(&devicesMutex);
}

void DeviceManager::getDeviceSnapshot(bool outStatuses[5], int &outActiveCount)
{
    int count = 0;

    pthread_mutex_lock(&devicesMutex);
    for (int i = 0; i < 5; i++) {
        outStatuses[i] = devices[i].status;
        if (devices[i].status) {
            count++;
        }
    }
    pthread_mutex_unlock(&devicesMutex);

    outActiveCount = count;
}
