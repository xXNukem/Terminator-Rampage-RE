# Compilación y ejecución

Se usan CMake 3.21 o posterior, C++17, SDL3 3.4 con el paquete de CMake y una copia de Vortex Engine con FM. La prueba local usó Apple Clang 21.0.0, CMake 4.4.4, SDL 3.4.22 y VortexEngine b700d5f con los cambios locales de TR-007 y [TR-008](TR-008.md). Para compilar se necesitan las cabeceras públicas regional_sampling.h y walls/wall_sampling.h con capU y capV y las bibliotecas correspondientes. Se requiere el SDK de macOS. El compilador Objective-C++ solo se usa en la prueba de eventos nativos. Vortex gestiona su propia dependencia ymfm fijada por revisión. Una configuración nueva puede necesitar acceso a red para esa dependencia.

## Imagen de Vortex y datos privados

CMake incorpora el PNG oficial de `docs/images/vortex-engine-logo.png` desde la copia de Vortex. Con un SDK instalado se busca por defecto en la copia hermana. Se puede indicar el PNG original mediante `-DTR_VORTEX_LOGO=/ruta/a/vortex-engine-logo.png`. SDL 3.4 lo lee en memoria. Los menús, tipografías, imágenes FLC, puntero y efectos del juego se leen durante la ejecución desde la instalación local. Se necesita la edición compatible de RAMPAGE.EXE para el puntero DOS. Si falta, queda el cursor del sistema.

Las sesiones con `--frames`, `--headless`, `--level`, reproducciones directas o mediciones omiten la escritura de preferencias. Para validar las nuevas pantallas véase [TR-UI-001](TR-UI-001.md).

## macOS

Desde el directorio del proyecto, con SDL3 instalado y la copia hermana VortexEngine disponible, ejecutar los siguientes comandos.

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 8
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --parallel 6
cmake --build build/release --target tr_art tr_controls --parallel 6
```

Para elegir el motor, añadir `-DFETCHCONTENT_SOURCE_DIR_VORTEX=/ruta/a/VortexEngine` en la configuración. Se puede desactivar GPU con `-DVORTEX_ENABLE_GPU=OFF`. Se comprobó también la vía del SDK con `-DTR_INSTALLED_VORTEX=ON -DCMAKE_PREFIX_PATH=/ruta/al/prefijo`, que requiere los componentes de SDL y FM. En este equipo el prefijo se encuentra en build/tr008/kit. Para usar datos en otra carpeta en las pruebas hay que configurar `-DTR_TEST_DATA_DIR=/ruta/a/RAMPAGE` antes de ejecutar CTest.

```sh
app=build/release/TerminatorRampageRE.app/Contents/MacOS/TerminatorRampageRE
"$app" --data-dir "$HOME/Desktop/RAMPAGE"
```

Se admite abrir el paquete de aplicación en Finder. El binario enlaza las bibliotecas locales. No se preparó un instalador autónomo, firma de distribución ni notarización. El orden de resolución es argumento, preferencia guardada, RAMPAGE_DIR, carpeta del escritorio. Si la carpeta falta se ofrece el selector en ejecución interactiva. Para forzar el selector usar `--browse`. La ruta de instalación y los ajustes se escriben al salir normalmente. La aplicación usa SDL_GetPrefPath con Vortex y TerminatorRampageRE. En macOS corresponde normalmente a `~/Library/Application Support/Vortex/TerminatorRampageRE/`.

## Windows x64 y Linux

TR-008 verificó el enlace cruzado x64 para CPU con LLVM-MinGW UCRT y SDL 3.4.22. El ejecutable de prueba y sus DLL están en `build/tr008/windows-x64`. Quedan pendientes la ejecución en Windows y el backend GPU, que requiere `dxc` en la máquina de compilación. Para compilar solo CPU usar `-DVORTEX_ENABLE_GPU=OFF` en un directorio nuevo y ejecutar con `--renderer cpu`. Linux sigue pendiente. En Windows, abrir una consola de herramientas de Visual Studio con SDL3 para x64 y las herramientas que requiere el backend GPU de Vortex. Con los paquetes localizables por CMake se puede usar lo siguiente desde PowerShell.

```powershell
cmake -S . -B build/windows -A x64 -DFETCHCONTENT_SOURCE_DIR_VORTEX=../VortexEngine
cmake --build build/windows --config Release --target TerminatorRampageRE --parallel
.\build\windows\Release\TerminatorRampageRE.exe --data-dir "$HOME\Desktop\RAMPAGE" --renderer gpu --width 3440 --height 1440 --aspect auto
```

En Linux con el SDK SDL3, usar las órdenes de CMake de macOS y ejecutar `build/release/TerminatorRampageRE`. El objetivo de controles Cocoa se omite. Para dependencias en un prefijo privado se admite CMAKE_PREFIX_PATH.

## Diagnóstico

Con la variable app anterior, estos ejemplos usan directamente la instalación del escritorio.

```sh
"$app" --inspect-data --validate-assets --validate-levels
"$app" --headless --validate-scenes --renderer cpu
"$app" --validate-scenes --renderer gpu --windowed --width 960 --height 720
"$app" --level 9 --renderer auto --aspect 21:9 --fov 78
"$app" --play-flc PCDEATH.FLC
"$app" --play-music WALK_1.XFM
"$app" --headless --play-music INTRO.XMI
"$app" --skip-intro --original
"$app" --level 1 --headless --frames 2 --capture /tmp/tr-first-frame.png
build/release/tr_art "$HOME/Desktop/RAMPAGE" T8001.CFA 0 > /tmp/tr-preview.ppm
```

El destino de captura PNG debe ser nuevo y externo a la instalación. Una captura sin límite se toma en el primer cuadro. Con `--frames N` se guarda el último. Las partidas de diagnóstico por `--level` no ocupan ranuras ordinarias. `--original` elige explícitamente mundo de 320 × 200 a 4:3, FOV 90° y HUD al 100 %. Se conserva el FOV del perfil anterior en un inicio normal. Defaults selecciona 90°. Otras relaciones disponibles son auto, 4:3, 16:9 y 21:9. Auto aprovecha todo el ancho en 3440 × 1440. La opción de inicio `--hidpi` solicita la densidad nativa. En Retina a 2× una ventana de 640 × 480 produce 1280 × 960 píxeles. La conversión de clics tiene en cuenta esa diferencia. Las opciones de ventana incluyen `--fullscreen`, `--windowed`, `--width`, `--height`, `--no-vsync` y `--fps`, donde cero quita el límite. El registro World renderer informa del backend efectivo.

## Diagnóstico añadido en TR-003

Desde la raíz del proyecto, elegir una carpeta vacía externa a la instalación para los mosaicos de investigación privada. Las imágenes contienen material original y quedan fuera de Git.

```sh
app=./build/release/TerminatorRampageRE.app/Contents/MacOS/TerminatorRampageRE
"$app" --data-dir "$HOME/Desktop/RAMPAGE" --play-voc STEAM1.VOC
"$app" --data-dir "$HOME/Desktop/RAMPAGE" --benchmark-limited --fps 60 --no-vsync --frames 120 --renderer cpu --level 9
cmake --build build/release --target tr_contacts
./build/release/tr_contacts "$HOME/Desktop/RAMPAGE" "$(mktemp -d)"
```

`--benchmark` mide sin el limitador de fotogramas. `--benchmark-limited` permite incluir la espera en el tiempo de cuadro. Las [mediciones](testing/performance3.md) indican las opciones exactas.


## Rendimiento de la planta 17

Desde la raíz, comparar las dos rutas con los mismos ajustes. La primera presenta en la ventana. La segunda compone el cuadro completo a la resolución indicada y lee un píxel por cuadro para esperar al dispositivo. El tiempo de presentación incluye esa lectura. El giro usa el reloj real del juego.

```sh
app=./build/release/TerminatorRampageRE.app/Contents/MacOS/TerminatorRampageRE
for mode in --benchmark --benchmark-offscreen
do
  "$app" --data-dir "$HOME/Desktop/RAMPAGE" "$mode" --windowed --frames 600 --level 17 --renderer gpu --width 3440 --height 1440 --aspect auto --fov 78 --no-vsync
done
```

Comprobar las líneas `Frame cap`, `World renderer` y `Verified world texture`. El tamaño de la ventana puede estar limitado por el escritorio. Para medir CPU se sustituye `gpu` por `cpu`. La [comparación emparejada](TR-008.md) usa un reloj fijo para repetir los mismos giros.
