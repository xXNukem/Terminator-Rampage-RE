# TR-004 · IA, aleatoriedad y selector de dificultad

**P1-08 continúa abierta.** Los siete encuentros de [TR-003](encounters3.md) correspondían a mapas completos, con dos instantes de comparación y sin sincronizar las tiradas. En TR-004 coinciden los 325 ciclos de los siete actores estudiados, tanto por separado como en sus mapas completos. Coinciden además 196/196 registros de las tablas de población activa y los 92/92 ciclos del seguimiento de los dos actores que divergían en la planta 24. La cifra de 325 incluye los ataques y la salud del jugador. Las otras dos miden un conjunto distinto de campos y actores.

**P1-15 ya figuraba como resuelta para las operaciones localizadas.** La nueva evidencia confirma el comportamiento DOS en los nueve cálculos directos para el dominio completo, con controles de desbordamiento y una comparación adicional del combate en la planta 32. Se conserva la elección del jugador. La identidad de los recorridos completos dentro del ejecutable comercial queda sin certificar.

## Cómo se obtuvo la comparación

Se mantuvieron las posiciones de [los ensayos anteriores](encounters3.md), cuatro celdas entre jugador y actor. DOSBox-X ejecutó copias independientes a 30 000 ciclos fijos, núcleo normal y SDL sin ventana. La sonda INT 1Ch conduce el menú y el ascensor, modifica la planta de origen para que el programa cargue el mapa elegido y sitúa al jugador en el pulso 866. En la variante `solo` copia únicamente el registro estudiado al primer puesto y ajusta a uno el contador de enemigos. La variante sin sufijo conserva toda la población. Ninguna escribe la salud, la armadura, el selector ni la cola aleatoria. Son ensayos de laboratorio. El conductor de campaña no usa estas sondas.

La sonda amplía de 32 a 80 bytes cada registro de los pulsos 850 a 959 y captura 512 palabras aleatorias y 64 celdas de destinos. En `group` conserva también dos tablas de cien registros de 28 bytes. La variante `watch` copia los registros 14 y 16 cada dos pulsos desde la colocación. Cada activación se alinea al primer pulso con el bit 10h de +14h. En las plantas 4 y 13 aparece en +2 y en las plantas 24 y 32 en +1. A partir de ahí se toma una muestra cada dos pulsos de BIOS y se avanzan seis subpasos del port. El primer ciclo de la planta 24 o 32 aún puede leer el pivote recién escrito, previo al ajuste de B609h.

Para el actor de interés se comparan X, Y, altura, destino X e Y, rumbo, activo para recibir impactos, aviso, ráfaga, índice de fotograma, contador principal y recuperación. En el Skimmer el segundo contador identifica el patrón de vuelo. Se registran también el estado equivalente de la última tirada, la salud y las diez zonas de protección del jugador. Las coordenadas usan 128 unidades por celda. El índice de fotograma se compara dentro de la animación, sin afirmar identidad de cada banco CFA ni de sus píxeles. El primer disparo se identifica por las transiciones de 3B59h, 3439h y las rutas específicas de los voladores, contrastadas con el consumo de tiradas y el evento nativo. Una entrada en el banco de ataque y un disparo pueden distar varios ciclos.

## Resultados por familia

La primera columna de ciclos mide el encuentro aislado. La segunda mide al mismo actor en la planta poblada, con otra semilla. Los tiempos de entrada y disparo pertenecen al aislado y cuentan la activación como ciclo 1. La pérdida de armadura suma puntos de las diez zonas, antes del cálculo del porcentaje del HUD. El jugador acabó con 100 de salud en los siete aislados y con 97 en el ensayo poblado de Meta-Node, tanto en DOS como en el port.

| Familia | Planta | Ciclos aislado | Ciclos poblado | Entrada a ráfaga | Disparo o contacto | X,Y al final | Armadura perdida aislado / poblado |
|---|---:|---:|---:|---:|---:|---|---:|
| Skimmer | 4 | 46/46 | 46/46 | — | 13 | 8296,474 | 0 / 26 |
| Seeker | 4 | 46/46 | 46/46 | — | 23 | 591,448 | 35 / 5 |
| Terminator | 13 | 46/46 | 46/46 | 9 | 11 | 7488,4416 | 73 / 19 |
| Infiltrator | 13 | 46/46 | 46/46 | 9 | 11 | 9024,2752 | 27 / 0 |
| Meta-Borg | 24 | 47/47 | 47/47 | 11 | 13 | 7360,5696 | 59 / 121 |
| Meta-Guard | 24 | 47/47 | 47/47 | 13 | 15 | 6208,2368 | 98 / 72 |
| Meta-Node | 32 | 47/47 | 47/47 | 19 | 25 | 6208,6464 | 27 / 188 |

Antes del último ajuste de fase coincidían 302/325 ciclos por tanda. En los 23 posteriores al contacto del Seeker, 2D57h continúa actualizando la altura y la fase antes de probar el bit de baja. El registro del actor conserva el fotograma 10 y DOS usa un objeto aparte para la explosión. En el ciclo 24 la fase DOS avanza de 22 a 23 y la altura de 2 a 1. El port congelaba ambos valores. Ahora actualiza la fase oculta y mantiene el ancla visual de la explosión en su altura de contacto usando el contador de recarga libre. En el ciclo 46 coinciden también la fase 45 y la altura 9. El CSV compara el índice y la altura del registro del actor. La prueba nativa exige además la altura visual de 2, la retirada del sprite a los siete ciclos y el límite de doce ciclos para la luz.

### Semillas de reproducción

Estados hexadecimales de 32 bits después de la única extracción consumida antes del encuentro. El programa de prueba carga cada estado en una partida nueva. Los registros son lo bastante cortos para permanecer dentro del primer bloque de 512 palabras.

| Familia | Solo | Poblado | Última palabra consumida, ordinal en solo |
|---|---|---|---:|
| Skimmer | 147B9ACB | EDD72127 | 15 |
| Seeker | CE725141 | A7CDD79D | 3 |
| Terminator | CE725141 | A7CDD79D | 40 |
| Infiltrator | 886907B7 | 61C48E13 | 19 |
| Meta-Borg | 886907B7 | 61C48E13 | 23 |
| Meta-Guard | 4185BDD3 | 1BBB4489 | 39 |
| Meta-Node | 147B9ACB | 2C366787 | 12 |

## Primeras divergencias y correcciones

* **Activación y percepción.** 26EFh recorre la tabla en orden de colocación. En 283Ch se decide entre el manejador de activación y el de simulación. Durante la primera activación se consume un ciclo sin avance. Se separó la proximidad de 15 celdas del aviso visual, con prueba de un enemigo oculto que inicia un desvío sin voz. 2A0Fh recorre celdas enteras en Y creciente. Se ajustó la fase de la línea de `vortex::traceGridCells` para ese orden y se corrigió el recorte de la ventana 8 × 8 de 2944h. 35FEh conserva las dos últimas mejoras de distancia y 36D5h permite elegir un destino de evasión. Los ensayos no aíslan una transición auditiva independiente. No se añadió un radio de oído.
* **Rumbo y desplazamiento.** Se usa la tabla de 640 entradas derivada del seno matemático con correcciones unitarias. Su comprobación sobre las palabras de DS:6DD0h da `347F0B57` con el acumulador de [encounters](../../tests/encounters.cpp). Se comparten el rumbo de 512 unidades, los octantes enteros de 4AC0h y el producto alto con signo de 354Dh y B609h. Los voladores parten de rumbo cero y los terrestres de 280. La distancia usa el eje mayor más un cuarto truncado del menor.
* **Skimmer.** El giro conserva hasta ocho unidades de error. 2C2Eh elige el fotograma antes del giro. La variación vertical toma uno de ocho patrones de 16 fases de DS:0D0Eh y suspende la recarga durante la maniobra. TR-003 quedó en 7789,465 frente al jugador. La nueva trayectoria comparte 7828,477 en el ciclo 26 y 8296,474 en el 45. La evasión medida apunta a 8384,448. En el caso aislado termina a altura 48.
* **Seeker.** Se recuperaron el ciclo vertical de 64 pasos y la secuencia 0 a 10. Tras 21 avances positivos de 19 unidades se alcanza X 591. La distancia al pivote ya es inferior a 128. En el contacto se consume primero la tirada de reflejo de la explosión en 4B67h y luego la de zona en 4D85h. En el aislado los 50 puntos de ataque dejan 35 de desgaste en la sexta zona y cero pérdida de salud.
* **Interacción física.** En 2538h y 254Bh se retiran del MAP1 las colocaciones de enemigos. 3574h activa A1B1h, 102CAh omite la comprobación de actores y 107D0h usa las nueve celdas estáticas. El port compone la consulta a las máscaras con `vortex::anyNeighbor` y `vortex::GridContact<16,8>::resolveAxes`. Omite la colisión contra móviles para ese movimiento enemigo. Mantiene el contacto del jugador. El [ensayo de cruce](hits4.md) confirma el solapamiento entre familias. En la semilla 69F627C5, el primer desajuste de tiradas en el ciclo 40 del mapa 32 desapareció tras esta corrección.
* **Ráfagas, recuperación y daño.** Los bípedos esperan al fotograma 2 frontal, entran en el 6 y disparan al alcanzar el 8. El retorno sigue hasta reposo y el fin de ráfaga usa una sola tirada enmascarada con 021Fh. Meta-Node espera a que vuelva a cero su ciclo de seis fotogramas antes de entrar al banco de ataque. El temporizador de regeneración avanza aunque la salud esté completa. 3763h aplica dos incrementos y detecta el cruce por cero durante la recuperación. Se conserva el umbral con signo de caída y muerte y se interrumpe el contador de ráfaga al penetrar la defensa. Queda por contrastar la secuencia completa de cada transformación, reacción y reanimación en enfrentamientos prolongados.
* **Llegada al destino.** En la planta 24, el actor 16 pasa de 6221,2614 a 6208,2624 entre los ciclos 43 y 44 con tiradas 6ECA5B13 al inicio. El port consumía una tirada de ráfaga en el ciclo 44. En 32A6h se actualiza la animación antes de la llegada y se conserva la marcha del fotograma 7 al 8. Se aplazó el ataque hasta completar el paso. La prueba `arrival` conserva las coordenadas, ambos fotogramas y la posición 46 de la cola.
* **Consumo compartido.** En la planta 32 con 28C11189, la novena palabra es 193. El guardia 43 entraba en una pausa de un ciclo en el port. En DOS el umbral inclusivo 012Ch de 3333h escoge una postura lateral con el bit bajo y 3B6Fh y 3B95h alternan hasta salir por otra tirada. El cursor divergía en el ciclo 13, la duración de la ráfaga del jefe en el 19 y la salud en el 26. Recuperada la transición, coinciden los 47 ciclos, la salud final de 30 y las 87 extracciones. La prueba `simultaneous` fija las posiciones del guardia 5115,5952 y 5132,5952 en los ciclos 22 y 23 y la protección final del jugador. Otra semilla, 2C366787, pasó de 30 a 47 ciclos coincidentes sin cambiar la fórmula de daño.

### Recuperación y cruce por cero

Se ejecutó directamente 3763h con una cuenta de recuperación restante de uno, visibilidad activa y todos los valores enteros desde el umbral letal de cada familia hasta su salud inicial, ambos incluidos. [La prueba nativa](../../tests/encounters.cpp) recorre las mismas entradas y avanza el ciclo completo. Coincidieron los **2830 casos**, distribuidos en 151 para Terminator, 151 para Infiltrator, 226 para Meta-Borg, 301 para Meta-Guard y 2001 para Meta-Node. Se comprueban la salud, el reinicio del contador de regeneración, la reducción de la espera y la postura resultante.

La rutina compara con el máximo antes de incrementar dos veces. Una unidad por debajo del máximo produce una unidad por encima de él. Se preserva ese comportamiento. Las entradas −2 y −1 activan la incorporación al cruzar cero en cualquiera de los dos incrementos. Las dos familias voladoras carecen de periodo de regeneración y no forman parte del barrido. Sigue pendiente medir la transición completa desde el disparo hasta la recuperación en situaciones con pérdida de contacto.

### Contraste de población y cierre pendiente

La tabla adicional compara la existencia de cada registro en proximidad, su familia, X e Y, destino, aviso, rumbo, índice de fotograma, contador principal y ráfaga. Cuando el destino X es cero, DOS ignora la Y residual. Se aplica esa misma convención en la lectura.

| Sonda | Planta | Ciclos | Registros coincidentes |
|---|---:|---|---:|
| 4ogroup | 24 | 1 y 2 | 22/22 |
| 5ogroup | 24 | 1 y 2 | 30/30 |
| 6ogroup | 32 | 1 y 2 | 38/38 |
| 6ogroup910 | 32 | 22 y 23 | 38/38 |
| 6ogroup926 | 32 | 30 y 31 | 38/38 |
| 5ogroup952 | 24 | 43 y 44 | 30/30 |

Antes de la última corrección, en `5ogroup952` el Seeker 14 estaba en 6099,2511 y 6103,2530 en DOS frente a 6113,2569 y 6117,2588. Los dos registros tardíos no mostraban el instante inicial de separación. Una sonda nueva, `5owatch`, siguió a ese actor y a Meta-Borg 16 en 46 ciclos consecutivos con otra semilla, DE3344F1. Se identificaron dos causas independientes.

* En el ciclo 20 el Seeker llega a 6025,2150. Al pedir +3,+19 en el ciclo 21 junto a MAP1 1313h en la celda 46,17, el deslizamiento circular lo situaba en 6033,2157. DOS intenta ambos ejes, X, Y y finalmente el origen. Durante cuatro ciclos avanza tres unidades en X y conserva Y en 2150. En 6040 puede volver a avanzar en Y. En Unicorn se ejecutó 10138h con solo la celda indicada y se verificaron los cuatro pasos horizontales y dos libres. Para esta ruta se reubicaron los datos en el segmento 1ED7h cargado por 1092Ch. En los 1024 desplazamientos de 32 × 32 unidades contiguas a la esquina, la zona bloqueada tiene exactamente 24 × 24 unidades. DS:A5FEh separa las máscaras vecinas en 13 muestras, de modo que solapan tres de ocho unidades. Se comprobaron también los 256 elementos de cada una de las cuatro máscaras de DS:A1B2h a DS:A4B2h. La nueva prueba `corner` exige las posiciones y la detección en los 46 ciclos.
* En el ciclo 44 Meta-Borg 16 giraba a cero en el port y a 509 en DOS. 28DBh guarda el rumbo al jugador en +0Eh antes de ajustar la posición al destino y el ataque lo reutiliza. Al ejecutar 4AC0h con el pivote 6208,2894 y origen 6221,2614 se obtiene 509, mientras que con el origen corregido 6208,2624 se obtiene cero. Se reutiliza ahora la diferencia anterior al ajuste. Los 46 ciclos de Meta-Borg y los 46 del Seeker ya coinciden en los campos del seguimiento.

Quedan sin acreditar las rutas con puertas a medio abrir, cambios de altura, oclusiones variables, reacción al ruido y baja o regeneración bajo fuego. Para cerrar la generalización faltan pares de trazas por familia con aperturas parciales y jugador en movimiento. Los bloques de 325 ciclos se midieron con el jugador inmóvil. Las discrepancias concretas de TR-003 de evasión, ritmo y consumo de tiradas quedan resueltas en los encuentros reproducidos.

## Generador y persistencia TRSV3

AA8Ah lee las palabras del contador BIOS en 046Ch y 046Eh. 7D24h fuerza a uno el bit bajo de la semilla. 7B78h calcula el producto sin signo por `006D002D` módulo 2³² y devuelve los 16 bits altos. El port conserva la semilla reproducible 1993 de TR-003 para partidas nuevas. Las pruebas diferenciales reconstruyen la semilla propia de cada captura con el estado DS:4F90h tras 512 productos y comprueban las 512 palabras de la cola antes de reproducir. La posición se obtiene de DS:4F88h en bytes y el remanente en palabras de DS:4F8Ch.

El código anterior generaba una secuencia lineal. La primera diferencia aparece en la extracción 512. La inicialización recibe 1024 bytes y genera 512 palabras. Cuando se agotan, 7C38h vuelve a dividir por dos el contador y 7C43h rellena solo 256 palabras. AX conserva la última generada al retornar. Si W1 es la primera palabra generada, la salida comienza con W1 a W511, W768, W513 a W768, W257 a W511 y W1024. [rules.py](../../tools/tr004/ai/rules.py) ejecutó 1024 extracciones del código DOS en Unicorn y verificó cada resultado. [save](../../tests/save.cpp) contrasta 1536 extracciones con una tabla lineal independiente y restaura antes de las posiciones 512, 513, 769 y 1024.

La palabra de 32 bits de TRSV3 en el desplazamiento 28 sigue ocupando cuatro bytes. Los residuos históricos son impares porque tanto la semilla como el multiplicador lo son. TRSV1, TRSV2 y los TRSV3 impares mantienen la continuación lineal. Para partidas nuevas la palabra par contiene el número de extracciones desplazado una posición a la izquierda. Al cargar se reconstruye el estado sin serializar la cola. Esta representación reinicia el índice tras 2³¹ extracciones y presupone la semilla fija para las partidas nuevas. Un lector anterior a TR-004 interpretaría ese índice par como un residuo, por lo que la continuación de una partida nueva exige la versión actual. Las ramas TRSV3 históricas `branch.sav` y `branch.before.sav` conservaron exactamente sus bytes tras lectura y reescritura en otro destino. Los contadores aéreos reutilizan campos de animación dentro de sus rangos TRSV3. En el Seeker que acaba de colisionar, la fase de la explosión se guarda en el contador de recarga a partir de uno. El valor cero conserva la altura histórica sin fase independiente. Se verifica la restauración de ambas variantes durante el efecto. Los índices cíclicos quedan acotados y un paso de vuelo histórico fuera de 1 a 16 se reinicia.

## Dificultad y dominio entero

Se recorrió la imagen de código privada desde 0E70h hasta la base de datos 16D70h buscando la dirección directa 3A6Ch. Las 21 apariciones corresponden a tres escrituras en las instrucciones 596Fh, 5975h, 597Bh y a 18 operandos de prueba. Se contrastó la operación sobre los registros reales del bloque en Unicorn. El valor probado es el anterior a la suma al inventario o marcador.

| Concepto | Direcciones de los dos operandos | Dominio de entrada |
|---|---|---|
| Cartuchos | 1C61, 1C6A | 1 a 5 |
| Balas | 1C94, 1C9D | 10 a 30 |
| Dispersión | 1CC4, 1CCD | 0 a 3 antes de incrementar |
| Conmoción | 1CF5, 1CFE | 0 a 1 antes de incrementar |
| Alto explosivo | 1D26, 1D2F | 0 a 1 antes de incrementar |
| Salud | 1D70, 1D79 | 5, 10, 25 |
| Reparación | 1DDA, 1DE3 | 5, 10, 25 |
| Puntos de enemigo | 273F, 2749 | 25, 50, 100, 250, 500, 1000, 5000 |
| Umbral del botín | 3A17, 3A20 | 5 por número de planta, de 5 a 160 |

Normal escribe 0 y omite los dos desplazamientos. Easy escribe 1 y Hard escribe 3. En ambos casos se cumplen las máscaras 1 y 3 y se aplica SHL seguido de SHR lógico. Para una palabra sin signo de n bits el resultado es x módulo 2ⁿ⁻¹. Los puntos usan EAX de 32 bits y los demás operandos AX o CX de 16. Ninguna entrada alcanzable tiene activo el bit superior. El máximo de 5000 se toma de la tabla de enemigos, antes de añadirlo al total. Una puntuación acumulada elevada no entra en estos desplazamientos.

Pasaron **237 casos alcanzables** de los tres selectores y **187 controles** de frontera y selector 2. Al probar exactamente 2ⁿ⁻¹ con selector 1 o 3 se obtiene cero y al probar el máximo se conserva la mitad inferior. El selector 2 divide entre dos y ninguno de los tres menús observados lo escribe.

En el primer grupo de planta 32, Easy y Normal compartieron 2C366787 y terminaron con salud 97. Hard partió de EDD72127 y acabó con 89. Para separar el efecto de la semilla se lanzaron tres procesos independientes en paralelo con E, O y H. Las tres colas coincidieron, con estado inicial de ensayo 69F627C5. Eliminado solo el byte del selector, coincidieron los 110 registros, las 512 palabras y las 64 celdas. La salud final fue 100, las zonas quedaron en 60, 52, 53, 103, 60, 28, 75, 40, 58, 90 y el cursor llegó a 78. El port reprodujo 47/47 ciclos por selector. Este contraste complementa [las recogidas de planta 1](combat3.md).

No se identificaron más operandos directos del selector en inicialización de enemigos y objetos, daño, defensa, precisión, regeneración, progresión o final de campaña. La búsqueda de operandos directos no excluye alias mediante registros, copias a estructuras o código fuera de la imagen inspeccionada. No se recorrieron los 32 mapas dentro de DOS con cada selector y semilla idéntica. La ausencia de diferencias demostrada se limita a estas operaciones y ventanas.

## Reproducción local

El ensayo CTest `encounters` usa solo el juego, la copia de datos y constantes de las trazas. Repite los siete aislados en los tres modos nativos, 975 ciclos en total, además de los tres casos de población. Para reproducir las mediciones de laboratorio se requieren las sondas privadas de TR-003, el volcado desempaquetado de TR-001 y la copia de trabajo de TR-004. Los comandos se dan para zsh en macOS, con SDL3 de Homebrew y el árbol de compilación CPU local.

```sh
cmake -S . -B build/ai4 -DCMAKE_BUILD_TYPE=Release -DVORTEX_ENABLE_GPU=OFF -DTR_TEST_DATA_DIR="$PWD/research/tr004/original"
cmake --build build/ai4 --target tr_tests --parallel 3
TR_V1_PATH="$PWD/research/tr2/v1.sav" TR_V2_PATH="$PWD/research/tr3/v2.sav" TR_V3_PATH="$PWD/research/camp3/branch.sav" ctest --test-dir build/ai4 -R 'encounters|save|game$|fidelity|campaign|normal|hard' --output-on-failure
research/env/bin/python tools/tr004/ai/rules.py
out=research/tr004/ai
mkdir -p "$out"
libs=build/ai4/_deps/vortex-build/src/vortex
clang++ -std=c++17 -Isrc -I../VortexEngine/include -I/opt/homebrew/include -L/opt/homebrew/lib -L"$libs" -O2 tools/tr004/ai/replay.cpp build/ai4/librampage.a -lvortex_cpu -lvortex_presentation_sdl -framework CoreGraphics -framework QuartzCore -lSDL3 -o "$out/replay"
python3 tools/tr004/ai/compare.py {0..6}osolo {0..6}o 6e 6h
python3 tools/tr004/ai/compare.py 6epair 6opair 6hpair
python3 tools/tr004/ai/compare.py 4ogroup 5ogroup 5ogroup952 6ogroup 6ogroup910 6ogroup926 5owatch
```

[trace.py](../../tools/tr004/ai/trace.py) toma las mismas etiquetas para generar nuevas capturas en las carpetas de diagnóstico. Deben conservarse las anteriores por separado porque una nueva ejecución usa el reloj BIOS del momento y sustituye los archivos de la etiqueta. Para la prueba emparejada se pasan únicamente `6epair 6opair 6hpair` en la misma invocación. [compare.py](../../tools/tr004/ai/compare.py) comprueba que las colas sean iguales antes de comparar selectores. El archivo `research/tr004/ai/<etiqueta>/compare.csv` mantiene pares DOS y RE por ciclo, incluidos los estados posteriores al contacto.
