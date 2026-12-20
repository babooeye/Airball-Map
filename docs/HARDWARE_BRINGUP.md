# Hardware bring-up checklist

No component or pinout is assumed yet.

## Dock computer
- [ ] Choose compute board and operating system.
- [ ] Decide whether panel actuation needs a separate real-time microcontroller.
- [ ] Define battery, power rails, fusing, current monitoring, and thermal limits.
- [ ] Define a physical emergency stop and independent actuator power cut.
- [ ] Choose panel sensors and positive lock feedback for all four panels.
- [ ] Choose actuator type, end stops, overload/stall detection, and manual release.
- [ ] Choose LED strip voltage/interface, diffuser, brightness, and thermal limits.
- [ ] Choose front display size/interface and physical launch button.

## Drone
- [ ] Choose aircraft and autopilot.
- [ ] Record firmware version and supported telemetry/command interfaces.
- [ ] Validate autopilot failsafes independently.
- [ ] Define telemetry freshness and command-acknowledgement limits.

## Sensors and mapping
- [ ] Choose LiDAR and thermal devices.
- [ ] Record field of view, range, update rate, calibration, timestamp source, and coordinate frames.
- [ ] Define sensor synchronization, stale-frame behavior, map origin, and pose transform.

## Glasses
- [ ] Choose glasses and application runtime.
- [ ] Choose authenticated transport.
- [ ] Define frame schema, sequence numbers, timestamps, coordinate convention, and reconnect behavior.
- [ ] Define visible stale-data and disconnected indicators.

## Mechanical design
- [ ] Confirm panel geometry, hinge axes, open angle, hard stops, and lock design.
- [ ] Confirm that LED wiring is protected throughout hinge travel.
- [ ] Define aircraft storage, launch, and recovery positions.
- [ ] Ensure the dock cannot be worn while panels are open or landing is in progress.

Keep hardware addresses, GPIO numbers, PWM settings, baud rates, and vendor SDK calls out of the core state machine until the hardware is selected.
