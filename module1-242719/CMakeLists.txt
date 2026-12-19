
cmake_minimum_required(VERSION 3.16)

project(SmartHomeGUI VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)
find_package(Threads REQUIRED)

add_library(DevicePanel STATIC
    devicemanager.h
    devicemanager.cpp
    devicemanagerwidget.h
    devicemanagerwidget.cpp
    scheduler.h
    scheduler.cpp
)

target_include_directories(DevicePanel PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(DevicePanel PUBLIC Qt${QT_VERSION_MAJOR}::Widgets Threads::Threads)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)

    qt_add_executable(SmartHomeGUI
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
    )

else()

    if(ANDROID)

        add_library(SmartHomeGUI SHARED
            ${PROJECT_SOURCES}
        )

    else()

        add_executable(SmartHomeGUI
            ${PROJECT_SOURCES}
        )

    endif()

endif()

target_link_libraries(SmartHomeGUI PRIVATE Qt${QT_VERSION_MAJOR}::Widgets Threads::Threads DevicePanel)

if(${QT_VERSION} VERSION_LESS 6.1.0)
    set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.SmartHomeGUI)
endif()

set_target_properties(SmartHomeGUI PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)

install(TARGETS SmartHomeGUI
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(SmartHomeGUI)
endif()

add_executable(DeviceWorker
    deviceworker.cpp
)

add_executable(SchedulingBenchmark
    benchmark_main.cpp
    scheduler.cpp
    scheduler.h
)
