# Architecture

The Go project and its README are behavior/design references. This repository is a cleaner C++ implementation, not a line-by-line language port.

The hardware is still being designed. Stable interfaces come first; board-specific pins, buses, motors, sensors, radios, and display drivers remain undecided. The system has exactly one drone; this is not a multi-drone or fleet-management platform.

## Three programs

- **airball_drone** is the planned aircraft companion component. It will bridge autopilot telemetry, high-level mission requests, and sensor feeds. The autopilot remains responsible for stabilization and motor control.
- **airball_drone_sim** is a desktop-only process for VM testing. It flies a deterministic field-grid path and publishes synthetic position/flight telemetry to the dock hub. It has no hardware or flight-control interfaces.
- **airball_dock** runs on the backpack computer. It owns launch authorization, four-panel deployment/closure requests, status LEDs, front display, mapping pipeline coordination, and minimap forwarding.
- **airball_glasses** runs on the glasses device. It will receive versioned minimap frames and render the wearer-centered corner radar, tracked-object labels, scan indicator, and alerts.

A separate companion computer utility is for software/firmware updates and contact storage/management only. It connects to the dock but is not a flight controller and does not operate a second drone.

## Desktop / VM prototype

The C++ `airball_hub` target hosts the dock-side simulation, receives telemetry from the independent `airball_drone_sim` process, and serves the dock dashboard and glasses HUD as browser clients. Both views read the same snapshot API so they can be opened from separate VMs on an isolated LAN. The prototype is deliberately separated from the device programs: it does not send flight commands or connect to hardware. See `docs/VM_TESTING.md` and `docs/PROTOCOL.md`.

## Dock workflow

PACKED -> GROUND_VERIFICATION -> PANEL_DEPLOYMENT -> AWAITING_LAUNCH_READY -> LAUNCHING -> CONFIRMING_CLEARANCE -> FOLDING_PANELS -> WEARABLE_VALIDATION -> WEARABLE_READY

A single physical button begins the automatic sequence. It does not directly arm motors. Green is shown only when the aircraft is confirmed airborne and clear, panels are confirmed closed and locked, mapper is healthy, glasses are connected, and a minimap frame has successfully streamed.

## Person-centered radar

The wearer is always at the center of the radar. The single drone is plotted at its relative bearing and range with an orange marker and animated expanding ping rings while scanning. People/contacts and other detected objects use distinct markers around the wearer. The drone is not the radar origin.

Named contact cues must resolve against authorized contacts. Person tracking must be consent-based and visible. Detection and proximity alerts must include timestamps and confidence where available; stale data must be clearly marked. The dock and glasses show high-priority notification banners for urgent events. An approaching-person/object alert is a measured movement cue, not a statement of hostile intent or a guarantee of collision. Instructional language such as SEEK COVER may be emitted only for a configured safety condition supported by sufficiently fresh sensor evidence; otherwise use neutral wording such as CONTACT APPROACHING — CHECK SURROUNDINGS. Preview alerts must be visibly marked simulated.

## Interfaces

The initial interfaces live under include/airball. Hardware implementations will be added as adapters after component selections are made. The state machine and its tests must remain independent of vendor SDKs.

## Planned directories

- hardware/dock: four panel sensors, actuator controller, physical button, side LED strips, front display.
- hardware/drone: autopilot telemetry and high-level request adapter.
- hardware/sensors: LiDAR and thermal drivers with calibration and timestamps.
- hardware/glasses: wireless transport and glasses rendering SDK.
- app: production wiring, diagnostics, logging, configuration.

No live hardware drivers are included in this first software milestone.


## Backpack dock and separate glasses

The backpack is the portable dock and processing hub; the AR glasses are worn separately and connect wirelessly as a distinct client. The drone is stored in a protected bay, deploys only after explicit operator confirmation and validated checks, then the backpack closes only after independent sensors confirm aircraft clearance. Recovery uses the reverse sequence and does not close the bay until positive landing/capture confirmation.

The agreed underglow contract is: solid green = systems online; solid orange = launch or landing primed; flashing orange = launch or landing sequence active; completely off = worn stealth mode. Orange does not encode direction, so the glasses HUD must label LAUNCH READY / LANDING READY and LAUNCHING / LANDING. Wearing inhibits bay actuation. Setting the backpack down never automatically launches or lands the drone. See BACKPACK_SPEC.md.
