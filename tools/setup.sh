#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"
mkdir -p "$TOOLS"

case "$(uname -s)-$(uname -m)" in
  Darwin-arm64) asset=macOS_ARM64 ;;
  Linux-x86_64) asset=Linux_64bit ;;
  *) echo "unsupported machine" >&2; exit 1 ;;
esac

curl -fsSL "https://github.com/arduino/arduino-cli/releases/download/v1.6.1/arduino-cli_1.6.1_${asset}.tar.gz" | tar -xz -C "$TOOLS" arduino-cli
"$CLI" core update-index --additional-urls "$CORE_URL"
"$CLI" core install esp32:esp32@2.0.17 --additional-urls "$CORE_URL"
"$CLI" lib update-index
"$CLI" lib install "GxEPD2@1.6.9" "Adafruit GFX Library@1.12.6" "Adafruit BusIO@1.17.4" "ArduinoJson@7.4.3" "XPowersLib@0.3.3"

# The esptool bundled with core 2.0.17 is Intel-only on macOS.
if [ "$(uname -s)" = Darwin ]; then
  curl -fsSL https://github.com/espressif/esptool/releases/download/v5.7.0/esptool-v5.7.0-macos-arm64.tar.gz | tar -xz -C "$TOOLS"
fi

curl -fsSL -o "$TOOLS/gen_crt_bundle.py" https://raw.githubusercontent.com/espressif/esp-idf/v4.4.7/components/mbedtls/esp_crt_bundle/gen_crt_bundle.py
python3 -m venv "$TOOLS/venv"
"$TOOLS/venv/bin/pip" install -q cryptography==42.0.8
