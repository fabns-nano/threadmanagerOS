# cmake_minimum_required(VERSION 3.16)
# project(test_validations LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic)

# validations are at project-root/tests/validations
set(VALIDATIONS_DIR "${CMAKE_SOURCE_DIR}/tests/validations")

# generated proto headers live in top-level build/generated_protos
set(GENERATED_PROTO_DIR "${CMAKE_BINARY_DIR}/generated_protos")
set(PROJECT_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/include")

find_package(PkgConfig REQUIRED)
pkg_check_modules(GPIOD QUIET libgpiod)

find_package(Protobuf REQUIRED)
find_package(gRPC CONFIG REQUIRED)
# find_package(yaml-cpp CONFIG REQUIRED)

# choose canonical imported targets / fallbacks
if (TARGET gRPC::grpc++)
  set(_GRPC_TARGET gRPC::grpc++)
elseif (DEFINED GRPC_LIBRARIES)
  set(_GRPC_TARGET ${GRPC_LIBRARIES})
else()
  message(FATAL_ERROR "gRPC target not found.")
endif()

if (TARGET Protobuf::libprotobuf)
  set(_PROTOBUF_TARGET Protobuf::libprotobuf)
elseif (TARGET Protobuf::protobuf)
  set(_PROTOBUF_TARGET Protobuf::protobuf)
elseif (DEFINED Protobuf_LIBRARIES)
  set(_PROTOBUF_TARGET ${Protobuf_LIBRARIES})
else()
  message(FATAL_ERROR "Protobuf target not found.")
endif()

# if (TARGET yaml-cpp)
#   set(_YAMLCPP_TARGET yaml-cpp)
# elseif (TARGET yaml-cpp::yaml-cpp)
#   set(_YAMLCPP_TARGET yaml-cpp::yaml-cpp)
# elseif (TARGET YAML::YAML)
#   set(_YAMLCPP_TARGET YAML::YAML)
# else()
#   set(_YAMLCPP_TARGET yaml-cpp) # best-effort fallback
# endif()

if (GPIOD_FOUND)
  set(_GPIOD_INCLUDE ${GPIOD_INCLUDE_DIRS})
  set(_GPIOD_LIBS ${GPIOD_LIBRARIES})
  set(_GPIOD_CFLAGS ${GPIOD_CFLAGS_OTHER})
else()
  set(_GPIOD_INCLUDE "")
  set(_GPIOD_LIBS "")
  set(_GPIOD_CFLAGS "")
endif()

# Find validation sources (single-level)
file(GLOB VALIDATION_SOURCES CONFIGURE_DEPENDS "${VALIDATIONS_DIR}/*.cpp")

if (NOT VALIDATION_SOURCES)
  message(STATUS "No validation sources found in ${VALIDATIONS_DIR}.")
else()
  foreach(_src IN LISTS VALIDATION_SOURCES)
    get_filename_component(_exe_name ${_src} NAME_WE)
    message(STATUS "Adding validation executable: ${_exe_name} -> ${_src}")

    add_executable(${_exe_name} ${_src})

    # ensure generated headers are visible
    target_include_directories(${_exe_name} PRIVATE
      ${PROJECT_INCLUDE_DIR}
      ${GENERATED_PROTO_DIR}
      ${Protobuf_INCLUDE_DIRS}
      ${GRPC_INCLUDE_DIRS}
      ${_GPIOD_INCLUDE}
    )

    # link against proto_lib (must exist in top-level CMake), grpc/protobuf/yaml/gpiod
    target_link_libraries(${_exe_name} PRIVATE
      proto_lib               # contains compiled .pb.cc and .grpc.pb.cc
      ${_GRPC_TARGET}
      ${_PROTOBUF_TARGET}
      # ${_YAMLCPP_TARGET}
      ${_GPIOD_LIBS}
    )

    # ensure we build proto_lib first
    add_dependencies(${_exe_name} proto_lib)

    if (_GPIOD_CFLAGS)
      target_compile_options(${_exe_name} PRIVATE ${_GPIOD_CFLAGS})
    endif()

    # place executables in top-level build folder
    set_target_properties(${_exe_name} PROPERTIES
      RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    )
  endforeach()
endif()
