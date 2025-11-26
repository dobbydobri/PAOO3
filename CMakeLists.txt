# Minimum CMake version required
cmake_minimum_required(VERSION 3.10)

# Project name and version
project(ThreadingSmartPointers VERSION 1.0)

# Specify C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# Enable compiler warnings
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -pedantic")

# Include directories
include_directories(${PROJECT_SOURCE_DIR}/src)

# Find threads package (required for std::thread)
find_package(Threads REQUIRED)

# Collect all source files
set(SOURCES
    src/Logger.cpp
    src/DatabaseCache.cpp
    src/FileProcessor.cpp
    src/main.cpp
)

# Create the executable
add_executable(threading_app ${SOURCES})

# Link thread library
target_link_libraries(threading_app Threads::Threads)

# Place executable in project root
set_target_properties(threading_app PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}
)

# Configuration info
message(STATUS "Configuring Threading & Smart Pointers project...")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Executable: threading_app")