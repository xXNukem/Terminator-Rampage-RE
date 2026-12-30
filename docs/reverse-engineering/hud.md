# HUD, mapas e inventario

## Referencias

El [manual impreso](manual.md), pp. 13 y 29–30, describe el color de los indicadores, el mapa local, la identificación de enemigo y las acciones. Las dimensiones y posiciones proceden de los [recursos gráficos](art.md). Se consultaron capturas de [Asteroid G](https://www.asteroidg.com/index.php?page=20241209_terminator_1993_dos&section=articles) y [DOS Games Archive](https://www.dosgamesarchive.com/download/the-terminator-rampage) para corroborar la colocación de la interfaz y el aspecto del combate. Las cadenas de munición, objetivos, armas y componentes aparecen en la imagen de memoria de la copia de investigación. El ejecutable de referencia tiene SHA-256 `396bee932d597202540ceee1fd487225e372a721813e30d21f79c6b00cc4da14`. Ninguno de estos materiales se distribuye con el proyecto.

## Comprobaciones visuales y numéricas

**Menú principal.** Se contrastó la capa de imagen con la captura local de DOSBox-X en el menú, sin botón de acción activo y con dificultad Normal. En el rectángulo de la dificultad cambian 898 píxeles. La rampa azul 160–169 pasa a 240–249 y el texto de índice 19 pasa a 110. El rectángulo efectivo es x 257–313, y 119–134. Para New Game es x 5–98, y 40–55. La prueba independiente del fondo más la dificultad en una superficie de SDL a 320 × 200 produjo 63 935 píxeles RGB idénticos de 64 000. Las 65 diferencias estaban en x 159–167, y 99–109, ocupadas por el puntero DOS. El menú interactivo del port también resalta el foco del teclado.

**Pantalla inicial.** La [referencia publicada de la Beretta](https://www.asteroidg.com/images/screenshots/terminator_1993_dos_01.png) es una captura indexada a 640 × 400. La comparación tomó una muestra de cada bloque de 2 × 2 y convirtió cada índice con BITENG.COL. Para comprobar solo la interfaz, se dibujó la capa de juego en una superficie negra de SDL con el mensaje inicial, sin escenario, a escala 1. Se contabilizaron los píxeles no negros de esa capa cuyo color coincidía con el índice de referencia. Se omitió la fila 199 porque está completamente negra en la captura publicada. La rutina DOS de 4299h a 42ABh confirma que se borra al final. Hay una comprobación independiente de esta fila en las ocho armas nativas.

| Zona, coordenadas inclusivas | Coinciden / examinados |
|---|---:|
| Estado, (4,3)–(98,45) | 558 / 558 |
| Salud y armadura, (3,164)–(11,196) | 173 / 173 |
| Radar, (252,114)–(317,179) | 2 903 / 2 903 |
| Nombre, (281,188)–(310,194) | 68 / 68 |
| Aviso, (99,28)–(233,34) | 290 / 290 |
| Beretta, (100,94)–(239,198) | 4 211 / 4 211 |

La comparación comprueba la posición y tinta de los elementos visibles en este caso. No determina si faltan píxeles en otras regiones, el negro de las sombras, la orientación del mundo 3D ni la temporización de las acciones. La imagen de terceros tampoco acredita una ejecución local del nivel bajo DOSBox-X.

## Datos del ejecutable

Estos desplazamientos corresponden a la [captura local de memoria](sequences.md). El análisis es estático y permite distinguir las constantes de presentación de las reglas que siguen pendientes de observación.

| Rutina | Lectura |
|---|---|
| 3E0Fh–3E47h | Si DS:0E49h está activo, el programa avanza un contador módulo 16 y suma las tablas DS:0E4Ch y DS:0E6Ch a los desplazamientos de la animación. Después restaura la cabecera. |
| 3E4Fh–3F0Eh | La altura verde es la salud redondeada hacia arriba en grupos de cuatro. La azul es la suma de diez palabras en DS:0F7Ch dividida entre 32. Si el arma activa es 80h, una tercera barra roja muestra DS:0FA4h dividido entre 32. |
| 1DEAh–1E3Dh | Los límites por zona de armadura son 60, 85, 85, 120, 60, 60, 75, 75, 90 y 90. Total de 800, equivalente a 25 píxeles de barra. |
| 3F98h–3FC2h | El campo +50h selecciona la línea activa, con desplazamiento adicional de dos bytes por tipo de granada. El bit 0 de +52h determina el índice 4 o 14. |
| 4116h–4194h | HEAT muestra la potencia elegida en DS:0F96h y ACCESS indica tarjeta. |
| 4FA6h y 529Ch | El V-TEC comprueba y resta la potencia a la energía disponible. En 13F8h se llama a la rutina de recuperación, que suma 11 hasta 1000. |
| 41DCh–4296h | La identificación usa el contador DS:8ACEh módulo longitud del CFA. La barra en x 254, anchura 3, termina en y 178 exclusiva. La salud del actor y el máximo de su familia se desplazan a la derecha 0, 0, 1, 1, 2, 2 o 5 bits en orden de plantilla. Se pinta en rojo la salud restante y en azul la perdida. El nombre empieza en (262,171). |
| 430Eh–4515h | El radar parte de X e Y menos 16. Conserva el centro junto a los límites. El jugador ocupa (283,147) y la dirección es una marca adyacente de ocho orientaciones. Los índices son 65 para el marco, 70 para muros y exterior, 64 para puertas, 27 y 248 para salidas. En 4415h se exceptúa una puerta concreta. |

### Modo de disparo

En 51E3h se selecciona una ficha de 55h bytes partiendo de DS:3420h. En 1598h se comprueba el bit 1 del byte +52h, en 15A0h se conmuta el bit 0 si se permite y en 4F82h se lee este último al disparar. La rutina 52AEh copia los ocho valores individuales a DS:25B5h. El byte +53h contiene los índices 0, 1, 2, 3, 5, 4, 6 y 7.

| Arma | Valor inicial de +52h | Modo |
|---|---:|---|
| Beretta | 0 | Simple |
| Uzi | 1 | Automático |
| M-16 | 3 | Conmutable, inicialmente automático |
| AK-47 | 3 | Conmutable, inicialmente automático |
| SPAS | 0 | Simple |
| HK-95 | 1 | Automático |
| M-30 | 0 | Simple |
| V-TEC | 3 | Conmutable, inicialmente automático |

La presentación consulta el modo del arma activa. TR-002 conserva los tres modos conmutables, la durabilidad de diez zonas, la energía exacta y la fase de marcha. 170A–1737 intercalan el índice 4 en píxeles alternos al recibir daño. Se conserva una textura transparente de 320 × 200 para este efecto. 59ED–5A8D usa DS:3AE4 y DS:3B04 para ubicar la precisión y las bajas. SCORE.MNU compone los iconos W00–W07 y E00–E05 que cuentan con datos. Se usa división entera, con el margen derecho marcado por las tablas. La prueba hud contrasta 25 % y 75 % dentro del área original de cada arma. El nombre PLAYER permanece fijo.

## Convenciones de presentación

- **Texto.** El estado empieza en (6,4) y avanza seis píxeles por línea con SMTXT. Los indicadores de salud y armadura ocupan tres píxeles de ancho y hasta 25 de alto. La munición activa cambia de rojo a amarillo según el modo de disparo. Se usa FONT.DAT en menús y páginas de inventario.
- **Radar.** En la posición inicial X 16, Y 28 se ven las columnas de mundo 31 a 0 y las filas 12 a 43. El eje X crece hacia la izquierda y el Y hacia abajo. Cada celda ocupa 2 × 2 píxeles. Al apuntar con el jugador hacia +X, la marca de dirección queda a la izquierda. La orientación se contrastó comparando el trazado de paredes en ocho orientaciones posibles. La zona de proximidad muestra geometría adyacente aunque aún no se haya recorrido. El mapa ampliado es una adaptación de la función Tab solicitada. Usa únicamente las celdas registradas en la partida, el sentido de las salidas y el estado de las puertas. M y T modifican la presentación durante la sesión.
- **Objetivo.** TARGET.IMG indica el marco en (252,106) y los siete CFA de prefijo TARG aportan las imágenes animadas. Se conserva la posición de cada CFA y se superpone el medidor de daño. La distancia máxima de 15 celdas y el margen angular son aproximaciones que siguen pendientes de validación.
- **Armas.** MUZ presenta el reposo en el fotograma cero. Los siguientes muestran fogonazo, retroceso y, según el arma, expulsión. Los prefijos UP y RE contienen elevación y recarga. Existen RE para SPAS y M30. La duración actual depende de los contadores de juego, con 15 pasos de elevación, ocho de disparo y recarga durante el resto de la espera. Se verificaron las ocho armas con los datos propios. Falta precisar tiempos y estados intermedios de DOS.
- **Enemigos.** La inspección de T800, CSM101, MGUARD y MBORG muestra las cinco orientaciones en los sufijos 1–5. Los fotogramas 0 y 1 representan giros, 2 una pose orientada y 3–10 la marcha. El sufijo 6 reúne reacciones y disparos, con fogonazos en la parte final. El 7 es una destrucción cuando existe. CSM1016 incluye una transformación. El repertorio exacto de transiciones de la IA no se deduce únicamente de estos recursos.
- **V-TEC.** VTEC.MNU contiene el croquis y las catorce piezas VTEC00–13.IMG se colocan en sus posiciones de cabecera. La lista muestra en rojo lo recogido y en gris lo pendiente. La columna de armas y acceso es una ampliación del port.
- **Puntuación.** En SCORE.MNU, E00–05.IMG muestran bajas definitivas y W00–07.IMG la precisión de las armas usadas. No se cuentan autodestrucciones de Seeker ni caídas recuperables. El infiltrado conserva su clasificación tras transformarse.
- **Otros menús.** SETUP.MNU, LOADSAVE.MNU y MAINMENU.MNU aportan sus fondos auténticos. Los ajustes modernos y controles de la partida nativa pertenecen al código de aplicación.

## Ejecución y cobertura

En [hud.cpp](../../src/ui/hud.cpp), `Hud` toma prestados `Art` y el renderer SDL. Las texturas de imágenes y glifos pertenecen a la vista. Se crean por demanda, permanecen residentes y se liberan antes de destruir el renderer. Las versiones normal, con transparencia y resaltada se almacenan en ranuras distintas. `vortex::IndexedMaterial` resuelve los índices, `GlyphRun` sitúa las letras, `GridMap` y `IndexedLayers` componen la cartografía, `PixelCanvas` dibuja los indicadores y `presentation::upload` publica las texturas. `FrameSequence` muestrea las animaciones. La aplicación decide qué mostrar y ordena la presentación en la vista lógica. CPU y GPU usan la misma capa SDL.

La [prueba de interfaz](../../tests/hud.cpp) usa una superficie de SDL. Comprueba el cambio del botón Normal, una lectura repetida del HUD, indicadores, alternancia de M y T, identificación de objetivo, las ocho armas, exploración y piezas del V-TEC. Las pruebas independientes de gráficos e interfaz se ejecutaron con ASan y UBSan. No incluyen entrada física, visibilidad en todos los monitores ni un recorrido de campaña.


La vista ampliada de TR-001 ofrece tres escalas. Se usa GridMap::origin para el seguimiento y el desplazamiento acotado y se recorta la textura de la planta, sin reconstruir el mundo. Los controles de escala y desplazamiento pertenecen al port.

## TR-003 · DAC, radar y cambio de planta

La referencia de paleta SHOT24 coincide en los 768 canales con los seis bits altos de BITENG.COL expandidos al entero más próximo sobre 255. La corrección se aplica a la paleta de escena. Se mantuvo la ruta propia de los cambios de paleta FLC.

El ensayo de HUD compara el código de color por muestra del rectángulo [252,318) × [114,172) de las plantas 2, 11, 29 y 31. Los cuatro patrones de 3 828 muestras se reconstruyen con las posiciones y orientaciones de las sondas. Se excluyó una toma de la planta 27 con el radar oculto por el retrato de identificación. Las comprobaciones de desplazamiento y escala del mapa ampliado son funcionales.

El cambio de planta muestra SCORE.MNU y espera confirmación. Se contrastó la llegada 1→2. La prueba de sesión mantiene la página sin avanzar el mundo, continúa, guarda y verifica posición, dirección e inventario. Dos lecturas conservan 3 197 de 3 200 muestras respecto al fondo del recurso. Esa proporción no mide la fidelidad del texto dinámico frente a una captura DOS.
