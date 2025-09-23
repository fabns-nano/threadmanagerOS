cmake_minimum_required(VERSION 3.16)
project(ThreadManager)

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

# Find required packages
find_package(Protobuf REQUIRED)
message(STATUS "Found Protobuf: ${Protobuf_VERSION}")
find_package(gRPC REQUIRED)
message(STATUS "Found gRPC: ${gRPC_VERSION}")
find_package(PkgConfig REQUIRED)
find_package(yaml-cpp REQUIRED)
message(STATUS "Found yaml-cpp: ${yaml-cpp_VERSION}")

# Find GPIO library (assuming libgpiod)
pkg_check_modules(GPIOD REQUIRED libgpiod)
pkg_check_modules(GRPC REQUIRED grpc++ grpc)


# Include directories
# include_directories(${CMAKE_SOURCE_DIR}/include)
# include_directories(${CMAKE_BINARY_DIR}/generated_protos)
            # # Function to recursively find all subdirectories
            # function(get_all_subdirectories result_var directory)
            #     file(GLOB_RECURSE all_files "${directory}/*")
            #     set(subdirs)
            #     foreach(file ${all_files})
            #         if(IS_DIRECTORY ${file})
            #             list(APPEND subdirs ${file})
            #         endif()
            #     endforeach()
            #     set(${result_var} ${subdirs} PARENT_SCOPE)
            # endfunction()

            # # Get all subdirectories in include/
            # get_all_subdirectories(INCLUDE_SUBDIRS ${CMAKE_SOURCE_DIR}/include)

            # # Include the main include directory and ALL its subdirectories
            # include_directories(${CMAKE_SOURCE_DIR}/include)
            # foreach(subdir ${INCLUDE_SUBDIRS})
            #     include_directories(${subdir})
            # endforeach()

            # # Include generated protobuf directories
            # include_directories(${CMAKE_BINARY_DIR}/generated_protos)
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
get_all_subdirectories(INCLUDE_SUBDIRS ${CMAKE_SOURCE_DIR}/include)

# Debug: Print what we found
message(STATUS "Main include directory: ${CMAKE_SOURCE_DIR}/include")
message(STATUS "Found include subdirectories:")
foreach(subdir ${INCLUDE_SUBDIRS})
    message(STATUS "  - ${subdir}")
endforeach()

# Include the main include directory and ALL its subdirectories
include_directories(${CMAKE_SOURCE_DIR}/include)
foreach(subdir ${INCLUDE_SUBDIRS})
    include_directories(${subdir})
endforeach()




# Collect all source files
file(GLOB_RECURSE SOURCES "${CMAKE_SOURCE_DIR}/src/*.cpp" "${CMAKE_SOURCE_DIR}/src/*.c")
file(GLOB_RECURSE HEADERS "${CMAKE_SOURCE_DIR}/include/*.h" "${CMAKE_SOURCE_DIR}/include/*.hpp")

# Initialize lists for generated files
set(ALL_GENERATED_SOURCES)
set(ALL_GENERATED_HEADERS)

# Define the protobuf directories (from script)
set(PROTO_DIRS "enumerations" "data_structures" "messages" "services") # "tests") # exclude tests when release

# Process each directory exactly like script
foreach(PROTO_DIR ${PROTO_DIRS})
    set(PROTO_DIR_PATH "${CMAKE_SOURCE_DIR}/protobuf/${PROTO_DIR}")
    
    # Check if directory exists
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
                    list(APPEND PROTO_PATHS --proto_path=${CMAKE_SOURCE_DIR}/protobuf/${OTHER_DIR})
                endif()
            endforeach()
            # Add current directory as "." (this avoids the shadowing issue)
            list(APPEND PROTO_PATHS --proto_path=.)
            
            # Create custom command that exactly replicates script
            # This compiles from within the source directory but outputs to generated_protos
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

# Create executable with all sources including generated ones
add_executable(${PROJECT_NAME}
    ${SOURCES}
    ${ALL_GENERATED_SOURCES}
)

# Copy config directory to build directory
# add_custom_command(TARGET ThreadManager POST_BUILD # if congig/ exists in root then its copied to build directory
#     COMMAND ${CMAKE_COMMAND} -E copy_directory
#     ${CMAKE_SOURCE_DIR}/config
#     ${CMAKE_BINARY_DIR}/config
#     COMMENT "Copying config directory to build directory"
# )

# Alternative: Create a symlink instead of copying (Linux/Mac only)
# add_custom_command(TARGET ThreadManager POST_BUILD
#     COMMAND ${CMAKE_COMMAND} -E create_symlink
#     ${CMAKE_SOURCE_DIR}/config
#     ${CMAKE_BINARY_DIR}/config
#     COMMENT "Creating symlink to config directory"
# )

# Make sure protobuf files are generated before building the executable
add_dependencies(${PROJECT_NAME} generate_protos)

# Add include directories for generated files (each subdirectory)
# foreach(PROTO_DIR ${PROTO_DIRS})
#     target_include_directories(${PROJECT_NAME} PRIVATE
#         ${CMAKE_BINARY_DIR}/generated_protos/${PROTO_DIR}
#     )
# endforeach()
# Add include directories for generated files (each subdirectory)
foreach(PROTO_DIR ${PROTO_DIRS})
    target_include_directories(ThreadManager PRIVATE
        ${CMAKE_BINARY_DIR}/generated_protos/${PROTO_DIR}
    )
endforeach()

# Add ALL include subdirectories to the target as well
target_include_directories(ThreadManager PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${INCLUDE_SUBDIRS}
)

# Link libraries using pkg-config results
target_link_libraries(${PROJECT_NAME}
    ${Protobuf_LIBRARIES}
    ${GRPC_LIBRARIES}
    ${GPIOD_LIBRARIES}
    yaml-cpp::yaml-cpp
)

# Include directories for all libraries
target_include_directories(${PROJECT_NAME} PRIVATE
    ${Protobuf_INCLUDE_DIRS}
    ${GRPC_INCLUDE_DIRS}
    ${GPIOD_INCLUDE_DIRS}
)

# Compiler flags for GPIO
target_compile_options(${PROJECT_NAME} PRIVATE
    ${GPIOD_CFLAGS_OTHER}
)

# Print information
# message(STATUS "Protobuf directories: ${PROTO_DIRS}")
# message(STATUS "Source files will be compiled from: ${CMAKE_SOURCE_DIR}/src/")
# message(STATUS "Headers will be included from: ${CMAKE_SOURCE_DIR}/include/")
# message(STATUS "Generated files will be placed in: ${CMAKE_BINARY_DIR}/generated_protos/")