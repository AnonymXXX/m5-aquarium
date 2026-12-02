#!/bin/sh
# Renders the fish portraits for the phone's archive page into web/img/fish/*.png (macOS: sips).
set -e
here=$(cd "$(dirname "$0")" && pwd)
src="$here/../../src"
out="$here/../../web/img/fish"
build="$here/.build"
mkdir -p "$build" "$out"
c++ -std=c++17 -O2 -w -DRASTER_CANVAS -I"$here" -I"$here/../sim/stub" -I"$src" "$here/portraits.cpp" \
  "$src/fish.cpp" "$src/fish_draw.cpp" "$src/reef.cpp" "$src/clock.cpp" "$src/crowd.cpp" "$src/food.cpp" \
  "$src/line_art.cpp" "$src/night.cpp" "$src/scenery.cpp" "$src/visitors.cpp" "$src/visitor_draw.cpp" "$src/far.cpp" \
  -o "$build/portraits"
"$build/portraits" "$build" | while read -r ppm; do
  name=$(basename "$ppm" .ppm)
  sips -s format png "$ppm" --out "$out/$name.png" >/dev/null
done
ls "$out"
