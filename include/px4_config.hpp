#ifndef ARCH_NAV_PX4__PX4_CONFIG_HPP_
#define ARCH_NAV_PX4__PX4_CONFIG_HPP_

#include <cstdint>

#include "config/topics_config.hpp"

namespace arch_nav_px4 {

struct Px4Config {
  arch_nav::config::TopicsConfig topics;
  uint8_t                        target_system{1};
};

}  // namespace arch_nav_px4

#endif  // ARCH_NAV_PX4__PX4_CONFIG_HPP_
