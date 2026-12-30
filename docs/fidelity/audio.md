# TR-003 · Fidelidad del sonido y del montaje

La evidencia procede de la instalación local, la instantánea desempaquetada de rampage.exe, el controlador de la distribución y capturas privadas de DOSBox-X. Los desplazamientos de código corresponden al [sistema de coordenadas documentado](../reverse-engineering/sequences.md). Las [trazas de DOS](dos3.md) cubren arranque, introducción y ramas de muerte y victoria. Las dos últimas se provocaron ajustando el estado de la partida en memoria. Los eventos restantes se contrastaron con tablas y flujo del ejecutable. Una llamada nativa implementada no equivale a haber reproducido su situación en una partida DOS.

## Efectos

Los 77 sonidos pasaron la decodificación y la prueba de activación en el canal de efectos. La duración es la de la muestra completa en segundos, calculada a partir de la constante de tiempo de su bloque VOC. Los Hz indicados son los redondeados para SDL. La columna de juego incluye el número de índice de INF y entre paréntesis cuántas de las 32 plantas lo declaran. Los fotogramas de las secuencias empiezan en cero. Las posiciones DS son hexadecimales. «Conectado» significa que existe la llamada y su recurso está disponible. «Capturado» añade una correlación de audio positiva durante esa secuencia DOS.

| VOC | Hz | s | Original | Nativo | Estado | Evidencia |
|---|---:|---:|---|---|---|---|
| 45.VOC | 8000 | 0.478 | 0 (32) disparo Beretta | disparo Beretta | Conectado | INF, 5102–513C |
| AK47.VOC | 8000 | 1.489 | 3 (32) disparo AK47 · PCDEATH 1,7,10 | disparo AK47 · PCDEATH 1,7,10 | Capturado | INF, 5102–513C, DS 092F · D15 |
| BEEP.VOC | 8000 | 0.153 | NUKT800 42,46,50,54,58 | NUKT800 42,46,50,54,58 | Capturado | DS 096E · D15 |
| BEEP2.VOC | 8000 | 0.144 | NUKT800 62,64,66 | NUKT800 62,64,66 | Capturado | DS 098D · D15 |
| BORGEXP.VOC | 6024 | 0.831 | Sin referencia localizada | Solo diagnóstico | Sin uso probado | Idéntico a BORGX, SKIMX y TERMX. Sin petición por su nombre |
| BORGFALL.VOC | 8000 | 0.493 | 15 (13) caída Meta-Borg | caída Meta-Borg | Conectado | INF, DS 2E3B + 2D·n |
| BORGSHOT.VOC | 8000 | 0.472 | 14 (13) ataque Meta-Borg | ataque Meta-Borg | Conectado | INF, DS 2E3B + 2D·n |
| BORGV.VOC | 8000 | 1.899 | 45 (13) alerta Meta-Borg | alerta Meta-Borg | Conectado | INF, DS 2E3B + 2D·n |
| BORGX.VOC | 6024 | 0.831 | 16 (13) destrucción Meta-Borg | destrucción Meta-Borg | Conectado | INF, DS 2E3B + 2D·n |
| CLICK.VOC | 8000 | 0.357 | 39 (32) arma sin munición | arma sin munición | Conectado | INF, 5102–513C |
| CRANE2.VOC | 10000 | 3.014 | Sin referencia localizada | Solo diagnóstico | Sin uso probado | Sin literal ni INF |
| CSM101V.VOC | 8000 | 0.876 | 44 (9) alerta Infiltrator | alerta Infiltrator | Conectado | INF, DS 2E3B + 2D·n |
| CSM2T800.VOC | 8000 | 0.605 | 27 (11) transformación Infiltrator · PCDEATH 3 | transformación Infiltrator · PCDEATH 3 | Capturado | INF, 3AC6, DS 0938 · D15 |
| DRIVE.VOC | 8000 | 5.491 | GETCAR 26 | GETCAR 26 | Capturado | DS 0AA3 · W15 |
| DRVFAST.VOC | 10000 | 3.580 | CTEST 0, TUNNEL 0 | CTEST 0, TUNNEL 0 | Capturado | DS 0AAD · W15 |
| EXP1.VOC | 10000 | 4.153 | NUKE1 1, NUKE2 1, METDEATH 5,16 y RUNELEV 1 secundario | NUKE1 1, NUKE2 1, METDEATH 5,16 | Segundo evento omitido | DS 0952, 0A17 · D15, W15 |
| EXPLODE1.VOC | 7407 | 2.453 | METDEATH 46 | METDEATH 46 | Capturado | DS 0A2C · W15 |
| EXPLODE3.VOC | 7407 | 1.289 | METDEATH 33, TUNNEL 28 | METDEATH 33, TUNNEL 28 | Capturado | DS 0A39 · W15 |
| EXPLODE5.VOC | 7407 | 2.165 | METDEATH 14,54,68, CYBOR 3 | METDEATH 14,54,68, CYBOR 3 | Capturado | DS 0A46 · W15 |
| EXPLODE6.VOC | 7407 | 2.208 | METDEATH 58 | METDEATH 58 | Capturado | DS 0A53 · W15 |
| FIRELOUD.VOC | 8000 | 4.971 | HANDWIN 0 | HANDWIN 0 | Capturado | DS 0AC6 · W15 |
| FIRESOFT.VOC | 8000 | 4.973 | ENDFLC 0 | ENDFLC 0 | Capturado | DS 0AB9 · W15 |
| FLAME1.VOC | 10000 | 0.665 | NUKTED 6 | NUKTED 6 | Capturado | DS 095B · D15 |
| FLASHOLD.VOC | 10000 | 4.461 | NUKE1 33, NUKTED 8 | NUKE1 33, NUKTED 8 | Capturado | DS 0945 · D15 |
| GUARDFAL.VOC | 8000 | 2.773 | 18 (5) caída Meta-Guard | caída Meta-Guard | Conectado | INF, DS 2E3B + 2D·n |
| GUARDSHT.VOC | 6993 | 0.464 | 17 (5) ataque Meta-Guard | ataque Meta-Guard | Conectado | INF, DS 2E3B + 2D·n |
| GUARDV.VOC | 8000 | 1.919 | 46 (5) alerta Meta-Guard | alerta Meta-Guard | Conectado | INF, DS 2E3B + 2D·n |
| GUARDX.VOC | 7407 | 1.289 | 19 (5) destrucción Meta-Guard | destrucción Meta-Guard | Conectado | INF, DS 2E3B + 2D·n |
| HELMET1.VOC | 8000 | 0.419 | SEQ 0 | SEQ 0 | Capturado | DS 0A76 · W15 |
| HELMET2.VOC | 8000 | 0.469 | SEQ 6 | SEQ 6 | Capturado | DS 0A82 · W15 |
| HK95.VOC | 8000 | 0.478 | 4 (32) HK95 y disparo Meta-Node | HK95 y disparo Meta-Node | Conectado | INF, 5102–513C, DS 2E3B + 2D·n |
| HKDIVE.VOC | 6024 | 2.296 | Sin referencia localizada | Solo diagnóstico | Sin uso probado | Sin literal ni INF |
| LASER1.VOC | 8000 | 1.377 | NUKT800 8,15,25 | NUKT800 8,15,25 | Capturado | DS 0977 · D15 |
| LASER2.VOC | 8000 | 1.217 | NUKT800 1,10 | NUKT800 1,10 | Capturado | DS 0982 · D15 |
| LIGHTS.VOC | 8000 | 0.745 | GETCAR 12 | GETCAR 12 | Capturado | DS 0A8E · W15 |
| M16.VOC | 8000 | 0.851 | 2 (32) disparo M16 | disparo M16 | Conectado | INF, 5102–513C |
| M30.VOC | 10000 | 0.345 | 6 (32) disparo M30 | disparo M30 | Conectado | INF, 5102–513C |
| M30RELOA.VOC | 10000 | 0.319 | 26 (32) recarga M30 | recarga M30 | Conectado | INF, 3DCE, 3DDE |
| NODEFALL.VOC | 8000 | 1.731 | 21 (1) solo declaración | Solo diagnóstico | Solo INF | INF |
| NODESHOT.VOC | 8000 | 0.405 | 20 (1) solo declaración | Solo diagnóstico | Solo INF | INF |
| NODEV.VOC | 8000 | 0.597 | 47 (1) alerta Meta-Node | alerta Meta-Node | Conectado | INF, DS 2E3B + 2D·n |
| NODEX.VOC | 8000 | 0.176 | 22 (1) solo declaración | Solo diagnóstico | Solo INF | INF |
| PICKUP.VOC | 8000 | 0.324 | 30 (32) recogida | recogida | Conectado | INF, 1FB7 |
| RENTRY.VOC | 10000 | 2.696 | Sin referencia localizada | Solo diagnóstico | Sin uso probado | Sin literal ni INF |
| SEEKERX.VOC | 7407 | 2.209 | 10 (27) muerte Seeker y Meta-Node · METDEATH 9,21, RUNELEV 1 | muerte Seeker y Meta-Node · METDEATH 9,21, RUNELEV 1 | Capturado | INF, DS 2E3B + 2D·n, DS 0A20 · W15 |
| SEEKV.VOC | 8000 | 0.940 | 42 (27) alerta Seeker | alerta Seeker | Conectado | INF, DS 2E3B + 2D·n |
| SKIMMERV.VOC | 8000 | 1.947 | 41 (14) alerta Skimmer | alerta Skimmer | Conectado | INF, DS 2E3B + 2D·n |
| SKIMSHOT.VOC | 6993 | 0.225 | 8 (15) ataque Skimmer | ataque Skimmer | Conectado | INF, DS 2E3B + 2D·n |
| SKIMX.VOC | 6024 | 0.831 | 9 (31) muerte Skimmer y explosión M30 | muerte Skimmer y explosión M30 | Conectado | INF, DS 2E3B + 2D·n, 16D4, 51D7 |
| SLC.VOC | 8000 | 2.297 | 36 (32) cerrar puerta 1 | cerrar puerta 1 | Conectado | INF, 1B84, 1628 |
| SLO.VOC | 8000 | 1.696 | 32 (32) abrir puerta 1 | abrir puerta 1 | Conectado | INF, 1B84, 1628 |
| SPARK1.VOC | 10000 | 2.270 | HAND 1, METDEATH 0 | HAND 1, METDEATH 0 | Capturado | DS 0A60, 0B8B · W15 |
| SPARK2.VOC | 10000 | 1.332 | MORPH 23, METDEATH 28 | MORPH 23, METDEATH 28 | Capturado | DS 0A6B, 0B96 · W15 |
| SPAS.VOC | 8000 | 0.728 | 5 (32) SPAS y disparo Terminator | SPAS y disparo Terminator | Conectado | INF, 5102–513C, DS 2E3B + 2D·n |
| SPASRELO.VOC | 8000 | 0.918 | 25 (32) recarga SPAS | recarga SPAS | Conectado | INF, 3DCE, 3DDE |
| SPC.VOC | 8000 | 2.504 | 38 (32) cerrar puerta 3 | cerrar puerta 3 | Conectado | INF, 1B84, 1628 |
| SPO.VOC | 8000 | 2.642 | 34 (32) abrir puerta 3 | abrir puerta 3 | Conectado | INF, 1B84, 1628 |
| START.VOC | 8000 | 1.851 | GETCAR 23 | GETCAR 23 | Capturado | DS 0A99 · W15 |
| STEAM1.VOC | 10000 | 1.307 | Sin referencia localizada | Solo diagnóstico | Sin uso probado | Sin literal ni INF |
| STEAM2.VOC | 10000 | 2.056 | Sin referencia localizada | Solo diagnóstico | Sin uso probado | Sin literal ni INF |
| STEREO.VOC | 8000 | 1.383 | 29 (4) rotura STERIO | rotura STERIO | Conectado | INF, 50D4 |
| SWC.VOC | 8000 | 0.643 | 35 (32) cerrar puerta 0 | cerrar puerta 0 | Conectado | INF, 1B84, 1628 |
| SWO.VOC | 8000 | 0.698 | 31 (32) abrir puerta 0 | abrir puerta 0 | Conectado | INF, 1B84, 1628 |
| T800V.VOC | 8000 | 1.637 | 43 (10) alerta Terminator | alerta Terminator | Conectado | INF, DS 2E3B + 2D·n |
| TARGET.VOC | 8000 | 0.288 | 23 (32) nuevo blanco visible | nuevo blanco visible | Conectado | INF, 38A1 |
| TED.VOC | 7042 | 0.874 | NUKTED 1 | NUKTED 1 | Capturado | DS 0966 · D15 |
| TERMFALL.VOC | 8000 | 0.470 | 12 (16) caída Terminator e Infiltrator | caída Terminator e Infiltrator | Conectado | INF, DS 2E3B + 2D·n |
| TERMSHOT.VOC | 8000 | 0.679 | 11 (16) ataque Infiltrator | ataque Infiltrator | Conectado | INF, DS 2E3B + 2D·n |
| TERMX.VOC | 6024 | 0.831 | 13 (16) destrucción Terminator e Infiltrator · DESERT 95 | destrucción Terminator e Infiltrator · DESERT 95 | Capturado | INF, DS 2E3B + 2D·n, DS 0B81 |
| THUNDER.VOC | 7407 | 2.474 | DESERT 53,57,63 | DESERT 53,57,63 | Capturado | DS 0B75 |
| UPC.VOC | 8000 | 3.334 | 37 (32) cerrar puerta 2 | cerrar puerta 2 | Conectado | INF, 1B84, 1628 |
| UPO.VOC | 8000 | 3.749 | 33 (32) abrir puerta 2 | abrir puerta 2 | Conectado | INF, 1B84, 1628 |
| UZI.VOC | 8000 | 0.735 | 1 (32) disparo Uzi | disparo Uzi | Conectado | INF, 5102–513C |
| VIDEOX.VOC | 8000 | 0.585 | 28 (4) rotura VIDEOCM1 | rotura VIDEOCM1 | Parcial¹ | INF, 50D4 |
| VTEC.VOC | 6993 | 0.313 | 7 (32) V-TEC a 150 o 200 · METDEATH 3,7,11 | V-TEC a 150 o 200 · METDEATH 3,7,11 | Capturado | INF, 5102–513C, DS 0A0E · W15 |
| VTECDONE.VOC | 8000 | 3.640 | antes de VTEC | antes de VTEC | Capturado | DS 0ADD · apertura DOS en vtest y PCM en quiet4 |
| VTECLOW.VOC | 6993 | 0.319 | 40 (32) V-TEC a 50 o 100 | V-TEC a 50 o 100 | Conectado | INF, 5102–513C |

Hay **68** VOC con al menos un disparador identificado. El INF final declara los índices 20–22. Los cuatro campos de sonido de Meta-Node son 4, 10, 10 y 47. [Detalles de los nueve nombres sin uso acreditado](dos3.md). Los seis VOC sin referencia carecen tanto de nombre completo en la región de código y datos de la instantánea como de asociación @SOUND.

¹ En las plantas 13–16 aparece S:28 en el objeto pero falta la entrada 28 de la planta. No se inventa una correspondencia. El sonido de los actos de los enemigos depende en cada planta de que exista su referencia. La verificación de presencia de las entradas no demuestra que todos los tipos de puerta o todas las variantes estén colocados en los mapas.

### Reproducción digital

La ruta SBDIG instalada en la copia de prueba reproduce una única muestra. Un sonido nuevo sustituye al anterior. La comprobación de disparo repetido en 5102h preserva el sonido ya activo solo para Uzi, M16, AK47, HK95 y V-TEC. Los disparadores de película no pasan por esa comprobación. En 5388h los ataques y alertas de ciertos enemigos usan la dirección relativa, plegada y reducida antes de sumarle 64. No se identificó atenuación por distancia en la copia al búfer. La macro de compilación STEREO controla si el driver escribe el mezclador de panorama. En SBDIG mono no lo aplica. El port mantiene esa salida. No se ha homologado SBPDIG estéreo.

Se registró el WAV de la ejecución DOS con FM silenciada mediante MIXER FM 0. La correlación de ventanas remuestreadas identifica THUNDER en 23,839, 24,058 y 24,388 s con coeficientes de 0,990 o superiores. Los intervalos de 0,220 y 0,330 s corresponden a cuatro y seis ticks BIOS. La muestra dura 2,474 s y se reinicia antes de terminar. TERMX aparece a 26,145 s con correlación 0,983. SPARK1 tiene un pico más débil a 27,043 s con 0,681 en 17 000 muestras de comparación. SPARK2 se identifica a 80,796 s con 0,895. Los tiempos se miden desde el comienzo del WAV, incluyendo el arranque DOS.

## Música

Comparación de la primera pasada, sin el retorno de bucle. Las columnas dobles están en orden **XMI / XFM**. «Fuente» cuenta eventos Note On del archivo. «SB» cuenta cambios de tecla apagada a encendida que salen realmente del driver. Los tiempos se alinean en el primer ataque de cada grabación. Δ máximo se mide en milisegundos. La percusión corresponde al canal 10. CC7 es el número de cambios de volumen. Bend excluye los eventos de centrado. Los límites de bucle y callbacks se detallan en [ingeniería inversa de audio](../reverse-engineering/audio.md).

| Tema | Fuente | SB | Percusión | CC7 | Bend | Δ máximo | Estado de los registros |
|---|---:|---:|---:|---:|---:|---:|---|
| LOGO | 100 / 102 | 88 / 102 | 0 / 0 | 228 / 279 | 0 / 0 | 2.00 / 3.33 | Coinciden ambos |
| INTRO | 1645 / 1645 | 1645 / 1645 | 458 / 458 | 81 / 81 | 0 / 0 | 7.67 / 7.33 | Coinciden ambos |
| WALK_1 | 252 / 252 | 251 / 252 | 118 / 118 | 219 / 217 | 0 / 0 | 1.67 / 1.67 | Coinciden ambos |
| WALK_2 | 1409 / 1409 | 1407 / 1409 | 530 / 530 | 359 / 353 | 0 / 0 | 4.00 / 3.33 | Coinciden ambos |
| WALK_3 | 1238 / 1238 | 1233 / 1238 | 287 / 287 | 138 / 138 | 0 / 0 | 6.33 / 6.33 | Coinciden ambos |
| WALK_4 | 2352 / 2351 | 1564 / 2351 | 1203 / 1202 | 9 / 9 | 0 / 0 | 7.67 / 8.00 | Coinciden ambos |
| WALK_5 | 2228 / 2223 | 1460 / 2223 | 693 / 693 | 6 / 6 | 20 / 7 | 6.00 / 5.33 | Coinciden ambos |
| WALK_6 | 554 / 554 | 517 / 554 | 431 / 431 | 10 / 8 | 0 / 0 | 2.00 / 2.33 | Coinciden ambos |
| WALK_7 | 890 / 890 | 890 / 890 | 172 / 172 | 5 / 5 | 0 / 0 | 3.67 / 3.67 | Coinciden ambos |
| COMBAT_1 | 455 / 455 | 199 / 455 | 108 / 108 | 5 / 5 | 0 / 0 | 3.33 / 4.33 | Coinciden ambos |
| COMBAT_2 | 484 / 484 | 463 / 484 | 136 / 136 | 4 / 4 | 0 / 0 | 1.67 / 5.33 | Coinciden ambos |
| COMBAT_3 | 420 / 408 | 278 / 408 | 180 / 168 | 6 / 6 | 0 / 0 | 6.00 / 7.00 | Coinciden ambos |
| COMBAT_4 | 381 / 381 | 253 / 381 | 79 / 79 | 6 / 6 | 0 / 0 | 4.33 / 5.33 | Coinciden ambos |
| WIN | 1853 / 1172 | 1611 / 1172 | 447 / 249 | 44 / 43 | 0 / 0 | 11.00 / 8.00 | Coinciden ambos |

### Protocolo y alcance

- Se usaron DOSBox-X 2026.12.01, núcleo normal, 30 000 ciclos fijos, salida de 48 000 Hz y los controladores originales. El archivo de configuración y las capturas se mantuvieron en una copia privada. El original tenía vacíos ambos campos de nombre de driver. En la copia se escribieron los nombres con terminador NUL de SBDIG.ADV y SBFM.ADV en 02h y 10h, y dos ternas de puerto 220h, IRQ 7 y DMA 1 a partir de 24h. Se conservaron los volúmenes iniciales de 89 y 120. Los drivers coinciden byte a byte con los del primer disco del [SDK AIL 2.14](http://www.thegleam.com/ke5fx/misc/AIL2.ZIP).
- Para obtener la referencia de juego se ejecutó `DX-CAPTURE /-V /A /O RAMPAGE.EXE`. El comparador reconstruyó el estado OPL2 a partir de cada cambio de registro DRO v2. Los 102 ataques de LOGO coinciden con la ruta de juego tras aplicar el 89 % de volumen de secuencia. Sin esa corrección diferían los 102 niveles de portadora. Se comparó además la distribución espectral del PCM mono a 48 kHz entre juego DOS y síntesis nativa sin la ganancia del mezclador final. Tras alinear la entrada y remuestrear el PCM nativo, la correlación de magnitudes por ventanas de un segundo, con espectro de Welch de 4 096 muestras, fue de 0,980 a 0,998 en los siete primeros segundos. El RMS de la captura DOS es entre 1,57 y 1,70 veces mayor. No se afirma identidad de muestras ni se iguala automáticamente la ganancia del hardware.
- En TR-002 la captura de 99 s de RAMPAGE.EXE contiene también 1 522 ataques de INTRO. Tras alinear la primera nota de INTRO, coinciden timbres, volúmenes y frecuencias. Los números de voz física diferían en una posición porque DOS conserva el cursor de asignación de LOGO. La diferencia temporal mediana de estos ataques fue de 57 ms y la máxima de 107 ms. Las cifras de la tabla anterior corresponden a XPLAY aislado y no incluyen ese desfase observado con el juego en ejecución.
- TR-003 conserva el cursor de voz tras un LOGO completo. Las [nuevas capturas](dos3.md) cubren 1 645 ataques de INTRO por pasada. La huella que incluye la voz física coincide. Persiste la deriva de tiempo con el juego DOS, de hasta 167,7 ms.
- Para evitar depender del azar en la elección de las cuatro pistas de combate se ejecutó por separado cada archivo real con el programa de referencia XPLAY 1.03 de Miles y SAMPLE.AD del BSA. El comando de ejemplo es `DX-CAPTURE /-V /O XPLAY.EXE WALK_1.XFM SBFM.ADV`. Se dejó avanzar hasta después del primer bucle. Es una comparación del driver a 100 % de volumen, sin acreditar que el juego DOS utilice los XMI con su tarjeta FM. Su rama de hardware AD selecciona XFM.
- Se reconstruyeron los 13 564 ataques XFM y los 11 859 XMI que admite SBFM. En los 25 423 coincidieron la voz física, bloque y frecuencia, registros 20h, 40h, 60h, 80h y E0h de ambos operadores y registro C0h de conexión. El máximo absoluto de desvío de inicio fue 8 ms para XFM y 11 ms para XMI. Las escrituras del mismo tick se escalonan en el hardware. También se compararon los cambios de A0h/B0h en el pasaje de pitch bend de WALK_5. Las dos versiones tienen curvas distintas.
- SBFM reconoce solo canales 2 a 10. En WALK_6.XMI hay además 19 ataques en el canal 2 sin cambio de programa que SBFM omite. La función `referenceMusic` limita la emisión como XPLAY. El diagnóstico normal de XMI conserva todos los canales, incluyendo la línea melódica del canal 1 y el programa GM inicial 0. No constituye una emulación de Roland.
- `tests/audio.cpp` conserva únicamente recuentos, ticks y huellas FNV-1a derivadas de los registros al comienzo de cada nota. No necesita capturas, controladores ni SDK. La prueba ampliada con `TR_AUDIO_FULL=1` sintetiza los 28 temas, comprueba los 26 bucles y las ocho devoluciones CC119 y observa el intercambio real de WALK_1 al siguiente compás. Quedan fuera de esta comparación todas las escrituras de la segunda vuelta, el orden de apagado de notas simultáneas y las particularidades de otros modelos de tarjeta.

## Películas

Las 27 cabeceras son AF12h, 320 × 200 a 8 bits. En todos los casos se decodificó cada fotograma y el anillo restauró la imagen y la paleta iniciales. «Pal.» cuenta chunks COLOR_256 de los fotogramas visibles, sin el de anillo. La última columna identifica el nombre de archivo en DS y el grado de comprobación. El intervalo de la cabecera se usa en `--play-flc`. En el montaje se aplica la división entera entre 55 con mínimo 1, en ticks de 54,925 ms. El primer fotograma se presenta inmediatamente y el último se conserva al menos un retrazo antes del corte. Los recuentos de fundido incluyen únicamente el posterior al clip.

| FLC | Cuadros | Pal. | ms | Ticks | Montaje y orden | Sonido y cuadro | Fundido | Evidencia |
|---|---:|---:|---:|---:|---|---|---|---|
| AWAY.FLC | 37 | 2 | 57 | — | Galería y diagnóstico | — | — | Sin literal |
| BOMB.FLC | 19 | 1 | 71 | — | Galería y diagnóstico | — | — | Sin literal |
| CHEYENNE.FLC | 83 | 1 | 128 | 2 | Introducción 3 | — | — | DS 0B5E · VGA |
| CTEST.FLC | 11 | 1 | 71 | 1 | Victoria 5 | DRVFAST 0 | — | DS 09D8 · VGA, RAM, PCM |
| CYBOR.FLC | 20 | 1 | 171 | 3 | Victoria 7 | EXPLODE5 3 | — | DS 09ED · VGA, RAM, PCM |
| DESERT.FLC | 111 | 1 | 100 | 1 | Introducción 1 | THUNDER 53,57,63, TERMX 95 | — | DS 0B4A · VGA |
| ENDFLC.FLC | 31 | 1 | 171 | 3 | Victoria 8 | FIRESOFT 0 | — | DS 09F7 · VGA, RAM, PCM |
| GETCAR.FLC | 44 | 3 | 185 | 3 | Victoria 4 | LIGHTS 12, START 23, DRIVE 26 | — | DS 09CD · VGA, RAM, PCM |
| HAND.FLC | 62 | 1 | 100 | 1 | Introducción 2 | SPARK1 1 | 5 pasos | DS 0B55 · VGA |
| HANDWIN.FLC | 26 | 1 | 171 | 3 | Victoria 9 | FIRELOUD 0 | 5 pasos | DS 0A02 · VGA, RAM, PCM |
| LOGO1.FLC | 37 | 2 | 71 | 1 | Inicio 1 | — | — | DS 0998 · VGA |
| LOGO2.FLC | 9 | 1 | 71 | 1 | Inicio 2 | — | 5 pasos | DS 09A2 · VGA |
| METDEATH.FLC | 75 | 1 | 171 | 3 | Victoria 1 | SPARK1 0, VTEC 3,7,11, EXP1 5,16, SEEKERX 9,21, EXPLODE5 14,54,68, SPARK2 28, EXPLODE3 33, EXPLODE1 46, EXPLODE6 58 | — | DS 09AC · VGA, RAM, PCM |
| MORPH.FLC | 102 | 1 | 114 | 2 | Introducción 4 | SPARK2 23 | 5 pasos | DS 0B6B · VGA |
| NUKE1.FLC | 49 | 1 | 28 | 1 | Muerte 2 | EXP1 1, FLASHOLD 33 | — | DS 08EA · VGA, RAM, PCM |
| NUKE2.FLC | 25 | 1 | 28 | 1 | Muerte 3 | EXP1 1 | — | DS 08F4 · VGA, RAM, PCM |
| NUKT800.FLC | 83 | 1 | 128 | 2 | Muerte 5 | LASER2 1,10, LASER1 8,15,25, BEEP 42,46,50,54,58, BEEP2 62,64,66 | 5 pasos | DS 0909 · VGA, RAM, PCM |
| NUKTED.FLC | 29 | 1 | 128 | 2 | Muerte 4 | TED 1, FLAME1 6, FLASHOLD 8 | 5 pasos | DS 08FE · VGA, RAM, PCM |
| PAN_DOWN.FLC | 113 | 1 | 114 | — | Galería y diagnóstico | — | — | Sin literal |
| PCDEATH.FLC | 14 | 1 | 142 | 2 | Muerte 1 | AK47 1,7,10, CSM2T800 3 | 5 pasos | DS 08DE · VGA, RAM, PCM |
| RENTRY.FLC | 62 | 1 | 71 | — | Galería y diagnóstico | — | — | Sin literal |
| RUNELEV.FLC | 20 | 1 | 142 | 2 | Victoria 2 | SEEKERX 1 | — | DS 09B9 · VGA, RAM, PCM |
| SEQ.FLC | 8 | 1 | 185 | 3 | Victoria 3 | HELMET1 0, HELMET2 6 | — | DS 09C5 · VGA, RAM, PCM |
| SKYNET.FLC | 182 | 1 | 71 | — | Galería y diagnóstico | — | — | Sin literal |
| TIMEDIS.FLC | 24 | 1 | 100 | — | Galería y diagnóstico | — | — | Sin literal |
| TUNNEL.FLC | 41 | 3 | 142 | 2 | Victoria 6 | DRVFAST 0, EXPLODE3 28 | — | DS 09E2 · VGA, RAM, PCM |
| VTEC.FLC | 38 | 1 | 71 | 1 | Ensamblaje 1 | VTECDONE previo | 5 pasos | DS 0AD4 · RAM, VGA y PCM en quiet4 |

El orden de la tabla cuenta solo FLC dentro de cada grupo. Para el montaje con intertítulos, esperas, tablas de sonido y saltos véase [secuencias](../reverse-engineering/sequences.md). RUNELEV contiene una segunda entrada EXP1 para el mismo cuadro 1. El código solo consume la primera y se respeta esa restricción. Las [trazas de RAM y audio de TR-003](dos3.md) confirman que suena SEEKERX y se omite EXP1.

### Seis archivos sin llamada conocida

Se buscaron nombres completos sin distinción de mayúsculas en la región de código y datos desempaquetada, los recursos de GLOBAL.BSA y el texto de los 32 INF. Se contrastaron además los fotogramas no uniformes de las 27 secuencias, muestreados cada dos píxeles por eje. Únicamente LOGO1 y LOGO2 comparten una muestra idéntica entre películas distintas. AWAY, BOMB, PAN_DOWN, RENTRY, SKYNET y TIMEDIS no tienen literal de archivo ni coincidencia de ese tipo. La cadena aislada «skynet» en DS:05C4 pertenece a una tabla de palabras, sin extensión FLC. Esta evidencia no descarta versiones alternativas, recortes ni referencias construidas en ejecución. Tampoco aparecen en las aperturas de archivo de las pruebas de DOS de TR-003. Se mantienen disponibles fuera de la campaña.
