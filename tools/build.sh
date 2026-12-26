#!/usr/bin/env bash
set -euo pipefail
source "$(dirname "$0")/env.sh"

OUT="$ROOT/build"
SKETCH="$OUT/IBIS_V40"   # Arduino needs the folder name to match the .ino
rm -rf "$SKETCH" "$OUT/out"
mkdir -p "$SKETCH" "$OUT/out"
cp -R "$ROOT/firmware/." "$SKETCH/"

props=(--build-property "compiler.cpp.extra_flags=-I$SKETCH")
if [ "$(uname -s)" = Darwin ]; then
  props+=(--build-property "tools.esptool_py.path=$ESPTOOL_DIR")
fi

"$CLI" compile --fqbn "$FQBN" "${props[@]}" --build-path "$OUT/obj" --output-dir "$OUT/out" "$SKETCH"

cp "$OUT/out/IBIS_V40.ino.bin" "$OUT/ibis.bin"
cp "$CORE_DIR/tools/partitions/boot_app0.bin" "$OUT/boot_app0.bin"
(cd "$OUT" && shasum -a 256 ibis.bin > ibis.bin.sha256)
ls -l "$OUT/ibis.bin"
