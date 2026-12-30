# Secuencias DOS y eventos por fotograma

## Alcance de la evidencia

Inspección estática de la instantánea local `research/run1/GAME.RAW` tomada en DOSBox-X con la copia de trabajo. Los desplazamientos de este documento parten de la dirección física 08000h. La captura incluye memoria entre los segmentos 0800h y 9FFFh. En esta ejecución `08E7:0000` corresponde a 0E70h del archivo y `1ED7:0000` a 16D70h. Los valores con prefijo DS son desplazamientos en ese último segmento. El fichero de memoria es privado. Las tablas y el flujo de control establecen las llamadas posibles, sin acreditar una partida DOS completa.

## Orden recuperado

Cada espera de la tabla cuenta unidades de 18 incrementos de DS:0151. La rutina 4A05h interrumpe la espera ante entrada. El contador avanza en el manejador del temporizador en 1000h. Con el reloj BIOS nominal una unidad dura aproximadamente 0,989 segundos. El valor entre paréntesis se aplica **después** del archivo.

| Evento | Rutina | Secuencia en orden |
|---|---|---|
| Inicio | 4836h → 24AFh | LOGO, LOGO1.FLC (2), LOGO2.FLC (3) |
| Introducción | 486Ah → 2268h | INTRO, INTXT01.IMG (6), INTXT02.IMG (3), DESERT.FLC, HAND.FLC, INTXT06.IMG (12), INTXT07.IMG (12), INTXT08.IMG (12), CHEYENNE.FLC, MORPH.FLC |
| Nueva partida | 58D2h → 2318h | INTXT03.IMG (11), INTXT04.IMG (11), INTXT05.IMG (5) |
| Completar el V-TEC | 1F74h → 244Ah | VTECDONE.VOC y VTEC.FLC |
| Muerte | 1226h → 235Ch | INTRO, PCDEATH.FLC, DEATHTX1.IMG (2), NUKE1.FLC, NUKE2.FLC, NUKTED.FLC, DEATHTX2.IMG (2), NUKT800.FLC (12) |
| Victoria | 1252h → 23DEh | WIN, METDEATH.FLC, RUNELEV.FLC, SEQ.FLC, GETCAR.FLC, CTEST.FLC, TUNNEL.FLC, CYBOR.FLC, ENDFLC.FLC (8), HANDWIN.FLC |
| Regreso del menú al cierre | 48B9h..48CBh | CREDIT.IMG (5) |

LOGO, INTRO y WIN representan nombres de secuencia musical. La variante se selecciona mediante el bit 0100h de DS:26E3. Los FLC de la victoria se encadenan sin consultar el acarreo tras cada reproducción. Varias llamadas de muerte e introducción sí comprueban esa condición y saltan al final en caso de interrupción.

La máscara DS:0F98 se actualiza con OR y se compara con 3FFFh en 1F5Eh..1F68h. Tras el evento VTEC se activa el bit 80h del inventario y se selecciona el arma. En 1211h la rama de muerte lee DS:0F7A con comparación con signo. En 276Bh..2778h la familia de actor de índice 6 establece DS:0DFC a 7. El bucle 13DDh..13F0h decrementa ese contador y marca el final al llegar a cero. La rama de victoria comprueba el cero en 123Dh. El número de vueltas de ese bucle no fija por sí solo el tiempo de simulación nativo.

Se han localizado referencias directas a 21 de los 27 FLC de la instalación. Quedan sin llamada directa identificada AWAY, BOMB, PAN_DOWN, RENTRY, SKYNET y TIMEDIS. Su presencia en disco permite el diagnóstico individual. Se desconoce si otra edición o ruta indirecta los utiliza.

## Cadencia y sonidos

El lector de 6DACh inicializa a cero el índice de fotograma en 6DEDh, lee el recuento en 6E34h y el tiempo a partir de la posición 10h de la cabecera FLC en 6E5Bh. El bucle 72BAh..7405h toma como intervalo la división entera de los milisegundos entre 55, con mínimo de un tick. El primer fotograma se presenta sin esperar ese intervalo. Los siguientes esperan hasta alcanzar el umbral en 7377h. Por ejemplo, 28, 71 y 100 ms resultan en un tick, 114, 128 y 142 ms en dos, 171 y 185 ms en tres. Los tiempos de disco, el fundido y la sincronización de pantalla pueden añadir latencia.

La rutina 21E4h publica AX como desplazamiento de la tabla en DS:0BA2. La llamada de 7322h entrega el contador **antes** de incrementarlo en 6F0Bh. En 221Ah..2238h se compara exactamente el índice con el primer entero de 16 bits, se reproduce el segundo entero como índice en la lista de sonidos y se avanza cuatro bytes en caso de coincidencia. Las listas de nombres NUL contiguos comienzan en DS:092F, DS:0A0E y DS:0B75 para muerte, victoria e introducción. Se instalan en 5497h y reciben la correspondencia identidad en 225Bh. Los pares están en orden little-endian. La siguiente transcripción agrupa por sonido y usa índices de base cero.

| FLC | Tabla DS | Fotogramas y archivos VOC |
|---|---|---|
| DESERT | 0CAA | 53, 57, 63 THUNDER · 95 TERMX |
| HAND | 0CBE | 1 SPARK1 |
| MORPH | 0CC6 | 23 SPARK2 |
| PCDEATH | 0BA6 | 1, 7, 10 AK47 · 3 CSM2T800 |
| NUKE1 | 0BBA | 1 EXP1 · 33 FLASHOLD |
| NUKE2 | 0BC6 | 1 EXP1 |
| NUKTED | 0BCE | 1 TED · 6 FLAME1 · 8 FLASHOLD |
| NUKT800 | 0BDE | 1, 10 LASER2 · 8, 15, 25 LASER1 · 42, 46, 50, 54, 58 BEEP · 62, 64, 66 BEEP2 |
| METDEATH | 0C16 | 0 SPARK1 · 3, 7, 11 VTEC · 5, 16 EXP1 · 9, 21 SEEKERX · 14, 54, 68 EXPLODE5 · 28 SPARK2 · 33 EXPLODE3 · 46 EXPLODE1 · 58 EXPLODE6 |
| RUNELEV | 0C56 | 1 SEEKERX · 1 EXP1 |
| SEQ | 0C62 | 0 HELMET1 · 6 HELMET2 |
| GETCAR | 0C6E | 12 LIGHTS · 23 START · 26 DRIVE |
| CTEST | 0C7E | 0 DRVFAST |
| TUNNEL | 0C86 | 0 DRVFAST · 28 EXPLODE3 |
| CYBOR | 0C92 | 3 EXPLODE5 |
| ENDFLC | 0C9A | 0 FIRESOFT |
| HANDWIN | 0CA2 | 0 FIRELOUD |

RUNELEV repite el índice 1. La única comparación por fotograma sugiere que el segundo evento queda sin ejecutar en DOS. Falta confirmarlo mediante una traza de audio. CHEYENNE y los dos logotipos reciben AX a cero. VTEC usa una llamada de audio explícita previa, independiente de esta tabla. Tras el fundido, 2499h invoca AIL_stop_digital_playback. El port detiene VTECDONE también al interrumpir este clip, que dura menos que la muestra de 3,640 s.

## Verificación TR-002

Se capturaron 99 s del ejecutable DOS en una copia de la instalación con SBFM y SBDIG. DOSBox-X grabó una secuencia ZMBV de 640 × 400 a 70,086 Hz. El registro queda en el área privada de investigación. Las posiciones se miden desde el primer fotograma de LOGO1 y pueden variar con el acceso a disco y las esperas de retrazo.

### Paleta, fotogramas y temporización

La comparación se realizó muestreando 160 × 100 posiciones RGB por cuadro, con paso de dos píxeles en origen y cuatro en la captura DOS duplicada. Para cada fotograma se examinó una ventana de ±7 retrazos en torno a la posición prevista desde el inicio de su clip. La paleta directa de ocho bits no coincidía con el DAC de DOS. La conversión de COLOR_256 toma los seis bits superiores y expande con réplica de bits mediante la interfaz de paleta de Vortex. Tras esta corrección se encontró una coincidencia RGB exacta de la muestra para cada uno de los 404 cuadros de las seis películas iniciales. La prueba permite cuadros idénticos repetidos. No constituye una comparación íntegra de los píxeles a resolución completa ni de cada retrazo de salida.

| Película | Cuadros con muestra coincidente | Inicio DOS aproximado, en retrazos del AVI |
|---|---:|---:|
| LOGO1 | 37/37 | 48 |
| LOGO2 | 9/9 | 324 |
| DESERT | 111/111 | 1 470 |
| HAND | 62/62 | 1 892 |
| CHEYENNE | 83/83 | 4 863 |
| MORPH | 102/102 | 5 492 |

La función 2239h limpia la paleta de destino e invoca 6BAEh con cinco pasos. 6537h aplica doce pasos para la entrada de intertítulos. 6BC0h acumula incrementos con signo en punto fijo 8.8 y escribe el valor final directamente. A8B4h espera la señal de retrazo vertical al principio de la tabla y en dos puntos intermedios. El resultado se aproxima por tres retrazos por paso. Se emplean las operaciones de paleta e imagen indexada de Vortex. Las escrituras parciales que se ven durante un barrido VGA se presentan como una paleta completa por paso.

La llamada de 484Dh entra en 12C1Dh, reduce el volumen en 2 000 ms y solicita 120 retrazos a través de 78F2h y 793Ch. La reproducción nativa inicia una reducción de ganancia sobre el PCM de LOGO y conserva la espera antes de la entrada de INTRO. No reproduce exactamente la rampa por controlador de AIL. Al salir de INTXT06 e INTXT07 se llama dos veces al fundido de cinco pasos. Los retardos adicionales de pantalla negra tras LOGO2, INTXT01, INTXT06 e INTXT07 son calibraciones de 8, 3, 5 y 5 retrazos respectivamente, inferidas de la captura. No son constantes halladas en el ejecutable.

En la ejecución nativa de prueba, a 70,086 Hz y con el renderer de software SDL, los 15 cambios medidos entre negro e imagen difirieron como máximo tres retrazos respecto a esta toma de DOS. DESERT entró a los 20,289 s frente a 20,289 s en DOS. CHEYENNE entró a los 68,659 s frente a 68,701 s. El fundido final alcanzó el negro a los 88,962 s frente a 88,976 s. Es la misma toma empleada para ajustar las esperas.

### Interrupción y montaje

Una entrada durante los logotipos salta al grupo de introducción. En el resto de la introducción, muerte o presentación de misión vuelve al llamador. En la victoria se salta un clip por acción, siguiendo la sucesión sin comprobación de acarreo en 23DEh. Esta es una aproximación a la distinción de DOS entre interrumpir una espera y salir del bucle de un FLC. El segundo evento de RUNELEV se omite por la comparación única en 221Ah.

El ensayo nativo continuo produjo 89,019 s de inicio e introducción, 29,692 s de presentación de misión, 2,269 s de ensamblaje, 35,713 s de muerte, 47,913 s de victoria y 5,593 s de créditos. Se ejercitó también el número de saltos hasta salir de cada grupo. Estas duraciones no se han medido en DOS para los grupos posteriores a la introducción. La [matriz individual](../fidelity/audio.md) recoge los 27 archivos y la búsqueda de referencias a los seis no integrados.

## Verificación posterior en TR-003

Se conservan arriba las observaciones históricas. Los [contrastes con VGA, RAM y PCM](../fidelity/dos3.md) y el [inventario de clips](../fidelity/films3.md) actualizan la atribución y el tiempo de montaje. En particular, el segundo evento de RUNELEV que comparte cuadro con SEEKERX no se oyó en W15. Se respeta el primer disparo únicamente. La película corresponde a la huida posterior a METDEATH. El traslado ordinario de planta presenta la puntuación.
