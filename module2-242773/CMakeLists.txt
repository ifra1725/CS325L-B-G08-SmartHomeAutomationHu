cmake_minimum_required(VERSION 3.16)

project(SensorNetwork)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Threads REQUIRED)

# M1-M6 backend executables
add_executable(sensor_parent src/main.cpp)
add_executable(sensor_worker worker/SensorWorker.cpp)

target_link_libraries(sensor_parent PRIVATE Threads::Threads)
target_link_libraries(sensor_worker PRIVATE Threads::Threads)

# M6: Banker's Safety and Deadlock Detection
add_executable(deadlock_analysis
    src/deadlock/DeadlockAnalysis.cpp
)

# M7: Qt GUI
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# Reusable dashboard widget library
add_library(SensorNetworkWidget STATIC
    gui/sensornetworkwidget.cpp
    gui/sensornetworkwidget.h
)

target_include_directories(SensorNetworkWidget
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/gui
)

target_link_libraries(SensorNetworkWidget
    PUBLIC Qt${QT_VERSION_MAJOR}::Widgets
)

# Standalone dashboard application
add_executable(sensor_dashboard
    gui/dashboard_main.cpp
)

target_link_libraries(sensor_dashboard
    PRIVATE SensorNetworkWidget Qt${QT_VERSION_MAJOR}::Widgets
)
