# TR-006 · Coste de las variantes en Release

Se conservaron las dos series, [ABBA de 150 presentaciones](../fidelity/performance6.csv) y [BAAB de 360](../fidelity/long6.csv). Cada fila de los CSV representa un lanzamiento. A corresponde al port de entrada, B al producto con traducción por índice. Hay 152 lanzamientos y 29 520 cuadros medidos. Los 15 de calentamiento de cada lanzamiento quedan fuera de los tiempos.

[La herramienta](../../tools/tr006/bench.py) instrumenta copias privadas de `Scene` con dos marcas de reloj y cuenta los recursos al destruir la escena. El resto del ejecutable usa los objetos Release de cada versión, el mismo checkout 84cf046, Apple M5, macOS arm64, ocho RenderWorkers disponibles, FOV 78°, aspecto automático, giro 0,025 por paso, VSync 0 y sin límite de FPS. Se mantiene la simulación con el reloj de SDL. El número de pasos figura en el CSV. Las distintas tasas de presentación pueden cambiar el tramo de giro recorrido.

La textura verificada de mundo fue 1280 × 720, 1920 × 1080 y 3440 × 1440. Las ventanas fueron respectivamente de 1280 × 720 y, en los dos tamaños superiores, 1470 × 809 por el escritorio disponible. En las cuatro pasadas de planta 1 Metal a 1920 fue 1470 × 811. La comparación antes/después de cada grupo conserva el mismo tamaño. Es una medición de superficie interna completa. No se conectó un monitor 3440 × 1440.

## Interpretación

* El ancho indica la resolución anterior correspondiente. En cada pareja se promedian las dos medias y los dos percentiles de lanzamiento. Cambio positivo indica más tiempo. Las columnas a partir de FPS describen TR-006. Los CSV conservan las mismas magnitudes de TR-005. La simulación se mide en ms por subpaso. El resto en ms por cuadro. Preparación incluye publicación de poses, geometría y materiales antes de crear la vista. Dibujo incluye el resto del trabajo de Vortex, HUD y envío a SDL. Presentación mide `SDL_RenderPresent`. No son marcas independientes de ejecución interna de la GPU.
* El coste de preparación en las pasadas cortas va de 0,0115–0,0813 ms en TR-005 a 0,0225–0,0972 ms. La CPU del hilo principal decide pares por región y variantes de actor. El resolutor de muros toma datos inmutables y puede ser llamado por los trabajadores. No se fuerza paralelismo sobre el hilo propietario del dispositivo.
* En las cinco plantas el almacenamiento RGB lógico de superficies pasa de 0,23–0,57 a 3,28–8,04 MiB, exactamente 14 veces. Las tablas fuente ocupan 4096 bytes y los 14 juegos de 256 colores, 10 752 bytes. Se generan 3584 entradas RGB una sola vez por escena. Se evitan la retícula temporal de 176 × 176, sus emisores puntuales de relleno y el precalentamiento de todas las familias CFA. El banco de sprites con sus máscaras ocupa al final de las muestras cortas 0,45–3,38 MiB frente a 22,47–25,21 MiB. El conjunto de combinaciones vistas puede crecer en una partida larga hasta cambiar de planta.
* Cada una de las 60 pasadas Metal cortas informa de una sola generación del atlas de mundo. No se reconstruye al seleccionar otra fila. El banco de actores tiene revisión aparte y puede provocar cargas al mostrar una combinación nueva. Los descriptores de escena, posiciones y parejas regionales se siguen preparando por cuadro. Los bytes de banco excluyen estructuras, alineación y recursos internos de GPU. RSS es el pico de proceso de `/usr/bin/time -l`. Su rango en las pasadas cortas fue de 187,36–297,94 MiB y 151,47–274,16 MiB.
* No hay una regresión de tiempo total sostenida en la planta 17. Metal a 3440 da −7,64 % y −11,52 % en ambas series. A 1280 la repetición cae a −0,05 %. En planta 1 Metal a 3440 la primera serie empeora 4,86 % y la segunda mejora 3,87 %. Los saltos de casi 33 % en CPU coinciden con cambios grandes del tiempo de presentación alrededor de 60 FPS. Las dos pasadas por versión y el ritmo del compositor impiden presentar estos resultados como una aceleración estable. No se ha modificado la resolución, la calidad ni el reloj para obtenerlos.

## Serie de 150 cuadros

| Ancho | Planta | Ruta | ms TR-005 | ms TR-006 | Δ % | FPS TR-006 | P95 | P99 | Sim. por paso | Prep. | Dibujo | Pres. | MiB RSS |
|---:|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1280 | 1 | Metal | 9,729 | 9,489 | -2,47 | 105,4 | 11,10 | 12,06 | 0,0044 | 0,066 | 8,677 | 0,609 | 187,0 |
| 1280 | 1 | CPU | 12,575 | 8,446 | -32,84 | 118,4 | 9,26 | 12,74 | 0,0055 | 0,078 | 4,537 | 3,685 | 165,9 |
| 1280 | 9 | Metal | 12,435 | 11,063 | -11,03 | 97,7 | 16,87 | 17,59 | 0,0024 | 0,049 | 6,283 | 4,247 | 191,4 |
| 1280 | 9 | CPU | 6,573 | 6,501 | -1,09 | 153,8 | 16,87 | 18,76 | 0,0033 | 0,048 | 3,465 | 2,561 | 171,0 |
| 1280 | 17 | Metal | 10,052 | 9,764 | -2,87 | 102,4 | 16,82 | 22,50 | 0,0036 | 0,056 | 8,586 | 0,698 | 175,8 |
| 1280 | 17 | CPU | 8,024 | 8,171 | 1,83 | 122,4 | 16,79 | 17,20 | 0,0048 | 0,056 | 5,396 | 2,321 | 168,3 |
| 1280 | 25 | Metal | 8,605 | 8,200 | -4,71 | 122,0 | 16,77 | 17,24 | 0,0036 | 0,037 | 5,714 | 1,983 | 170,8 |
| 1280 | 25 | CPU | 6,628 | 6,691 | 0,95 | 149,5 | 16,87 | 17,25 | 0,0044 | 0,041 | 3,605 | 2,530 | 168,3 |
| 1280 | 32 | Metal | 10,252 | 10,002 | -2,44 | 100,0 | 16,77 | 17,35 | 0,0023 | 0,023 | 7,877 | 1,694 | 151,7 |
| 1280 | 32 | CPU | 7,887 | 8,115 | 2,90 | 123,2 | 16,77 | 17,25 | 0,0032 | 0,025 | 5,056 | 2,518 | 160,9 |
| 1920 | 1 | Metal | 16,782 | 16,742 | -0,24 | 59,7 | 17,38 | 21,89 | 0,0046 | 0,070 | 13,205 | 3,175 | 201,5 |
| 1920 | 1 | CPU | 9,354 | 9,101 | -2,70 | 109,9 | 16,83 | 18,46 | 0,0051 | 0,073 | 6,884 | 1,691 | 195,7 |
| 1920 | 9 | Metal | 9,887 | 9,716 | -1,73 | 102,9 | 17,21 | 21,65 | 0,0026 | 0,047 | 8,889 | 0,435 | 197,6 |
| 1920 | 9 | CPU | 8,194 | 8,243 | 0,61 | 121,3 | 16,95 | 19,62 | 0,0034 | 0,051 | 5,882 | 1,835 | 197,3 |
| 1920 | 17 | Metal | 16,108 | 13,628 | -15,39 | 73,6 | 19,63 | 22,59 | 0,0033 | 0,067 | 13,114 | 0,102 | 184,0 |
| 1920 | 17 | CPU | 13,136 | 9,673 | -26,36 | 103,4 | 16,84 | 20,23 | 0,0042 | 0,062 | 8,179 | 1,036 | 193,5 |
| 1920 | 25 | Metal | 10,635 | 10,619 | -0,15 | 94,2 | 16,91 | 18,05 | 0,0034 | 0,038 | 9,197 | 1,020 | 179,7 |
| 1920 | 25 | CPU | 8,222 | 8,402 | 2,19 | 119,0 | 16,88 | 17,34 | 0,0041 | 0,041 | 5,550 | 2,323 | 193,7 |
| 1920 | 32 | Metal | 12,268 | 12,008 | -2,12 | 83,3 | 17,15 | 19,44 | 0,0022 | 0,023 | 10,757 | 0,815 | 152,9 |
| 1920 | 32 | CPU | 9,890 | 9,894 | 0,04 | 101,1 | 16,81 | 17,26 | 0,0030 | 0,026 | 7,519 | 1,859 | 186,4 |
| 3440 | 1 | Metal | 22,355 | 23,441 | 4,86 | 42,7 | 32,21 | 35,11 | 0,0038 | 0,068 | 22,913 | 0,087 | 208,8 |
| 3440 | 1 | CPU | 15,157 | 15,018 | -0,92 | 66,6 | 18,23 | 24,13 | 0,0050 | 0,081 | 14,277 | 0,197 | 271,0 |
| 3440 | 9 | Metal | 18,501 | 18,335 | -0,90 | 54,6 | 30,32 | 35,65 | 0,0023 | 0,053 | 17,731 | 0,091 | 215,4 |
| 3440 | 9 | CPU | 13,017 | 12,950 | -0,51 | 77,2 | 19,97 | 24,95 | 0,0033 | 0,056 | 12,303 | 0,153 | 274,0 |
| 3440 | 17 | Metal | 26,783 | 24,737 | -7,64 | 40,5 | 37,73 | 40,98 | 0,0026 | 0,095 | 24,121 | 0,086 | 195,3 |
| 3440 | 17 | CPU | 17,542 | 17,538 | -0,03 | 57,0 | 26,12 | 28,47 | 0,0035 | 0,091 | 16,921 | 0,144 | 268,9 |
| 3440 | 25 | Metal | 14,399 | 14,492 | 0,64 | 69,0 | 21,95 | 26,99 | 0,0031 | 0,037 | 13,971 | 0,096 | 184,1 |
| 3440 | 25 | CPU | 12,089 | 11,845 | -2,02 | 84,4 | 16,83 | 21,38 | 0,0041 | 0,045 | 10,821 | 0,519 | 269,4 |
| 3440 | 32 | Metal | 16,693 | 16,119 | -3,44 | 62,0 | 27,56 | 28,12 | 0,0019 | 0,023 | 15,565 | 0,115 | 153,2 |
| 3440 | 32 | CPU | 14,145 | 14,128 | -0,12 | 70,8 | 20,38 | 21,97 | 0,0028 | 0,030 | 13,314 | 0,360 | 260,3 |

## Serie de 360 cuadros

| Ancho | Planta | Ruta | ms TR-005 | ms TR-006 | Δ % | FPS TR-006 | P95 | P99 | Sim. por paso | Prep. | Dibujo | Pres. | MiB RSS |
|---:|---:|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| 1280 | 17 | Metal | 16,659 | 16,651 | -0,05 | 60,1 | 17,05 | 17,47 | 0,0030 | 0,079 | 9,481 | 6,995 | 172,1 |
| 1280 | 17 | CPU | 16,623 | 11,487 | -30,90 | 108,7 | 16,83 | 17,18 | 0,0047 | 0,094 | 6,025 | 5,207 | 173,1 |
| 1280 | 1 | CPU | 16,606 | 16,588 | -0,11 | 60,3 | 17,00 | 17,26 | 0,0094 | 0,142 | 7,066 | 9,270 | 167,6 |
| 1920 | 17 | Metal | 17,138 | 16,751 | -2,26 | 59,7 | 18,64 | 19,53 | 0,0027 | 0,076 | 13,124 | 3,477 | 181,1 |
| 1920 | 17 | CPU | 16,619 | 16,645 | 0,16 | 60,1 | 17,05 | 17,44 | 0,0036 | 0,091 | 9,205 | 7,263 | 190,8 |
| 3440 | 17 | Metal | 26,943 | 23,839 | -11,52 | 42,0 | 35,59 | 37,46 | 0,0024 | 0,092 | 23,392 | 0,275 | 192,9 |
| 3440 | 17 | CPU | 19,162 | 19,251 | 0,47 | 51,9 | 25,66 | 26,62 | 0,0034 | 0,097 | 17,766 | 1,293 | 265,9 |
| 3440 | 1 | Metal | 22,203 | 21,345 | -3,87 | 46,9 | 29,05 | 31,05 | 0,0037 | 0,065 | 21,128 | 0,085 | 215,0 |
