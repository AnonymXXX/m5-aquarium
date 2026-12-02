#!/bin/sh
# Builds the host simulator (if needed) and runs it: tools/sim/run.sh <seed> <seconds> [plan]
set -e
here=$(cd "$(dirname "$0")" && pwd)
src="$here/../../src"
bin="$here/.build/sim"
mkdir -p "$here/.build"
files="$here/sim.cpp $src/fish.cpp $src/fish_draw.cpp $src/reef.cpp $src/clock.cpp $src/visitors.cpp \
  $src/visitor_draw.cpp $src/crowd.cpp $src/far.cpp $src/night.cpp $src/food.cpp $src/scenery.cpp $src/line_art.cpp"
if [ ! -x "$bin" ] || [ -n "$(find $files "$here/stub" -newer "$bin" 2>/dev/null)" ]; then
  c++ -std=c++17 -O2 -w -I"$here/stub" -I"$src" $files -o "$bin"
fi
exec "$bin" "$@"
