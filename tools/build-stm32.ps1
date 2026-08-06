[CmdletBinding()]
param(
    [ValidateSet("Debug", "Release")]
    [string]$Configuration = "Debug",

    [switch]$Clean
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent $PSScriptRoot
$nasSource = Join-Path $repoRoot "firmware\stm32-controller"

$localSource = `
    "C:\STM32Sources\multi-channel-mixer-controller\stm32-controller"

$buildRoot = `
    "C:\STM32Builds\multi-channel-mixer-controller\stm32-controller"

$build = Join-Path $buildRoot $Configuration

$requiredCommands = @(
    "cmake",
    "ninja",
    "arm-none-eabi-gcc",
    "arm-none-eabi-size"
)

foreach ($command in $requiredCommands) {
    if (-not (Get-Command $command -ErrorAction SilentlyContinue)) {
        throw "Required command not found: $command"
    }
}

if (-not (Test-Path $nasSource -PathType Container)) {
    throw "STM32 source directory not found: $nasSource"
}

New-Item -ItemType Directory -Path $localSource -Force | Out-Null
New-Item -ItemType Directory -Path $buildRoot -Force | Out-Null

Write-Host "`nSynchronizing STM32 sources..."
& robocopy `
    $nasSource `
    $localSource `
    /MIR `
    /FFT `
    /COPY:DAT `
    /DCOPY:DAT `
    /R:2 `
    /W:1 `
    /XD build .vscode `
    /XF CMakeUserPresets.json

$robocopyExitCode = $LASTEXITCODE

if ($robocopyExitCode -ge 8) {
    throw "Robocopy failed with exit code $robocopyExitCode."
}

if ($Clean -and (Test-Path $build)) {
    Write-Host "`nRemoving previous build..."
    Remove-Item -LiteralPath $build -Recurse -Force
}

Write-Host "`nConfiguring $Configuration build..."
& cmake `
    -S $localSource `
    -B $build `
    -G Ninja `
    "-DCMAKE_TOOLCHAIN_FILE=$localSource\cmake\gcc-arm-none-eabi.cmake" `
    "-DCMAKE_BUILD_TYPE=$Configuration" `
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

if ($LASTEXITCODE -ne 0) {
    throw "CMake configuration failed."
}

Write-Host "`nBuilding STM32 controller..."
& cmake --build $build --parallel

if ($LASTEXITCODE -ne 0) {
    throw "STM32 build failed."
}

$elf = Get-ChildItem `
    -Path $build `
    -Recurse `
    -File `
    -Filter "*.elf" |
    Select-Object -First 1

if (-not $elf) {
    throw "No ELF firmware was generated."
}

Write-Host "`nFirmware:"
$elf | Select-Object Name, Length, FullName

Write-Host "`nMemory usage:"
& arm-none-eabi-size $elf.FullName

if ($LASTEXITCODE -ne 0) {
    throw "arm-none-eabi-size failed."
}

Write-Host "`nSTM32 controller build completed successfully."