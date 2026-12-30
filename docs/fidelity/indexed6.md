# TR-006 · Compatibilidad de iluminación indexada con Vortex

## Resultado

La prueba aislada de [tests/indexed.cpp](../../tests/indexed.cpp) dio **552.960/552.960 píxeles RGBA idénticos entre CPU y Metal**. Se midieron 60 cuadros de 96 × 96 con la implementación de Vortex y los recursos de la instalación privada. Cada una de las tres escenas reutilizó su catálogo durante veinte cuadros. El primer píxel diferente haría fallar la prueba con el número de cuadro, coordenadas y ambos valores empaquetados. La ejecución Metal solicita explícitamente MSL y el controlador `metal` en un dispositivo fuera de pantalla. No admite sustitución por CPU.

La prueba fija la tabla solicitada y el perfil de proyección para aislar la traducción, el orden de transparencia, la residencia y la composición. La equivalencia de dos rutas de Vortex en esta escena deja por contrastar con DOS la elección de tabla por coordenada y el muestreo geométrico del port. El ensayo tampoco reproduce los mapas completos. Utiliza tres juegos de materiales reales sobre una cuadrícula controlada de 6 × 5.

| Planta de origen | Suelo | Techo | Pared | Profundidad plano / pared / actor en celdas | Escala pared / actor |
|---|---|---|---|---|---|
| 1 | FLRCPT01.IMG | CEILNG01.IMG | WH18L01.IMG | 1 / 2,5 / 1 | 12 / 32 |
| 16 | FLR02L07.SET | CEILNG07.IMG | WO05L07.IMG | 1,5 / 3,5 / 2 | 9 / 16 |
| 32 | FLR01L31.IMG | FLR01L31.IMG | WSET2L31.SET | 1,25 / 2,75 / 1,25 | 11 / 25 |

La escala es el parámetro entero de semialtura proyectada, previo a la cobertura de extremos. Se verifican profundidad y escala contra los valores de la tabla. El ojo cambia de posición entre perfiles. El horizonte central y la distancia constante para cada fila de un perfil preservan las coordenadas del muestreo durante los cambios de luz. Las alturas físicas arbitrarias de ojo, plataformas y volúmenes del juego se conservan en su ruta regional. `GridPlaneView` empareja los dos planos alrededor del horizonte y carece de un parámetro de elevación por región.

## Qué verifica cada pasada

1. Dos cuadros de identidad, sin actor y con el fotograma 0 de TARGMGUA.CFA, recuperan el índice de origen en el canal rojo de una paleta diagnóstica biyectiva. Así se distinguen índices que comparten un color en BITENG.COL. Se exige cobertura de suelo, techo, pared y actor. Se cotejan las columnas proyectadas y las filas de la imagen con los valores originales. En los tres perfiles hay 1.196 muestras opacas y 6.716 transparentes.
2. Dieciséis cuadros aplican sucesivamente las dieciséis filas de [shadeTable](../../src/assets/shade_table.cpp). La expectativa independiente de la selección de variante es `BITENG[tabla[fila][índice original]]` en cada píxel, 442.368 comprobaciones de color. La paleta real sustituye a la diagnóstica sin recargar texturas. La sonda usa la tabla primaria de B792h en todos los receptores para poder probar las dieciséis traducciones. La adaptación de la fila terminal de planos de BE64h corresponde al producto.
3. Un cuadro conserva el fondo en la fila 4 y selecciona la fila 15 en el actor. Todo texel opaco del actor se traduce a índice 0 y sigue ocultando el fondo. Solo el cero de origen lo deja visible. Esta prueba separa la máscara del índice traducido y del color RGB.
4. Un cuadro comprueba emisión con una máscara de laboratorio, activada en índices impares, y ganancia RGB aditiva cero. Al desactivar la traducción en los texeles marcados cambian, respecto a la fila 4, 1.490 muestras de techo, 2.946 de suelo, 2.768 de pared y 660 de actor. La elección de impares solo genera un estímulo reproducible. No se asigna a materiales del juego ni aporta evidencia de qué índices emitían luz en DOS.

## Límite medido en los recursos reales

[tools/tr006/probe/native.cpp](../../tools/tr006/probe/native.cpp) sitúa cada fotograma a una celda del ojo sin oclusores, con proyección válida, y comprueba la respuesta de `prepareIndexedBillboards`. También expande los índices con las 13 paletas regulares de [SceneMaterials](../../src/render/scene_materials.h) y `sprites::Bank::appendIndexed`. Se comparan dimensiones, plano de índices y RGB de cada texel contra la tabla original. El censo recorre todas las imágenes de las dos extensiones e incluye recursos de interfaz y de efectos.

| Formato | Fotogramas | Admitidos por prepareIndexedBillboards | Índices de origen | Índices distintos de 0 | Colores comprobados en el banco |
|---|---:|---:|---:|---:|---:|
| CFA | 750 | 40 | 8.331.758 | 2.273.744 | 108.312.854 |
| DFA | 530 | 0 | 3.544.672 | 2.097.018 | 46.080.736 |
| Total | 1.280 | 40 | 11.876.430 | 4.370.762 | 154.393.590 |

Los 40 aceptados corresponden a los veinte fotogramas de TARGMBOR.CFA y los veinte de TARGMGUA.CFA. En los 1.240 restantes Vortex devuelve `Expected a 64x64 index plane`. Por ejemplo, el fotograma 2 de T8001.CFA mide 132 × 125 y contiene 13.634 ceros. Reducirlo a un cuadrado de 64 alteraría su rejilla original. El banco usado por el port conservó las 1.280 imágenes y los 154.393.590 colores esperados. La verificación del banco cubre la expansión de materiales, sin atribuir a esos texeles una comparación adicional de fotogramas de pantalla.

## Auditoría de las interfaces

Se verificó el checkout hermano de Vortex Engine, revisión `84cf04622d9da3f0f34c270cfcd33273c702d9b2`, sin cambios locales. Las rutas siguientes son relativas al motor. La revisión propia aplicó la guía local `vortex-architecture-review` y el contrato VORTEX-ARCH-001, en particular ARCH-013, ARCH-014 y ARCH-017. Las interfaces públicas se encuentran en `include/vortex` y sus ejecutores en `src/vortex`.

| Interfaz o ejecutor | Responsabilidad, límites y comprobación |
|---|---|
| `core/graphics/indexed_lighting.h` | `IndexedLighting` toma prestadas las filas de selectores, las traducciones de 256 entradas y el contexto de celdas. La profundidad se satura en la última columna disponible. Un selector fuera del rango usa la alternativa explícita o identidad. La sonda fuerza una columna por selector y mantiene los datos vivos hasta terminar cada composición. Se comprueba que una tercera fila accesible con dos residentes sirve para traducción temporal y rechaza obtener un identificador de material residente. |
| `render/first_person/raycast/tabulated_projection.h` | `tableColumns` usa dirección, desplazamientos nativos, escala entera y ángulo en cuatro cuadrantes. `projectGridColumns` calcula cruces en 16.16, con la dirección central como referencia. El recorrido de celdas avanza de cerca a lejos por columna. En la coincidencia de ejes se usa Y. La sonda proporciona rayos paralelos al eje X para que no varíe la profundidad lateral. `vortex_grid_planes` ejercita además reflexión, interpolación angular, productos negativos, esquinas y entrantes. |
| `render/first_person/walls/tabulated_walls.h` | `GridWallProfile` requiere pared cuadrada de lado par y columnas contiguas. La sonda reorganiza la imagen de 64 × 64 por columnas sin remuestrearla. La escala resulta de dividir el numerador por la profundidad limitada por el plano cercano. `primary` devuelve dos intervalos alrededor del horizonte. El perfil permite bandas superiores y orientación de U por cara. Se verifican con `vortex_tabulated_walls`. |
| `render/first_person/planes/grid_planes.h` | `GridPlaneView` usa anchura nativa par, semialtura, escala entera, origen y dirección 16.16 y una tabla de distancias positivas. Se divide la distancia por la focal antes del producto fijo. `renderGridPlanes` recorre las mismas filas para la escritura CPU y para emitir intervalos a la GPU. El techo admite una clave para revelar el panorama. El suelo y el techo de cada intervalo comparten selección de tabla. |
| `render/first_person/sprites/indexed_actors.h` y `indexed_billboards.h` | `IndexedActorLayer` elige imagen y estilo, conserva el orden estable de empates y recorta por profundidad estrictamente anterior a la pared. El proyector exige 64 × 64 y 4.096 índices. El cero de origen se descarta antes de traducir. Las columnas resultantes ya contienen índices de paleta. |
| `render/first_person/indexed_columns.h` e `indexed_grid.h` | `IndexedGridFrame::prepare` une el recorrido antes de publicar actores. `IndexedColumns` ordena secundarios, pared y sprites, comprueba los rangos de muestreo y conserva la fase al recortar. `ColumnSamples` liga puntero y desplazamiento con la misma variante. `compose` usa la paleta y `RenderWorkers` en CPU. `visit` permite verificar todos los identificadores de pared y alimentar la ruta GPU sin recalcular la proyección. |
| `gpu/indexed_grid_scene.h` | `replace` instala identidad seguida de 16 residentes por material. El identificador de la pared del ensayo es 34 en identidad y de 35 a 50 para las tablas. Cada uno de los 51 identificadores lógicos de las tres imágenes ofrece bloque lineal, baldosa sin clave y baldosa con clave de techo. Se añaden panorama, relleno y bloque de paleta. Son 156 entradas lógicas, con posibles regiones compartidas. Se necesita altura par, dimensiones coincidentes y catálogo vigente. |
| `gpu/prepared_span_scene.h` y `gpu/prepared_span_scene.cpp` | `PreparedSpanScene` conserva el atlas, admite sustituir un rango si el resto permanece idéntico y valida referencias, área y desplazamientos. El límite de transferencia se comprueba en píxeles de cuatro bytes frente a `UINT32_MAX/4`, además de los límites del dispositivo. Se registran filas horizontales y después columnas ordenadas. Los datos se toman prestados durante la carga. Una sustitución fallida conserva el catálogo anterior. `resolveIndexed` compone en una textura intermedia y envía la paleta a `OverlayPass`. |

### Shaders y lectura

En `src/vortex/gpu/horizontal.metal` el intervalo emplea UV con signo 16.16, repetición y textura alternativa para la clave. En `prepared.metal` la columna avanza por fase, paso, divisor y sentido mediante aritmética entera. Los dos leen el atlas sin filtrado. En la ruta indexada el rojo lleva el índice traducido y, para emisión, el verde permite recuperar el índice original. El atlas distingue emisivos por el azul. La salida intermedia reserva GBA para ganancias cuando corresponde.

`overlay.hlsl` incluye la rama compilada para Metal con `__METAL_VERSION__`. La resolución indexada consulta las tres tablas de canales de la paleta por el mismo índice. Solo cuando corresponde se aplica la respuesta de `light_response.inc`. El ensayo usa ganancia nula para distinguir traducción de paleta y modulación RGB. El destino final es `R8G8B8A8_UNORM`. `FrameReadback` devuelve los colores para la comparación exacta. La vida de la lectura, la escena y el destino termina antes de destruir el dispositivo y cerrar el subsistema de vídeo. El ensayo no abre ventana ni necesita una cadena de presentación.

### Integración con la escena del port

[SceneMaterials](../../src/render/scene_materials.h) conserva las traducciones y el contexto de selectores. `IndexedLighting::resolve`, `at` y `material` resuelven la variante y `IndexedMaterial::rgba` obtiene los colores de la paleta. Se conservan las filas 0 a 12 y la fila 13 específica del relleno terminal de planos. `TextureBank::replaceIndexed` publica los materiales por nivel de iluminación. [Scene::View](../../src/render/scene.cpp) selecciona la muestra de pared, las regiones de planos y los fotogramas del banco de sprites. La geometría mantiene sus elevaciones, máscaras y tamaños nativos. Los ejecutores de producto son `RenderWorkers::renderWithRegions` y `gpu::SceneMaterials::renderWithRegions`. La prueba de cuadrícula está separada de estos ejecutores.

La ruta de producto delega en Vortex la proyección, el muestreo de texturas, la composición y el atlas de dispositivo. El port aporta la interpretación de recursos y las reglas de selección. El cambio de nivel invalida los materiales anteriores. La prueba `indexed` exige Metal cuando se solicita y el juego conserva su política de presentación y recuperación. Esta revisión se limita a estas interfaces y a la prueba aislada. El resultado arquitectónico es **COMPLIANT** en ese alcance. No se modificaron el motor ni sus APIs.

## Reproducción

Desde la raíz del port, con la copia independiente del usuario y el checkout hermano indicados arriba, se ejecutó en macOS arm64 Release lo siguiente.

```sh
cmake -S . -B build/indexprobe -DCMAKE_BUILD_TYPE=Release -DVORTEX_ENABLE_GPU=ON \
  -DTR_TEST_DATA_DIR="$PWD/research/tr006/original"
cmake --build build/indexprobe --target tr_tests --parallel 3
ctest --test-dir build/indexprobe -R '^indexed$' -V
TR_INDEXED_METAL=1 ctest --test-dir build/indexprobe -R '^indexed$' -V
c++ -O2 -Wall -Wextra -Wpedantic -std=c++17 -Isrc -I../VortexEngine/include \
  tools/tr006/probe/native.cpp build/indexprobe/librampage.a \
  build/indexprobe/_deps/vortex-build/src/vortex/libvortex_cpu.a -o build/indexprobe/native
build/indexprobe/native research/tr006/original
```

La ruta Metal necesita el controlador de vídeo del sistema. Con el controlador SDL de vídeo `dummy` la apertura explícita de Metal falla. La prueba CPU puede ejecutarse sin inicializar vídeo. Se repitió la configuración en `build/indexprobe/cpu` con `-DVORTEX_ENABLE_GPU=OFF`. La prueba CPU volvió a pasar en los 60 cuadros. Se comprobó `clang-tidy` sobre la prueba y la sonda sin diagnósticos en las unidades propias.

Se compilaron las pruebas del motor en una carpeta del port. Pasaron 14 de 14 sin omisiones, incluidos `vortex_scene_residency` y `vortex_copy_pass`. La primera cubre resolución indexada, sustituciones parciales, baldosas compartidas, materiales ausentes, panorama, composición de cuadrícula y actores, planos regionales con elevación y máscaras. Las pruebas de Vortex y los 60 cuadros del port son series distintas.

```sh
cmake -S ../VortexEngine -B build/indexprobe/engine -DBUILD_TESTING=ON \
  -DVORTEX_ENABLE_GPU=ON -DVORTEX_BUILD_GPU_DEMO=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build/indexprobe/engine --parallel 3 --target vortex_scene_residency \
  vortex_grid_planes vortex_tabulated_walls vortex_light_field vortex_actor_system \
  vortex_copy_pass vortex_grid_traversal vortex_vertical_spans vortex_sprite_sampling \
  vortex_projected_segment vortex_scene_resources vortex_vertical_regions
ctest --test-dir build/indexprobe/engine --output-on-failure \
  -R '^vortex_(grid_planes|tabulated_walls|light_field|actor_system|scene_residency|copy_pass|grid_traversal|vertical_spans|sprite_sampling|projected_segment|scene_resources|vertical_regions|postprocess_inputs|software_window)$'
```
