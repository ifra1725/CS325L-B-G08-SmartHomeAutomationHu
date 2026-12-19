#pragma once

#include <cctype>
#include <string>

// Module 2 sends uppercase types. Also accept older lowercase settings and events.
inline std::string upperSensorType(std::string type)
{
    for (char& ch : type)
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return type;
}
