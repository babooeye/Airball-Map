#!/usr/bin/env sh
set -eu

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
REPO_ROOT="$(dirname "$SCRIPT_DIR")"
if [ -n "$1" ]; then PORT="$1"; else PORT=47821; fi
if [ -n "$2" ]; then SCENARIO="$2"; else SCENARIO=calm; fi
HUB="$REPO_ROOT/build/airball_hub"

if [ ! -x "$HUB" ]; then
  echo "airball_hub not found. Build first: cmake -S . -B build && cmake --build build" >&2
  exit 1
fi

echo "Starting Airball-Map simulation hub on TCP port $PORT"
echo "Dock:    http://<HUB-VM-IP>:$PORT/"
echo "Glasses: http://<HUB-VM-IP>:$PORT/glasses"
echo "SIMULATION ONLY. Do not expose this server to the public internet."
exec "$HUB" --host 0.0.0.0 --port "$PORT" --scenario "$SCENARIO" --web-root "$REPO_ROOT/web"
