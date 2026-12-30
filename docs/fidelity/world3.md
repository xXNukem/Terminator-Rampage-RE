# TR-003 · Luz, desembarcos y caída

## Método

Se consultaron el directorio de recursos y las 32 parejas MAP1/FLOR de la instalación local. Las direcciones de código de este texto corresponden a desplazamientos hexadecimales del volcado descomprimido descrito en [TR-002](geometry.md). Las direcciones DS son relativas al segmento de datos en ejecución.

Las pruebas de referencia usaron copias privadas del juego en DOSBox-X con núcleo normal y 30 000 ciclos fijos. Una sonda en INT 1Ch localizó DS por la cadena en 3420h, guardó muestras de diez palabras en los ticks 780–959 y capturó los 64 000 índices de VGA y el DAC. El procedimiento coloca al personaje en un punto de observación, inyecta teclas y acciona el botón CONTINUE de SCORE. Para visitar directamente las plantas 4, 9, 11, 27, 29 y 31 se alteró el número de origen antes de la carga del mapa siguiente. La sonda de la planta 2 sí recorrió el cambio real 1→2. Estas capturas son de diagnóstico. El inventario, la posición de los actores y la progresión de campaña se verifican por separado. Se descartaron las muestras que permanecieron en la introducción o en el menú, así como la toma con superposición de daño en la planta 27.

Los guiones, temporales e imágenes locales están fuera de la distribución, en `research/geo3`. La secuencia de referencia se obtuvo con `probe4.py`, `probe5.py` y `probe6.py`. En el análisis de luz se usó también el volcado `research/tr2/dos/GAME.RAW` con la primera planta cargada.

## P1-07 · Ascensores

- 102DEh–102F8h comprueban el contacto contra el material. 10A40h suma 64 al ángulo en unidades de 1/512 de vuelta, lo reduce módulo 512 y divide por 128. DS:A194h contiene los desplazamientos de un paso +Y, +X, −Y y −X.
- La ruta 1042Fh–10553h verifica la dirección y el bloqueo, carga con F8A5h e invierte el rumbo sumando 256. El cargador de transiciones conserva la posición del jugador. La cámara se vuelve a situar detrás del pivote.
- En la referencia `arrival4`, el pivote inicial fue (12476,7752) con ángulo 128. La muestra antes del avance muestra el ojo en (12461,7752). El intento de movimiento lleva temporalmente X a 12525. Mientras está visible la puntuación el ángulo cambia a 384. Tras CONTINUE el ojo permanece en (12490,7752). Son 14 unidades a la derecha del pivote por el redondeo de la tabla de seno DOS. El render nativo conserva el desplazamiento continuo de 15 de TR-002.
- Las 36 conexiones tienen un único acceso cardinal y esa misma casilla está libre en la planta contigua en ambos sentidos. Se eliminó la búsqueda de una posición alternativa. En las 72 direcciones, `levels` verifica una orientación fuera del intervalo, una activación desde posición fraccionaria, la posición de destino y la inversión del rumbo. Comprueba también el cruce 1→2 solo con avance. Se conserva la acción explícita de uso desde la casilla contigua.
- El contacto continuo de Vortex acerca al jugador hasta su radio de 40/128 antes de activar el panel. En DOS el paso discreto puede rechazarse antes de alcanzar esa distancia. No se repitieron los 72 recorridos en DOS.

## P2-04 · Caída

106F8h–10781h comparan la altura de apoyo deseada DS:A6CCh con el ojo DS:81E4h, restan la velocidad DS:A6CEh al bajar y duplican la velocidad en los ciclos impares de DS:8ACEh. Al llegar al apoyo, la velocidad vuelve a cuatro. La subida es inmediata. En la copia de prueba `box5` se situó al jugador sobre MAP1 2822h en (88,26) de la planta 4 y se avanzó en +X hacia (89,26).

| Tick BIOS | Ciclo DOS | Ojo | Velocidad después del paso |
|---:|---:|---:|---:|
| 895 | 31 | 98 | 4 |
| 897 | 32 | 94 | 4 |
| 899 | 33 | 90 | 8 |
| 901 | 34 | 82 | 8 |
| 903 | 35 | 74 | 16 |
| 905 | 36 | 60 | 4 |

El port usa la paridad del ciclo lógico. La prueba cubre esta secuencia, el inicio en el ciclo opuesto y la vuelta a la plataforma. El guardado v3 conserva la separación sobre el apoyo y la velocidad. Los formatos anteriores comienzan apoyados. El cambio vertical invalida las tapas preparadas en la escena aunque el jugador deje de avanzar. El tiempo real entre ciclos puede diferir del DOS. Las colisiones laterales siguen la regla de paso desde el apoyo.

## P1-02 · Fuentes de luz

En 20E2h–2144h el juego recorre MAP1 80xx y lee el byte S de objetos sin puntos de vida. Si es positivo lo convierte en un radio multiplicando por 256. Para los objetos destruibles ese campo indica sonido. EE1Eh–EE90h seleccionan las fuentes a distancia inferior a 2048 y reducen el radio a cinco octavos. El inventario nativo reproduce **las 36 ternas XY/radio** de DS:7AA2h en la planta 1. De ellas, las siete cercanas al inicio coinciden con DS:81F6h. El conjunto de mapas contiene 626 fuentes.

| S | Radio activo | Cantidad |
|---:|---:|---:|
| 2 | 320 | 287 |
| 3 | 480 | 55 |
| 4 | 640 | 192 |
| 5 | 800 | 92 |

16E8h establece 1100 para el jugador y 4FDAh lo eleva a 1500 durante el disparo. C410h–C494h calculan la distancia como el mayor valor absoluto de XY más un cuarto del menor, con división entera. Hasta la mitad del radio la fila corresponde al color íntegro. Después se avanza una fila cada `floor(radio / 26)` unidades, a partir de la fila 1. La fuente más intensa prevalece.

La tabla original en el segmento de DS:8AD4h tiene traducciones por índice. Las filas 0–12 se ajustaron a ganancias de luminancia media sobre los índices 16–239. La siguiente lleva los índices 16–255 al color 112. La aproximación usa ganancia ambiente 46/255. La paleta de base de la escena se obtiene de Art. En SHOT24 los 768 canales coinciden con los seis bits superiores de cada componente de BITENG.COL expandidos al entero más próximo sobre 255.

La política de luz de `src/simulation/lighting.h` publica muestras cada 32 unidades en `vortex::IndexedLightField`. El motor compone las fuentes por máximo y aplica el mismo campo a CPU y GPU. La publicación se reutiliza mientras el ojo cuantizado y el destello sean iguales. El campo sustituye la atenuación hiperbólica fija. Permanecen como aproximaciones la conversión a RGB, la fase del disparo, la selección de emisores en movimiento, el sombreado entre extremos de muro y la penalización direccional de C499h y B90Ah. El código DOS de planos también se diferencia del muestreo de Vortex.

## P1-02 · Caras A0

Las 210 marcas incluyen 51, 39, 61 y 59 caras en las direcciones 0, 1, 2 y 3 respectivamente. 161 están en plantas de techo 200. Las capturas con la misma orientación de cámara revelaron que los huecos asimétricos de los túneles aparecían intercambiados. Se invierte U en el índice de las texturas exclusivas A0 al cargar el mapa. La máscara y el color proceden de los mismos bytes. `levels` descarta solapamiento de sus índices con paredes, cajas, suelo y techo. Se contrastaron ambas caras del material A018h de la planta 27 y A0D3h de la 31, el A054h de la 31 y la verja A0B8h de la 11. Las marcas siguen permitiendo el paso.

## Contrastación

La prueba privada `tests.zsh -fsanitize=address,undefined -O1 -g` compiló y ejecutó `tests/levels.cpp` con los datos locales. Pasaron los controles de distribución, radios, ascensores, caída y generación del campo sin informe de los sanitizadores. El programa de diagnóstico `render.cpp` enlazó contra Vortex CPU, presentación SDL y GPU Metal, con ocho RenderWorkers, 320 × 200 y 90°. Se verificó el backend de cada entrega.

Se exportaron 44 parejas de imágenes sin HUD, las 32 entradas de diagnóstico más doce vistas de prueba. En el conjunto hubo 3 691 píxeles con alguna diferencia sobre 2 816 000. El error absoluto medio por canal fue de 0,01161 sobre 255. Este dato compara los dos backends, no la fidelidad al original. Una de las vistas adicionales corresponde a la posición de la toma descartada por daño. La imagen nativa en esa posición sí es válida para comparar renderizadores.

La tabla siguiente muestra error absoluto medio de luminancia de 8 bits frente a DOS, en rectángulos con extremo superior excluido. Las vistas nativas anteriores usaron la atenuación, paleta y orden de U previos a TR-003. Son mediciones locales sobre una selección de superficies. No aíslan el efecto de cada cambio. Las tomas DOS contienen interfaz y actores, y el reloj de animación no se sincronizó con el port.

| Planta y zona | Rectángulo XY | Antes | TR-003 |
|---|---|---:|---:|
| 1 pared izquierda | (0,50)–(123,150) | 6,0 | 5,4 |
| 1 puerta | (127,79)–(190,115) | 17,9 | 15,3 |
| 1 suelo | (84,131)–(138,169) | 9,8 | 10,6 |
| 2 suelo del desembarco | (60,137)–(127,171) | 18,3 | 18,8 |
| 4 muro cercano | (60,20)–(280,109) | 3,9 | 3,4 |
| 9 ladrillo alto | (38,22)–(280,77) | 7,6 | 6,4 |
| 9 caja | (18,85)–(134,173) | 7,5 | 7,6 |
| 11 verja | (13,109)–(144,129) | 47,3 | 38,1 |
| 27 A018h | (114,65)–(215,107) | 14,6 | 10,6 |
| 29 A013h | (113,21)–(213,94) | 14,5 | 10,0 |
| 31 A0D3h | (40,5)–(160,119) | 12,6 | 5,5 |

En la planta 11 persisten discrepancias en las franjas del pavimento, los fluorescentes, el fondo tras las rejas y la visibilidad de elementos repetidos. En 29 y 31 siguen cambiando el patrón del suelo y el techo. Se ensayaron ocho simetrías de las imágenes de planos sin obtener una correspondencia uniforme. Para aislar la causa quedan por contrastar las direcciones de muestreo del código DOS a nivel de texel y la asignación del mosaico a cada fila. La prueba de plantas confirma referencias y tamaños. No garantiza igualdad de todas las caras con DOS.
