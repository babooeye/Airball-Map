# GUI design

The interface is an icon-first field display, not a table of raw telemetry. It is designed around one drone and a person-centered radar.

## Dock console

- Left navigation rail with compact pictogram labels.
- Clear top-level dock and aircraft state.
- Compact status cards for the one aircraft, dock, mapper, and AR glasses.
- A person-centered radar preview: the wearer is the center; nearby detections are placed around the wearer by relative bearing and distance.
- The single drone has a distinct orange marker. Expanding orange ping rings animate around that marker while the drone is scanning.
- Nearby objects and authorized contacts use separate markers and labels. A named contact cue such as "Track Dustin" must resolve through the authorized contact list; the interface must show whether tracking is active and whether the location feed is fresh.
- High-priority proximity alerts appear as a clear banner in both the dock console and glasses field view. Example preview: “DUSTIN APPROACHING ⚠ — SEEK COVER.” The current banner is explicitly marked DEMO/SIMULATED.
- Live alerts must be based on fresh, timestamped detections and measured movement toward the wearer. Show direction, estimated range, confidence, and source age when available. Do not infer hostile intent from a person's identity or mere presence.
- Action text such as “SEEK COVER” is reserved for a configured safety condition supported by the sensor system; ordinary approach notifications should use neutral wording such as “CONTACT APPROACHING — CHECK SURROUNDINGS.” Distinguish a detected approach from a confirmed collision risk.
- A compact launch sequence and LED preview reflect the dock state machine.

## Glasses display

The glasses preview models a field view with a small radar HUD in the corner. The wearer remains at the radar center. The drone is an orange, pinging marker at its actual relative bearing/range; it is not the center of the radar. Nearby people and objects appear around the wearer, not in a fleet-management list.

## Browser VM prototype

The browser dock dashboard and glasses HUD are served by the C++ `airball_hub`. Both poll the same snapshot endpoint and share scenario and demo-contact state. The HUD can therefore be tested in another VM without installing Qt. The optional Qt native previews remain development scaffolds.

## Preview and live-data rules

The current drawings and the Dustin alert are illustrative only. The UI must say that the feed is disconnected or simulated until authenticated, timestamped position and detection data actually arrives. Never present sample markers as live observations. Stale or low-confidence detections must be visibly distinguished from current detections.

## Companion computer software

A separate companion utility connects to the dock for software/firmware updates and contact storage/management. It is not a second flight controller, does not manage a drone fleet, and does not replace the dock's live operational interface.

## Build option

Qt 6 Widgets is optional. With Qt installed, CMake builds `airball_console` and `airball_glasses_preview`. Without Qt, the core C++ targets and tests remain buildable.

```sh
cmake -S . -B build
cmake --build build
```

The current UI is still a visual preview. Live map rendering requires a timestamped, authenticated feed from the dock's mapper and aircraft telemetry adapters.
