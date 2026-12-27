#!/usr/bin/env bash
# Renders every layout with sample data to build/preview/, without a frame, and refreshes the
# thumbnails on the settings page (firmware/layout_previews.h). Run it after changing a layout.
set -euo pipefail
source "$(dirname "$0")/env.sh"

OUT="$ROOT/build/preview"
GFX="$TOOLS/user/libraries/Adafruit_GFX_Library"
mkdir -p "$OUT"
rm -f "$OUT"/*.ppm "$OUT"/*.png

c++ -std=c++17 -w -DARDUINO=100 -I"$ROOT/tools/preview/stub" -I"$GFX" -I"$ROOT/firmware" \
  "$ROOT/tools/preview/main.cpp" "$ROOT"/firmware/dashboard.cpp "$ROOT"/firmware/layout_*.cpp \
  "$GFX/Adafruit_GFX.cpp" -o "$OUT/render"
"$OUT/render" "$OUT"
rm "$OUT/render"
python3 "$ROOT/tools/preview/encode.py" "$OUT" "$ROOT/firmware/layout_previews.h"
ls "$OUT"
