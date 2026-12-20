# VM prototype API

The C++ airball_hub serves the browser UI and a small HTTP API. This is a development-only protocol for an isolated VM network, not the final hardware transport.

## Endpoints

- GET /api/health — reports whether the hub is responding.
- GET /api/state — returns the shared simulation snapshot.
- POST /api/command — accepts an allow-listed simulation or demo-contact command.
- GET / — dock console page.
- GET /glasses — glasses field HUD page.

The server binds to 0.0.0.0 by default on TCP 47821. Each request uses HTTP/1.1 and a single close-after-response connection. Browser pages poll the state endpoint four times per second.

## Snapshot fields

- mode: always SIMULATION in this prototype.
- sequence: monotonically increasing simulation frame sequence.
- timestamp_ms and feed_age_ms: frame time and simulated data age.
- feed_stale: stale-data validity indicator.
- wearer: origin (0,0), heading in degrees.
- drone: the single drone's position relative to the wearer and scan state.
- entities: synthetic cars, animals and named contacts with relative X/Y positions, velocity, confidence and demo-contact flags.
- tracking: active selection and the synthetic authorization flag.
- alerts: simulated approach warnings, bearing, range and confidence.
- scenario: current shared simulation scenario.

Coordinate convention: X increases east, Y increases north, the wearer is at (0,0), and bearing is clockwise from north.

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

This demo does not authenticate clients, encrypt traffic, persist contact records, verify real identity/consent, ingest sensor streams, or enforce production alert policy. Do not put sensitive or real-person data on this service. For any production device protocol, add authenticated transport, replay protection, signed/versioned messages, monotonic timestamps, clock synchronization, rate limits, schema validation and explicit permission/consent enforcement.
