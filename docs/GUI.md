# GUI design

The screen should behave like a compact field-control dashboard, not a table of raw telemetry.

## Dock console layout

- Left navigation rail with simple pictogram labels.
- Large top-level state (standby, launching, ready, fault).
- Four summary cards: aircraft, folding dock, mapper, and AR glasses.
- A dedicated minimap canvas.
- A compact visual launch sequence.
- A small LED preview reflecting the same state machine used by the physical side strips and base underglow.

The first screen is intentionally honest about the prototype state: it displays development/disconnected states and does not claim that sensors, aircraft, or glasses are connected.

## Glasses preview

The glasses preview puts the map canvas first and keeps connection state visible. When an authenticated data path is implemented, it will render tracked objects, labels, orientation, and stale-data warnings from received minimap frames.

## Build option

Qt 6 Widgets is optional. With Qt installed, CMake builds `airball_console` and `airball_glasses_preview`. Without Qt, the core C++ targets and tests remain buildable.

```sh
cmake -S . -B build
cmake --build build
```

The current UI is a visual application scaffold. Binding it to the live dock controller and actual hardware adapters is a later integration milestone.
