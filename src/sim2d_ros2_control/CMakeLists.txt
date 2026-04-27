cmake_minimum_required(VERSION 3.8)
project(sim2d_ros2_control)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(hardware_interface REQUIRED)
find_package(pluginlib REQUIRED)
find_package(ros2_control REQUIRED)
find_package(ros2_controllers REQUIRED)
find_package(geometry_msgs REQUIRED)
find_package(simulator2d_core REQUIRED)

add_library(sim2d_ros2_control_lib src/sim2d_system_hardware.cpp)
target_include_directories(sim2d_ros2_control_lib PUBLIC
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(sim2d_ros2_control_lib
  rclcpp::rclcpp
  hardware_interface::hardware_interface
  pluginlib::pluginlib
  simulator2d_core::simulator2d_core
)

install(TARGETS
  sim2d_ros2_control_lib
  ARCHIVE DESTINATION lib
  LIBRARY DESTINATION lib
  RUNTIME DESTINATION bin
)

install(
  DIRECTORY include/
  DESTINATION include
)

install(
    DIRECTORY urdf
    DESTINATION share/${PROJECT_NAME}/
)

install(
    DIRECTORY config
    DESTINATION share/${PROJECT_NAME}/
)

install(
    DIRECTORY launch
    DESTINATION share/${PROJECT_NAME}/
)

pluginlib_export_plugin_description_file(hardware_interface src/sim2d_ros2_control.xml)

ament_package()
