#!/bin/bash
# Las copias APFS conservan las ediciones locales y aíslan las escrituras de las pruebas.
set -euo pipefail
export GIT_OPTIONAL_LOCKS=0
src="$PWD/research/tr007/ecosystem/src"
mkdir -p "$(dirname "$src")"
mkdir "$src"
for consumer in InExtremisPort WrathOfEarthRE ZeroToleranceRE Vortex-Editor; do
    mkdir "$src/$consumer"
    (
        cd "../$consumer"
        git rev-parse HEAD > "$src/$consumer.revision"
        cp -Rc CMakeLists.txt src tests docs "$src/$consumer/"
        case "$consumer" in
            InExtremisPort) cp -Rc include assets tools payload "$src/$consumer/" ;;
            WrathOfEarthRE)
                cp -Rc cmake tools original "$src/$consumer/"
                mkdir -p "$src/$consumer/research/extracted/rsc_extracted"
                cp -Rc research/levels research/validation "$src/$consumer/research/"
                cp -c research/extracted/rsc_extracted/manifest.json "$src/$consumer/research/extracted/rsc_extracted/"
                ;;
            ZeroToleranceRE) cp -Rc original tools "$src/$consumer/" ;;
            Vortex-Editor)
                cp -Rc examples external levelkit textures *.velevel "$src/$consumer/"
                cp -Rc build/_deps/nlohmann_json-src "$src/"
                ;;
        esac
    )
done
mkdir "$src/Extremis"
cp -Rc "$HOME/Desktop/In_Extremis"/{GAME.LAB,EXTREMIS.EXE,DATA} "$src/Extremis/"
