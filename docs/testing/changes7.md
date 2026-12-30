# TR-007 · Estado de los repositorios y cambios

Las dos instantáneas privadas de research/tr007 incluyen la revisión, el índice Git, el estado con todos los archivos sin seguimiento, las diferencias preparadas y sin preparar y los SHA-256 de los ficheros rastreados y no ignorados. Los directorios de laboratorio, capturas y compilación son salidas locales ignoradas. No se han añadido al índice. No hubo commits, publicaciones, tags ni cambios de revisión.

| Árbol | Base Git | Estado inicial | Resultado |
|---|---|---|---|
| TerminatorRampageRE | Sin HEAD | 217 archivos sin seguimiento | Cambios locales detallados debajo. Ningún archivo previo perdido |
| VortexEngine | 84cf046 | Limpio | Sobrecargas opcionales, ejecutores, shaders, pruebas y documentación |
| InExtremisPort | bca8ed3 | Submódulo con cambios y 10 archivos sin seguimiento | Idéntico |
| WrathOfEarthRE | 2e05ee0 | Limpio | Idéntico |
| ZeroToleranceRE | 0922aeb | Limpio | Idéntico |
| Vortex-Editor | ad7fa77 | 1115 archivos sin seguimiento | Idéntico |
| Vortex-Engine | cbcd2cf | Limpio, árbol inactivo | Idéntico |

El recuento incluye cabeceras públicas e internas, C++ y shaders bajo src e include. Excluye herramientas de investigación, CMake, documentación, pruebas y datos de medición. Se cuentan líneas de texto con SequenceMatcher sin autojunk frente a las copias anteriores a la intervención. A indica un archivo nuevo y M un archivo que ya existía, incluso si carecía de seguimiento en Git.

## TerminatorRampageRE

64 archivos afectados, 6 de implementación. 298 líneas de implementación añadidas y 94 retiradas.

| Acción | Implementación | Añadidas | Retiradas |
|---|---|---:|---:|
| A | `src/plane_sampling.h` | 44 | 0 |
| M | `src/scene.cpp` | 77 | 50 |
| M | `src/simulation/lighting.h` | 6 | 3 |
| M | `src/simulation/target.cpp` | 9 | 41 |
| A | `src/sprite_sampling.h` | 92 | 0 |
| A | `src/wall_sampling.h` | 70 | 0 |

### Pruebas, construcción, documentación y medición

- M `CMakeLists.txt`
- M `PROGRESS.md`
- M `README.md`
- A `docs/TR-007.md`
- M `docs/architecture.md`
- M `docs/build.md`
- M `docs/compatibility.md`
- A `docs/fidelity/edges7.csv`
- A `docs/fidelity/fixed7.csv`
- A `docs/fidelity/groups7.csv`
- A `docs/fidelity/level17.csv`
- A `docs/fidelity/long7.csv`
- M `docs/fidelity/matrix.md`
- A `docs/fidelity/offsets7.csv`
- A `docs/fidelity/performance7.csv`
- A `docs/fidelity/sprites7.md`
- A `docs/fidelity/texels7.csv`
- A `docs/fidelity/turns7.csv`
- A `docs/fidelity/views7.csv`
- A `docs/fidelity/visual7.csv`
- A `docs/fidelity/walls7.csv`
- A `docs/fidelity/walls7.md`
- A `docs/integration/regional7.md`
- M `docs/known-issues.md`
- A `docs/testing/changes7.md`
- A `docs/testing/ecosystem7.md`
- A `docs/testing/performance7.md`
- M `tests/main.cpp`
- A `tests/plane_sampling.cpp`
- A `tests/sprite_sampling.cpp`
- A `tests/wall_sampling.cpp`
- A `tools/tr007/bench.py`
- A `tools/tr007/consumer/CMakeLists.txt`
- A `tools/tr007/consumer/main.cpp`
- A `tools/tr007/diagnostics.py`
- A `tools/tr007/ecosystem/abi.py`
- A `tools/tr007/ecosystem/compare.py`
- A `tools/tr007/ecosystem/compile.sh`
- A `tools/tr007/ecosystem/editor_timing.py`
- A `tools/tr007/ecosystem/mirror.py`
- A `tools/tr007/ecosystem/preview.cpp`
- A `tools/tr007/ecosystem/snapshot.sh`
- A `tools/tr007/ecosystem/verify.py`
- A `tools/tr007/holdout.py`
- A `tools/tr007/landing.py`
- A `tools/tr007/level17.py`
- A `tools/tr007/measure.py`
- A `tools/tr007/measure_calls.cpp`
- A `tools/tr007/sprites/controls.py`
- A `tools/tr007/sprites/observe.py`
- A `tools/tr007/sprites/offset_views.py`
- A `tools/tr007/sprites/order.py`
- A `tools/tr007/sprites/trace.py`
- A `tools/tr007/texels.py`
- A `tools/tr007/turns.py`
- A `tools/tr007/walls/controls.py`
- A `tools/tr007/walls/edges.py`
- A `tools/tr007/walls/gap.cpp`

## VortexEngine

26 archivos afectados, 20 de implementación. 1180 líneas de implementación añadidas y 39 retiradas.

| Acción | Implementación | Añadidas | Retiradas |
|---|---|---:|---:|
| M | `include/vortex/gpu/planes.h` | 1 | 0 |
| M | `include/vortex/gpu/scene_materials.h` | 29 | 5 |
| M | `include/vortex/gpu/scene_renderer.h` | 13 | 1 |
| M | `include/vortex/gpu/walls.h` | 8 | 0 |
| A | `include/vortex/render/first_person/regional_sampling.h` | 62 | 0 |
| M | `include/vortex/render/first_person/render_workers.h` | 4 | 0 |
| M | `include/vortex/render/first_person/scene_renderer.h` | 6 | 0 |
| A | `include/vortex/render/first_person/walls/wall_sampling.h` | 51 | 0 |
| M | `src/vortex/gpu/planes.cpp` | 14 | 0 |
| M | `src/vortex/gpu/planes.hlsl` | 27 | 3 |
| M | `src/vortex/gpu/planes.metal` | 17 | 5 |
| M | `src/vortex/gpu/scene_renderer.cpp` | 61 | 5 |
| M | `src/vortex/gpu/walls.cpp` | 55 | 0 |
| M | `src/vortex/gpu/walls.hlsl` | 21 | 6 |
| M | `src/vortex/gpu/walls.metal` | 21 | 6 |
| A | `src/vortex/render/first_person/planes/discrete_rows.cpp` | 242 | 0 |
| A | `src/vortex/render/first_person/planes/discrete_rows.h` | 35 | 0 |
| M | `src/vortex/render/first_person/scene_renderer.cpp` | 32 | 8 |
| A | `src/vortex/render/first_person/walls/sampled_walls.cpp` | 445 | 0 |
| A | `src/vortex/render/first_person/walls/sampled_walls.h` | 36 | 0 |

### Pruebas, construcción, documentación y medición

- M `docs/rendering.md`
- M `src/vortex/CMakeLists.txt`
- M `tests/vortex/CMakeLists.txt`
- A `tests/vortex/regional_sampling.cpp`
- M `tests/vortex/scene_residency.cpp`
- A `tests/vortex/wall_sampling.cpp`
