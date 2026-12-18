cmake_minimum_required(VERSION 3.16)

project(RuleEngine LANGUAGES CXX)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../module1-242719/build")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(RuleEngine main.cpp)
add_executable(RuleWorker ruleworker.cpp)
# M4: POSIX threads
find_package(Threads REQUIRED)
target_link_libraries(RuleEngine PRIVATE Threads::Threads)
add_executable(PageReplacement page_replacement.cpp)

include(M7.cmake)
