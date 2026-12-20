param(
    [Parameter(Mandatory = $true)]
    [string]$Hub,
    [int]$Port = 47821
)

$ErrorActionPreference = "Stop"
$repoRoot = Split-Path -Parent $PSScriptRoot
$candidates = @(
    (Join-Path $repoRoot "build\Release\airball_drone_sim.exe"),
    (Join-Path $repoRoot "build\airball_drone_sim.exe")
)
$sim = $candidates | Where-Object { Test-Path $_ } | Select-Object -First 1

if (-not $sim) {
    Write-Error "airball_drone_sim.exe was not found. Build first: cmake -S . -B build; cmake --build build --config Release"
    exit 1
}

Write-Host "Starting synthetic field flight and publishing to $($Hub):$Port"
Write-Host "SIMULATION ONLY. This executable cannot control a real aircraft."
& $sim --hub $Hub --port $Port
