cmake_minimum_required(VERSION 3.16)

project(SensorNetwork)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../module1-242719/build")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

add_executable(sensor_parent src/main.cpp)
add_executable(sensor_worker worker/SensorWorker.cpp)

target_link_libraries(sensor_parent Threads::Threads)
target_link_libraries(sensor_worker Threads::Threads)
# M6: Banker's Safety and Deadlock Detection
add_executable(deadlock_analysis
    src/deadlock/DeadlockAnalysis.cpp
)
