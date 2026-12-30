# TR-005 · Rendimiento medido en macOS

**Hay una señal de regresión en Metal a alta frecuencia.** En la planta 17, la serie larga con los ejecutables Release sin instrumentar tarda un 2,14 % más por cuadro y la serie instrumentada un 6,11 % más. El rango de las repeticiones impide atribuir una magnitud estable a una corrección concreta. La primera serie de 360 presentaciones en cada planta queda cerca de 60 FPS incluso con VSync y límite desactivados. En esa serie la diferencia absoluta del tiempo total queda por debajo de 0,37 %. Se conservaron todos los resultados, incluido el peor.

## Condiciones

Apple M5, macOS arm64, SDL3, Vortex 84cf046, Release, ocho trabajadores, 1 280 × 720 tanto en la textura de mundo como en la salida de la prueba, FOV 78°, aspecto automático, giro 0,025 por subpaso, sin límite y VSync 0 verificado. Se descartaron 15 presentaciones de calentamiento en cada lanzamiento. A es la recompilación de TR-004, B es TR-005. La [sonda](../../tools/tr005/bench.py) instrumenta copias privadas y conserva los archivos de aplicación. Se mide con el reloj de SDL desde antes de preparar la escena hasta publicar el campo de luz, incluyendo la selección de sprites y la preparación de superficies. Dibujo es el resto del intervalo de dibujo e incluye interfaz y entrega a SDL. Presentación incluye SDL_RenderPresent. Los envíos GPU son asíncronos. No son marcas del tiempo interno del procesador gráfico.

Las celdas representan TR-004 → TR-005. Unidades en ms por cuadro salvo simulación, en ms por subpaso. Se promedian dos ejecuciones y sus dos P95. El porcentaje compara el tiempo total, de modo que un número positivo indica más tiempo. Las pasadas de 360 y 1 512 son ABBA con reloj real. Las dos series de 756 fijan un subpaso por presentación para recorrer exactamente los mismos giros con el mismo contenido de partida inicial.

| Planta, ruta y cuadros | Simulación | Preparación | Dibujo restante | Presentación | Total | P95 | Cambio |
|---|---:|---:|---:|---:|---:|---:|---:|
| 1 Metal 360 | 0,0041 → 0,0038 | 0,0384 → 0,0414 | 8,406 → 8,945 | 8,080 → 7,563 | 16,627 → 16,631 | 17,076 → 17,071 | +0,02 % |
| 1 CPU 360 | 0,0097 → 0,0090 | 0,0835 → 0,0874 | 6,940 → 6,928 | 9,417 → 9,475 | 16,540 → 16,600 | 17,023 → 17,026 | +0,36 % |
| 9 Metal 360 | 0,0028 → 0,0023 | 0,0227 → 0,0232 | 9,563 → 9,784 | 7,111 → 6,910 | 16,797 → 16,800 | 18,765 → 18,946 | +0,02 % |
| 9 CPU 360 | 0,0058 → 0,0054 | 0,0380 → 0,0390 | 7,589 → 7,610 | 8,891 → 8,804 | 16,616 → 16,555 | 16,998 → 16,998 | -0,37 % |
| 17 Metal 360 | 0,0029 → 0,0026 | 0,0527 → 0,0540 | 9,843 → 10,698 | 6,654 → 5,806 | 16,637 → 16,637 | 17,104 → 17,067 | +0,00 % |
| 17 CPU 360 | 0,0047 → 0,0042 | 0,0920 → 0,0889 | 7,132 → 7,161 | 9,315 → 9,257 | 16,638 → 16,592 | 17,009 → 17,019 | -0,27 % |
| 25 Metal 360 | 0,0031 → 0,0028 | 0,0281 → 0,0290 | 7,344 → 7,516 | 9,118 → 8,953 | 16,564 → 16,573 | 17,176 → 17,108 | +0,05 % |
| 25 CPU 360 | 0,0078 → 0,0078 | 0,0563 → 0,0571 | 6,912 → 6,818 | 9,497 → 9,606 | 16,583 → 16,596 | 17,049 → 17,054 | +0,08 % |
| 32 Metal 360 | 0,0023 → 0,0021 | 0,0166 → 0,0187 | 7,976 → 7,888 | 8,558 → 8,623 | 16,633 → 16,626 | 17,099 → 17,099 | -0,04 % |
| 32 CPU 360 | 0,0054 → 0,0047 | 0,0324 → 0,0335 | 6,953 → 6,875 | 9,452 → 9,564 | 16,553 → 16,580 | 17,054 → 17,021 | +0,16 % |
| 17 Metal 1 512 | 0,0032 → 0,0027 | 0,0348 → 0,0361 | 9,215 → 10,023 | 0,652 → 0,452 | 9,925 → 10,532 | 13,162 → 14,365 | +6,11 % |
| 17 Metal 756 BAAB | 0,0028 → 0,0026 | 0,0616 → 0,0583 | 9,602 → 10,517 | 0,451 → 0,776 | 10,204 → 11,435 | 15,174 → 16,704 | +12,07 % |
| 1 Metal 756 BAAB | 0,0043 → 0,0045 | 0,0393 → 0,0485 | 8,592 → 9,962 | 0,613 → 0,424 | 9,283 → 10,476 | 11,715 → 13,599 | +12,86 % |
| 17 Metal 756 ABBA | 0,0028 → 0,0025 | 0,0626 → 0,0571 | 9,760 → 9,904 | 0,499 → 0,451 | 10,358 → 10,449 | 13,620 → 13,713 | +0,88 % |
| 1 Metal 756 ABBA | 0,0040 → 0,0036 | 0,0390 → 0,0414 | 8,439 → 8,564 | 0,679 → 0,668 | 9,194 → 9,314 | 11,262 → 11,904 | +1,30 % |

Datos por ejecución con P99, subpasos y orden en [360](../fidelity/performance5.csv), [1 512](../fidelity/long5.csv), [control de 756](../fidelity/control5.csv) y [control de 756 invertido](../fidelity/repeat5.csv).

## Segunda serie larga, sin instrumentación

Se usaron los binarios macOS de ambas carpetas de compilación con 1 512 presentaciones por proceso, sin recompilar la escena dentro de la sonda. Dibujo incluye preparación en esta tabla.

| Orden | FPS | Total ms | Dibujo ms | Presentación ms | P95 ms | P99 ms | Subpasos |
|---|---:|---:|---:|---:|---:|---:|---:|
| TR-005 | 94,13 | 10,624 | 10,086 | 0,509 | 14,711 | 16,521 | 876 |
| TR-004 | 98,66 | 10,136 | 9,518 | 0,593 | 13,948 | 14,532 | 836 |
| TR-004 | 97,68 | 10,237 | 9,637 | 0,575 | 13,825 | 14,753 | 844 |
| TR-005 | 98,18 | 10,186 | 9,575 | 0,586 | 13,579 | 14,704 | 840 |

En esta segunda serie el tiempo medio pasa de 10,1865 a 10,4048 ms. La [bajada histórica del 7,3 % en FPS](performance4.md) era de TR-003 a TR-004. Se usó como control la versión de entrada recompilada en el mismo equipo, no un promedio tomado en otra sesión. En la serie instrumentada larga la variación de preparación es de 0,0013 ms y la simulación por subpaso se reduce. La mayor variación se concentra en el resto del dibujo. Al fijar las entradas, la primera pasada de cada planta es muy diferente de la segunda. En 1 la misma versión B llega a 11,6465 y 9,3063 ms. El solapamiento entre trabajo de CPU, ejecución en GPU y presentación impide identificar por estos tiempos un cambio de coste de un shader concreto. Queda para TR-006 aislar el tiempo de GPU en un régimen de presentación estable.

## Reproducción

Los scripts instrumentados usan los árboles CMake locales de tipo Unix Makefiles, las dos copias de código y los archivos privados de entrada. Ejecutar por separado, sin otras pruebas gráficas simultáneas. La última orden corresponde al ejecutable de entrega y se repite en el orden indicado con la otra ruta `build/baseline5`.

```sh
python3 -B tools/tr005/bench.py
python3 -B tools/tr005/bench.py --long
python3 -B tools/tr005/bench.py --fixed
python3 -B tools/tr005/bench.py --reverse
app=build/release/TerminatorRampageRE.app/Contents/MacOS/TerminatorRampageRE
"$app" --data-dir "$PWD/research/tr005/original" --benchmark --windowed --frames 1512 --level 17 --renderer gpu --width 1280 --height 720 --fov 78 --aspect auto --no-vsync
```
