# TR-003 · Dificultad, IA y blanco del disparo

Se examinaron el programa cargado de la copia DOS del usuario y tres partidas independientes en DOSBox-X. Los números con sufijo h son hexadecimales. Los desplazamientos de instrucciones corresponden a la imagen desempaquetada de esta distribución. Las observaciones de una partida y la interpretación estática del programa se distinguen a continuación.

## P1-15 · Comparación de dificultades

### Experimento DOS

Se iniciaron tres procesos independientes en copias de trabajo, con núcleo normal, 30 000 ciclos fijos y salida SDL sin ventana. Cada copia ejecutó el juego con su propio menú de dificultad y partida nueva. Se usaron las teclas E, O y H. El byte de selección leído durante el juego confirmó cuál se aplicó en cada caso. Un programa residente asociado a INT 1Ch tomó 120 muestras desde el pulso 780 hasta el 899. Mantuvo activas las teclas de exploración 38h, 1Dh y 4Bh en la tabla de teclado del juego entre los pulsos 810 y 835 y Enter (1Ch) entre 854 y 884. Las entradas mueven al jugador lateralmente en la planta 1, recogiendo los dos FAMMO1 de (16,30) y (16,31) y disparando una vez. La sonda no escribió en el inventario, el generador aleatorio, la posición ni el selector de dificultad.

| Partida | DS 3A6Ch | Pulsos de ambas recogidas y disparo | Balas en cada estado | Salud | Aciertos |
|---|---:|---|---|---:|---:|
| Easy | 1 | 824, 830, 856 | 643 → 659 → 689 → 688 | 100 | 0 |
| Normal | 0 | 823, 829, 855 | 643 → 659 → 689 → 688 | 100 | 0 |
| Hard | 3 | 824, 830, 856 | 643 → 659 → 689 → 688 | 100 | 0 |

Las tres partidas pasaron de (2097,3648) a (2097,4048) en diez avances de 40 unidades con ángulo 128. El primer avance llegó un pulso antes en Normal. No se infiere un cambio de velocidad de ese desfase. El desplazamiento en la cola aleatoria (4F88h) progresó de 2 a 4, 6 y 10. Las dos primeras palabras disponibles fueron 12858 y 62810 en las tres ejecuciones. La rutina 7C56h toma un intervalo con extremo superior excluido, por lo que 10 + (12858 módulo 21) da 16 y 10 + (62810 módulo 21) da 30. Coinciden con ambas cantidades recogidas.

Como índice de evidencia, cada registro binario local de 3120 bytes contiene 120 filas de trece palabras little endian. Cada fila incluye DS 3A6Ch, 81E2h, 81E6h, 81ECh, 0F7Ah, 0F9Ch, 0FA6h, 0FA8h, 4F88h, 0F75h, 1014h y las palabras en 2 y 4 del segmento apuntado por 4F8Ah. Los registros y la sonda de investigación permanecen fuera del repositorio.

| Copia | SHA-256 de READ.RAW |
|---|---|
| Fe | `18de2e3a9a15b0ea12cd3d9dd636484a57ab72ff23f0eaa3965dda6c3797c210` |
| Fo | `00572400e5602487fe4cf02968bd5f602b650dc18d082398fe349730425a0186` |
| Fh | `bbf9aad3d65ae462c2811231d0528dd47b47f1b705306ff746eafad5b8253f64` |

### Análisis de instrucciones y alcance

En 596Fh, 5975h y 597Bh se escriben los valores 1, 0 y 3. Se encontraron nueve parejas de referencias directas de lectura al byte. Los desplazamientos de los operandos permiten localizarlas incluso cuando cambia el ancho del registro.

| Uso | Parejas de operandos en hexadecimal |
|---|---|
| Munición | 1C61/1C6A, 1C94/1C9D, 1CC4/1CCD, 1CF5/1CFE, 1D26/1D2F |
| Salud y reparación | 1D70/1D79, 1DDA/1DE3 |
| Puntos | 273F/2749 |
| Umbral de munición de un enemigo abatido | 3A17/3A20 |

Cada pareja desplaza el valor un bit a la izquierda si `bandera & 1` es distinto de cero, luego un bit a la derecha si `bandera & 3` es distinto de cero. TEST utiliza una máscara. En Easy y Hard ambas condiciones se cumplen. En Normal se omiten ambas operaciones. En el rango observado de los operandos no hay pérdida del bit superior al duplicar. Los puntos se operan en EAX y los suministros y umbral en palabras de 16 bits. El hipotético selector 2 aplicaría sólo la división, pero ninguna de las tres rutinas observadas escribe 2.

Se mantienen los valores comunes en la simulación. El [ensayo nativo](../../tests/fidelity.cpp) verifica ambas recogidas y un disparo en cada dificultad, con el generador nativo. Se comparan los resultados entre dificultades y el intervalo de munición. La semilla y el consumo de aleatoriedad pueden diferir de DOS. La [campaña](../testing/campaign.md) comprueba por separado la progresión completa. No se han descartado lecturas indirectas del selector ni se han repetido en DOS las tres campañas completas.

## P1-08 · Movimiento de enemigos

**Lectura del ejecutable.** En 2944h se mantienen la celda del jugador y una tabla de 64 entradas en 0D96h. La tabla describe una ventana de 8 por 8 posiciones, a intervalos de dos celdas, que comienza ocho celdas antes del jugador en cada eje. Hay recorte junto a los límites del mapa y se guardan datos de la última consulta para evitar reconstruirla sin necesidad.

En 35FEh se recorre la tabla en orden de filas. Entre los destinos visibles desde el actor se conservan los dos últimos que igualaron o redujeron la distancia al actor. La distancia aproximada en celdas es el mayor desplazamiento absoluto más la cuarta parte entera del menor. Si se ve al jugador, su celda se ofrece como destino inicial. Cuando existe una opción anterior, los dos bits inferiores de la siguiente palabra de 7C10h deciden si se usa. Se elige la anterior en tres de cuatro valores posibles. Se multiplica la celda por 128 y se añaden 64 para llegar al centro. En 36D5h hay otra selección para la evasión del Skimmer que excluye distancias inferiores a dos celdas.

El Skimmer reduce el error angular en una cuarta parte mientras excede 8 de las 512 unidades de giro (3527h). En 354Dh y 35E0h se contrasta el avance solicitado con el logrado. El movimiento de los robots terrestres se interrumpe cuando una componente del avance no alcanza la mitad. El Seeker persigue al jugador visible y la comprobación de proximidad en 2D7Ch usa un límite de 128 unidades. La orden de movimiento se borra al recibir un disparo antes de resolver la defensa (38D1h).

**Aplicación nativa.** [enemies.cpp](../../src/simulation/enemies.cpp) comparte las consultas de la ventana entre los actores que necesitan un destino durante el ciclo. Usa las pruebas de visibilidad y movimiento del juego sobre Vortex. La orden se conserva en `Actor::destination` y en la partida guardada. El [ensayo de desvío](../../tests/fidelity.cpp) coloca una pared entre un T-800 y el jugador, exige que el primer desplazamiento salga del eje bloqueado y comprueba la visibilidad desde ambos puntos hasta el destino. Después exige detección efectiva del jugador al rodear la pared.

**Límites.** Se usa una ventana calculada bajo demanda en cada ciclo, con exclusión de celdas fuera del mapa. La visibilidad a través de puertas y diagonales depende del modelo geométrico del port. Se contrastaron [siete encuentros DOS](encounters3.md) y se corrigieron el paso entero y el giro. Quedan diferencias de evasión, consumo de aleatoriedad y altura del Skimmer. No se ha comprobado una trayectoria idéntica a DOS paso por paso.

## P1-10 · Selección e impacto

**Lectura del ejecutable.** En 51F6h se decide qué registro conservar al cambiar el objeto de la columna central. Intervienen las banderas 1 y 1000h del actor y el registro anterior. En 5256h se borra un vector de 200 bytes en 285Eh y se copia desde el segmento de vídeo 6694h la mitad central de la altura proyectada. Se lee la columna 160, con un paso de 320 bytes por fila. En 380Bh se comprueban las banderas del actor y se cuenta cuántas muestras originales distintas de cero cambiaron al terminar la composición. El límite es la altura almacenada en 2926h desplazada dos bits a la derecha. Si el contador es inferior al límite se acepta el actor en 1014h. Las rutas de disparo en 4FEDh y siguientes distinguen el blanco elegido de la comprobación de objetos destruibles en 505Bh.

**Aplicación nativa.** [target.cpp](../../src/simulation/target.cpp) prepara una máscara de bits por fotograma a partir de los índices originales, con el cero transparente, para actores y objetos destruibles. Se comparte entre niveles y partidas que usan los mismos mapas. El fotograma, la orientación y el reflejo proceden de la [misma selección de pose](../../src/simulation/target.h) que usa la escena. La proyección lógica de disparo se mantiene a 320 por 200 con pivote de 15 unidades, distancia focal de 160 y plano cercano de 20 unidades. Los bordes y texeles se consultan mediante `vortex::sprites`. La identificación preliminar exige que el rectángulo proyectado contenga en su interior la columna central. La prueba de profundidad y paredes usa `vortex::world::aim`. Identificación y disparo consultan la misma función. No hay lectura de GPU ni dependencia del último fotograma presentado.

El ensayo de [fidelidad](../../tests/fidelity.cpp) usa los CFA reales del T-800 a tres celdas. A 32 unidades de la línea de fuego, la columna posterior transparente pertenece al rectángulo. A 55 unidades solo cabe en el lateral de 116 de ancho. Se comprueban identificación, impacto y anulación de ambos al interponer una pared.

**Límites.** Para la oclusión parcial se usa el solapamiento entre las máscaras del primer blanco interpuesto y el enemigo en pie. DOS compara índices de color después de componer la escena completa. Pueden diferir los solapamientos de varios actores, el decorado no destruible, dos píxeles opacos con el mismo índice, los bordes de puertas, el redondeo y la fase de animación. Estos casos requieren comparar el valor de 1014h y la columna DOS en situaciones concretas. El ensayo aislado de reglas sin datos gráficos conserva un sustituto geométrico. Las 32 plantas de GAME.MIF usan las máscaras originales.

### Contraste dinámico de la selección de blanco

La primera implementación de TR-003 exigía algún texel opaco en la columna. La prueba en DOS reveló intervalos de identificación más amplios. Al examinar las operaciones anteriores a 51F6h se localizó la causa. 10FEh inicializa la columna DS:8972h a 160. D1E5h–D223h exigen que quede estrictamente entre las coordenadas izquierda y derecha del rectángulo. El bit 1000h de DS:81ACh permite omitir la restricción vertical. 5256h toma la columna ya compuesta. En una zona transparente puede quedar visible el fondo. Si sigue sin cambiar, la prueba de 380Bh acepta el candidato. El port conserva la máscara para calcular el solapamiento parcial y elimina el rechazo general por transparencia. El límite mínimo de altura procede de la comparación estricta en 3860h.

Se repitieron los [cinco encuentros terrestres](encounters3.md) de las plantas 13, 24 y 32. Se sobreescribió exclusivamente para esta medición el rumbo del jugador en cada pulso desde 866 hasta 959, sumando al rumbo inicial el cociente entero del pulso relativo entre dos menos 22. Se contrastó DS:1014h con la dirección del actor en memoria, también cuando otro enemigo entró en la línea de tiro. El comparador nativo avanza 60 pasos por cada 18 pulsos modelados. Hay desfase respecto de la frecuencia BIOS, fase de dibujo y estado de ráfaga. No se disparó durante el barrido. Se mide el acierto de la selección binaria del actor elegido, incluidos los rechazos correctos.

| Familia | Registro DOS | Pulso relativo con blanco DOS, extremos incluidos | Antes del ajuste de rectángulo | Tras el ajuste |
|---|---|---|---:|---:|
| Terminator | 134Ah | 19–64 y 69–76 | 62/94 | 80/94 |
| Infiltrator | 111Ah | 25–54 | 79/94 | 92/94 |
| Meta-Borg | 155Eh | 24–57 | 82/94 | 94/94 |
| Meta-Guard | 11C2h | 30–59 | 92/94 | 92/94 |
| Meta-Node | 157Ah | 12–81 | 90/94 | 92/94 |
| Total | | | 405/470 | 450/470 |

La columna inicial es una variante intermedia de TR-003. El ejercicio de regresión `targetSweeps` reproduce la trayectoria angular y limita las diferencias separadamente por familia. Quedan 20 desacuerdos. Catorce corresponden al T-800, incluidos los ocho pulsos de una segunda adquisición cuando el original vuelve al sprite de ataque. Las muestras locales están en `research/tr3/sweep2` a `sweep6`. El comparador usa `aim.cpp`, con salidas `aim.log` y `aim2.log`.

## P1-11 · Cambio de arma y P2-05 · Soltar

En una copia de diagnóstico con núcleo normal a 30 000 ciclos, la sonda INT 1Ch tomó 180 muestras desde el pulso 780. Se habilitó la propiedad de las ocho armas en DS:0F92h en 808 y se simuló F2 en 810. La Beretta sigue activa en 0F90h mientras 1004h solicita la Uzi. Con la bandera 4, el contador 101Ah desciende por 3, 2, 1, 0 en los pulsos 811, 813, 815 y 817. El arma cambia a 2 en 819. La bandera 2 de subida se desactiva al llegar a 829. F4 durante la subida de M16 en 858 se ignoró. La traza local es `research/tr3/trace/switch.bin`. La prueba nativa de las ocho armas verifica la bajada inversa de UP, el cambio de identidad antes de subir y el final de la subida. El par observado dura aproximadamente 1,04 s en la sonda y 1 s en los diez ciclos nativos. Falta medir todas las cadencias absolutas.

El manual atribuye a D la acción de soltar. En la copia de prueba se introdujo el código 64h en 834 con la Uzi en reposo. 6A44h lo consumió al siguiente pulso. Entre 831 y 841 la propiedad siguió en FFh, el arma en 2, la solicitada en 2 y ambos contadores en cero. En 1432h–1495h se identifican las teclas de armas, acciones y modos, sin una rama equivalente para D. Tampoco se encontró una retirada correspondiente de 0F92h. La prueba de sesión envía D y confirma que se mantienen el arma y la máscara al guardar y volver a cargar. Se conserva el desplazamiento lateral con D. Falta excluir una condición especial para otro tipo de objeto o una pantalla distinta. Las pruebas experimentales no permiten generalizar a otras ediciones.
