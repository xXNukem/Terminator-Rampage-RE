# TR-006 · P1-02 · Coordenadas de textura y selección de fila

**Se recuperó la regla de los planos en las muestras de laboratorio. La escena continua aún diverge de DOS.** Las 59 724 lecturas de suelo y techo reproducen la dirección, el índice fuente, la fila y el índice VGA al evaluar la aritmética original. La aplicación usa las regiones de Vortex, con una muestra por píxel y una tabla de color por material de la región. En una reja de la planta 16, las dos caras y el ventilador se verificaron con la escena de TR-006 en CPU y Metal. Ambos dispositivos coinciden en esas dos vistas y se separan de DOS en cobertura y coordenadas.

## Rectificación del inventario de TR-005

La máscara de [texels5.csv](texels5.csv) cubre los doce primeros bloques de 4096 bytes del banco EMS. La planta 31 declara un solo material de plano. En 31-2 entraron también 3973 muestras del muro 10 y 5014 del 11. El CSV privado guarda 99 píxeles más en Y = 99 que el resumen histórico excluía. Se mantiene la exclusión para conservar el denominador original de **68 711 = 59 724 de planos + 8987 de muros**.

Una dirección de EMS dentro del bloque es `64*V+U` para los planos y `64*U+V` para los muros. Los 8987 índices de estos dos muros coinciden con la textura leída por Art al interpretar el bloque por columnas. La orientación del recurso en el port ya es correcta.

## Primera divergencia en un plano

[La sonda de extremos](../../tools/tr006/uv/vectors.py) repite en planta 1 la entrada de giro por 1920h y el recálculo de E77Eh. En cada toma guarda la imagen, luces, DAC y dos tablas de cien filas de cuatro palabras con signo, apuntadas por 8B90h y 8B94h. Se probaron rumbos 384, 128, 0, 0, 1, 40, 471 y 511, con pivotes pares e impares. Las ocho lecturas dan centro (159,99), focal horizontal y vertical 160, ojo 60 y límites inclusivos de (0,0) a (319,199). Se contrastaron los **1600 pares de extremos**, incluidos los próximos al horizonte, sin discrepancias. Algunos de esos extremos se precalculan aunque el programa rellene la banda central sin consultar el texel.

1. E79Dh y E895h empiezan en divisor 2 y avanzan desde Y = 99 en sentidos opuestos. Para una diferencia vertical positiva `h`, la profundidad es `D = (160*h)/(abs(y-99)+2)` y el lateral en cada extremo es `±((159*D)/160)`. Las divisiones son enteras. Para la vista 1-3 en (42,21), con techo 100, se obtienen 80 y ±79. La proyección pública `planes::projectRow` parte del centro del píxel y da profundidad `6400/78,5`, aproximadamente 81,53. Aquí ya difieren antes de escoger el material.
2. A142h aplica la dirección `511-rumbo`, dobla cada operando y retiene la palabra alta con signo de cada producto antes de sumar. Después se divide por dos mediante desplazamiento aritmético. Para el caso anterior los extremos capturados son (−40,39) y (39,39). E382h y E38Bh aportan por separado las mitades enteras del ojo (8128,177).
3. E3FBh y E40Ah dividen por 320 la diferencia en 16.16, truncando hacia cero. E544h duplica el paso ya truncado. E5B9h y E720h avanzan **antes** de escribir los dos píxeles de la pareja. El texel de (42,21) resulta U = 2, V = 63. La proyección continua da U = 2, V = 1. Ambos texeles tienen índice 60, por lo que la diferencia se perdía al comparar solo RGB.

[El control numérico](../../tools/tr006/uv/compare.cpp) emplea las tablas trigonométricas del port y consulta `composeHorizontalSpan` en la posición de cada muestra. Verifica direcciones contra EMS sin generar un cuadro de juego. En las seis vistas con diagnóstico EMS se contrastó también `projectRow` con `plane_material::coordinates` a focal 160. Las coordenadas de esa consulta geométrica coinciden en 439 puntos. Aumentar en una unidad el rumbo de la consulta da 491. Estas dos cifras aíslan el cálculo de las coordenadas, sin oclusión o prueba de identidad del material. Un giro o un desplazamiento fijo de la textura no recuperan las divisiones, los extremos ni la escritura por parejas.

## Iluminación de los planos

E957h toma los dos extremos anteriores, los duplica para recuperar unidades del mundo y conserva el ojo entero. EA75h y EA9Ah eligen la fuente más intensa en **nueve puntos**, situados en las ocho divisiones de la fila. Para cada eje y para `n = 0…8` el punto de consulta es `ojo + 2*A + floor(2*(B-A)*n/8)`. La [ley radial de los planos](table6.md) multiplica por 13 antes de dividir por el semirradio. La rama de muro C467h divide por pasos enteros y suma uno.

En 320 columnas se forman ocho intervalos de 40 píxeles. B7EBh parte de F010h para la fila cero. Para cada intervalo se inicia el acumulador en `F010h + 256*filaInicial` y se añade después de cada pareja `trunc(256*(filaFinal-filaInicial)/19)`. El 19 sale de `(319-0)>>4`. La parte baja inicial 10h interviene hasta que se sustituye por el índice del texel para consultar la tabla. El acumulador continúa con su fracción original. La fila 13 puede producir relleno de techo en E6BCh. La máscara histórica solo acepta filas 0–12 y no cuenta ese relleno.

| Prueba de selección en la dirección recuperada | Filas iguales a DOS de 59 724 |
|---|---:|
| C410h en la posición del texel, coordenadas multiplicadas por dos | 57 837 |
| EA9Ah en esa posición | 59 359 |
| C410h en los nueve puntos e interpolación por parejas | 57 981 |
| EA9Ah en los nueve puntos e interpolación por parejas | 59 724 |

En 1-1, (68,88), C410h da 1 y EA9Ah da 0, igual al VGA. En (84,89) la evaluación puntual da 2 y 1 respectivamente. La interpolación desde los límites del intervalo recupera la fila 0. [El verificador](../../tools/tr006/uv/compare.py) calcula el material desde las celdas y el techo de la planta, y el índice desde la imagen original. Reproduce las 11 823 muestras de 1-1, 10 596 de 1-2, 13 212 de 1-3, 3584 de 17-2, 16 252 de 25-1 y 4257 de 31-2. Son comprobaciones del diagnóstico.

En las lecturas del juego mediante [las sondas de escena](../../tools/tr006/probes.py), 58 673 muestras conservan la categoría de plano, 57 898 el material y 56 612 el material y la fila. En CPU se conservan también material e índice en 17 892 y los tres campos en 17 625. En Metal las cifras son 17 886 y 17 619. Coinciden 17 894 y 17 888 colores RGB respectivamente, incluidos colores repetidos.

## Muros y objeto a ambos lados de una reja

La [sonda de caras](../../tools/tr006/uv/grate.py) guarda seis páginas por pose en copias independientes. Registra el control, índice fuente, fila, identificador, U y V cambiando las copias residentes de las tablas y los bancos EMS. Usa la conmutación 4E02h de 69FAh y restaura el banco anterior. En paredes se conserva el índice cero de las máscaras. En la planta 16 se localiza FAN.CFA en la tabla de 8ECAh y se fija el fotograma 0 mediante sus desplazamientos. En las últimas dos páginas el bloque comprimido contiene la coordenada más uno en cada píxel opaco, con la máscara del fotograma 0. La lectura de tabla convencional permite identificar los sprites por separado. Los enemigos se desactivaron para aislar las superficies. No se modificaron los 60 archivos de entrada.

* En planta 7, la celda (12,12) está marcada 9012h. Su imagen WSET1L07.SET, fotograma 1, tiene **cero texeles transparentes**. Es un control de muro. Los ojos son (1600,1329) a rumbo 0 y (1600,1870) a rumbo 256.
* En planta 16, la celda (94,37) contiene WO08L17.IMG con **2116 texeles transparentes** de 4096. Los ojos son (12096,4529) a rumbo 0 y (12096,5070) a rumbo 256. El ventilador se sitúa en (12096,4672), delante de la reja en la primera vista y detrás en la segunda. El recuento incluye todas las apariciones visibles del mismo material en la vista. Otros 32 píxeles de sprite de la toma frontal conservan el índice en ambas páginas de coordenadas y se verificaron solo como índice, fila 4 y salida VGA. Se excluyeron del recuento de FAN.

[La lectura independiente de TR-006](../../tools/tr006/uv/current.py) etiqueta las texturas en una copia privada conservando máscaras y selección de tabla. Se verificó que el índice leído del recurso en las coordenadas del port, pasado por la tabla elegida y la paleta, da el RGB de la ejecución normal en todas las muestras con material compartido. En DOS se comprobó esa cadena en todas las muestras de la tabla. Las columnas de coincidencia comparan **el port con DOS**. U,V y fila exigen el mismo material. RGB compara toda la selección DOS.

| Vista y material | Muestras DOS | Mismo material | También U,V | También U,V y fila | RGB igual en CPU y en Metal frente a DOS |
|---|---:|---:|---:|---:|---:|
| 7 norte, bloque 17 | 6824 | 6651 | 0 | 0 | 1466 |
| 7 sur, bloque 17 | 6901 | 6803 | 487 | 250 | 1951 |
| 16 frente, reja 58 | 1181 | 632 | 0 | 0 | 117 |
| 16 reverso, reja 58 | 3773 | 2682 | 291 | 147 | 857 |
| 16 frente, FAN | 5037 | 4917 | 842 | 842 | 2257 |
| 16 reverso, FAN | 410 | 176 | 0 | 0 | 42 |
| 31-2, bloque 10 | 3973 | 3848 | 12 | 12 | 2883 |
| 31-2, bloque 11 | 5014 | 4828 | 76 | 76 | 1755 |

Las cuatro vistas de 7 y 16 coinciden entre CPU y Metal en los 256 000 píxeles de mundo. En la lectura adicional de 31-2 hay 133 píxeles distintos entre dispositivos fuera de los 8987 del contraste. Se fijó la fase gráfica inicial en estas cinco lecturas. El contraste histórico de 128 vistas conserva su propio contador de tiempo.

En planta 7, (110,68) ya corresponde al muro en DOS, con U,V = (0,0) e índice 61. La escena continua sigue mostrando techo, material 8. En la primera cara el recorte de la superficie va de X 110 a 206 e Y 68 a 144 en DOS y de X 111 a 208 e Y 69 a 145 en el port. En la cara contraria pasa de X 110–207 e Y 68–144 a X 110–209 e Y 69–146. En las muestras compartidas el desfase de U toma 1 o 2 en la primera cara y 0, 1 o 2 en la contraria. La fila de textura también cambia de fase dentro de una misma columna.

B95Ch y B98Eh restan 30 antes del recorte de profundidad en BD39h. B9B2h y C91Dh vuelven a sumarlos para proyectar. C8A6h usa incrementos de doce bits fraccionarios. C950h divide por la profundidad con signo y suma el centro 159. C99Ah conserva la última dirección de la columna y C99Eh rellena los huecos hacia atrás. C525h usa un incremento vertical 16.16 truncado. La cámara pública usa el centro de píxel, la fracción de intersección y la altura continua. Las diferencias persisten en caras sin recorte próximo. El desplazamiento del ojo para compensar 30 unidades sería incorrecto.

En 16, (152,66) de la vista frontal ya presenta U,V del ventilador (38,0) frente a (37,0), índices 91 y 41. En el reverso, (158,88) da (40,2) frente a (40,1), índices 47 y 119. Las 5447 muestras de FAN usan fila cero. Las 4954 de la reja alternan entre 0 y 1 según la paridad de X e Y. C57Ch y C63Ah intercambian las dos tablas incluso al saltar un hueco. En 31-2 se cuentan 8733 alternancias de 0 y 1, y 254 muestras de fila 3. La [rama de muros lejanos](table6.md) no usa esa alternancia. La lectura del banco por sí sola no identifica qué llamada produjo cada una de las 254 muestras.

## Decisión sobre la API de Vortex

Se probaron los perfiles públicos de altura en copias de TR-005 sin variar los recursos, la focal ni el punto de vista. [El control](../../tools/tr006/uv/profiles.py) exige que la copia continua reproduzca los 128 cuadros CPU archivados byte a byte. Los errores se miden en las tres regiones históricas unidas.

| Perfil de WallRows | MAE 32 históricas | MAE 96 adicionales | Vistas que mejoran / empeoran / iguales |
|---|---:|---:|---|
| Continuous | 15,67292 | 12,71232 | Referencia |
| Opening | 15,43411 | 12,50046 | 108 / 19 / 1 |
| Paired sin base fija | 15,79177 | 12,58102 | 71 / 56 / 1 |

Opening redondea márgenes y desplazamiento por separado y Paired cuantiza alturas pares. Ninguno reproduce la selección proyectada de columnas de C950h. En las 6824 muestras de la primera cara de 7, ambos siguen con cero coincidencias simultáneas de U y V. Se conserva la proyección regional. Tampoco se desplazan ni invierten las texturas.

`renderGridPlanes` comparte las distancias superior e inferior y redondea el paso antes de rotar. `composeHorizontalSpan` permite evaluar una coordenada ya preparada. `PreparedSpanScene` y sus intervalos no sustituyen por sí solos la oclusión con regiones, superficies móviles y sprites de `renderWithRegions`. Para reproducir las diferencias observadas haría falta una política pública compatible para entradas de fila independientes, cobertura de columna y alternancia de tabla por píxel, o una composición pública con esas mismas garantías. El diagnóstico no interviene en la aplicación.

## Reproducción privada

Con el árbol de referencia de TR-005 en `research/tr006/base`, `build/baseline6`, las capturas anteriores y la copia limpia en `research/tr006/original`, desde la raíz se usaron los siguientes comandos. El lanzador privado `research/tr005/py` selecciona Python con NumPy y Pillow. La última consulta de planos requiere además las lecturas de historial de TR-006. Las sondas de DOSBox-X requieren Clang y CPU normal a 30 000 ciclos. Las capturas son sensibles a la fase de arranque. Se descartaron los intentos que permanecieron en la introducción y se redujo el registro residente en planta 16 a los 22 campos originales.

```sh
mkdir -p research/tr006/uv
research/tr005/py tools/tr006/uv/surfaces.py
python3 -B tools/tr006/uv/vectors.py
python3 -B tools/tr006/uv/grate.py north south front back
research/tr005/py tools/tr006/uv/compare.py
research/tr005/py tools/tr006/uv/walls.py
research/tr005/py tools/tr006/uv/surfaces.py --views
research/tr005/py tools/tr006/uv/profiles.py
research/tr005/py tools/tr006/uv/current.py --planes
```

Para conservar los volcados, añadir `--read` a vectors.py, grate.py y current.py. Los archivos de control se guardan bajo `research/tr006/uv`. Los diagnósticos C++ enlazan con Vortex mediante el enlace del árbol de referencia. La comparación de la versión actual compila además la escena y el lector de tablas vigentes.
