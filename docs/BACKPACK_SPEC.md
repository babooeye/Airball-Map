# Airball-Map backpack dock specification

## Product architecture

Airball-Map uses one drone, a backpack-based dock/processing hub, and a separate pair of wearable AR glasses.

- **Backpack:** portable dock, protected drone bay, mechanical deployment/recovery enclosure, onboard processing computer, battery/power distribution, charging interface, communications, and status underglow.
- **Drone:** one aircraft stored in the backpack bay. It deploys and takes off independently after operator confirmation and its own autopilot preflight approval. On recovery, it approaches and lands/docks; the backpack confirms it is safely captured before closing the bay.
- **Glasses:** worn separately from the backpack. They display the map/HUD, alerts, drone telemetry and explicit launch/landing prompts. They are not physically integrated into the backpack.

The backpack closes after positive confirmation that the aircraft has cleared the opening. During recovery, it does not close until landing/capture and mechanical-clearance sensors confirm the drone is safely inside. If confirmation is missing or contradictory, movement stops and the system reports a fault; software status is never treated as proof of a physical lock.

## Underglow status contract

The bottom-edge diffused underglow communicates only these four states:

| Light output | Meaning |
|---|---|
| Solid green | Systems online |
| Solid orange | Launch or landing is primed; awaiting operator confirmation |
| Flashing orange | Launch or landing/docking sequence is actively underway |
| Completely off | Backpack is being worn; stealth mode |

Solid orange is intentionally direction-neutral. The glasses HUD must say **LAUNCH READY** or **LANDING READY** so the operator knows which action is primed. Flashing orange is also direction-neutral; the HUD identifies the active sequence.

When the backpack is detected as worn, underglow is forced off. Wearing the backpack inhibits deployment and docking-bay actuation. Setting it down does not automatically launch or land the drone. Both operations require explicit operator confirmation and validated preconditions.

Fault details, if any, are shown in the glasses HUD and diagnostics. Do not add extra underglow colors or reinterpret the four agreed states without an explicit product-spec change. The underglow is informational only; it is not a safety interlock or a substitute for independent sensors, physical locks, or an emergency stop.

## Software modules

- BackpackLightState and backpack_light_for() provide a deterministic C++ mapping from the four agreed operational states to LED output.
- The dock state machine remains responsible for sequencing and software interlocks; hardware adapters must separately read actual panel, latch, wear-detection and aircraft-clearance sensors.
- The dock hub remains the backpack's processing/communications endpoint. The glasses connect as a separate client.
- The drone simulator is desktop-only and must never be mistaken for a physical aircraft adapter.

## Hardware decisions still required

The hardware engineer must select the backpack computer, battery and power rails, LED controller/driver, wear-detection sensor, enclosure actuators, independent limit/lock sensors, drone/autopilot, charging contacts and glasses platform. Document the selected parts, wiring, electrical limits and vendor interfaces before implementing board-specific drivers.

Do not infer GPIO pins, actuator force/speed, battery chemistry, charging voltage, LED current limits, or drone commands. Bench-test the lighting controller independently. Keep motors and propellers disconnected during initial backpack actuator tests.

## Readiness boundary

This specification and the C++ state mapping are software design artifacts. They do not make the physical backpack, launch mechanism, aircraft, or glasses integration operational or flight-ready.
