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
# "label": "deploy-torizon-arm64",
#             "detail": "",
#             "hide": true,
#             "command": "sh",
#             "type": "process",
#             "args": [
#             "-c",
#             "cp ./firmware_controller/global_config.cfg ${workspaceFolder}/build-arm64/bin/global_config.cfg && rsync -P -av -e 'ssh -p ${config:torizon_debug_ssh_port} -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null' '${workspaceFolder}/build-arm64/bin/' '${config:torizon_run_as}@${config:torizon_ip}:${config:torizon_app_root}'"

