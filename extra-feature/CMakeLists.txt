find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(EmergencyResponder
    emergency_responder.cpp
)

add_library(EmergencyCoordinator STATIC
    emergency_coordinator.h
    emergency_coordinator.cpp
)
target_include_directories(EmergencyCoordinator PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(EmergencyCoordinator PUBLIC Qt${QT_VERSION_MAJOR}::Widgets)

add_executable(EmergencyBenchmark
    emergency_benchmark.cpp
)
target_link_libraries(EmergencyBenchmark PRIVATE EmergencyCoordinator Qt${QT_VERSION_MAJOR}::Widgets)
add_dependencies(EmergencyBenchmark EmergencyResponder)
