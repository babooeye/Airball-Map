# VM prototype API

The C++ airball_hub serves the browser UI and a small HTTP API. This is a development-only protocol for an isolated VM network, not the final hardware transport.

## Endpoints

- GET /api/health — reports whether the hub is responding.
- GET /api/state — returns the shared simulation snapshot.
- POST /api/command — accepts an allow-listed simulation or demo-contact command.
- POST /api/drone/telemetry — accepts bounded, SIMULATION-mode aircraft telemetry from airball_drone_sim.
- GET / — dock console page.
- GET /glasses — glasses field HUD page.

The server binds to 0.0.0.0 by default on TCP 47821. Each request uses HTTP/1.1 and a single close-after-response connection. Browser pages poll the state endpoint four times per second.

## Snapshot fields

- mode: always SIMULATION in this prototype.
- sequence: monotonically increasing simulation frame sequence.
- timestamp_ms and feed_age_ms: frame time and simulated data age.
- feed_stale: stale-data validity indicator.
- wearer: origin (0,0), heading in degrees.
- drone: the single drone's relative position, altitude, heading, speed, battery, scan state, mission label, source connection and feed age.
- entities: synthetic cars, animals and named contacts with relative X/Y positions, velocity, confidence and demo-contact flags.
- tracking: active selection and the synthetic authorization flag.
- alerts: simulated approach warnings, bearing, range and confidence.
- scenario: current shared simulation scenario.

Coordinate convention: X increases east, Y increases north, the wearer is at (0,0), and bearing is clockwise from north.

## Drone telemetry publisher

The standalone C++ airball_drone_sim process sends one HTTP POST every 100 ms to /api/drone/telemetry. The hub accepts only payloads with mode=SIMULATION and bounded numeric fields. Positions are relative to the wearer (east +X, north +Y); altitude is in meters, heading is degrees clockwise from north, speed is meters/second, and battery is a percentage. The hub considers this source disconnected after 1.5 seconds without a received update. This is a demo freshness indicator and not a production failsafe.

Example shape:

    {"mode":"SIMULATION","source_session":"1770000000000-123456789","source_seq":120,"source_timestamp_ms":1770000000000,"x_m":12.3,"y_m":-8.0,"altitude_m":11.4,"heading_deg":90.0,"speed_mps":4.5,"battery_pct":99.0,"scanning":true,"mission":"FIELD GRID SWEEP"}

Each simulator process creates a new source_session value and increments source_seq for every packet. The hub rejects duplicate or out-of-order sequence numbers within a session and rejects repeated or older source timestamps. A restarted simulator can therefore begin again at sequence 1 under its new session. The hub timestamps receipt locally for freshness so small VM clock differences do not make a fresh message appear stale.

## Commands

POST /api/command with a JSON body:

    {"command":"scenario","scenario":"approach"}
    {"command":"scenario","scenario":"calm"}
    {"command":"scenario","scenario":"stale"}
    {"command":"scenario","scenario":"clear"}
    {"command":"track","contact":"Dustin"}
    {"command":"track","contact":"JERRY"}
    {"command":"stop_tracking"}
    {"command":"reset"}

Unknown scenarios and contacts are rejected. The allow-listed synthetic contacts are deliberately not loaded from or persisted to a real contact database.

## Production requirements not implemented

This demo does not authenticate clients, encrypt traffic, persist contact records, verify real identity/consent, ingest real sensor streams, or enforce production alert policy. The unauthenticated telemetry endpoint accepts only the explicitly labelled synthetic SIMULATION mode but is still intended only for an isolated trusted VM network. Do not put sensitive or real-person data on this service. For any production device protocol, add authenticated transport, replay protection, signed/versioned messages, monotonic timestamps, clock synchronization, rate limits, schema validation and explicit permission/consent enforcement.
