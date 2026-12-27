#!/usr/bin/env bash
# Draws the layouts on this computer and checks them, and the saved totals. Needs tools/setup.sh once.
set -euo pipefail
source "$(dirname "$0")/../tools/env.sh"

GFX="$TOOLS/user/libraries/Adafruit_GFX_Library"
mkdir -p "$ROOT/build"
c++ -std=c++17 -Wall -I"$TOOLS/user/libraries/ArduinoJson/src" -I"$ROOT/firmware" "$ROOT/tests/check_saved_totals.cpp" \
  -o "$ROOT/build/check_saved_totals"
"$ROOT/build/check_saved_totals"
for check in check_preview_image check_layouts; do
  c++ -std=c++17 -O2 -w -pthread -DARDUINO=100 -I"$ROOT/tools/preview/stub" -I"$ROOT/tools/preview" -I"$GFX" -I"$ROOT/firmware" \
    "$ROOT/tests/$check.cpp" "$ROOT"/firmware/{dashboard,dashboard_fonts,draw_helpers}.cpp "$ROOT"/firmware/layout_*.cpp \
    "$GFX/Adafruit_GFX.cpp" -o "$ROOT/build/$check"
  nice "$ROOT/build/$check"
done
