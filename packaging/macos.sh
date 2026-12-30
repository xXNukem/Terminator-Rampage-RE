#!/bin/bash
set -euo pipefail
out="$PWD/build/distribution"
b="$out/mac"
stage="$out/macos-universal"
archive="$out/Terminator-Rampage-RE-0.1.0-beta.3-macOS-universal.zip"
[[ -f "$out/sdk/lib/libSDL3.a" ]] || bash packaging/sdl-macos.sh
cmake -S . -B "$b" -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0 \
    '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' -DSDL3_DIR="$out/sdk/lib/cmake/SDL3" \
    -DBUILD_TESTING=ON -DVORTEX_ENABLE_GPU=ON
cmake --build "$b" --config Release --parallel 6
ctest --test-dir "$b" -R '^(malformed|preferences)$' --output-on-failure --no-tests=error
mkdir -p "$stage"
app="$stage/TerminatorRampageRE.app"
[[ ! -e "$app" && ! -e "$archive" ]] || { echo "Move previous macOS package out of $out first"; exit 1; }
ditto --noextattr --norsrc "$b/TerminatorRampageRE.app" "$app"
bin="$app/Contents/MacOS/TerminatorRampageRE"
test -s "$app/Contents/Resources/Rampage.icns"
test "$(plutil -extract CFBundleIconFile raw "$app/Contents/Info.plist")" = Rampage.icns
lipo "$bin" -verify_arch arm64
lipo "$bin" -verify_arch x86_64
if otool -L "$bin" | awk '/^\t/ {print $1}' | grep -Ev '^(/System/Library/|/usr/lib/)'; then
    echo "Unexpected dependency"; exit 1
fi
codesign --force --sign - "$app"
codesign --verify --deep --strict "$app"
"$bin" --help
cp LICENSE NOTICE packaging/START-HERE.txt "$stage/"
cp -R packaging/licenses "$stage/"
ditto -c -k --noextattr --norsrc "$stage" "$archive"
unzip -tq "$archive"
