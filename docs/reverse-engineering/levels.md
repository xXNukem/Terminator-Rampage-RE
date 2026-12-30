# GAME.MIF y las tablas INF

El lector de [niveles](../../src/simulation/levels.cpp) y el [códec de tipo 8](../../src/assets/codec.h) usan los datos proporcionados en tiempo de ejecución. Las pruebas corresponden a GAME.MIF de 155 896 bytes, con SHA-256 `9d572eebfcfc272c970a19b463b85179af2a0e24a96352158f2f8708cf144012`. El adaptador valida esta variante de 32 plantas. No se conoce la compatibilidad con otras revisiones.

## Resultados confirmados en los datos

Cada registro consta de cuatro letras ASCII, longitud de carga de 16 bits en orden little-endian y esa cantidad de bytes. El lector limita cada subregistro a su contenedor. Los desplazamientos de la tabla son relativos al inicio de los datos de MHDR, en el byte absoluto 6.

| Desplazamiento | Tamaño | Valor e interpretación |
|---|---:|---|
| 1 | 1 | Un punto inicial |
| 2 | 8 | Cuatro posibles coordenadas X de 16 bits, la primera 0x0840 |
| 10 | 8 | Cuatro posibles coordenadas Y, la primera 0x0E40 |
| 18 | 1 | 0, compatible con comenzar en el primer registro |
| 19 | 1 | 33 registros LEVL |
| 21, 23 | 2 cada uno | Anchura y altura de 100 celdas |
| resto hasta 61 | variable | Campos sin interpretar |

Los 33 LEVL contienen NAME, INFO, NUMF, MAP1 y FLOR en ese orden. Las cadenas terminan en cero. INFO apunta al nombre DOS del INF. Cada capa comienza con el tamaño de salida de 20 000 bytes. Se obtiene una matriz de 100 × 100 palabras little-endian con índice `x + 100*y`. Los 66 flujos terminan con menos de un byte de relleno.

**BAD** es el último LEVL. Cita el mismo INF que el registro 22 y su mismo NUMF, pero ambas capas se descomprimen a 20 000 ceros cada una. Carece de espacio cerrado, salidas y entidades. El lector exige esos rasgos antes de descartarlo. Se desconoce si el ejecutable lo usaba como centinela, plantilla o residuo de edición.

### Compresión y tablas

El tipo 8 combina Huffman adaptativo de 314 símbolos con una ventana LZ de 4096 bytes inicialmente llena de espacios. Los bits se leen del más significativo al menos significativo. Los símbolos 0–255 codifican literales. Los restantes indican longitudes de 3 a 60 bytes. Un prefijo canónico y seis bits explícitos dan la distancia menos uno. El lector rechaza lecturas fuera de límites y copias que excedan la longitud declarada.

La transformación de texto de Arena permite leer los 32 INF. Se omiten comentarios iniciados por `#`. Las directivas precedidas de asterisco modifican la siguiente declaración. Los registros de @FLOORS y @WALLS forman un único catálogo. Cada SET añade una posición por cada imagen de 4096 bytes. **NUMF coincide en las 32 plantas con el tamaño expandido de @FLOORS**, incluido el techo. En las plantas 29–32 hay un único material para ambos planos.

Se mantienen los índices de @FLATS aun cuando la línea lleva un guion inicial. Los comentarios del propio LEVEL1.INF describen los campos F (banderas), Y (desplazamiento), H (resistencia), N (efecto de destrucción) y S (sonido). En F se identifican colisión, reflexión, ampliación, oscuridad, transparencia y techo en los bits 0–5. Aunque el comentario llama FI_DOUBLE al bit 2, la proyección DOS divide la profundidad de escalado entre cuatro cuando está activo. La tabla @SOUND asocia índices a nombres VOC. Los INF de 13–16 citan S:28 en VIDEOCM1.CFA y omiten su entrada sonora. El adaptador conserva la entidad con sonido desactivado para ese caso. Las acciones de destrucción y la interpretación de modificadores repetidos siguen pendientes de comparación en DOS.

### Celdas

| Palabra MAP1 | Interpretación aplicada |
|---|---|
| 0000 | Vacía |
| Bytes iguales, byte alto entre 1 y 127 | Muro con índice del catálogo menos uno. Las directivas LEVELUP y LEVELDOWN identifican las transiciones |
| Bytes distintos, byte alto menor de 128 | Caja. Los tres bits inferiores del byte alto seleccionan la base y los cuatro siguientes el grosor. El nibble alto del byte bajo elige BOXCAP y el inferior BOXSIDE |
| 80xx | Entidad. El byte bajo indexa @FLATS desde cero |
| 90xx | Muro transparente con textura numerada desde uno |
| A0xx | Cara orientada transitable. Bits 6–7 de orientación y 0–5 de textura desde uno |
| B0xx | Puerta. Bits 6–7 de tipo, 0–5 de textura desde uno |
| D0xx y D1xx | Dos orientaciones de diagonal con índice de textura desde uno |

El byte alto de FLOR selecciona el suelo desde cero. El bajo, cuando es distinto de cero, aporta otro índice de @FLATS. La ejecución DOS en DD45h lo decrementa únicamente si MAP1 es positivo con signo. Hay 163 colocaciones secundarias sobre cajas y una que usa el índice directo sobre D114h de la planta 9. Esta última corresponde a FMEDPAK.IMG en (58,53). Los tipos de puerta observados coinciden con las directivas de INF en las 1978 instancias. Los valores 0, 1, 2 y 3 corresponden a giro, deslizamiento, elevación y apertura en dos hojas. La directiva de puerta que precede a LEVELDOWN en 25–30 pertenece a una textura de salida, con una celda de muro normal.

### Objetos y campaña

| ITEM | Uso |
|---|---|
| 1–6 | Uzi, M-16, AK-47, SPAS, HK-95 y M-30 |
| 7–11 | Municiones. Los dos primeros identificadores corresponden a cartuchos y cargadores |
| 12–18 | Skimmer, Seeker, T-800, infiltrado, Meta-Borg, Meta-Guard y Meta-Node |
| 19–24 | Pares de primeros auxilios y reparación |
| 25 | Tarjeta de acceso |
| 26–39 | Catorce componentes de V-TEC |
| 40–50 | Efectos y gráficos de referencia, incluidos blancos y proyectiles |

Hay 36 pares de transición. Todas las salidas descendentes tienen su marca ascendente en la misma celda de la planta siguiente. Hay 23 tarjetas distribuidas entre las plantas 4 y 23 y 19 colocaciones de piezas V-TEC entre 2 y 15. Las repetidas cuentan una sola vez. Las plantas 14 y 15 requieren atención especial. Las escaleras o ascensores en (18, 66) y (84, 65) conectan con dos zonas inconexas del 15. La primera contiene la tarjeta y la pieza 38, la segunda la pieza 39 y la salida. El único Meta-Node está en la celda (48, 50) del 32.

## Inventario de la distribución

Los recuentos se refieren a colocaciones antes de simular la partida. Se incluyen entidades decorativas. Las columnas de enemigos y objetos son subconjuntos de la columna de entidades. La [prueba de campaña](../testing/campaign.md) describe la cobertura jugable.

| N.º | NAME | Entidades | Puertas | Enemigos | Objetos |
|---:|---|---:|---:|---:|---:|
| 1 | Cyberdyne Ground Level | 622 | 106 | 100 | 22 |
| 2 | Sublevel 2: main offices | 841 | 205 | 99 | 33 |
| 3 | Sublevel 3: main offices | 608 | 177 | 98 | 44 |
| 4 | Sublevel 4: main offices | 593 | 160 | 100 | 35 |
| 5 | Sublevel 5: design offices | 285 | 201 | 100 | 33 |
| 6 | Sublevel 6: Design Offices | 324 | 200 | 99 | 36 |
| 7 | Sublevel 7: Design Offices | 224 | 168 | 100 | 43 |
| 8 | Sublevel 8: Design Offices | 218 | 187 | 100 | 52 |
| 9 | Sublevel 9: Arboretum | 420 | 8 | 100 | 14 |
| 10 | Sublevel 10: Gymnasium | 352 | 36 | 90 | 50 |
| 11 | Sublevel 11: Cafeteria | 327 | 47 | 75 | 25 |
| 12 | Sublevel 12: Recreation Areas | 282 | 43 | 100 | 35 |
| 13 | Sublevel 13: Security Labs | 238 | 62 | 100 | 45 |
| 14 | Sublevel 14: Experimental Labs | 169 | 52 | 100 | 39 |
| 15 | Sublevel 15: Security Labs | 194 | 67 | 100 | 41 |
| 16 | Sublevel 16: Security Labs | 173 | 96 | 100 | 21 |
| 17 | Sublevel 17: Warehouses | 128 | 50 | 100 | 20 |
| 18 | Sublevel 18: Production | 174 | 51 | 90 | 24 |
| 19 | Sublevel 19: Production | 300 | 47 | 90 | 27 |
| 20 | Sublevel 20: Warehouse | 339 | 3 | 100 | 25 |
| 21 | Sublevel 21: Storage Area | 163 | 6 | 95 | 38 |
| 22 | Sublevel 22: Storage Areas | 178 | 2 | 100 | 19 |
| 23 | Sublevel 23: Storage Areas | 206 | 2 | 90 | 27 |
| 24 | Sublevel 24: Storage Areas | 164 | 2 | 100 | 24 |
| 25 | Substructural Level 25 | 476 | 0 | 100 | 24 |
| 26 | Substructural Level 26 | 266 | 0 | 100 | 9 |
| 27 | Substructural Level 27 | 491 | 0 | 100 | 27 |
| 28 | Substructural Level 28 | 270 | 0 | 100 | 20 |
| 29 | Substructural Level 29 | 467 | 0 | 100 | 24 |
| 30 | Substructural Level 30 | 429 | 0 | 100 | 23 |
| 31 | Substructural Level 31 | 379 | 0 | 100 | 15 |
| 32 | Substructural Level 32 | 130 | 0 | 100 | 4 |
| Total | 32 jugables | 10430 | 1978 | 3126 | 918 |

## Deducciones y aproximaciones

- La conversión de unidades iniciales a celdas divide por 128. Da `x=16.5` e `y=28.5`, en un despacho con dos cargadores, dos kits, una silla y una puerta en (19, 28). La orientación del jugador hacia esa puerta coincide con la captura local DOSBox-X SHOT22, que muestra el panel en la pared derecha antes de la puerta, y con el radar de una [referencia gráfica del original](https://www.asteroidg.com/index.php?page=20241209_terminator_1993_dos&section=articles). Los arranques de diagnóstico de las demás plantas usan la celda libre junto a una entrada.
- TR-002 recuperó las tablas de cotas en 1094Fh y el escalado de CEILING en FC54h. El port mantiene las caras, tapas y suelos inferiores. Las 6 250 cajas se dividen en 676 con paso inferior, 1 199 accesibles subiendo desde el suelo y 4 375 que bloquean ese paso. Se comprobaron los totales y el detalle por planta en [geometría, contactos y presentación](../fidelity/geometry.md).
- Los 210 marcadores A0xx emplean gráficos TT con abundantes píxeles transparentes. La orientación de sus pasillos apoya que los valores 0 y 2 atraviesan el eje norte-sur y 1 y 3 el este-oeste. Su transitabilidad es necesaria en 27, 29 y 31. Los 21 marcadores 90xx son otra familia.
- Las 1 689 diagonales se aplican como segmentos en los dos ejes que confirman las plantillas 16 × 16 de DS:A3B2 y DS:A4B2. Las puertas usan siete fases. La traza de (19,28) de la primera planta confirma el paso desde la fase inicial. Faltan contrastes dinámicos equivalentes para las demás familias de puertas y una comprobación completa de esquinas, descenso de plataformas, persistencia al volver y tarjetas repetidas.

## Referencias y contraste

Se consultó [OpenTESArena bajo licencia MIT](https://github.com/afritz1/OpenTESArena), en particular [MIFFile](https://github.com/afritz1/OpenTESArena/blob/main/OpenTESArena/src/Assets/MIFFile.cpp), [INFFile](https://github.com/afritz1/OpenTESArena/blob/main/OpenTESArena/src/Assets/INFFile.cpp), [Compression](https://github.com/afritz1/OpenTESArena/blob/main/OpenTESArena/src/Assets/Compression.h) y [MapGeneration](https://github.com/afritz1/OpenTESArena/blob/main/OpenTESArena/src/World/MapGeneration.cpp). Se escribió un decodificador independiente. Los datos de Rampage determinan las etiquetas admitidas, la expansión de SET, los modificadores y los índices de objeto. La [guía de objetos de GameFAQs](https://gamefaqs.gamespot.com/pc/564924-the-terminator-rampage/faqs/73039) y el [inventario de OldGames](https://www.oldgames.sk/en/game/terminator-the-rampage/download/2371) permiten contrastar ubicaciones aproximadas. El lector conserva las coordenadas del archivo incluso si difieren de las publicadas.

[tests/levels.cpp](../../tests/levels.cpp) lee la distribución, verifica cantidades y puntos de referencia, comprueba los pares de transición y consulta la conectividad mediante Vortex. También somete al lector a truncamientos, alteraciones de campos obligatorios y un byte extra. El códec carece de suma de verificación interna y por tanto una alteración que produzca otras celdas válidas podría pasar inadvertida.
