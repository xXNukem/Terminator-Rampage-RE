# TR-007A · Muestreo de decorados y actores

## Auditoría sobre Vortex 84cf046

| Necesidad | Contrato y prueba | Resultado y decisión |
|---|---|---|
| Dimensiones, máscara y colores | `sprites::Bank::appendIndexed`, `IndexedImageSource` y `SceneMaterials::colors`. Censo completo a escala nativa. | **AVAILABLE**. Se conserva cada plano de índices con sus dimensiones y la transparencia por índice fuente cero. |
| Proyección | `sprites::GridProjection::project` de `sprites/tabulated_sprite.h` proyecta posición y tamaño con divisiones hacia cero. `GridProjection::place` expresa un anclaje en unidades de escala, insuficiente para las dos divisiones independientes de la altura y el anclaje. | **AVAILABLE THROUGH COMPOSITION**. Dos operaciones de `project` y el origen entero de `SpriteGrid`. |
| Fase 8.8 | `groupedAxis` sin tabla calcula la fracción exacta por posición. En 89→100, para i=9 da 8, mientras que DOS usa 9×227/256 y toma 7. | **AVAILABLE THROUGH COMPOSITION**. El adaptador publica los dos ejes de `SpriteGrid` mediante `first_person::VerticalSpan` y `spanNumerator`. |
| Recorte, volteo, profundidad, composición | `sprites::project`, `sprites::render`, `gpu::Sprites::prepare` y `gpu::SceneRenderer`. Escenas independientes y sonda de planta 16. | **AVAILABLE**. Vortex comparte los mismos ejes, aplica la máscara y refleja después de la búsqueda. La profundidad sigue procediendo de la instancia en coordenadas del mundo. |
| Valores originales | Seno, giro, altura, pivote, signos, contador y recursos. | **GAME-SPECIFIC REQUIREMENT**. Datos y reglas en el adaptador. La reja es un muro con máscara. Su cobertura se verifica por separado en [TR-007C](walls7.md). |

No se modificaron las interfaces ni los shaders de sprites. La prueba con bancos de tamaño nativo evita la restricción de 64×64 del camino `prepareIndexedBillboards`. El paso moderno mantiene el FOV y la proyección continua.

## Reglas y cambios

* [sprite_sampling.h](../../src/simulation/sprite_sampling.h) comparte la transformación de A142h y las divisiones de ED22h con [la puntería](../../src/simulation/target.cpp). Se extrajo el cálculo anterior preservando su selección de dimensiones y anclaje, umbrales del blanco, lectura de opacidad y dependencia exclusiva del estado lógico. Las pruebas `game`, `fidelity`, `encounters` y `replay` pasaron con el motor congelado.
* [Scene::View::actors y place](../../src/render/scene.cpp) solicitan los ejes sólo en 320×200 a 90°. El ojo utiliza el pivote de B609h, con altas de productos con signo truncadas por separado. D28Ah y D46Eh rechazan profundidad ≤20. B2D5h centra en (159,99). D270h proyecta el extremo superior de CFA y D4E1h resta la altura ya proyectada para IMG. D2B4h y D48Eh dividen la profundidad de escala entre cuatro tras proyectar el anclaje para los decorados ampliados. Los ajustes de familia conservan altura 192/256 y escala 384/256 donde proceda.
* 861Dh y 8633h calculan el paso entero antes de recorrer los ejes. 8654h y 8683h mantienen la fase incluso cuando el extremo sale de pantalla. Se conserva el origen sin cortar. Un `deque` en la vista mantiene las direcciones de los ejes mientras se añaden instancias y reutiliza sus vectores. La memoria temporal crece con las longitudes de los ejes. Los cambios de posición, escala o volteo no regeneran la textura.
* DEE5h lee el byte bajo de DS:8ACEh para seleccionar el fotograma del decorado. La presentación de DOS precede al incremento de B14Ah. [La sonda](../../tools/tr007/sprites/trace.py) encontró **241/241** dibujos con la fase esperada. ASHTRY.CFA de 1-2 dio 61 en ciclos 45–105, FAN.CFA de 16-2, 21-2 y 22-2 dio 60 por cámara en ciclos 25–84. En las capturas históricas se observa el contador posterior al dibujo. En 1-2 se veía el fotograma 8, en 16-2 y 22-2 el 3 y en 21-2 el 4.
* En el juego, [Session](../../src/app/gameplay.cpp) consume los ticks antes de presentar la escena. Igual que en el retrato de identificación del HUD, a los seis ticks completos se presenta todavía el primer ciclo. El séptimo inicia el siguiente. `decorationFrame` utiliza la última posición consumida por la simulación. Se limita al decorado sin objeto ni salud. El banco de animación sigue recibiendo el ordinal mediante `FrameSequence`. Repetir un dibujo o saltar presentaciones no modifica la animación ni el estado de juego.

## Validación

[La prueba de regresión](../../tests/sprite_sampling.cpp) ejecutó `Game::tick` y `Scene::draw` con la cámara frontal y 11 presentaciones en los ticks 0, 0, 1, 6, 7, 7, 18, 19, 24, 25 y 34. En (166,106), U50 V35, comprobó seis índices opacos distintos. Un segundo control independiente usó los recursos reales sobre un fondo uniforme con profundidad conocida, alternó el volteo por imagen y varió la traducción residente. Se comprobaron índices y dimensiones del banco, cada píxel y la profundidad CPU, luego el fotograma completo contra Metal mediante lectura fuera de la ruta de juego.

| Formato | Imágenes CPU | Imágenes Metal | Texeles comprobados | Opacos |
|---|---:|---:|---:|---:|
| CFA | 750 | 750 | 8 331 758 | 2 273 744 |
| DFA | 530 | 530 | 3 544 672 | 2 097 018 |

Este censo verifica transporte, muestreo y composición a escala nativa. Incluye imágenes que el programa usa fuera de las escenas de mundo. Para la equivalencia con DOS se usaron las seis páginas de [la sonda de planta 16](uv6.md) con los enemigos desactivados y el primer fotograma de FAN.CFA. El recurso mide 89×90 y se encuentra en (12096,4672). Los dos ojos fueron (12096,4529) y (12096,5070), a rumbos 0 y 256. El tono seleccionado es la fila 0 en ambas vistas.

| Vista | X, Y, ancho, alto | Pasos U, V | UV TR-006 | UV sólo SpriteGrid | UV y RGB integrados CPU y Metal |
|---|---|---|---:|---:|---:|
| Delante de la reja | 109, 66, 100, 101 | 227, 228 | 842/5037 | 5037/5037 | 5037/5037 |
| Detrás de la reja | 142, 87, 35, 36 | 650, 640 | 0/410 | 181/410 | 410/410 |

Al corregir sólo los ejes, detrás de la reja todas las muestras aún visibles coincidían y 66 atravesaban la máscara indebidamente. Con la proyección de paredes corregida y ambas caras presentes se conservaban 262/410. La segunda cara de WO08L17 ocultaba otras 148. El filtrado de orientación recuperado de BAFDh completa los 410 y las 4954 muestras de la reja en ambos dispositivos. No se alteró el fotograma CFA ni la posición de la reja.

## Aislamiento

Con el adaptador de sprites como único cambio sobre TR-006 y Vortex congelado, las 128 cámaras pasan de MAE 13,27433 a 13,18923 en CPU y de 13,27448 a 13,18937 en Metal. Las 24 independientes pasan de 10,59652 a 10,32446 en ambos. El cambio de fase reduce 1-2 de 12,61187 a 12,21666 en el ensayo aislado. La implementación completa coincidió píxel a píxel en las regiones históricas de 1-2. El informe principal contiene los resultados combinados.

Cuatro cámaras empeoraron en la prueba aislada. La sonda asocia las coordenadas del mundo a los límites publicados antes del recorte en D39Fh y D56Ah. El cuadro muestra los límites coincidentes con el adaptador. Las mediciones corresponden a toda la región de cada cámara y pueden incluir otros actores.

| Cámara | Imagen controlada | X, Y, ancho, alto | MAE TR-006 CPU | MAE aislado CPU |
|---|---|---|---:|---:|
| 25-3 | MSC05L25.IMG | 91, 105, 34, 26 | 12,12665 | 12,12889 |
| 26-0 | MSC04L25.IMG | 87, 101, 6, 8 | 26,74760 | 26,75084 |
| 26-2 | MSC03L25.IMG | 76, 95, 13, 28 | 14,38873 | 14,39900 |
| 31-2 | CAVE01.IMG | 149, 58, 21, 18 | 8,88245 | 8,89654 |

## Diferencia reproducible después de la escritura

En cuatro imágenes IMG se aisló una divergencia posterior a la proyección. Los límites de recorte DS:66A8h a DS:66AEh son (0,0)–(319,198) e incluyen los cuatro puntos. [La segunda sonda](../../tools/tr007/sprites/observe.py) lee el téxel de EMS y el índice del búfer DS:6694h antes y después de 8604h. Encadena la llamada de DS:8B50h y toma otro control al llegar a B0EFh por DS:81BAh. En cada vista hubo 39 pares de llamadas del decorado. La tabla recoge el último par y el índice estable en VGA, verificado por separado en la imagen original de TR-005. La [sonda de materiales de TR-007](../../tools/tr007/diagnostics.py) permite contrastar los índices lectores de CPU y Metal.

| Vista | Recurso | X,Y | U,V | Fuente | Fila | Antes de 8604h | Después de 8604h y antes de corregir el orden | En B0EFh, VGA y TR-007 final |
|---|---|---|---|---:|---:|---:|---:|---:|
| 19-1 | EXITSGN.IMG | 156,47 | 0,8 | 234 | 0 | 21 | 234 | 21 |
| 26-2 | MSC03L25.IMG | 81,103 | 16,26 | 144 | 1 | 215 | 144 | 215 |
| 30-1 | MGUARD04.IMG | 161,31 | 23,23 | 112 | 0 | 111 | 112 | 111 |
| 31-2 | CAVE01.IMG | 160,61 | 37,10 | 51 | 0 | 112 | 51 | 112 |

**Causa comprobada en el orden de dibujo.** DCAAh distingue las dos visitas de MAP1 mediante el bit 20h de DS:81AAh. DCD6h y DCFFh consultan como byte con signo el desplazamiento Y del registro de cinco bytes de DS:8BB0h. La rama hacia DD08h selecciona Y positivo en la primera visita y los demás valores en la segunda. La [prueba de rutina](../../tools/tr007/sprites/order.py) usa la imagen privada DOS y detiene la ejecución justo al tomar la decisión. Se verifican las 512 combinaciones del byte y las dos visitas. El adaptador estaba enviando ambas clases tras los planos.

La [sonda de orden](../../tools/tr007/sprites/observe.py) registra 39 dibujos de cada decorado y otras 39 visitas de control en B038h. En las cuatro vistas el estado de DS:785Dh al dibujar el IMG es 3, con el bit 20h a cero. En 19-1, 30-1 y 31-2 los valores respectivos de Y son 17, 53 y 62. Al terminar el suelo en B038h se mantienen los índices 234, 112 y 51. Al terminar el techo y la visita tardía en B0EFh aparecen 21, 111 y 112. El recorrido del techo escribe parejas en E74Eh. En 26-2 Y vale 20. La posición ya cambia de 144 a 112 al terminar el suelo y finalmente a 215. La etiqueta de la superficie final del port identifica WSET8L25.SET.1, fuente 242 y tabla 6. Se contrastó la VGA final con las cuatro capturas históricas y los índices de ambos dispositivos.

[sprite::beforePlanes](../../src/simulation/sprite_sampling.h) conserva la prueba de signo y el origen MAP1. En la escena completa original, los dos planos opacos cubren los decorados de esa visita. Se evita volver a publicarlos en primer plano. La prueba censó 1126 colocaciones MAP1 sin salud ni objeto y verificó que los 32 mapas usan ranuras de suelo 0–11. La deducción se limita a estas capas opacas. No se aplica por nombre de recurso, coordenadas, pantalla moderna ni a las colocaciones de FLOR en una caja. Las entidades permanecen en la simulación. El test de escena valida los cuatro colores en puntos de control antes de repetir los casos de FAN.

La corrección aislada mejora 10 de las 152 vistas y deja 141 iguales. En 29-0 el MAE pasa de 7,10670 a 7,11535 en la referencia con vectores anteriores al giro. Los cuatro controles de la serie ampliada quedan en MAE cero y se recuperan las 53 lecturas de techo de 31-2. En la [prueba adicional](offsets7.csv) de tres ángulos nuevos por control coinciden 10/12 recortes completos, con 28 píxeles diferentes en las otras dos vistas de planta 31. Los índices de esta serie se identifican por el CSV de ángulos, separado de las vistas históricas.

## Reproducción local

Los comandos se ejecutan desde la raíz con los bancos y las referencias privadas de investigación. El último recompila dos sondas enlazadas como `tr_tests`, una normal y otra con las coordenadas de FAN codificadas en el material de diagnóstico. Se preservan las máscaras, las dimensiones y la escena. La opción `--views` incluye 128+24 comparaciones y contrasta los campos de cámara con los de TR-006. Las lecturas de `trace.py` se regeneran con DOSBox-X omitiendo `--read`. Cada proceso usa una copia de `research/tr007/original`. Una toma sin la planta, el ojo, la altura y el rumbo esperados se rechaza.

```sh
TR_INDEXED_METAL=1 build/release/tr_tests sprite_sampling "$PWD/research/tr007/original"
research/tr005/py -B tools/tr007/sprites/trace.py --read
research/tr005/py -B tools/tr007/sprites/trace.py --read --phase
research/tr005/py -B tools/tr007/sprites/trace.py --read --clip
research/env/bin/python -B tools/tr007/sprites/order.py
research/tr005/py -B tools/tr007/sprites/observe.py --read
research/tr005/py -B tools/tr007/sprites/offset_views.py --read
research/tr005/py -B tools/tr007/sprites/offset_views.py --measure
research/tr005/py -B tools/tr007/sprites/controls.py build/release --views
```
