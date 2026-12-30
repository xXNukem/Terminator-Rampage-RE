# TR-004 · Cadencia, inventario y reproducción de películas

El punto de partida fue [el contraste de TR-003](combat3.md), con una sola transición cronometrada de Beretta a Uzi y una prueba de D con Uzi en reposo. Se usaron [los mismos medios de registro](world4.md) en copias separadas.

## P1-11 · RESOLVED AND VERIFIED para la cadencia estándar

El juego comprueba en AFBBh y B12Ch–B14Ah que el contador 0151h haya recibido dos pulsos de INT 1Ch. La bandera 0400h de 81ACh se encuentra desactivada en la ruta normal de 1040h. El ciclo nominal dura `2 × 65536 / 1193182` segundos, **109,851 ms**. Antes se daban seis pasos de 1/60 s, 100 ms. La diferencia se repetía en cada vuelta. Se conserva `vortex::FixedFrameClock`, con seis subpasos por ciclo y una tasa de 54,619537 Hz. Las duraciones de las cartelas y el servicio del RTC de audio son independientes.

[weapons.py](../../tools/tr004/weapons.py) toma 800 registros de 18 palabras entre los pulsos 790 y 1589. En 800 fija 0F92h a FFh y 0F98h a 3FFFh exclusivamente en esa copia. Solicita un arma cada 96 pulsos desde 810, prueba D, mantiene el disparo y lee fase, fotograma, identidad, propiedad, munición, luz y arma solicitada. [cadence.py](../../tools/tr004/cadence.py) repite en otro proceso con dos pulsaciones de disparo independientes. Se toma la entrada en fase 1, cuadro 1. Los intervalos se expresan en pulsos BIOS y milisegundos nominales.

| Arma | Primer tiro de la serie B | Dos inicios en la repetición | Pulsos entre tiros | ms | Cambio desde la fila anterior en B |
|---|---:|---|---:|---:|---:|
| Beretta | 854 | 855 → 861 | 6 | 329,552 | — |
| Uzi | 950 | 951 → 955 | 4 | 219,702 | 20 |
| M-16 | 1046 | 1047 → 1053 | 6 | 329,552 | 24 |
| AK-47 | 1142 | 1143 → 1149 | 6 | 329,552 | 24 |
| SPAS-12 | 1238 | 1239 → 1259 | 20 | 1 098,508 | 20 |
| HK-95 | 1334 | 1335 → 1343 | 8 | 439,403 | 18 |
| M-30 | 1430 | 1431 → 1453 | 22 | 1 208,359 | 20 |
| V-TEC | 1526 | 1527 → 1531 | 4 | 219,702 | 20 |

3DECh compara el contador anterior a incrementar. En la SPAS aparecen los cinco cuadros de recarga 0–4 en 1246–1254, salida en 1256. En la M-30 aparecen en 1440–1448, salida en 1450. Ambas retenían solo cuatro ciclos en el port. La nueva duración incluye cinco. Los ciclos de fogonazo son 3, 2, 3, 3, 5, 4, 6 y 2, con tiros intermedios según el arma. El radio de disparo acompaña cada uno.

El cambio mide desde la tecla hasta terminar la subida. La toma B tiene dos pulsos hasta la primera fase 4 y la segunda toma uno. En esta última los siete cambios terminan un pulso antes, incluida la transición de 19 pulsos (1,044 s) que motivó la incidencia. La diferencia de fase de lectura explica aquel resultado. El tiempo programado de bajar y subir una Beretta y una Uzi suma diez ciclos. [game](../../tests/main.cpp) exige las siete duraciones, la identidad anterior durante la bajada, el bloqueo de un disparo prematuro, el primer subpaso de repetición y 9 831 subpasos en 180 s a distintas tasas de presentación. La regresión mide temporizadores lógicos, sin certificar latencia de hardware, pulsaciones entre interrupciones ni sobrecarga del programa DOS.

## P2-05 · ORIGINAL DOS BEHAVIOUR CONFIRMED

La acción de soltar con D que recoge el [manual](../reverse-engineering/manual.md) no se implementa en los contextos jugables de esta distribución. Se mantiene la asignación lateral del port.

- [dispatch.py](../../tools/tr004/dispatch.py) ejecuta en Unicorn los 256 valores de AL a la entrada 1435h. El conjunto de casos específicos es 0, Esc, Tab, A, T, M, espacio, V, igual, menos, P y 83h–8Ah. Los otros 237, incluidos 44h y 64h, convergen en 1497h y siguen la ruta común por 7E74h hacia 16D4h. No se halló acción jugable que leyera el código físico 20h en 6A69h ni una retirada de propiedad en 0F92h. La recogida en 1FA9h y el botín enemigo en 39FBh son rutas distintas.
- En la serie B se introducen d y D con código físico a los desplazamientos 29 y 35 y de nuevo d en 45 al disparar. Las 24 intervenciones conservaron arma y máscaras. [drop.py](../../tools/tr004/drop.py) añade cuatro a la pantalla V con siete armas, piezas 0143h, tarjeta 80h y 643 balas. La simulación se detiene en el ciclo 13. Ninguna intervención elimina objetos. F7 tampoco cambia el arma en esa pantalla.
- La prueba nativa de sesión verifica que el desplazamiento y la restauración de la partida no sueltan el arma. Se conserva la distinción entre el texto del manual, el comportamiento de esta instalación y otras posibles ediciones.

## P1-18 · RESOLVED AND VERIFIED para la campaña y la preservación

**Atribución.** Se siguieron las llamadas hacia atrás desde el reproductor. Se corrigieron los desplazamientos de entrada de los dos envoltorios lejanos a 6DA8h y 72B6h. El barrido de llamadas y saltos relativos E8/E9 y punteros lejanos no encuentra otro consumidor. 6DACh recibe 6DA8h y 72D8h, 72BAh recibe 72B6h y 2206h. En las 21 llamadas a 21E4h se verifica que SI recibe un nombre literal y AX la lista de eventos o cero. El conjunto es exactamente el de las 21 películas con acción identificada. Esta comprobación complementa las [aperturas registradas](dos3.md). AWAY, BOMB, PAN_DOWN, RENTRY, SKYNET y TIMEDIS quedan fuera de ese recorrido. Se conservan en **Additional Footage**. No se les asigna trama, orden ni banda sonora por conjetura. El resultado se refiere a esta imagen ejecutable.

**Diferencia oculta por el submuestreo.** Al repetir a 320 × 200 el contraste de RGB de los montajes, TR-003 coincidía en 68/276, 93/200 y 27/38, aunque a 160 × 100 coincidían todas las muestras. La primera discrepancia está en una repetición de palabras de SS2. El DOS llama desde 7175h a 852Ah. Con destino impar emite AL, repite AX dos veces por grupo de cuatro bytes y en los 1–3 bytes de cola repite AL mediante STOSB. [Film](../../src/assets/flc.cpp) aplica esta regla al recorrido DOS. Las miniaturas y los pases individuales conservan la decodificación de archivo y los 27 enlaces de fin a inicio. No se alteró ningún FLC.

[films.py](../../tools/tr004/films.py) lee la grabación ZMBV y los cuadros RGB24 devueltos por el reproductor nativo. Compara firmas BLAKE2 de cada imagen completa con índices de presentación estrictamente crecientes. Dos cuadros nativos idénticos deben corresponder a dos instantes distintos. [gallery](../../tests/gallery.cpp) exige también la huella acumulada RGB de cada montaje y verifica el orden de los fotogramas.

| Montaje | DOS a 320 × 200 | Control a 160 × 100 |
|---|---:|---:|
| Victoria W5 | 276/276 | 276/276 |
| Victoria W13 independiente | 276/276 | 276/276 |
| Muerte D10 | 200/200 | 200/200 |
| Ensamblaje QUIET4 | 38/38 | 38/38 |

**Fase del primer corte.** [cuts.py](../../tools/tr004/cuts.py) activa el final en memoria en el pulso 810 para observar solo el reproductor. 72E7h pone a cero el contador antes de la preparación de la paleta. 7377h espera entre cuadros. En los pulsos 826 a 829 se observan los pares contador/cuadro 1/1, 2/2, 3/2 y 1/3. El port iniciaba la espera del primer cuadro visible desde cero. [Movie](../../src/cinema/movie.cpp) reconoce una sola vez el pulso transcurrido al abrir victoria. No se cambia el orden ni se corrigen clips individualmente.

| Primer retrazo visible desde METDEATH | METDEATH | RUNELEV | SEQ | GETCAR | CTEST | TUNNEL | CYBOR | ENDFLC | HANDWIN |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| W5 | 0 | 852 | 998 | 1079 | 1575 | 1614 | 1922 | 2141 | 3042 |
| W13 | 0 | 853 | 999 | 1080 | 1577 | 1616 | 1923 | 2143 | 3043 |
| TR-004 | 0 | 852 | 999 | 1079 | 1576 | 1614 | 1922 | 2142 | 3042 |

El máximo pasa de cinco retrazos a uno ante W5 y dos ante W13, dentro de la separación de las dos tomas. La galería sigue comprobando apertura individual, navegación, secuencias, reproducción continua, pausa, reanudación, salida y restauración musical. Las 27 películas proporcionan 1 355 cuadros y 27 cuadros de enlace.

## Reproducción local

Desde la raíz, `research/tr004/original` es una copia limpia de la instalación. `research/run1/GAME.RAW` es el volcado histórico. El entorno de `dispatch.py` contiene Unicorn y el de `films.py` NumPy e imageio-ffmpeg. Las sondas requieren Clang y DOSBox-X. Los comandos con `--read` repiten el análisis de las capturas locales. Sin esa opción generan capturas en los subdirectorios de trabajo, por lo que conviene usar otra copia del laboratorio para conservar las anteriores.

```sh
research/env/bin/python tools/tr004/dispatch.py
python3 tools/tr004/weapons.py B --read
python3 tools/tr004/cadence.py --read
python3 tools/tr004/drop.py --read
python3 tools/tr004/lifts.py --read
python3 tools/tr004/lifts.py --late --read
python3 tools/tr004/mobile.py 25 --read
cmake --build build/release --target tr_world_compare
build/release/tr_world_compare
TR_DOS_FRAMES="$PWD/research/tr004/dump" SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy build/release/tr_tests gallery research/tr004/original
research/au2/env/bin/python tools/tr004/films.py --native
```

Para repetir la captura de las 32 cámaras, ejecutar `python3 tools/tr004/world.py` antes del comparador. Acepta números de planta separados por espacios para repetir solo las que no alcanzaron el juego. El comparador falla ante una captura ausente o diferencias de ojo, fuentes fijas, radar o CPU frente a Metal. Informa del error RGB frente a DOS sin convertirlo en una coincidencia.
