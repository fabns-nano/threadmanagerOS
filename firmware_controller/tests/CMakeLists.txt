cmake_minimum_required(VERSION 3.15)
project(test_progs LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic -lprotobuf)

set(CMAKE_PREFIX_PATH "~/grpc" "~/grpc/third_party/protobuf" ${CMAKE_PREFIX_PATH})
set(SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../include")
set(PROTO_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../protobuf")
set(GRPC_DIR "~/grpc/cmake")


# Use pkg-config for Protobuf
find_package(PkgConfig REQUIRED)
pkg_check_modules(PROTOBUF REQUIRED protobuf)
include_directories(${PROTOBUF_INCLUDE_DIRS})
link_directories(${PROTOBUF_LIBRARY_DIRS})

# Use pkg-config for gRPC
pkg_check_modules(GRPC REQUIRED grpc++)
include_directories(${GRPC_INCLUDE_DIRS})
link_directories(${GRPC_LIBRARY_DIRS})

# Set paths to gRPC and Protobuf config files explicitly
# set(CMAKE_PREFIX_PATH "/home/mark956/grpc/cmake/build" ${CMAKE_PREFIX_PATH})
# set(Protobuf_DIR "/home/mark956/grpc/cmake/protobuf")  # Adjust path if needed


find_package(Protobuf REQUIRED)
find_package(gRPC CONFIG REQUIRED)

message(STATUS "gRPC include dirs: ${gRPC_INCLUDE_DIRS}")
message(STATUS "gRPC libraries: ${gRPC_LIBRARIES}")
message(STATUS "Protobuf include dirs: ${Protobuf_INCLUDE_DIRS}")
message(STATUS "Protobuf libraries: ${Protobuf_LIBRARIES}")

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS "${SRC_DIR}/*.cpp") # Collect *.cpp in /tests/src
file(GLOB_RECURSE PROTO_FILES CONFIGURE_DEPENDS "${PROTO_DIR}/*.proto")

if (PROTO_FILES)
#   message(STATUS "Proto files: ${PROTO_FILES}")
  protobuf_generate_cpp(PROTO_SRCS PROTO_HDRS ${PROTO_FILES})
  # grpc_generate_cpp is available when gRPC CMake package exposes it
  if (DEFINED grpc_generate_cpp)
    grpc_generate_cpp(GRPC_SRCS GRPC_HDRS ${PROTO_FILES})
  else()
    # Fallback: try invoking protoc+grpc_cpp_plugin manually
    message(STATUS "grpc_generate_cpp not provided by gRPC CMake. Using manual protoc fallback.")
    set(GRPC_SRCS "")
    set(GRPC_HDRS "")
    foreach(proto ${PROTO_FILES})
      get_filename_component(proto_name ${proto} NAME_WE)
      set(out_src "${CMAKE_CURRENT_BINARY_DIR}/${proto_name}.grpc.pb.cc")
      set(out_hdr "${CMAKE_CURRENT_BINARY_DIR}/${proto_name}.grpc.pb.h")
      add_custom_command(
        OUTPUT ${out_src} ${out_hdr}
        COMMAND ${Protobuf_PROTOC_EXECUTABLE}
               --plugin=protoc-gen-grpc=`which grpc_cpp_plugin`
               --grpc_out=${CMAKE_CURRENT_BINARY_DIR}
               -I ${PROTO_DIR}
               ${proto}
        DEPENDS ${proto}
      )
      list(APPEND GRPC_SRCS ${out_src})
      list(APPEND GRPC_HDRS ${out_hdr})
    endforeach()
  endif()
else()
  message(WARNING "No .proto files found in ${PROTO_DIR}")
  set(PROTO_SRCS "")
  set(PROTO_HDRS "")
  set(GRPC_SRCS "")
  set(GRPC_HDRS "")
endif()

# ---- Build proto library (if any generated or pre-generated sources)
# If already committed .pb.cc/.grpc.pb.cc inside protobuf/, can use the
# PROTO_COMMITTED option below to include them instead of generating.
option(PROTO_COMMITTED "Use pre-generated .pb.cc/.grpc.pb.cc inside protobuf/" OFF)

if (PROTO_COMMITTED)
  file(GLOB_RECURSE PREGEN_PROTO_SRCS CONFIGURE_DEPENDS "${PROTO_DIR}/*.pb.cc" "${PROTO_DIR}/*.grpc.pb.cc")
  list(APPEND PROTO_SRCS ${PREGEN_PROTO_SRCS})
endif()

if (PROTO_SRCS)
  add_library(proto_lib STATIC ${PROTO_SRCS} ${PROTO_HDRS} ${GRPC_SRCS} ${GRPC_HDRS})
  target_include_directories(proto_lib PUBLIC
    ${CMAKE_CURRENT_BINARY_DIR}  # generated headers
    ${Protobuf_INCLUDE_DIRS}
  )
  target_link_libraries(proto_lib PUBLIC ${Protobuf_LIBRARIES} gRPC::grpc++)
endif()

add_executable(
	grpc_server
    src/grpc_server.cpp
)
target_include_directories(grpc_server PRIVATE ${INCLUDE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(grpc_server PRIVATE proto_lib)
target_link_libraries(grpc_server PRIVATE gRPC::grpc++)
target_include_directories(grpc_server PRIVATE ${GPIOD_INCLUDE_DIRS})
target_link_libraries(grpc_server PRIVATE ${GPIOD_LIBRARIES})
target_compile_options(grpc_server PRIVATE ${GPIOD_CFLAGS_OTHER})

add_executable(
	grpc_client
	src/grpc_client.cpp
)
target_include_directories(grpc_client PRIVATE ${INCLUDE_DIR} ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(grpc_client PRIVATE proto_lib)
target_link_libraries(grpc_client PRIVATE gRPC::grpc++)
target_include_directories(grpc_client PRIVATE ${GPIOD_INCLUDE_DIRS})
target_link_libraries(grpc_client PRIVATE ${GPIOD_LIBRARIES})
target_compile_options(grpc_client PRIVATE ${GPIOD_CFLAGS_OTHER})