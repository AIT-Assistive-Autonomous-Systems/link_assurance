cmake_minimum_required(VERSION 3.8)
project(link_assurance_bt)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(ament_index_cpp REQUIRED)
find_package(rclcpp REQUIRED)
find_package(behaviortree_cpp REQUIRED)
find_package(nav2_behavior_tree REQUIRED)
find_package(link_assurance_msgs REQUIRED)
find_package(std_msgs REQUIRED)

set(dependencies
  ament_index_cpp
  rclcpp
  behaviortree_cpp
  nav2_behavior_tree
  link_assurance_msgs
  std_msgs
)

add_library(${PROJECT_NAME}_plugins SHARED
  src/link_health_helpers.cpp
  src/link_health_subscriber_base.cpp
  plugins/condition/is_link_connected_condition.cpp
  plugins/condition/is_link_degraded_condition.cpp
  plugins/condition/is_link_degraded_or_lost_condition.cpp
  plugins/action/get_link_assurance_status_action.cpp
  src/bt_plugin_registration.cpp
)

target_include_directories(${PROJECT_NAME}_plugins
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

ament_target_dependencies(${PROJECT_NAME}_plugins ${dependencies})

install(
  TARGETS ${PROJECT_NAME}_plugins
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

install(
  DIRECTORY include/
  DESTINATION include
)

install(
  DIRECTORY behavior_trees params
  DESTINATION share/${PROJECT_NAME}
)

# Standalone BT showcase executable
add_executable(bt_showcase_node src/bt_showcase_node.cpp)
target_include_directories(bt_showcase_node PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(bt_showcase_node ${PROJECT_NAME}_plugins)
ament_target_dependencies(bt_showcase_node ${dependencies})

install(
  TARGETS bt_showcase_node
  RUNTIME DESTINATION lib/${PROJECT_NAME}
)

install(
  FILES plugin.xml
  DESTINATION share/${PROJECT_NAME}
)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()

  ament_add_gtest(test_link_health_helpers test/utils/test_link_health_helpers.cpp)
  target_include_directories(test_link_health_helpers PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
  )
  target_link_libraries(test_link_health_helpers ${PROJECT_NAME}_plugins)

  ament_add_gtest(test_stale_handling test/utils/test_stale_handling.cpp)
  target_include_directories(test_stale_handling PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
  )
  target_link_libraries(test_stale_handling ${PROJECT_NAME}_plugins)
  ament_target_dependencies(test_stale_handling rclcpp link_assurance_msgs)
endif()

ament_export_include_directories(include)
ament_export_libraries(${PROJECT_NAME}_plugins)
ament_export_dependencies(${dependencies})

ament_package()
