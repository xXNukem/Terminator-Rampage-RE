# Música y efectos

## Recursos y dependencias

Los lectores de `src/audio/resources.cpp` y el secuenciador de `src/audio/score.cpp` interpretan los datos de `GLOBAL.BSA`. La secuenciación convierte una vez las partituras en escrituras de registros. `vortex::audio::FmSynth` genera FM mono de YM3812 a 49 716 Hz y ejecuta el reloj XMIDI fraccionario. `vortex::audio::OutputStream` administra el dispositivo y la exclusión durante los cambios de pista. Los efectos se agrupan por frecuencia de origen para el mezclador de Vortex. La llamada pública `Mixer::replace` deja un único canal lógico de efectos incluso con el dispositivo en pausa. Cada frecuencia de origen tiene su propio `OutputStream` y la selección silencia la anterior antes de arrancar la siguiente. Las muestras y partituras se decodifican antes de reproducir. El callback de música recibe comandos ya preparados y no lee archivos ni asigna memoria. Al entrar en combate se conserva la posición y el estado FM de WALK. El retorno a la misma pista reanuda ese estado.

El motor requiere `VORTEX_ENABLE_FM=ON` y SDL3. La dependencia transitiva [ymfm](https://github.com/aaronsgiles/ymfm/tree/7c14828549bcfc0fde5347aa32518eb25386d68b) está fijada por el motor. Su licencia BSD de tres cláusulas consta en `VortexEngine/licenses/ymfm.txt` y debe acompañar a una eventual distribución binaria. No hacen falta dispositivo MIDI, banco descargado ni ejecución de los controladores DOS.

Se contrastó la distribución local con el [paquete AIL 2 publicado por John Miles](http://www.thegleam.com/ke5fx/misc/AIL2.ZIP), autorizado para uso libre en el READ.ME del 26 de mayo de 2000. El driver `SBFM.ADV` coincide byte por byte con el del primer disco de AIL 2.14. Los procedimientos de `YAMAHA.INC` y `XMIDI.ASM` del tercer disco sirven de referencia técnica para esta implementación C++ independiente. No se incorpora código del SDK ni de ScummVM.

| Recurso | Evidencia y uso |
|---|---|
| SAMPLE.AD | 233 timbres de 14 bytes. 128 del banco 0, 52 del banco 1, 53 de percusión del 127. Resuelve todos los TIMB y se utiliza para la síntesis. |
| SAMPLE.OPL | 162 timbres de dos operadores, 128 melódicos y 34 de percusión. Coincide con SAMPLE.AD del primer disco del SDK. Se valida. Faltan, entre otros, los timbres de percusión 52 y 59 referenciados por algunas secuencias. |
| SAMPLE.BNK y SAMPLE.CAT | Banco Ad Lib con cabecera ADLIB- y receta de asignación de instrumentos para GLIB. El catálogo apunta a producir SAMPLE.AD. La disposición de timbres de la receta es compatible con el banco de ejemplo de 162 entradas. No se reconstruye el banco durante el juego. |
| SAMPLE.MT | 256 timbres de 248 bytes en los bancos 55, 60 y 100. Ruta de timbres Roland MT-32 sin sintetizador implementado. |
| GM1.BNK, GM2.BNK, MT1.BNK, MT2.BNK | Bancos externos para la tarjeta ARIA. ARIAXMID.ADV menciona los dos primeros. La [lista de soporte ARIA, apéndice A](https://groups.google.com/g/comp.sys.ibm.pc.soundcard.tech/c/8sGpPuTix8M) asigna los pares a General MIDI y MT-32, en variantes para ROM de 0,5 y 1 MB. No intervienen en el backend OPL2. |

Los dos bancos FM se indexan por programa y banco seguidos de un desplazamiento absoluto little-endian de 32 bits. FFFFh termina el índice. Cada registro guarda longitud, nota o transposición, cinco parámetros de modulador, conexión/realimentación y cinco parámetros de portadora. La percusión del canal 10 utiliza el banco 127 y la nota fija del timbre. Véase la [especificación de bancos Miles](https://moddingwiki.shikadi.net/wiki/Global_Timbre_Library).

## XMIDI

Los 28 archivos comparten un XDIR de una secuencia y un CAT XMID con FORM XMID, TIMB y EVNT. Los tamaños IFF son big-endian y los recuentos en INFO y TIMB little-endian. Los retardos se suman en unidades de 1/120 s y las notas incluyen una duración de longitud variable. Los cambios de tempo afectan al cómputo de compases del driver. El espaciado de los eventos ya está cuantizado. Se verifican tamaños, límites, referencias, final de pista y ráfagas máximas. La [documentación XMI](https://moddingwiki.shikadi.net/wiki/XMI_Format) y las rutinas de AIL `XMIDI_control` y `XMIDI_note` fundamentan esta interpretación.

Los eventos reales incluyen cambio de programa, nota, controladores, pitch bend y metaeventos. CC116 de valor cero abre un bucle infinito. CC117 de valor 127 vuelve al punto posterior a CC116. CC119 solicita la devolución de llamada de combate. Las dos extensiones difieren en notas y controladores. Se elige XFM por omisión y se admite XMI explícito con el mismo sintetizador FM. Los campos siguientes son resultados del análisis de las secuencias completas. Cada par se da en orden **XMI / XFM**.

| Tema | Notas | Instante de fin en ticks | Bucle desde–hasta | CC119 |
|---|---:|---:|---|---:|
| LOGO | 100 / 102 | 959 / 1084 | — | — |
| INTRO | 1645 / 1645 | 11451 / 11451 | 14–11451 | — |
| WALK_1 | 252 / 252 | 14214 / 14174 | 14–14174 | — |
| WALK_2 | 1409 / 1409 | 14414 / 14414 | 14–14414 | — |
| WALK_3 | 1238 / 1238 | 14414 / 14414 | 14–14414 | — |
| WALK_4 | 2352 / 2351 | 13925 / 13925 | 14–13925 | — |
| WALK_5 | 2228 / 2223 | 16814 / 16814 | 14–16814 | — |
| WALK_6 | 554 / 554 | 14414 / 14414 | 14–14414 | — |
| WALK_7 | 890 / 890 | 7135 / 7135 | 14–7135 | — |
| COMBAT_1 | 455 / 455 | 3494 / 3494 | 14–3494 | 3277 |
| COMBAT_2 | 484 / 484 | 3494 / 3494 | 14–3494 | 3277 |
| COMBAT_3 | 420 / 408 | 3654 / 3654 | 14–3654 | 3427 |
| COMBAT_4 | 381 / 381 | 3494 / 3494 | 14–3494 | 3277 |
| WIN | 1853 / 1172 | 10630 / 10630 | 3783–10148 | — |

## Selección dinámica en DOS

Las direcciones corresponden a la [captura de memoria](sequences.md).

- En 2089h se lee DS:791C, planta con base cero. DS:02A1 contiene la serie 1 a 6 repetida cinco veces, seguida de 1 y 7. El dígito se escribe en DS:0306. El bit 0100h de DS:26E3 decide entre XMI y XFM.
- En 20B5h se cargan COMBAT_4 a COMBAT_1 después de WALK. La búsqueda de hueco de 12C9Bh ocupa el primer índice libre a partir de cero. Las posiciones 1 a 4 corresponden así a los temas 4 a 1.
- En 28C8h..2943h hay comprobaciones de distancia, trazado, banderas del actor y tema actual. Con DS:36D0 a cero se pide el índice `1 + aleatorio % 4` mediante 7C56h. El cambio pasa por la cola de 12EDFh y la consulta de posición de 12F3Fh.
- DS:0DD6 se inicializa a uno en 25D2h y se pone a cero en 291Eh al detectar un actor elegible. El callback registrado en 129EBh ejecuta 12FC9h. Si DS:0DD6 sigue a uno y el identificador de secuencia recibido es distinto de cero, pide volver a WALK. El driver pasa primero dicho identificador y después el valor de CC119. La rama 12E77h reanuda la secuencia cero.
- [Secuencias](sequences.md) detalla música, sonidos y disparadores de las películas.

La llamada lejana a 18C6:0E00 codifica el servicio B4h, AIL_BAR_CNT, en el driver. El código de 12F3Fh compara el número de compás guardado en DS:36CC con el actual. Cambia en cuanto los números difieren o se detiene la música. La devolución 12FC9h también llama a 12EDFh, por lo que recibir CC119 solo encola la vuelta a la música de exploración.

La ruta nativa interpreta los metaeventos 58h de compás y 51h de tempo. Usa unidades de 1/16 de microsegundo y el incremento por negra de 133 333 de AIL. Cada firma reinicia la fase. Una petición durante WALK o de regreso a WALK espera ese límite y se sondea en bloques de hasta 64 muestras FM. La voz suspendida se conserva en memoria. Se cambia al instante si la aplicación está en pausa. Se ha comprobado el cálculo y la conmutación nativa, con verificación dinámica aún pendiente de las decisiones concretas de combate en DOS.

### Timbre y presión de voces

La frecuencia FM se calcula por semitonos divididos en 16 partes. La constante 689,765 reproduce los 192 valores de frecuencia del cuadro de AIL al redondear a la unidad más próxima y cambiar de bloque al alcanzar 1024. El driver Yamaha de dos operadores dispone de nueve canales físicos y 16 registros de nota virtual. Con los timbres BNK de la distribución, una voz desalojada deja libre su registro de inmediato. Se necesitan como máximo los nueve registros activos más uno entrante. El traductor asigna el primer índice virtual disponible y busca una voz física libre en orden circular. Si no queda ninguna, desplaza la de mayor índice virtual entre los canales MIDI más representados. Note Off libera todas las voces de una misma tecla y canal, con tiempos de finalización conservados incluso para voces ya robadas.

La escala de volumen de la partitura se calcula antes de modular la velocidad de cada nota. El campo 1Eh de DEFAULT.CFG contiene 89. Las llamadas a 12E25h y 12EB0h pasan DS:2701 a AIL. Este porcentaje se usa como referencia fija de timbre para la reproducción normal. El ajuste moderno de volumen opera después, con ganancia lineal independiente. La ruta diagnóstica `referenceMusic` usa 100 % y el filtro de canales del driver de Miles para las pruebas de registro. No altera la selección de pistas de la partida.

## VOC

Los 77 recursos tienen cabecera Creative Voice File de 26 bytes, versión 010Ah, un bloque 1 de PCM mono unsigned de 8 bits con códec cero y terminador 0. No hay bloques de silencio, continuación, compresión, repetición ni extensión. El lector rechaza bloques distintos y longitudes incoherentes. La conversión a float usa `(muestra - 128) / 128`. La [especificación VOC de Kaitai](https://formats.kaitai.io/creative_voice_file/) documenta la constante de tiempo. El dispositivo usa la frecuencia entera más próxima a `1000000 / (256 - constante)`.

| Constante hex | Hz | Archivos |
|---|---:|---:|
| 83 | 8000 | 48 |
| 9C | 10000 | 12 |
| 79 | 7407 | 7 |
| 5A | 6024 | 5 |
| 71 | 6993 | 4 |
| 72 | 7042 | 1 |

La distribución contiene 969 538 muestras, unos 117,345 s sin solapamiento. El mapeo de señales depende de INF y de las tablas de las películas.

### Reglas de efectos recuperadas

53CFh busca el índice de pista a través de DS:8679, ignora el valor FFh y las entradas no instaladas, copia el bloque al búfer común y programa el mismo identificador de controlador DS:36CA. El canal no tiene cola ni clases de prioridad numérica. El último sonido admitido sustituye al anterior. 5461h consulta el estado de reproducción y devuelve el índice activo o FFFFh. En 5102h se evita reiniciar cinco clases de disparo mediante la máscara 1 del byte 52h de cada registro de arma. La excepción solo se aplica al jugador. La reproducción de películas llama directamente a 53CFh.

53CFh carga el panorama central 64 y 5388h permite un ángulo relativo para algunos eventos de los actores. El algoritmo de 539Ah–53CDh pliega la diferencia angular antes de dividir con signo por ocho y sumarle 64. No se encontró una caída de volumen con distancia en esa rutina. SBDIG.ADV coincide con el controlador mono del SDK. En DMASOUND.ASM el cálculo del mezclador estéreo dentro de set_volume se condiciona a STEREO. No se añade panorama espacial a la referencia mono.

## Comprobaciones y límites

`validateAudio` comprueba la variedad de muestras en cada efecto y sintetiza los dos primeros segundos de las 28 pistas después de analizarlas completas. `tests/audio.cpp` verifica las huellas de los ataques de nota de las 28 capturas SBFM, el reemplazo secuencial de los 77 efectos y las excepciones de disparo. Comprueba también energía de señal, repetibilidad, bucle y devolución CC119 de COMBAT_1, sustitución y pausa con el dispositivo SDL. Con `TR_AUDIO_FULL=1` sintetiza cada secuencia más allá de su primer fin o retorno y contrasta el reloj, los callbacks y el cambio al compás siguiente.

La [matriz de fidelidad](../fidelity/audio.md) detalla las capturas del ejecutable y del controlador DOS, las 77 asignaciones, los 14 pares de secuencias musicales y los 27 FLC. Las pruebas nativas se ejecutaron con ASan y UBSan en el consumidor, salida SDL dummy y 26 retornos de bucle, dos finales LOGO y ocho callbacks. La ruta mono omite panorama, coro y reverberación. La separación de escrituras de 30 µs es aproximada. No se ha certificado la escucha en altavoces ni se ha probado hardware ARIA, OPL3 o Roland.
