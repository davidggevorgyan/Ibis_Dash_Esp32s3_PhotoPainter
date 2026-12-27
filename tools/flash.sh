#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"
ESPTOOL="$ESPTOOL_DIR/esptool"

port() {
  local ports=(/dev/cu.usbmodem*)
  if [ ${#ports[@]} -ne 1 ] || [ ! -e "${ports[0]}" ]; then
    echo "expected exactly one /dev/cu.usbmodem* port" >&2
    return 1
  fi
  echo "${ports[0]}"
}

for f in "$ROOT/build/boot_app0.bin" "$ROOT/build/stravaframe.bin"; do
  [ -f "$f" ] || { echo "missing $f; run tools/build.sh first" >&2; exit 1; }
done

# Reset into the ROM bootloader. This reports an error because the port changes name.
p="$(port)"
"$ESPTOOL" --port "$p" --after no-reset flash-id >/dev/null 2>&1 || true
sleep 3
p="$(port)"
"$ESPTOOL" --chip esp32s3 --port "$p" --before no-reset --after watchdog-reset \
  write-flash 0xe000 "$ROOT/build/boot_app0.bin" 0x10000 "$ROOT/build/stravaframe.bin"
