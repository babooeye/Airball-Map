# GUI design

The interface is an icon-first field display, not a table of raw telemetry. It is designed around one drone and a person-centered radar.

## Dock console

- Left navigation rail with compact pictogram labels.
- Clear top-level dock and aircraft state.
- Compact status cards for the one aircraft, dock, mapper, and AR glasses.
- A person-centered radar preview: the wearer is the center; nearby detections are placed around the wearer by relative bearing and distance.
- The single drone has a distinct orange marker. Expanding orange ping rings animate around that marker while the drone is scanning.
- Nearby objects and authorized contacts use separate markers and labels. A named contact cue such as "Track Dustin" must resolve through the authorized contact list; the interface must show whether tracking is active and whether the location feed is fresh.
- Proximity alerts should distinguish a detected approach from a confirmed collision risk and include direction, estimated range, confidence, and timestamp when those values are available.
- A compact launch sequence and LED preview reflect the dock state machine.

## Glasses display

The glasses preview models a field view with a small radar HUD in the corner. The wearer remains at the radar center. The drone is an orange, pinging marker at its actual relative bearing/range; it is not the center of the radar. Nearby people and objects appear around the wearer, not in a fleet-management list.

## Preview and live-data rules

The current drawings are illustrative only. The UI must say that the feed is disconnected or simulated until authenticated, timestamped position and detection data actually arrives. Never present sample markers as live observations. Stale or low-confidence detections must be visibly distinguished from current detections.

## Companion computer software

A separate companion utility connects to the dock for software/firmware updates and contact storage/management. It is not a second flight controller, does not manage a drone fleet, and does not replace the dock's live operational interface.

## Build option

Qt 6 Widgets is optional. With Qt installed, CMake builds `airball_console` and `airball_glasses_preview`. Without Qt, the core C++ targets and tests remain buildable.

```sh
cmake -S . -B build
cmake --build build
```

The current UI is still a visual preview. Live map rendering requires a timestamped, authenticated feed from the dock's mapper and aircraft telemetry adapters.
