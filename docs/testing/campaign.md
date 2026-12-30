# Recorrido automatizado de la campaña

[tests/campaign.cpp](../../tests/campaign.cpp) comprueba las 32 plantas de la instalación original con las tres dificultades del port. Cada recorrido empieza con una nueva partida, atraviesa tres guardados y cargas, y termina cuando el juego reconoce la destrucción del Meta-Node. Se ejecuta sin dispositivo gráfico ni sonoro.

## Reproducción

Ejecutar desde el directorio del proyecto con las dependencias de la [guía de compilación](../build.md).

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON -DTR_TEST_DATA_DIR="$HOME/Desktop/RAMPAGE"
cmake --build build/release --target tr_tests --parallel
ctest --test-dir build/release -V -R '^(levels|campaign|normal|hard|session)$' --no-tests=error
```

Para aislar una pasada, ejecutar uno de estos comandos.

```sh
build/release/tr_tests campaign "$HOME/Desktop/RAMPAGE"
build/release/tr_tests normal "$HOME/Desktop/RAMPAGE"
build/release/tr_tests hard "$HOME/Desktop/RAMPAGE"
```

La primera línea indica la dificultad. Cada línea de planta registra el estado antes de dirigirse a la salida, incluidas las piezas como máscara de bits y la tarjeta local. Una excepción indica la planta y la posición del bloqueo. El ejecutable de pruebas devuelve un error si falla cualquier condición.

## Acciones y comprobaciones

El conductor conoce los mapas, la posición de cada actor y su estado. Durante la partida envía exclusivamente `Input` mediante `Game::tick` y restaura guardados con la API pública. No altera el inventario, la salud, el daño, las posiciones, las puertas, los enemigos ni la progresión. La selección de dificultad se hace al construir la partida. Se verifica en cada paso que se conserva y que la invulnerabilidad y la munición ilimitada siguen desactivadas.

1. Se comprueba el [censo de GAME.MIF e INF](../fidelity/placements.md). Las 10 430 posiciones iniciales, sus identificadores y categorías deben corresponderse con las colocaciones de las 32 plantas. Hay pruebas de recuento por identificador y para los 303 destruibles.
2. Una búsqueda en anchura exclusiva del ejecutable de pruebas selecciona rutas hacia suministros, objetivos y ascensores. Consulta los escalones del mapa y evita el centro de celdas diagonales y los obstáculos fijos. El juego resuelve el movimiento real y los contactos, incluidos los enemigos. El piloto compensa la asimetría del producto con signo con entradas digitales. Una celda positiva requiere doce subpasos (8 × 74 + 2 × 49 + 2 × 39), una negativa catorce (−11 × 75 + 3 × 19), divididos entre seis. Si un enemigo bloquea el paso, combate o espera antes de reintentar. Cada movimiento debe acabar a menos de 0,002 celdas del centro esperado. Se usa la puerta y se espera a que el juego permita el paso.
3. El conductor busca una Uzi en 2, una SPAS en 4 y un AK-47 en 6. Antes de completar el V-TEC limita los disparos a siete celdas para interrumpir las ráfagas cercanas y conservar munición. Con el V-TEC amplía ese alcance a quince celdas frente a los guardias. Comprueba la visibilidad y los segmentos de Vortex, apunta al actor y suelta el gatillo entre disparos. Al montar el V-TEC selecciona la potencia por pulsaciones, espera la recarga y lleva la reserva hasta al menos 800 unidades cuando despeja la zona antes de la última planta. En la planta 32 reserva 900 unidades y abre fuego desde el pasillo de (32,46), fuera del radio de activación del Meta-Node. Cuando al jefe le quedan menos de 100 puntos, se acerca hasta situarse a trece celdas o menos para reanudar el fuego. Esta táctica aprovecha el alcance de la simulación actual y falta contrastarla en DOS. El jugador debe haber sufrido daño y conservar salud al terminar.
4. En 4 se intenta bajar sin tarjeta para comprobar el bloqueo. Se recogen tarjetas para las 20 plantas que las contienen. En 14 se usa el ascensor de (18,66) para llegar a la tarjeta y la pieza 13 de la planta 15. Se vuelve a 14 y se baja por (84,65) hasta la pieza 14 de la otra zona. Se comprueba la conservación de ambas tarjetas, el conjunto de las 14 piezas y el total de 33 cambios de planta.
5. Se guarda y carga en 4, en 15 antes de volver a 14 y al entrar en 32. El recorrido principal prosigue desde el guardado. Otra instancia, que ha conservado el estado previo a la carga, recibe las mismas entradas durante 600 subpasos de simulación. Se comparan byte a byte los guardados nativos de ambas instancias inmediatamente después de cargar y de nuevo al cabo de esos 600 pasos. Esto cubre las plantas persistentes y el estado del generador de números aleatorios. Los archivos temporales se eliminan al salir.
6. La planta 32 debe contener un Meta-Node vivo. Se comprueban disparos e impactos nuevos del V-TEC en esa planta, el uso de 200 W, la destrucción de un único Meta-Node y la condición de victoria del juego. [tests/session.cpp](../../tests/session.cpp) usa el mismo recorrido Easy y restaura una rama previa al disparo final para comprobar tanto la victoria como la muerte.

## Evidencia local de TR-005

Se actualizó solo la estrategia del piloto. Espera identificación positiva, pasa al candidato siguiente tras tres tentativas fallidas, exige centrado antes de retirarse y reanuda el recorrido con 800 unidades de energía en lugar de 950 antes de la última planta. En la planta 32 se mantienen las 900 unidades. Los tres recorridos completan 8 093 celdas, 260 usos de puerta, 33 transiciones y 216 331 subpasos. Hubo 2 345 disparos y 103 eventos de daño. Al final quedan salud 23 y protección 33. Se contabilizan 147 disparos en la planta 32 con el jefe en −40. Se comprueba la igualdad de las tres continuaciones en 9 429, 67 296 y 201 253 y 600 pasos después de cada una. Los tres selectores se conservan. Se trata de la misma semilla de diagnóstico y el mismo guion. Véase [el desglose del consumo aleatorio](../fidelity/random5.md).

## Evidencia local de TR-004

En Easy, Normal y Hard se completaron 7 963 celdas, 260 usos de puerta, 33 transiciones, 253 585 subpasos y 2 546 disparos. Se registraron 77 eventos de daño, salud final 70, armadura 49 y salud del jefe −35 tras 95 disparos en la planta 32. Las tres continuaciones se verificaron en 9 411, 65 807 y 243 607. En cada caso se exige igualdad de bytes al restaurar y después de otros 600 subpasos. El piloto interrumpe la espera de recarga si lo atacan. Se conservan las comprobaciones de campaña y el acceso por ascensor, sin modificar la simulación para las pruebas. [La comparación de dificultad](../fidelity/ai4.md) distingue los selectores y las tiradas DOS.

## Evidencia local de TR-003

Se repitió la ruta tras la corrección del paso entero de los enemigos y la comparación de la columna de impacto en cinco barridos DOS. Los valores proceden del registro Release. El conductor comprueba el selector de dificultad y el resultado del combate. Las restauraciones corresponden a los pasos 8 958, 59 445 y 218 503. Una vez en la planta 32 se aprovecha una línea de tiro desde (32,46) y se avanza a distancia de remate. El conductor solo emite las entradas de juego y usa la API pública de guardado y carga.

| Dificultad | Pasos de simulación | Celdas de ruta | Usos de puerta | Cambios de planta | Disparos | Salud final | Armadura final |
|---|---:|---:|---:|---:|---:|---:|---:|
| Easy | 229045 | 7745 | 255 | 33 | 2313 | 49 | 66 |
| Normal | 229045 | 7745 | 255 | 33 | 2313 | 49 | 66 |
| Hard | 229045 | 7745 | 255 | 33 | 2313 | 49 | 66 |

Se registraron 40 pasos con descenso de salud o armadura. El conductor no tuvo que salir a cubierto. El Meta-Node terminó con −20 puntos. La prueba independiente de sesión usa un guardado de ese encuentro para verificar las ramas de victoria y muerte.

En la pasada Easy se contaron los disparos e impactos por arma y las bajas registradas por familia. Los impactos de 0FA6 cuentan enemigos, incluso cuando la defensa absorbe el disparo. Se excluyen los elementos destruibles de escenario según 505B. La campaña ejercita cinco de las ocho armas mediante disparo. Las pruebas específicas de armas y enemigos se encuentran en [tests/fidelity.cpp](../../tests/fidelity.cpp).

| Arma | Disparos | Impactos |
|---|---:|---:|
| Beretta | 46 | 46 |
| Uzi | 268 | 247 |
| M-16 | 0 | 0 |
| AK-47 | 589 | 588 |
| SPAS-12 | 46 | 46 |
| HK-95 | 0 | 0 |
| M-30 | 0 | 0 |
| V-TEC | 1364 | 1343 |

| Familia | Bajas |
|---|---:|
| Skimmer | 97 |
| Seeker | 306 |
| T-800 | 3 |
| CSM-101 | 6 |
| Meta-Borg | 327 |
| Meta-Guard | 54 |
| Meta-Node | 1 |

La ruta Easy retiró de las colocaciones iniciales cuatro armas, 26 suministros de munición, dos de salud, doce de reparación, veinte tarjetas y catorce piezas distintas. Estos datos se obtuvieron observando el estado de cada planta al terminar y excluyen la munición generada durante el combate.

Las cifras de salud, disparos y tiempo son resultados observados. Las pruebas exigen el resultado funcional y admiten variación de esos contadores. El recorrido idéntico acredita que la dificultad se conserva y que en la simulación probada no se observaron diferencias en esta ruta. La [comparación independiente en DOS](../fidelity/combat3.md) cubre los tres selectores, las dos primeras recogidas de munición y un disparo. Queda por demostrar si existen más efectos de la dificultad en DOS. La prueba no mide la dificultad percibida por una persona, el manejo de teclado o ratón, el rendimiento gráfico, la reproducción audiovisual ni las rutas opcionales.
