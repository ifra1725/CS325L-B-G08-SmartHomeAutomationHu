set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
find_package(Threads REQUIRED)

add_executable(SmartHomeHub
    main.cpp
    mainwindow.h
    mainwindow.cpp
)

target_link_libraries(SmartHomeHub PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Threads::Threads
    DevicePanel
    SensorNetworkWidget
    RulePanel
    EmergencyCoordinator
)

add_dependencies(SmartHomeHub
    DeviceWorker
    sensor_parent
    sensor_worker
    RuleEngine
    RuleWorker
    EmergencyResponder
)
