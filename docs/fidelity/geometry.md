# TR-002 · Geometría, contactos y presentación

## Fuentes y alcance

Se contrastaron los datos de la instalación descrita en [GAME.MIF e INF](../reverse-engineering/levels.md), la [imagen de memoria de DOSBox-X](../reverse-engineering/sequences.md), dos trazas del temporizador y la captura DOS del despacho inicial. Las direcciones de código son desplazamientos de la imagen que comienza en la dirección física 08000h. DS empieza en 16D70h de esa imagen. Una llamada cercana por debajo de 0E70h puede haber vuelto al principio del segmento de 16 bits. Así, la llamada de 445Dh llega a 1094Fh.

Los tres ensayos locales que identifican la vista y la primera puerta quedan identificados por su SHA-256. Los ficheros originales, las trazas y las capturas quedan fuera del repositorio.

| Ensayo | SHA-256 |
|---|---|
| Movimiento, 180 muestras de 10 palabras desde el tick 780 | `4c261f1bffca41aa1ca01e9823877c0fe213ef2d2ec9b47db0767af66c5257c9` |
| Movimiento y estado de la primera puerta en la última palabra | `4b2d3c567254f1c4305819c9a4425e9f14db88ed0b4520216c2526bd2d5f04b0` |
| SHOT24, imagen estable de la primera planta a 320 × 200 | `a4fc1575231a0647ed16525da4e0f0de37185b619c8f3abb2f435431e8bae58c` |

## Cotas y espacio de paso · P1-01 y P1-05

1. F6F1h carga MAP1. F713h activa el bit 4 de DS:81AA solo si lee MAP2. Ninguno de los 33 registros lleva MAP2. F907h restaura 56 palabras desde DS:8A16 a DS:89A6 al preparar el INF.
2. FC54h fija la altura de CEILING en DS:961E, con 100 de reserva. FC6Bh lee el segundo parámetro. Para valores de al menos 32, multiplica cada palabra por ese valor y descarta ocho bits bajos. El segundo parámetro es por tanto una escala fija 8.8. Las variantes vistas tienen alturas de 100 o 200 y escalas efectivas de 256, 500 o 512.
3. En una caja, `h = MAP1 >> 8`. En 1094Fh la base es la entrada `h & 7` de DS:89A6. El grosor es la entrada `(h >> 3) & 15` de DS:89D6. Se truncan por separado antes de sumarse. La base y la tapa quedan expresadas en unidades DOS, con 128 por celda. DB85h y DBA4h usan las tablas de coordenadas de textura de 8 y 4 texeles por incremento respectivamente. DBEBh y DC01h separan los materiales de tapa y lateral.
4. AF4Eh inicializa el ojo a 60. En 10849h, si la base supera el ojo actual, el actor puede pasar bajo la caja. En caso contrario, se bloquea cuando la tapa más 60 alcanza el techo o cuando la subida supera DS:A6D0, que vale 48. En 1040Ch se elige la nueva altura de apoyo. El adaptador calcula el apoyo de la celda para la cámara y la locomoción.
5. La línea de visión tiene su propia prueba. En 2B5Fh y 445Dh las cajas bloquean cuando su base está en el intervalo [48,64) o cuando la base es menor de 48 y la tapa supera 48. Esto clasifica 3 797 de las 6 250 cajas como obstáculos de puntería.

**Ejemplos comprobados.** En (87,26) de la planta 4, MAP1=2822h produce una tapa a 38. El mismo byte alto en (26,8) de la planta 9 produce 76. En (12,1) de la planta 20, MAP1=1E33h produce base 146 y grosor 48, gracias a la escala 500. La zona inferior conserva FLOR. La prueba exige los tres valores y su paso desde el suelo.

El inventario distingue el paso por debajo, la subida desde el suelo, la imposibilidad de entrar desde el suelo y los objetos FLOR sobre cajas. Las últimas columnas cuentan cambios de paso respecto a la antigua comparación `h <= 32`. No equivalen al número de destinos de campaña alcanzables. Las vistas CPU de diagnóstico se calcularon en las 32 plantas a 320 × 200 y 90°.

| Planta | Techo | Escala | Cajas | Debajo | Subida | Bloqueo | FLOR elevado | Abiertas | Cerradas |
|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1 | 100 | 256 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 2 | 100 | 256 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 3 | 100 | 256 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 4 | 100 | 256 | 335 | 71 | 120 | 144 | 1 | 10 | 0 |
| 5 | 100 | 256 | 218 | 0 | 218 | 0 | 9 | 73 | 0 |
| 6 | 100 | 256 | 307 | 5 | 254 | 48 | 44 | 245 | 0 |
| 7 | 100 | 256 | 248 | 0 | 143 | 105 | 2 | 143 | 0 |
| 8 | 100 | 256 | 153 | 10 | 114 | 29 | 2 | 116 | 0 |
| 9 | 200 | 512 | 98 | 6 | 2 | 90 | 1 | 4 | 25 |
| 10 | 100 | 256 | 60 | 51 | 9 | 0 | 0 | 0 | 0 |
| 11 | 100 | 256 | 406 | 6 | 24 | 376 | 55 | 24 | 0 |
| 12 | 100 | 256 | 197 | 0 | 48 | 149 | 17 | 28 | 0 |
| 13 | 100 | 256 | 26 | 0 | 0 | 26 | 0 | 0 | 0 |
| 14 | 100 | 256 | 23 | 0 | 16 | 7 | 2 | 11 | 0 |
| 15 | 100 | 256 | 127 | 0 | 11 | 116 | 2 | 11 | 0 |
| 16 | 100 | 256 | 130 | 0 | 71 | 59 | 0 | 69 | 0 |
| 17 | 200 | 500 | 1971 | 212 | 0 | 1759 | 0 | 48 | 14 |
| 18 | 200 | 500 | 598 | 68 | 0 | 530 | 1 | 0 | 41 |
| 19 | 200 | 500 | 525 | 105 | 0 | 420 | 1 | 14 | 25 |
| 20 | 200 | 500 | 544 | 89 | 0 | 455 | 17 | 9 | 91 |
| 21 | 100 | 256 | 114 | 20 | 63 | 31 | 5 | 44 | 0 |
| 22 | 100 | 256 | 142 | 33 | 78 | 31 | 4 | 13 | 0 |
| 23 | 100 | 256 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 24 | 100 | 256 | 28 | 0 | 28 | 0 | 0 | 0 | 0 |
| 25 | 100 | 256 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 26 | 100 | 256 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 27 | 100 | 256 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 28 | 100 | 256 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 29 | 200 | 256 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 30 | 200 | 256 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 31 | 200 | 256 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| 32 | 200 | 512 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| Total | | | 6 250 | 676 | 1 199 | 4 375 | 163 | 862 | 196 |

Los [tests de nivel](../../tests/levels.cpp) comprueban estos totales, intervalos y referencias. `Level::canStep` considera las puertas abiertas y evalúa desplazamientos entre centros. La simulación añade el estado de cada puerta, las diagonales, decorados y actores. Las pruebas de [campaña](../testing/campaign.md) tienen un propósito diferente.

## Superficies, objetos y oclusión · P1-02

La escena usa las interfaces públicas de Vortex. Se conservan el catálogo de materiales, las regiones de suelo y techo, la cuadrícula estática y los trabajadores de renderizado. Las cajas y hojas se publican mediante `world::Pose` y `first_person::MovingSurfaces`. El propio motor proyecta tanto las franjas laterales como las tapas y resuelve las profundidades. Esto conserva la zona visible bajo un dintel y encima de una caja sin rellenar toda la columna. Se excluyen tapas que miran en sentido contrario al ojo. Una vez cargadas las imágenes, el consumidor conserva las máscaras y las referencias de materiales hasta cambiar de planta.

- El nivel 1 incluye una puerta DSW02L01.IMG con 2 388 índices cero. La prueba visual reveló que tratar todas las hojas como opacas tapaba la habitación posterior. El port mantiene el calado de índice cero en las 836 colocaciones de puerta con ese índice. Solo la parte opaca de cada imagen consume profundidad visual. La hoja sigue participando en los impactos.
- En A0xx se conserva el borde indicado por los dos bits superiores del byte bajo. En 90xx se permite ver por la máscara y se bloquea el contacto. La comprobación de 108B8h a 108D8h distingue ambos tipos por el bit 0100h. Hay 210 bordes A0xx y 21 celdas 90xx. Las coberturas exactas de cada dirección siguen pendientes de capturas DOS en las plantas correspondientes.
- Las 164 colocaciones secundarias de FLOR se procesan en DD45h. En las 163 situadas sobre una caja se usa la tapa como base y se resta uno del índice. En la única situada en una diagonal, D114h de la planta 9 en (58,53), el salto con signo de DD5Bh usa el índice directo. Resulta FMEDPAK.IMG, ITEM 19. La recogida efectiva de esa pieza en el centro de una diagonal no se ha verificado.
- DEAAh lee el desplazamiento Y con signo y DEAFh aplica el techo si F incluye 32. Se encontraron 675 colocaciones con ese bit. Para cuatro objetos elevados con anclaje al techo el port da prioridad al techo. Para una bombilla en (27,70) de la planta 21, sumar la tapa a Y = −77 dejaría el anclaje fuera de la habitación. Se adopta la cota 77. Son excepciones provisionales, pendientes de contraste visual con DOS.
- CE30h, D030h y D487h asocian el bit 4 a dividir la profundidad de escala entre cuatro. Se respeta ese factor en las 253 colocaciones de árboles con F=5. Las proyecciones en D28Ah y D46Eh omiten el sprite si su profundidad es de 20 unidades o menos. La revisión de una puerta elevable detectó un decorado demasiado próximo que ocupaba casi toda la pantalla. Aplicar este recorte devolvió la vista del vano.
- En 2601h el byte +14h de cada ficha de familia selecciona la escala. El T-800 y el infiltrado usan 192/256 en la altura de los CFA. El Meta-Node usa 384/256 para ambos ejes. 2BE3h fija el Skimmer inicialmente a 60. La serie de 64 incrementos del Seeker en 2D57h vuelve al punto de partida. Se aplica según el reloj nativo. Falta reproducir la elección individual de fase y las ocho series de desplazamiento de Skimmer tras atacar.
- Tras la transformación se usa CSM101X para el infiltrado. Las poses de caída y recuperación siguen la familia 6.CFA. Durante la ráfaga se usa el fotograma de ataque de la simulación en la familia 6 para los actores 14–17 y en MNODE2.CFA para el jefe. El orden de varios fotogramas de combate y las fases de las decoraciones animadas se consideran aproximaciones. El port prepara en el banco los tipos de munición de @FLATS aun cuando carezcan de colocación inicial. Una comprobación directa añadió un cargador en (18,28) de la primera planta. La diferencia visible quedó en 167 píxeles de x 149–171 e y 121–134.

## Cámara y comparación · P1-03

115Bh y 1161h fijan ambas focales en 160. BAC4h y ED22h proyectan las coordenadas con esos valores, lo que da 90° horizontales en VGA. Se conserva la relación de 128 unidades por celda y se corrige el eje vertical por 1,2 al presentar en píxeles cuadrados. Ensanchar añade campo horizontal. El punto de apoyo se consulta en la posición de simulación. El punto de vista se retrasa 15 unidades respecto a ella según la dirección de la mirada.

En la primera traza, los ticks 786 y 792 dan x 2112 y 2097 en el primer despacho. Al girar, los ticks 861 y 891 pasan de (1842,3648,128) a (1857,3633,510). El tercer valor se mide en 512 unidades por vuelta. Los cambios concuerdan con un pivote adelantado 15 unidades. La traza posterior de la puerta también arranca en 2112 y se estabiliza en 2097.

La muestra siguiente usa SHOT24 estable y la escena de CPU sin el arma ni el HUD, observada desde (16,5, 28,5) hacia +X. Los intervalos de píxeles son semiabiertos. Se midió el error absoluto medio de luminancia en escala 0–255 con pesos RGB 0,299, 0,587 y 0,114. Las dos columnas corresponden al mismo código de TR-002 con y sin corrección del pivote.

| Región | X | Y | Sin corrección | Pivote de 15 |
|---|---|---|---:|---:|
| Pared izquierda | [0,123) | [50,150) | 8,243 | 6,132 |
| Pared derecha | [192,320) | [50,112) | 11,528 | 8,920 |
| Techo | [100,234) | [0,79) | 10,146 | 7,775 |
| Puerta | [127,190) | [79,115) | 18,409 | 17,974 |
| Suelo | [84,138) | [131,169) | 11,653 | 9,930 |

También se probaron las ocho combinaciones de reflexión y transposición de los materiales del despacho. La orientación actual minimizó el error en las dos paredes, la puerta y el suelo. En el techo la reflexión horizontal dio 7,111 frente a 7,775. Esta diferencia aislada no permite separar redondeo, fase, orientación y luz. Se conserva el muestreo compartido de los planos de Vortex. El contraste restante en la ventana de la puerta es apreciable.

## Contactos y puertas · P1-05 y P1-06

La rutina 107D0h rellena una cuadrícula local de 16 × 16 con una celda central y ocho vecinas. Los desplazamientos de DS:A5C8 y DS:A5FE son 11 y 13 subceldas. La invasión de una pared vecina equivale a radios de 40 y 24 unidades para jugador y actores. El port utiliza `vortex::slideCircle` y `world::blocksPath`. Las máscaras de DS:A3B2 y DS:A4B2 confirman los ejes diagonales de D0 y D1. Se ensayan los cruces y la visibilidad dentro de una misma mitad en (46,8) y (52,8). El inventario contiene 789 D0 y 900 D1.

| Tipo | Colocaciones | Geometría | Evidencia |
|---|---:|---|---|
| 0 | 1 031 | Giro de la hoja sobre el primer extremo | E034h–E06Bh, ángulo de la fase activa más uno en pasos de 16/512 de vuelta |
| 1 | 24 | Deslizamiento horizontal hacia el principio del segmento | C7E7h–C820h, avance de 512 bytes por fase en una imagen de 64 filas |
| 2 | 621 | Elevación vertical | C822h–C864h, salto de ocho texeles por columna |
| 3 | 302 | Dos hojas horizontales | C866h y siguientes, cuatro columnas por hoja y fase |

D82Fh, D85Dh y DF95h sitúan las caras sobre los límites de la celda. La primera puerta está en x = 19, a 2,5 celdas del centro de la posición inicial. DA50h a DB22h actualizan siete fases de apertura y un bit de cierre. Las hojas que se retraen conservan un octavo del marco al completar la fase 7. Las 1 978 instancias se prueban cerradas, en posición intermedia y en el extremo de apertura. La simulación interpola entre las fases con el contador de viaje de Vortex.

La segunda traza muestra x 2319 antes de abrir, 2368 en el tick 832 con B231h, 2417 en el 834 con B431h y 2466 en el 836 con B631h. Por tanto se avanza desde la primera fase. 108E7h comprueba que el estado de la puerta sea distinto de cero. El contacto de movimiento se desactiva al comenzar el recorrido. La línea de tiro sigue examinando la parte visible de la hoja y el mapa distingue la apertura completa.

## Verificación y límites

Las pruebas específicas de geometría y la ejecución independiente de las 32 escenas se realizaron con ASan y UBSan. El segundo ensayo usó SDL en superficie, Vortex CPU, ocho trabajadores, 320 × 200 y FOV de 90°. Se produjeron las 32 vistas iniciales, ocho giros por planta, 60 vistas de cajas y tres estados de cada familia de puertas. Se revisó visualmente una selección de estas imágenes y las cuatro familias de puertas. Las pruebas de integración generales se registran aparte.

El desplazamiento de cápsulas y círculos es continuo. Puede divergir de los límites discretos de DOS en esquinas. Las bajadas de plataforma adoptan la altura de destino sin la aceleración de caída de 10728h. La instantánea al cambiar de lado de un marco, los colores a distancia, la animación exacta de cada actor y las diferencias de muestreo entre VGA y el motor siguen abiertos. Solo la primera planta cuenta aquí con comparación visual directa frente al DOS.
