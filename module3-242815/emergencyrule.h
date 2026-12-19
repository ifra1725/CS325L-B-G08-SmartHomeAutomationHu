#pragma once

#include <string>
#include <cmath>
#include "sensortype.h"

inline bool isEmergencyReading(
    const std::string& type, double value)
{
    return upperSensorType(type) == "TEMPERATURE"
        && std::isfinite(value)
        && value >= 60.0;
}
