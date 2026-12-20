# Airball-Map

Airball-Map is an in-development, single-drone mapping system with a wearable backpack dock computer and AR glasses. The main application is C++20; the browser pages are the test HUD clients.

The earlier Go project and README are **behavioral reference material**, not a line-by-line translation target. Hardware is still evolving, so board-specific pins and vendor drivers stay behind interfaces.

## Prototype you can run across VMs

The new **airball_hub** is a cross-platform C++ simulation server. It hosts the shared demo state and serves two browser clients:

- **Dock dashboard:** / or /dock
- **Glasses field HUD:** /glasses

Run the hub in one VM and open either URL from other VMs on the same virtual network. Both pages read the same live simulation, so scenario changes made from the dock dashboard appear in the glasses HUD too.

The prototype includes:
- A person-centered radar with the wearer at the center.
- One orange drone marker with animated scan pings.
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

Convenience launchers are also included: PowerShell: `.`scripts/start-vm-hub.ps1`; Linux: `./scripts/start-vm-hub.sh`. The shell launcher accepts an optional port and scenario.

The server prints the addresses to open. Find the hub VM's LAN address with ipconfig (Windows) or ip -4 addr (Linux).

## Connect the other VMs

Place the VMs on the same **bridged** or **host-only** virtual network. Allow inbound TCP port **47821** on the hub VM's firewall. From a browser in another VM, open:

    http://HUB-VM-IP:47821/
    http://HUB-VM-IP:47821/glasses

For example, replace HUB-VM-IP with the hub VM's actual private address, such as 192.168.56.10. Do not expose this development server to the public internet.

## Test the shared session

1. Open the dock dashboard in VM 2 and the glasses HUD in VM 3.
2. In the dock dashboard, select **Approach alert**. Both clients should show the Dustin warning and the radar marker should show the approaching contact.
3. Select **Calm**. The warning clears on both clients.
4. Select **Stale feed**. Both clients show a stale-data warning/overlay.
5. Select **Clear contact**. Dustin disappears from the synthetic detections.
6. Press **Track** beside Dustin or Jerry. The tracked contact is highlighted on both radar views. Use **Stop tracking** to clear it.

Health endpoint: http://HUB-VM-IP:47821/api/health

## Existing device architecture

- **airball_drone** — aircraft companion scaffold for autopilot telemetry, high-level mission status, and forwarding sensor feeds. Stabilization and motors remain the autopilot's responsibility.
- **airball_dock** — backpack computer scaffold for dock workflow, folding panel state, status lighting, mapper coordination and glasses connection.
- **airball_glasses** — AR glasses client scaffold.
- The separate companion-computer utility is intended only for software/firmware updates and contact storage; it is not another drone controller or fleet manager.

## Dock lighting reference

- Blue solid: packed / standby.
- Orange flashing: launch workflow, panel movement, clearance confirmation and readiness validation.
- Green solid: aircraft confirmed clear, panels closed and locked, mapper healthy, glasses connected and minimap streaming.
- Red flashing: fault or safety interlock failure.

## Development status and safety

The VM prototype validates software distribution, shared telemetry display, demo tracking cues, radar rendering and alert presentation. It is **not** a hardware-in-the-loop test and is not flight-certified. It does not issue takeoff commands or control motors.

Before hardware work, add authenticated transports, real sensor adapters, timestamp/clock validation, data-age limits, contact permissions, alert confidence policy and hardware-in-the-loop tests. Real flight must remain under an independently configured autopilot with validated arming checks, geofencing and failsafes. Never connect unverified code to live propellers.

See docs/VM_TESTING.md, docs/PROTOCOL.md, docs/ARCHITECTURE.md, docs/GUI.md, docs/SAFETY.md and docs/HARDWARE_BRINGUP.md.
