#include "sim2d_ros2_control/sim2d_system_hardware.hpp"

#include "hardware_interface/types/hardware_interface_type_values.hpp"
#include "rclcpp/rclcpp.hpp"

namespace sim2d_ros2_control
{
CallbackReturn Sim2DSystemHardware::on_init(
  const hardware_interface::HardwareInfo & info)
{
  if (hardware_interface::SystemInterface::on_init(info) != CallbackReturn::SUCCESS)
  {
    return CallbackReturn::ERROR;
  }

  // Инициализируем переменные для хранения состояний
  hw_positions_.assign(info_.joints.size(), 0.0);
  hw_velocities_.assign(info_.joints.size(), 0.0);
  hw_commands_.assign(info_.joints.size(), 0.0);

  // Создаем узел ROS для коммуникации
  node_ = std::make_shared<rclcpp::Node>("sim2d_system_hardware");

  // Создаем паблишер для отправки команд симулятору
  cmd_vel_pub_ = node_->create_publisher<geometry_msgs::msg::Twist>("/sim_cmd_vel", 1);

  // Создаем сабскрайбер для получения одометрии от симулятора
  odom_sub_ = node_->create_subscription<nav_msgs::msg::Odometry>(
    "/simulator/localization", 1, std::bind(&Sim2DSystemHardware::odom_callback, this, std::placeholders::_1));

  RCLCPP_INFO(node_->get_logger(), "Sim2DSystemHardware initialized.");
  return CallbackReturn::SUCCESS;
}

std::vector<hardware_interface::StateInterface> Sim2DSystemHardware::export_state_interfaces()
{
  std::vector<hardware_interface::StateInterface> state_interfaces;
  for (uint i = 0; i < info_.joints.size(); i++)
  {
    state_interfaces.emplace_back(hardware_interface::StateInterface(
      info_.joints[i].name, hardware_interface::HW_IF_POSITION, &hw_positions_[i]));
    state_interfaces.emplace_back(hardware_interface::StateInterface(
      info_.joints[i].name, hardware_interface::HW_IF_VELOCITY, &hw_velocities_[i]));
  }

  return state_interfaces;
}

std::vector<hardware_interface::CommandInterface> Sim2DSystemHardware::export_command_interfaces()
{
  std::vector<hardware_interface::CommandInterface> command_interfaces;
  for (uint i = 0; i < info_.joints.size(); i++)
  {
    command_interfaces.emplace_back(hardware_interface::CommandInterface(
      info_.joints[i].name, hardware_interface::HW_IF_VELOCITY, &hw_commands_[i]));
  }

  return command_interfaces;
}

CallbackReturn Sim2DSystemHardware::on_activate(
  const rclcpp_lifecycle::State & /*previous_state*/)
{
  RCLCPP_INFO(node_->get_logger(), "Activating Sim2DSystemHardware");
  // Обнуляем команды при активации
  hw_commands_.assign(info_.joints.size(), 0.0);
  return CallbackReturn::SUCCESS;
}

CallbackReturn Sim2DSystemHardware::on_deactivate(
  const rclcpp_lifecycle::State & /*previous_state*/)
{
  RCLCPP_INFO(node_->get_logger(), "Deactivating Sim2DSystemHardware");
  return CallbackReturn::SUCCESS;
}

hardware_interface::return_type Sim2DSystemHardware::read(
  const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/)
{
  // В этом методе мы просто позволяем колбэку odom_callback обновлять
  // наши переменные hw_positions_ и hw_velocities_ асинхронно.
  // Для более сложной синхронизации можно использовать мьютексы.
  rclcpp::spin_some(node_);
  return hardware_interface::return_type::OK;
}

hardware_interface::return_type Sim2DSystemHardware::write(
  const rclcpp::Time & /*time*/, const rclcpp::Duration & /*period*/)
{
  // hw_commands_[0] - это linear_velocity_x
  // hw_commands_[1] - это angular_velocity_z
  auto twist_msg = std::make_unique<geometry_msgs::msg::Twist>();
  twist_msg->linear.x = hw_commands_[0];
  twist_msg->angular.z = hw_commands_[1];
  cmd_vel_pub_->publish(std::move(twist_msg));

  return hardware_interface::return_type::OK;
}

void Sim2DSystemHardware::odom_callback(const nav_msgs::msg::Odometry::SharedPtr msg)
{
    // Здесь мы могли бы извлекать позицию, но для Аккермана это нетривиально.
    // Оставим позиции нулями, так как forward_command_controller их не использует.
    // hw_positions_[0] = msg->pose.pose.position.x;
    // hw_positions_[1] = ...

    // Обновляем скорости, которые используются в state_interface
    hw_velocities_[0] = msg->twist.twist.linear.x;
    hw_velocities_[1] = msg->twist.twist.angular.z;
}

}  // namespace sim2d_ros2_control

#include "pluginlib/class_list_macros.hpp"

PLUGINLIB_EXPORT_CLASS(
  sim2d_ros2_control::Sim2DSystemHardware, hardware_interface::SystemInterface)

