#include "px4_config_loader.hpp"

#include <yaml-cpp/yaml.h>

namespace arch_nav_px4 {

Px4Config Px4ConfigLoader::load_from(const std::string& path) {
  const YAML::Node root = YAML::LoadFile(path);
  Px4Config config;

  config.target_system = root["target_system"].as<uint8_t>(1);

  if (root["topics"]) {
    const YAML::Node topics = root["topics"];
    auto get = [&](const std::string& key, const std::string& def) {
      return topics[key] ? topics[key].as<std::string>() : def;
    };
    config.topics.vehicle_local_position  = get("vehicle_local_position",  config.topics.vehicle_local_position);
    config.topics.vehicle_global_position = get("vehicle_global_position", config.topics.vehicle_global_position);
    config.topics.vehicle_status          = get("vehicle_status",          config.topics.vehicle_status);
    config.topics.trajectory_setpoint     = get("trajectory_setpoint",     config.topics.trajectory_setpoint);
    config.topics.vehicle_command         = get("vehicle_command",         config.topics.vehicle_command);
    config.topics.offboard_control_mode   = get("offboard_control_mode",   config.topics.offboard_control_mode);
  }

  return config;
}

}  // namespace arch_nav_px4
