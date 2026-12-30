# TR-003 · Reloj FM y trazas de los finales en DOS

Las [matrices de audio y secuencias](audio.md) identifican cada archivo. Los desplazamientos de datos son hexadecimales, relativos a DS en la imagen de memoria descrita en [secuencias](../reverse-engineering/sequences.md). Las capturas son locales. No se incluyen recursos, imágenes de memoria, controladores ni grabaciones en el código.

## P1-16 · Nueve nombres sin disparador confirmado

Se buscaron nombres con y sin extensión, sin distinguir mayúsculas, en el código y datos de GAME.RAW hasta 26D70h, las 1 119 cargas útiles de GLOBAL.BSA y el texto descodificado de los 32 INF. Se comparó cada VOC candidato con los otros 76, primero por igualdad binaria y después por correlación normalizada del PCM de 8 bits centrado en cero. En esta comparación se desplazaron las muestras en su frecuencia de origen. Detecta duplicados y coincidencias parciales, con menor sensibilidad a copias con cambio de frecuencia.

| Nombres | Resultado |
|---|---|
| BORGEXP | El archivo completo coincide byte a byte con BORGX, SKIMX y TERMX, incluidas las 5 005 muestras. Oír ese efecto no identifica cuál de los cuatro nombres se solicitó. No se encontró una petición de BORGEXP. |
| CRANE2, HKDIVE, RENTRY, STEAM1, STEAM2 | Sin nombre en los lugares examinados ni duplicado binario. Máximos absolutos de correlación 0,090, 0,136, 0,161, 0,084 y 0,060 respectivamente. La coincidencia del nombre RENTRY con un FLC tampoco demuestra sincronización. |
| NODESHOT, NODEFALL, NODEX | Declarados en LEVEL32.INF como 20, 21 y 22. Ningún objeto de los 32 INF tiene la directiva S para esos índices. Los cuatro campos de sonido de Meta-Node, desde DS:2E3B + 6 × 2D + 25, valen 4, 10, 10 y 47. Remiten a HK95, SEEKERX dos veces y NODEV. NODEFALL da 0,665 con NODEV a 25 muestras de desplazamiento. Los archivos difieren. |

Se conservan los nueve para audición individual. La búsqueda no descarta cadenas construidas dinámicamente o variantes de otra edición. Se evita añadir sonidos a la campaña por similitud o por una declaración sin consumidor.

La prueba de pausa inicia NODESHOT con el dispositivo SDL de prueba, deja consumir al menos un tercio, pausa 75 ms y verifica que el contador de muestras de Vortex permanece fijo y que la voz sigue activa. Al reanudar, el incremento total debe ser exactamente 3 240 muestras. Esto distingue una continuación de un reinicio. El contador de `Audio::soundFrames` mide las muestras fuente consumidas por el mezclador, antes del remuestreo y la latencia del dispositivo.

## P1-17 · Deriva de INTRO

La captura histórica de TR-002 llegaba a 1 522 ataques de la primera pasada. En TR-003 se grabaron por separado pasadas completas de RAMPAGE.EXE con DOSBox-X, núcleo normal, SBFM y SBDIG configurados en una copia de trabajo. Se usó `DX-CAPTURE /-V /O RAMPAGE.EXE`, sin sonda ni entrada de teclado. Se recogieron las escrituras OPL de los DRO v2, detectando los flancos ascendentes del bit de tecla de B0h–B8h. Se alineó el primer ataque de INTRO de cada toma con el primer ataque de la pista nativa. Cada fila mide los 1 645 ataques hasta el tick 11 325. La diferencia es el tiempo DOS menos la separación nominal de los ticks nativos a 120 Hz, en ms.

| Ciclos fijos | Primer ataque desde el primero de LOGO | Mediana | Máximo |
|---:|---:|---:|---:|
| 18 000 | 9 413 | 61,7 | 167,7 |
| 30 000 | 9 449 | 59,0 | 166,7 |
| 60 000 | 9 422 | 60,7 | 166,7 |
| 45 000, validación independiente | 9 406 | 59,3 | 158,7 |

En los cuatro casos, SBFM asigna cada ataque a la voz siguiente módulo nueve frente a la compilación aislada. El port conserva ahora el cursor de asignación al terminar LOGO.XFM y prepara esa variante de INTRO.XFM en el hilo de control. La selección exige que LOGO haya terminado. La huella FNV-1a de voz, frecuencia, operadores y conexión, con el volumen de secuencia de 89 %, es 9BD498DFh en las cuatro capturas y en la prueba nativa. Las comparaciones de XPLAY conservan su propio volumen de 100 % y cursor inicial. El ajuste no pretende reconstruir la envolvente residual del chip entre pistas.

Se repitió la captura a 30 000 ciclos cambiando una variable por vez. Saltar a menú a los 16 s, quitar SBDIG o aumentar la ganancia de secuencia a 100 % produjo máximos de 166,7 ms en los tres casos. El salto evita incluso abrir DESERT, HAND, CHEYENNE y MORPH. No hay evidencia suficiente para atribuir el desfase a esos vídeos, los VOC o el volumen. XPLAY con el mismo SBFM y la misma partitura aislada tiene un máximo de 7,33 ms.

Se evaluó fuera del juego una interpolación lineal de los retrasos de la toma de 30 000 ciclos. A 0, 7, 25, 40, 80, 87 y 95 segundos se asignaron 0, 3, 41, 57, 79, 94 y 164 ms. Con esos puntos congelados, la validación independiente a 45 000 ciclos da mediana absoluta de 2,3 ms y máximo de 13,2 ms. Es una descripción empírica de estas capturas. No explica el origen de la diferencia, ni acredita el comportamiento de otra máquina DOS o de las vueltas siguientes. Se conserva el reloj nominal en producción. La comparación no incluye latencia del dispositivo de audio nativo.

## P1-18 · Muerte y victoria

Se usaron copias separadas de la instalación, con RAMPAGE.COM, CPU normal a 30 000 ciclos, vídeo ZMBV y entrada programada dentro de DOSBox-X. Una sonda residente de laboratorio anotó en cada interrupción de BIOS las coordenadas del jugador, salud, contador de victoria, ID de sonido, manejador de música, puntero de evento FLC y máscara V-TEC. La sonda identificó el segmento por dos firmas y exigió la posición inicial 2097, 3648 antes de modificar el estado en memoria. No cambió instrucciones ni archivos del juego original.

- Para muerte se puso la salud a cero y se activó el bit 0080h de DS:81AA, como hace la comprobación de daño en 4F16h. Poner solo la salud a cero dejó al jugador en la escena.
- Para victoria se puso DS:0DFC a 7, valor escrito al derrotar al Meta-Node. El propio juego decrementó hasta cero y salió del bucle. Con SBFM se observó la apertura de WIN.XFM antes de METDEATH. En muerte se abrió INTRO.XFM antes de PCDEATH.

Estas pruebas ejecutan las ramas finales del programa DOS desde la planta 1. No acreditan una partida completa, el combate final, la progresión ni la obtención de las piezas.

### Montaje y color

Los índices de refresco siguientes pertenecen al AVI de modo gráfico, desde cero, a unos 70,086 Hz. D10 y W5 usaron los campos de audio vacíos de la instalación. D14 y W13 usaron ambos drivers. Para cada FLC se compararon las firmas de los cuadros nativos con los refrescos capturados, muestreando 160 × 100 píxeles RGB tras la conversión DAC de seis bits. Los cuadros idénticos consecutivos pueden compartir firma. La prueba reconoce contenido y permite fechar transiciones, sin distinguir cada refresco de un cuadro repetido.

| Rama | Orden de apertura FLC | Sin audio | Con audio |
|---|---|---|---|
| D10 / D14 | PCDEATH, NUKE1, NUKE2, NUKTED, NUKT800 | 2908, 3222, 3405, 3497, 3931 | 4020, 4336¹, 4517, 4610, 5043 |
| W5 / W13 | METDEATH, RUNELEV, SEQ, GETCAR, CTEST, TUNNEL, CYBOR, ENDFLC, HANDWIN | 2965, 3817, 3963, 4044, 4540, 4579, 4887, 5106, 6007 | 4072, 4925, 5071, 5152, 5649, 5688, 5995, 6215, 7115 |

¹ Se encontró el cuadro 1 de NUKE1, sin coincidencia para el cuadro 0 en D14. D10 contiene las firmas de los 200 cuadros de muerte. D14 contiene 199. W5 y W13 contienen las de los 276 cuadros de victoria. Las dos cartelas DEATHTX aparecen después de PCDEATH y de NUKTED. Entre METDEATH y HANDWIN hay 3 042 y 3 043 refrescos. La fórmula anterior del port añadía un refresco en cada corte, proyectando 3 053. Se retiró ese sumando para victoria, conservando la presentación del último cuadro.

Ninguna de las seis películas sin asignación apareció en el registro de aperturas de las introducciones completas, la entrada a la primera planta o las dos ramas finales. AWAY, BOMB, PAN_DOWN, RENTRY, SKYNET y TIMEDIS siguen sin evento acreditado. La prueba posterior de ensamblaje tampoco solicitó ninguno de los seis archivos.

### Ensamblaje de V-TEC

En una copia de diagnóstico se activó el paso de planta 1 a 2. Se situó al jugador sobre el componente real FVTEC11.IMG en (46,5 · 6,5), con máscara DS:0F98h igual a 37FFh. El juego cambió por sí mismo la máscara a 3FFFh. Las entradas de apertura de VTECDONE.VOC y VTEC.FLC aparecen en ese orden en el registro local `research/tr3/vtest/probe.log` con marcas 1008176415 y 1008351521. Las marcas son del registro de archivos y no expresan segundos de reproducción. Al cotejar el vídeo ZMBV con los índices de color expandidos como en VGA se localizaron los cuadros 1 a 37 de la película en muestras de 160 × 100. El cuadro cero no quedó identificado de manera independiente. La primera toma contiene música y el coeficiente PCM de 0,357 se considera insuficiente para aislar el sonido. La repetición con el teclado de W15 y MIXER FM 0 en `quiet4` identificó los 38 cuadros, incluido el primero. Hay 37 imágenes distintas a la resolución muestreada. La correlación con VTECDONE a partir del segundo 63,891 del WAV fue 0,997 en 250 ms, 0,996 en un segundo y 0,994 en 1,8 s. Los intentos anteriores que permanecieron en la introducción se excluyeron del contraste. Esta observación es independiente de las campañas que recogieron las catorce piezas.

### Eventos digitales contrastados

D15 y W15 repiten las dos ramas con ambos drivers y `MIXER FM 0` en la copia DOS. La síntesis sigue activa. Se aísla así la salida de efectos en el WAV de 48 000 Hz. Se cotejaron DS:0BA2, puntero de evento, y DS:2930, índice de efecto, con las tablas del ejecutable. El puntero avanza cuatro bytes al dispararse. Para cada evento se correlacionó el PCM original remuestreado contra el canal izquierdo, alineando los relojes de la sonda y el WAV con un desplazamiento común de 331 ms. La búsqueda en cada ventana comienza 26 ms antes del instante estimado y cubre 302 ms de señal. Se tomó el mejor coeficiente normalizado de los primeros 1 700, 4 200 u 8 700 valores. Los tiempos de la tabla son segundos desde el principio de cada WAV. Se mantiene el orden de disparo, incluso cuando otra muestra corta la anterior.

| Toma y clip | Efectos en orden | Comienzos | Correlación mínima |
|---|---|---|---:|
| D15 PCDEATH | AK47, CSM2T800, AK47, AK47 | 60,431 · 60,584 · 61,023 · 61,353 | 0,968 |
| D15 NUKE1 | EXP1, FLASHOLD | 64,925 · 66,626 | 0,997 |
| D15 NUKE2 | EXP1 | 67,522 | 0,999 |
| D15 NUKTED | TED, FLAME1, FLASHOLD | 68,849 · 69,372 · 69,592 | 0,989 |
| D15 NUKT800 | LASER2, LASER1, LASER2, LASER1, LASER1 | 75,027 · 75,743 · 75,963 · 76,512 · 77,611 | 0,938 |
| D15 NUKT800 | BEEP ×5, BEEP2 ×3 | 79,478 · 79,917 · 80,357 · 80,796 · 81,235 · 81,675 · 81,895 · 82,114 | 0,992 |
| W15 METDEATH | SPARK1, VTEC, EXP1, VTEC, SEEKERX, VTEC | 61,145 · 61,462 · 61,792 · 62,122 · 62,451 · 62,781 | 0,912 |
| W15 METDEATH | EXPLODE5, EXP1, SEEKERX, SPARK2, EXPLODE3 | 63,275 · 63,605 · 64,429 · 65,582 · 66,406 | 0,901 |
| W15 METDEATH | EXPLODE1, EXPLODE5, EXPLODE6, EXPLODE5 | 68,548 · 69,866 · 70,525 · 72,173 | 0,974 |
| W15 RUNELEV | SEEKERX | 73,343 | 0,989 |
| W15 SEQ | HELMET1, HELMET2 | 75,414 · 76,237 | 0,865 |
| W15 GETCAR | LIGHTS, START, DRIVE | 78,379 · 80,192 · 80,691 | 0,983 |
| W15 CTEST | DRVFAST | 83,654 | 0,996 |
| W15 TUNNEL | DRVFAST, EXPLODE3 | 84,203 · 87,168 | 0,778 |
| W15 CYBOR | EXPLODE5 | 88,931 | 0,980 |
| W15 ENDFLC | FIRESOFT | 91,728 | 0,994 |
| W15 HANDWIN | FIRELOUD | 104,580 | 0,999 |

Se localizaron los 23 disparos previstos de muerte y los 27 de victoria, correspondientes a 26 archivos distintos. En RUNELEV el puntero queda en 0C5Ah, la segunda entrada del cuadro 1, con índice de sonido 2. La siguiente activación observada pertenece a SEQ. Al repetir la correlación en esa misma ventana usando EXP1 se obtiene 0,311 frente a 0,989 con SEEKERX. Esto respalda el consumo de una única entrada por cuadro en 221Ah.

## Prueba autónoma

Se compiló el módulo, el lector de datos y la prueba de audio en C++17 contra Vortex Audio, AudioSDL y SDL3. La ejecución con `SDL_AUDIO_DRIVER=dummy` y la ampliada con `TR_AUDIO_FULL=1`, AddressSanitizer y UndefinedBehaviorSanitizer pasaron. Esta última instrumentó los archivos del port y usó bibliotecas Vortex ya compiladas. Las huellas musicales y la prueba de pausa se ejecutan sin DOSBox-X. Los análisis de RAM, audio de referencia y coincidencias RGB fueron comprobaciones de laboratorio.
