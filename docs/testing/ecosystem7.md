# TR-007E. Compatibilidad con los consumidores de Vortex

Se comprueba el perfil predeterminado de Vortex en cuatro consumidores externos. La comparación fija el consumidor, los recursos, la escena y el backend. Cada BMP de la candidata se contrasta con su homólogo de control, incluido el encabezado. Esta prueba detecta cambios de salida incluso de un byte. La fidelidad a DOS y la igualdad entre CPU y Metal se evalúan por separado en el informe de Rampage.

## Selección del motor

El control de Vortex parte de `84cf046`. Los números de revisión de los juegos identifican la base de trabajo. Se incluyeron las ediciones locales sin confirmar. Las pruebas se ejecutaron sobre copias APFS dentro de `research/tr007/ecosystem/src`, sin operaciones de escritura sobre los repositorios de los consumidores. Los originales empleados en las pruebas también se copiaron.

| Consumidor | HEAD | Selección de la compilación | Puntos de entrada comprobados |
| --- | --- | --- | --- |
| In Extremis RE | `bca8ed3` | `EXTREMIS_USE_INSTALLED_VORTEX=ON`, `Vortex_DIR` | `src/extremis/render/first_person/presentation/first_person_view.cpp`, `gpu_view.cpp` y `scene/world_lights.cpp`. RenderWorkers, renderCatalog y el campo de radiancia |
| Zero Tolerance RE | `0922aeb` | `Vortex_DIR`, `ZT_EXPECT_VORTEX_FINGERPRINT` | `src/presentation/scene.cpp`. WallRows, proyección de la columna emparejada, muestras del catálogo, dos capas de sprites y renderizado CPU y GPU |
| Vortex Editor | `ad7fa77` | `Vortex_DIR`, `VORTEX_EDITOR_EXPECT_FINGERPRINT` | `src/preview.cpp`. Preview3D construye RegionLayer con alturas y materiales. Las sobrecargas previas de renderWithRegions siguen realizando la composición CPU y GPU |
| Wrath of Earth RE | `2e05ee0` | `FETCHCONTENT_SOURCE_DIR_VORTEX` explícito, sin descarga | `src/render/level_renderer.cpp`. GridTrace con rayos y pendientes tabuladas, IndexedLighting, IndexedGridFrame y gpu::IndexedGridScene. El perfil dinámico selecciona withRadiance |

Compilación Release en macOS 26.6.2 arm64 con AppleClang 21 y SDL 3.4.22. Vortex 0.1.0, API 2, ABI 5, CPU, GPU, FM y SDL3 activos. Se usó Metal en Apple M5. La identidad se determinó con el SHA-256 de `VortexSourceManifest.txt` generado por CMake.

| Vortex | Huella |
| --- | --- |
| Control | `2dfcf4ae8f7f9d13e17c0f22a27731ad59714bbce15527f69a08c18f1debdb47` |
| Candidata inicial | `e4c02c1a66bd1c14c8ba46aea5bdf95f14f7c57498036143b3951a5c21d59300` |
| Candidata final | `945867731ad93b7dc6d8d5017e5a4e456c9baaf98c656432f4cf0d503f2db26e` |

La herramienta [verify.py](../../tools/tr007/ecosystem/verify.py) lee el archivo `.identity` generado por `vortex_record_product` para cada ejecutable, comprueba los hashes del binario y de las bibliotecas estáticas indicadas y resuelve las rutas de CPU y GPU en `link.txt`. El manifiesto de Wrath debe coincidir con el del SDK instalado. Sus archivos estáticos se verifican contra su propio enlace, porque los directorios y opciones del subproyecto pueden cambiar el binario. [mirror.py](../../tools/tr007/ecosystem/mirror.py) verifica la instantánea del motor sobre todas las entradas usadas por CMake. El manifiesto recalculado se compara byte a byte con ambos manifiestos de compilación.

La compilación final usa la comprobación añadida en `src/vortex/render/first_person/planes/discrete_rows.cpp`. Su SHA-256 `f622f5b8709b401754ab3e3c9333e511352686aadc3158512d969c53831e0a1a` coincide en el archivo fuente y en los manifiestos de compilación.

## Escenas y controles

La candidata final `94586773` superó las mismas 254 pruebas que el control sin omisiones. Los 333 BMP de CPU y los 333 de Metal coinciden íntegramente entre revisiones. También coinciden las 12 trazas de Zero Tolerance. El expediente final se conserva en `research/tr007/ecosystem/results.json`. La primera candidata produjo los mismos resultados y se conserva por separado en `research/tr007/ecosystem/e4c-candidate/results.json`.

| Consumidor | CTest por revisión | BMP por backend | Cobertura adicional |
| --- | ---: | ---: | --- |
| In Extremis RE | 85/85 | 307 | Arranque del ejecutable en sesión de prueba y 102 casos con iluminación desactivada, original y Vortex |
| Zero Tolerance RE | 33/33 | 6 | Seis secuencias de 64 pasos. Se contrasta el estado publicado y el resumen de cada secuencia de imágenes |
| Vortex Editor | 25/25 | 8 | Cuatro posiciones de VerticalShowcase, cada una a 427 × 320 y 640 × 320 |
| Wrath of Earth RE | 111/111 | 12 | Seis poses, cada una con iluminación original y Vortex |
| Total | 254/254 | 333 | 666/666 BMP idénticos |

- **In Extremis RE.** `--vortex-play` abre el nivel inicial, recibe la solicitud sin cambios y publica `Ready level=0 changes=0`. La captura de arranque mide 1920 × 1200. La utilidad del consumidor `tools/lighting_validation.cpp` prueba a 960 × 540 puertas cerradas, abiertas y parciales, animaciones, actores, sombras, disparos, apagones, diferentes bancos y cambios de modo. La secuencia 0, 1, 2, 1, 0, 2 comprueba la repetibilidad al cambiar de iluminación. La utilidad rechaza una selección de backend distinta de la solicitada.
- **Zero Tolerance RE.** Se usa la ROM local, los niveles 1, 9, 17, 25, 32 y 40 y el mismo guion de avance, giro, retroceso, desplazamiento lateral y disparo. `src/app/session.cpp` acumula un resumen del framebuffer en cada paso con `--trace`. Se cotejan también nivel, tick, posición, rumbo, salud, enemigos y fin de partida. Solo se excluyen las duraciones de ejecución. Las imágenes finales miden 320 × 224. Las pruebas `walls`, `blood_pairs`, `actors`, `scenes`, `gpu` y `simulation` aportan comprobaciones específicas.
- **Vortex Editor.** [preview.cpp](../../tools/tr007/ecosystem/preview.cpp) se enlaza con las bibliotecas reales de `ShowcaseTests` sin modificar el editor. Requiere el presentador Metal y comprueba el backend efectivo tras cada actualización. La lectura SDL se limita al rectángulo de la previsualización y solo se usa en la prueba. Se ejercitan los suelos, techos, paredes, plataforma elevada, galería y sprites del documento VE-016. Las pruebas `Materials` comparan color y profundidad detrás de la máscara. `ShowcaseCPU`, `ShowcaseGPU`, `Regions` y `Preview3D` prueban la navegación y los cambios de altura. La batería incluye puertas, iluminación, sprites e intercambio con LevelKit.
- **Wrath of Earth RE.** El ejecutable usa `--smoke-test --world-only --pose` con `initial`, `blackout`, `door-lateral`, `subducator`, `drift-008` y `alien-key`. Cada captura mide 256 × 164. En cada `diagnostics.log` se verifica `scene=CPU` o `scene=GPU api=metal`. Se comprueba además la proyección tabulada y el color mediante `primary_reference`, `secondary_faces`, `shade_tables_reference`, `gpu_level_reference`, `dynamic_lighting`, `dynamic_lighting_gpu`, `lighting_sequence` y `lighting_sequence_gpu`.

Un ensayo de control de In Extremis forzó globalmente `SDL_AUDIO_DRIVER=dummy` y fallaron `original_audio` y `native_audio`. El ajuste externo impedía seleccionar el controlador deliberadamente inexistente en `tests/audio_tests.cpp`. Al dejar la selección en manos de estas pruebas pasaron las 85. Se conservó `base/Extremis/ctest-override.log` y se aplicó la misma configuración corregida a ambas compilaciones.

## Compatibilidad de enlace

[abi.py](../../tools/tr007/ecosystem/abi.py) conserva los objetos y archivos estáticos de los consumidores compilados con las cabeceras de control. Cambia en la orden de enlace las bibliotecas de Vortex y el destino del ejecutable. Ejecuta los juegos y, para Editor, el cliente de previsualización enlazado con su biblioteca UI original. Así se comprueba el uso binario de las firmas anteriores sin recompilar al consumidor. Cada candidata produjo 54/54 BMP idénticos al control, desglosados en 2 de In Extremis, 12 de Zero Tolerance, 16 del editor y 24 de Wrath. El inventario `nm -gU` de funciones C++ de Vortex con símbolo T pasó de 350 a 357 en CPU y de 201 a 204 en GPU. La única firma retirada fue la del método privado `gpu::SceneRenderer::renderScene`. Los recuentos se refieren a símbolos de los archivos estáticos, incluidos los internos. Esta prueba cubre los clientes ejecutados, el compilador y la plataforma indicados.

El volcado de registros de AppleClang con `-fdump-record-layouts` coincide para los 14 tipos examinados, incluidos tamaño, alineación y desplazamientos. Se comprobaron `View`, `WallSample`, `SceneStyle`, `RenderBuffers`, `RenderWorkers`, `RegionLayer`, `SceneMaterials`, `SceneRenderer`, `SceneRenderer::RegionSlots`, `Planes`, `Walls`, `WallTexels`, `PlaneTile` y `HorizontalSpan`. Los volcados, diferencias de símbolos y órdenes de reenlace se guardan en `research/tr007/ecosystem/abi/<huella>`. En el cliente auxiliar de Editor, el análisis estático de AppleClang y clang-tidy con la política de Vortex no encontraron diagnósticos propios. Las advertencias de macros de SDL aparecen en `base/Editor/tidy.log`.

## Medición adicional en Vortex Editor

Se utilizó `tests/door_preview.cpp` con `examples/VE-018/DoorShowcase.velevel` y `--gpu`. La prueba recorre CPU y Metal y comprueba el backend efectivo. [editor_timing.py](../../tools/tr007/ecosystem/editor_timing.py) ejecutó ocho sesiones en el orden ABBA BAAB, con A de control y B final. Para cada backend y sesión se descartan cuatro iteraciones y se miden 60 pasos de una puerta en movimiento a 800 × 450. Se incluyen el avance de la hoja, `Preview3D::update`, `SDL_RenderClear` y `SDL_RenderTexture`. La medición termina antes de `SDL_RenderPresent`. En Metal se mide el tiempo de envío en el host, sin esperar a la finalización de la GPU.

| Indicador en ms | Control, mediana de 4 series | Rango | TR-007, mediana de 4 series | Rango |
| --- | ---: | ---: | ---: | ---: |
| CPU, mediana | 2,263 | 2,168–2,654 | 2,136 | 1,967–2,570 |
| CPU, p95 | 3,614 | 3,009–5,195 | 3,229 | 2,805–4,076 |
| Metal, mediana | 1,465 | 1,443–1,576 | 1,466 | 1,444–1,618 |
| Metal, p95 | 1,903 | 1,727–2,085 | 2,005 | 1,794–2,144 |

Los rangos se solapan y estas observaciones no permiten atribuir al cambio una mejora o regresión sistemática. La prueba conserva los estadísticos calculados por el propio consumidor en `timing/<huella>/samples.json`.

Este control aporta 38 PNG por revisión, independientes de los 666 BMP. Coinciden los 36 encuadres de las seis puertas al 0 %, 47 % y 100 % en ambos backends y el plano del editor. La comparación estricta de los 38 PNG detectó una diferencia en `inspector.png`. Se conservan las dos capturas completas. En el inspector de 2880 × 1612 cambiaron 255 píxeles, todos entre X 1264–1280 e Y 185–206. Corresponden al último dígito del indicador de tiempo de fotograma, que muestra 8,4 ms y 8,3 ms. El código de `src/preview.cpp`, líneas 441–450, dibuja ese dato a partir de `io.Framerate` después de la textura de la escena. El informe de la prueba identifica por separado cualquier cambio en esa ventana para revisarlo. No se aplicaron máscaras a los archivos. Los originales y los registros están en `timing/<huella>/{base,actual}/0`.

## Dictamen de compatibilidad

**COMPLIANT** para los cuatro recorridos anteriores en macOS, con el perfil opcional desactivado. La prueba de regresión mantiene a los consumidores como clientes de las bibliotecas públicas. El contrato de muestreo sigue siendo optativo. La comparación de `research/tr007/initial` con `research/tr007/ecosystem/post` verificó el mismo HEAD, estado de Git, índice, diferencias y SHA-256 de archivos rastreados y no rastreados sin ignorar en los cuatro consumidores. No se modificaron sus fuentes. No se probó Windows, Vulkan ni Direct3D 12. La validación no cubre todas las sesiones interactivas posibles.

## Reproducción

Los comandos se ejecutan en la raíz del port con un laboratorio nuevo, la copia de control en `research/tr007/engine-base`, los cuatro consumidores vecinos, sus recursos locales y las dependencias ya disponibles en `build/release/_deps/ymfm-src` y `../Vortex-Editor/build/_deps/nlohmann_json-src`. [snapshot.sh](../../tools/tr007/ecosystem/snapshot.sh) requiere el soporte de copia por clonación de macOS. Una vez establecida la línea base puede repetirse únicamente el bloque de la candidata.

```sh
export PYTHONDONTWRITEBYTECODE=1
bash tools/tr007/ecosystem/snapshot.sh
bash tools/tr007/ecosystem/compile.sh base
python3 tools/tr007/ecosystem/verify.py base

bash tools/tr007/ecosystem/compile.sh actual
python3 tools/tr007/ecosystem/verify.py actual
python3 tools/tr007/ecosystem/compare.py
python3 tools/tr007/ecosystem/abi.py
python3 tools/tr007/ecosystem/editor_timing.py
```

[compile.sh](../../tools/tr007/ecosystem/compile.sh) usa compilaciones externas en `build/ecosystem7`. Las evidencias locales quedan en `research/tr007/ecosystem`. Cada subdirectorio de `base` y `actual` conserva la identidad, enlace, registro de CTest, comandos, inventario SHA-256 y capturas. [compare.py](../../tools/tr007/ecosystem/compare.py) exige el mismo conjunto de pruebas y fotogramas y lee ambos BMP completos en memoria para cotejarlos. Los archivos privados y las capturas quedan fuera de Git.
