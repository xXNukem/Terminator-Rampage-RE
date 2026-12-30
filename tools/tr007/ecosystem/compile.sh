#!/bin/bash
# Invocar desde la raíz de TerminatorRampageRE, en macOS.
set -euo pipefail
export GIT_OPTIONAL_LOCKS=0 PYTHONDONTWRITEBYTECODE=1
lab="$PWD/research/tr007/ecosystem"
case "${1:-}" in
    base) engine="$PWD/research/tr007/engine-base" ;;
    actual)
        mkdir -p "$lab/actual"
        python3 tools/tr007/ecosystem/mirror.py
        engine="$lab/engine"
        ;;
    *) echo "Uso: $0 base|actual" >&2; exit 1 ;;
esac
revision=$1
out="$lab/$revision"
build="$PWD/build/ecosystem7/$revision"
mkdir -p "$out" "$build"
cmake_args=(-DCMAKE_BUILD_TYPE=Release -DCMAKE_EXPORT_COMPILE_COMMANDS=ON)
vortex_args=(-DVORTEX_ENABLE_FM=ON -DVORTEX_ENABLE_GPU=ON -DVORTEX_BUILD_GPU_DEMO=OFF -DFETCHCONTENT_SOURCE_DIR_YMFM="$PWD/build/release/_deps/ymfm-src")
build_external() {
    local project=$1 directory=$2
    shift 2
    echo "$(date) $project"
    {
        cmake -B "$build/$project" -S "$directory" "${cmake_args[@]}" "$@"
        cmake --build "$build/$project" --parallel "${JOBS:-4}"
    } > "$out/$project.log" 2>&1
}
build_external Vortex "$engine" -DBUILD_TESTING=OFF "${vortex_args[@]}" -DCMAKE_INSTALL_PREFIX="$build/sdk"
cmake --install "$build/Vortex" >> "$out/Vortex.log"
src="$lab/src"
sdk=(-DVortex_DIR="$build/sdk/lib/cmake/Vortex")
identity=$(shasum -a 256 "$build/sdk/share/Vortex/VortexSourceManifest.txt" | cut -d' ' -f1)
echo "$identity" > "$out/identity.txt"
build_external Extremis "$src/InExtremisPort" "${sdk[@]}" \
    -DEXTREMIS_USE_INSTALLED_VORTEX=ON -DVORTEX_ENABLE_GPU=ON -DEXTREMIS_TEST_DATA_DIR="$src/Extremis/DATA"
build_external Zero "$src/ZeroToleranceRE" "${sdk[@]}" \
    -DZT_EXPECT_VORTEX_FINGERPRINT="$identity" -DZT_GPU=ON -DZT_TEST_GPU=ON
build_external Editor "$src/Vortex-Editor" "${sdk[@]}" \
    -DVORTEX_EDITOR_EXPECT_FINGERPRINT="$identity" -DVORTEX_EDITOR_GPU=ON -DFETCHCONTENT_SOURCE_DIR_NLOHMANN_JSON="$src/nlohmann_json-src"
build_external Wrath "$src/WrathOfEarthRE" "${vortex_args[@]}" -DFETCHCONTENT_SOURCE_DIR_VORTEX="$engine"
cmp "$build/sdk/share/Vortex/VortexSourceManifest.txt" "$build/Wrath/_deps/vortex-build/VortexSourceManifest.txt"
if [[ $revision == actual ]]; then
    cmp "$out/source.txt" "$build/sdk/share/Vortex/VortexSourceManifest.txt"
fi
