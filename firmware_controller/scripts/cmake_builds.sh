#!/usr/bin/env bash
# cmake_builds.sh: Creates build directories and configures CMake for Release and Debug builds.

# Check if we are in scripts directory
if [[ "$(basename "$PWD")" != "scripts" ]]; then
    echo "[ERROR] $PWD : Script must be run from the ~/thread_manager/scripts directory. Aborting."
    exit 1
fi

set -euo pipefail

# Directories
# RELEASE_DIR="./build-release"
DEBUG_DIR="./build-debug"
# PROTOC_INCLUDE="-I. -I/usr/include"
# PROTOC_RELATIVES="-I ../enumerations -I ../data_structures -I ../messages -I ../services"


# Compile Protocol Buffers -- DISABLED -- done by cmake
# echo "[+] Compiling Protocol Buffers from .proto files..."

# GRPC_PLUGIN_PATH=$(which grpc_cpp_plugin || true)

# if [[ -z "$GRPC_PLUGIN_PATH" ]]; then
#     echo "[ERROR] Compiling Protos: grpc_cpp_plugin not found in PATH. Aborting."
#     exit 1
# fi

# cd ../protobuf

# for dir in enumerations data_structures messages services tests; do
#     if [[ -d "$dir" ]]; then
#         cd $dir
#         echo "- Path " $PWD
#         find . -name "*.proto" | while read proto_file; do
#             echo "-- Compiling $proto_file ..."

# # export PATH=$PATH:/path/to/grpc_cpp_plugin/directory
#             if ! protoc $PROTOC_INCLUDE $PROTOC_RELATIVES --cpp_out=. --grpc_out=. --plugin=protoc-gen-grpc="$GRPC_PLUGIN_PATH" "$proto_file"; then
#                 echo -e "\n [ERROR] protoc Failed to compile $proto_file"
#                 exit 1
#             fi
#         done
#         cd ..
#     fi
# done

# echo "[+] Protocol Buffers compiled successfully."

cd ..

# rm -rf build-release build-de bug

# # Create directories
# if [[ -d "$RELEASE_DIR" || -d "$DEBUG_DIR" ]]; then
#     echo "[WARNING] Build directories already exist. Please remove them before running this script."
#     echo "[TIP] clean the build directories with: rm -rf $RELEASE_DIR $DEBUG_DIR"
#     exit 1
# fi

# mkdir -p "$RELEASE_DIR"
# mkdir -p "$DEBUG_DIR"

# echo "[+] Created directories: $RELEASE_DIR and $DEBUG_DIR"

# Run CMake in Debug directory
echo "[+] Configuring Debug build... (scripts/build_debug_config.log)" 
#cmake -S . -B $DEBUG_DIR -DCMAKE_BUILD_TYPE=Debug | tee scripts/build_debug_config.log
#cmake --build $DEBUG_DIR --config Debug --target ThreadManager -j$(nproc) | tee -a scripts/build_debug_config.log
#cmake --build $DEBUG_DIR --config Debug  -j$(nproc) | tee -a scripts/build_debug_config.log


# ----

# configure (keep your vcpkg toolchain if you use it)
cmake -S . -B "$DEBUG_DIR" -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_TOOLCHAIN_FILE=/home/frodo/vcpkg/scripts/buildsystems/vcpkg.cmake \
  | tee scripts/build_debug_config.log

# generate protos first (guarantees headers exist)
cmake --build "$DEBUG_DIR" --target generate_protos --parallel "$(nproc)" | tee -a scripts/build_debug_config.log

# now build everything
cmake --build "$DEBUG_DIR" --parallel "$(nproc)" | tee -a scripts/build_debug_config.log

# ----

# echo "Release build configured. To build the ELF binary, run:"
# echo "  cd .$RELEASE_DIR && make"

# Run CMake in Release directory
# echo "[+] Configuring Release build..."
# cmake -S . -B build-release | tee scripts/build_release_config.log
# cmake --build build-release -DCMAKE_BUILD_TYPE=Release --target ThreadManager # -j$(nproc)

echo "[+] Builds configured. To rebuild the ELF binary, run:"
echo "  cd .$DEBUG_DIR && make"



