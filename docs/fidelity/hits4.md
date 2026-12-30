# TR-004 · P1-10 · Selección e impacto

**Prioridad P1. Abierta.** En los cinco barridos conservados se alcanzan 470/470 decisiones binarias al alinear el instante de dibujo y la pose del actor observado. Con la misma fase y la IA libre se obtienen 462/470. En el comparador antiguo, que avanza 60 pasos por 18 pulsos y lee inmediatamente después de cambiar la orientación, el resultado baja de 450 a 439. La comparación con la misma pose aísla la selección. No acredita por sí sola el comportamiento de una campaña.

## Recuperación de los veinte casos

La [investigación de TR-003](combat3.md) corrigió el rechazo por transparencia, de 405 a 450 coincidencias, y dejó los archivos de los cinco actores. Se volvió a ejecutar el código previo añadiendo al registro la pose de cada actor. Los seis campos originales coinciden fila a fila con las 470 líneas de `research/tr3/aim2.log`. Las muestras proceden de `research/tr3/sweep{2..6}/dos/READ.RAW`. Se descartan 16 pulsos de preparación. El índice j empieza en la interrupción 866 y acaba en la 959.

| Serie | Planta | Jugador X,Y | Rumbo base | Actor y dirección DS | Objetivo X,Y | Distancia al jugador |
|---|---:|---|---:|---|---|---:|
| 2 | 13 | 6976,4416 | 128 | T800 · 134Ah | 7488,4416 | 512 |
| 3 | 13 | 9024,3264 | 256 | CSM101 · 111Ah | 9024,2752 | 512 |
| 4 | 24 | 6848,5696 | 128 | MBORG · 155Eh | 7360,5696 | 512 |
| 5 | 24 | 6208,2880 | 256 | MGUARD · 11C2h | 6208,2368 | 512 |
| 6 | 32 | 6208,6976 | 256 | MNODE · 157Ah | 6208,6464 | 512 |

Todos los barridos usan el arma de inicio sin disparar. Las repeticiones registran Beretta, máscara 1 en DS 0F90h. La sonda previa no guardó esa palabra ni el inventario de todos los actores presentes. En los veinte fallos se alternan el actor indicado y ningún objetivo, sin sustitución por un tercero. Las distancias están en unidades de 1/128 de celda y los ángulos en 1/512 de vuelta. El ojo es el pivote empleado al dibujar. D/A son la distancia y el ángulo registrados por DOS desde el actor hacia el ojo. La columna de rumbo distingue la entrada del último dibujo. CFA indica nombre sin extensión y fotograma de base cero. T8006, CSM1016, MGUARD6 y MNODE2 designan ataque en estas tomas. Los ficheros acabados en 1 designan el banco frontal de reposo o marcha.

| Serie/j | Rumbo entrada→dibujo | Ojo X,Y | D/A | CFA DOS | CFA TR-003 | Bordes X DOS | Selección DOS/TR-003 |
|---|---|---|---|---|---|---|---|
| 2/14 | 113→112 | 6961,4412 | 528/383 | T8001·2 | T8006·6 | 169–209 | ∅/T800 |
| 2/15 | 113→113 | 6961,4413 | 527/383 | T8001·2 | T8006·6 | 167–207 | ∅/T800 |
| 2/16 | 114→113 | 6961,4413 | 527/383 | T8001·2 | T8006·9 | 167–207 | ∅/T800 |
| 2/17 | 114→114 | 6961,4413 | 527/383 | T8001·2 | T8006·8 | 165–205 | ∅/T800 |
| 2/18 | 115→114 | 6961,4413 | 527/383 | T8001·2 | T8006·8 | 165–205 | ∅/T800 |
| 2/65 | 138→138 | 6961,4417 | 527/384 | T8001·2 | T8001·7 | 120–160 | ∅/T800 |
| 2/69 | 140→140 | 6961,4418 | 527/384 | T8006·6 | T8001·9 | 105–168 | T800/∅ |
| 2/70 | 141→140 | 6961,4418 | 527/384 | T8006·6 | T8001·10 | 105–168 | T800/∅ |
| 2/71 | 141→141 | 6961,4418 | 527/384 | T8006·9 | T8001·3 | 102–166 | T800/∅ |
| 2/72 | 142→141 | 6961,4418 | 527/384 | T8006·9 | T8001·3 | 102–166 | T800/∅ |
| 2/73 | 142→142 | 6961,4418 | 527/384 | T8006·9 | T8001·4 | 100–164 | T800/∅ |
| 2/74 | 143→142 | 6961,4418 | 527/384 | T8006·9 | T8001·5 | 100–164 | T800/∅ |
| 2/75 | 143→143 | 6961,4418 | 527/384 | T8006·8 | T8001·5 | 98–162 | T800/∅ |
| 2/76 | 144→143 | 6961,4418 | 527/384 | T8006·8 | T8001·6 | 98–162 | T800/∅ |
| 3/25 | 246→246 | 9021,3278 | 526/511 | CSM1016·9 | CSM1016·9 | 159–196 | CSM101/∅ |
| 3/55 | 261→261 | 9024,3278 | 526/0 | CSM1011·2 | CSM1011·8 | 138–160 | ∅/CSM101 |
| 5/60 | 264→263 | 6209,2894 | 526/0 | MGUARD6·7 | MGUARD1·3 | 130–160 | ∅/MGUARD |
| 5/61 | 264→263 | 6209,2894 | 526/0 | MGUARD6·7 | MGUARD1·4 | 130–160 | ∅/MGUARD |
| 6/80 | 274→273 | 6210,6990 | 526/0 | MNODE2·2 | MNODE2·4 | 91–161 | MNODE/∅ |
| 6/81 | 274→273 | 6210,6990 | 526/0 | MNODE2·2 | MNODE2·4 | 91–161 | MNODE/∅ |

**Primeras diferencias observables**

- En 2/14–18 el port anticipa el ataque, con anchura de 208 unidades frente a 132 del banco de reposo. El dibujo de DOS cambia en 19. En 2/69–76 ocurre lo contrario. La segunda ráfaga vuelve a ensanchar el objetivo en DOS, mientras el port ya está en reposo. La sonda de TR-003 no guardó el estado aleatorio de los barridos antiguos. Una repetición DOS de las mismas entradas sin fijar semilla perdió también la segunda ráfaga.
- En 2/65 y 3/55 el borde derecho coincide con 160. El extremo no pertenece al rectángulo. En 3/25 el ángulo coincide, pero DOS usa el ojo X=9021 del dibujo precedente y el límite izquierdo 159. Con el pivote recalculado antes de tiempo y el centro anterior, la adquisición se pierde.
- En 5/60–61 se lee todavía la última proyección a 263 con MGUARD6 de 99 unidades. TR-003 usa ya MGUARD1 de 115. La diferencia de pose y el borde exclusivo producen dos positivos falsos.
- En 6/80–81 DOS aún muestra el rumbo 273. La lectura inmediata usa 274, que desplaza fuera de la columna central el extremo derecho de MNODE2.

## Regla recuperada

Una sonda en la ranura de retorno de llamada DS 8B6Ch, libre al instalarla, registra los datos de proyección dentro de D39Fh. INT 1Ch copia también la elección final de DS 1014h. Las doce ejecuciones abarcan cinco repeticiones de las posiciones originales y siete con ambas coordenadas desplazadas. En **552/552 dibujos distintos** coinciden los cuatro enteros izquierda, arriba, ancho y alto con el cálculo independiente de [compare.py](../../tools/tr004/hits/compare.py). Esa comprobación usa los tamaños CFA de GLOBAL.BSA y la tabla del volcado antiguo. Las 94 lecturas de cada serie contienen sólo 46 dibujos del actor y varios valores repetidos.

1. B089h dibuja antes de actualizar el pivote con B609h. B12Ch espera dos pulsos de BIOS. La interrupción escribe el nuevo rumbo y lee el último resultado ya producido. Las primeras proyecciones observables están en j=3 para la planta 13 y j=2 para 24 y 32. El comparador actualizado conserva el resultado hasta el siguiente dibujo y avanza seis subpasos por ciclo.
2. El rumbo de DOS se cuantiza a 512 posiciones. El desplazamiento del ojo usa la palabra alta con signo de 30 por el seno y el coseno a media vuelta. A142h suma por separado los productos con signo truncados hacia abajo tras duplicar el desplazamiento. Para el eje lateral, la negación de −32768 se limita a 32767. ED22h divide con truncamiento hacia cero.
3. B2D5h divide los límites inclusivos de 319 y 199. El centro es (159,99), la focal 160 y la columna de selección 160. D229h–D315h escalan las dimensiones enteras antes de proyectarlas, con altura de 3/4 para T800 y CSM101 y escala de 3/2 para MNODE. Se proyecta el anclaje por separado. Los ajustes verticales de 2659h se comparten entre escena y puntería. La pantalla ancha conserva el FOV lógico de la prueba de disparo.
4. D1E5h exige estrictamente izquierda < 160 < izquierda + anchura. Los bordes se determinan por los CFA y su orientación. La caja de movimiento no define el blanco. 51F6h conserva la preferencia por el enemigo en pie ante un caído. 5256h copia la mitad central ya compuesta. En 380Bh sólo cuentan los cambios de índice previamente distinto de cero, con límite estricto del byte bajo de altura desplazado dos bits. Un fondo que atraviesa una columna transparente puede quedar sin cambios.

[El adaptador del port](../../src/simulation/target.cpp) usa las interfaces públicas `GridProjection::project`, `sourceTexel`, `coverageEdge`, `world::aim` y la visibilidad de Vortex. La proyección lógica no depende del fotograma presentado ni lee la GPU. Las pruebas ejercitan la arista exclusiva, el píxel transparente, la pared, un blanco próximo y otro lejano en ambos órdenes. La máscara de oclusión parcial todavía compara opacidades del primer plano y el objetivo. Queda por recuperar el efecto de varios planos, píxeles opacos del mismo color, recorte vertical extremo, jambas, decorado no destruible y cambios de color por efectos.

## Resultados y controles independientes

| Actor | TR-003 | TR-004 a 60/18 | Fase BIOS con IA libre | Fase BIOS y CFA del actor observado |
|---|---:|---:|---:|---:|
| T800 | 80 | 82 | 86 | 94 |
| CSM101 | 92 | 92 | 94 | 94 |
| MBORG | 94 | 90 | 94 | 94 |
| MGUARD | 92 | 89 | 94 | 94 |
| MNODE | 92 | 86 | 94 | 94 |
| Total sobre 470 | 450 | 439 | 462 | 470 |

El comparador antiguo se conserva y se imprime por separado. La regresión con IA libre admite un máximo de ocho errores con la fase de BIOS en la serie original y catorce en la reserva. También se exige cero errores con fase y CFA sincronizados. La prueba restaura el estado del actor tras consultar la pose de referencia, antes de actualizar el mundo. Ningún código de simulación recibe índices de la muestra o intervalos aceptables.

| Serie | Posición de reserva | Fase BIOS /94 | Fase y CFA /94 |
|---|---|---:|---:|
| 2 | 7015,4397 | 94 | 94 |
| 3 | 9055,3219 | 94 | 94 |
| 4 | 6735,5677 | 88 | 94 |
| 4 | 6810,5677 | 94 | 94 |
| 5 | 6239,2900 | 94 | 94 |
| 6 | 6239,6920 | 86 | 86 |
| 6 | 6239,7043 | 94 | 94 |
| Total sobre 658 | | 644 | 650 |

Las siete series usan ángulos de entrada idénticos y otras posiciones en los mismos mapas, sin haber intervenido en la recuperación de la fórmula de proyección. Los seis desacuerdos de la primera reserva MBORG desaparecen al fijar su CFA. Los ocho de MNODE se explican por otro actor que atraviesa el campo. La primera serie de esa posición no recogió su semilla. Una repetición con el mismo resultado de DS 1014h en los 94 pulsos registró el estado de DS 4F90h y el cursor 4F88h. Otra con estado diferente registró una decisión de navegación distinta.

### Cruce en la planta 32

Con estado inicial 36B8CE7Dh, MGUARD 16AEh escoge (6208,6720). El primer paso que el port impedía en j=78 iba de (6306,6829) a (6294,6815), a unas 37 unidades del Seeker en (6259,6803). En j=84–91 DOS elige al MGUARD en lugar del MNODE. Con BA99C7DFh el mismo MGUARD elige (6464,6976), dispara allí y deja libre la columna. Los estados de arranque se recuperan a partir de la cola de 512 palabras y su primera lectura. En ambos casos se comprueban **46/46 familias seleccionadas**, incluidos los Seeker, con IA libre y sin suministrar poses.

En 2538h y 254Bh las entidades móviles se retiran de MAP1. En 3574h se activa A1B1h para el desplazamiento de enemigos. 10138h prueba el avance y las componentes por separado. 102CAh omite la llamada a través de 8B7Ch y 10357h llama a 107D0h para las nueve celdas del mapa, sin comprobar cilindros de otras entidades. 35E0h compara con la mitad de cada componente solicitada. El port deja de bloquear el paso de la IA por solapamiento con el jugador o los enemigos. El cambio no altera la prueba del jugador avanzando contra un actor.

Se ensayó la ruta de un MGUARD desde (6592,6976) hasta (5952,6976). Se colocó otro en X=6464, el jugador en X=6208 y un Seeker en X=6336. El último se fijó cada pulso en una ejecución y quedó libre en otra. La abscisa del MGUARD pasa de 6466 a 6448 en j=14–16 y de 6214 a 6196 en j=42–44. Se detiene en 5952 en j=72. Las dos ejecuciones y la regresión nativa coinciden en los 36 ciclos de posición de cada recorrido. Son pruebas de diagnóstico con condiciones iniciales impuestas. Las campañas conservan sus condiciones originales.

## Selección y daño de las ocho armas

En la copia de diagnóstico de la planta 13 se concedieron las armas y piezas, se protegió al jugador y se fijó inicialmente en 2000 la salud del T800 134Ah. Se mantuvo la posición de la serie 2 y el rumbo 128. Se activaron las armas por teclado en bloques de 84 pulsos con Enter sostenido cuatro pulsos. Se registraron puntero, banderas, salud, contadores por arma y palabras de la cola aleatoria. La prueba nativa de la primera bala reproduce la palabra disponible en el momento de disparar. No intenta simular el consumo de toda la secuencia con una única semilla.

| Arma | Primera palabra disponible | Primer disparo DOS / port | Pérdida de salud DOS / port |
|---|---:|---|---:|
| Beretta | 29069 | T800 / T800 | 0 / 0 |
| Uzi | 19482 | T800 / T800 | 0 / 0 |
| M-16 | 40382 | T800 / T800 | 21 / 21 |
| AK-47 | 64228 | T800 / T800 | 24 / 24 |
| SPAS-12 | 30771 | T800 / T800 | 34 / 34 |
| HK-95 | 53830 | T800 / T800 | 30 / 30 |
| M-30, granada inicial | 53451 | T800 / T800 | 8 / 8 |
| V-TEC, potencia 100 | 44352 | T800 / T800 | 55 / 55 |

La defensa del T800 es 45. La potencia fija de V-TEC evita la tirada de daño. Los demás disparos usan extremos inclusivos. El acierto suma aunque la defensa absorba todo el daño. Hubo doce disparos DOS con diez aciertos. La segunda bala Uzi acertó sin atravesar la defensa en ambos programas. En 16F5h la primera bala usa la selección previa, en 1704h se recalcula por 380Bh y en 1707h las adicionales pueden tomar ya otro resultado.

### Rechazo después de una herida

El HK-95 perdía 30, 0, 0 y 47 puntos de salud en el blanco DOS, frente a 30, 11, 11 y 47 en la primera prueba del port. El objetivo permanecía en la misma posición. El análisis nuevo identifica la primera divergencia en la elección del disparo adicional. Si el impacto atraviesa la defensa, 3992h reserva un efecto en 4B37h, 39A4h carga el recurso de DS 876Eh y 10A80h lo coloca en la posición del actor. En las 32 plantas el ítem de INF 40 corresponde a SPARK01.DFA, de 15×10 y dos fotogramas. En 39ABh la granada sustituye el recurso por su propio efecto.

Las sondas de seguimiento registraron el mismo estado tras impactos de Uzi, M-16, AK y SPAS. DS 8970h contiene 20A2h, el primer registro del grupo de efectos, mientras DS 1B20h conserva el puntero 134Ah del T800. En 51F6h la ruta de efectos evita reemplazar el propietario y en 5256h se vuelve a copiar la columna con la altura de la chispa. DS 2926h baja a 3 y el límite de 380Bh es 3 >> 2, igual a cero. Ni una columna sin cambios puede pasar la comparación estricta. DS 1014h queda en cero. Las dos ejecuciones diagnósticas de columna se interrumpieron al cambiar al HK-95 por un error de segmento de DOSBox-X. Se utilizaron únicamente los bloques previos completos. La toma `shot7` con los contadores de las ocho armas sí terminó. La atribución de los dos fallos del HK-95 a la chispa usa el recorrido de código común y la altura del mismo recurso a la misma distancia.

El port lee el tamaño y el número de imágenes del DFA. Tras decidir profundidad y paredes, proyecta los límites de la chispa sobre la columna y aplica la comparación estricta durante la herida. El estado ya conservado en TRSV3 alcanza hasta el segundo fotograma incluido. No se añade un efecto visual ni un sistema de partículas. La prueba `weaponSelection` reproduce las doce elecciones y pérdidas de salud al suministrar la palabra disponible en el instante de cada disparo. El HK-95 pasa a 30, 0, 0 y 47. Los dos rechazos correctos se distinguen de los diez aciertos. Una prueba independiente de guardado y carga a los subpasos 1, 6, 7 y 12 de una ráfaga HK-95 coincidió en los cuatro casos hasta el subpaso 24, con cuatro disparos, dos aciertos y 1923 puntos restantes. Los registros locales son `restore.cpp` y `restore.log`.

**Límite para el cierre.** La corrección cubre la pose de herida y el límite nulo. Hay que contrastar directamente los índices de color y las posiciones del efecto en blancos que se muevan, estén ya en ráfaga, se transformen o mueran, también con granadas, oclusiones múltiples y alturas de efecto mayores. Una traza sincronizada de DS 285Eh y los 200 índices de la columna final del segmento 6694h permitiría comprobar esos casos. En las cinco tomas antiguas falta el estado de la cola aleatoria para exigir que las poses se reproduzcan solas.

## Reproducción

```sh
ctest --test-dir build/hits4 -R '^fidelity$' -V
python3 tools/tr004/hits/compare.py
python3 tools/tr004/hits/trace.py rerun4_-38
```

La prueba C++ sólo necesita los datos originales. Las herramientas de investigación leen los archivos privados de TR-003 y TR-004, las sondas residentes, el volcado `research/run1/GAME.RAW` y `research/tr004/original`. La última orden ensambla una sonda con Clang y repite DOSBox-X en otra carpeta, sin sobrescribir las evidencias. Cada repetición puede partir de otro reloj BIOS. Los registros aceptados están en `research/tr004/hits`. Se usaron `rerun*` para proyección, `overlap6_-56`, `guard1_6_-56` y `guard6_-56` para el actor interpuesto, `cross1_6_0` y `cross2_6_0` para las dos rutas de colisión, `shot7` para daño y los bloques completos de `flash` y `flash4` para las chispas. Se rechazaron las tomas que no alcanzaron la planta, que carecían del actor o que terminaron antes del registro completo.
