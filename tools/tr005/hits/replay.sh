#!/bin/sh
set -eu
build=build/hits5
out=research/tr005/hits
cmake --build "$build" --target tr_tests --parallel 3 >"$out"/build.log
clang++ -std=c++17 -Isrc -I../VortexEngine/include -I/opt/homebrew/include -L/opt/homebrew/lib \
    -L"$build"/_deps/vortex-build/src/vortex -O2 tools/tr005/hits/replay.cpp "$build"/librampage.a \
    -lvortex_cpu -lvortex_presentation_sdl -framework CoreGraphics -framework QuartzCore -lSDL3 \
    -o "$out"/replay
