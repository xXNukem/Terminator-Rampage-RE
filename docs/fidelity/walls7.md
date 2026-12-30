# TR-007C · Proyección de caras y alternancia de materiales

## Comprobación de carencias antes de editar el motor

El árbol hermano `VortexEngine` estaba limpio en `84cf046` al ejecutar la [prueba de contrato](../../tools/tr007/walls/gap.cpp) enlazada con `build/baseline7`. Usa una cara sintética equivalente al control de planta 7 y un texel sintético para aislar la selección de variantes de planta 16. La geometría preparada procede de `Scene::View::prepare`. La información de material y máscara se publica en `Scene::View::draw` y en `SceneMaterials::bind`. Los dos coordinadores son `RenderWorkers::renderWithRegions` y `gpu::SceneMaterials::renderWithRegions`.

```sh
clang++ -std=c++17 -Wall -Wextra -Wpedantic -I../VortexEngine/include \
  tools/tr007/walls/gap.cpp build/baseline7/_deps/vortex-build/src/vortex/libvortex_cpu.a \
  -o research/tr007/walls/gap
research/tr007/walls/gap
```

| Necesidad | Contrato y prueba | Resultado y decisión |
|---|---|---|
| Cobertura proyectando las columnas de origen | `columnRay`, `castPreparedSceneRay`, `WallRows`, `ProjectedColumn`. En la prueba el rayo X110 da infinito y X111 da 1,61719. En DOS el primer texel de X110 es U0 V0. `projectTexturedSegment` aplica una interpolación cuadrática, avance por altura y U invertida sobre 64 muestras. `samplePairedStrip` combina dos columnas antes de redondear. | **MISSING GENERIC CAPABILITY**. Ajustar la altura tras descartar la cara o permutar la textura no recupera esa columna. Hace falta proyección directa de columnas con recorte, último origen y relleno de huecos. |
| Fase vertical | `projectedTextureRow` arroja V0 y V1 para Y68 e Y69 incluso imponiendo los extremos correctos [68,145). DOS obtiene V0 dos veces. `VerticalSpan` permite expresar el paso y recorte correctos en CPU y GPU. | **AVAILABLE THROUGH COMPOSITION** para el acumulador. Se reutiliza en la preparación de una columna. `gpu::Walls::initializeVerticalSpans` exige un destino sin profundidad y no sustituye al pase D32 regional. |
| Traducción de colores | `IndexedLighting`, `WallCatalog`, `gpu::Materials` ya resuelven los bancos residentes de TR-006. | **AVAILABLE**. Mantener el atlas y seleccionar materiales existentes. |
| Alternancia por coordenada | La prueba de `rasterizeWallColumn` con un texel único devuelve 92 en ambas filas. `WallSample` fija una única textura por impacto y el shader toma una sola dirección base por instancia. La reja de planta 16 en (127,68) y (127,69) usa U12 V0 índice 189 y exige 92 y 189 respectivamente. Cambiar una traducción estática afecta a ambos. Duplicar el texel en V tampoco mantiene la paridad de pantalla al cambiar la profundidad. | **MISSING GENERIC CAPABILITY**. Selección de dos variantes por paridad absoluta y fase. Se mantiene una instancia por tramo visible, con máscara evaluada antes de seleccionar variante. |
| Selección del par, umbral y precisión de los datos | [Rutinas de extremos y tablas](table6.md), C339h, C8A6h, BB49h y C525h. | **GAME-SPECIFIC REQUIREMENT** para todos los valores y la elección de las tablas. El recorrido geométrico y el muestreo pertenecen a Render y GPU. |

La ampliación se limita a los propietarios de paredes de Render y GPU. La aplicación mantiene el recorrido de rayos al omitir el perfil.

## Recuperación de la cobertura

* **Transformación.** En B91Eh, el giro de las paredes usa el rumbo directo. Cada producto de la base se trunca por separado conservando su palabra alta con signo. La negación del seno se satura en 32767 antes de duplicarla. El rumbo inverso `511-rumbo` pertenece al cálculo de los planos.
* **Recorte.** B95Ch y B98Eh restan 30 a la profundidad, BD39h recorta en 2 y B9B2h y C91Dh vuelven a sumar 30 para proyectar. Es equivalente a recortar la profundidad original en 32. Se conserva el extremo interior como ancla. El cociente con signo de la intersección se trunca antes de sumarlo al ancla. BE35h impone una distancia lateral mínima de 35 al recortar. La extensión sobre el eje dominante antes y después determina qué fracción de las 64 columnas originales se conserva. El salto de B8D2h se decide con la **profundidad izquierda** ajustada. El umbral 500 corresponde a 530 después de restituir las 30 unidades.
* **C8A6h, cerca.** Se divide el desplazamiento entre extremos en pasos Q12 truncados antes de acumular. C950h proyecta cada frontera con `159 + trunc(160*lateral/profundidad)`. C99Ah conserva la última U para una misma X y C99Eh rellena los huecos inmediatamente anteriores con la U entrante. El intervalo es cerrado a la izquierda y abierto a la derecha. Si el cruce cae fuera de pantalla, C9DCh solo rellena los huecos restantes. Sobrescribir X319 con ese cruce producía U8 en lugar de U7 en 77 píxeles del bloque 14 al sur de planta 7. El caso quedó aislado en la prueba sintética de recorte derecho. Los dos bordes verticales avanzan en Q6 antes de emitir la columna.
* **BB49h, lejos.** Se recorre el eje dominante de la arista superior proyectada con ambos extremos incluidos. Se omiten las columnas repetidas. La interpolación de tabla avanza antes de elegir la variante. Se conserva la aritmética de 16 bits que puede descartar la última columna al descender por debajo de cero.
* **C525h, vertical.** El paso se obtiene dividiendo la altura de textura en 16.16 por la altura completa de la columna. El recorte superior conserva el residuo del acumulador. Si la máscara abre un hueco, la siguiente fila visible conserva V y la paridad de la posición de pantalla. Una textura 64×64 proyectada sobre 77 filas empieza por V0 dos veces.

En [wall_sampling.h](../../src/render/wall_sampling.h) el adaptador entrega las unidades por celda, centro, base, distancias, número de columnas y regla de materiales. [Field::wallEnds](../../src/render/lighting.h) expone las dos evaluaciones de C339h. Cerca, para un ancho proyectado `w`, se usa `q = 256*a + i*trunc(256*(b-a)/(w+2))`. La primera tabla es `min(13,q>>8)` y la segunda `min(13,(q+320)>>8)`. Lejos, se usa el divisor del eje dominante, con avance previo y sin alternancia. Se descartan filas mayores o iguales a 14. C602h establece DS desde el banco de imagen para XLAT. La fila 13 residente de [SceneMaterials](../../src/render/scene_materials.h) corresponde al relleno de BE64h. La cobertura se evalúa sobre el índice fuente antes de esa traducción.

## Superficies, órdenes de visita y máscaras

La [sonda de bordes](../../tools/tr007/walls/edges.py) ejecuta D810h hasta E028h en la copia privada del programa, con cuatro orientaciones del campo A0 y el ojo en las celdas inmediatamente anterior y posterior. D82Fh elige el recorrido a partir de la celda Y del ojo. El registro DS:957Ch ordena los extremos en sentido inverso al perímetro. La rama de DFDFh intercambia las **X**. En las caras verticales no cambia el sentido. Se retiró la copia de imagen invertida `edgeArt` y se entregan los extremos correctos a `prepareRaySurface` en los dos modos.

| Dirección A0 | Ojo en Y anterior, A → B | Ojo en Y posterior, A → B |
|---|---|---|
| 0 | (1,0) → (0,0) | (0,0) → (1,0) |
| 1 | (1,1) → (1,0) | (1,1) → (1,0) |
| 2 | (0,1) → (1,1) | (1,1) → (0,1) |
| 3 | (0,0) → (0,1) | (0,0) → (0,1) |

Un segundo control ejecuta BAFDh con 36 combinaciones de dirección, tipo y posición del ojo, incluida la igualdad. La cara cardinal posterior se descarta también en material recortado. [Scene::View::prepare](../../src/render/scene.cpp) usa `facesCamera` para ese grupo y emite por separado los bordes A0 de dos caras. Una segunda cara de reja tapaba indebidamente **148** de las 410 muestras del ventilador trasero, aun cuando ya se acertaban las 3773 muestras de la propia reja. Tras corregirlo se recuperan 410/410 detrás y 5037/5037 delante. Los laterales y las tapas de volumen en `Scene::View::volumes` usan la máscara del índice cero de su propio material.

En dos experimentos de CPU, antes de integrar cada cambio, se mantuvo el resto de la escena fijo dentro de cada pareja. Son mediciones intermedias sobre las 128 vistas y las tres regiones históricas unidas. Las dos referencias difieren por el avance concurrente del resto de la escena.

| Cambio aislado | MAE anterior | MAE posterior | Vistas con mejora medida superior a 0,001 | Ejemplos |
|---|---:|---:|---:|---|
| Descarte de cara posterior y máscaras de volumen | 1,09445 | 0,99573 | 11 | 14-1 de 7,0204 a 0,5123. 20-1 de 2,9328 a 0,4055 |
| Extremos de A0 sin invertir la imagen | 0,98139 | 0,91494 | 8 | 11-2 de 0,4160 a 0,0683. 29-2 de 1,6256 a 0. 31-2 de 3,2918 a 0,0532 |

Ninguna de las dos comparaciones registró un empeoramiento superior a 0,001 por vista. La prueba [wall_sampling](../../tests/wall_sampling.cpp) comprueba las 210 caras A0 en las dos orientaciones y, en cada caso, la intersección continua del modo moderno a un cuarto de U. El perfil discreto se habilita en la resolución lógica de 320×200 con FOV de 90 grados. El modo panorámico mantiene la focal configurable y su muestreo continuo.

## Puertas de dos hojas

El residuo principal de pared en la vista 17-0 estaba en **SPELEV.IMG**. El port iniciaba dos acumuladores U,V y dos interpolaciones de altura para la puerta cerrada, una por hoja. En DOS, E034h modifica los extremos únicamente para el tipo con bisagra. C7E3h desplaza los datos de imagen y deja a cero la abertura. La rama de dos hojas C866h conserva en cada extremo `32 − 4*fase` columnas de la imagen. La [sonda independiente](../../tools/tr007/walls/edges.py) ejecutó las tres modalidades de traslación en las fases 0–7. Se conservaron los extremos en 24/24 casos y se verificaron los 4096 bytes de cada una de las 24 páginas con una textura sintética sin ceros.

En el perfil original [visibleDoor](../../src/render/wall_sampling.h) reúne las dos hojas cerradas en una sola cara de dibujo con la textura completa. Es una adaptación de la pose para la escena. La apertura lógica, la colisión, el modelo de puerta y la vista moderna conservan sus hojas. La prueba del port recorre las 1978 puertas cerradas y verifica además la conservación de los extremos de las partidas en dos hojas. Las fases en movimiento siguen usando la geometría móvil de Vortex. La equivalencia de su muestreo bajo perspectiva con la página desplazada de DOS queda pendiente. La prueba de rutina DOS documenta la operación de referencia, sin acreditar todas las fases renderizadas por el port.

En un tercer ensayo pareado, con `completeFloor` activo en **ambas** versiones, la unión de las hojas cerradas redujo el MAE de las 128 vistas de 0,91295 a 0,88709. Mejoraron nueve vistas y las otras 119 conservaron todos los colores de las regiones evaluadas. Cambiaron 6406 píxeles, de los que 4 coincidían con DOS antes y 6366 después. En 17-0 los 1962 píxeles modificados recuperaron su color exacto. En 12-0 lo hicieron 1122 y en 23-2, 254. En 8-0, 15-0 y 18-0 quedaron 40 píxeles modificados sin coincidencia exacta en total. Se aisló este ensayo para excluir el efecto simultáneo de extender las regiones de planos, que sí cambiaba diez píxeles en 29-0.

## Contrato de Vortex y pruebas independientes

1. En `include/vortex/render/first_person/walls/wall_sampling.h`, `WallSampling` configura la base, el recorte, la transición entre perspectiva y recorrido afín, y la fase. `WallInterval` describe el dominio de interpolación de una columna. `WallVariants` devuelve una muestra habitual de `WallCatalog`, una segunda textura opcional del mismo tamaño y una posible omisión de columna. La consulta de materiales toma datos inmutables, carece de destino de dibujo y nunca recibe el búfer de imagen.
2. En `src/vortex/render/first_person/walls/sampled_walls.cpp`, `sampleWalls` comparte entre CPU y GPU el cálculo de las columnas, la profundidad, la ordenación de contactos y los cortes de transparencia. `ColumnWriter` usa `VerticalSpan` y `appendMaskedSpan`. Para CPU, `drawSampled` y `drawSampledMasks` reparten columnas entre trabajadores. Se conservan las bandas de altura independiente y la consulta de tapas móviles. Estas últimas siguen usando el cálculo de contacto habitual y su selector de material.
3. En `src/vortex/gpu/walls.cpp`, `Walls::prepareSampled` recibe las dos direcciones del atlas a través de `ResolveWallSample` y genera una instancia por tramo visible. El formato privado conserva sus **44 bytes**, usando un campo negativo para identificar el intervalo fijo. La fase fraccionaria y el paso entero se reparten entre dos atributos con un máximo de 24 bits significativos cada uno. `walls.metal` y `walls.hlsl` reconstruyen V y eligen el origen por paridad absoluta de pantalla. Cambiar la fase intercambia las direcciones. La composición usa la profundidad D32 habitual, sin segunda pasada de color ni lecturas de la GPU por la aplicación.
4. Los tipos y métodos son adicionales. Se conserva el tamaño de las estructuras existentes y la ruta sin perfil. Texturas, imágenes índice y máscaras se comparten durante el dibujo. No hay texturas por columna. Este contrato puede usarse con otras cuadrículas de texeles, centros de imagen y escalas. Requiere focal entera y los límites publicados en la cabecera. La implementación rechaza combinaciones con `wallRows`, `wallBase`, `pairedEdges`, `outsideOpening` o `radiance`. La iluminación dinámica regional sigue fuera del alcance.
5. `tests/vortex/wall_sampling.cpp` usa una escena sintética de 128×21, centro (62,10), focal 16 y texturas 4×3. Comprueba inclusión de extremos, relleno, inversión de fase, transparencia tras recorte, profundidad, diagonal próxima, ejecución en serie y paralela, entradas inválidas y reutilización tras una escena vacía. `tests/vortex/scene_residency.cpp::sampledWalls` usa 96×39 y texturas 7×5. Rechaza una variante ausente y comprueba la recuperación y la igualdad con CPU en ambas fases y dos umbrales de proyección. La generación del atlas queda en 2 tras añadir la variante. Se ejecutó Metal. El cambio HLSL por sí solo no acredita una ejecución de Direct3D 12 o Vulkan.

## Resultados de la escena integrada

La [sonda de producción](../../tools/tr007/walls/controls.py) mantiene las cinco cámaras, máscaras, fases y páginas de diagnóstico de [TR-006](uv6.md). Una copia de laboratorio etiqueta los materiales residentes con bloque, fila, U y V. Otra ejecución utiliza los colores normales. Se verifica por separado el índice fuente del recurso, el índice traducido de DOS y la paleta. En 31-2 se mantiene la exclusión de Y99 y el orden de direcciones por columnas. Las dos últimas columnas exigen que coincidan material, U, V, índice fuente, fila y RGB en la misma selección de DOS.

| Vista | Bloque | Muestras DOS | TR-006 U,V y fila | TR-007 CPU | TR-007 Metal |
|---|---:|---:|---:|---:|---:|
| 7 norte | 17 | 6824 | 0 | 6824 | 6824 |
| 7 norte | 43 | 28 155 | Sin cifra publicada | 28 155 | 28 155 |
| 7 sur | 17 | 6901 | 250 | 6901 | 6901 |
| 7 sur | 14 | 13 696 | Sin cifra publicada | 13 696 | 13 696 |
| 16 frente | 58 | 1181 | 0 | 1181 | 1181 |
| 16 reverso | 58 | 3773 | 147 | 3773 | 3773 |
| 31-2 | 10 | 3973 | 12 | 3973 | 3973 |
| 31-2 | 11 | 5014 | 76 | 5014 | 5014 |
| **Total** | | **69 517** | | **69 517** | **69 517** |

La primera cara de control de planta 7 vuelve a X110–206 e Y68–144 y la contraria a X110–207 e Y68–144. La prueba del port coteja las huellas de U y V de ambas vistas y la cobertura completa sin objetos delante. En WO08L17 de planta 16, (127,68) y (127,69) comparten U12 V0 e índice 189. La primera posición elige tabla 1 e índice 92 y la segunda tabla 0 e índice 189. Se recuperaron los **113/113** pares delanteros y **282/282** traseros donde dos filas contiguas usan el mismo texel con diferente salida VGA. En las cinco vistas completas, los dos dispositivos coinciden en los 320 000 píxeles de mundo. El contraste con DOS está limitado a las muestras identificadas. No demuestra coincidencia universal de tapas, puertas móviles, diagonales, distancias, contactos simultáneos ni animación.

## Reproducción privada

Se usan las copias del laboratorio TR-006, la copia de datos en `research/tr007/original`, el árbol Release de CMake con Makefiles, Python con Unicorn para las rutinas DOS y Python con NumPy para el análisis visual. Los resultados nuevos quedan en `research/tr007/walls`. La opción `--read` vuelve a calcular las métricas sin recapturar.

```sh
research/env/bin/python -B tools/tr007/walls/edges.py
build/release/tr_tests wall_sampling research/tr007/original
research/tr005/py -B tools/tr007/walls/controls.py build/release
research/tr005/py -B tools/tr007/walls/controls.py build/release --read
```
