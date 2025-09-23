#cmake_minimum_required(VERSION 3.16)
#project(ThreadManager)

# Set default build type if not specified
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
    message(STATUS "Build type not specified, defaulting to Release")
endif()

# Debug configuration
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    message(STATUS "Configuring for DEBUG build")
    set(CMAKE_CXX_FLAGS_DEBUG "-g3 -O0 -fno-omit-frame-pointer -fsanitize=address -fsanitize=undefined")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -Wunused -Wformat=2 -Wcast-align -Wcast-qual")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -Wctor-dtor-privacy -Wdisabled-optimization")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -Winit-self -Wmissing-include-dirs -Woverloaded-virtual")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -Wredundant-decls -Wsign-promo -Wundef")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -rdynamic") # Better stack traces
    set(CMAKE_EXE_LINKER_FLAGS_DEBUG "-fsanitize=address -fsanitize=undefined")
    add_definitions(-DDEBUG -D_DEBUG)
    message(STATUS "Debug flags: ${CMAKE_CXX_FLAGS_DEBUG}")
endif()

# Release configuration  
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    message(STATUS "Configuring for RELEASE build")
    set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -march=native")
    set(CMAKE_EXE_LINKER_FLAGS_RELEASE "-s")
    message(STATUS "Release flags: ${CMAKE_CXX_FLAGS_RELEASE}")
endif()

# RelWithDebInfo configuration (useful for profiling)
if(CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
    message(STATUS "Configuring for RELEASE WITH DEBUG INFO build")
    set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "-O2 -g -DNDEBUG")
    message(STATUS "RelWithDebInfo flags: ${CMAKE_CXX_FLAGS_RELWITHDEBINFO}")
endif()

# Set C++ standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Create build and generated directories
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/generated_protos)

# vcpkg include (optional — you can remove and use -DCMAKE_TOOLCHAIN_FILE on cmake commandline)
#include(/home/frodo/vcpkg/scripts/buildsystems/vcpkg.cmake)

# ---------- packages ----------
find_package(Protobuf REQUIRED)
message(STATUS "Found Protobuf: ${Protobuf_VERSION}")
find_package(gRPC REQUIRED)
message(STATUS "Found gRPC: ${gRPC_VERSION}")
find_package(PkgConfig REQUIRED)
# find_package(yaml-cpp REQUIRED)
# message(STATUS "Found yaml-cpp: ${yaml-cpp_VERSION}")

# Find GPIO library (assuming libgpiod)
pkg_check_modules(GPIOD REQUIRED libgpiod)
pkg_check_modules(GRPC REQUIRED grpc++ grpc)

# Make the generated-protos dir visible globally
include_directories(${CMAKE_BINARY_DIR}/generated_protos)
include_directories(${CMAKE_BINARY_DIR}/generated_protos)

# Function to recursively find all subdirectories
function(get_all_subdirectories result_var directory)
    file(GLOB_RECURSE all_files "${directory}/*")
    set(subdirs)
    foreach(file ${all_files})
        if(IS_DIRECTORY ${file})
            list(APPEND subdirs ${file})
        endif()
    endforeach()
    set(${result_var} ${subdirs} PARENT_SCOPE)
endfunction()

# Get all subdirectories in include/
get_all_subdirectories(INCLUDE_SUBDIRS ${CMAKE_SOURCE_DIR}/firmware_controller/firmware_controller/include)

# Debug: Print what we found
message(STATUS "Main include directory: ${CMAKE_SOURCE_DIR}/firmware_controller/include")
message(STATUS "Found include subdirectories:")
foreach(subdir ${INCLUDE_SUBDIRS})
    message(STATUS "  - ${subdir}")
endforeach()

# Include the main include directory and ALL its subdirectories
include_directories(${CMAKE_SOURCE_DIR}/firmware_controller/include)
foreach(subdir ${INCLUDE_SUBDIRS})
    include_directories(${subdir})
endforeach()

# Collect all source files
file(GLOB_RECURSE SOURCES "${CMAKE_SOURCE_DIR}/firmware_controller/src/*.cpp" "${CMAKE_SOURCE_DIR}/firmware_controller/src/*.c")
file(GLOB_RECURSE HEADERS "${CMAKE_SOURCE_DIR}/firmware_controller/include/*.h" "${CMAKE_SOURCE_DIR}/firmware_controller/include/*.hpp")

# Initialize lists for generated files
set(ALL_GENERATED_SOURCES)
set(ALL_GENERATED_HEADERS)

# Define the protobuf directories (from script)
set(PROTO_DIRS "enumerations" "data_structures" "messages" "services")

# Process each directory exactly like script
foreach(PROTO_DIR ${PROTO_DIRS})
    set(PROTO_DIR_PATH "${CMAKE_SOURCE_DIR}/firmware_controller/protobuf/${PROTO_DIR}")
    
    if(EXISTS ${PROTO_DIR_PATH} AND IS_DIRECTORY ${PROTO_DIR_PATH})
        message(STATUS "Processing protobuf directory: ${PROTO_DIR}")
        
        # Create output directory in generated_protos
        file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/generated_protos/${PROTO_DIR})
        
        # Find all .proto files in this directory
        file(GLOB PROTO_FILES "${PROTO_DIR_PATH}/*.proto")
        
        foreach(PROTO_FILE ${PROTO_FILES})
            get_filename_component(PROTO_NAME ${PROTO_FILE} NAME_WE)
            get_filename_component(PROTO_FILENAME ${PROTO_FILE} NAME)
            
            # Define output files in the generated_protos directory
            set(PROTO_CC "${CMAKE_BINARY_DIR}/generated_protos/${PROTO_DIR}/${PROTO_NAME}.pb.cc")
            set(PROTO_H "${CMAKE_BINARY_DIR}/generated_protos/${PROTO_DIR}/${PROTO_NAME}.pb.h")
            set(GRPC_CC "${CMAKE_BINARY_DIR}/generated_protos/${PROTO_DIR}/${PROTO_NAME}.grpc.pb.cc")
            set(GRPC_H "${CMAKE_BINARY_DIR}/generated_protos/${PROTO_DIR}/${PROTO_NAME}.grpc.pb.h")
            
            # Add to the lists
            list(APPEND ALL_GENERATED_SOURCES ${PROTO_CC} ${GRPC_CC})
            list(APPEND ALL_GENERATED_HEADERS ${PROTO_H} ${GRPC_H})
            
            # Build proto_path list excluding the current directory to avoid shadowing
            set(PROTO_PATHS)
            foreach(OTHER_DIR ${PROTO_DIRS})
                if(NOT ${OTHER_DIR} STREQUAL ${PROTO_DIR})
                    list(APPEND PROTO_PATHS --proto_path=${CMAKE_SOURCE_DIR}/firmware_controller/protobuf/${OTHER_DIR})
                endif()
            endforeach()
            # Add current directory as "." (this avoids the shadowing issue)
            list(APPEND PROTO_PATHS --proto_path=.)
            
            # Create custom command that exactly replicates script
            add_custom_command(
                OUTPUT ${PROTO_CC} ${PROTO_H} ${GRPC_CC} ${GRPC_H}
                COMMAND ${CMAKE_COMMAND} -E echo "Compiling ${PROTO_FILENAME} in ${PROTO_DIR}..."
                COMMAND ${Protobuf_PROTOC_EXECUTABLE}
                    --cpp_out=${CMAKE_BINARY_DIR}/generated_protos/${PROTO_DIR}
                    --grpc_out=${CMAKE_BINARY_DIR}/generated_protos/${PROTO_DIR}
                    --plugin=protoc-gen-grpc=$<TARGET_FILE:gRPC::grpc_cpp_plugin>
                    ${PROTO_PATHS}
                    ${PROTO_FILENAME}
                WORKING_DIRECTORY ${PROTO_DIR_PATH}
                DEPENDS ${PROTO_FILE}
                COMMENT "Generating protobuf and gRPC files for ${PROTO_DIR}/${PROTO_FILENAME}"
                VERBATIM
            )
        endforeach()
    endif()
endforeach()

# Create a custom target for all generated files
add_custom_target(generate_protos
    DEPENDS ${ALL_GENERATED_SOURCES} ${ALL_GENERATED_HEADERS}
    COMMENT "Generating all protobuf and gRPC files"
)

# --- Build a proto library from generated sources (or pre-generated files) ---
# Ensure each generated_protos subdirectory is on the include path so generated
# files that do `#include "SomeImportedProto.pb.h"` are found.
set(GENERATED_PROTO_SUBDIRS)
foreach(_pd ${PROTO_DIRS})
    list(APPEND GENERATED_PROTO_SUBDIRS "${CMAKE_BINARY_DIR}/generated_protos/${_pd}")
endforeach()

if(ALL_GENERATED_SOURCES)
    add_library(proto_lib STATIC ${ALL_GENERATED_SOURCES} ${ALL_GENERATED_HEADERS})

    # expose all generated-proto subdirs and protobuf includes
    target_include_directories(proto_lib PUBLIC
        ${CMAKE_BINARY_DIR}/generated_protos
        ${GENERATED_PROTO_SUBDIRS}   # <-- important: adds enumerations/, data_structures/, ...
        ${Protobuf_INCLUDE_DIRS}
    )

    # ensure generation happens before compiling the library
    add_dependencies(proto_lib generate_protos)

    # link proto_lib to protobuf and grpc so symbols are resolved
    target_link_libraries(proto_lib PUBLIC
        ${Protobuf_LIBRARIES}
        gRPC::grpc++
    )
    set_target_properties(proto_lib PROPERTIES POSITION_INDEPENDENT_CODE ON)
else()
    # Fallback: if pre-generated pb sources exist in source tree (protobuf/tests)
    file(GLOB PREGEN_PROTO_SRCS "${CMAKE_SOURCE_DIR}/firmware_controller/protobuf/tests/*.pb.cc" "${CMAKE_SOURCE_DIR}/firmware_controller/protobuf/tests/*.grpc.pb.cc")
    if(PREGEN_PROTO_SRCS)
        add_library(proto_lib STATIC ${PREGEN_PROTO_SRCS})
        target_include_directories(proto_lib PUBLIC
            ${CMAKE_SOURCE_DIR}/firmware_controller/protobuf/tests
            ${CMAKE_BINARY_DIR}/generated_protos
            ${GENERATED_PROTO_SUBDIRS}
            ${Protobuf_INCLUDE_DIRS}
        )
        target_link_libraries(proto_lib PUBLIC
            ${Protobuf_LIBRARIES}
            gRPC::grpc++
        )
        set_target_properties(proto_lib PROPERTIES POSITION_INDEPENDENT_CODE ON)
    else()
        message(WARNING "No generated proto sources and no pre-generated sources detected. proto_lib will not be created.")
    endif()
endif()

# Also add generated subdirs to global include search (helps other targets too)
foreach(_incdir IN LISTS GENERATED_PROTO_SUBDIRS)
    include_directories(${_incdir})
endforeach()


# Create executable with all sources including generated ones
add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${ALL_GENERATED_SOURCES}
)

# Make sure protobuf files are generated before building the executable
add_dependencies(${PROJECT_NAME} generate_protos)

# Link ThreadManager using keyword-style signature (consistent)
target_link_libraries(${PROJECT_NAME} PRIVATE
    ${Protobuf_LIBRARIES}
    ${GRPC_LIBRARIES}
    ${GPIOD_LIBRARIES}
    # yaml-cpp
)

# If proto_lib exists, link ThreadManager to it (still keyword form)
if(TARGET proto_lib)
    target_link_libraries(${PROJECT_NAME} PRIVATE proto_lib)
endif()

# Add include directories for generated files (each subdirectory)
foreach(PROTO_DIR ${PROTO_DIRS})
    target_include_directories(${PROJECT_NAME} PRIVATE
        ${CMAKE_BINARY_DIR}/generated_protos/${PROTO_DIR}
    )
endforeach()

# Add ALL include subdirectories to the target as well
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/firmware_controller/include
    ${INCLUDE_SUBDIRS}
)

# Include directories for external libs (pkg-config)
target_include_directories(${PROJECT_NAME} PRIVATE
    ${Protobuf_INCLUDE_DIRS}
    ${GRPC_INCLUDE_DIRS}
    ${GPIOD_INCLUDE_DIRS}
)

# Compiler flags for GPIO
target_compile_options(${PROJECT_NAME} PRIVATE
    ${GPIOD_CFLAGS_OTHER}
)

# After all the global setup (packages, generated_protos target, includes, etc.)
add_subdirectory(tests)
