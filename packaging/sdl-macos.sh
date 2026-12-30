#!/bin/bash
set -euo pipefail
out="$PWD/build/distribution"
mkdir -p "$out/sdl-src"
archive="$out/SDL3-3.4.22.tar.gz"
curl -fsSL --retry 3 https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-3.4.22.tar.gz -o "$archive"
echo "60311d7eb782ba4db8dcf29c01c25e04071973a464a31dd96016dcdbe3ec9427  $archive" | shasum -a 256 -c -
tar -xzf "$archive" -C "$out/sdl-src" --strip-components=1
cmake -S "$out/sdl-src" -B "$out/sdl-build" -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' \
  -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF \
  -DCMAKE_INSTALL_PREFIX="$out/sdk"
cmake --build "$out/sdl-build" --parallel 8
cmake --install "$out/sdl-build"
