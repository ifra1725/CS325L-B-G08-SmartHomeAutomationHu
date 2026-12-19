cmake_minimum_required(VERSION 3.16)
project(SmartHomeAutomationHub VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Place all module executables and shared GUI binaries in one directory for IPC/FIFO discovery
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

add_subdirectory(module1-242719)
add_subdirectory(module2-242773)
add_subdirectory(module3-242815)
add_subdirectory(extra-feature)
add_subdirectory(app)
