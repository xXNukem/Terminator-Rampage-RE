# Compilación y ejecución

## Beta pública 0.1.0-beta.3

Para jugar, descarga el [ZIP de tu plataforma](https://github.com/xXNukem/Terminator-Rampage-RE/releases/tag/v0.1.0-beta.3) y extráelo. Necesitas tu instalación original de DOS. La [guía de inicio](README-es.md) explica cómo elegir la carpeta y configurar el juego.

Para desarrollar se usan Git, CMake 3.21 o posterior, C++17 y SDL3 3.4 con el paquete de CMake. En una compilación nueva CMake descarga [Vortex Engine 2458902](https://github.com/xXNukem/Vortex-Engine/tree/245890276b11dd48d41ebc4d2e53c519c121b4e8) y aplica [el parche de renderizado](../packaging/vortex.patch) dentro del árbol de compilación. Vortex descarga ymfm. La primera configuración requiere conexión para ambas dependencias. Los archivos descargados se verifican por SHA-256. La huella histórica del manifiesto en macOS es `b7c9f59476efb45435276b96a2dae692c9b0abeed09412ca39eecc5c86de6ef3`.

Vortex aporta la preparación paralela, la caché de sprites y las transferencias de profundidad. El parche conserva el muestreo discreto regional y las extensiones de paredes de TR-007 y TR-008. Se requiere recompilar las bibliotecas estáticas con ABI 6. Se conserva la licencia MIT del motor. El motor y el port se compilan juntos para mantener las mismas cabeceras y bibliotecas. Para trabajar con una copia propia indica `-DFETCHCONTENT_SOURCE_DIR_VORTEX=/ruta/a/VortexEngine`. Esa copia debe tener ya las extensiones. CMake la utiliza sin modificarla. Las cachés de desarrollo antiguas pueden conservar esta opción. Para probar la descarga predeterminada usa un directorio de compilación nuevo.

## Preparar los paquetes

Ejecuta los scripts desde la raíz en el sistema correspondiente. Ambos escriben en `build/distribution`. Si ya existe el paquete anterior, muévelo junto con su carpeta de preparación antes de volver a ejecutar el script.

- **macOS**. Con Xcode o las herramientas de línea de órdenes, Git y CMake, ejecuta `bash packaging/macos.sh`. El script compila SDL 3.4.22 estática, genera arm64 y x86_64 para macOS 13 o posterior, revisa las bibliotecas enlazadas y firma localmente la aplicación. La firma es ad hoc y carece de notarización.
- **Windows x64**. Con Visual Studio 2022 y su carga de escritorio C++, PowerShell 7.3 o posterior, Git y CMake, ejecuta `pwsh -File packaging/windows.ps1`. El script verifica SDL3 y DXC, genera los shaders DXIL y SPIR-V, compila con MSVC y coloca SDL3.dll junto al ejecutable. El binario se distribuye sin firma.

[GitHub Actions](../.github/workflows/packages.yml) ejecuta las comprobaciones sin datos del juego. La validación completa con recursos originales se realiza localmente. Los ZIP incluyen instrucciones y licencias.

## Imagen de Vortex y datos privados

CMake incorpora el PNG oficial de `docs/images/vortex-engine-logo.png` desde la copia de Vortex. Con un SDK instalado se busca por defecto en la copia hermana. Se puede indicar el PNG original mediante `-DTR_VORTEX_LOGO=/ruta/a/vortex-engine-logo.png`. SDL 3.4 lo lee en memoria. Los menús, tipografías, imágenes FLC, puntero y efectos del juego se leen durante la ejecución desde la instalación local. Se necesita la edición compatible de RAMPAGE.EXE para el puntero DOS. Si falta, se solicita una instalación completa.

Las sesiones con `--frames`, `--headless`, `--level`, reproducciones directas o mediciones omiten la escritura de preferencias. Para validar las nuevas pantallas véase [TR-UI-001](TR-UI-001.md).

## macOS

Desde el directorio del proyecto, con SDL3 instalado, ejecutar los siguientes comandos.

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

Se admite abrir el paquete de aplicación en Finder. La compilación de desarrollo enlaza las bibliotecas locales. El ZIP de distribución incluye SDL3 estática. El orden de resolución es argumento explícito o, en su ausencia, carpeta del EXE o del paquete .app y preferencia guardada. Si la carpeta falta se ofrece el selector en ejecución interactiva. Para forzar el selector usar `--browse`. La ruta de instalación y los ajustes se escriben al salir normalmente. La aplicación usa SDL_GetPrefPath con Vortex y TerminatorRampageRE. En macOS corresponde normalmente a `~/Library/Application Support/Vortex/TerminatorRampageRE/`.

## Windows x64 y Linux

TR-008 verificó el enlace cruzado x64 para CPU con LLVM-MinGW UCRT y SDL 3.4.22. El ejecutable de prueba y sus DLL están en `build/tr008/windows-x64`. Para esta beta se usa el script anterior. La prueba interactiva de la campaña con GPU en hardware Windows sigue pendiente. Para compilar solo CPU usar `-DVORTEX_ENABLE_GPU=OFF` en un directorio nuevo y ejecutar con `--renderer cpu`. Linux sigue pendiente. En Windows, abrir una consola de herramientas de Visual Studio con SDL3 para x64 y las herramientas que requiere el backend GPU de Vortex. Con los paquetes localizables por CMake se puede usar lo siguiente desde PowerShell.

```powershell
cmake -S . -B build/windows -A x64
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
