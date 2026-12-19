#pragma once

#include <string>
#include <cmath>
#include <fstream>
#include "sensortype.h"

// A cleared or replaced session cancels a pending command without a device error.
constexpr int emergencyCancelled = 2;

inline std::string currentEmergencySession()
{
    std::ifstream state("emergency-state.txt");
    std::string session;
    if (!(state >> session) || session == "OFF")
        return {};
    return session;
}

inline bool isEmergencyReading(
    const std::string& type, double value)
{
    return upperSensorType(type) == "TEMPERATURE"
        && std::isfinite(value)
        && value >= 60.0;
}
