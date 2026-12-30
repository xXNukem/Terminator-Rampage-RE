# TR-002 · Simulación y reglas de campaña

Las referencias de código usan la [imagen DOS desempaquetada en memoria](sequences.md). Los datos y capturas no se distribuyen. Los ensayos de movimiento se ejecutaron con DOSBox-X en una instalación de trabajo, core normal, 30 000 ciclos fijos. El programa nativo no ejecuta código DOS.

## Medición de entradas

La sonda local PROBE.COM engancha INT 1Ch y conserva el vector anterior. Busca la firma de Beretta en DS:3420 y toma 180 registros de diez palabras little-endian desde el pulso 780. Las direcciones son 81E2, 81E6, 81EC, 0F9C, 1018, 101A, 81F4, 0E49, 0151 y 6A91. El último campo del segundo ensayo procede del segmento indicado por DS:9618, desplazamiento 1C26, celda (19,28). Los [identificadores de las trazas](../fidelity/geometry.md) permiten distinguir las dos pruebas. Se suministran estados de teclas en la copia de emulación. Estas medidas describen el bucle DOS en esa configuración y no establecen una frecuencia universal.

| Prueba | Teclas DOS por pulso BIOS, intervalos semiabiertos | Observación |
|---|---|---|
| A | Arriba 810–842, abajo 842–862, izquierda 862–895, Intro 895–936 | X pasa de 2097 a 2342 en saltos de 49. Retrocede en saltos de 50. Al girar, el ángulo pasa de 128 a 486, módulo 512. Intro mantenido consume una bala, de 643 a 642. Estados MUZ 1, 2, 0 en 897, 899 y 901 |
| B | Arriba 810–935, Ctrl 810–830, Intro 830–845, espacio 850–870 | Pasos de 74 hasta 2319, espera ante la puerta. En 832 se abre y se avanza a 2368. En 834 se dispara. B231, B431, B631, B831, BA31, BC31, BE31 de 832 a 844. BF31 en 854. B031 de nuevo en 868 |

MHDR sitúa el pivote inicial en (16,5, 28,5). Se confirmó el ojo en Z = 60 y el desplazamiento de 15/128 al girar. Las rutinas 18FF–1A0F usan pasos de 50 o 75 al correr, combinados con laterales de 20 o 40 sin normalizar. La aritmética fija en 10577 explica la diferencia de un entero según el signo. En la traza, 49 y 50 cada dos pulsos de 18,2065 Hz equivalen a 3,485 y 3,556 celdas/s. El port de TR-002 usaba 60 pasos/s. La [simulación actual](../fidelity/movement.md) divide cada ciclo de dos pulsos en seis pasos y permite elegir entre la suma de ejes de DOS y la velocidad uniforme. Sin inercia de traslación observada. La aceleración de las flechas de giro usa 2, 4, 4, 8, 8, 8, 8 unidades de ángulo y luego la media 12 de la alternancia 16 y 8. El ratón mantiene giro continuo. El ciclo nativo de seis pasos aproxima las llamadas DOS, medidas entre uno y dos pulsos. La interpolación solo cambia la presentación.

Las puertas se activan al apuntar. 15DB compara los límites de la proyección con la columna 160 y exige una anchura de 160. El port aproxima esa selección por dirección, distancia de 1,65 celdas al centro y recorrido libre. DA50 usa vecindad de dos celdas y no una espera fija de cuatro segundos. Se abre desde la primera fase. Los actores capaces de activar puertas se aproximan a los que usan el bit 80h en 354D. El modelo nativo retiene una puerta ante un ocupante. Quedan sin medir bloqueos y reaperturas para cada orientación. La lectura de 10489 y 1051D respalda la media vuelta de salida del ascensor. La posición se conserva si es válida y se busca una celda contigua en caso contrario. La tarjeta queda en el estado de planta, una aproximación al máximo alcanzado y el bit alto de 0F79.

## Armas

Los registros en DS:3420 avanzan 55h bytes. 4F71–513F consulta los campos de munición, modo y sonido. 7C56 usa un límite superior exclusivo y 5051 incrementa el extremo superior antes de llamar. Las cifras de duración son las del port, en pasos de 1/60 s. La última columna identifica la cobertura real de pruebas.

| ID, máscara | Arma | Reserva | Daño antes de defensa | MUZ activo + recarga | Elevar | Modo | Verificación |
|---|---|---|---|---:|---:|---|---|
| 0, 01h | Beretta | Balas | 20–50 | 18 | 30 | Semiautomático | Traza A, prueba y campaña |
| 1, 02h | Uzi | Balas | 30–60 | 12 | 30 | Automático, dos tiros por ciclo completo | Prueba y campaña |
| 2, 04h | M-16 | Balas | 25–75 | 18 | 42 | Conmutable | Prueba aislada |
| 3, 08h | AK-47 | Balas | 50–100 | 18 | 30 | Conmutable | Prueba y campaña |
| 4, 10h | SPAS-12 | Cartuchos | 60–90 | 30 + 24 | 30 | Semiautomático | Prueba y campaña |
| 5, 20h | HK-95 | Balas | 50–100 | 24 | 24 | Automático, cuatro tiros por ciclo completo | Prueba aislada |
| 6, 40h | M-30 | Tres reservas | 50–100, 75–150, 100–200 | 36 + 24 | 36 | Semiautomático | Prueba de las tres clases |
| 7, 80h | V-TEC | 1000 de energía | 50, 100, 150 o 200 | 12 | 24 | Conmutable | Prueba y campaña |

La primera descarga coincide con el gasto de una unidad o de la potencia elegida en el V-TEC. La rutina 529C repone 11 hasta 1000. El primer fotograma de MUZ es reposo. 3CA6–3E05 activa tiros adicionales de Uzi y HK mientras avanza la animación y controla las recargas de SPAS y M-30. El port conserva un modo por arma y una subida dependiente del CFA. La bajada del arma anterior y los tiempos exactos de encadenamiento quedan abiertos.

380B contrasta la columna VGA central con el objetivo. La tolerancia depende de píxeles coincidentes. El port usa la primera intersección Vortex con cilindros y obstáculos. No se reprodujo la comparación por píxel. 501D da un impacto inmediato al M-30. En 3992–39C5 se programa el efecto de granada si penetra. No se ha identificado una simulación independiente de ocho perdigones de SPAS ni de un proyectil M-30 con daño radial. Se conserva el tratamiento de proyectiles antiguos solo para una partida TRSV1 ya en vuelo. Las estadísticas 0FA6 contabilizan disparos e impactos sobre enemigos, aun si el blindaje resiste. Los objetos INF siguen otra rama, 505B–50FE. Se compara H con la tirada de un único impacto, sin acumular impactos débiles, y se encadena N y S si están disponibles. Quedan por contrastar el nuevo estado físico tras cambiar de imagen y la duración de cada efecto.

## Familias y daño

La tabla DS:2E3B tiene registros de 45 bytes. Son palabras en +15h, +17h, +1Bh y +1Dh para salud, defensa, umbral letal con signo y puntos. +1Fh..+23h dan daño, puntería, temporizador base y regeneración. 3C13 acepta tiradas de 0 a 100 inclusive que no superen la puntería. Se resta la defensa y solo se aplica el sobrante. Una salud igual a cero todavía admite acción. La muerte requiere caer estrictamente por debajo del umbral. Entre cero y ese umbral se puede rematar al caído. 3763–37C4 ejecuta dos incrementos por intervalo y comprueba el cruce por cero en ambos.

| Familia | Colocaciones | Salud | Defensa | Umbral | Daño al jugador | Puntería | Espera base | Regeneración cada N ciclos | Puntos | Implementación y límite |
|---|---:|---:|---:|---:|---|---:|---:|---:|---:|---|
| Skimmer | 392 | 25 | 20 | 0 | 30–49 | 50 | 3 | — | 25 | Dispara y se desplaza lateralmente. Altura y maniobra tras el tiro parciales |
| Seeker | 1007 | 50 | 15 | 0 | 50 | Contacto | 0 | — | 50 | Detona por debajo de una celda. Oscilación por tabla. Contacto tras obstáculos pendiente |
| T-800 | 375 | 100 | 45 | −50 | 30–49 | 45 | 8 | 20 | 100 | Ráfaga, caída y recuperación. Maniobras de evasión pendientes |
| Infiltrator | 321 | 100 | 40 | −50 | 30–49 | 40 | 8 | 20 | 250 | Cambia de aspecto bajo 50 sin reponer salud. Queda el orden respecto a la caída |
| Meta-Borg | 710 | 150 | 60 | −75 | 30–49 | 55 | 10 | 15 | 500 | Ráfaga, caída y recuperación. Ruta parcial |
| Meta-Guard | 320 | 200 | 75 | −100 | 40–59 | 65 | 12 | 10 | 1000 | Ráfaga, caída y recuperación. Ruta parcial |
| Meta-Node | 1 | 2000 | 145 | 0 | 35–74 | 75 | 14 | 5 | 5000 | Se mueve, dispara y regenera. Victoria al morir. Falta contraste dinámico del final DOS |

Las siete familias tienen escenarios aislados en fidelity y bajas en la [campaña](../testing/campaign.md). 4AA9 aproxima distancia con el eje mayor más un cuarto entero del menor. 28B5 consulta visibilidad, 2BAF dispara la voz una vez, 3763 gobierna esperas y 3B0C y 33FB establecen bucles distintos de tiro. El alcance máximo de actividad es 15 celdas y el de ataque a distancia es 8. 1016 toma un límite según configuración, 15 en la muestra. El port interrumpe la ráfaga al recibir daño, admite persecución directa y conserva brevemente el rumbo al perder visión. Falta traducir completamente el muestreo de destinos 35FE, las evasiones poco frecuentes y el comportamiento sin visión previa. No se ha demostrado una percepción auditiva adicional.

Las rutinas 38BF y 2714 aplican al Meta-Node el umbral normal de su registro. El V-TEC a 200 W resta 55 por impacto y el de 100 W no atraviesa la defensa. También pueden superarla algunas tiradas de M-30. No se encontró una comprobación exclusiva del arma para el jefe. La ruta comprobada reúne los 14 bits y usa el V-TEC. No se ha demostrado una victoria alternativa en DOS.

## Armadura, objetos y dificultad

En 4D79–4F23 se elige una zona con una tirada de 0 a 31. Los extremos superiores inclusivos son 1, 4, 7, 19, 21, 23, 25, 27, 29 y 31. Las protecciones fijas son 30, 20, 20, 45, 15, 15, 15, 15, 20 y 20. Si el daño alcanza la protección, el blindaje local pierde el exceso y solo la parte no cubierta llega a la salud. El indicador azul suma las diez zonas y divide por 32. Se verifican los máximos y el desbordamiento en game y fidelity.

La muestra nueva arranca con 100 de salud y las diez zonas completas, 643 balas, 46 cartuchos, 14 granadas de dispersión, 17 de concusión y 34 explosivas. Coinciden la traza, el HUD y las palabras en 0F9A–0FA4 de esta instalación. El arma equipada es la Beretta. En 1BCB–1FA9 se usa la celda actual. Las armas repetidas se conservan en el escenario. Se añaden 1–5 cartuchos, 10–30 balas, 1–4, 1–2 o 1–2 granadas. El port limita cada contador de munición a 65535 para evitar desbordamiento. Las curas son de 25, 10 o 5 y las reparaciones aplican esa ganancia a cada zona. Con salud o blindaje completos la ayuda correspondiente permanece. La tabla de [colocaciones](../fidelity/placements.md) incluye las 19 posiciones de 14 piezas distintas, 23 tarjetas, 918 recogibles, 303 elementos destructibles y la corrección de FMEDPAK en la planta 9. En 39FB–3A5E cada enemigo tiene una oportunidad al caer de dejar munición si el recurso y el espacio lo permiten.

596F, 5975 y 597B escriben 1, 0 y 3 en DS:3A6C. Las referencias examinadas de 1C61 a 1DE3 para objetos, 273F para puntos y 3A17 para botín ejecutan desplazamiento a la izquierda si se activa la máscara 1 y a la derecha si se activa la máscara 3. Con 1 y 3 se ejecutan ambos y con 0 ninguno. Los operandos observados caben sin pérdida. La simulación obtiene por ello los mismos valores para los tres modos. Se retiró el multiplicador de daño de TR-001. No se ha corroborado por observación dinámica en DOS la equivalencia completa entre dificultades. La semilla y el consumo de la cola de aleatorios tampoco tienen paridad demostrada. Se usa el multiplicador de 7B78 y la palabra alta con semilla fija para repetir las pruebas.

## Ampliación de TR-003

Véanse [trazas de dificultad y reglas de combate](../fidelity/combat3.md), [desembarcos y caída](../fidelity/world3.md) e [informe de la sesión](../TR-003.md). Los datos de TR-002 se conservan como referencia histórica.
