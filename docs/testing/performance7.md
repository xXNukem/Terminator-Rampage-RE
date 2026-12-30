# TR-007 · Rendimiento y memoria

Los [120 lanzamientos ABBA](../fidelity/performance7.csv) de 100 cuadros cubren las 30 condiciones. Se añaden [68 BAAB](../fidelity/long7.csv) de 240 para las series variables y planta 17, [48 con tiempo de entrada fijo](../fidelity/fixed7.csv) de 160 y [18 de enlace cruzado](../fidelity/level17.csv) de 180. Total de 254 lanzamientos y 39 240 fotogramas medidos. Los 15 de calentamiento de cada lanzamiento se excluyen.

[Instrumentación](../../tools/tr007/bench.py) en copias privadas Release O3, macOS arm64, Apple M5, 8 RenderWorkers, FOV 78°, giro 0,025 por tick, sin límite ni VSync. A usa el port y motor congelados, B el port y motor de TR-007. Las tres primeras series preceden a la última corrección de los decorados, exclusiva de 320 × 200 a 90° e inactiva en estas 30 condiciones. La serie de enlace cruzado usa el código definitivo. Los tamaños de mundo se verifican en la aplicación. La ventana Cocoa se ajusta al escritorio disponible. Los 3440 × 1440 se miden en la superficie interna completa. No se conectó un panel de esa resolución.

Cada fila de los CSV representa un proceso con su tiempo en ms, FPS, p95, p99, simulación por tick, número de ticks, geometría, materiales y actores, paso de mundo, resto del dibujo tras preparar la escena, presentación y máximo residente de /usr/bin/time. El paso de mundo forma parte de remainingDrawMs. En CPU incluye preparación interna y rasterizado de los trabajadores. En Metal mide preparación y envío en el host, incluidas las esperas observables en ese paso. No mide duración aislada del dispositivo. No se han sumado tiempos superpuestos.

Las tablas muestran medias de las estadísticas de los lanzamientos. Los percentiles son medias de percentiles por proceso. Una variación positiva supone más tiempo. No se interpreta una diferencia pequeña como mejora. La comparación principal mantiene el reloj y la presentación normales. Las tasas de presentación pueden cambiar el tramo de giro recorrido.

## ABBA con reloj real

| Ancho | Planta | Ruta | ms 006 | ms 007 | Variación | FPS 007 | p95 | p99 | Mundo 007 | Presentar 007 | MiB 007 |
|---:|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1280 | 1 | CPU | 9,353 | 9,027 | -3,482 % | 110,779 | 16,863 | 23,742 | 4,277 | 3,629 | 169,281 |
| 1280 | 1 | Metal | 13,916 | 11,575 | -16,822 % | 86,431 | 16,877 | 25,636 | 8,982 | 1,758 | 192,273 |
| 1280 | 9 | CPU | 8,194 | 8,283 | 1,087 % | 120,746 | 16,847 | 26,888 | 3,611 | 3,490 | 170,758 |
| 1280 | 9 | Metal | 13,064 | 9,735 | -25,482 % | 102,720 | 16,841 | 27,112 | 7,251 | 1,942 | 188,930 |
| 1280 | 17 | CPU | 9,903 | 9,960 | 0,570 % | 100,404 | 16,819 | 31,027 | 5,762 | 2,866 | 168,281 |
| 1280 | 17 | Metal | 11,461 | 11,429 | -0,281 % | 87,527 | 17,039 | 25,392 | 9,584 | 1,157 | 176,203 |
| 1280 | 25 | CPU | 8,255 | 12,326 | 49,318 % | 90,932 | 17,136 | 22,042 | 4,495 | 6,595 | 166,445 |
| 1280 | 25 | Metal | 13,132 | 9,885 | -24,728 % | 101,166 | 16,906 | 24,042 | 6,175 | 2,823 | 168,125 |
| 1280 | 32 | CPU | 12,977 | 9,794 | -24,526 % | 102,102 | 16,873 | 22,801 | 4,893 | 3,757 | 160,898 |
| 1280 | 32 | Metal | 11,723 | 11,442 | -2,398 % | 87,398 | 16,751 | 24,194 | 8,197 | 2,626 | 151,719 |
| 1920 | 1 | CPU | 10,557 | 10,708 | 1,437 % | 93,388 | 16,793 | 24,713 | 6,400 | 2,532 | 194,680 |
| 1920 | 1 | Metal | 15,657 | 15,011 | -4,129 % | 67,476 | 17,438 | 24,236 | 12,301 | 2,123 | 196,812 |
| 1920 | 9 | CPU | 9,764 | 9,717 | -0,483 % | 102,913 | 16,884 | 28,816 | 5,640 | 2,388 | 196,695 |
| 1920 | 9 | Metal | 11,262 | 11,383 | 1,073 % | 87,871 | 18,237 | 29,636 | 10,436 | 0,395 | 196,641 |
| 1920 | 17 | CPU | 11,394 | 11,438 | 0,387 % | 87,431 | 17,032 | 29,362 | 8,345 | 1,312 | 193,766 |
| 1920 | 17 | Metal | 13,562 | 13,972 | 3,024 % | 71,758 | 22,149 | 27,895 | 13,322 | 0,102 | 184,203 |
| 1920 | 25 | CPU | 9,745 | 13,254 | 36,001 % | 80,045 | 17,091 | 21,300 | 5,022 | 6,690 | 192,578 |
| 1920 | 25 | Metal | 12,002 | 11,643 | -2,994 % | 85,920 | 17,449 | 27,489 | 9,467 | 1,413 | 170,328 |
| 1920 | 32 | CPU | 11,590 | 11,601 | 0,092 % | 86,199 | 17,046 | 22,544 | 7,140 | 2,792 | 186,156 |
| 1920 | 32 | Metal | 13,721 | 13,661 | -0,431 % | 73,203 | 17,146 | 22,430 | 11,665 | 1,366 | 152,188 |
| 3440 | 1 | CPU | 15,321 | 16,158 | 5,463 % | 62,011 | 19,488 | 26,305 | 12,189 | 1,092 | 268,422 |
| 3440 | 1 | Metal | 23,722 | 24,483 | 3,211 % | 40,883 | 32,685 | 38,296 | 23,769 | 0,094 | 208,133 |
| 3440 | 9 | CPU | 13,498 | 15,703 | 16,338 % | 64,799 | 21,734 | 31,473 | 10,621 | 2,222 | 270,180 |
| 3440 | 9 | Metal | 17,835 | 18,151 | 1,771 % | 55,353 | 32,389 | 41,442 | 17,361 | 0,093 | 216,023 |
| 3440 | 17 | CPU | 18,914 | 18,971 | 0,300 % | 52,714 | 26,659 | 33,724 | 15,842 | 0,150 | 268,805 |
| 3440 | 17 | Metal | 25,063 | 24,697 | -1,459 % | 40,538 | 38,070 | 42,044 | 23,764 | 0,205 | 195,516 |
| 3440 | 25 | CPU | 13,148 | 13,501 | 2,688 % | 74,100 | 18,232 | 27,613 | 9,963 | 0,476 | 267,859 |
| 3440 | 25 | Metal | 15,828 | 15,766 | -0,395 % | 63,429 | 24,081 | 27,918 | 15,099 | 0,097 | 178,961 |
| 3440 | 32 | CPU | 15,897 | 16,010 | 0,710 % | 62,463 | 20,849 | 27,396 | 12,528 | 0,448 | 260,539 |
| 3440 | 32 | Metal | 19,976 | 20,062 | 0,430 % | 49,850 | 30,330 | 31,479 | 19,245 | 0,150 | 153,086 |

## Control con entradas sincronizadas

El [conductor](../../tools/tr007/bench.py) reproduce el mismo incremento temporal de 1/60 s en cada presentación de las dos copias instrumentadas, sin tocar la duración del tick ni las entradas de giro. Las diez condiciones tienen el mismo número de ticks, intervalos, llamadas, bytes de texturas, uniformes, transferencias y generaciones del atlas para cada pareja. El tiempo de pared se mide externamente al incremento. Este control separa el coste de presentar de las diferencias de escena por el reloj.

| Ancho | Planta | Ruta | ms 006 | ms 007 | Variación | FPS 007 | p95 | p99 | Mundo 007 | Presentar 007 | MiB 007 |
|---:|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1280 | 1 | Metal | 9,400 | 9,264 | -1,444 % | 107,947 | 11,358 | 12,144 | 8,196 | 0,797 | 186,617 |
| 1280 | 9 | Metal | 8,864 | 8,850 | -0,158 % | 113,006 | 10,740 | 11,399 | 6,668 | 1,940 | 187,117 |
| 1280 | 25 | CPU | 8,428 | 8,428 | 0,003 % | 118,649 | 9,146 | 9,323 | 3,388 | 4,036 | 165,805 |
| 1280 | 25 | Metal | 8,468 | 8,486 | 0,207 % | 117,845 | 9,303 | 9,811 | 5,584 | 2,662 | 181,422 |
| 1280 | 32 | CPU | 8,424 | 8,424 | -0,007 % | 118,715 | 9,120 | 9,294 | 3,869 | 3,706 | 157,398 |
| 1920 | 25 | CPU | 8,427 | 8,428 | 0,018 % | 118,650 | 9,175 | 9,363 | 3,989 | 3,162 | 191,219 |
| 3440 | 9 | CPU | 13,128 | 13,086 | -0,326 % | 76,422 | 19,930 | 20,692 | 10,398 | 0,146 | 269,375 |
| 3440 | 17 | CPU | 18,720 | 19,233 | 2,739 % | 52,014 | 26,680 | 27,358 | 16,440 | 0,144 | 265,430 |
| 3440 | 17 | Metal | 25,650 | 26,904 | 4,890 % | 37,213 | 37,699 | 39,215 | 26,547 | 0,091 | 194,242 |
| 3440 | 25 | CPU | 11,413 | 11,377 | -0,312 % | 87,992 | 16,789 | 18,210 | 8,546 | 0,158 | 265,414 |

## Planta 17 en Metal a 3440 × 1440

En TR-006 quedaron anotadas dos referencias de 24,737 y 23,839 ms. Los nuevos controles de TR-006 y TR-007 dieron 25,063 y 24,697 ms en ABBA de 100 cuadros. En BAAB de 240 dieron 24,049 y 26,277 ms. A reloj de entrada fijo, con cuatro procesos por revisión, las medias fueron 25,650 y 26,904 ms. La mediana de las medias por proceso fue 25,027 y 27,111 ms. En esta última medición la diferencia merece seguimiento. Se conservan también los valores favorables y desfavorables de las otras series.

[Enlace cruzado](../../tools/tr007/level17.py) usa las seis permutaciones de tres ejecutables. El código 6 es el control intacto. 67 enlaza los mismos objetos y escena de TR-006 contra las bibliotecas de Vortex modificadas. 7 incorpora la adopción en el port. Todos ejecutan 163 ticks, 180 cuadros, igual carga de atlas y los mismos recuentos de envío.

| Configuración | Media ms | Mediana | Mínimo | Máximo | p95 | p99 | Preparación | Mundo | Presentar |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 6 | 26,916 | 26,514 | 25,809 | 28,828 | 36,183 | 37,227 | 0,075 | 26,535 | 0,130 |
| 67 | 26,173 | 25,819 | 25,399 | 27,698 | 35,256 | 36,165 | 0,073 | 25,745 | 0,177 |
| 7 | 25,870 | 25,739 | 25,618 | 26,485 | 34,778 | 35,616 | 0,077 | 25,418 | 0,180 |

En este control no se reproduce el aumento de la serie anterior. Los rangos de las tres configuraciones se solapan y el orden de los promedios se invierte respecto a la serie de 160 cuadros. No se ha demostrado una aceleración ni un coste fijo de los nuevos shaders. Un perfil de tiempos de GPU y control de frecuencias permitiría separar la espera del host de la ejecución en el dispositivo.

## Residencia y trabajo por fotograma

Los [contadores SDL](../../tools/tr007/measure_calls.cpp) rodean sólo renderWithRegions tras el calentamiento. En Metal cuentan las regiones de copia a búfer, bytes de uniformes, regiones de textura RGBA8 y llamadas a SDL_DrawGPUPrimitives. Los intervalos se identifican por lotes de cuatro vértices y el bloque de 1936 bytes de los planos. Son contadores de órdenes en la API. El tráfico físico del dispositivo y las transferencias fuera del mundo quedan sin instrumentar. En las filas CPU los contadores de llamadas GPU valen cero por construcción. No se contó el número interno de intervalos de RenderWorkers. La presentación CPU entrega su textura a SDL por la ruta existente.

En las 30 corridas Metal de TR-007 de la primera serie, el atlas de mundo tiene una generación, incluida su creación. No hubo reconstrucciones por fotograma. Las variantes de actores se incorporan al aparecer. Los contadores medios por cuadro de los procesos abarcan 1975–11 516 intervalos y 29,7–118,6 llamadas, 86 762–2 044 360 bytes de búfer, 55 474–228 370 de uniformes y 63 955–1 525 430 de cargas de textura. Se preserva el atlas residente. No se lee el destino en el juego. La prueba de captura sí hace lectura.

Las imágenes de mundo ocupan 3 440 640–8 429 568 bytes de datos de color en la aplicación. Las imágenes de actores de CPU y Metal suman de 447 604 a 3 314 144 bytes de índices y color por proceso medido. El máximo residente va de 151,5 a 216,2 MiB en Metal y de 160,7 a 270,6 MiB en CPU. Se trata de la memoria del proceso, sin atribuirla íntegramente al motor.

Dos anomalías de la serie corta merecen contexto. En planta 25 CPU a 1280 y 1920 el tiempo medio creció un 49,3 % y un 36,0 %. Una ejecución en cada caso pasó a unos 16,4 ms y el juego avanzó 88 ticks. Con reloj fijo la diferencia cae por debajo de 0,1 % en las dos condiciones. Tampoco se reproduce el salto de CPU de planta 9 a 3440. No se han eliminado esos lanzamientos. La investigación exhaustiva de rendimiento queda separada de esta entrega.
