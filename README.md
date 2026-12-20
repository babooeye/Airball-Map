# Airball-Map

Airball-Map is an in-development drone, wearable dock computer, and AR-glasses mapping system.

This repository starts with a hardware-independent C++20 software foundation. Hardware is still being designed, so device-specific work belongs behind interfaces and is not assumed to exist yet.

## Components

- **Drone interface:** communicates with a dedicated flight controller/autopilot. The application does not directly drive propeller motors.
- **Backpack dock computer:** coordinates the folding-panel state machine, launch preflight checks, mapper readiness, LED status, and display status.
- **Mapper:** accepts future LiDAR, thermal, and other sensor adapters and produces map frames.
- **AR glasses link:** sends minimap frames through a replaceable transport interface.

## Current development status

The initial milestone is a simulation-first architecture and automated tests. No real flight, motor, panel actuator, or radio driver is included yet. Hardware integration must be separately implemented and verified.

## Build

Requires CMake 3.20+ and a C++20 compiler.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Run the simulation/demo:

```sh
./build/airball_demo
```

On Windows, run `build\Debug\airball_demo.exe` or `build\Release\airball_demo.exe` depending on the generator.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md), [docs/SAFETY.md](docs/SAFETY.md), and [docs/HARDWARE_BRINGUP.md](docs/HARDWARE_BRINGUP.md).

## Important safety boundary

The software is not flight-certified. Launch requests are abstract requests to a flight-controller adapter; actual arming, motor output, geofencing, stabilization, and failsafe behavior must remain under a properly configured autopilot and be tested independently. Simulation is the default. Do not connect unverified code to live aircraft.
