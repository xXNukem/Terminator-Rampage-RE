# TR-004 · Mundo, controles, armas y reproducción DOS

Se mantienen como línea de base [geometría](geometry.md), [luz, ascensores y caída](world3.md), [combate](combat3.md), [interfaz](../reverse-engineering/hud.md) y [cinemáticas](films3.md). Las direcciones de programa son desplazamientos de la imagen descomprimida local. DS se refiere al segmento de datos en ejecución.

## Laboratorio

[probe.py](../../tools/tr004/probe.py) ensambla con Clang un residente de 16 bits que encadena INT 1Ch, localiza DS por dos firmas y registra palabras de estado cada pulso. Cada ejecución usa su propia copia, DOSBox-X con núcleo normal a 30 000 ciclos y salida SDL sin ventana. Las teclas se inyectan en la cola y en el mapa de códigos físicos. Se distinguen las pruebas de estado preparado y los recorridos de campaña, que solo envían acciones. Las excepciones de carga y las tomas sin simulación se rechazan.

[world.py](../../tools/tr004/world.py) usa el panel de la derecha de la primera planta y modifica solo para el acceso el número de origen antes de la carga. Continúa por SCORE. En 875 coloca el pivote en la entrada libre y usa `(41 × planta) & 511`. En la 21 vuelve a colocarlo junto a una puerta. Suprime el indicador de blanco en ambos programas. En 940 se dispone de las últimas 64 000 entradas de VGA y DS 79DEh–8705h, además de la serie de estados. Las plantas 6, 8, 13, 21 y 31 requirieron repetición. Se conservaron 32 tomas válidas. Este acceso cubre todas las familias de escenarios pero no simula 31 viajes sucesivos.

[compare.cpp](../../tools/tr004/compare.cpp) usa Game, Scene, Hud y la lectura de vuelta de Vortex, 320 × 200 a 90°, CPU y Metal. Las tablas de [TR-003](world4-tr003.csv) y [TR-004](world4-tr004.csv) incluyen por planta cámara, emisores, radar y errores medios RGB. Se compara cada componente de cada píxel. Las regiones son ventanas de medida y pueden contener sprites, rejillas u otras superficies. La población y la fase de animación no son idénticas. No se puede atribuir todo el error de una ventana a la luz.

| Medición en las mismas 32 vistas | TR-003 | TR-004 |
|---|---:|---:|
| Error absoluto medio X + Y del ojo, en unidades de 1/128 de celda | 1,010 | 0 |
| Plantas con diferencia en la lista de luces fijas activas | 3 | 0 |
| Píxeles distintos en el radar, sobre 122 496 | 192 | 0 |
| MAE RGB superior, X 42–277, Y 21–64 | 16,932 | 17,027 |
| MAE RGB central, X 10–91 y 181–241, Y 75–124 | 13,742 | 13,844 |
| MAE RGB inferior, X 50–116, Y 140–169 | 15,369 | 15,372 |
| MAE RGB CPU frente a Metal, cuadro de mundo entero | 0 | 0 |

## P1-02 · Geometría, cámara y luz

**Geometría.** [levels](../../tests/levels.cpp) recalcula individualmente los 6 250 BOX a partir del byte alto `h`. En aritmética entera positiva se obtiene `base = ((h % 8) * 100 / 8) * escala / 256` y `espesor = (((h / 8 + 1) * 100 + 8) / 16) * escala / 256`. Se truncan por separado antes de sumar. Se conservan FLOR, material lateral y tapa. Hay 1 199 escalones, 676 pasos bajo volúmenes y 4 375 centros bloqueados. Se prueban las alturas 38, 76 y 146–194, los nueve mapas de techo alto, 163 colocaciones elevadas, 1 689 diagonales, 21 rejas y las cuatro clases de puerta (1 031, 24, 621 y 302). La caída de la planta 4 sigue 98, 94, 90, 82, 66, 60 con las dos fases de inicio y apoyo al subir.

Las 210 marcas A0 conservan índice, sentido y ausencia de pared sólida. Se comprueba que la inversión horizontal de su material no afecte a otras superficies. Los recuentos por dirección son 51, 39, 61 y 59, con 161 en techo alto según el censo previo. Se conservan las parejas de las plantas 11, 27 y 31. Los 6 250 volúmenes y 210 caras se verifican por registros. No son otras tantas tomas DOS individuales.

**Primer desvío de cámara.** En B609h el desplazamiento del ojo usa la palabra alta con signo de IMUL con magnitud 30. El redondeo hacia abajo da −15 en un sentido y +14 en el opuesto. La tabla de 640 componentes y la dirección de nueve bits de [dos_angles.h](../../src/simulation/dos_angles.h) se comparten entre escena, HUD y selección. En el avance digital se respeta el orden lateral antes del longitudinal y los pasos cardinales de 19/39 o −20/−40, 49/74 o −50/−75, repartidos en seis subpasos. Para el jugador sigue actuando el deslizamiento continuo de Vortex. El contacto exacto en cualquier esquina de DOS no queda demostrado.

**Colisión de actores.** 10138h prueba ambos ejes, X, Y y el origen mediante la política de `vortex::GridContact<16,8>`. 107D0h usa las muestras de A5FEh con desplazamientos de 13 y tres celdillas de separación en la ocupación. Se reconstruyeron las máscaras de A1B2h a A4B2h para sólidos, objetos y las dos diagonales. 10849h usa la altura del ojo del jugador. Se distingue la ocupación de los actores móviles de los obstáculos de MAP1. Véanse las [trazas de la esquina de la planta 24](ai4.md) y los [cruces](hits4.md).

**Emisores fijos.** Se pasó de una única tabla dinámica en planta 1 a comparar las 32 tablas de 7AA0h palabra por palabra, con huella acumulada `98b65d3d` sobre los recuentos y las ternas. No faltan emisores ni hay falsos positivos en las 626 entradas. En 20E2h solo cuentan los objetos MAP1 80xx sin salud. El byte S de los destruibles tiene otro uso.

| S | Radio en tabla | Radio activo | Fuentes |
|---:|---:|---:|---:|
| 2 | 512 | 320 | 287 |
| 3 | 768 | 480 | 55 |
| 4 | 1 024 | 640 | 192 |
| 5 | 1 280 | 800 | 92 |

El primer error de la lista activa en las plantas 1 y 22 era regenerarla al desplazar la cámara. EE26h conserva en 86FFh la **suma** `(x >> 9) + (y >> 9)`. Dos sectores distintos con suma igual conservan la selección iniciada por el observador anterior. En la 27 también importa la fase respecto a B609h. La comparación conserva el observador de 870 y el primer estado posterior al cambio. El juego toma esa decisión desde la simulación, independientemente de las presentaciones. Se filtra a distancia estrictamente menor de 2 048. Coinciden en orden las 38 entradas activas fijas observadas en 81EEh, separando la del jugador.

**Fuentes temporales.** 16E8h devuelve el radio del jugador a 1 100 y 4FDAh lo eleva a 1 500. Los disparos sucesivos de Uzi y HK prolongan el destello. [mobile.py](../../tools/tr004/mobile.py) correlaciona la lista generada desde 791Eh con la comprimida desde 79DEh y el registro que ocupa esa posición. En planta 25 se observó el Meta-Borg 101Eh en (5056,704), bandera 0400h y CFA 8 según 26AAh. El Seeker 108Eh en (5056,292) origina luz de radio 500 al contacto, pulsos 932–954, ciclos 52–63. Se publican las dos reglas en el recorrido de actores, con límite de 32 fuentes móviles. Quedan llamadas de radio 300 en 27F2h, impactos en 39C5h/51DFh de 500 o 1 000 para M-30 y otra ruta de 500 en 39F7h. Falta medir sus anclas y vidas completas antes de activarlas.

**Límite pendiente.** C410h usa el máximo de los desplazamientos absolutos más un cuarto entero del menor. Domina la fuente más intensa, con saturación hasta medio radio, y saltos de fila cada `radio / 26`. C499h penaliza por orientación del muro. No hay evidencia para añadir sombras modernas. Las 13 filas de remapeo por índice de DS 8AD4h se siguen aproximando por ganancias RGB y ambiente 46/255, cada 32 unidades, mediante `vortex::IndexedLightField`. Paredes, sprites, suelo y techo usan ese mismo campo. Las tres medias frente a DOS empeoran ligeramente a pesar de las correcciones de cámara y fuentes. Se necesitan trazas de texel, fila y color de salida para cada clase de superficie, incluyendo rejas y los dos lados de una pared, con los mismos actores y fase. Sigue abierta.

## Ascensores y persistencia · control de P1-07

[La prueba de TR-003](world3.md) terminaba tras desembarcar. [lifts.py](../../tools/tr004/lifts.py) vuelve a la primera planta y baja de nuevo. La munición se recoge por contacto real. Se preparan una baja, otro enemigo herido, un sofá eliminado y una puerta abierta en memoria. Esas cuatro intervenciones aíslan el comportamiento del cargador.

| Paso | Observación DOS |
|---|---|
| Antes de partir | FAMMO1 de 1E20h desaparece y las balas pasan de 643 a 659. El sofá de 0852h se retira, el primer actor tiene bit de baja y el segundo 7 de salud |
| 1 → 2, pulso 843 | El pivote (12476,7752) se mantiene. El intento de paso llega transitoriamente a 12525. Rumbo 128 → 384 y ojo final (12490,7752). Se presenta SCORE y se espera CONTINUE |
| 2 → 1, pulso 948 | Sin SCORE. El primer enemigo sigue muerto, la máscara en 2415h contiene 80h. El segundo vuelve a 50. Reaparecen 8009h y 8003h, la puerta vuelve a B031h, las 659 balas siguen en el jugador |
| 1 → 2, pulso 1038 | Nueva llegada sin SCORE, mismo rumbo y munición |

F8A5h vuelve a cargar MAP1. 3C37h y 3C75h guardan y leen un bit por enemigo. 1756h compara el destino con la planta más profunda alcanzada. El port retenía toda la planta y repetía SCORE en la segunda bajada. Ahora reconstruye actores vivos, objetos, puertas y botín al **reingresar**, conserva las bajas, las tarjetas y el inventario, y usa los mapas de exploración ya persistidos para reconocer visitas. La exploración acumulada se conserva como adaptación del port. Restaurar una partida en la misma planta mantiene el estado a mitad de acción.

[save](../../tests/save.cpp) guarda y restaura antes del primer viaje y tras cada uno, incluida la puerta abierta. [levels](../../tests/levels.cpp) prueba los 72 sentidos de 36 enlaces con orientación inválida y válida, acceso fraccionario, llegada e inversión, y avance contra el panel. [session](../../tests/session.cpp) comprueba la pantalla intermedia y el arma. Las campañas prueban la denegación sin tarjeta y los dos recorridos de 14–15. El contraste directo de ida y vuelta en DOS es 1–2. No se certifican la animación de todos los paneles, el tiempo de disco de cada planta, la conservación de cada objeto especial ni las 72 direcciones bajo DOS.

En la primera ejecución se abrió la puerta en 820 y ya había vuelto a B031h al salir. En la repetición independiente `--late`, el cambio en 838 dejó **BD31h al partir y B031h al volver**. La nueva tirada dio 664 balas. Se conservaron las 664 y se repitieron los tres cambios en los mismos pulsos. Se comprueba expresamente que la puerta tuviera fase no nula en el último registro previo a salir.

## P2-01 · Radar e indicativo

El primer error está en la orientación y la celda de referencia. El radar parte del ojo de 81E2h y 81E6h, divide por 128 y usa la tabla de E9Eh con el índice de 44B8h, `((rumbo + 16) & 511) >> 6`. La representación decide qué BOX corta la banda mediante base menor que 64 y cima mayor que 48. Una puerta en movimiento se distingue por el nibble de fase. La oculta de la planta 21 en 5C20h obedece a 4415h. Se separan las paredes 90 y D de los huecos 70, 80 y A0.

[La prueba de HUD](../../tests/hud.cpp) contrasta los índices de paleta de los 3 828 píxeles de X 252–317, Y 114–171. Suma a los cuatro casos anteriores 32 comprobaciones con tomas independientes. Antes fallaban 12 plantas de las nuevas, 192 píxeles. Ahora coinciden las 36 firmas. Al terminar la introducción se abre la entrada de indicativo de nueve caracteres, reutilizando la edición F2. La entrada directa y el atajo de omitir la introducción se mantienen. El mapa ampliado, configuración y ranuras son adaptaciones. Para cerrar la incidencia se necesitan recorridos de teclado y ratón y capturas VGA sincronizadas de esas pantallas, con zoom, desplazamiento y datos de ranura. La coincidencia del radar no acredita las demás pantallas.
