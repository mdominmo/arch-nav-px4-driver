#include "px4_platform_driver.hpp"

#include "dispatchers/px4/px4_command_dispatcher.hpp"
#include "listeners/px4/vehicle_global_position_listener.hpp"
#include "listeners/px4/vehicle_local_position_listener.hpp"
#include "listeners/px4/vehicle_status_listener.hpp"

namespace arch_nav_px4 {

struct Px4PlatformDriver::Internals {
  arch_nav::dispatchers::px4::Px4CommandDispatcher               dispatcher;
  std::unique_ptr<arch_nav::listeners::px4::VehicleLocalPositionListener>  local_pos;
  std::unique_ptr<arch_nav::listeners::px4::VehicleGlobalPositionListener> global_pos;
  std::unique_ptr<arch_nav::listeners::px4::VehicleStatusListener>         status;

  explicit Internals(rclcpp::Node& node, const Px4Config& config)
      : dispatcher(
            node,
            config.topics.trajectory_setpoint,
            config.topics.vehicle_command,
            config.topics.offboard_control_mode,
            config.target_system,
            rclcpp::QoS(10).best_effort())
  {}
};

Px4PlatformDriver::Px4PlatformDriver(const Px4Config& config)
    : config_(config)
    , node_(std::make_shared<rclcpp::Node>("arch_nav_px4"))
    , executor_()
    , internals_(std::make_unique<Internals>(*node_, config_))
{}

Px4PlatformDriver::~Px4PlatformDriver() {
  stop();
}

arch_nav::dispatchers::ICommandDispatcher& Px4PlatformDriver::dispatcher() {
  return internals_->dispatcher;
}

void Px4PlatformDriver::start(arch_nav::context::VehicleContext& context) {
  internals_->local_pos  = std::make_unique<arch_nav::listeners::px4::VehicleLocalPositionListener>(
      *node_, context, config_.topics.vehicle_local_position);
  internals_->global_pos = std::make_unique<arch_nav::listeners::px4::VehicleGlobalPositionListener>(
      *node_, context, config_.topics.vehicle_global_position);
  internals_->status     = std::make_unique<arch_nav::listeners::px4::VehicleStatusListener>(
      *node_, context, config_.topics.vehicle_status);

  executor_.add_node(node_);
  spin_thread_ = std::thread([this] { executor_.spin(); });
}

void Px4PlatformDriver::stop() {
  if (spin_thread_.joinable()) {
    executor_.cancel();
    spin_thread_.join();
  }
}

}  // namespace arch_nav_px4
