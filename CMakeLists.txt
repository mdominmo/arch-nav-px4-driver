cmake_minimum_required(VERSION 3.8)
project(arch_nav_px4)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(arch-nav REQUIRED)
find_package(ament_index_cpp REQUIRED)
find_package(px4_msgs REQUIRED)
find_package(rclcpp REQUIRED)
find_package(yaml-cpp REQUIRED)

add_library(${PROJECT_NAME} SHARED
  src/adapters/px4/vehicle_local_position_adapter.cpp
  src/adapters/px4/vehicle_global_position_adapter.cpp
  src/adapters/px4/vehicle_status_adapter.cpp
  src/adapters/px4/trajectory_setpoint_adapter.cpp
  src/dispatchers/px4/px4_command_dispatcher.cpp
  src/listeners/px4/vehicle_local_position_listener.cpp
  src/listeners/px4/vehicle_global_position_listener.cpp
  src/listeners/px4/vehicle_status_listener.cpp
  src/px4_config_loader.cpp
  src/px4_platform_driver.cpp
  src/px4_registration.cpp
)
target_include_directories(${PROJECT_NAME} PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(${PROJECT_NAME} yaml-cpp)
ament_target_dependencies(${PROJECT_NAME}
  arch-nav
  ament_index_cpp
  px4_msgs
  rclcpp
)

if(BUILD_TESTING)
  find_package(ament_cmake_gtest REQUIRED)

  ament_add_gtest(test_vehicle_local_position_adapter
    test/unit/adapters/px4/test_vehicle_local_position_adapter.cpp
  )
  target_include_directories(test_vehicle_local_position_adapter PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_link_libraries(test_vehicle_local_position_adapter ${PROJECT_NAME})
  set_tests_properties(test_vehicle_local_position_adapter PROPERTIES LABELS "unit")

  ament_add_gtest(test_vehicle_global_position_adapter
    test/unit/adapters/px4/test_vehicle_global_position_adapter.cpp
  )
  target_include_directories(test_vehicle_global_position_adapter PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_link_libraries(test_vehicle_global_position_adapter ${PROJECT_NAME})
  set_tests_properties(test_vehicle_global_position_adapter PROPERTIES LABELS "unit")

  ament_add_gtest(test_vehicle_status_adapter
    test/unit/adapters/px4/test_vehicle_status_adapter.cpp
  )
  target_include_directories(test_vehicle_status_adapter PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_link_libraries(test_vehicle_status_adapter ${PROJECT_NAME})
  set_tests_properties(test_vehicle_status_adapter PROPERTIES LABELS "unit")

  ament_add_gtest(test_trajectory_setpoint_adapter
    test/unit/adapters/px4/test_trajectory_setpoint_adapter.cpp
  )
  target_include_directories(test_trajectory_setpoint_adapter PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  target_link_libraries(test_trajectory_setpoint_adapter ${PROJECT_NAME})
  set_tests_properties(test_trajectory_setpoint_adapter PROPERTIES LABELS "unit")

  ament_add_gtest(test_vehicle_local_position_listener_integration
    test/integration/listeners/px4/test_vehicle_local_position_listener_integration.cpp
  )
  target_include_directories(test_vehicle_local_position_listener_integration PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  ament_target_dependencies(test_vehicle_local_position_listener_integration rclcpp)
  target_link_libraries(test_vehicle_local_position_listener_integration ${PROJECT_NAME})
  set_tests_properties(test_vehicle_local_position_listener_integration PROPERTIES LABELS "integration")

  ament_add_gtest(test_vehicle_global_position_listener_integration
    test/integration/listeners/px4/test_vehicle_global_position_listener_integration.cpp
  )
  target_include_directories(test_vehicle_global_position_listener_integration PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  ament_target_dependencies(test_vehicle_global_position_listener_integration rclcpp)
  target_link_libraries(test_vehicle_global_position_listener_integration ${PROJECT_NAME})
  set_tests_properties(test_vehicle_global_position_listener_integration PROPERTIES LABELS "integration")

  ament_add_gtest(test_vehicle_status_listener_integration
    test/integration/listeners/px4/test_vehicle_status_listener_integration.cpp
  )
  target_include_directories(test_vehicle_status_listener_integration PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  ament_target_dependencies(test_vehicle_status_listener_integration rclcpp)
  target_link_libraries(test_vehicle_status_listener_integration ${PROJECT_NAME})
  set_tests_properties(test_vehicle_status_listener_integration PROPERTIES LABELS "integration")

  ament_add_gtest(test_px4_command_dispatcher_integration
    test/integration/dispatchers/px4/test_px4_command_dispatcher_integration.cpp
  )
  target_include_directories(test_px4_command_dispatcher_integration PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  ament_target_dependencies(test_px4_command_dispatcher_integration rclcpp)
  target_link_libraries(test_px4_command_dispatcher_integration ${PROJECT_NAME})
  set_tests_properties(test_px4_command_dispatcher_integration PROPERTIES LABELS "integration")

  ament_add_gtest(test_operational_controller_integration
    test/integration/core/controller/test_operational_controller_integration.cpp
  )
  target_include_directories(test_operational_controller_integration PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
  ament_target_dependencies(test_operational_controller_integration rclcpp)
  target_link_libraries(test_operational_controller_integration ${PROJECT_NAME})
  set_tests_properties(test_operational_controller_integration PROPERTIES LABELS "integration")
endif()

install(DIRECTORY include/
  DESTINATION include
)

install(DIRECTORY config/
  DESTINATION share/${PROJECT_NAME}/config
)

install(TARGETS ${PROJECT_NAME}
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

ament_export_include_directories(include)
ament_export_libraries(${PROJECT_NAME})
ament_export_dependencies(
  arch-nav
  ament_index_cpp
  px4_msgs
  rclcpp
)

ament_package()
