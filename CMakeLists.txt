cmake_minimum_required(VERSION 3.10)

project(firmware_controller VERSION 2.0
DESCRIPTION "Controller Firmware" LANGUAGES CXX)

# set cmake source dir as root folder
set(CMAKE_SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER   aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)


add_subdirectory(firmware_controller)

option(NAMO_ENUMERATIONS_ONLY "Build only enumerations" ON)

set(CMAKE_SYSTEM_NAME Linux)

if(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
    set_target_properties(firmware_controller PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
    )
else()
    set_target_properties(firmware_controller PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/lib"
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/lib"
    )
endif()
# "label": "deploy-torizon-arm64",
#             "detail": "",
#             "hide": true,
#             "command": "sh",
#             "type": "process",
#             "args": [
#             "-c",
#             "cp ./firmware_controller/global_config.cfg ${workspaceFolder}/build-arm64/bin/global_config.cfg && rsync -P -av -e 'ssh -p ${config:torizon_debug_ssh_port} -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null' '${workspaceFolder}/build-arm64/bin/' '${config:torizon_run_as}@${config:torizon_ip}:${config:torizon_app_root}'"

