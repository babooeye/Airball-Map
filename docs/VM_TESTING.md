# Multi-VM prototype testing

## Topology

Use one host VM and as many browser-client VMs as needed.

- **VM 1 — Hub:** runs the C++ airball_hub simulation server.
- **VM 2 — Dock operator:** opens the dock dashboard in a browser.
- **VM 3 — Glasses preview:** opens the glasses field HUD in a browser.

All clients connect to the same hub over TCP port 47821. The server owns one simulation state; the dashboard and glasses page poll that same state. A scenario change made in the dock dashboard is therefore visible in the glasses HUD.

This is a desktop/browser simulation, not hardware-in-the-loop (HIL).

## Network setup

Use a bridged network or a host-only network with all test VMs attached to the same virtual switch. Confirm that each client VM can ping the hub VM. If using NAT, configure a port-forward from the host to the hub or use the hypervisor's host-only network instead.

On the hub VM, allow inbound TCP 47821 in the local firewall. Bind the server to 0.0.0.0 so it listens on VM network interfaces. Do not port-forward this service to the public internet; it has no authentication and is for an isolated development LAN only.

## Build and run

Follow the commands in the repository README. After building, start:

    airball_hub --host 0.0.0.0 --port 47821 --scenario calm

Run this from the repository root or the build folder containing the copied web directory. The available scenario names are:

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
2. Confirm the orange drone marker is separate from YOU and has expanding scan pings.
3. Confirm the car, duck, Jerry and Dustin appear around the wearer in the radar.
4. Select Approach alert in the dock dashboard. Confirm the warning banner appears in both clients and the Dustin marker is highlighted.
5. Select Calm. Confirm the alert clears in both clients.
6. Select Stale feed. Confirm both clients show STALE and a stale overlay; the simulator suppresses proximity alerts when data age is invalid.
7. Select Clear contact. Confirm Dustin disappears.
8. Track Dustin, then open the glasses page. Confirm the tracked-contact status and marker appear there too. Stop tracking and confirm it clears.
9. Refresh the browser pages. They should reconnect to the current server state.

## Troubleshooting

- **Browser cannot connect:** confirm the hub process is running, the client has the right hub IP, and TCP 47821 is allowed through the VM firewall.
- **Dashboard loads but API is offline:** visit /api/health on the hub address. Check that the browser is using the same host and port as the page.
- **HTML loads but CSS/JS is missing:** start the hub from the repo root or pass --web-root with the path to the web folder. CMake also copies web next to the build output.
- **VMs cannot reach one another:** check that all VM NICs are attached to the same bridged or host-only network. A NAT-only network often isolates guest-to-guest traffic.
- **Port is already in use:** choose another port with --port and use that port in all browser URLs.

## Boundaries

The demo contacts are fixed synthetic sample records. The tracking control only accepts those pre-authorized synthetic records. No live contacts, cameras, GPS, LiDAR, thermal sensor, autopilot, motors or real drone are connected. Do not treat the example alert as a real-world threat assessment or safety instruction.

Before replacing the simulator with real equipment, implement authenticated client identity, encrypted transport, operator permissions, consent handling, timestamp synchronization, bounded stale-data policies, confidence validation, and independent autopilot failsafes.
