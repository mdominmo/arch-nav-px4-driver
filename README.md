# arch-nav-px4-driver

![License](https://img.shields.io/badge/license-Apache--2.0-blue.svg) ![Version](https://img.shields.io/badge/version-0.0.1-green.svg)

PX4 platform driver for the [arch-nav](https://github.com/mdominmo/arch-nav) navigation kernel. Implements `IPlatformDriver` to bridge arch-nav with PX4-based autopilots over ROS 2 and the [PX4-ROS 2 bridge](https://docs.px4.io/main/en/ros2/).

> [!NOTE]
> This repository also serves as the reference implementation for writing arch-nav drivers. See [Driver development](#driver-development) at the bottom.

---

## What it does

The driver is responsible for everything platform-specific:

- **Telemetry** — subscribes to PX4 uORB topics (local position, global position, vehicle status) and pushes updates into `VehicleContext` so the kernel always has current vehicle state.
- **Command dispatch** — implements `ICommandDispatcher` to translate kernel commands (arm, disarm, trajectory, land) into PX4 MAVLink commands and `TrajectorySetpoint` messages.
- **Offboard heartbeat** — publishes `OffboardControlMode` at 50 Hz on a dedicated callback group to keep the autopilot in OFFBOARD mode while an operation is active.
- **ROS 2 lifecycle** — manages its own `rclcpp::Node` and `MultiThreadedExecutor` internally. The kernel has zero ROS 2 dependency.
- **Self-registration** — registers itself into `DriverRegistry` before `main()` via a static initializer, so the kernel can instantiate it by name without the application knowing its internals.

---

## Architecture

```
arch-nav kernel
      │
      │  IPlatformDriver::start(VehicleContext&)
      │  ICommandDispatcher&
      ▼
Px4PlatformDriver
      │
      ├── rclcpp::Node  (owns node + MultiThreadedExecutor)
      │
      ├── Px4CommandDispatcher   ──► TrajectorySetpoint publisher
      │     ├── heartbeat_callback_group  (50 Hz OffboardControlMode)
      │     └── operation_callback_group  (trajectory / land timer)
      │
      ├── VehicleLocalPositionListener  ──► VehicleContext::update(Kinematics)
      ├── VehicleGlobalPositionListener ──► VehicleContext::update(GlobalPosition)
      └── VehicleStatusListener         ──► VehicleContext::update(VehicleStatus)
```

Two callback groups are required because the heartbeat timer must continue publishing while a trajectory or landing timer is also firing. A `SingleThreadedExecutor` would serialize these, breaking the offboard heartbeat during operations.

---

## Configuration

The driver reads a YAML config file. If `driver_config_path` is left empty in `navigation_config.yaml`, the driver resolves the default at `config/px4_config.yaml` inside this package.

```yaml
# px4_config.yaml

target_system: 1   # PX4 target system ID (1 for single vehicle)

topics:
  vehicle_local_position:  /px4_1/fmu/out/vehicle_local_position
  vehicle_global_position: /px4_1/fmu/out/vehicle_global_position
  vehicle_status:          /px4_1/fmu/out/vehicle_status
  trajectory_setpoint:     /px4_1/fmu/in/trajectory_setpoint
  vehicle_command:         /px4_1/fmu/in/vehicle_command
  offboard_control_mode:   /px4_1/fmu/in/offboard_control_mode
```

> [!TIP]
> For multi-vehicle setups, deploy one driver instance per vehicle with different `target_system` values and remapped topic namespaces.

---

## Usage

Add the driver as a dependency and link it with `--no-as-needed` so the static initializer that registers the driver runs at startup:

```cmake
find_package(arch_nav_px4 REQUIRED)

target_link_libraries(my_app
  arch-nav::arch-nav
  -Wl,--no-as-needed arch_nav_px4::arch_nav_px4 -Wl,--as-needed
)
```

Then in your application:

```cpp
#include "arch_nav.hpp"

// The "px4" driver is already registered — just name it in the config
auto system = arch_nav::ArchNav::create("/path/to/navigation_config.yaml");
system->api().arm();
system->api().takeoff(5.0);
```

> [!WARNING]
> Without `--no-as-needed` the linker omits the driver `.so` from `DT_NEEDED`. The dynamic linker never loads it, the static initializer never runs, and `DriverRegistry` throws `Driver not registered: 'px4'` at runtime.

---

## Driver development

This section describes the principles behind implementing a driver for arch-nav. Use this repository as the canonical reference.

### Contracts

A driver must fulfill two contracts defined by the kernel:

**`IPlatformDriver`** — lifecycle management.

```cpp
class IPlatformDriver {
 public:
  virtual dispatchers::ICommandDispatcher& dispatcher() = 0;
  virtual void start(context::VehicleContext& context) = 0;
  virtual void stop() = 0;
};
```

- `dispatcher()` is called during kernel construction, before `start()`. It must return a valid dispatcher immediately.
- `start()` receives the `VehicleContext`. This is where the driver subscribes to autopilot telemetry and begins forwarding state updates.
- `stop()` must cleanly shut down all background threads and timers before returning.

**`ICommandDispatcher`** — command translation.

```cpp
class ICommandDispatcher {
 public:
  virtual void execute_trajectory(
      std::vector<vehicle::TrajectoryPoint> trajectory,
      std::function<void()> on_complete) = 0;
  virtual void execute_arm() = 0;
  virtual void execute_disarm() = 0;
  virtual void execute_land(double descent_velocity) = 0;
  virtual void stop() = 0;
};
```

- `execute_trajectory()` receives a pre-planned trajectory from the kernel and must call `on_complete` when the last setpoint is reached.
- `execute_land()` sends a constant descent velocity to the autopilot continuously until `stop()` is called. **Do not stop on a timer.** Landing termination is detected by the kernel when the autopilot exits OFFBOARD mode.
- `stop()` cancels any active operation immediately.

### Telemetry

Inside `start()`, subscribe to your autopilot and push updates into `VehicleContext`:

```cpp
void MyDriver::start(arch_nav::context::VehicleContext& context) {
  autopilot.on_local_position([&context](auto msg) {
    context.update(convert_to_kinematics(msg));
  });
  autopilot.on_global_position([&context](auto msg) {
    context.update(convert_to_global_position(msg));
  });
  autopilot.on_vehicle_status([&context](auto msg) {
    context.update(convert_to_vehicle_status(msg));
  });
}
```

The kernel subscribes to `VehicleStatus` updates to transition between its internal states (disarmed → idle → running). Telemetry must be forwarded reliably for the state machine to work correctly.

### Self-registration

Create a dedicated translation unit with a static object whose constructor registers the driver factory:

```cpp
// my_driver_registration.cpp
#include "platform/driver_registry.hpp"
#include "my_driver.hpp"

namespace {
struct MyDriverRegistration {
  MyDriverRegistration() {
    arch_nav::platform::DriverRegistry::instance().register_driver(
        "my_driver",
        [](const std::string& config_path) -> std::unique_ptr<arch_nav::platform::IPlatformDriver> {
          auto config = MyConfigLoader::load_from(config_path);
          return std::make_unique<MyDriver>(config);
        });
  }
};
static MyDriverRegistration registration;
}
```

The string `"my_driver"` must match the `driver:` field in `navigation_config.yaml`.

---

## License

Apache 2.0 — see [LICENSE](LICENSE).
