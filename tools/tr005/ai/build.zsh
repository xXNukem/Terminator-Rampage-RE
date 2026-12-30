set -eu
out=research/tr005/ai
cmake --build build/ai5 --target rampage --parallel 3 >$out/build.log 2>&1 || { tail -20 $out/build.log; exit 1; }
libs=build/ai5/_deps/vortex-build/src/vortex
clang++ -fno-access-control -Wall -Wextra -Wpedantic -std=c++17 -Isrc -I../VortexEngine/include -I/opt/homebrew/include -L/opt/homebrew/lib -L$libs -O2 tools/tr005/ai/replay.cpp build/ai5/librampage.a -lvortex_cpu -lvortex_presentation_sdl -framework CoreGraphics -framework QuartzCore -lSDL3 -o $out/replay
clang++ -Wall -Wextra -Wpedantic -std=c++17 -Isrc -I../VortexEngine/include -I/opt/homebrew/include -L/opt/homebrew/lib -L$libs -O2 tools/tr004/ai/replay.cpp build/ai5/librampage.a -lvortex_cpu -lvortex_presentation_sdl -framework CoreGraphics -framework QuartzCore -lSDL3 -o $out/historical
