# Airball-Map

Airball-Map is an in-development drone, wearable backpack dock computer, and AR-glasses mapping system.

The earlier Go project is **behavioral reference material**, not a file-by-file translation requirement. This repository is a C++20 implementation organized around three device roles. Hardware is still evolving, so board-specific pins and vendor drivers are intentionally left behind adapters.

## Three components

- **airball_drone** — aircraft-side companion scaffold for autopilot telemetry, mission status, and forwarding sensor feeds. Flight stabilization and motor control remain with a dedicated autopilot.
- **airball_dock** — backpack computer scaffold for launch workflow coordination, four folding-panel status, status lighting, front display, mapper coordination, and glasses connection.
- **airball_glasses** — AR client scaffold for receiving minimap frames and rendering tracked objects.

## Dock lighting

- Blue solid: packed / standby.
- Orange flashing: launch workflow, panel movement, aircraft-clearance confirmation, and readiness validation.
- Green solid: aircraft confirmed clear, panels closed and locked, mapper healthy, glasses connected, and minimap successfully streaming.
- Red flashing: fault or safety interlock failure.

The GUI uses an icon-first layout: prominent overall status, aircraft/dock/mapper/glasses cards, a minimap canvas, and a visual launch sequence. It is not a wall of telemetry rows.

## Build

Requires CMake 3.20+ and a C++20 compiler.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

If Qt 6 Widgets is installed, CMake also builds `airball_console` and `airball_glasses_preview`. Without Qt, the core and component scaffolds still build.

## Development status

This is an early software foundation. The application currently has no real flight-controller, LiDAR, thermal-camera, panel-actuator, LED-strip, display, wireless, or glasses SDK drivers. The GUI intentionally shows development/disconnected states rather than pretending hardware is present.

See `docs/ARCHITECTURE.md`, `docs/GUI.md`, `docs/SAFETY.md`, and `docs/HARDWARE_BRINGUP.md`.

## Safety

This software is not flight-certified. Real flight control must remain under a separately configured autopilot with independently validated arming checks, stabilization, geofencing, and failsafes. Never connect unverified application code to live propellers.
