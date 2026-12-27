#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

OUT="$ROOT/build"
SKETCH="$OUT/Stravaframe"   # Arduino needs the folder name to match the .ino
rm -rf "$SKETCH" "$OUT/out"
rm -f "$OUT/stravaframe.bin" "$OUT/stravaframe.bin.sha256"   # a failed build must not leave a flashable image
mkdir -p "$SKETCH" "$OUT/out"
cp -R "$ROOT/firmware/." "$SKETCH/"

VERSION="${1:-dev}"
printf '#pragma once\n#define FIRMWARE_VERSION "%s"\n' "$VERSION" > "$SKETCH/firmware_version.h"

curl -fsSL -o "$OUT/cacert.pem" https://curl.se/ca/cacert.pem
(cd "$OUT" && "$TOOLS/venv/bin/python" "$TOOLS/gen_crt_bundle.py" -q --input cacert.pem)
{
  echo 'static const unsigned char CA_BUNDLE[] = {'
  # not xxd: minimal Linux installs don't have it
  "$TOOLS/venv/bin/python" -c 'import sys; print(",".join(map(str, open(sys.argv[1], "rb").read())))' "$OUT/x509_crt_bundle"
  echo '};'
} > "$SKETCH/ca_bundle.h"

props=(--build-property "compiler.cpp.extra_flags=-I$SKETCH")
if [ "$(uname -s)" = Darwin ]; then
  props+=(--build-property "tools.esptool_py.path=$ESPTOOL_DIR")
fi

"$CLI" compile --fqbn "$FQBN" "${props[@]}" --build-path "$OUT/obj" --output-dir "$OUT/out" "$SKETCH"

cp "$OUT/out/Stravaframe.ino.bin" "$OUT/stravaframe.bin"
cp "$CORE_DIR/tools/partitions/boot_app0.bin" "$OUT/boot_app0.bin"
(cd "$OUT" && shasum -a 256 stravaframe.bin > stravaframe.bin.sha256)
ls -l "$OUT/stravaframe.bin"
