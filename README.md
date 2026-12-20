# Airball-Map

Airball-Map is an in-development, single-drone mapping system with a wearable backpack dock computer and AR glasses. The main application is C++20; the browser pages are the test HUD clients.

The earlier Go project and README are **behavioral reference material**, not a line-by-line translation target. Hardware is still evolving, so board-specific pins and vendor drivers stay behind interfaces.

## Prototype you can run across VMs

The new **airball_hub** is a cross-platform C++ simulation server. It hosts the shared demo state and serves two browser clients:

- **Dock dashboard:** / or /dock
- **Glasses field HUD:** /glasses

Run the hub in one VM, the separate drone simulator in another VM, and open the browser pages from the remaining VMs on the same virtual network. The drone simulator publishes flight telemetry to the hub; the dock processes it and both HUD clients read the same shared state.

The prototype includes:
- A person-centered radar with the wearer at the center.
- A separate C++ drone-simulator process that flies a looping grid pattern over a virtual field.
- 10 Hz telemetry from that process: position, altitude, heading, speed, battery, mission and scan status.
- Per-process telemetry session IDs and monotonic sequence checks to reject duplicate or out-of-order packets, while allowing clean simulator restarts.
- One orange drone marker with animated scan pings, driven by the received drone telemetry.
- Drone-link freshness detection; the hub marks its feed disconnected after 1.5 seconds without updates.
- Synthetic nearby detections for a car, duck, Jerry and Dustin.
- Demo contact tracking for the pre-authorized synthetic contacts Dustin and Jerry.
- Shared Calm, Approach alert, Stale feed and Clear contact scenarios.
- A prominent DUSTIN APPROACHING warning with a SEEK COVER instruction.
- Sequence numbers, timestamps and stale-feed indication.

Everything above is synthetic. No camera, GPS, aircraft, motor, real contact database or real-person tracking is connected.

## Build

Requirements: CMake 3.20+, and a C++20 compiler (Visual Studio 2022, GCC 11+ or Clang 14+ recommended).

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

The build creates:
- airball_hub — multi-client LAN simulation server and browser UI host.
- airball_drone_sim — independent simulated aircraft process that publishes telemetry to the hub.
- airball_tests — dock state-machine tests.
- airball_prototype_tests — prototype simulation and alert tests.
- airball_dock, airball_drone, airball_glasses — device-role scaffolds.

Qt 6 Widgets remains optional for the older native previews (airball_console and airball_glasses_preview). The browser VM prototype does not require Qt or third-party runtime packages.

## Start the hub VM

Run from the repository root (or use the copied web directory beside the executable).

**Windows PowerShell**

    .\build\Release\airball_hub.exe --host 0.0.0.0 --port 47821 --scenario calm

For a single-configuration generator such as Ninja or MinGW, the executable may instead be at .\build\airball_hub.exe.

**Linux**

    ./build/airball_hub --host 0.0.0.0 --port 47821 --scenario calm

Convenience launchers are also included: PowerShell: .\scripts\start-vm-hub.ps1; Linux: ./scripts/start-vm-hub.sh. The shell launcher accepts an optional port and scenario.

The server prints the addresses to open. Find the hub VM's LAN address with ipconfig (Windows) or ip -4 addr (Linux).

## Start the drone-simulator VM

On a second VM, run the independent field-flight process and point it at the hub VM:

    .\\build\\Release\\airball_drone_sim.exe --hub HUB-VM-IP --port 47821

    ./build/airball_drone_sim --hub HUB-VM-IP --port 47821

The process flies a repeatable grid sweep over a virtual field and sends synthetic telemetry at 10 Hz. Each process run gets a fresh session ID; the hub checks packet sequence and timestamp freshness. The hub then distributes that aircraft information to the dock and glasses pages. It cannot connect to or command a real aircraft.

## Connect the other VMs

Place the VMs on the same **bridged** or **host-only** virtual network. Allow inbound TCP port **47821** on the hub VM's firewall. From a browser in another VM, open:

    http://HUB-VM-IP:47821/
    http://HUB-VM-IP:47821/glasses

For example, replace HUB-VM-IP with the hub VM's actual private address, such as 192.168.56.10. Do not expose this development server to the public internet.

## Test the shared session

1. Start airball_hub on VM 1 and airball_drone_sim on VM 2.
2. Open the dock dashboard in VM 3 and the glasses HUD in VM 4.
3. Confirm the drone feed status becomes online and altitude/speed/battery update.
4. In the dock dashboard, select **Approach alert**. Both clients should show the Dustin warning and highlight the approaching contact.
5. Select **Calm**. The warning clears on both clients.
6. Select **Stale feed**. Both clients show a stale-data warning/overlay.
7. Select **Clear contact**. Dustin disappears from the synthetic detections.
8. Press **Track** beside Dustin or Jerry. The tracked contact is highlighted on both radar views. Use **Stop tracking** to clear it.
9. Stop airball_drone_sim. After approximately 1.5 seconds, the aircraft feed should be marked disconnected. Restart it to reconnect.

Health endpoint: http://HUB-VM-IP:47821/api/health

## Existing device architecture

- **airball_drone** — aircraft companion scaffold for autopilot telemetry, high-level mission status, and forwarding sensor feeds. Stabilization and motors remain the autopilot's responsibility.
- **airball_drone_sim** — VM-only software flight simulator; publishes a virtual field-grid flight to airball_hub and has no hardware/flight-control adapter.
- **airball_dock** — backpack computer scaffold for dock workflow, folding panel state, status lighting, mapper coordination and glasses connection.
- **airball_glasses** — AR glasses client scaffold.
- The separate companion-computer utility is intended only for software/firmware updates and contact storage; it is not another drone controller or fleet manager.

## Backpack design and underglow

The backpack is the portable drone dock and processing hub. The AR glasses are worn separately. See [the backpack specification](docs/BACKPACK_SPEC.md).

Agreed underglow states: solid green = systems online; solid orange = launch or landing primed and awaiting confirmation; flashing orange = launch or landing/docking in progress; completely off = backpack worn (stealth mode). Orange is direction-neutral; the glasses HUD identifies launch versus landing. Wearing the backpack inhibits bay actuation. Setting it down never triggers automatic launch or landing.

The C++ BackpackLightState / backpack_light_for() mapping is unit-tested. It is a software output model only; no physical LED, wear sensor, latch, actuator, or aircraft driver is connected.

## Development status and safety

The VM prototype validates software distribution, a separate simulated aircraft process, drone-to-dock telemetry delivery, shared display state, demo tracking cues, radar rendering and alert presentation. It is **not** a hardware-in-the-loop test and is not flight-certified. It does not issue takeoff commands or control motors.

Before hardware work, add authenticated transports, real sensor adapters, timestamp/clock validation, data-age limits, contact permissions, alert confidence policy and hardware-in-the-loop tests. Real flight must remain under an independently configured autopilot with validated arming checks, geofencing and failsafes. Never connect unverified code to live propellers.

For hardware-engineer review, start with docs/HARDWARE_HANDOFF.md. See also docs/VM_TESTING.md, docs/PROTOCOL.md, docs/ARCHITECTURE.md, docs/GUI.md, docs/SAFETY.md and docs/HARDWARE_BRINGUP.md.
