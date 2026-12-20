# Multi-VM prototype testing

## Topology

Use four VMs for the full distributed prototype:

- **VM 1 — Dock hub:** runs the C++ airball_hub server and hosts the shared dock-side state.
- **VM 2 — Drone simulator:** runs the separate airball_drone_sim process and flies a synthetic grid pattern above a virtual field.
- **VM 3 — Dock operator:** opens the dock dashboard in a browser.
- **VM 4 — Glasses preview:** opens the glasses field HUD in a browser.

The drone simulator sends timestamped position, altitude, heading, speed, battery and scan-state telemetry to the hub at 10 Hz over TCP port 47821. Each simulator process has its own session ID and increasing packet sequence; the hub rejects duplicates and out-of-order packets within that session. The hub validates and processes that feed, combines it with its synthetic nearby-detection/contact scenario, then provides the same timestamped state to both browser clients. The HUD does not connect directly to the drone process.

If you only have three VMs, the hub and drone simulator can run on the same VM; they remain separate processes.

This is a desktop/browser simulation, not hardware-in-the-loop (HIL).

## Network setup

Use a bridged network or a host-only network with all test VMs attached to the same virtual switch. Confirm that each client VM can ping the hub VM. If using NAT, configure a port-forward from the host to the hub or use the hypervisor's host-only network instead.

On the hub VM, allow inbound TCP 47821 in the local firewall. Bind the server to 0.0.0.0 so it listens on VM network interfaces. The drone-simulator VM also needs outbound access to the hub on TCP 47821. Do not port-forward this service to the public internet; it has no authentication and is for an isolated development LAN only.

## Build and run

Follow the commands in the repository README. On VM 1, start the dock hub:

    airball_hub --host 0.0.0.0 --port 47821 --scenario calm

On VM 2, start the independent drone process and point it at VM 1:

    airball_drone_sim --hub HUB-VM-IP --port 47821

The drone process runs a continuous field-grid sweep, publishing position and flight-state telemetry. Its link indicator on the dock page and glasses HUD should turn healthy once the hub receives updates. If the drone process stops, the hub marks its drone feed disconnected after 1.5 seconds.

Run the hub from the repository root or the build folder containing the copied web directory. The drone simulator can run from a different VM. The available scenario names are:

| Scenario | Expected behavior |
|---|---|
| calm | Objects are visible; no approach warning |
| approach | Synthetic Dustin moves toward the wearer and raises the demo warning |
| stale | Positions are visibly marked stale and alerts are suppressed |
| clear | Dustin is removed from the synthetic scene |

Open these pages from other VMs, replacing the address with the hub VM's private IPv4 address:

    http://HUB-VM-IP:47821/
    http://HUB-VM-IP:47821/glasses

## Test checklist

1. Confirm the dock dashboard and glasses HUD both show HUB CONNECTED.
2. Confirm the aircraft status changes to DRONE FEED ONLINE when VM 2 starts airball_drone_sim.
3. Confirm the orange drone marker moves through the field-grid pattern, remains separate from YOU, and has expanding scan pings.
4. Confirm altitude, speed and battery values update on the dock dashboard and altitude/battery appear in the glasses HUD.
5. Confirm the car, duck, Jerry and Dustin appear around the wearer in the radar.
4. Select Approach alert in the dock dashboard. Confirm the warning banner appears in both clients and the Dustin marker is highlighted.
5. Select Calm. Confirm the alert clears in both clients.
6. Select Stale feed. Confirm both clients show STALE and a stale overlay; the simulator suppresses proximity alerts when data age is invalid.
7. Select Clear contact. Confirm Dustin disappears.
8. Track Dustin, then open the glasses page. Confirm the tracked-contact status and marker appear there too. Stop tracking and confirm it clears.
9. Stop the drone-simulator process. After approximately 1.5 seconds, confirm both screens mark the drone link disconnected and stop presenting its scan ping as active.
10. Restart the drone simulator. Confirm the live drone feed reconnects.
11. Refresh the browser pages. They should reconnect to the current server state.

## Troubleshooting

- **Browser cannot connect:** confirm the hub process is running, the client has the right hub IP, and TCP 47821 is allowed through the VM firewall.
- **Dashboard loads but API is offline:** visit /api/health on the hub address. Check that the browser is using the same host and port as the page.
- **HTML loads but CSS/JS is missing:** start the hub from the repo root or pass --web-root with the path to the web folder. CMake also copies web next to the build output.
- **VMs cannot reach one another:** check that all VM NICs are attached to the same bridged or host-only network. A NAT-only network often isolates guest-to-guest traffic.
- **Port is already in use:** choose another port with --port and use that port in all browser URLs.

## Boundaries

The drone trajectory and its telemetry are synthetic; the drone simulator cannot command an autopilot or motors. The hub's demo contacts are fixed synthetic sample records, and the tracking control only accepts those pre-authorized synthetic records. No live contacts, cameras, GPS, LiDAR, thermal sensor, autopilot, motors or real drone are connected. Do not treat the example alert as a real-world threat assessment or safety instruction.

Before replacing the simulator with real equipment, implement authenticated client identity, encrypted transport, operator permissions, consent handling, timestamp synchronization, bounded stale-data policies, confidence validation, and independent autopilot failsafes.
