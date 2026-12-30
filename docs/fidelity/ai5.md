# TR-005 · P1-08 · Encuentros

**RESOLVED AND VERIFIED** para los criterios de la [matriz](../known-issues.md). Las trazas [TR-004](ai4.md) conservan los 650/650 ciclos de referencia. El cierre se apoya además en 16 recorridos nuevos del ejecutable comercial y 119 pruebas con estado preparado. Cada trayectoria se inicia una vez. Los enemigos, sus decisiones y la cola aleatoria evolucionan sin reinyectar resultados del original.

## Evolución libre en el juego comercial

La sonda de INT 1Ch captura el segmento de datos, MAP1, FLOR y las 512 palabras de la cola. A partir del pulso 866 lee cada dos pulsos las 100 fichas de 28 bytes, el pivote del jugador, el estado del generador, la protección, la salud y los 64 candidatos de destino. El jugador empieza junto a la familia indicada, con las demás familias de esa planta presentes. En movimiento la sonda mantiene teclas de avance y giro. Al port se suministra la trayectoria medida del jugador para aislar IA de la física del conductor. La posición de los enemigos no se reajusta. Termina en la primera baja del jugador o en 160 ciclos.

| Familia central | Planta | Semilla fija / móvil de BIOS | Ciclos fija / móvil | Registros fija / móvil | Pivotes distintos en movimiento |
|---|---:|---|---|---|---:|
| Skimmer | 4 | 1548321 / 1564671 | 160 / 160 | 800 / 841 | 37 |
| Seeker | 4 | 1541129 / 1544971 | 160 / 160 | 640 / 489 | 10 |
| T-800 | 13 | 1539857 / 1563397 | 160 / 160 | 2400 / 2112 | 37 |
| Infiltrator | 13 | 1548321 / 1564671 | 160 / 160 | 1920 / 1835 | 37 |
| Meta-Borg | 24 | 1542405 / 1567417 | 160 / 160 | 1760 / 1826 | 38 |
| Meta-Guard | 24 | 1538417 / 1563397 | 134 / 95 | 2010 / 1495 | 38 |
| Meta-Node | 32 | 1538417 / 1567257 | 101 / 71 | 1919 / 1342 | 38 |

Coinciden 11.449/11.449 registros con jugador quieto y 9.940/9.940 con desplazamiento. Hay 174 y 203 ataques o contactos respectivamente, contando todos los participantes. Los recuentos se agrupan por encuentro, no por el tipo de cada figurante. En cada caso se contrasta primero el registro DOS completo con la ejecución aislada de 2944h y 26EFh. La comparación con el port usa el estado observable normalizado descrito más abajo.

**Audición.** En la planta 24 se interpuso una pared en (48,21). Dos lanzamientos con semilla 1560829 y los mismos 512 valores iniciales difieren en el gatillo. En el ciclo 43 el contador de disparos pasa de 0 a 1 y las balas de 643 a 642. La cola avanza de una a tres extracciones por 5140h y 5187h. Con el control silencioso conserva 643 y una extracción. Las 100 fichas de los dos procesos DOS son idénticas en las 161 lecturas, incluida la inicial. Coinciden con el port los 4.800 registros activos posteriores. 28B5h comprueba proximidad y visión sin leer el ruido del arma. Los controles de las siete familias repiten el contraste en un recinto cerrado. Evitar el consumo de la chispa al fallar podía cambiar una decisión posterior y simular una reacción auditiva.

Total libre de 2.321 ciclos y 26.189/26.189 registros. Para Seeker se empleó la toma móvil original de esta iteración, `1run`. Una toma adicional, `1walk`, se descartó en la comprobación previa del reloj. En 8 de 882 registros la distancia o el rumbo al jugador calculados por el propio código DOS con el pivote leído no reproducen la ficha capturada. En el ciclo 4 el Seeker mide 290 y el pivote muestreado da 276. No se fuerza la alineación con estados de actores ni se suma esa toma a los aciertos.

## Estado preparado y evolución independiente

Se ejecutan las rutinas x86 de la imagen privada con Unicorn y el código de producción del port en un ejecutable de prueba. Los controladores audiovisuales quedan fuera del intérprete. Se conserva la reserva del efecto, su consumo aleatorio y el orden de los actores. El ensayo aísla la lógica con música DOS desactivada. No reproduce agotamiento simultáneo de los 30 huecos de efectos. Los siete mapas de prueba poblados usan la planta de cada fila anterior con sus 100 fichas. Para cada familia hay también 16 situaciones controladas sobre esas plantas, con uno o cuatro enemigos.

* `room`, `hall`, `corner`, `outer` y `diagonal` cubren sala, pasillo, giros, esquinas y oclusión.
* `near` y `flank` pasan por aproximación corta, 1920 unidades, fuera de radio, lateral, detrás y reactivación.
* `door` recorre las fases 0 a 7 en ambos sentidos, cierre y reapertura. `steps` cambia altura del ojo, escalones y volumen elevado. `props` retira un obstáculo destructible de 45 puntos en el ciclo 15.
* `noise` y `silent` contrastan disparo sin blanco y silencio. `mob` pone cuatro unidades en el mismo frente con una cola común.
* `fire` y `action` aplican impactos por 38BFh, incluidos absorción, penetración, ataque en curso, transformación, caída, regeneración y muerte. El daño se suministra a ambas versiones tras la selección. La precisión del apuntado se estudia en P1-10.
* `long` dura 640 ciclos. La serie poblada dura 160 y las demás 120. Los ensayos prolongados conservan hasta los ciclos posteriores a la derrota para comprobar el procedimiento. La aplicación normal detiene la partida al morir.

| Familia central | Ciclos hasta fin de juego | Registros hasta fin | Registros con enemigo vivo | Ataques o contactos | Giros | Extracciones | Registros incluyendo estrés |
|---|---:|---:|---:|---:|---:|---:|---:|
| Skimmer | 2600 | 3600 | 3398 | 41 | 1249 | 2095 | 3600 |
| Seeker | 2600 | 3440 | 1831 | 15 | 38 | 48 | 3440 |
| T-800 | 2600 | 5200 | 5087 | 147 | 286 | 919 | 5200 |
| Infiltrator | 2600 | 4720 | 4607 | 137 | 270 | 879 | 4720 |
| Meta-Borg | 2600 | 4560 | 4447 | 184 | 298 | 1112 | 4560 |
| Meta-Guard | 2436 | 5036 | 4821 | 190 | 356 | 1209 | 5200 |
| Meta-Node | 2223 | 4599 | 4322 | 167 | 356 | 663 | 5840 |
| Total | 17.659 | 31.155 | 28.513 | 881 | 2853 | 6925 | 32.560 |

Coincidencia de 31.155/31.155 antes del corte, más 1.405/1.405 en 541 ciclos de estrés. El total de 18.200 ciclos no se suma al de recorridos libres. La semilla de cada familia es `(0x51417 + 0x1081 * familia) | 1`, numerando de cero a seis, con una palabra ya leída por el menú.

## Primeras divergencias y correcciones

| Observación | Causa y corrección verificada |
|---|---|
| T-800 en movimiento, ciclo 7, actor 40. Permanecía en (8256,5568) y la reconstrucción avanzaba a (8254,5553). | 25D7h usa la celda del pivote anterior publicada por D613h. La percepción 28B5h ya usa el pivote actual. Mantener la cuadrícula anterior mejora la repetición DOS de 1239 a 2112 de 2112. |
| Seeker junto al borde, ciclo 3. El actor 11 intentaba ir a (832,704) y gastaba una palabra. | 29CBh conserva en AX las columnas omitidas y escribe las filas acortadas seguidas. 35FEh lee ocho columnas por fila. Se preserva ese orden y se comprueban los límites del mapa. Resultado 489/489. |
| Skimmer en sala, ciclo 2. Rumbo 31 frente a 95. | 2C67h cambia el rumbo actual y conserva la consigna previa en +12h. 3527h gira un cuarto del error con signo. El vuelo y la edad del impacto usan campos independientes. |
| Primer fotograma lateral y último de ráfaga. | 3BD5h fija banco y espejo antes de girar. Al liberar el estado de ráfaga puede girar ese mismo ciclo. La llegada adopta el destino sin otro ensayo de colisión. |
| Apertura parcial y cierre con pérdida de visión. | 2B41h y 1094Fh usan la tabla escalada de alturas. La fase visible inicial es 3 al 100 % y 2 al 200 %. 2944h sólo invalida por cambio de celda, puerta observada o bit 0800h. 103A4h abre ante contacto B0 de un enemigo terrestre y acepta ese paso. |
| Cinco celdas de munición de planta 4 dejaban pasar la vista. | 2B2Fh deja en AL el índice del flat. 2B41h lo compara con el tipo B aunque el indicador sólido esté desactivado. Se consulta el ocupante vigente. Se verifican 40.000/40.000 celdas de cuatro mapas y 512/512 casos de indicadores e índices. |
| Impacto en ciclo 12 durante transformación. | 27FBh da prioridad a transformar incluso por debajo de cero. 3A6Dh termina el banco, inicia la caída y 3763h reanuda desde el fotograma alcanzado. Se respeta la última extracción del efecto letal y el daño de actores posteriores en el mismo ciclo. |

## Alcance y reproducción

Cada JSONL contiene las dos series, entradas, flags originales y llamadas de interés. Se compara el índice ordenado, XYZ y diferencias sucesivas, destino, rumbo, vida, activación, voz, percepción, transformación, estado efectivo, banco y fotograma CFA, espejo direccional, temporizadores, vuelo y ataque por actor. Se comparan salud, diez zonas, puntuación, contador y estado del generador por ciclo. Con destino X nulo se ignora su Y obsoleta. La transformación tiene prioridad sobre el bit de ataque anterior. Tras la muerte sólo se contrastan identidad, baja y contacto, pues la explosión tiene otra ficha. El primer fallo por actor guarda ciclo, estado anterior, esperado, real, operación candidata, consecuencia y comprobación sugerida. La causa se comprueba en el código original.

Se han probado los criterios pendientes y existen regresiones en `tests/encounters.cpp` y `tests/fidelity.cpp`. Queda una limitación de cobertura sin discrepancia observada en esa batería. El DOS identifica la última puerta proyectada en 8ADAh. El port sigue la puerta más próxima de la ventana al decidir si invalida la cuadrícula. Un plano con varias puertas animadas simultáneamente podría cambiar cuál se toma en cuenta. Los ensayos de una puerta no acreditan el orden del renderizador en ese caso.

Desde la raíz, con los datos privados de TR-001 a TR-005 y DOSBox-X, se preparan las copias con `capture.py`. Los nombres de captura utilizados son `0` a `6`, `5floor`, `6floor`, `0walk`, `1run`, `2walk` a `6walk`, `5audit` y `5mute`. Los dos últimos se lanzan juntos para compartir semilla. Una carga incompleta de ascensor con contador distinto de 100 se descarta antes de comparar. El comparador privado usa acceso de diagnóstico a la simulación sin cambiar la visibilidad de la API del juego.

```sh
cmake -S . -B build/ai5 -DCMAKE_BUILD_TYPE=Release -DVORTEX_ENABLE_GPU=OFF -DTR_TEST_DATA_DIR="$PWD/research/tr005/original"
zsh tools/tr005/ai/build.zsh
export PYTHONDONTWRITEBYTECODE=1
research/env/bin/python tools/tr005/ai/history.py
research/env/bin/python tools/tr005/ai/cells.py
research/env/bin/python tools/tr005/ai/pairs.py
research/env/bin/python tools/tr005/ai/live.py 0 1 2 3 4 5 6 0walk 1run 2walk 3walk 4walk 5walk 6walk 5audit 5mute
python3 tools/tr005/ai/report.py
python3 tools/tr005/ai/hash.py
```
