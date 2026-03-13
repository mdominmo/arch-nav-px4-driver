#ifndef ARCH_NAV_PX4__PX4_CONFIG_LOADER_HPP_
#define ARCH_NAV_PX4__PX4_CONFIG_LOADER_HPP_

#include <string>

#include "px4_config.hpp"

namespace arch_nav_px4 {

class Px4ConfigLoader {
 public:
  static Px4Config load_from(const std::string& path);
};

}  // namespace arch_nav_px4

#endif  // ARCH_NAV_PX4__PX4_CONFIG_LOADER_HPP_
