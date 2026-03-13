#include <ament_index_cpp/get_package_share_directory.hpp>

#include "platform/driver_registry.hpp"
#include "px4_config_loader.hpp"
#include "px4_platform_driver.hpp"

namespace {

struct Px4DriverRegistration {
  Px4DriverRegistration() {
    arch_nav::platform::DriverRegistry::instance().register_driver(
        "px4",
        [](const std::string& config_path) {
          const auto path = config_path.empty()
              ? ament_index_cpp::get_package_share_directory("arch_nav_px4")
                    + "/config/px4_config.yaml"
              : config_path;

          auto config = arch_nav_px4::Px4ConfigLoader::load_from(path);
          return std::make_unique<arch_nav_px4::Px4PlatformDriver>(config);
        });
  }
};

static Px4DriverRegistration registration;

}  // namespace
