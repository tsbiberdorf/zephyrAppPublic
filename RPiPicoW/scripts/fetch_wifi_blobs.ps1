# Fetch Infineon CYW43439 WiFi blobs required for Pico W build.
# Run from RPiPicoW or apps-public. Uses zephyrproject at ../../zephyrproject by default.
# Usage: .\fetch_wifi_blobs.ps1 [zephyrproject_path]

param(
    [string]$base = (Get-Item (Join-Path $PSScriptRoot "..")).Parent.Parent.FullName
$ZephyrProject = (Join-Path $base "zephyrproject")
)
if (-not $ZephyrProject -or -not (Test-Path $ZephyrProject)) {
    $ZephyrProject = $env:ZEPHYR_PROJECT_ROOT
}
if (-not $ZephyrProject -or -not (Test-Path $ZephyrProject)) {
    Write-Error "Zephyr project root not found. Set ZEPHYR_PROJECT_ROOT or pass -ZephyrProject."
    exit 1
}
Push-Location $ZephyrProject
try {
    Write-Host "Fetching Infineon blobs (CYW43439 for Pico W) from $ZephyrProject ..."
    west blobs fetch hal_infineon
    if ($LASTEXITCODE -eq 0) {
        Write-Host "Done. You can build RPiPicoW with WiFi enabled."
    } else {
        exit $LASTEXITCODE
    }
} finally {
    Pop-Location
}
