# Airball-Map hardware engineering handoff

**Status:** software prototype / engineering review handoff  
**Repository:** https://github.com/babooeye/Airball-Map  
**Working branch:** `dev/cpp-foundation`  
**Current verified revision:** `f0c9b386362406ba7a3e306ee482445ad81443bc`  
**CI run:** https://github.com/babooeye/Airball-Map/actions/runs/50598926760

## Read this first

This repository is ready for a hardware engineer to **review, compile, run the desktop simulation, assess interfaces, and plan hardware adapters**.

It is **not ready to connect to a real aircraft, motors, ESCs, panel actuators, batteries, LiDAR, thermal cameras, or AR glasses**. No hardware drivers or board-specific configuration are included. Do not connect this build to live hardware or propellers.

## What is implemented and verified

| Component | Current state |
|---|---|
| `airball_hub` | Working C++20 development server. Hosts the dock dashboard and glasses preview and distributes shared simulation state. |
| `airball_drone_sim` | Working independent C++20 simulator. Flies a synthetic field-grid path and posts telemetry to the hub at 10 Hz. |
| Dock dashboard | Working browser UI for simulated aircraft status, wearer-centred radar, synthetic detections, alerts, and shared demo scenarios. |
| Glasses HUD preview | Working browser page for the shared radar, simulated alert banner, drone telemetry, and connection state. It is not running on a selected glasses platform. |
| Dock state machine | Implemented C++ state machine with launch interlock, panel-state, aircraft-clearance, wearable-validation and fault states. Unit tests exercise these transitions. |
| Status-light model | Implemented mapping from dock states to blue/orange/green/red light patterns. No LED hardware driver is attached. |
| `airball_dock`, `airball_drone`, `airball_glasses` | Buildable development scaffolds / role entry points. They do not yet implement physical I/O or a live hardware link. |
| Camera, LiDAR, thermal and mapping pipeline | Not implemented. Demo entities and detections are synthetic. The HUD's central camera area is a placeholder. |

## Verification performed

GitHub Actions run 50598926760 completed successfully on both Windows and Ubuntu 22.04. Both jobs completed:
- CMake configure and C++20 build.
- Both C++ test suites (`airball_state_machine` and `airball_prototype_simulation`).
- JavaScript syntax checks for `web/app.js`, `web/glasses.js`, and `web/radar.js`.
- Packaging and artifact upload.

The packaged Linux prototype was also exercised end-to-end: the hub served both UI pages, the independent simulator delivered telemetry, the shared state reflected it, the approach-alert scenario displayed, stale/disconnected states were detected, duplicate/out-of-order sequence packets were rejected, and a new simulator session reconnected successfully.

This verifies the software simulation path. It does **not** constitute hardware-in-the-loop testing, flight testing, security review, or safety certification.

## Quick start: desktop / VM simulation only

Requirements: CMake 3.20+, a C++20 compiler (Visual Studio 2022, GCC 11+ or Clang 14+), and Node.js for the browser syntax check.

Build and test from the repository root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
node --check web/app.js
node --check web/glasses.js
node --check web/radar.js
```

Start the hub on VM 1:

```sh
./build/airball_hub --host 0.0.0.0 --port 47821 --scenario calm
```

Start the simulator on VM 2:

```sh
./build/airball_drone_sim --hub HUB-VM-IP --port 47821
```

On separate browser VMs, open:
- Dock dashboard: `http://HUB-VM-IP:47821/`
- Glasses HUD preview: `http://HUB-VM-IP:47821/glasses`

For Windows, use the corresponding `.exe` files. See [VM testing](VM_TESTING.md) for network setup and scenarios.

The prototype's HTTP server is unauthenticated and unencrypted. Keep all VMs on a private, isolated test network; do not port-forward port 47821 to the public internet and do not put real-person or sensitive data on it.

## Architecture and conventions

- C++20 core; CMake is the build system.
- The hub and drone simulator are separate processes. The simulator publishes `SIMULATION`-mode telemetry; the hub validates bounded fields, per-process session IDs, sequence numbers and source timestamps.
- Hub-side feed freshness is based on local receipt time. The 1.5-second disconnect threshold is a demo display indicator, not a production flight failsafe.
- Relative coordinate frame: +X east, +Y north, wearer at (0,0), heading/bearing clockwise from north.
- The hub's HTTP/JSON protocol is for VM development only. See [protocol](PROTOCOL.md).
- The intended flight architecture keeps stabilization, arming checks, motor control, geofence and emergency failsafes inside an independently configured autopilot. Airball-Map must not directly drive motors or ESCs.

## Hardware information needed before adapter work

Please identify and document these choices before implementing any hardware I/O:

1. **Compute and OS:** dock computer model, CPU/architecture, memory, storage, operating system and power budget.
2. **Autopilot:** aircraft/autopilot model, firmware and supported telemetry interface. State clearly which high-level commands, if any, the autopilot accepts and how it acknowledges/rejects them.
3. **Dock mechanics:** actuator controller, panel count, limit switches, independent lock feedback, stall/overcurrent feedback, manual release and emergency-stop circuit.
4. **Electrical design:** battery chemistry/voltage, power rails, fuse/current limits, grounding, connector types, thermal limits and safe power-off behavior.
5. **Sensors:** exact LiDAR/thermal/camera models, interface, driver/SDK, field of view, ranges, update rates, calibration and timestamp source.
6. **Glasses:** hardware/runtime, display and input capabilities, wireless transport, supported frame rates and reconnection behavior.
7. **Physical safety:** independent emergency stop, propeller-safe test procedure, physical barriers, launch-area checks and the qualified operator responsible for testing.

Please provide vendor documentation, pinout diagrams, wiring diagrams, SDK versions, and a written interface specification. Do not guess GPIO numbers, PWM frequencies, serial baud rates, bus addresses, motor parameters, or actuator limits.

## Recommended engineering sequence

1. Review the repository and reproduce the desktop tests.
2. Agree on hardware selections and interface contracts. Keep hardware-specific code in adapters behind the existing C++ core.
3. Bench-test electronics with actuators disconnected and motors/propellers physically removed.
4. Test sensors and telemetry with recorded or simulated data; prove timestamps, sequence handling, disconnect handling and invalid-data rejection.
5. Test panel actuators separately with a dummy load, end-stop/lock feedback, overload protection and an independent emergency stop.
6. Test autopilot integration only in the autopilot's own simulator or a documented hardware-in-the-loop setup, with its independent failsafes enabled.
7. Require code review, documented risk assessment and supervised test approval before any controlled field trial.

See [safety boundaries](SAFETY.md) and [hardware bring-up checklist](HARDWARE_BRINGUP.md). The software state machine is not a substitute for a physical safety circuit or the autopilot's failsafes.

## Suggested review output from the hardware engineer

Please return:
- selected component models and firmware/software versions;
- interface/pinout and electrical diagrams;
- a list of required C++ adapters and dependencies;
- sensor coordinate-frame and timestamp plan;
- panel/actuator and aircraft safety-interlock plan;
- bench/HIL test plan, expected failure behavior and sign-off criteria;
- a list of features that must remain disabled until individually validated.


## Backpack product update

The intended product is a compact backpack that acts as the single-drone dock and onboard processing hub. The AR glasses are separate and worn independently. The drone is housed in a protected bay, deploys after explicit operator confirmation and validated preflight, and the backpack closes only after independent clearance sensing. Landing/recovery is the reverse sequence; closure requires positive landing/capture confirmation.

The underglow software contract is implemented in BackpackLightState and backpack_light_for():
- Solid green: systems online.
- Solid orange: launch or landing primed, awaiting operator confirmation.
- Flashing orange: launch or landing/docking sequence underway.
- Completely off: backpack worn, stealth mode.

The orange indication is intentionally direction-neutral. The separate glasses HUD must label whether launch or landing is primed/in progress. Wear detection must inhibit bay actuation. Setting the backpack down is never sufficient authorization to launch or land.

See BACKPACK_SPEC.md for the complete product and integration requirements. These are design/software specifications only; no physical LED controller, wear sensor, enclosure actuator, latch sensor, autopilot, or glasses SDK is integrated yet.
