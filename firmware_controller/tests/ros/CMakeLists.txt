cmake_minimum_required(VERSION 3.0.2)
project(thread_manager_ros)

add_compile_options(-std=c++11)

find_package(catkin REQUIRED COMPONENTS
  roscpp
)

catkin_package(
  INCLUDE_DIRS include
  LIBRARIES thread_manager_ros
  CATKIN_DEPENDS roscpp
)

include_directories(
  include
  ${catkin_INCLUDE_DIRS}
)

add_library(thread_manager_ros
  source/thread_manager.cpp
)

target_link_libraries(thread_manager_ros
  ${catkin_LIBRARIES}
  pthread
)

add_executable(thread_manager_node
  source/main.cpp
)

target_link_libraries(thread_manager_node
  thread_manager_ros
)

install(TARGETS thread_manager_ros thread_manager_node
  ARCHIVE DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION}
  LIBRARY DESTINATION ${CATKIN_PACKAGE_LIB_DESTINATION}
  RUNTIME DESTINATION ${CATKIN_PACKAGE_BIN_DESTINATION}
)

install(DIRECTORY include/${PROJECT_NAME}/
  DESTINATION ${CATKIN_PACKAGE_INCLUDE_DESTINATION}
)
