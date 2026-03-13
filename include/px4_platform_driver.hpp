#ifndef ARCH_NAV_PX4__PX4_PLATFORM_DRIVER_HPP_
#define ARCH_NAV_PX4__PX4_PLATFORM_DRIVER_HPP_

#include <memory>
#include <thread>

#include "rclcpp/rclcpp.hpp"
#include "platform/i_platform_driver.hpp"
#include "px4_config.hpp"

namespace arch_nav_px4 {

class Px4PlatformDriver : public arch_nav::platform::IPlatformDriver {
 public:
  explicit Px4PlatformDriver(const Px4Config& config);
  ~Px4PlatformDriver() override;

  arch_nav::dispatchers::ICommandDispatcher& dispatcher() override;

  void start(arch_nav::context::VehicleContext& context) override;

  void stop() override;

 private:
  Px4Config config_;

  rclcpp::Node::SharedPtr                   node_;
  rclcpp::executors::MultiThreadedExecutor  executor_;
  std::thread                               spin_thread_;

  struct Internals;
  std::unique_ptr<Internals> internals_;
};

}  // namespace arch_nav_px4

#endif  // ARCH_NAV_PX4__PX4_PLATFORM_DRIVER_HPP_
