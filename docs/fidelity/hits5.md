# P1-10 · Selección e impactos en TR-005

## Qué se ha medido

La medida histórica pregunta si se selecciona al actor seguido. La prueba nueva compara además la identidad completa de DS 1014h, incluido cualquier otro enemigo delante o después del principal. El port identifica a cada enemigo por el orden de sus registros de 28 bytes desde 101Eh. La serie de 94 pulsos BIOS contiene 46 dibujos del actor y lecturas repetidas. Hay 552 dibujos y 1128 lecturas entre las doce series históricas.

| Entrada | TR-004 libre | TR-004 con CFA | TR-005 libre | TR-005 con CFA |
|---|---:|---:|---:|---:|
| Originales, control fijo 1993 | 462/470 | 470/470 | 462/470 | 470/470 |
| Reserva TR-004, control fijo 1993 | 644/658 | 650/658 | 644/658 | 650/658 |
| Originales, arranque BIOS reproducido | Sin medida | Sin medida | 470/470 | 470/470 |
| Reserva TR-004, arranque BIOS reproducido | Sin medida | Sin medida | 658/658 | 658/658 |

El control antiguo de 60/18 permanece en 439/470. En libre se fija únicamente el estado de arranque de la serie y se aplican los controles. En la otra modalidad se sustituye temporalmente la pose del actor observado al preguntar por el blanco. Se restablece antes de cada avance. Se verifican las dos modalidades sin cambiar la ruta aleatoria de los demás actores.

## Procedencia del arranque

Las grabaciones originales conservan la hora local de creación de las preferencias de DOSBox-X. [trace.py](../../tools/tr005/hits/trace.py) toma el segundo local de Madrid, calcula el cociente entero de segundos desde medianoche por 1193182 entre 65536 y restaura ese contador en 0040h, desplazamiento 006Ch, antes de arrancar la copia DOS. El juego ejecuta su inicialización normal. No se escribe la semilla, la cola ni el selector. La sonda obtiene las 512 palabras generadas, DS 4F90h y 4F92h y el cursor DS 4F88h. El arranque del menú ya ha consumido una palabra. [archive.py](../../tools/tr005/hits/archive.py) comprueba todas las palabras a partir del origen recuperado.

Controles de TR-004 con hora y estado registrados daban habitualmente de 258 a 260 pulsos entre inicio y semilla impar. El control de IA 5osolo a las 22 h 27 min 16 s registró 1471999, idéntico al arranque de la segunda serie MBORG en ese mismo segundo. En dos lanzamientos impares se observaron dos valores posibles al repetir exactamente el mismo reloj. La discriminación usa solo variables independientes del selector. En las cinco originales se comparan 15 campos por pulso, entre ellos posición, orientación, vida, estado, CFA y ojo. En las otras siete se comparan 12 campos, incluidos cámara, rectángulo, posición, CFA y arma. Se excluyen el ciclo absoluto y dos palabras auxiliares de proyección. Los campos conservados coinciden para las 94 lecturas de cada serie. Es una reconstrucción corroborada del arranque, sin afirmar una lectura de memoria retrospectiva.

| Escena | Planta | Jugador en unidades DOS | Contador inicial | Origen observado en la reproducción | Actor principal |
|---|---:|---|---:|---:|---|
| 2 | 13 | 6976,4416 | 717700 | 717959 | 134Ah |
| 3 | 13 | 9024,3264 | 717700 | 717959 | 111Ah |
| 4 | 24 | 6848,5696 | 717700 | 717959 | 155Eh |
| 5 | 24 | 6208,2880 | 718756 | 719015 | 11C2h |
| 6 | 32 | 6208,6976 | 718756 | 719015 | 157Ah |
| 2 desplazada | 13 | 7015,4397 | 1477422 | 1477681 | 134Ah |
| 3 desplazada | 13 | 9055,3219 | 1473999 | 1474259 | 111Ah |
| 4 desplazada −113 | 24 | 6735,5677 | 1471741 | 1471999 | 155Eh |
| 4 desplazada −38 | 24 | 6810,5677 | 1478459 | 1478719 | 155Eh |
| 5 desplazada | 24 | 6239,2900 | 1476074 | 1476333 | 11C2h |
| 6 desplazada −56 | 32 | 6239,6920 | 1475037 | 1475295 | 157Ah |
| 6 desplazada +67 | 32 | 6239,7043 | 1470867 | 1471125 y 1471127 | 157Ah |

El control 1478717 difiere en 16 CFA del MBORG −38. El 1475297 difiere en 24 CFA del jefe −56. Se conservan ambos en el área privada. La habitación +67 permanece inactiva, sin palabras aleatorias adicionales. Las dos ejecuciones dieron la misma secuencia y ambas se prueban. Las capturas que seguían en el menú, sin actor ni dibujos, se repitieron con el mismo guion. En ningún caso se busca una semilla por el resultado del disparo.

## Primer desacuerdo y solapamiento

Hay **22 lecturas distintas**. Las 8 originales y las 14 adicionales en libre pertenecen a posiciones diferentes. Los 8 fallos adicionales al imponer el CFA son los mismos últimos 8 de las 14. Todos los barridos mantienen Beretta, gatillo suelto, sin munición gastada ni daño al actor seguido. La primera diferencia interna del control 1993 existe desde la entrada, con cursor 0 frente a 1 y otro origen. El primer fotograma CFA divergente aparece en j21, j24 y j72, respectivamente. Cambia el primer rectángulo en j69, j50 y j82. Las letras indican el banco de ataque y las cifras el reposo. Las coordenadas de rectángulo son izquierda, arriba, ancho y alto. Cada fila representa un dibujo y las dos lecturas indicadas.

| Escena y pulsos | Rumbo | Profundidad | CFA DOS | Rectángulo DOS | Rectángulo de referencia 1993 | DS 1014h DOS / control |
|---|---:|---:|---|---|---|---|
| 2 · 69–70 | 140 | 521 | T8006 G | 105,91,63,31 | 116,89,40,28 | 134A / 0 |
| 2 · 71–72 | 141 | 520 | T8006 J | 102,91,64,31 | 114,89,40,28 | 134A / 0 |
| 2 · 73–74 | 142 | 519 | T8006 J | 100,91,64,31 | 112,89,40,28 | 134A / 0 |
| 2 · 75–76 | 143 | 518 | T8006 I | 98,91,64,31 | 110,89,40,28 | 134A / 0 |
| 4 −113 · 52–53 | 131 | 638 | MBORG1 0 | 139,91,20,23 | 132,90,34,24 | 0 / 155E |
| 4 −113 · 54–55 | 132 | 638 | MBORG1 2 | 137,91,20,23 | 130,90,34,24 | 0 / 155E |
| 4 −113 · 56–57 | 133 | 636 | MBORG1 1 | 135,91,20,23 | 128,90,34,24 | 0 / 155E |
| 6 −56 · 84–85 | 275 | 152 | MGUARD4 6 | 40,64,126,108 | jefe 98,50,71,70 | 16AE / 157A |
| 6 −56 · 86–87 | 276 | 167 | MGUARD4 7 | 57,67,114,98 | jefe 96,50,71,70 | 16AE / 157A |
| 6 −56 · 88–89 | 277 | 182 | MGUARD4 8 | 71,70,105,90 | jefe 94,50,71,70 | 16AE / 157A |
| 6 −56 · 90–91 | 278 | 197 | MGUARD4 9 | 83,72,97,83 | jefe 92,50,71,70 | 16AE / 157A |

Con ojo (6961,4418,60) el T-800 en (7488,4416) retoma el ataque en DOS mientras el control permanece en T8001, fotograma 2. Las columnas fuente 181,188,195,201 son enteramente transparentes en los cuatro dibujos. El fondo permanece idéntico y el selector lo acepta. Con ojo (6720,5677,60) el MBORG en (7360,5696) ya ha bajado el arma mientras el control aún muestra MBORG6 en fotogramas 9,8,7. El extremo derecho real se queda antes de x160. Con ojo (6242,6934,60) el jefe en (6208,6464) sigue dentro de la mira pero el guardia cruza (6258,6773), (6246,6760), (6234,6747) y (6222,6734). Su columna contiene 1,3,3,5 texeles opacos. En j84 se dibujan, por orden, jefe 157A, Seeker 14EE, guardia 16AE, Seeker muerto 1542 y efecto 20A2. El último reemplaza la muestra, conserva el guardia y reduce 189 filas a 173 por recorte. El umbral es 43 y no cambia ningún índice guardado. Imponer solo el CFA del jefe deja intacta la trayectoria del guardia.

## Primer error adicional de identidad

La comparación por puntero descubre otro caso en j84–85 de la planta 24, jugador (6239,2900) y rumbo de dibujo 275. Ambos descartan al guardia principal. Antes de TR-005 el port daba por válido al MBORG 118Ah en (6014,2112) porque su proyección (158,93,15,18) cruzaba la mira. El Seeker 11A6h empieza exactamente en 160 y queda excluido. En DOS el MBORG sí gana 51F6h y queda en 1B20h. La sonda adicional mide sus flags 0098h. En 3833h falta la máscara 0004h y DS 1014h se limpia. La diferencia se corrige consultando la percepción comprometida por la IA tras seleccionar por profundidad. Antes de la primera actualización se usa la misma consulta de celdas que la IA.

## Verificación de índices

Los callbacks DS 8B6Ch y DS 8B50h miden la columna antes y después de 8604h, la tabla de 256 índices de sombreado y la muestra en DS 285Eh. La opción de color se ejecuta por separado para que el TSR quepa en la memoria convencional disponible. El paso es el cociente entero de 256 veces el tamaño fuente por el destino. Se evalúa desde el borde original sin recortar, se desplaza ocho bits y se aplica el espejo después. El muestreo de opacidad del port usa ahora la misma fórmula. El diagnóstico contrasta cada bit de esa máscara con el índice fuente decodificado. Para la comparación de índices, se toma el color de fondo capturado cuando el índice fuente es cero y la tabla DOS del dibujo cuando es opaco.

| Serie | Dibujos | Índices de pantalla comparados | Dentro del rectángulo | Transparentes | Cambios de color | Diferencias |
|---|---:|---:|---:|---:|---:|---:|
| 2 | 46 | 9200 | 819 | 716 | 103 | 0 |
| 4 | 46 | 9200 | 492 | 308 | 181 | 0 |
| 4 −113 | 46 | 9200 | 359 | 232 | 124 | 0 |
| 5 desplazada | 46 | 9200 | 452 | 326 | 125 | 0 |
| 6 −56 | 46 | 9200 | 2642 | 1397 | 1164 | 0 |
| Total | 230 | 46000 | 4764 | 2979 | 1697 | 0 |

De los 1785 índices opacos hay 88 que dejan el mismo color. La comparación prueba el muestreo CFA en estas escenas con el fondo y la tabla DOS como entradas. No mide la reproducción independiente de la paleta ni la columna final del renderizador de pantalla completa. El análisis del selector interpreta como entero con signo de ocho bits el contador AH de cambios no nulos, como exige JL en 3866h. En 22 de 552 dibujos cambió al menos un índice desde la muestra. El cálculo con las columnas medidas reproduce las 552 decisiones. Se repitieron tres series para registrar la máscara de percepción de los secundarios verificando la misma secuencia de rectángulos y cámara. En 2 dibujos de la serie 6 se conserva el puntero secundario sin la lectura directa de los flags de ese actor. En esos dos casos se prueba la comparación de columnas y la identidad final. Una repetición con origen 719013 reproduce los 23 campos anteriores del Seeker 14EEh en j88 y j90 y arroja flags 0016h en ambos. Se mantiene aparte porque la animación del jefe difiere en esa repetición.

## Fuego, daño y reacción

16F5h llama al disparo primario antes de 1704h, que actualiza la selección desde las muestras del dibujo. La llamada de 1707h a 3CA6h puede continuar por 3D12h hacia el disparo adicional de Uzi o HK-95. El port conserva el orden por subpasos de entrada. Las capturas de barrido se leen conforme a la fase de dibujo observada, con el pivote del ciclo anterior y tres subpasos por pulso BIOS. La elección de 1014h no requiere una prueba probabilística independiente. 500Eh decide la potencia de V-TEC o el intervalo de daño, después 38E7h descuenta la defensa y 38EAh distingue absorción. La prueba de las ocho armas conserva los primeros daños registrados contra el T-800 en el orden de inventario, 0, 0, 21, 24, 34, 30, 8 y 55. Son ocho contactos. Se conserva la secuencia HK-95 con dos aciertos de cuatro y daño total de 77. La prueba aislada suministra cada palabra de daño observada. La prueba libre de los barridos jamás escribe sorteos intermedios.

* Al penetrar, 3992h reserva un efecto tras el posible botín. El espejo de 4B67h consume una palabra. Meta-Node reserva otra en 39D3h, aun si absorbe, y usa MNODE4 o MNODE5. Las trazas de las siete familias en `research/tr005/ai/fire*.jsonl` muestran las llamadas a 7C10h con retorno a 4B6Ah. La caída y recuperación pertenecen al ensayo de IA.
* Ante un objeto, 5095h compara una sola tirada con el umbral. 50E0h asigna un efecto y consume una palabra aunque después borre el espejo. Si el objeto resiste, 5099h salta al mismo tratamiento que un fallo.
* Al fallar, 5140h también reserva un efecto. 4BA0h avanza una vez con magnitud 64 y otras 14 como máximo con 254. Los productos con signo conservan la palabra alta. 2AFAh contrasta la celda con la misma regla de puertas y alturas usada para percepción. Si hay choque, 5187h elige una variante y la chispa nace en la posición previa al obstáculo. En ausencia de pared dentro del alcance solo se consume una palabra. Ninguna de estas operaciones añade daño de área a las granadas.
* El efecto arranca con el disparo y recibe su primer avance en el dibujo siguiente. 10A99h activa la luz y CF54h la retira al terminar la secuencia. Con el jugador en (6976,4416), mirando a 256, el ojo queda en (6976,4430) y el ancla medida en (6976,4398). Beretta deja un SPARK de dos ciclos a Z50 y Uzi un AUTO de cuatro a Z30. M30C y M30HE duran siete y seis a Z20. En dirección 128 el M30S aparece sobre el actor en (7488,4416), doce ciclos a Z20. Los tres activan 285Ch, que dispara el sonido 9 al inicio del ciclo siguiente. Se comprueban alcance, duración, aritmética y conteo de sorteos con y sin pared.

## Control de contacto y reserva final

Un primer lote de cinco posiciones nuevas sirvió de diagnóstico. En la planta 13 a (6927,4429) el pivote quedó en x6912, exactamente sobre el segmento de pared trasera entre (54,34) y (54,35) celdas. La percepción y los cuatro límites del sprite eran correctos. En j19 el blanco cruzaba la columna y Vortex rechazaba la consulta por el contacto de distancia cero. Se perdían 24 dibujos, 48 lecturas. El origen de la consulta de oclusión avanza ahora un valor representable hacia el cuerpo solo en la coordenada entera. Se conserva el pivote original para todos los cálculos DOS. Se prueban las cuatro orientaciones cardinales ante la pared trasera y con otra pared delante. El lote queda en 470/470 en vivo y con pose. Se excluye de la validación independiente.

Tras congelar la selección se capturaron cinco guiones nuevos, sin escribir el reloj ni seleccionar el arranque por resultado. Sus orígenes proceden directamente de la cola DOS. Son otras posiciones de las mismas tres plantas. Se comprueba cada identidad, incluidas las secundarias.

| Planta y posición | Origen | Libre | Con pose | Control 1993 libre |
|---|---:|---:|---:|---:|
| 13 · 6962,4447 | 1564707 | 94/94 | 94/94 | 90/94 |
| 13 · 9043,3256 | 1564907 | 94/94 | 94/94 | 94/94 |
| 24 · 6874,5664 | 1565763 | 94/94 | 94/94 | 92/94 |
| 24 · 6225,2857 | 1565963 | 94/94 | 94/94 | 92/94 |
| 32 · 6187,6947 | 1566801 | 94/94 | 94/94 | 94/94 |
| Total | | **470/470** | **470/470** | 462/470 |

## Reproducción y alcance

En una copia local con los datos aportados, los guiones anteriores y el directorio de compilación Release en `build/hits5`, se pueden reconstruir los registros así.

```sh
sh tools/tr005/hits/replay.sh
python3 tools/tr005/hits/archive.py
python3 tools/tr005/hits/diff.py
python3 tools/tr005/hits/palette.py
python3 tools/tr005/hits/reserve.py
python3 tools/tr005/hits/reserve.py --final
ctest --test-dir build/hits5 -R '^(game|fidelity|save|campaign)$' -V
```

[trace.py](../../tools/tr005/hits/trace.py) toma etiqueta nueva, familia de 2 a 6 y desplazamientos enteros. La opción `--clock sweep2` restaura el reloj de esa captura. [colors.py](../../tools/tr005/hits/colors.py) instrumenta las entradas y salidas de 8604h, [effects.py](../../tools/tr005/hits/effects.py) registra el primer efecto y [reserve.py](../../tools/tr005/hits/reserve.py) admite los números de familia para tomar series nuevas. Cada lanzamiento requiere una etiqueta o directorio libre. Las pruebas compiladas no necesitan los volcados.

Los ficheros privados de `research/tr005/hits` incluyen `native.csv` con coordenadas, profundidad, pose y texeles por actor, `sprites.csv` con orden DOS y las dos columnas de 200 bytes, `draws.csv` con estados y selección, `misses.csv` con las 22 lecturas diferentes del control, `firsts.csv` con el estado anterior y la primera operación divergente por campo y `palette.csv` con las columnas anteriores y posteriores al CFA. Los prefijos `reserve-` y `final-` separan los lotes. Se conservan en el área privada junto a las capturas, sin incorporar archivos originales al port.

**Alcance del cierre.** Las 1598 lecturas históricas y de reserva final cumplen el criterio de selección libre y con pose usando arranques equivalentes. Las campañas completas no tienen un oráculo DOS por fotograma. Quedan fuera de esta demostración la igualdad de todos los empates de profundidad posibles, el cambio de objetivo al girar y disparar en el mismo subpaso, y la composición de todos los efectos y objetos superpuestos. Para un objeto delante de un enemigo el port sigue usando cobertura de opacidad en lugar de recomponer la columna completa de paleta. La comparación de índices no justifica afirmar identidad general de esos casos ni del daño o de cada reacción posterior. La comprobación de alturas y de puertas parciales usa la regla compartida de celdas de la IA y los ensayos de geometría.
