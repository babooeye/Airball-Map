# Safety boundaries

This code is a development scaffold and is not flight-certified. The executables currently do not control real hardware.

- Use an independently configured autopilot for stabilization, arming checks, geofencing, return-to-launch, and failsafe behavior.
- Airball-Map may request high-level actions from the autopilot. It must never directly drive motors, ESCs, or propeller speed.
- The autopilot must independently reject unsafe takeoff requests.
- Loss of fresh telemetry, position validity, command acknowledgement, or required safety data must inhibit new flight requests and invoke the autopilot's separately configured failsafe.
- Panel actuators need independent end-stop/lock feedback, overload protection, and hardware emergency-stop power isolation.
- A panel command is not proof of a mechanical lock. Require feedback from all four panels.
- Do not close panels until the aircraft is positively confirmed airborne and clear of the dock.
- If aircraft clearance becomes uncertain, stop panel motion and enter a fault state.
- Never wear the backpack while panels are deployed or a landing operation is in progress.

## Wearable-ready indication

Solid green is a software readiness indication only. It requires confirmed aircraft clearance, closed/locked panels, healthy flight telemetry, healthy mapping, active glasses connection, and a successful minimap transmission.

## Development stages

1. Unit tests and desktop simulation.
2. Bench test electronics with motors and propellers physically disconnected.
3. Test panel actuators with a dummy mass and an independent emergency stop.
4. Test autopilot integration in its simulator/HIL environment.
5. Conduct controlled field validation with qualified supervision and a documented test plan.
