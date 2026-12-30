# Censo de objetos y enemigos de GAME.MIF

La instalación analizada contiene **918 recogibles**, **3126 enemigos** y **6386 elementos de escenario** en las 32 plantas jugables. Los **303 destruibles** están incluidos en el escenario. Se contabilizan las posiciones iniciales, antes de recoger objetos, transformar enemigos o destruir elementos. Las cantidades de munición, salud y armadura por recogida son reglas del juego y quedan fuera de este censo.

## Método y contraste

Se leyeron los 32 pares de capas de 100 × 100 de [GAME.MIF y sus INF](../reverse-engineering/levels.md). El bloque adicional BAD tiene ambas capas a cero. Las coordenadas de las tablas son celdas (x,y) con origen en cero y orden lineal `x + 100*y`. El centro de cada celda añade 0,5 a ambas coordenadas. El orden numérico de los ejes es el del archivo, con independencia de la presentación en el radar.

- En `MAP1`, las 10 266 palabras `80xx` seleccionan la entrada `xx` en la lista local `@FLATS`. Aportan 3126 enemigos, 917 recogibles y 6223 elementos de escenario.
- En `FLOR`, 164 celdas tienen byte bajo distinto de cero. Para las 163 asociadas a un `MAP1` positivo con signo, se resta uno del índice y se obtiene escenario. En la planta 9, celda (58,53), `MAP1=D114h` es una diagonal y se usa el índice directo. La instrucción de la rutina de carga en `DD45h` del volcado de trabajo DOS distingue estos casos. El objeto es `FMEDPAK.IMG` (19). Restar uno siempre lo identificaría erróneamente como `FMEDKIT.IMG` (21). Su presencia en el mapa y la posibilidad de recogerlo desde el lado libre son cuestiones distintas.
- Cada entrada `@FLATS` puede llevar una directiva `*ITEM`. El índice local del gráfico y el identificador de objeto se leen por separado. El inventario por planta e identificador se contrastó con una segunda lectura independiente de los dos archivos y la salida de [loadLevels](../../src/simulation/levels.cpp). Los recuentos coincidieron en las 32 plantas, incluidos los seis recursos destruibles.
- La [prueba de campaña](../testing/campaign.md) compara en Easy, Normal y Hard la posición, el identificador y la categoría de cada actor nativo recién creado con sus datos de mapa. También verifica el recuento por identificador y el total de destruibles. No aparecen marcas de dificultad en estas referencias. El port inicializa las mismas colocaciones en las tres dificultades. Esta observación por sí sola no descarta que el programa DOS filtre o genere actores en tiempo de ejecución.

## Armas, suministros y acceso

Las 36 armas y los 548 suministros de munición suman 584 posiciones. Hay 292 objetos de salud y reparación, 23 tarjetas y 19 componentes. El port empieza con la Beretta. Para obtener el V-TEC se reúnen las piezas. Las columnas de primera y última planta indican los extremos del conjunto de posiciones encontradas.

| ID | Recurso | Objeto | Número | Primera | Última |
|---|---|---|---|---|---|
| 1 | FWEAPON1.IMG | Uzi 9 mm | 2 | 2 | 2 |
| 2 | FWEAPON2.IMG | M-16 | 5 | 4 | 10 |
| 3 | FWEAPON3.IMG | AK-47 | 9 | 6 | 12 |
| 4 | FWEAPON4.IMG | SPAS-12 | 11 | 4 | 23 |
| 5 | FWEAPON5.IMG | HK-95 | 4 | 16 | 23 |
| 6 | FWEAPON6.IMG | M-30 | 5 | 17 | 23 |
| 7 | FAMMO0.IMG | Cartuchos SPAS | 192 | 3 | 31 |
| 8 | FAMMO1.IMG | Munición compartida | 257 | 1 | 31 |
| 9 | FAMMO2.IMG | Granadas de dispersión | 37 | 17 | 31 |
| 10 | FAMMO3.IMG | Granadas de concusión | 36 | 17 | 31 |
| 11 | FAMMO4.IMG | Granadas de alto explosivo | 26 | 21 | 31 |
| 19 | FMEDPAK.IMG | Paquete médico | 60 | 2 | 31 |
| 20 | FREPPAK.IMG | Paquete de reparación | 68 | 2 | 31 |
| 21 | FMEDKIT.IMG | Kit médico | 46 | 1 | 31 |
| 22 | FREPKIT.IMG | Kit de reparación | 37 | 1 | 32 |
| 23 | FSTIM.IMG | Estimulante | 32 | 2 | 32 |
| 24 | FQUIKFIX.IMG | Arreglo rápido | 49 | 2 | 31 |
| 25 | FACCESS.IMG | Tarjeta de acceso | 23 | 4 | 23 |

La tabla de munición distingue SPAS, reserva compartida y los tres tipos del M-30. Los nombres se contrastaron con el [manual](../reverse-engineering/manual.md) y las cadenas de adquisición del volcado DOS a partir de `1A4A1h`.

### Armas y munición por planta

| Planta | Uzi | M-16 | AK-47 | SPAS | HK-95 | M-30 | Cartuchos | Común | Dispersión | Concusión | Explosivo | Suma |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 20 | 0 | 0 | 0 | 20 |
| 2 | 2 | 0 | 0 | 0 | 0 | 0 | 0 | 21 | 0 | 0 | 0 | 23 |
| 3 | 0 | 0 | 0 | 0 | 0 | 0 | 10 | 25 | 0 | 0 | 0 | 35 |
| 4 | 0 | 3 | 0 | 3 | 0 | 0 | 5 | 13 | 0 | 0 | 0 | 24 |
| 5 | 0 | 0 | 0 | 2 | 0 | 0 | 11 | 11 | 0 | 0 | 0 | 24 |
| 6 | 0 | 0 | 1 | 2 | 0 | 0 | 10 | 13 | 0 | 0 | 0 | 26 |
| 7 | 0 | 0 | 0 | 0 | 0 | 0 | 12 | 14 | 0 | 0 | 0 | 26 |
| 8 | 0 | 0 | 2 | 1 | 0 | 0 | 19 | 16 | 0 | 0 | 0 | 38 |
| 9 | 0 | 0 | 0 | 0 | 0 | 0 | 4 | 4 | 0 | 0 | 0 | 8 |
| 10 | 0 | 2 | 3 | 0 | 0 | 0 | 33 | 0 | 0 | 0 | 0 | 38 |
| 11 | 0 | 0 | 0 | 0 | 0 | 0 | 5 | 9 | 0 | 0 | 0 | 14 |
| 12 | 0 | 0 | 3 | 0 | 0 | 0 | 7 | 13 | 0 | 0 | 0 | 23 |
| 13 | 0 | 0 | 0 | 0 | 0 | 0 | 10 | 17 | 0 | 0 | 0 | 27 |
| 14 | 0 | 0 | 0 | 0 | 0 | 0 | 10 | 14 | 0 | 0 | 0 | 24 |
| 15 | 0 | 0 | 0 | 0 | 0 | 0 | 11 | 17 | 0 | 0 | 0 | 28 |
| 16 | 0 | 0 | 0 | 0 | 2 | 0 | 3 | 6 | 0 | 0 | 0 | 11 |
| 17 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 4 | 1 | 1 | 0 | 8 |
| 18 | 0 | 0 | 0 | 0 | 0 | 0 | 4 | 5 | 2 | 4 | 0 | 15 |
| 19 | 0 | 0 | 0 | 0 | 1 | 0 | 4 | 7 | 3 | 2 | 0 | 17 |
| 20 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 6 | 4 | 3 | 0 | 15 |
| 21 | 0 | 0 | 0 | 2 | 0 | 2 | 9 | 5 | 5 | 9 | 2 | 34 |
| 22 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 0 | 3 | 2 | 3 | 10 |
| 23 | 0 | 0 | 0 | 1 | 1 | 1 | 2 | 3 | 3 | 2 | 3 | 16 |
| 24 | 0 | 0 | 0 | 0 | 0 | 0 | 3 | 3 | 3 | 3 | 3 | 15 |
| 25 | 0 | 0 | 0 | 0 | 0 | 0 | 2 | 2 | 4 | 2 | 2 | 12 |
| 26 | 0 | 0 | 0 | 0 | 0 | 0 | 3 | 0 | 0 | 0 | 0 | 3 |
| 27 | 0 | 0 | 0 | 0 | 0 | 0 | 4 | 2 | 2 | 1 | 3 | 12 |
| 28 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 1 | 2 | 2 | 1 | 7 |
| 29 | 0 | 0 | 0 | 0 | 0 | 0 | 4 | 2 | 1 | 2 | 5 | 14 |
| 30 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 3 | 3 | 1 | 2 | 10 |
| 31 | 0 | 0 | 0 | 0 | 0 | 0 | 1 | 1 | 1 | 2 | 2 | 7 |
| 32 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| **Total** | 2 | 5 | 9 | 11 | 4 | 5 | 192 | 257 | 37 | 36 | 26 | 584 |

### Salud, armadura y objetivos por planta

Las columnas 19–24 siguen el orden de los identificadores de la tabla anterior. La última columna incluye las armas y la munición de la misma planta.

| Planta | 19 | 20 | 21 | 22 | 23 | 24 | Tarjetas | Piezas | Recogibles |
|---|---|---|---|---|---|---|---|---|---|
| 1 | 0 | 0 | 1 | 1 | 0 | 0 | 0 | 0 | 22 |
| 2 | 1 | 2 | 2 | 0 | 2 | 1 | 0 | 2 | 33 |
| 3 | 2 | 1 | 3 | 0 | 0 | 2 | 0 | 1 | 44 |
| 4 | 4 | 0 | 1 | 3 | 0 | 0 | 1 | 2 | 35 |
| 5 | 3 | 0 | 0 | 2 | 2 | 0 | 1 | 1 | 33 |
| 6 | 2 | 2 | 1 | 2 | 0 | 0 | 1 | 2 | 36 |
| 7 | 5 | 1 | 0 | 2 | 0 | 6 | 1 | 2 | 43 |
| 8 | 1 | 2 | 3 | 3 | 1 | 1 | 1 | 2 | 52 |
| 9 | 3 | 1 | 0 | 0 | 0 | 0 | 2 | 0 | 14 |
| 10 | 0 | 3 | 2 | 2 | 3 | 1 | 1 | 0 | 50 |
| 11 | 1 | 3 | 4 | 0 | 0 | 2 | 1 | 0 | 25 |
| 12 | 1 | 2 | 3 | 3 | 1 | 0 | 2 | 0 | 35 |
| 13 | 0 | 3 | 1 | 2 | 6 | 3 | 1 | 2 | 45 |
| 14 | 4 | 3 | 1 | 0 | 1 | 2 | 1 | 3 | 39 |
| 15 | 4 | 1 | 0 | 0 | 2 | 3 | 1 | 2 | 41 |
| 16 | 4 | 4 | 1 | 0 | 0 | 0 | 1 | 0 | 21 |
| 17 | 0 | 5 | 3 | 0 | 0 | 3 | 1 | 0 | 20 |
| 18 | 0 | 6 | 2 | 0 | 0 | 0 | 1 | 0 | 24 |
| 19 | 5 | 4 | 0 | 0 | 0 | 0 | 1 | 0 | 27 |
| 20 | 1 | 4 | 0 | 1 | 0 | 3 | 1 | 0 | 25 |
| 21 | 2 | 0 | 0 | 0 | 0 | 1 | 1 | 0 | 38 |
| 22 | 4 | 4 | 0 | 0 | 0 | 0 | 1 | 0 | 19 |
| 23 | 1 | 1 | 3 | 0 | 0 | 4 | 2 | 0 | 27 |
| 24 | 2 | 2 | 1 | 2 | 1 | 1 | 0 | 0 | 24 |
| 25 | 2 | 2 | 2 | 2 | 2 | 2 | 0 | 0 | 24 |
| 26 | 0 | 2 | 0 | 0 | 0 | 4 | 0 | 0 | 9 |
| 27 | 0 | 2 | 4 | 4 | 1 | 4 | 0 | 0 | 27 |
| 28 | 3 | 3 | 2 | 0 | 3 | 2 | 0 | 0 | 20 |
| 29 | 1 | 0 | 2 | 4 | 3 | 0 | 0 | 0 | 24 |
| 30 | 2 | 3 | 2 | 2 | 2 | 2 | 0 | 0 | 23 |
| 31 | 2 | 2 | 2 | 0 | 0 | 2 | 0 | 0 | 15 |
| 32 | 0 | 0 | 0 | 2 | 2 | 0 | 0 | 0 | 4 |
| **Total** | 60 | 68 | 46 | 37 | 32 | 49 | 23 | 19 | 918 |

### Tarjetas

La tarjeta usa el ID 25. Hay al menos una en cada planta de 4 a 23, incluidas dos en 9, 12 y 23. La [regla de acceso del port](../../src/simulation/game.cpp) exige una tarjeta local para bajar si la planta tiene colocaciones de este tipo. Una sola basta y el permiso se conserva al volver. El ascenso queda libre. La campaña prueba un rechazo en 4 y el retorno entre 14 y 15. La distribución, por sí sola, no demuestra que DOS aplique ese mismo criterio a cada ascensor.

| Planta | Celdas de FACCESS.IMG |
|---|---|
| 4 | (51,21) |
| 5 | (18,23) |
| 6 | (8,76) |
| 7 | (15,67) |
| 8 | (79,41) |
| 9 | (62,7) (80,53) |
| 10 | (44,53) |
| 11 | (62,88) |
| 12 | (45,45) (11,48) |
| 13 | (77,69) |
| 14 | (22,41) |
| 15 | (16,6) |
| 16 | (97,92) |
| 17 | (1,59) |
| 18 | (56,37) |
| 19 | (35,34) |
| 20 | (84,3) |
| 21 | (44,23) |
| 22 | (45,47) |
| 23 | (64,55) (52,88) |

### V-TEC

Los números de componente proceden de las cadenas de inventario entre `1A79Eh` y `1A8D0h` del volcado de trabajo DOS. Coinciden con el orden del [manual, pp. 21–23](../reverse-engineering/manual.md). El ID de colocación es 25 más el número de componente. El sufijo del archivo empieza en 00.

| N.º | ID | Recurso | Componente | Planta | Celdas |
|---|---|---|---|---|---|
| 1 | 26 | FVTEC00.IMG | Forward Reticule | 7 | (4,10) (62,28) |
| 2 | 27 | FVTEC01.IMG | Focusing Prism | 8 | (52,44) |
| 3 | 28 | FVTEC02.IMG | Tri-Carbium Barrel | 6 | (6,6) (64,40) |
| 4 | 29 | FVTEC03.IMG | Firing Actuator | 4 | (55,59) (19,71) |
| 5 | 30 | FVTEC04.IMG | M-16 Trigger | 3 | (54,72) |
| 6 | 31 | FVTEC05.IMG | Smartlink Interface | 5 | (91,97) |
| 7 | 32 | FVTEC06.IMG | Protonium Crystals | 13 | (42,8) |
| 8 | 33 | FVTEC07.IMG | Carbon Laser Pack | 8 | (12,77) |
| 9 | 34 | FVTEC08.IMG | Particle Phased Inducer | 13 | (90,19) |
| 10 | 35 | FVTEC09.IMG | Liquid Nitrogen Pump | 14 | (29,16) (56,60) |
| 11 | 36 | FVTEC10.IMG | Liquid Nitrogen | 14 | (22,58) |
| 12 | 37 | FVTEC11.IMG | Power Couplings | 2 | (46,6) (82,69) |
| 13 | 38 | FVTEC12.IMG | PlasmaGen | 15 | (51,27) |
| 14 | 39 | FVTEC13.IMG | Magnetic Shielding Array | 15 | (74,78) |

La primera pieza disponible es la n.º 12. Los duplicados afectan a los números 1, 3, 4, 10 y 12. En el port el orden es libre y el arma se completa al reunir las 14 identidades. En la ruta probada se recogen las piezas 13 y 14 por separado. El ascensor de (18,66) en 14 comunica con la zona de la tarjeta y la pieza 13 en 15. Se vuelve a 14 y se baja por (84,65) hasta la zona de la pieza 14 y la salida. El manual confirma que una pieza repetida no vuelve a abrir la pantalla de montaje.

## Enemigos por familia

Cada familia tiene un solo recurso inicial asignado por `*ITEM`. Se indican los nombres de las variantes CFA del archivo, sin contar como nuevas apariciones las orientaciones, transformaciones o fases de animación. En particular, los CSM-101 que se transforman durante el combate del port conservan el identificador de su familia original. Hay un único Meta-Node en (48,50) de la planta 32.

| ID | Familia | Recurso inicial | Variantes CFA | Número |
|---|---|---|---|---|
| 12 | Skimmer | SKIMMER.CFA | SKIMMER y SKIMMERX | 392 |
| 13 | Seeker | SEEKER.CFA | SEEKER y SEEKERX | 1007 |
| 14 | T-800 | T8001.CFA | T8001–7 | 375 |
| 15 | CSM-101 | CSM1011.CFA | CSM1011–6 y CSM101X1–7 | 321 |
| 16 | Meta-Borg | MBORG1.CFA | MBORG1–7 | 710 |
| 17 | Meta-Guard | MGUARD1.CFA | MGUARD1–7 | 320 |
| 18 | Meta-Node | MNODE1.CFA | MNODE1–5 | 1 |

| Planta | Skimmer | Seeker | T-800 | CSM-101 | Meta-Borg | Meta-Guard | Meta-Node | Suma |
|---|---|---|---|---|---|---|---|---|
| 1 | 49 | 51 | 0 | 0 | 0 | 0 | 0 | 100 |
| 2 | 56 | 43 | 0 | 0 | 0 | 0 | 0 | 99 |
| 3 | 45 | 36 | 0 | 17 | 0 | 0 | 0 | 98 |
| 4 | 38 | 39 | 0 | 23 | 0 | 0 | 0 | 100 |
| 5 | 31 | 42 | 0 | 27 | 0 | 0 | 0 | 100 |
| 6 | 23 | 35 | 0 | 41 | 0 | 0 | 0 | 99 |
| 7 | 14 | 32 | 0 | 54 | 0 | 0 | 0 | 100 |
| 8 | 0 | 30 | 35 | 35 | 0 | 0 | 0 | 100 |
| 9 | 0 | 100 | 0 | 0 | 0 | 0 | 0 | 100 |
| 10 | 0 | 54 | 36 | 0 | 0 | 0 | 0 | 90 |
| 11 | 18 | 0 | 22 | 35 | 0 | 0 | 0 | 75 |
| 12 | 8 | 26 | 0 | 66 | 0 | 0 | 0 | 100 |
| 13 | 0 | 40 | 37 | 23 | 0 | 0 | 0 | 100 |
| 14 | 0 | 50 | 50 | 0 | 0 | 0 | 0 | 100 |
| 15 | 0 | 45 | 55 | 0 | 0 | 0 | 0 | 100 |
| 16 | 0 | 30 | 30 | 0 | 40 | 0 | 0 | 100 |
| 17 | 0 | 50 | 25 | 0 | 25 | 0 | 0 | 100 |
| 18 | 0 | 10 | 45 | 0 | 35 | 0 | 0 | 90 |
| 19 | 0 | 10 | 40 | 0 | 40 | 0 | 0 | 90 |
| 20 | 0 | 55 | 0 | 0 | 45 | 0 | 0 | 100 |
| 21 | 10 | 35 | 0 | 0 | 50 | 0 | 0 | 95 |
| 22 | 15 | 35 | 0 | 0 | 50 | 0 | 0 | 100 |
| 23 | 0 | 30 | 0 | 0 | 60 | 0 | 0 | 90 |
| 24 | 0 | 10 | 0 | 0 | 45 | 45 | 0 | 100 |
| 25 | 0 | 40 | 0 | 0 | 60 | 0 | 0 | 100 |
| 26 | 0 | 25 | 0 | 0 | 75 | 0 | 0 | 100 |
| 27 | 0 | 15 | 0 | 0 | 85 | 0 | 0 | 100 |
| 28 | 0 | 0 | 0 | 0 | 100 | 0 | 0 | 100 |
| 29 | 50 | 0 | 0 | 0 | 0 | 50 | 0 | 100 |
| 30 | 25 | 0 | 0 | 0 | 0 | 75 | 0 | 100 |
| 31 | 10 | 0 | 0 | 0 | 0 | 90 | 0 | 100 |
| 32 | 0 | 39 | 0 | 0 | 0 | 60 | 1 | 100 |
| **Total** | 392 | 1007 | 375 | 321 | 710 | 320 | 1 | 3126 |

## Escenario destruible

Se cuentan las entradas colocadas sin `*ITEM` y con el parámetro `H` positivo. El valor `N` se resuelve en la lista local y cambia entre plantas. Se muestra el recurso al que apunta. La columna `S` indica el sonido declarado. El parámetro `F` vale 1 para SOFA01 y MISC012.

| Clave | Recurso | H | N resuelto | S | Número |
|---|---|---|---|---|---|
| M10 | MISC010.DFA | 50 | MISC10X.DFA | — | 20 |
| M11 | MISC011.DFA | 50 | MISC11X.DFA | — | 25 |
| M12 | MISC012.DFA | 70 | MISC12X.CFA | — | 2 |
| Sofá | SOFA01.IMG | 45 | SOFA01X.CFA | — | 79 |
| Estéreo | STERIO.DFA | 45 | STERIOAX.DFA | 29 | 27 |
| Cámara | VIDEOCM1.CFA | 20 | VIDEOX.CFA | 28 | 150 |

| Planta | M10 | M11 | M12 | Sofá | Estéreo | Cámara | Suma |
|---|---|---|---|---|---|---|---|
| 1 | 0 | 0 | 0 | 15 | 3 | 17 | 35 |
| 2 | 0 | 0 | 0 | 23 | 7 | 47 | 77 |
| 3 | 0 | 0 | 0 | 18 | 8 | 37 | 63 |
| 4 | 0 | 0 | 0 | 23 | 9 | 30 | 62 |
| 5 | 2 | 0 | 0 | 0 | 0 | 0 | 2 |
| 6 | 4 | 5 | 2 | 0 | 0 | 0 | 11 |
| 7 | 9 | 20 | 0 | 0 | 0 | 0 | 29 |
| 8 | 5 | 0 | 0 | 0 | 0 | 0 | 5 |
| 9 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 10 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 11 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 12 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 13 | 0 | 0 | 0 | 0 | 0 | 14 | 14 |
| 14 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 15 | 0 | 0 | 0 | 0 | 0 | 5 | 5 |
| 16 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 17 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 18 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 19 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 20 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 21 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 22 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 23 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 24 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 25 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 26 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 27 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 28 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 29 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 30 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 31 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 32 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| **Total** | 20 | 25 | 2 | 79 | 27 | 150 | 303 |

## Comprobación de posibles omisiones

Las 79 declaraciones locales de recogibles sin referencia se distribuyen entre munición (11) y salud o reparación (68). Todas las declaraciones locales de armas, tarjetas, componentes y enemigos tienen al menos una posición. Los identificadores 40–50 describen recursos auxiliares, incluidos efectos, identificadores de objetivo y proyectiles. Ninguna posición inicial de las dos capas selecciona esos identificadores. En la planta 32 hay cinco recursos MNODE distintos y referencias repetidas a MNODE4. Solo MNODE1 lleva el ID 18.

| ID sin colocar | Recurso | N.º de plantas que lo declaran sin usarlo |
|---|---|---|
| 7 | FAMMO0.IMG | 2 |
| 8 | FAMMO1.IMG | 3 |
| 9 | FAMMO2.IMG | 2 |
| 10 | FAMMO3.IMG | 2 |
| 11 | FAMMO4.IMG | 2 |
| 19 | FMEDPAK.IMG | 8 |
| 20 | FREPPAK.IMG | 6 |
| 21 | FMEDKIT.IMG | 10 |
| 22 | FREPKIT.IMG | 16 |
| 23 | FSTIM.IMG | 17 |
| 24 | FQUIKFIX.IMG | 12 |

## Munición generada durante la partida

El [adaptador de inventario](../../src/simulation/inventory.cpp) trata por separado la munición que pueden dejar los enemigos al caer. El código de la copia de trabajo DOS, en el intervalo `39FBh–3A5Eh`, da lugar a la siguiente correspondencia. El port comprueba una tirada de 0 a 99 menor o igual a cinco veces el número de planta, la presencia del recurso en el INF local y la disponibilidad de la celda. La munición generada se guarda con la planta y queda fuera de las 918 posiciones iniciales.

| Familia | ID de munición | Recurso |
|---|---|---|
| Skimmer | 8 | FAMMO1.IMG |
| Seeker | — | — |
| T-800 | 7 | FAMMO0.IMG |
| CSM-101 | 8 | FAMMO1.IMG |
| Meta-Borg | 10 | FAMMO3.IMG |
| Meta-Guard | 11 | FAMMO4.IMG |
| Meta-Node | — | — |

## Coordenadas adicionales

Las tablas anteriores contienen todas las ubicaciones de tarjetas y piezas. Los dos listados siguientes permiten comprobar el resto de las colocaciones de objetos por recurso y por celda.

<details>
<summary>Armas, munición, salud y reparación</summary>

| Planta | Recurso | Celdas |
|---|---|---|
| 1 | FAMMO1.IMG | (40,8) (21,10) (16,30) (16,31) (39,33) (40,33) (41,33) (41,34) (40,35) (41,36) (39,37) (60,45) (47,65) (51,65) (48,66) (51,67) (48,68) (50,68) (51,68) (8,76) |
| 1 | FMEDKIT.IMG | (14,29) |
| 1 | FREPKIT.IMG | (14,30) |
| 2 | FWEAPON1.IMG | (90,70) (16,81) |
| 2 | FAMMO1.IMG | (83,3) (13,8) (98,19) (45,21) (20,41) (46,42) (88,48) (51,63) (88,68) (89,68) (88,69) (88,71) (89,71) (15,81) (17,81) (16,82) (17,82) (15,84) (70,90) (30,93) (42,98) |
| 2 | FMEDPAK.IMG | (55,54) |
| 2 | FREPPAK.IMG | (52,54) (52,57) |
| 2 | FMEDKIT.IMG | (52,55) (55,55) |
| 2 | FSTIM.IMG | (46,8) (46,9) |
| 2 | FQUIKFIX.IMG | (54,57) |
| 3 | FAMMO0.IMG | (25,79) (25,80) (25,81) (25,82) (70,90) (71,90) (72,90) (70,91) (71,91) (72,91) |
| 3 | FAMMO1.IMG | (26,4) (43,21) (82,28) (26,36) (26,37) (24,39) (26,39) (24,40) (24,41) (24,43) (18,55) (46,65) (52,67) (94,73) (24,79) (24,80) (24,81) (24,82) (66,88) (70,88) (71,88) (72,88) (70,89) (71,89) (72,89) |
| 3 | FMEDPAK.IMG | (92,24) (92,26) |
| 3 | FREPPAK.IMG | (92,23) |
| 3 | FMEDKIT.IMG | (90,76) (88,79) (90,82) |
| 3 | FQUIKFIX.IMG | (92,27) (93,27) |
| 4 | FWEAPON2.IMG | (18,52) (76,95) (78,96) |
| 4 | FWEAPON4.IMG | (51,34) (53,34) (53,35) |
| 4 | FAMMO0.IMG | (52,34) (51,35) (51,36) (17,53) (18,53) |
| 4 | FAMMO1.IMG | (9,3) (52,9) (81,19) (42,31) (86,33) (12,35) (17,51) (20,64) (82,64) (60,70) (75,95) (75,96) (76,96) |
| 4 | FMEDPAK.IMG | (43,1) (19,91) (19,92) (20,92) |
| 4 | FMEDKIT.IMG | (44,1) |
| 4 | FREPKIT.IMG | (18,90) (18,91) (18,92) |
| 5 | FWEAPON4.IMG | (96,12) (49,38) |
| 5 | FAMMO0.IMG | (94,13) (97,13) (14,14) (57,14) (82,27) (54,31) (49,35) (51,35) (49,39) (51,40) (74,88) |
| 5 | FAMMO1.IMG | (42,8) (94,12) (97,14) (50,35) (49,36) (81,38) (97,52) (1,61) (38,77) (90,89) (60,93) |
| 5 | FMEDPAK.IMG | (58,94) (58,95) (59,95) |
| 5 | FREPKIT.IMG | (18,19) (20,23) |
| 5 | FSTIM.IMG | (19,22) (43,51) |
| 6 | FWEAPON3.IMG | (93,80) |
| 6 | FWEAPON4.IMG | (35,8) (92,80) |
| 6 | FAMMO0.IMG | (69,1) (33,8) (33,10) (33,12) (54,27) (20,54) (2,60) (92,81) (92,82) (70,97) |
| 6 | FAMMO1.IMG | (67,1) (71,1) (90,1) (68,2) (33,7) (34,7) (33,13) (89,46) (39,54) (93,81) (93,82) (93,83) (58,94) |
| 6 | FMEDPAK.IMG | (3,93) (1,94) |
| 6 | FREPPAK.IMG | (16,34) (18,36) |
| 6 | FMEDKIT.IMG | (18,34) |
| 6 | FREPKIT.IMG | (2,94) (1,98) |
| 7 | FAMMO0.IMG | (1,7) (1,8) (1,9) (2,9) (14,26) (48,40) (48,43) (48,44) (79,80) (80,81) (79,82) (81,82) |
| 7 | FAMMO1.IMG | (1,6) (1,10) (1,11) (48,39) (49,39) (49,44) (67,48) (79,78) (10,79) (82,79) (82,80) (82,82) (16,92) (58,92) |
| 7 | FMEDPAK.IMG | (38,57) (39,57) (20,96) (18,97) (20,98) |
| 7 | FREPPAK.IMG | (38,61) |
| 7 | FREPKIT.IMG | (18,94) (21,98) |
| 7 | FQUIKFIX.IMG | (61,1) (62,1) (64,1) (61,2) (64,3) (64,4) |
| 8 | FWEAPON3.IMG | (14,31) (82,77) |
| 8 | FWEAPON4.IMG | (14,33) |
| 8 | FAMMO0.IMG | (75,5) (60,10) (24,13) (12,30) (14,30) (11,33) (60,35) (78,40) (80,40) (78,41) (81,41) (79,42) (81,75) (79,77) (82,78) (82,79) (4,80) (66,84) (64,93) |
| 8 | FAMMO1.IMG | (47,21) (13,30) (11,32) (12,32) (12,33) (78,39) (80,39) (80,41) (78,42) (80,42) (32,71) (79,75) (80,75) (82,75) (79,76) (79,79) |
| 8 | FMEDPAK.IMG | (38,46) |
| 8 | FREPPAK.IMG | (62,93) (64,94) |
| 8 | FMEDKIT.IMG | (38,44) (40,46) (41,46) |
| 8 | FREPKIT.IMG | (39,45) (41,45) (66,96) |
| 8 | FSTIM.IMG | (65,96) |
| 8 | FQUIKFIX.IMG | (64,96) |
| 9 | FAMMO0.IMG | (22,4) (40,29) (61,56) (88,66) |
| 9 | FAMMO1.IMG | (3,5) (31,9) (3,32) (48,47) |
| 9 | FMEDPAK.IMG | (3,6) (90,17) (58,53) |
| 9 | FREPPAK.IMG | (4,69) |
| 10 | FWEAPON2.IMG | (49,47) (49,48) |
| 10 | FWEAPON3.IMG | (95,15) (92,16) (92,18) |
| 10 | FAMMO0.IMG | (92,15) (93,15) (94,15) (95,16) (92,17) (95,17) (95,18) (92,19) (70,38) (49,41) (51,41) (96,42) (53,43) (49,45) (52,45) (52,48) (51,49) (52,50) (49,51) (49,52) (50,53) (52,53) (49,55) (53,56) (51,58) (53,58) (53,59) (49,61) (51,61) (53,61) (69,62) (83,79) (44,89) |
| 10 | FREPPAK.IMG | (87,55) (86,56) (90,57) |
| 10 | FMEDKIT.IMG | (89,55) (40,87) |
| 10 | FREPKIT.IMG | (38,84) (38,89) |
| 10 | FSTIM.IMG | (87,58) (40,86) (38,88) |
| 10 | FQUIKFIX.IMG | (39,89) |
| 11 | FAMMO0.IMG | (58,45) (87,77) (65,83) (67,83) (66,84) |
| 11 | FAMMO1.IMG | (94,11) (96,14) (22,33) (31,76) (65,82) (67,82) (65,84) (67,84) (43,89) |
| 11 | FMEDPAK.IMG | (98,60) |
| 11 | FREPPAK.IMG | (78,29) (98,57) (97,60) |
| 11 | FMEDKIT.IMG | (95,11) (96,11) (94,12) (96,12) |
| 11 | FQUIKFIX.IMG | (94,57) (96,57) |
| 12 | FWEAPON3.IMG | (25,10) (30,54) (60,88) |
| 12 | FAMMO0.IMG | (7,31) (7,32) (7,33) (7,34) (28,51) (97,64) (45,67) |
| 12 | FAMMO1.IMG | (30,27) (94,31) (62,32) (35,45) (27,50) (28,50) (30,50) (27,51) (30,51) (29,54) (29,55) (30,55) (57,56) |
| 12 | FMEDPAK.IMG | (23,75) |
| 12 | FREPPAK.IMG | (58,87) (68,93) |
| 12 | FMEDKIT.IMG | (62,87) (58,90) (60,91) |
| 12 | FREPKIT.IMG | (89,60) (88,61) (89,61) |
| 12 | FSTIM.IMG | (88,57) |
| 13 | FAMMO0.IMG | (26,21) (61,22) (63,24) (61,25) (63,26) (63,27) (23,57) (21,60) (25,60) (49,61) |
| 13 | FAMMO1.IMG | (61,20) (61,21) (63,23) (61,24) (63,28) (61,29) (80,34) (21,57) (25,57) (21,58) (50,58) (22,60) (21,61) (23,61) (24,61) (95,62) (83,89) |
| 13 | FREPPAK.IMG | (16,43) (14,47) (16,47) |
| 13 | FMEDKIT.IMG | (31,61) |
| 13 | FREPKIT.IMG | (77,67) (78,69) |
| 13 | FSTIM.IMG | (13,43) (17,43) (15,45) (17,46) (77,68) (80,70) |
| 13 | FQUIKFIX.IMG | (52,47) (17,51) (80,71) |
| 14 | FAMMO0.IMG | (40,47) (77,50) (77,52) (76,54) (77,54) (78,54) (77,55) (78,55) (62,65) (33,86) |
| 14 | FAMMO1.IMG | (37,11) (38,11) (40,11) (37,12) (40,12) (38,14) (37,15) (40,15) (37,17) (48,23) (36,33) (51,54) (26,67) (24,76) |
| 14 | FMEDPAK.IMG | (46,24) (10,74) (10,77) (13,77) |
| 14 | FREPPAK.IMG | (48,27) (69,82) (12,85) |
| 14 | FMEDKIT.IMG | (25,55) |
| 14 | FSTIM.IMG | (52,86) |
| 14 | FQUIKFIX.IMG | (11,74) (12,76) |
| 15 | FAMMO0.IMG | (12,1) (15,1) (16,2) (12,3) (16,3) (26,25) (12,33) (38,65) (84,74) (45,97) (45,98) |
| 15 | FAMMO1.IMG | (16,1) (13,2) (13,4) (16,4) (12,6) (41,9) (13,11) (7,51) (66,73) (7,79) (80,83) (54,91) (44,95) (45,95) (43,96) (44,96) (45,96) |
| 15 | FMEDPAK.IMG | (19,25) (17,26) (17,28) (89,82) |
| 15 | FREPPAK.IMG | (17,27) |
| 15 | FSTIM.IMG | (82,87) (80,89) |
| 15 | FQUIKFIX.IMG | (80,87) (80,88) (83,89) |
| 16 | FWEAPON5.IMG | (50,17) (79,94) |
| 16 | FAMMO0.IMG | (62,19) (76,36) (42,53) |
| 16 | FAMMO1.IMG | (41,20) (72,45) (90,45) (78,57) (75,61) (43,83) |
| 16 | FMEDPAK.IMG | (50,7) (86,46) (39,66) (38,98) |
| 16 | FREPPAK.IMG | (66,2) (96,32) (58,57) (47,84) |
| 16 | FMEDKIT.IMG | (34,7) |
| 17 | FWEAPON6.IMG | (49,54) (10,65) |
| 17 | FAMMO1.IMG | (40,11) (26,28) (46,44) (69,78) |
| 17 | FAMMO2.IMG | (53,15) |
| 17 | FAMMO3.IMG | (75,58) |
| 17 | FREPPAK.IMG | (72,29) (62,37) (13,41) (6,57) (40,85) |
| 17 | FMEDKIT.IMG | (19,6) (13,51) (12,90) |
| 17 | FQUIKFIX.IMG | (55,15) (56,21) (2,34) |
| 18 | FAMMO0.IMG | (24,43) (41,53) (64,85) (37,93) |
| 18 | FAMMO1.IMG | (35,19) (14,37) (57,42) (44,55) (54,77) |
| 18 | FAMMO2.IMG | (56,54) (10,64) |
| 18 | FAMMO3.IMG | (88,47) (12,48) (33,51) (74,65) |
| 18 | FREPPAK.IMG | (33,21) (53,35) (74,39) (16,49) (1,51) (64,70) |
| 18 | FMEDKIT.IMG | (50,58) (19,88) |
| 19 | FWEAPON5.IMG | (60,45) |
| 19 | FAMMO0.IMG | (62,33) (52,45) (14,51) (59,94) |
| 19 | FAMMO1.IMG | (46,42) (92,46) (53,56) (56,61) (78,64) (53,86) (14,89) |
| 19 | FAMMO2.IMG | (94,25) (52,52) (80,56) |
| 19 | FAMMO3.IMG | (40,24) (46,37) |
| 19 | FMEDPAK.IMG | (26,23) (59,56) (32,65) (77,77) (46,89) |
| 19 | FREPPAK.IMG | (47,36) (6,44) (45,65) (53,65) |
| 20 | FAMMO0.IMG | (21,48) (27,88) |
| 20 | FAMMO1.IMG | (37,6) (8,8) (62,16) (40,36) (73,54) (14,57) |
| 20 | FAMMO2.IMG | (59,3) (29,22) (95,33) (58,61) |
| 20 | FAMMO3.IMG | (39,1) (47,38) (45,60) |
| 20 | FMEDPAK.IMG | (38,39) |
| 20 | FREPPAK.IMG | (74,5) (9,13) (45,58) (14,63) |
| 20 | FREPKIT.IMG | (90,73) |
| 20 | FQUIKFIX.IMG | (59,22) (76,51) (51,86) |
| 21 | FWEAPON4.IMG | (20,11) (39,30) |
| 21 | FWEAPON6.IMG | (35,55) (15,96) |
| 21 | FAMMO0.IMG | (36,27) (38,27) (39,27) (14,94) (18,94) (14,95) (18,95) (14,96) (18,96) |
| 21 | FAMMO1.IMG | (39,29) (49,41) (17,94) (17,95) (17,96) |
| 21 | FAMMO2.IMG | (37,27) (39,28) (52,79) (55,83) (16,96) |
| 21 | FAMMO3.IMG | (24,35) (7,36) (20,40) (7,53) (49,58) (54,79) (55,80) (53,82) (16,95) |
| 21 | FAMMO4.IMG | (28,57) (16,94) |
| 21 | FMEDPAK.IMG | (45,24) (15,95) |
| 21 | FQUIKFIX.IMG | (6,80) |
| 22 | FAMMO0.IMG | (32,21) (3,35) |
| 22 | FAMMO2.IMG | (36,43) (61,73) (61,82) |
| 22 | FAMMO3.IMG | (94,48) (37,61) |
| 22 | FAMMO4.IMG | (70,41) (10,45) (37,90) |
| 22 | FMEDPAK.IMG | (51,43) (67,45) (77,46) (5,72) |
| 22 | FREPPAK.IMG | (32,17) (18,55) (71,75) (9,89) |
| 23 | FWEAPON4.IMG | (59,48) |
| 23 | FWEAPON5.IMG | (48,93) |
| 23 | FWEAPON6.IMG | (10,89) |
| 23 | FAMMO0.IMG | (10,58) (32,59) |
| 23 | FAMMO1.IMG | (26,26) (58,34) (42,51) |
| 23 | FAMMO2.IMG | (18,21) (40,36) (47,42) |
| 23 | FAMMO3.IMG | (8,4) (17,80) |
| 23 | FAMMO4.IMG | (21,41) (38,48) (52,52) |
| 23 | FMEDPAK.IMG | (9,34) |
| 23 | FREPPAK.IMG | (24,37) |
| 23 | FMEDKIT.IMG | (46,22) (48,60) (58,72) |
| 23 | FQUIKFIX.IMG | (10,19) (17,41) (37,53) (16,86) |
| 24 | FAMMO0.IMG | (21,28) (60,54) (44,91) |
| 24 | FAMMO1.IMG | (68,49) (26,65) (28,84) |
| 24 | FAMMO2.IMG | (23,38) (30,44) (18,88) |
| 24 | FAMMO3.IMG | (3,23) (18,26) (31,79) |
| 24 | FAMMO4.IMG | (32,32) (57,81) (69,85) |
| 24 | FMEDPAK.IMG | (22,40) (23,40) |
| 24 | FREPPAK.IMG | (7,41) (27,72) |
| 24 | FMEDKIT.IMG | (23,41) |
| 24 | FREPKIT.IMG | (26,72) (26,73) |
| 24 | FSTIM.IMG | (37,70) |
| 24 | FQUIKFIX.IMG | (46,55) |
| 25 | FAMMO0.IMG | (36,33) (84,37) |
| 25 | FAMMO1.IMG | (21,16) (65,29) |
| 25 | FAMMO2.IMG | (43,48) (44,48) (45,48) (6,49) |
| 25 | FAMMO3.IMG | (43,49) (53,65) |
| 25 | FAMMO4.IMG | (42,5) (78,12) |
| 25 | FMEDPAK.IMG | (15,24) (23,93) |
| 25 | FREPPAK.IMG | (41,13) (33,56) |
| 25 | FMEDKIT.IMG | (82,88) (58,89) |
| 25 | FREPKIT.IMG | (81,46) (76,57) |
| 25 | FSTIM.IMG | (48,60) (62,62) |
| 25 | FQUIKFIX.IMG | (33,19) (6,59) |
| 26 | FAMMO0.IMG | (94,38) (49,46) (43,91) |
| 26 | FREPPAK.IMG | (97,36) (44,50) |
| 26 | FQUIKFIX.IMG | (92,15) (55,28) (87,32) (55,73) |
| 27 | FAMMO0.IMG | (56,7) (88,56) (40,61) (87,96) |
| 27 | FAMMO1.IMG | (34,6) (16,26) |
| 27 | FAMMO2.IMG | (31,51) (11,59) |
| 27 | FAMMO3.IMG | (8,11) |
| 27 | FAMMO4.IMG | (2,12) (40,20) (94,22) |
| 27 | FREPPAK.IMG | (69,80) (13,98) |
| 27 | FMEDKIT.IMG | (24,21) (38,21) (50,71) (22,72) |
| 27 | FREPKIT.IMG | (18,24) (18,25) (51,52) (51,54) |
| 27 | FSTIM.IMG | (87,57) |
| 27 | FQUIKFIX.IMG | (38,22) (21,40) (41,67) (35,69) |
| 28 | FAMMO0.IMG | (50,43) |
| 28 | FAMMO1.IMG | (80,67) |
| 28 | FAMMO2.IMG | (35,9) (35,10) |
| 28 | FAMMO3.IMG | (33,9) (34,9) |
| 28 | FAMMO4.IMG | (96,4) |
| 28 | FMEDPAK.IMG | (82,39) (17,46) (34,65) |
| 28 | FREPPAK.IMG | (82,6) (77,30) (67,50) |
| 28 | FMEDKIT.IMG | (15,14) (81,39) |
| 28 | FSTIM.IMG | (67,47) (68,51) (67,52) |
| 28 | FQUIKFIX.IMG | (49,21) (34,55) |
| 29 | FAMMO0.IMG | (37,9) (70,38) (39,59) (86,60) |
| 29 | FAMMO1.IMG | (60,41) (35,46) |
| 29 | FAMMO2.IMG | (59,91) |
| 29 | FAMMO3.IMG | (50,44) (78,75) |
| 29 | FAMMO4.IMG | (90,10) (44,11) (54,17) (76,75) (77,75) |
| 29 | FMEDPAK.IMG | (51,8) |
| 29 | FMEDKIT.IMG | (26,46) (2,50) |
| 29 | FREPKIT.IMG | (70,15) (80,18) (51,30) (82,46) |
| 29 | FSTIM.IMG | (49,46) (43,63) (98,91) |
| 30 | FAMMO0.IMG | (44,41) |
| 30 | FAMMO1.IMG | (65,10) (7,43) (12,60) |
| 30 | FAMMO2.IMG | (50,19) (54,35) (8,39) |
| 30 | FAMMO3.IMG | (48,50) |
| 30 | FAMMO4.IMG | (10,84) (20,84) |
| 30 | FMEDPAK.IMG | (70,16) (77,69) |
| 30 | FREPPAK.IMG | (74,34) (63,40) (33,53) |
| 30 | FMEDKIT.IMG | (21,85) (40,86) |
| 30 | FREPKIT.IMG | (33,32) (51,35) |
| 30 | FSTIM.IMG | (20,18) (56,30) |
| 30 | FQUIKFIX.IMG | (41,5) (89,14) |
| 31 | FAMMO0.IMG | (63,43) |
| 31 | FAMMO1.IMG | (50,54) |
| 31 | FAMMO2.IMG | (39,49) |
| 31 | FAMMO3.IMG | (37,5) (66,6) |
| 31 | FAMMO4.IMG | (10,53) (56,58) |
| 31 | FMEDPAK.IMG | (54,58) (42,61) |
| 31 | FREPPAK.IMG | (87,59) (31,64) |
| 31 | FMEDKIT.IMG | (49,19) (98,22) |
| 31 | FQUIKFIX.IMG | (48,4) (12,54) |
| 32 | FREPKIT.IMG | (65,7) (12,48) |
| 32 | FSTIM.IMG | (50,64) (74,88) |

</details>

<details>
<summary>Escenario destruible</summary>

| Planta | Recurso | Celdas |
|---|---|---|
| 1 | SOFA01.IMG | (41,8) (18,16) (55,23) (26,26) (60,28) (18,37) (91,37) (28,38) (26,44) (66,44) (2,47) (20,57) (8,61) (68,62) (9,90) |
| 1 | STERIO.DFA | (23,16) (60,35) (7,88) |
| 1 | VIDEOCM1.CFA | (61,7) (49,19) (61,32) (30,41) (51,43) (56,44) (91,44) (11,46) (66,46) (80,46) (24,52) (53,62) (34,69) (27,71) (33,77) (44,78) (10,97) |
| 2 | SOFA01.IMG | (82,2) (21,14) (4,32) (19,36) (61,53) (89,57) (47,59) (62,62) (92,63) (48,74) (76,75) (72,79) (40,81) (64,81) (86,83) (72,88) (27,93) (28,93) (29,93) (61,96) (27,98) (28,98) (29,98) |
| 2 | STERIO.DFA | (81,7) (64,42) (17,62) (68,67) (70,81) (72,89) (26,96) |
| 2 | VIDEOCM1.CFA | (24,1) (48,1) (92,1) (29,6) (57,8) (7,13) (68,15) (50,17) (16,18) (71,18) (94,18) (36,19) (26,28) (53,31) (60,31) (43,33) (11,35) (70,35) (21,39) (57,39) (76,40) (19,41) (54,41) (94,42) (25,49) (81,49) (37,53) (46,55) (82,60) (93,60) (52,61) (1,66) (38,66) (79,70) (96,72) (25,79) (38,87) (12,88) (30,89) (45,90) (90,91) (84,92) (72,93) (98,93) (48,94) (68,94) (76,98) |
| 3 | SOFA01.IMG | (89,10) (30,16) (47,17) (27,18) (30,19) (11,22) (47,26) (67,26) (69,26) (34,28) (67,28) (69,28) (87,32) (94,39) (43,49) (43,71) (54,73) (46,82) |
| 3 | STERIO.DFA | (93,7) (93,10) (28,15) (5,27) (47,51) (55,73) (62,75) (5,81) |
| 3 | VIDEOCM1.CFA | (47,4) (38,8) (61,10) (20,14) (78,14) (86,14) (62,16) (59,23) (34,25) (14,29) (98,30) (62,35) (73,35) (18,38) (8,43) (31,43) (43,43) (78,51) (91,51) (9,54) (21,55) (52,55) (80,55) (39,66) (20,72) (82,72) (58,73) (5,75) (50,76) (44,77) (88,85) (42,86) (21,91) (30,92) (6,97) (58,97) (83,98) |
| 4 | SOFA01.IMG | (75,4) (78,5) (94,7) (94,10) (28,11) (30,11) (20,17) (20,22) (71,29) (74,29) (66,37) (54,45) (44,47) (44,52) (26,67) (83,68) (80,71) (15,72) (32,73) (65,74) (88,74) (98,74) (63,80) |
| 4 | STERIO.DFA | (47,15) (48,16) (11,52) (76,56) (32,60) (37,78) (87,83) (48,98) (49,98) |
| 4 | VIDEOCM1.CFA | (82,1) (60,2) (70,2) (11,4) (44,9) (91,9) (24,17) (42,18) (12,19) (67,20) (45,30) (6,31) (88,34) (72,38) (60,40) (58,48) (40,51) (74,54) (91,56) (88,60) (13,63) (35,64) (76,64) (38,74) (52,76) (24,85) (70,90) (52,93) (34,97) (6,98) |
| 5 | MISC010.DFA | (80,51) (80,54) |
| 6 | MISC010.DFA | (44,53) (52,53) (41,54) (48,54) |
| 6 | MISC011.DFA | (80,19) (78,23) (81,28) (80,34) (81,42) |
| 6 | MISC012.DFA | (85,52) (85,54) |
| 7 | MISC010.DFA | (8,26) (20,26) (22,26) (26,26) (28,26) (31,26) (31,35) (1,40) (2,44) |
| 7 | MISC011.DFA | (11,13) (13,13) (14,13) (15,13) (16,13) (17,13) (19,13) (20,13) (21,13) (24,14) (25,14) (26,14) (27,14) (28,14) (29,14) (30,14) (31,14) (32,14) (33,14) (1,48) |
| 8 | MISC010.DFA | (92,6) (93,6) (94,6) (95,6) (93,89) |
| 13 | VIDEOCM1.CFA | (73,19) (54,22) (30,23) (66,24) (34,40) (14,41) (78,46) (90,46) (45,61) (20,64) (96,68) (72,75) (86,76) (72,80) |
| 15 | VIDEOCM1.CFA | (31,10) (34,20) (15,34) (79,62) (25,67) |

</details>
