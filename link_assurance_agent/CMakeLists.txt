cmake_minimum_required(VERSION 3.8)
project(link_assurance_agent)

if(NOT CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
endif()

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(std_msgs REQUIRED)
find_package(diagnostic_updater REQUIRED)
find_package(link_assurance_msgs REQUIRED)
find_package(link_assurance_core REQUIRED)

add_executable(link_assurance_agent_node
  src/main.cpp
  src/link_assurance_agent_node.cpp
  src/os_telemetry_collector.cpp
)

target_include_directories(link_assurance_agent_node
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

ament_target_dependencies(link_assurance_agent_node
  rclcpp
  std_msgs
  diagnostic_updater
  link_assurance_msgs
  link_assurance_core
)

install(TARGETS link_assurance_agent_node
  DESTINATION lib/${PROJECT_NAME}
)

install(DIRECTORY include/
  DESTINATION include
)

if(BUILD_TESTING)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()
endif()

ament_package()
