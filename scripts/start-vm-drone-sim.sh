#!/usr/bin/env sh
set -eu

if [ "$#" -lt 1 ]; then
  echo "Usage: $0 <hub-vm-ip> [port]" >&2
  exit 2
fi

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
REPO_ROOT="$(dirname "$SCRIPT_DIR")"
HUB="$1"
PORT=47821
if [ "$#" -ge 2 ]; then PORT="$2"; fi
SIM="$REPO_ROOT/build/airball_drone_sim"

if [ ! -x "$SIM" ]; then
  echo "airball_drone_sim not found. Build first: cmake -S . -B build && cmake --build build" >&2
  exit 1
fi

echo "Starting synthetic field flight and publishing to $HUB:$PORT"
echo "SIMULATION ONLY. This executable cannot control a real aircraft."
exec "$SIM" --hub "$HUB" --port "$PORT"
