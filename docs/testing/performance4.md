# TR-004 · Comprobación de rendimiento

Se comparó TR-003 recompilado desde la copia de entrada y TR-004 en Release, mismo Vortex 84cf046, Apple M5, macOS arm64, SDL3, ocho trabajadores de dibujo y los mismos archivos privados. Se comprobó el dispositivo real y la textura de mundo y salida de 1280 × 720, FOV 78°, aspecto automático, VSync 0. Cada proceso presenta 15 cuadros de calentamiento. La rotación es 0,025 radianes por subpaso. El reloj de juego sí cambió, de 60 a 54,619537 subpasos/s. El ángulo alcanzado en un cuadro concreto no es necesariamente idéntico.

Cada celda contiene dos medias, TR-003 → TR-004. Se alternaron dos pasadas por versión en orden ABBA. Los percentiles son la media de los percentiles de cada pasada, en milisegundos por cuadro. Dibujo incluye preparación y envío de la escena. La presentación incluye SDL_RenderPresent. No hay consultas temporales internas de Metal.

| Planta y serie | FPS | P95 ms | P99 ms | Dibujo ms | Presentación ms |
|---|---:|---:|---:|---:|---:|
| 1 CPU, 360 | 119,40 → 119,46 | 9,15 → 9,07 | 9,31 → 9,25 | 4,58 → 4,56 | 3,71 → 3,73 |
| 1 Metal, 360 | 110,95 → 111,72 | 11,22 → 11,01 | 11,98 → 11,32 | 8,06 → 8,03 | 0,89 → 0,85 |
| 17 CPU, 360 | 119,09 → 119,08 | 9,20 → 9,15 | 9,38 → 9,31 | 5,51 → 5,55 | 2,81 → 2,77 |
| 17 Metal, 360 | 103,90 → 95,72 | 13,16 → 15,69 | 13,80 → 16,79 | 8,83 → 9,77 | 0,73 → 0,61 |
| 17 Metal, 756 | 102,80 → 101,85 | 13,10 → 13,14 | 13,38 → 13,57 | 9,03 → 9,15 | 0,66 → 0,63 |
| 17 Metal, 1 512 | 98,99 → 91,79 | 13,59 → 16,15 | 14,21 → 16,94 | 9,51 → 10,36 | 0,57 → 0,51 |
| 17 CPU, 240, límite 60 | 59,89 → 59,89 | 16,67 → 16,67 | 16,67 → 16,67 | 6,85 → 6,57 | 0,18 → 0,19 |
| 17 Metal, 240, límite 60 | 59,75 → 59,86 | 16,72 → 16,67 | 16,92 → 16,67 | 10,59 → 9,32 | 0,13 → 0,19 |

**La planta 17 en Metal requiere seguimiento.** En 360 y 1 512 cuadros sin límite bajó un 7,9 % y un 7,3 %. El incremento se observa en dibujo. En la serie larga el coste medio de simulación por subpaso bajó de 0,0031 a 0,0030 ms. El resultado depende del intervalo, con −0,9 % en 756 cuadros. Los 240 cuadros a 60 FPS no muestran pérdida del promedio en ninguna de las dos rutas.

Se hicieron dos controles temporales fuera del producto. En copias de `app.cpp` se alimentó exactamente un subpaso por presentación. Con 756 giros por versión y el mismo orden BAAB se obtuvieron 98,10 → 97,78 FPS (−0,3 %), P95 13,26 → 13,31 y P99 13,59 → 13,95 ms. Al intercambiar únicamente las frecuencias del reloj de ambas versiones, las dos pasadas de TR-003 dieron 90,62 y 107,33 FPS y las de TR-004 104,52 y 108,24. La gran dispersión y el distinto tiempo de presentación impiden identificar una causa única. No se descarta una regresión para usuarios de Metal sin límite. No se cambió la calidad, el renderizador, la tasa de la prueba de producto ni el reloj recuperado para mejorar estas cifras.

El [coste de audio](../fidelity/audio4.md) se midió por separado. Los registros privados están en `research/tr004/perf.log`, `sync.log`, `perf-long.log`, `clock.log` y `perf-limited.log`. Los dos ejecutables de control solo existen en esa zona de investigación.

```sh
app=build/release/TerminatorRampageRE.app/Contents/MacOS/TerminatorRampageRE
"$app" --data-dir "$HOME/Desktop/RAMPAGE" --benchmark --windowed --frames 1512 --level 17 --renderer gpu --width 1280 --height 720 --fov 78 --aspect auto --no-vsync
"$app" --data-dir "$HOME/Desktop/RAMPAGE" --benchmark-limited --fps 60 --windowed --frames 240 --level 17 --renderer gpu --width 1280 --height 720 --fov 78 --aspect auto --no-vsync
```
