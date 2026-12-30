# Integración con Vortex

## Preparación paralela y caché de sprites tras la beta 3

Autoevaluación de las rutas afectadas según [VORTEX-ARCH-001 y ARCH-013](https://github.com/xXNukem/Vortex-Engine/blob/245890276b11dd48d41ebc4d2e53c519c121b4e8/docs/architecture-contract.md). No se encontró AGENTS.md en los árboles revisados. La beta 3 usaba `b700d5f` con preparación paralela y filtrado de profundidad en el parche de distribución. El port elegía y reemplazaba las imágenes residentes. La revisión [2458902](https://github.com/xXNukem/Vortex-Engine/commit/245890276b11dd48d41ebc4d2e53c519c121b4e8) incorpora esos mecanismos al motor. API 2, ABI 6. Hay que recompilar los consumidores estáticos porque cambió la disposición de los objetos GPU.

| Ruta | Responsabilidad y vida útil | Validación y dictamen |
|---|---|---|
| `Scene::View::actors` y `spriteSlot` | Rampage selecciona el archivo, fotograma, fila de luz y paleta. `sprites::IndexedImageCache` expande las imágenes, protege las referencias del dibujo actual, reutiliza la entrada compatible menos reciente y publica revisiones mediante `Bank`. `bind` vacía la caché al cambiar de planta. | `vortex_scene_resources`, `indexed`, `visual` y recorrido con tres cambios de planta. COMPLIANT |
| GPU moderna | `Device` presta a `gpu::SceneRenderer` los trabajadores de la vista. Render reparte filas y columnas mediante el trazador existente. GPU agrupa los resultados, conserva los empates de profundidad y descarta tablas de filas innecesarias en `Sprites::prepare`. El hilo de renderizado envía los comandos. La vista destruye el dispositivo de escena antes que los trabajadores. | `vortex_scene_residency` en D3D12 y Vulkan, con uno y cuatro trabajadores, error y reintento, comparación de píxeles y volumen de subida. COMPLIANT |
| CPU y recuperación | `presentation::submit` puede liberar el estado GPU y ejecutar `RenderWorkers::renderWithRegions` tras finalizar el préstamo. Ambos caminos consultan el mismo banco. No hay un segundo planificador en el juego. | `render`, `session`, `vortex_cpu_scene` y compilación sin SDL. COMPLIANT |
| Proyección original | Rampage selecciona las tablas originales y los parámetros de muestreo. El [parche](../../packaging/vortex.patch) sigue añadiendo a la copia de Vortex el muestreo discreto regional, las variantes de materiales y las paredes de TR-007 y TR-008. El SDK estándar aún carece de esas interfaces. Se podrá retirar cuando Vortex ofrezca la misma cobertura y redondeo en CPU y GPU. | `plane_sampling`, `wall_sampling`, `fidelity` y `render`. COMPLIANT para la separación de las optimizaciones migradas. El parche sigue siendo necesario para este modo. |
| HUD, menús, galería, películas y herramientas | Conservan sus bancos, capas indexadas y presentación SDL. No preparan paredes regionales ni usan la caché de sprites de la escena. El banco de animaciones de In Extremis mantiene destinos fijos mediante `Bank::editImage`. Wrath of Earth usa la cuadrícula indexada con sus propias reglas de visibilidad. | `hud`, `settings`, `gallery`, `films`, pruebas nativas de In Extremis y `gpu_level_reference` de Wrath of Earth. COMPLIANT para la separación de estas rutas. |

### Comprobaciones en Windows x64

- Vortex con GPU, FM y SDL3 superó 68/68 pruebas. La compilación sin SDL ni GPU superó 55/55. Un cliente C++17 externo enlazado con el SDK instalado usó la caché y comparó píxeles de paredes enmascaradas contra la CPU con ambos controladores GPU.
- El manifiesto de Vortex sin el parche en el checkout de Windows contiene 272 entradas y tiene SHA-256 `eecb50bc36ebc923b43f289f4125e2706a246b5042c66603cdff1f697f529b0c`. El archivo de GitHub verificado y parcheado por CMake produjo 279 entradas y SHA-256 `7b6b266b0086c4c8a45f695d85351622561d8970fa622b9661d4b5f523e0040a`. Se cotejó cada entrada. El manifiesto de la prueba de integración y el de la descarga nueva coinciden.
- Rampage superó 28/28 pruebas tras la descarga limpia. Con `--validate-scenes --renderer gpu --windowed --width 960 --height 540`, cada controlador generó las 32 plantas. El registro confirmó el backend activo.
- Reproducción del [recorrido de la beta 3](../frame-times.md) a 3440×1440 y FOV 120. Los 49 CRC de fotogramas de referencia coincidieron en D3D12 y Vulkan. En ejecuciones separadas, sin lectura de píxeles, se midieron 209,4 y 235,5 FPS con p99 de 10,9 y 9,3 ms. Son mediciones locales, sin atribuir variaciones entre sesiones a la extracción. En ambos casos hubo 51 generaciones de atlas y 70 entradas al final.
- In Extremis `c18e382` superó 84/84 pruebas del juego con datos originales y `EXTREMIS_VORTEX_SOURCE_DIR` apuntando a la revisión sin parche. Wrath of Earth `427bb07` superó 78/80 con `FETCHCONTENT_SOURCE_DIR_VORTEX` sobre el mismo árbol. INSUFFICIENT EVIDENCE para dos comprobaciones de Wrath of Earth. Falta `tools/verify_re006.py` para `level_reference`. Un decodificador LZW independiente comprobó los 12 niveles. `video_runtime_windows_gpu` necesitaba foco de teclado para el menú y falló también con el ejecutable anterior. Las pruebas de rasterización D3D12 y Vulkan pasaron.

## Revisión de la reorganización del port

Autoevaluación de las rutas de producción sobre `b700d5f6057e9f6d44f306c624266913fc1e2141` con las extensiones regionales existentes de [packaging/vortex.patch](../../packaging/vortex.patch). La compilación Release local usa la copia hermana configurada en CMake. La compilación con sanitizadores usa la descarga fijada por el proyecto y su parche. La reorganización conserva ambos contratos. El parche preexistente ya aporta muestreo regional y no forma parte de las propuestas siguientes.

| Ruta en Rampage | API pública que ejecuta la operación | Evidencia local |
|---|---|---|
| `app/events.cpp` → `Controls` → `Session::update` | `SDLInput` y `FixedFrameClock` | `preferences`, `settings`, `session`, `fidelity` |
| `simulation/geometry.cpp`, `sight.cpp` y `pursuit.cpp` | `GridContact`, `SlidingOpening` y recorrido de celdas. La banda de tiro, los obstáculos y los destinos dependen de las tablas DOS | `encounters`, `replay`, `campaign`, `normal`, `hard` |
| `Scene::draw` → materiales y regiones | `RenderWorkers::renderWithRegions` y `gpu::SceneMaterials::renderWithRegions` | `materials`, `indexed`, `render` y [284 vistas](../fidelity/visual8.csv) |
| HUD, páginas VGA, películas y galería | `IndexedMaterial::write`, `presentation::upload`, `FrameTexture`, `GridMap` e `IndexedLayers` | `hud`, `branding`, `films`, `gallery` |
| `audio/score.cpp` → `Playback` → `Audio::State` | `FmSynth`, `Mixer::replace` y `OutputStream` | `audio`, `films` y `session` |

**Dictamen local · COMPLIANT.** El port usa las cabeceras públicas de Vortex. La pantalla vive hasta que se destruyen los recursos de la sesión. Las salidas de audio se cierran antes de liberar sus datos de mezcla. La simulación se puede ejecutar sin consultar un dispositivo ni dibujar. La revisión se limita al consumidor y a las rutas ejecutadas. No certifica otra versión binaria del SDK.

### Posibles mejoras de las API públicas

1. **PresentationSDL · subida indexada.** [uploadIndexed](../../src/render/indexed_texture.cpp) comprueba el tamaño y enlaza dos operaciones que ya proporciona Vortex. Una sobrecarga que reciba índices, paleta, clave opcional y memoria temporal reutilizable evitaría este adaptador en otros clientes. Debe conservar la identidad del renderer y rechazar un tamaño incorrecto antes de leer los índices. Probar imágenes truncadas, transparencia, cambios de paleta y cambio de renderer. El remapeo de botones y los fundidos VGA seguirían aquí.
2. **Core · resto del reloj fijo.** [Session::update](../../src/app/gameplay.cpp) reconstruye la fracción de interpolación a partir del tiempo y los pasos devueltos por `FixedFrameClock::take`. El reloj mantiene ese resto en privado. Un acceso de solo lectura al tiempo residual evitaría dos acumulaciones con redondeos distintos. Probar pausa, reinicio, tolerancias y varios pasos en un cuadro. El ritmo BIOS y la interpolación de la cámara quedarían en el port.
3. **AudioSDL · bancos con varias frecuencias.** [DmaRate](../../src/audio/audio.cpp) agrupa un mezclador y una salida por frecuencia. Si otro consumidor necesita la misma operación, conviene evaluar un banco de muestras con identificadores estables y consultas de reproducción bajo bloqueo. Probar interrupción de una voz a otra frecuencia, pausa, reanudación, cierre y fallo parcial al abrir. La exclusión del canal Sound Blaster y las prioridades de las armas son específicas de Rampage.

Estas propuestas se pueden evaluar por separado con otro consumidor y pruebas del motor. El árbol de Vortex y el parche de distribución se mantienen intactos. Para el historial de materiales véanse [TR-006](indexed6.md) y [TR-007](regional7.md).

## Revisión de TR-002

Autoevaluación de las rutas ejecutadas con VortexEngine 8187cc4. Se revisaron las instrucciones locales del motor, VORTEX-ARCH-001, las revisiones de integración y publicación posteriores, los informes ARCH-024 y ARCH-024-FIX-001, el ejemplo de sala y las interfaces públicas del checkout. Se contrastaron la composición de una sesión y las pruebas de ZeroToleranceRE, la selección de renderizado y los trabajadores de WrathOfEarthRE, y la delimitación de los adaptadores de InExtremisPort. Ninguno está en el grafo de compilación del juego.

## Rutas y responsables

| Entrada y destino | Propiedad del consumidor | API o propietario genérico | Prueba y dictamen |
|---|---|---|---|
| CMake → rampage → aplicación | Opciones, instalador local de dependencias de compilación y archivos del título | Targets Vortex mediante FetchContent, SDL3::SDL3 | Release y Debug locales, COMPLIANT |
| main → Data → Art, Level y Film | Directorio BSA, códecs de la distribución, tablas de películas y mapas | Paletas, superficies y secuencias públicas | data, malformed, art, films y levels, COMPLIANT |
| Session → Game → estado | Entradas, ralentización, acceso, inventario, reglas de combate y formas de colisión de las celdas | SDLInput, FixedFrameClock, anyNeighbor, slideCircle, traceGridCells, SlidingOpening, world::pose y world::blocksPath | game, fidelity, campaign, normal, hard y tr_controls, COMPLIANT |
| Game → ataque | Tipo de arma, selección de blancos válidos y resolución del daño | world::aim, nearestSegmentDistance y effects::ProjectileSlots | game y campaign, COMPLIANT |
| Game → Scene → escena CPU | Traducción de celdas, materiales y poses | TextureBank, StaticRayGrid, PreparedRayScene, RegionSet, sprites::Bank, RenderWorkers::renderWithRegions | render y visual, COMPLIANT |
| Scene → escena GPU → ventana | Política de backend y registro del resultado | gpu::SceneMaterials, SceneRenderer, renderCatalogWithRegions, createPresenter y presentation::submit | 32 escenas Metal y fallback en superficie, COMPLIANT |
| Hud y Movie → pantalla | Coordenadas DOS, contenido de leyendas, paletas, tiempos y eventos | IndexedMaterial, IndexedLayers, GridMap, PixelCanvas, GlyphRun, TimedFrames, upload y Display | hud, films y visual, COMPLIANT |
| Audio → dispositivo | Compilar XMIDI a registros del banco original, clasificar VOC por frecuencia | audio::FmSynth, Player, Mixer::replace y OutputStream | audio, síntesis extendida y arranque SDL nativo, COMPLIANT |
| Game → ranura → Game | Esquema de la campaña, huella y validación de referencias | Estado público de aperturas y sistema de archivos de plataforma | save, COMPLIANT |
| SDK instalado, otros sistemas, paridad de DOS | Rutas previstas y fidelidad de contenido | Faltan pruebas independientes de dichas rutas | INSUFFICIENT EVIDENCE |

El dictamen se refiere a la separación de responsabilidades y a las rutas de compilación locales. La comparación visual no certifica el cumplimiento de todas las reglas del original.

## Frontera con LevelKit

El origen de verdad de cada planta es el par MIF e INF. Los materiales se resuelven desde BSA y las referencias de actor y transición apuntan al estado nativo. Una herramienta futura podría exportar la geometría y los identificadores a LevelKit, dejando fuera del motor las directivas DOS y el comportamiento. No hace falta importar un formato de autoría para ejecutar el juego. Se mantiene la separación entre el Editor, LevelKit, Vortex y el consumidor.

## Alcance del motor

No se modificaron el motor, sus cabeceras públicas, los shaders ni los otros consumidores. No se encontraron carencias genéricas imprescindibles para esta implementación. El motor ya proporciona políticas de proyección, dibujo, composición y mezcla. Las cajas utilizan superficies del motor. El consumidor traduce sus cotas, anclajes y materiales e interpreta las cuatro variantes de puerta. No se requiere LevelKit en tiempo de ejecución. El decodificador FLC está acotado a las variantes observadas. Se comparte su temporización con los mecanismos del motor. El planificador de la ruta de pruebas solo se enlaza en tr_tests.


## Dictamen final

**COMPLIANT** para las rutas públicas locales revisadas de Core, CPU, GPU, PresentationSDL, InputSDL, Audio y AudioSDL. Se modificó únicamente el consumidor del juego. Se ejecutaron las dieciocho pruebas de CTest en tres configuraciones, la validación Metal de las 32 escenas y la prueba Cocoa. Hay evidencia insuficiente para certificar el SDK instalado y otros sistemas operativos.

## TR-003

Se comprobó la copia hermana VortexEngine en `8187cc4`. La revisión sigue limpia. Se reutilizan las consultas de visibilidad, el muestreo de sprites, `world::aim`, `IndexedLightField`, el soporte de texturas de presentación, RenderWorkers y las rutas de audio y entrada. La elección de una pose, el índice transparente y la política de emisores pertenecen al juego. La galería usa el reproductor de campaña. Se conserva la independencia de LevelKit y del editor.

## TR-004

Se usó la copia hermana resuelta por CMake en `84cf04622d9da3f0f34c270cfcd33273c702d9b2`. Se revisaron las instrucciones locales, VORTEX-ARCH-001, el estado de arquitectura, ARCH-021 y las reglas C++17 con la guía local `vortex-architecture-review`. Este dictamen es una autorrevisión de integración. No hay cambio de dependencias del motor ni decisión estructural. El ejecutable auxiliar tr_world_compare solo se habilita con pruebas, macOS y GPU, fuera de la compilación por defecto.

| Adaptador | Ejecutor y alcance | Evidencia |
|---|---|---|
| game, app, simulation/dos_angles y random | FixedFrameClock dirige el paso. La fase BIOS, el orden, la tabla seno y la cola de 7C10h son datos y reglas del título. El guardado del consumidor conserva su cursor. | game, save, encounters, session, tres campañas y timeline |
| simulation/geometry, enemies y target | GridContact, slideCircle, traceGridCells y world::aim ejecutan los contactos y consultas. El consumidor describe las máscaras, las prioridades y el umbral de la columna central. No se publica una imagen desde la prueba de blanco. | actor_system, simulation_mechanisms, grid_traversal, fidelity y encuentros DOS |
| scene, simulation/lighting y hud | La escena de primera persona recibe materiales, sprites y un IndexedLightField. CPU y GPU usan la misma publicación. El muestreo y la composición siguen en Vortex. La preparación de la luz vuelve a enlazarse al cambiar de planta. | light_field, ray_lighting, 32 parejas y sustitución por CPU sin dispositivo |
| movie, flc y cinema/gallery | El formato, el orden y la interpretación específica de los deltas pertenecen al port. Renderizado y lectura se hacen mediante PresentationSDL. El caché de miniaturas mantiene recursos de la sesión. | films, gallery, controles de Cocoa y lectura Metal |
| audio | AIL y las tablas INF aportan la política. advanceFraction, FmSynth, Mixer y OutputStream ejecutan el reloj, las voces, la sustitución y el acceso al flujo. La galería intercambia referencias bajo bloqueo y libera recursos en el hilo de control. | fm, audio_sdl, audio_consumer, audio, gallery y leaks |

La búsqueda de caminos del conductor sigue limitada a las pruebas. Las sondas de DOS y la comparación de imágenes no se enlazan a la aplicación. Se compilaron y ejecutaron por separado los nueve consumidores de prueba de Vortex de la tabla contra las bibliotecas de Release, sin enlazar rampage. Las 25 unidades revisadas con la configuración clang-tidy del motor no dieron diagnósticos propios. Permanecen sin verificar la instalación con un prefijo limpio y otras plataformas.

**COMPLIANT** para Core, CPU, GPU, PresentationSDL, InputSDL, Audio y AudioSDL en las rutas locales comprobadas.

## TR-005

Autoevaluación de VORTEX-ARCH-001 y revisiones vigentes con la copia hermana limpia en `84cf04622d9da3f0f34c270cfcd33273c702d9b2`. Se mantienen los módulos públicos y C++17. Los consumidores de prueba de actor_system, light_field, simulation_mechanisms, timeline, grid_traversal, ray_lighting, fm, audio_sdl y audio_consumer pasaron 9/9. Las 22 unidades del producto y de prueba sometidas a clang-tidy con la configuración del motor no generaron avisos propios.

| Módulos públicos | Responsabilidad en esta iteración | Evidencia |
|---|---|---|
| Core, CPU y GPU | Vortex resuelve consultas geométricas, superficies, materiales y campo de luz. El adaptador publica fases de puerta, máscaras y señales de iluminación recuperadas del DOS. La identidad del blanco se obtiene antes de presentar la escena. | 32 niveles por dispositivo, 128 pares, pruebas de IA, impactos y replay. El límite de traducción de índice de esta escena se documenta en [P1-02](../fidelity/world5.md). |
| PresentationSDL e InputSDL | El juego interpreta teclas, estado de interfaz, posiciones VGA y reservas. Se reutilizan presentación, imágenes, glifos y reloj de Vortex. | HUD, session, Cocoa, galería, lectura de fotogramas y retorno a CPU. |
| Audio y AudioSDL | No se cambia la integración FM ni la mezcla. El juego conserva la elección de recursos y las prioridades de efectos. | VOC, FM, galería, 28 secuencias y cinco flujos de referencia idénticos. |

Las herramientas privadas inyectan entradas y observan memoria en copias de DOS. No forman parte del binario distribuible. La instrumentación de tiempo tampoco se enlaza en la aplicación. Sin cambios en el editor, LevelKit u otros consumidores. **COMPLIANT** en las rutas locales inspeccionadas. Sin certificación del SDK instalado ni de otras plataformas.
