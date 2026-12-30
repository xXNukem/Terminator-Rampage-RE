# TR-005 · P1-02 · Geometría, índice de color e iluminación

**PARTIALLY RESOLVED.** Hay errores medibles en la proyección de los planos y en el color de salida. Se mantuvo el criterio de [TR-004](../known-issues.md). Las coincidencias de cámaras entre renderizadores y las de datos no bastan para cerrar esta incidencia.

## Experimento emparejado

Se congelaron el código y los archivos de TR-004 antes de empezar. [visual.cpp](../../tools/tr005/visual.cpp) llama a la misma escena que `--original` con 320 × 200, campo de referencia 90°, ojo a 60 unidades y lectura de la textura antes de escalar. Las dos compilaciones y los dos renderizadores usan el mismo estado por pareja. Se contrastan contra la misma página A000h obtenida en copias independientes del ejecutable comercial con DOSBox-X normal, 30 000 ciclos. El [inventario de vistas](views5.csv) conserva pivote, ojo, rumbo, altura de techo, ciclo, luces, origen, materiales de referencia, distancia frontal aproximada en pasos de ocho unidades y desigualdades entre renderizadores.

* Las 32 cámaras con sufijo 0 son las de [TR-004](world4.md). Sirven para medir la regresión histórica. No se garantiza igualdad de fase de todos los actores ni de vectores internos de proyección con el DOS.
* Las 96 cámaras adicionales son tres por planta. [El selector](../../tools/tr005/viewpoints.cpp) visitó 16 posiciones junto a emisores, 16 junto a objetos, 4 caras A0, 15 volúmenes, 5 diagonales, 4 puertas, 4 rejas y 32 vistas en profundidad. En esta serie se desactivaron los enemigos de ambos lados para aislar materiales y se invalidó la caché de luces al colocar el ojo. Permanecen elementos de mapa que pueden tener fase propia. Enemigos y oclusión de la columna se observan también en [impactos](hits5.md).
* La primera serie de laboratorio reveló un error de instrumentación. Al modificar solo 81ECh quedaba la proyección de suelo y techo del rumbo anterior. En 1-1 y 1-3 los patrones seguían avanzando en la misma dirección aun mirando a 384 y 0. La discrepancia afectaba incluso al material, entre FLRCHIP y FLRCPT01. [La sonda definitiva](../../tools/tr005/world.py) solicita el giro por la ruta de entrada 1920h desde dos unidades antes del rumbo objetivo. El salto de 1A02h a 1A0Ch ejecuta E77Eh y renueva los vectores. Se repitieron las 96 capturas, exigiendo ojo, altura, rumbo, planta, población y estado de luz. Se descartó la primera serie para el contraste de TR-005.
* Cada toma nueva contiene 64 000 índices VGA, 3 368 bytes de estado desde 79DEh, 4 096 bytes de remapeo desde el segmento de 8AD4h, 2 812 bytes desde 1012h y 768 bytes del DAC. Los volúmenes y luces se verifican también con [levels](../../tests/levels.cpp). De 6 250 BOX hay 1 199 transitables por arriba, 676 por debajo y 4 375 bloqueantes. Se conservan las 210 caras A0 y los 626 emisores fijos, de radios 320, 480, 640 y 800, con 287, 55, 192 y 92 entradas. El contraste histórico de 32 tablas devuelve cero diferencias de posición, radio o lista activa.

## Qué cambió entre TR-003 y TR-004

[variants.py](../../tools/tr005/variants.py) compila copias de la escena de entrada variando de forma independiente el pivote y el ancla de selección de emisores. Se mantienen los recursos y el renderizado de Vortex. [camera5.csv](camera5.csv) da cada una de las 96 regiones. Los datos originales son [TR-003](world4-tr003.csv) y [TR-004](world4-tr004.csv).

| Cálculo de la cámara histórica | Superior | Media | Inferior |
|---|---:|---:|---:|
| TR-003 | 16,93193 | 13,74183 | 15,36870 |
| TR-004 con pivote continuo anterior | 16,93193 | 13,74192 | 15,36870 |
| TR-004 con ancla de luces anterior | 17,02727 | 13,84433 | 15,37160 |
| TR-004 | 17,02727 | 13,84433 | 15,37160 |
| TR-005 | 17,02727 | 13,79069 | 15,37160 |

El desplazamiento de 15 unidades por el seno DOS truncado cambia la fase de textura. Revertir solo ese cambio reproduce TR-003 con residuo máximo 0,00241 en una región. La otra sustitución no cambia el error medido. Se mantiene la cámara cuantizada, respaldada por las coordenadas del original. Una distancia frontal aproximada en pasos de ocho unidades y el material central describen la vista, no todos los píxeles de una región.

| Vista y región | Rumbo | Distancia | Suelo / techo / frente | Luces activas con jugador | Cambio absoluto por pivote |
|---|---:|---:|---|---:|---:|
| 14-0 superior | 62 | 105 | FLR01L05 / CEILNG05 / ELEV05 | 1 | 2,718 |
| 12-0 inferior y media | 492 | 217 | FLR01L12 / CEILNG06 / SPELEV | 2 | 2,656 y 2,577 |
| 23-0 superior | 431 | 97 | FLR01L21 / CEILNG21 / ELEV05 | 2 | 2,228 |
| 2-0 inferior | 82 | 97 | FLR03L02 / CEILNG02 / WH18L02 | 6 | 2,205 |

## Qué se recuperó del color

El DAC de las 96 tomas concuerda en todos sus canales con la expansión entera `(v*255+31)/63`. Replicar bits difiere en 131 canales de cada paleta. La tabla de 16 × 256 tiene una sola firma en estas tomas. La prueba compara bytes de lectura antes del escalado y del perfil de pantalla. No hay indicios de una segunda conversión sRGB en esa lectura. No se ha medido la emisión física de la pantalla.

Modificar la copia convencional de la tabla permitía reconocer sprites pero dejaba inalterados los planos. [page.py](../../tools/tr005/page.py) conserva el mapa EMS, accede al banco activo por la misma vía que 69FAh y restaura el mapa. En seis vistas se produjeron seis páginas de diagnóstico por cámara con imagen intacta, índice previo, fila, material, U y V. V codifica además dos bits de material para descartar píxeles ajenos al banco. La máscara se construye antes de comparar el índice final. [texels.py](../../tools/tr005/texels.py) cruza esas lecturas con variantes de textura y de paleta blanca de la escena pública.

| Concordancia sobre suelo y techo de 1-1, 1-2, 1-3, 17-2, 25-1 y 31-2 | Píxeles de 68 711 |
|---|---:|
| Tabla DOS aplicada a su propio índice y fila frente al VGA visible | 68 711 |
| Material | 66 574 |
| Material y ambas coordenadas | 440 |
| Material e índice previo | 22 517 |
| Ganancia equivalente a la fila | 61 497 |
| Material, índice y ganancia de fila | 19 861 |

El desglose está en [texels5.csv](texels5.csv). En 1-3, (42,21) se lee CEILNG01, material 5, U 2 V 63 en DOS y U 2 V 1 en la escena. El índice 60 se repite y la fila 0 deja el mismo color. La igualdad RGB en ese píxel ocultaba una divergencia previa. E37Eh y E77Eh emplean coordenadas partidas, profundidad entera con signo, centro 159,99 y focal 160. El giro usa 511 menos el rumbo. E5B9h, E605h, E609h y E720h preparan e incrementan la muestra antes de escribir en parejas. La escena continua toma un rayo por columna. No se ha reemplazado la rasterización del motor.

## Fuentes, saturación y efectos

C410h calcula el máximo más un cuarto entero del mínimo de los desplazamientos absolutos. C467h deja a máxima intensidad la mitad interior y divide el resto en intervalos enteros de `max(1,(radio/2)/13)`. Domina la fuente más intensa. Agotar una fuente devuelve 14. En C459h la inversión de acarreo seguida de JAE limita el mínimo final a 12. TR-004 confundía el centinela con una ganancia ambiental distinta de 46. [lighting.h](../../src/render/lighting.h) separa ahora ambas operaciones y mantiene la aproximación RGB de la fila 12, 92/255. Se prueban las fronteras de nueve radios. La orientación del muro se trata en C499h con penalización de ocho filas en C436h. El campo publicado de paso 32 aún no discrimina cada cara. No se han añadido luces ni sombras ajenas al original.

Se han recuperado altas y bajas de efectos mediante 10A99h y CF54h. El ancla de pared usa la posición anterior al choque. Para penetración se usa la del actor. La chispa de arma normal dura dos ciclos con radio 500, la automática en pared cuatro. M30S, M30C y M30HE usan radio 1 000 con 12, 7 y 6 ciclos. El efecto extra de Meta-Node tiene radio 500 y nueve ciclos. Véanse [disparos](hits5.md) y [pruebas](../../tests/fidelity.cpp). La luz del jugador alterna 1 100 y 1 500. Se conserva el fogonazo enemigo en el CFA 8.

[death.py](../../tools/tr005/death.py) aísla la primera actualización posterior a una herida letal, sin la chispa de disparo. Se preparó una ficha con salud −300 a 512 unidades del pivote y se siguieron 79DEh, 7A9Eh, 20A2h y 8ACEh. 27F2h asigna radio 300 en las coordenadas de la baja. El límite es el byte +0Eh sin su bit alto, comprobado en CF39h. Se registran ciclos con luz y el valor de Z del efecto en estas posiciones. La tabla de luces propiamente dicha contiene X, Y y radio.

| Familia | Planta | X,Y | Z | +0Eh | Contador 8ACEh en las muestras | Límite del efecto |
|---|---:|---|---:|---:|---|---:|
| Skimmer | 4 | 7360,448 | −5 | 146 | 19–36 | 18 |
| Seeker | 4 | 192,448 | 37 | 140 | 19–29 | 12 |
| T-800 | 13 | 7488,4416 | 30 | 138 | 19–28 | 10 |
| Infiltrator | 13 | 9024,3776 | 25 | 138 | 19–28 | 10 |
| Meta-Borg | 24 | 7360,5696 | 0 | 135 | 19–25 | 7 |
| Meta-Guard | 24 | 6208,3392 | 0 | 135 | 19–25 | 7 |
| Meta-Node | 32 | 6208,7488 | 0 | 134 | 19–24 | 6 |

El [registro de las siete bajas](death5.csv) distingue las lecturas del reloj del contador de dibujo. En Seeker se vieron once valores de 8ACEh, de 19 a 29. En el último, el fotograma +0Dh ya ha alcanzado 12 y el registro se libera en el siguiente pulso. Se utiliza el límite de doce actualizaciones del efecto, sin atribuir doce ciclos completos de visibilidad al muestreo. En todas las familias la sonda comprueba el contador local hasta su último valor y la liberación inmediatamente posterior.

La captura ordinaria del jefe se interrumpió durante el montaje. Para medir solo la duración mecánica se inhibió la transición de 0DFCh en una copia de laboratorio. No se atribuyen seis cuadros visibles a la campaña. El Seeker que detona por contacto sigue por 2E2Dh con radio 500. El [estado de las luces](../../src/simulation/game.cpp) se actualiza al simular y se guarda independientemente de la ficha y su representación gráfica. [encounters](../../tests/encounters.cpp) recorre las siete duraciones y [replay](../../tests/replay.cpp) verifica la restauración superpuesta de dos efectos. No se ha demostrado la fase visual exacta de cada explosión ni el caso de agotamiento del grupo DOS de efectos.

## Comparación visual

[visual5.csv](visual5.csv) contiene 3 072 filas con media de los errores absolutos de canal en la escala 0–255, máximo, percentil 95 superior y porcentaje de píxeles idénticos en los tres canales. El área compartida con DOS comprende 19 544 píxeles por imagen. En intervalos semiabiertos se usan Y [21,65) con X [42,278), Y [75,125) con X [10,92) o [181,242), e Y [140,170) con X [50,117). Son zonas predominantemente de techo, pared y suelo. Una pared próxima puede ocupar las tres. Para comparar CPU y Metal se usa todo el mundo, 64 000 píxeles por imagen, sin HUD.

| Serie | Pareja | MAE TR-004 | MAE TR-005 | Máximo TR-005 | Píxeles exactos TR-005 |
|---|---|---:|---:|---:|---:|
| 32 heredadas | CPU / DOS | 15,69254 | 15,67292 | 255 | 24,4880 % |
| 32 heredadas | Metal / DOS | 15,69254 | 15,67292 | 255 | 24,4880 % |
| 32 heredadas | CPU / Metal | 0 | 0 | 0 | 100 % |
| 96 nuevas | CPU / DOS | 12,70700 | 12,71232 | 255 | 31,2681 % |
| 96 nuevas | Metal / DOS | 12,70670 | 12,71202 | 255 | 31,2680 % |
| 96 nuevas | CPU / Metal | 0,00449 | 0,00450 | 125 | 99,9609 % |

En la serie nueva coinciden íntegramente CPU y Metal en 53 de 96. Se mantienen los 32 pares históricos. La selección de blancos y el estado de iluminación proceden de la simulación común. La pequeña diferencia de lectura entre dispositivos tiene máximos locales apreciables.

En las 32 cámaras de entrada mejora la región media de cuatro y ninguna empeora. En las 96 adicionales las medias CPU pasan de 12,01302 a 12,01108 arriba, de 13,65385 a 13,67119 en la zona media y permanecen en 12,92408 abajo. Mejora una región superior y 16 medias. **Empeoran siete regiones medias.** No se ajustó ninguna constante según el promedio ni se hicieron excepciones por superficie.

* En 11-2, frente a TT01L11 a distancia 209, la zona media empeora 4,07259. En los 1 942 píxeles antes a ganancia 46, el índice de base del port representa en promedio RGB (117,120,130) y DOS muestra (24,24,36). El MAE del grupo pasa de 11,98 a 26,97. Consultar fuera del juego la fila 12 por índice de entrada en esos mismos píxeles daría 6,81.
* En 24-3, frente a WO03L21 a distancia 2 769, la zona media mejora 0,74191. Los 1 053 píxeles con ganancia 46 pasan de 10,99 a 5,95 y la consulta de tabla daría 2,13. Ese último cálculo aísla el error de usar una ganancia escalar. No es el resultado producido por el port.

Las hojas locales `captures/tr005/world/floor-01.png` a `floor-32.png` muestran DOS, TR-004 CPU, diferencia ×3, TR-005 CPU y diferencia ×3. Cada directorio `planta-vista` guarda las cinco imágenes en bruto, las seis diferencias por pareja y los histogramas por índice de referencia. Los seis diagnósticos de planos incluyen `plane.csv` y `probe.png`. [metrics.py](../../tools/tr005/metrics.py) reconstruye las hojas. Todos los materiales de juego, capturas y volcados quedan en la máquina del usuario.

## Límite técnico y reproducción

La vista `first_person::View` con `PreparedRayScene`, regiones, máscaras y superficies móviles publica `IndexedLightField`. El camino CPU y `SceneMaterials` de GPU emplean ganancias. La ruta de tablas de `IndexedLighting` para cuadrícula no acepta esta escena como simple sustitución del campo. Reproducir la traducción arbitraria de índice por muestra y la fase de los planos requiere soporte compatible para esta escena en ambas rutas o una composición pública equivalente. No se ha modificado Vortex ni añadido un segundo rasterizador al consumidor.

Falta contrastar texel, fila y color final de paredes y sprites en ambas caras de una reja, la fase de los efectos visibles y la relación de las muestras de borde entre dispositivos. Persiste una diferencia real incluso donde se conoce la fila. El siguiente contraste debe seguir el primer U,V divergente y la traducción de índice de una misma muestra antes de comparar el cuadro completo.

Para repetir con los archivos de laboratorio, mantener la copia de entrada y los datos privados. Las herramientas de captura requieren DOSBox-X y Clang. El análisis usa NumPy y Pillow.

```sh
cmake --build build/release --target tr_viewpoints tr_world_pairs tr_world_compare
build/release/tr_viewpoints > research/tr005/views.csv
python3 -B tools/tr005/world.py --read
python3 -B tools/tr005/death.py --read
build/release/tr_world_pairs "$PWD/research/tr005/scene5"
build/release/tr_world_compare
research/tr005/py tools/tr005/metrics.py
research/tr005/py tools/tr005/texels.py
```

Sin `--read` se generan nuevas ejecuciones en las carpetas de laboratorio. Para una serie nueva reservar primero otra copia del archivo de medición. La captura histórica procede de `research/tr004/worldB`. Los pares finales se repitieron con la compilación Release definitiva y coincidieron byte por byte con los medidos.
