# TR-004 · Audio del ejecutable comercial

Se usaron copias separadas de la instalación, DOSBox-X con núcleo normal, SBFM y SBDIG mono según la [configuración de referencia](audio.md). La referencia principal son 30 000 ciclos fijos. Los desplazamientos de código corresponden a la [imagen DOS](../reverse-engineering/sequences.md), los de los controladores se miden desde el principio de cada archivo. Las capturas, memoria, nombres de usuario y datos de juego quedan fuera de la entrega.

## P1-17 · RESOLVED AND VERIFIED para la deriva de INTRO

La [medición anterior](dos3.md) llegaba a 167,7 ms respecto a una partitura ideal de 120 Hz. El desfase acumulado sigue la carga de las escrituras FM. El principio de la secuencia tenía además un retraso independiente por el orden de arranque respecto a las cartelas.

### De los registros al reloj

1. El código de AIL instala el vector 70h en 11137h. La rutina de 111F2h reconoce el RTC, incrementa un contador y suma el periodo a los acumuladores desde CS:0096. Resta el umbral desde CS:00DA y llama al servicio de secuencia en 1127Ch. Envía fin de interrupción a ambos PIC **después** del servicio, en 11298h y 1129Ah.
2. Una [sonda](../../tools/tr004/audio/rtc.s) de laboratorio encadenó ese vector en la copia y leyó el contador PIT 0 antes y después de atenderlo. En modo 3 se cuentan dos unidades por ciclo de 1 193 182 Hz. El RTC físico de la emulación avanza a 256 Hz. En la tabla de AIL se observaron 3 906 y 8 333 µs enteros. Las 708 filas guardadas a 30 000 ciclos cumplen la misma fase con resto 7 812 al restar 3 906 por IRQ módulo 8 333. El reloj resultante sin pérdidas es de 119,997120 intervalos XMIDI por segundo.
3. En SBFM.ADV, 117Ah y 1186h, cada escritura espera 6 y 42 lecturas de puerto. En 139 servicios de INTRO con al menos 78 escrituras el coste efectivo por registro va de 77,353 a 78,181 µs, con mediana 77,685. Se toman 77 µs enteros truncando esa medida, que incluye la administración del servicio. Es una calibración para esta CPU emulada. El primer bloque que supera dos periodos RTC ocurre en el tick 1019, 8,375 s nominales después del primer ataque. Son 104 escrituras en 8 064 µs. Los ticks 1040 y 1082 alcanzan 8 171 y 8 169 µs. En cambio, el 1124 tarda 7 047 µs con 91 escrituras.
4. Mientras se ocupa el controlador solo queda pendiente otra solicitud. Los 41 servicios de más de 7 812,5 µs coinciden con los 41 previstos por la carga de registros. En **41/41**, dos entregas sucesivas tras la ráfaga abarcan tres periodos RTC. Se pierden 160,156 ms en total. El resto de la diferencia incluye la fase, la razón entera y el orden de los operadores dentro del acorde. La segunda nota ya difiere del reloj nominal por cuantización. La pérdida del primer pulso se hace visible en los eventos posteriores al tick 1019.

En `Playback` el reloj de Vortex avanza a 256 Hz. Cada interrupción entregada acumula 3 906 sobre 8 333 mediante `vortex::advanceFraction`. Un bloque descarta, como mínimo, cero solicitudes y, en general, tantas como periodos RTC completos ocupe menos una. La primera pendiente nunca activa sola otro tick XMIDI porque el resto tras el disparo es menor que 3 906 y 7 812 aún no llega a 8 333. `FmSynth` espacia los registros y conserva la fracción de muestra. Se mantienen los ticks de nota, cambios de tempo y compás, bucles y voces. El tempo modifica la cuenta de compases de AIL. No se aplica una curva de compensación a la música.

### Entrada de INTRO y relación con FLC

En 484Dh se inicia el fundido de LOGO. 12C1Dh programa una rampa de 2 000 ms y espera 120 retrazos. 4872h solicita INTRO **antes** de 2268h, que prepara los VOC y llama a 2239h para otros cinco pasos de paleta. En TR-003 la música esperaba también esos 15 retrazos y los 8 de pantalla negra calibrados para INTXT01. `Movie::advance` ya la solicita al terminar la espera de 120. La cartela conserva su tiempo y la interrupción manual de los logos sigue iniciando INTRO. La galería suspende y recupera la posición FM del menú al entrar y salir de un pase.

Con 60 presentaciones por segundo se verifica la petición en el paso 559, con LOGO2 en pantalla, y la entrada de INTXT01 en el 579 sin reiniciar la pista. Los primeros ataques de LOGO e INTRO se observan respectivamente en las muestras 21 y 5 819 del sintetizador anterior, y 54 y 5 873 del actual. Al sumar esas diferencias al tiempo de petición, la separación prevista entre ataques baja de **9 766,622 a 9 433,711 ms**. DOS mide 9 449 ms a 30 000 ciclos. La diferencia inicial DOS menos port pasa de −317,622 a +15,289 ms. Las otras capturas DOS miden 9 413, 9 406 y 9 422 ms a 18 000, 45 000 y 60 000 ciclos. Esta comparación del arranque supone una entrega sin latencia del dispositivo. No es una medición acústica.

### Desviaciones de la primera pasada

Se compararon flancos ascendentes de tecla en B0h–B8h del DRO v2 con las escrituras efectivas al YM3812 en el fotograma PCM de origen a 49 716 Hz. El observador se compiló solo para el laboratorio, con una copia temporal instrumentada de la unidad FM de Vortex, sin editar el motor. Se exigió igualdad por ataque de voz física, frecuencia, bloque, diez registros de operador y conexión. Se mantuvo el 89 % de volumen de secuencia y el cursor del LOGO completo. La columna nominal permite repetir la medida publicada de TR-003. TR-003 PCM incluye su separación real de registros de 30 µs.

El tiempo relativo comienza en el primer ataque de cada secuencia. Por tanto Δ inicial es cero en la tabla. Δ es DOS menos port en ms, el máximo y el P95 son absolutos, MAE es la media de magnitudes y P95 usa rango superior. La deriva es la pendiente de mínimos cuadrados sobre el tiempo DOS en ms por minuto. Se conservaron las cuatro tomas **sin** sonda de TR-003.

| Secuencia y ciclos | Ataques iguales | Máx. nominal | Máx. TR-003 PCM | Δ final TR-004 | Máx. TR-004 | MAE | P95 | Deriva |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| INTRO 18 000 | 1645/1645 | 167,667 | 164,937 | +1,026 | 5,279 | 1,096 | 4,630 | −0,600 |
| INTRO 30 000 | 1645/1645 | 166,667 | 163,937 | +0,026 | 3,987 | 1,861 | 3,902 | −0,079 |
| INTRO 45 000, control | 1645/1645 | 158,667 | 155,937 | −7,974 | 11,899 | 1,362 | 4,703 | −1,862 |
| INTRO 60 000 | 1645/1645 | 166,667 | 163,937 | +0,026 | 4,160 | 0,695 | 3,659 | −0,653 |
| WALK_4 30 000 | 2351/2351 | 26,000 | 24,055 | +0,019 | 4,770 | 2,694 | 4,361 | +0,026 |
| COMBAT_1 30 000 | 455/455 | 7,000 | 5,439 | +0,186 | 4,567 | 2,336 | 4,531 | +0,356 |
| WIN 30 000 | 1172/1172 | 40,000 | 38,063 | +0,429 | 3,981 | 1,868 | 3,928 | +0,053 |
| LOGO 30 000 | 102/102 | 4,333 | 3,060 | +0,422 | 4,063 | 2,140 | 3,713 | −1,014 |

Para INTRO a 30 000 ciclos el MAE, P95 y deriva de TR-003 PCM eran 56,922, 123,553 y +67,003. La sonda nueva a esa frecuencia reproduce el máximo de 3,987 y el final de +0,026. A 45 000 las escrituras se acercan al umbral de las dos interrupciones. Con la sonda la mediana baja a 75,292 µs y solo 40 ráfagas superan estrictamente el límite. La toma instrumentada cambia el máximo a 4,703. Se mantiene la anterior sin instrumentar como control independiente. La fase del RTC al activar una pista depende de cuándo se solicita. El port empieza a fase cero. En COMBAT_1 y LOGO el MAE anterior era menor, 1,401 y 0,936 ms, respectivamente. No se ajustó un origen por pista.

Las tres nuevas tomas de exploración, combate y victoria usan el ejecutable comercial. En una copia por pista se intercambió solo el nombre de esa entrada con INTRO.XFM en el directorio de GLOBAL.BSA. Se comprobó así el reloj de cada partitura conservando el contexto de LOGO. La elección de música durante una campaña, la ganancia del dispositivo, la rampa de AIL y las vueltas sucesivas quedan fuera de esta prueba diferencial. Los ensayos anteriores sin SBDIG, con ganancia al 100 % y saltando el vídeo ya conservaban la deriva de INTRO. La prueba aislada de XPLAY no mide la secuencia de interrupciones del juego.

### Evolución de INTRO a 30 000 ciclos

La [tabla completa](intro4.csv) contiene los tiempos y las diferencias para los 1 645 ataques.

Se muestra el ataque más próximo a cada múltiplo de cinco segundos y el último. La tabla completa de 1 645 ataques se genera con el comando de reproducción de medidas al final de este informe. Todos los tiempos son relativos en ms.

| Ataque | DOS | Δ nominal | Δ TR-003 PCM | Tiempo TR-004 PCM | Δ TR-004 PCM |
|---:|---:|---:|---:|---:|---:|
| 1 | 0 | 0,000 | 0,000 | 0,000 | 0,000 |
| 42 | 5067 | 0,333 | 0,341 | 5066,397 | 0,603 |
| 104 | 10137 | 12,000 | 12,010 | 10136,717 | 0,283 |
| 205 | 14854 | 20,667 | 18,313 | 14857,571 | -3,571 |
| 312 | 19928 | 36,333 | 33,982 | 19931,793 | -3,793 |
| 404 | 25161 | 36,000 | 35,970 | 25164,132 | -3,132 |
| 512 | 29893 | 51,333 | 48,986 | 29892,731 | 0,269 |
| 612 | 34952 | 52,000 | 51,224 | 34951,223 | 0,777 |
| 708 | 40012 | 53,667 | 53,677 | 40015,609 | -3,609 |
| 811 | 45016 | 57,667 | 57,677 | 45015,609 | 0,391 |
| 897 | 49969 | 60,667 | 60,681 | 49968,742 | 0,258 |
| 1006 | 55028 | 61,333 | 61,349 | 55027,335 | 0,665 |
| 1115 | 60090 | 65,000 | 64,998 | 60089,830 | 0,170 |
| 1218 | 64980 | 71,667 | 68,885 | 64979,805 | 0,195 |
| 1290 | 70036 | 69,333 | 69,349 | 70035,140 | 0,860 |
| 1340 | 74761 | 77,667 | 76,492 | 74764,724 | -3,724 |
| 1383 | 79678 | 78,000 | 77,228 | 79677,790 | 0,210 |
| 1453 | 84922 | 88,667 | 85,931 | 84921,072 | 0,928 |
| 1548 | 90016 | 116,000 | 116,008 | 90015,609 | 0,391 |
| 1645 | 94425 | 166,667 | 163,937 | 94424,974 | 0,026 |

## P1-16 · RESOLVED AND VERIFIED para la ruta digital SBDIG mono

En esta edición **77 archivos se decodifican, 68 tienen disparadores, 3 se precargan sin consumidor y 6 quedan fuera de las listas de carga**. La ausencia de uso de los nueve en las rutas documentadas se clasifica como ORIGINAL DOS BEHAVIOUR CONFIRMED. No se asignó ningún nombre por semejanza. Se conserva el acceso de diagnóstico a todos los recursos. Se corrigieron dos diferencias de orden entre eventos.

### De la reproducción a las referencias

La [búsqueda de TR-003](dos3.md) no podía descartar una petición con el nombre construido durante la partida. Se siguió ahora el camino inverso desde los puntos de entrada del controlador.

- En la zona de código hay dos llamadas de selección a 18C6:0D4C y dos de inicio a 18C6:0D5E. El par 2472h y 247Eh selecciona VTECDONE. El par 542Eh y 544Ah consume el canal común. Las llamadas de preparación de formato de 245Fh y 54EBh pertenecen a esas mismas vías.
- El cargador 5497h recorre cadenas terminadas en cero y prepara una tabla de entradas de ocho bytes. 2270h, 2364h y 23E6h lo alimentan con las listas de introducción, muerte y victoria, de 4, 10 y 17 elementos. El índice de película se reinicia a identidad en 225Bh. Los eventos de 221Ah y 222Eh usan estas listas, independientes de los índices INF de jugabilidad. Se conserva el consumo de un solo evento por cuadro, incluida la coincidencia doble de RUNELEV.
- Hay una cuarta vía de carga indirecta. 12CFh instala la dirección del cargador en DS:8B5C. FAF2h lo llama después de limpiar DS:8679 a FFh en F981h y de asignar las entradas del bloque `@SOUND` en FAD8h. En las 32 plantas hay 47 índices distintos de 0 a 47, salvo 24. Cada índice siempre designa el mismo nombre.
- El consumidor común de 53E0h se alcanza desde 53CFh, 5388h y 535Eh. Los 13 llamadores directos de 53CFh cubren aperturas de puerta, explosión, recogida, película, muerte, caída, selección de objetivo, transformación, dos recargas, rotura, disparo y falta de munición. Los tres de 5388h son alerta, muerte y ataque. Las cuatro palabras con signo desde DS:2E3B + 2Dh por familia + 25h cubren ataque, caída, destrucción y alerta.

| Familia | Ataque | Caída | Destrucción | Alerta |
|---|---:|---:|---:|---:|
| Skimmer | 8 | −1 | 9 | 41 |
| Seeker | −1 | −1 | 10 | 42 |
| Terminator | 5 | 12 | 13 | 43 |
| Infiltrator | 11 | 12 | 13 | 44 |
| Borg | 14 | 15 | 16 | 45 |
| Meta-Guard | 17 | 18 | 19 | 46 |
| Meta-Node | 4 | 10 | 10 | 47 |

La otra posibilidad era una llamada indirecta a 535Eh mediante DS:8B58. Las cinco referencias confirmadas son 103F3h para abrir puertas, DADBh y DB13h para cerrarlas, 10A3Ch para pisadas y E0D5h para disparadores de mapa. 1B84h escribe las tres tablas de puerta y deja las pisadas en FFh. E0D5h leería el cuarto byte de una entrada TRIG, pero GAME.MIF no contiene bloques TRIG. Ningún modificador S de los INF usa 20–22. Entre los objetos con puntos de vida aparecen solo 28 y 29. En la planta 13 la sonda observó que el índice 28 pasa del hueco 3 en la primera planta a FFh durante la recarga y permanece ausente en la nueva tabla. El mismo hueco falta en los INF 14–16. Se conserva el silencio para esos objetos.

| VOC pendiente | Resultado de TR-004 |
|---|---|
| BORGEXP | Ausente de las rutas de carga. El archivo completo coincide con BORGX, SKIMX y TERMX. Una coincidencia de PCM no identifica ese nombre. |
| CRANE2 | Fuera de las listas de películas y de los INF, sin entrada directa. |
| HKDIVE | Fuera de las listas. El ataque 4 utiliza HK95. |
| RENTRY | Ausente incluso de la lista de victoria. La presencia de un FLC homónimo no solicita el VOC. |
| STEAM1 | Sin lista o disparador de mapa que lo cargue. |
| STEAM2 | Igual resultado al comprobar el segundo nombre de forma independiente. |
| NODESHOT | Nivel 32, índice 20 asignado al hueco 5. El ataque de Meta-Node pide 4. |
| NODEFALL | Nivel 32, índice 21 asignado al hueco 6. El campo de caída es 10. |
| NODEX | Nivel 32, índice 22 asignado al hueco 7. El campo de destrucción es 10. |

**Contraste dinámico.** Una copia con sonda BIOS situó al jugador ante el ascensor de la primera planta y cambió el número de origen en memoria para pedir al motor la planta 32. Se registraron las aperturas de LEVEL32.INF, NODESHOT, NODEFALL y NODEX, seguidas de la instalación de los huecos 5, 6 y 7 en la muestra BIOS 1103. En 1155 se situó la cámara en (6208, 6976) con dirección 256, cerca de Meta-Node, sin forzar sonidos. Antes de morir el jugador se observaron los índices 46, 23, 17, 4, 42 y 10. En la captura a 48 kHz con `MIXER FM 0`, las correlaciones normalizadas con HK95 y SEEKERX alcanzan 0,982 y 0,989. Con NODESHOT, NODEFALL y NODEX los máximos fueron 0,337, 0,189 y 0,479 buscando desde 63,5 hasta 74,5 s y usando ventanas iniciales de 1 700, 4 200 y 8 700 muestras.

La sonda a 18,2 Hz puede perder sustituciones dentro de una interrupción BIOS y el índice 10 también pertenece a Seeker. Escuchar SEEKERX en este encuentro no demuestra por sí solo la muerte de Meta-Node. La conclusión sobre los tres índices procede del conjunto de fuentes de eventos y su tabla. Queda acotada al ejecutable, los mapas y las rutas de sonido de la instalación estudiada. No se extiende a otras ediciones, a estados de memoria alterados arbitrariamente o a otros programas capaces de reproducir esos archivos.

### Prioridad, volumen y correcciones

1. **Canal único.** 53E0h rechaza FFh, exige sonido activo y registra AX en DS:2930 antes de comprobar la asignación en DS:8679. Un hueco FFh o un manejador ausente impiden reproducir. El índice por sí solo no prueba una salida audible. Cada petición válida usa el mismo búfer DS:2934 y el mismo identificador DS:36CA. El último sonido admitido sustituye al anterior. 5461h consulta si el controlador está reproduciendo antes de devolver el índice.
2. **Disparos.** 510Ah comprueba el bit bajo de la bandera 52h. 5110h compara con el índice base de la palabra 53h. Solo después, en 5124h, el arma 7 con potencia hasta 100 pasa a 40. Se suprime VTECLOW si aún suena VTEC. Se permite que VTECLOW se reinicie y que VTEC lo interrumpa. Se conservan las demás excepciones y la reproducción directa de las películas.
3. **Puertas.** DS:81DA contiene FF, 36, 37, 38 para iniciar cierre. DS:81CE contiene 35, FF, FF, FF al llegar a cero. En la puerta (19,28) de la planta 1 se inició la prueba con apertura completa en memoria. Al comenzar el cierre, BF31h en la muestra 1082, aún no había SWC. El índice 35 llegó con B031h en 1096. Al repetir cambiando el tipo a 1, el índice 36 apareció con BF71h en 1152, antes de B071h en 1166. Las correlaciones con SWC y SLC fueron 0,989 y 0,994. El port difiere SWC hasta alcanzar el tope cerrado y dispara los otros tres al iniciarse el movimiento.
4. **Volumen.** El juego calcula un panorama angular en 539Ah y usa 64 para las peticiones centradas. 543Eh lo entrega al controlador. Las llamadas de volumen en 5B61h y 5D4Fh son globales. En SBDIG.ADV, 0BB8h y 0BEFh almacenan los valores y llaman a 03F0h y 02B7h, que encienden el altavoz sin reescalar el PCM. En dos arranques independientes con FM silenciada en el mezclador, se cambió únicamente la palabra 20h de DEFAULT.CFG de 120 a 0. De los 1 775 904 fotogramas de audio, los **1 727 904** posteriores al primer segundo, incluidos los efectos de DESERT, coinciden byte a byte en ambos canales. En el canal izquierdo, 33 muestras de arranque entre 0,317 y 0,319 s difieren. Se conserva la salida mono sin atenuación por distancia. El control de volumen del usuario sigue siendo una ganancia de salida moderna. No se homologa la mezcla de SBPDIG estéreo ni la ganancia de altavoces reales.

## Reproducción y regresión

Las órdenes siguientes usan las copias privadas y capturas ya obtenidas en este espacio de trabajo. El comparador exporta solo tiempos. Rechaza una toma incompleta o una divergencia de voz, frecuencia, operadores o conexión. El programa de la sonda se puede ensamblar con `compile_probe` de [probe.py](../../tools/tr004/probe.py) sobre una copia DOS desechable y ejecutar antes de `DX-CAPTURE /-V /O RAMPAGE.EXE`. El analizador de IRQ necesita la traza de escrituras de la primera pasada de INTRO. Los ficheros de entrada son ternas decimales de tiempo, registro y valor, con tiempo en ticks para `.ticks` y en muestras para `.frames`.

```sh
lab=research/tr004/audio
python3 tools/tr004/audio/voc.py research/tr004/original research/run1/GAME.RAW
python3 tools/tr004/audio/rtc.py "$lab/three/dos" "$lab/src/INTRO.ticks"
python3 tools/tr004/audio/compare.py research/au3/open30/shots/rampage_000.dro \
  "$lab/research/tr004/src/INTRO.frames" "$lab/src/INTRO.frames" \
  "$lab/src/INTRO.ticks" --csv "$lab/open30.csv"
TR_AUDIO_FULL=1 ctest --test-dir build/au4 -R '^(levels|audio|gallery)$' --output-on-failure
```

Pasaron las tres pruebas Release. La batería de audio coteja las huellas de las 28 secuencias y la transición tras LOGO, los tres primeros pulsos perdidos en INTRO, los 41 de la primera vuelta y los cuatro de WALK_4. Sintetiza hasta después de cada fin o retorno, comprueba los avisos CC119 y el cambio de compás. Ejercita los 77 efectos, el reinicio de armas, la pausa y la conservación de la música de menú. `checkDoorAudio` cubre los cuatro tipos y `checkIntroMusic` distingue el comienzo de la música del cambio de cartela. La comprobación de las huellas RGB de los tres montajes permaneció activa. La prueba autónoma ampliada con ASan y UBSan también pasó con el port instrumentado y bibliotecas de Vortex precompiladas.

La autorrevisión de estas rutas frente a VORTEX-ARCH-001 es **COMPLIANT**. El port decide qué secuencia corresponde, las reglas de AIL y las excepciones de eventos. `vortex::advanceFraction`, `FmSynth`, `Mixer::replace` y `OutputStream` ejecutan el avance, la síntesis, la sustitución y la exclusión durante los cambios. La galería intercambia referencias bajo el bloqueo del flujo. La construcción y liberación de sintetizadores siguen en el hilo de control. Sin cambios en el motor ni en su interfaz pública.

Los consumidores independientes de Vortex `fm`, `audio_sdl` y `audio_consumer` pasaron con las mismas bibliotecas de la revisión 84cf04622d9da3f0f34c270cfcd33273c702d9b2. El análisis estático de las unidades modificadas no señaló estas correcciones. Para el coste se alternaron ocho ejecuciones por versión con compilación Release, las mismas bibliotecas y 97 s de síntesis sin dispositivo por cada una de INTRO, COMBAT_1, WIN y WALK_4. La mediana de tiempo de CPU para 388 s de audio fue de 1,405 s en TR-003 y 1,419 s en TR-004, una diferencia de 0,036 ms por segundo de audio. Los intervalos observados de 1,109–1,471 y 1,108–1,670 s se solapan con carga concurrente. Esta prueba no mide latencia del mezclador ni rendimiento gráfico.
