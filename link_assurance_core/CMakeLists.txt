cmake_minimum_required(VERSION 3.8)
project(link_assurance_core)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(link_assurance_msgs REQUIRED)
find_package(diagnostic_updater REQUIRED)
find_package(diagnostic_msgs REQUIRED)

add_library(${PROJECT_NAME}
  src/qos_event_monitor.cpp
  src/rtt_probe_manager.cpp
  src/rolling_statistics.cpp
  src/link_state_estimator.cpp
  src/diagnostics_helpers.cpp
)

target_include_directories(${PROJECT_NAME}
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

ament_target_dependencies(${PROJECT_NAME}
  rclcpp
  link_assurance_msgs
  diagnostic_updater
  diagnostic_msgs
)

install(
  TARGETS ${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

install(
  DIRECTORY include/
  DESTINATION include
)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)
  find_package(ament_lint_auto REQUIRED)
  ament_lint_auto_find_test_dependencies()

  ament_add_gtest(${PROJECT_NAME}_rolling_statistics_test
    test/test_rolling_statistics.cpp
  )
  target_include_directories(${PROJECT_NAME}_rolling_statistics_test PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
  )
  target_link_libraries(${PROJECT_NAME}_rolling_statistics_test ${PROJECT_NAME})

  ament_add_gtest(${PROJECT_NAME}_rtt_probe_manager_test
    test/test_rtt_probe_manager.cpp
  )
  target_include_directories(${PROJECT_NAME}_rtt_probe_manager_test PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
  )
  target_link_libraries(${PROJECT_NAME}_rtt_probe_manager_test ${PROJECT_NAME})

  ament_add_gtest(${PROJECT_NAME}_link_state_estimator_test
    test/test_link_state_estimator.cpp
  )
  target_include_directories(${PROJECT_NAME}_link_state_estimator_test PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
  )
  target_link_libraries(${PROJECT_NAME}_link_state_estimator_test ${PROJECT_NAME})

  ament_add_gtest(${PROJECT_NAME}_diagnostics_helpers_test
    test/test_diagnostics_helpers.cpp
  )
  target_include_directories(${PROJECT_NAME}_diagnostics_helpers_test PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
  )
  target_link_libraries(${PROJECT_NAME}_diagnostics_helpers_test ${PROJECT_NAME})
endif()

ament_export_include_directories(include)
ament_export_libraries(${PROJECT_NAME})
ament_export_dependencies(rclcpp link_assurance_msgs diagnostic_updater diagnostic_msgs)

ament_package()
