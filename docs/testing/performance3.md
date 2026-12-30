# TR-003 · Rendimiento de Release

Apple M5 de 16 GiB, arm64, macOS 26.6.2, Apple Clang 21, SDL 3.4.22 y Vortex 8187cc4. Ocho RenderWorkers. Se contrastó el ejecutable de TR-002 conservado antes de editar el código con el de TR-003 sobre los mismos archivos. Cada caso usa ventana, 1280 × 720 tanto en la textura del mundo como en la salida de SDL, FOV horizontal de 78°, aspecto automático y VSync desactivado. Se comprobó el backend real en el registro, incluido Metal para GPU.

Se parte de la entrada de diagnóstico de cada planta, se realizan 15 presentaciones de calentamiento y se gira 0,025 radianes por paso a 60 Hz. Se miden 360 cuadros con el limitador de la aplicación desactivado y 120 en la pasada que solicita 60 FPS. Al fijar el número de cuadros, la distancia angular final puede variar. El sistema de ventanas y la pantalla pueden imponer esperas aunque SDL informe de VSync 0.

Los tiempos están en ms. La simulación se expresa por paso, el resto por cuadro. P95 y P99 corresponden a los tiempos totales ordenados, con índice entero inferior de la fracción de N−1. Dibujo incluye preparación de escena y HUD. Presentación incluye SDL_RenderPresent. No son consultas de tiempo interno de Metal. El tiempo total incluye la espera del limitador en la última variante.

```sh
app=./build/release/TerminatorRampageRE.app/Contents/MacOS/TerminatorRampageRE
for n in 1 9 17 25 32
do
  for b in cpu gpu
  do
    "$app" --data-dir "$HOME/Desktop/RAMPAGE" --benchmark --frames 360 --windowed --level "$n" --renderer "$b" --width 1280 --height 720 --fov 78 --aspect auto --no-vsync
    "$app" --data-dir "$HOME/Desktop/RAMPAGE" --benchmark-limited --fps 60 --frames 120 --windowed --level "$n" --renderer "$b" --width 1280 --height 720 --fov 78 --aspect auto --no-vsync
  done
done
```

Para los pares finales se ejecutó primero el binario de TR-002 sin límite y después los dos casos de TR-003. El archivo local de referencia es `research/tr3/tr002`. Las tablas conservan también las pasadas intermedias. Los valores antiguos del [informe de TR-002](performance.md) se obtuvieron en otra sesión de medición.

## Comparación de la última serie

| Planta | Backend | TR-002 FPS | TR-003 FPS | Cambio FPS | Cambio dibujo en ms | Con límite a 60 |
|---:|---|---:|---:|---:|---:|---:|
| 1 | CPU | 119.30 | 119.36 | 0.0 % | +0.072 | 59.85 |
| 1 | Metal | 115.69 | 106.79 | -7.7 % | +1.463 | 59.32 |
| 9 | CPU | 119.44 | 119.40 | 0.0 % | +0.270 | 59.82 |
| 9 | Metal | 113.96 | 113.20 | -0.7 % | +0.090 | 59.65 |
| 17 | CPU | 119.13 | 113.69 | -4.6 % | +1.188 | 59.80 |
| 17 | Metal | 106.85 | 93.01 | -13.0 % | +1.842 | 59.69 |
| 25 | CPU | 119.31 | 119.36 | 0.0 % | +0.057 | 59.82 |
| 25 | Metal | 119.39 | 119.23 | -0.1 % | +0.084 | 59.81 |
| 32 | CPU | 119.40 | 119.37 | 0.0 % | -0.046 | 59.80 |
| 32 | Metal | 116.92 | 114.77 | -1.8 % | +0.260 | 59.87 |

## Serie 5 · Binario final

| Planta | Motor | Variante | FPS | Media | P95 | P99 | Dibujo | Presentación | Simulación |
|---:|---|---|---:|---:|---:|---:|---:|---:|---:|
| 1 | CPU | TR-002 | 119.30 | 8.382 | 9.022 | 9.270 | 4.249 | 4.053 | 0.00394 |
| 1 | CPU | TR-003 | 119.36 | 8.378 | 8.984 | 9.263 | 4.321 | 3.978 | 0.00513 |
| 1 | CPU | TR-003 a 60 | 59.85 | 16.709 | 16.669 | 16.673 | 6.436 | 0.190 | 0.00759 |
| 1 | Metal | TR-002 | 115.69 | 8.644 | 9.868 | 10.130 | 7.383 | 1.195 | 0.00314 |
| 1 | Metal | TR-003 | 106.79 | 9.364 | 11.466 | 11.992 | 8.847 | 0.454 | 0.00337 |
| 1 | Metal | TR-003 a 60 | 59.32 | 16.859 | 17.703 | 18.538 | 12.124 | 0.118 | 0.00566 |
| 9 | CPU | TR-002 | 119.44 | 8.372 | 9.068 | 9.353 | 4.633 | 3.668 | 0.00288 |
| 9 | CPU | TR-003 | 119.40 | 8.375 | 9.061 | 9.274 | 4.903 | 3.396 | 0.00376 |
| 9 | CPU | TR-003 a 60 | 59.82 | 16.718 | 16.669 | 16.671 | 6.314 | 0.204 | 0.00595 |
| 9 | Metal | TR-002 | 113.96 | 8.775 | 10.663 | 11.229 | 6.806 | 1.901 | 0.00289 |
| 9 | Metal | TR-003 | 113.20 | 8.834 | 10.824 | 11.142 | 6.896 | 1.869 | 0.00261 |
| 9 | Metal | TR-003 a 60 | 59.65 | 16.764 | 16.667 | 16.667 | 7.834 | 0.097 | 0.00277 |
| 17 | CPU | TR-002 | 119.13 | 8.394 | 9.181 | 9.356 | 5.589 | 2.730 | 0.00249 |
| 17 | CPU | TR-003 | 113.69 | 8.796 | 11.056 | 11.604 | 6.777 | 1.938 | 0.00506 |
| 17 | CPU | TR-003 a 60 | 59.80 | 16.723 | 16.667 | 16.669 | 6.705 | 0.128 | 0.00502 |
| 17 | Metal | TR-002 | 106.85 | 9.359 | 11.998 | 12.920 | 8.395 | 0.903 | 0.00177 |
| 17 | Metal | TR-003 | 93.01 | 10.752 | 15.219 | 15.710 | 10.237 | 0.441 | 0.00285 |
| 17 | Metal | TR-003 a 60 | 59.69 | 16.754 | 16.667 | 16.667 | 10.189 | 0.086 | 0.00430 |
| 25 | CPU | TR-002 | 119.31 | 8.382 | 9.214 | 9.437 | 4.357 | 3.939 | 0.00569 |
| 25 | CPU | TR-003 | 119.36 | 8.378 | 9.026 | 9.204 | 4.414 | 3.877 | 0.00666 |
| 25 | CPU | TR-003 a 60 | 59.82 | 16.716 | 16.671 | 16.673 | 6.196 | 0.233 | 0.00860 |
| 25 | Metal | TR-002 | 119.39 | 8.376 | 9.102 | 9.312 | 5.185 | 3.121 | 0.00339 |
| 25 | Metal | TR-003 | 119.23 | 8.387 | 9.096 | 9.337 | 5.269 | 3.040 | 0.00355 |
| 25 | Metal | TR-003 a 60 | 59.81 | 16.720 | 16.667 | 16.667 | 7.162 | 0.085 | 0.00384 |
| 32 | CPU | TR-002 | 119.40 | 8.375 | 9.086 | 9.268 | 4.647 | 3.644 | 0.00266 |
| 32 | CPU | TR-003 | 119.37 | 8.378 | 9.106 | 9.378 | 4.601 | 3.690 | 0.00420 |
| 32 | CPU | TR-003 a 60 | 59.80 | 16.724 | 16.669 | 16.670 | 6.328 | 0.196 | 0.00534 |
| 32 | Metal | TR-002 | 116.92 | 8.553 | 9.969 | 10.312 | 5.964 | 2.518 | 0.00176 |
| 32 | Metal | TR-003 | 114.77 | 8.713 | 10.968 | 11.787 | 6.224 | 2.414 | 0.00280 |
| 32 | Metal | TR-003 a 60 | 59.87 | 16.702 | 16.667 | 16.667 | 7.963 | 0.099 | 0.00340 |

## Variabilidad y mediciones intermedias

Las cuatro series siguientes permiten observar la influencia del entorno. Se registran por separado y no se promedian con el ejecutable definitivo. La primera coincidió con compilaciones y validaciones concurrentes y carga del sistema superior a 50. En la segunda la carga descendió de 5,48 a 4,76 y al principio quedaban procesos de diagnóstico. La tercera invirtió el orden de los binarios y mostró un límite efectivo cercano a 60 FPS con varios milisegundos dentro de la presentación. La cuarta se hizo con el paso de enemigos corregido y antes de integrar la última selección de impactos en la aplicación. En parte de ella se compiló la prueba de puntería. En las series 1, 2 y 4 se midió TR-003 antes de TR-002. La quinta usa el ejecutable final, una vez terminadas las pruebas de las tres configuraciones.

La escena GPU mantiene trabajo de preparación en CPU. El coste de publicación del campo de luz depende de la posición cuantizada y del destello. Durante un giro también se mueve el ojo respecto al pivote. Estas medidas agregadas no aíslan el coste de cada operación. Para separar el efecto de iluminación de las esperas de presentación hacen falta tiempos por etapa y una trayectoria idéntica por cuadro.

### Serie 1 · Revisión intermedia

| Planta | Motor | Variante | FPS | Media | P95 | P99 | Dibujo | Presentación | Simulación |
|---:|---|---|---:|---:|---:|---:|---:|---:|---:|
| 1 | CPU | TR-002 | 48.21 | 20.744 | 48.421 | 70.234 | 20.121 | 0.401 | 0.00826 |
| 1 | CPU | TR-003 | 33.62 | 29.746 | 76.120 | 107.892 | 29.011 | 0.442 | 0.01180 |
| 1 | CPU | TR-003 a 60 | 43.73 | 22.869 | 39.450 | 55.469 | 20.559 | 0.522 | 0.01273 |
| 1 | Metal | TR-002 | 35.42 | 28.231 | 37.974 | 44.117 | 27.640 | 0.319 | 0.00776 |
| 1 | Metal | TR-003 | 33.75 | 29.633 | 39.354 | 46.205 | 29.053 | 0.315 | 0.01216 |
| 1 | Metal | TR-003 a 60 | 33.61 | 29.756 | 39.889 | 44.396 | 28.868 | 0.313 | 0.01087 |
| 9 | CPU | TR-002 | 50.07 | 19.972 | 43.542 | 70.626 | 19.275 | 0.459 | 0.00624 |
| 9 | CPU | TR-003 | 54.56 | 18.330 | 39.098 | 56.210 | 17.651 | 0.428 | 0.00790 |
| 9 | CPU | TR-003 a 60 | 49.39 | 20.247 | 31.117 | 32.865 | 16.836 | 0.502 | 0.00919 |
| 9 | Metal | TR-002 | 37.56 | 26.627 | 48.992 | 63.745 | 26.038 | 0.309 | 0.00594 |
| 9 | Metal | TR-003 | 34.58 | 28.916 | 56.381 | 83.416 | 28.388 | 0.289 | 0.00735 |
| 9 | Metal | TR-003 a 60 | 38.96 | 25.666 | 42.306 | 48.701 | 24.601 | 0.310 | 0.00721 |
| 17 | CPU | TR-002 | 38.62 | 25.892 | 51.735 | 83.858 | 25.135 | 0.389 | 0.00547 |
| 17 | CPU | TR-003 | 36.81 | 27.169 | 56.831 | 100.674 | 26.526 | 0.397 | 0.00933 |
| 17 | CPU | TR-003 a 60 | 40.86 | 24.475 | 46.464 | 59.277 | 22.915 | 0.397 | 0.00890 |
| 17 | Metal | TR-002 | 32.77 | 30.516 | 43.719 | 55.389 | 29.996 | 0.298 | 0.00472 |
| 17 | Metal | TR-003 | 31.90 | 31.346 | 44.728 | 49.828 | 30.800 | 0.311 | 0.00861 |
| 17 | Metal | TR-003 a 60 | 32.71 | 30.570 | 45.025 | 50.257 | 29.623 | 0.338 | 0.00878 |
| 25 | CPU | TR-002 | 75.35 | 13.272 | 21.739 | 27.065 | 12.686 | 0.378 | 0.00760 |
| 25 | CPU | TR-003 | 65.70 | 15.220 | 25.262 | 31.419 | 14.571 | 0.401 | 0.01172 |
| 25 | CPU | TR-003 a 60 | 56.04 | 17.843 | 22.056 | 27.371 | 12.890 | 0.382 | 0.01185 |
| 25 | Metal | TR-002 | 55.70 | 17.955 | 26.593 | 30.558 | 17.443 | 0.278 | 0.00761 |
| 25 | Metal | TR-003 | 53.69 | 18.624 | 28.951 | 32.120 | 18.137 | 0.277 | 0.01005 |
| 25 | Metal | TR-003 a 60 | 50.35 | 19.862 | 28.479 | 31.654 | 18.262 | 0.319 | 0.01066 |
| 32 | CPU | TR-002 | 64.09 | 15.602 | 29.750 | 42.980 | 14.938 | 0.462 | 0.00447 |
| 32 | CPU | TR-003 | 59.35 | 16.848 | 40.099 | 58.795 | 16.151 | 0.486 | 0.00742 |
| 32 | CPU | TR-003 a 60 | 50.12 | 19.951 | 32.741 | 38.334 | 16.138 | 0.411 | 0.00814 |
| 32 | Metal | TR-002 | 54.29 | 18.421 | 32.338 | 34.812 | 17.924 | 0.279 | 0.00416 |
| 32 | Metal | TR-003 | 53.22 | 18.791 | 34.387 | 38.849 | 18.304 | 0.285 | 0.00730 |
| 32 | Metal | TR-003 a 60 | 45.02 | 22.214 | 36.995 | 41.157 | 19.468 | 0.319 | 0.00894 |

### Serie 2 · Revisión intermedia

| Planta | Motor | Variante | FPS | Media | P95 | P99 | Dibujo | Presentación | Simulación |
|---:|---|---|---:|---:|---:|---:|---:|---:|---:|
| 1 | CPU | TR-002 | 88.74 | 11.269 | 14.582 | 16.072 | 10.808 | 0.308 | 0.00617 |
| 1 | CPU | TR-003 | 88.55 | 11.293 | 14.740 | 15.689 | 10.701 | 0.400 | 0.00961 |
| 1 | CPU | TR-003 a 60 | 58.74 | 17.023 | 16.753 | 17.445 | 11.709 | 0.297 | 0.01066 |
| 1 | Metal | TR-002 | 43.31 | 23.087 | 33.937 | 36.423 | 22.639 | 0.200 | 0.00443 |
| 1 | Metal | TR-003 | 47.88 | 20.884 | 28.152 | 29.503 | 20.500 | 0.187 | 0.00665 |
| 1 | Metal | TR-003 a 60 | 39.13 | 25.555 | 34.420 | 36.062 | 24.860 | 0.239 | 0.00806 |
| 9 | CPU | TR-002 | 86.34 | 11.582 | 19.053 | 22.193 | 10.779 | 0.638 | 0.00397 |
| 9 | CPU | TR-003 | 74.72 | 13.382 | 25.058 | 33.842 | 12.789 | 0.414 | 0.00615 |
| 9 | CPU | TR-003 a 60 | 59.53 | 16.799 | 16.670 | 16.671 | 6.466 | 0.192 | 0.00563 |
| 9 | Metal | TR-002 | 84.40 | 11.848 | 23.902 | 30.087 | 10.960 | 0.805 | 0.00202 |
| 9 | Metal | TR-003 | 83.78 | 11.936 | 25.639 | 40.200 | 10.538 | 1.330 | 0.00281 |
| 9 | Metal | TR-003 a 60 | 59.47 | 16.814 | 16.667 | 16.667 | 8.564 | 0.102 | 0.00279 |
| 17 | CPU | TR-002 | 102.43 | 9.763 | 12.778 | 13.602 | 8.620 | 1.045 | 0.00357 |
| 17 | CPU | TR-003 | 97.24 | 10.284 | 15.463 | 17.899 | 9.252 | 0.948 | 0.00684 |
| 17 | CPU | TR-003 a 60 | 59.40 | 16.835 | 16.667 | 16.667 | 8.073 | 0.161 | 0.00523 |
| 17 | Metal | TR-002 | 75.91 | 13.174 | 20.243 | 22.074 | 12.833 | 0.267 | 0.00185 |
| 17 | Metal | TR-003 | 73.34 | 13.636 | 20.092 | 22.508 | 13.360 | 0.206 | 0.00338 |
| 17 | Metal | TR-003 a 60 | 58.52 | 17.088 | 18.417 | 18.665 | 12.450 | 0.101 | 0.00365 |
| 25 | CPU | TR-002 | 119.01 | 8.402 | 9.137 | 9.368 | 4.753 | 3.548 | 0.00505 |
| 25 | CPU | TR-003 | 119.41 | 8.375 | 9.112 | 9.295 | 4.367 | 3.921 | 0.00758 |
| 25 | CPU | TR-003 a 60 | 59.82 | 16.717 | 16.670 | 16.673 | 6.243 | 0.217 | 0.00847 |
| 25 | Metal | TR-002 | 117.16 | 8.536 | 9.747 | 10.355 | 6.127 | 2.332 | 0.00269 |
| 25 | Metal | TR-003 | 113.97 | 8.775 | 11.288 | 12.252 | 7.718 | 0.988 | 0.00413 |
| 25 | Metal | TR-003 a 60 | 59.71 | 16.748 | 16.667 | 16.671 | 7.273 | 0.109 | 0.00484 |
| 32 | CPU | TR-002 | 114.19 | 8.757 | 10.328 | 11.308 | 6.124 | 2.521 | 0.00375 |
| 32 | CPU | TR-003 | 105.87 | 9.446 | 13.956 | 15.225 | 7.502 | 1.840 | 0.00703 |
| 32 | CPU | TR-003 a 60 | 59.65 | 16.765 | 16.669 | 16.670 | 6.463 | 0.189 | 0.00557 |
| 32 | Metal | TR-002 | 105.21 | 9.504 | 14.724 | 15.545 | 7.548 | 1.875 | 0.00141 |
| 32 | Metal | TR-003 | 110.23 | 9.072 | 11.842 | 12.700 | 7.837 | 1.168 | 0.00256 |
| 32 | Metal | TR-003 a 60 | 59.80 | 16.723 | 16.667 | 16.667 | 8.624 | 0.105 | 0.00333 |

### Serie 3 · Revisión intermedia

| Planta | Motor | Variante | FPS | Media | P95 | P99 | Dibujo | Presentación | Simulación |
|---:|---|---|---:|---:|---:|---:|---:|---:|---:|
| 1 | CPU | TR-002 | 60.41 | 16.552 | 16.995 | 17.190 | 6.988 | 9.420 | 0.00619 |
| 1 | CPU | TR-003 | 60.28 | 16.590 | 16.988 | 17.703 | 6.969 | 9.501 | 0.00903 |
| 1 | CPU | TR-003 a 60 | 59.81 | 16.720 | 16.667 | 16.667 | 4.219 | 0.158 | 0.00601 |
| 1 | Metal | TR-002 | 60.03 | 16.659 | 17.094 | 17.221 | 8.263 | 8.310 | 0.00258 |
| 1 | Metal | TR-003 | 60.18 | 16.618 | 17.091 | 17.250 | 8.398 | 8.139 | 0.00361 |
| 1 | Metal | TR-003 a 60 | 59.74 | 16.739 | 16.667 | 16.667 | 9.061 | 0.162 | 0.00607 |
| 9 | CPU | TR-002 | 60.35 | 16.571 | 17.037 | 18.763 | 7.263 | 9.200 | 0.00425 |
| 9 | CPU | TR-003 | 60.29 | 16.587 | 17.037 | 20.039 | 7.434 | 9.043 | 0.00574 |
| 9 | CPU | TR-003 a 60 | 59.83 | 16.715 | 16.670 | 16.673 | 6.103 | 0.301 | 0.00575 |
| 9 | Metal | TR-002 | 59.90 | 16.695 | 17.334 | 19.907 | 9.049 | 7.572 | 0.00173 |
| 9 | Metal | TR-003 | 59.87 | 16.703 | 18.604 | 21.175 | 9.083 | 7.543 | 0.00226 |
| 9 | Metal | TR-003 a 60 | 59.68 | 16.756 | 16.667 | 16.667 | 7.531 | 0.150 | 0.00312 |
| 17 | CPU | TR-002 | 60.35 | 16.569 | 17.033 | 17.326 | 7.276 | 9.200 | 0.00265 |
| 17 | CPU | TR-003 | 60.51 | 16.526 | 17.017 | 17.208 | 7.219 | 9.218 | 0.00468 |
| 17 | CPU | TR-003 a 60 | 59.76 | 16.735 | 16.667 | 16.669 | 6.611 | 0.185 | 0.00519 |
| 17 | Metal | TR-002 | 59.92 | 16.688 | 17.101 | 17.316 | 9.175 | 7.420 | 0.00161 |
| 17 | Metal | TR-003 | 60.11 | 16.635 | 17.041 | 17.229 | 9.893 | 6.657 | 0.00299 |
| 17 | Metal | TR-003 a 60 | 59.65 | 16.766 | 16.667 | 16.667 | 10.060 | 0.149 | 0.00522 |
| 25 | CPU | TR-002 | 60.52 | 16.524 | 17.090 | 17.486 | 6.761 | 9.636 | 0.00647 |
| 25 | CPU | TR-003 | 60.37 | 16.566 | 17.012 | 17.247 | 5.961 | 10.485 | 0.00865 |
| 25 | CPU | TR-003 a 60 | 59.82 | 16.718 | 16.668 | 16.668 | 4.458 | 0.235 | 0.00626 |
| 25 | Metal | TR-002 | 60.01 | 16.664 | 17.075 | 17.200 | 7.675 | 8.900 | 0.00193 |
| 25 | Metal | TR-003 | 60.28 | 16.588 | 17.094 | 17.255 | 7.200 | 9.300 | 0.00374 |
| 25 | Metal | TR-003 a 60 | 59.74 | 16.740 | 16.667 | 16.675 | 6.596 | 0.163 | 0.00510 |
| 32 | CPU | TR-002 | 60.50 | 16.529 | 17.018 | 19.402 | 6.909 | 9.506 | 0.00376 |
| 32 | CPU | TR-003 | 60.59 | 16.505 | 17.009 | 17.247 | 6.871 | 9.519 | 0.00616 |
| 32 | CPU | TR-003 a 60 | 59.82 | 16.716 | 16.669 | 16.671 | 6.323 | 0.334 | 0.00542 |
| 32 | Metal | TR-002 | 60.55 | 16.516 | 17.116 | 17.455 | 7.545 | 8.891 | 0.00140 |
| 32 | Metal | TR-003 | 60.52 | 16.522 | 17.063 | 17.178 | 7.833 | 8.607 | 0.00266 |
| 32 | Metal | TR-003 a 60 | 59.88 | 16.700 | 16.667 | 16.667 | 7.601 | 0.344 | 0.00427 |

### Serie 4 · Revisión intermedia

| Planta | Motor | Variante | FPS | Media | P95 | P99 | Dibujo | Presentación | Simulación |
|---:|---|---|---:|---:|---:|---:|---:|---:|---:|
| 1 | CPU | TR-002 | 97.87 | 10.217 | 17.544 | 19.463 | 8.368 | 1.758 | 0.00719 |
| 1 | CPU | TR-003 | 119.39 | 8.376 | 9.194 | 9.297 | 4.103 | 4.192 | 0.00510 |
| 1 | CPU | TR-003 a 60 | 59.65 | 16.765 | 16.670 | 16.671 | 6.524 | 0.173 | 0.00797 |
| 1 | Metal | TR-002 | 100.95 | 9.906 | 14.992 | 15.456 | 9.328 | 0.498 | 0.00260 |
| 1 | Metal | TR-003 | 109.46 | 9.136 | 10.522 | 10.957 | 8.634 | 0.439 | 0.00380 |
| 1 | Metal | TR-003 a 60 | 59.66 | 16.760 | 16.667 | 16.667 | 8.858 | 0.088 | 0.00501 |
| 9 | CPU | TR-002 | 117.60 | 8.504 | 9.292 | 9.473 | 5.562 | 2.845 | 0.00335 |
| 9 | CPU | TR-003 | 114.70 | 8.718 | 11.896 | 13.896 | 5.787 | 2.853 | 0.00434 |
| 9 | CPU | TR-003 a 60 | 59.67 | 16.759 | 16.669 | 16.670 | 6.381 | 0.192 | 0.00545 |
| 9 | Metal | TR-002 | 106.98 | 9.347 | 12.832 | 13.780 | 7.722 | 1.546 | 0.00204 |
| 9 | Metal | TR-003 | 71.80 | 13.927 | 41.851 | 59.369 | 12.284 | 1.566 | 0.00447 |
| 9 | Metal | TR-003 a 60 | 59.44 | 16.823 | 16.779 | 16.800 | 8.873 | 0.096 | 0.00283 |
| 17 | CPU | TR-002 | 110.82 | 9.024 | 11.531 | 12.822 | 7.288 | 1.642 | 0.00309 |
| 17 | CPU | TR-003 | 115.25 | 8.677 | 9.723 | 11.302 | 6.844 | 1.756 | 0.00495 |
| 17 | CPU | TR-003 a 60 | 59.68 | 16.757 | 16.667 | 16.667 | 6.663 | 0.133 | 0.00458 |
| 17 | Metal | TR-002 | 88.52 | 11.297 | 15.942 | 17.108 | 10.748 | 0.482 | 0.00172 |
| 17 | Metal | TR-003 | 79.92 | 12.512 | 17.590 | 18.381 | 12.148 | 0.302 | 0.00304 |
| 17 | Metal | TR-003 a 60 | 55.31 | 18.081 | 23.367 | 24.550 | 13.981 | 0.109 | 0.00421 |
| 25 | CPU | TR-002 | 119.39 | 8.376 | 9.087 | 9.363 | 4.483 | 3.808 | 0.00582 |
| 25 | CPU | TR-003 | 119.37 | 8.377 | 9.182 | 9.325 | 4.129 | 4.159 | 0.00712 |
| 25 | CPU | TR-003 a 60 | 59.82 | 16.716 | 16.669 | 16.671 | 6.407 | 0.232 | 0.00963 |
| 25 | Metal | TR-002 | 118.79 | 8.418 | 9.241 | 9.365 | 5.662 | 2.684 | 0.00327 |
| 25 | Metal | TR-003 | 118.48 | 8.440 | 9.256 | 9.744 | 5.686 | 2.683 | 0.00443 |
| 25 | Metal | TR-003 a 60 | 59.88 | 16.700 | 16.667 | 16.667 | 6.608 | 0.121 | 0.00505 |
| 32 | CPU | TR-002 | 119.41 | 8.375 | 9.108 | 9.370 | 4.651 | 3.641 | 0.00259 |
| 32 | CPU | TR-003 | 119.32 | 8.381 | 9.154 | 9.361 | 4.637 | 3.651 | 0.00479 |
| 32 | CPU | TR-003 a 60 | 59.82 | 16.717 | 16.669 | 16.670 | 6.416 | 0.201 | 0.00574 |
| 32 | Metal | TR-002 | 115.98 | 8.622 | 10.386 | 10.848 | 6.067 | 2.483 | 0.00165 |
| 32 | Metal | TR-003 | 115.16 | 8.683 | 10.771 | 11.502 | 6.118 | 2.493 | 0.00304 |
| 32 | Metal | TR-003 a 60 | 59.85 | 16.707 | 16.667 | 16.667 | 7.521 | 0.093 | 0.00352 |

## Repetición alternada de Metal

La serie 5 dio diferencias de −13,0 % y −7,7 % en las plantas 17 y 1. Se repitieron los dos pares en orden TR-003, TR-002, TR-002, TR-003. El resto de los parámetros permaneció igual a la serie sin límite. La investigación de inactividad en DOSBox-X coincidió con parte de esta repetición. El registro es `research/tr3/control.log`.

| Planta | Versión | FPS | Media | P95 | P99 | Dibujo | Presentación | Simulación |
|---:|---|---:|---:|---:|---:|---:|---:|---:|
| 17 | TR-003 | 102.87500 | 9.72057 | 13.24880 | 13.58620 | 8.91131 | 0.73672 | 0.00312 |
| 17 | TR-002 | 108.24000 | 9.23869 | 12.18970 | 12.50820 | 8.17680 | 1.00202 | 0.00177 |
| 17 | TR-002 | 106.80300 | 9.36305 | 12.18170 | 13.21390 | 8.31951 | 0.98265 | 0.00169 |
| 17 | TR-003 | 102.50600 | 9.75556 | 13.36870 | 14.48130 | 8.95278 | 0.73992 | 0.00289 |
| 1 | TR-003 | 109.57000 | 9.12658 | 11.61190 | 12.09070 | 8.27942 | 0.78429 | 0.00360 |
| 1 | TR-002 | 115.70800 | 8.64247 | 9.93029 | 10.15550 | 7.20329 | 1.37674 | 0.00292 |
| 1 | TR-002 | 115.50900 | 8.65731 | 9.92812 | 10.25080 | 7.32961 | 1.26487 | 0.00322 |
| 1 | TR-003 | 113.48000 | 8.81213 | 10.66550 | 11.09770 | 7.60425 | 1.14323 | 0.00413 |

En la planta 17, la media de las dos pasadas de TR-002 es 107,52 FPS y la de TR-003 es 102,69 FPS (−4,5 %). En la planta 1 son 115,61 y 111,53 FPS (−3,5 %). El coste medio de dibujo es superior en TR-003 en las dos parejas de cada planta. La magnitud de la caída varía. En la planta 17 la preparación y dibujo pasan de 8,25 a 8,93 ms y el coste de presentación disminuye ligeramente. No se asigna toda la diferencia a un componente sin medirlo por separado.
