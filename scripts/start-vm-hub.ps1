param(
    [int]$Port = 47821,
    [ValidateSet("calm", "approach", "stale", "clear")]
    [string]$Scenario = "calm"
)

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $PSScriptRoot
$candidates = @(
    (Join-Path $repoRoot "build\Release\airball_hub.exe"),
    (Join-Path $repoRoot "build\airball_hub.exe")
)
$hub = $candidates | Where-Object { Test-Path $_ } | Select-Object -First 1

if (-not $hub) {
    Write-Error "airball_hub.exe was not found. Build first: cmake -S . -B build; cmake --build build --config Release"
    exit 1
}

Write-Host "Starting Airball-Map simulation hub on TCP port $Port"
Write-Host "Dock:    http://<HUB-VM-IP>:$Port/"
Write-Host "Glasses: http://<HUB-VM-IP>:$Port/glasses"
Write-Host "SIMULATION ONLY. Do not expose this server to the public internet."
& $hub --host 0.0.0.0 --port $Port --scenario $Scenario --web-root (Join-Path $repoRoot "web")
