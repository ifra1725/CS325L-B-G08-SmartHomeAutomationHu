cmake_minimum_required(VERSION 3.16)

project(SensorNetwork)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(sensor_parent src/main.cpp)

add_executable(sensor_worker worker/SensorWorker.cpp)
