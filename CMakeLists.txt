cmake_minimum_required(VERSION 3.10)

project(firmware_controller VERSION 2.0
DESCRIPTION "Controller Firmware" LANGUAGES CXX)

# set cmake source dir as root folder
set(CMAKE_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR})

add_subdirectory(firmware_controller)

option(NAMO_ENUMERATIONS_ONLY "Build only enumerations" ON)

set(CMAKE_SYSTEM_NAME Linux)

set_target_properties(firmware_controller PROPERTIES
RUNTIME_OUTPUT_DIRECTORY "../../bin"
ARCHIVE_OUTPUT_DIRECTORY "../../lib"
LIBRARY_OUTPUT_DIRECTORY "../../lib"
)