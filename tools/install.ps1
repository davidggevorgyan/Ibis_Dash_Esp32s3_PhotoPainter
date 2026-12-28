# Builds the latest Stravaframe release and installs it on a new frame from Windows.
#
#   powershell -ExecutionPolicy Bypass -File install.ps1
#
# -Source builds a local checkout instead of the latest release. -BuildOnly skips flashing.
param(
  [string]$Source,
  [switch]$BuildOnly
)
$ErrorActionPreference = 'Stop'

$Repo = 'davidggevorgyan/Stravaframe'
# No spaces and short: the compiler can't take either a user name with spaces or very long paths.
$Root = "$env:SystemDrive\stravaframe"
$Tools = "$Root\tools"
$Build = "$Root\build"
$Cli = "$Tools\arduino-cli.exe"
$Esptool = "$Tools\esptool-windows-amd64\esptool.exe"
$CoreDir = "$Tools\data\packages\esp32\hardware\esp32\2.0.17"
$CoreUrl = 'https://espressif.github.io/arduino-esp32/package_esp32_index.json'
$Fqbn = 'esp32:esp32:esp32s3:USBMode=default,CDCOnBoot=default,FlashMode=dio,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB'

$env:ARDUINO_DIRECTORIES_DATA = "$Tools\data"
$env:ARDUINO_DIRECTORIES_DOWNLOADS = "$Tools\downloads"
$env:ARDUINO_DIRECTORIES_USER = "$Tools\user"
$env:UV_CACHE_DIR = "$Tools\uv-cache"
$env:UV_PYTHON_INSTALL_DIR = "$Tools\python"

function Run($Program) {
  & $Program @args
  if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}

function Download($Url, $File) {
  Run curl.exe -fsSL --retry 3 -o $File $Url
}

function Expand-Download($Url, $Folder) {
  $zip = "$Root\download.zip"
  Download $Url $zip
  Run "$env:SystemRoot\System32\tar.exe" -xf $zip -C $Folder
  Remove-Item $zip
}

function Install-Tools {
  Write-Host '== Downloading build tools (the first time is large and slow)'
  if (-not (Test-Path $Cli)) {
    Expand-Download 'https://github.com/arduino/arduino-cli/releases/download/v1.6.1/arduino-cli_1.6.1_Windows_64bit.zip' $Tools
  }
  Run $Cli core update-index --additional-urls $CoreUrl
  Run $Cli core install esp32:esp32@2.0.17 --additional-urls $CoreUrl
  Run $Cli lib update-index
  Run $Cli lib install 'GxEPD2@1.6.9' 'Adafruit GFX Library@1.12.6' 'Adafruit BusIO@1.17.4' 'ArduinoJson@7.4.3' 'XPowersLib@0.3.3'
  if (-not (Test-Path $Esptool)) {
    Expand-Download 'https://github.com/espressif/esptool/releases/download/v5.7.0/esptool-v5.7.0-windows-amd64.zip' $Tools
  }
  # uv brings its own Python, so none needs to be installed.
  if (-not (Test-Path "$Tools\uv.exe")) {
    Expand-Download 'https://github.com/astral-sh/uv/releases/download/0.14.0/uv-x86_64-pc-windows-msvc.zip' $Tools
  }
  Download 'https://raw.githubusercontent.com/espressif/esp-idf/v4.4.7/components/mbedtls/esp_crt_bundle/gen_crt_bundle.py' "$Tools\gen_crt_bundle.py"
}

# Returns the folder to build and the version to stamp on it.
function Get-Firmware {
  if ($Source) {
    return @{ Folder = (Resolve-Path $Source).Path; Version = 'dev' }
  }
  Download "https://api.github.com/repos/$Repo/releases/latest" "$Root\release.json"
  $tag = (Get-Content "$Root\release.json" -Raw | ConvertFrom-Json).tag_name
  $version = $tag -replace '^v', ''
  Write-Host "== Downloading Stravaframe $version"
  $folder = "$Root\Stravaframe-$version"
  if (Test-Path $folder) { Remove-Item -Recurse -Force $folder }
  Expand-Download "https://github.com/$Repo/archive/refs/tags/$tag.zip" $Root
  return @{ Folder = $folder; Version = $version }
}

function Build-Firmware($Folder, $Version) {
  Write-Host '== Building (this takes a few minutes)'
  $sketch = "$Build\Stravaframe"   # Arduino needs the folder name to match the .ino
  if (Test-Path $Build) { Remove-Item -Recurse -Force $Build }
  New-Item -ItemType Directory -Force $sketch, "$Build\out" | Out-Null
  Copy-Item -Recurse "$Folder\firmware\*" $sketch
  Set-Content -Encoding ascii "$sketch\firmware_version.h" "#pragma once`n#define FIRMWARE_VERSION `"$Version`""

  Download 'https://curl.se/ca/cacert.pem' "$Build\cacert.pem"
  Push-Location $Build
  try {
    Run "$Tools\uv.exe" run --no-project --python '3.12' --with cryptography==42.0.8 "$Tools\gen_crt_bundle.py" -q --input cacert.pem
    $bytes = [IO.File]::ReadAllBytes("$Build\x509_crt_bundle") -join ','
    Set-Content -Encoding ascii "$sketch\ca_bundle.h" "static const unsigned char CA_BUNDLE[] = {`n$bytes`n};"
  } finally {
    Pop-Location
  }

  $include = "compiler.cpp.extra_flags=-I" + ($sketch -replace '\\', '/')
  Run $Cli compile --fqbn $Fqbn --build-property $include --build-path "$Build\obj" --output-dir "$Build\out" $sketch
}

function Get-FramePort {
  $ports = @(Get-CimInstance Win32_PnPEntity |
    Where-Object { $_.PNPDeviceID -like 'USB\VID_303A*' -and $_.Name -match '\(COM\d+\)' } |
    ForEach-Object { [regex]::Match($_.Name, 'COM\d+').Value })
  if ($ports.Count -ne 1) {
    throw ("Expected one frame, found $($ports.Count). Check that it is on and the cable carries data. " +
      "Or unplug it, hold BOOT while plugging it back in, release, and run this script again.")
  }
  return $ports[0]
}

function Install-Firmware {
  Write-Host '== Installing on the frame'
  # Reset into the ROM bootloader. This reports an error because the port changes name.
  $port = Get-FramePort
  $ErrorActionPreference = 'Continue'
  & $Esptool --port $port --after no-reset flash-id 2>&1 | Out-Null
  $ErrorActionPreference = 'Stop'
  Start-Sleep -Seconds 3
  $port = Get-FramePort
  Run $Esptool --chip esp32s3 --port $port --before no-reset --after watchdog-reset write-flash `
    '0x0' "$Build\out\Stravaframe.ino.bootloader.bin" `
    '0x8000' "$Build\out\Stravaframe.ino.partitions.bin" `
    '0xe000' "$CoreDir\tools\partitions\boot_app0.bin" `
    '0x10000' "$Build\out\Stravaframe.ino.bin"
}

New-Item -ItemType Directory -Force $Tools | Out-Null
# Fail before the long downloads if the frame isn't there.
if (-not $BuildOnly) { Get-FramePort | Out-Null }
$firmware = Get-Firmware
Install-Tools
Build-Firmware $firmware.Folder $firmware.Version
if ($BuildOnly) {
  Write-Host "Built $Build\out\Stravaframe.ino.bin"
} else {
  Install-Firmware
  Write-Host 'Done. Wait for "Stravaframe setup" on the screen, then set it up from your phone.'
}
