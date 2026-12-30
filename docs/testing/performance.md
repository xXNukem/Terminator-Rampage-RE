# TR-002 · Rendimiento de Release

Apple M5, 16 GiB, arm64, macOS 26.6.2, Apple Clang 21 y SDL 3.4.22. Vortex 8187cc4, ocho RenderWorkers y escena por CPU o Metal verificada en el registro. Mundo y salida de 1280 × 720, FOV 78°, aspecto automático y ventana. Se solicita VSync desactivado. Se mantiene la resolución y el paso lógico de 60 Hz. El FOV de referencia se eligió para comparar con TR-001 aunque el nuevo perfil arranca a 90°.

Se guardó el código TR-001 y se compiló una segunda copia con los mismos contadores añadidos a la aplicación. Cada caso usa 15 presentaciones de calentamiento y 360 cuadros medidos. Se parte de la entrada de diagnóstico con giro de 0,025 radianes por paso de simulación. Se agrupan los registros por planta, backend y versión. No se perfiló la campaña completa ni se fijó el estado térmico o la frecuencia de refresco. Un número fijo de cuadros con simulación a 60 Hz recorre ángulos distintos cuando varía la velocidad de presentación.

Valores en ms salvo FPS. P95 y P99 ordenan el tiempo total de cada cuadro y toman el índice entero inferior de la fracción de N−1. Dibujo mide la llamada de la aplicación que prepara y entrega escena y HUD. Presentación incluye SDL_RenderPresent. Simulación es por paso, con control y despacho de sonidos. Los dos primeros tiempos son del hilo que llama y pueden incluir espera de dispositivo. No equivalen a tiempos exclusivos del shader.

## Segunda medición por parejas

Se alternaron TR-002 y TR-001 en cada combinación, en ese orden. Así se reduce la separación temporal entre los dos binarios.

| Planta | Motor | Versión | FPS | Cuadro | P95 | P99 | Dibujo | Presentación | Simulación |
|---:|---|---|---:|---:|---:|---:|---:|---:|---:|
| 1 | CPU | TR-001 | 118.68 | 8.426 | 9.141 | 9.948 | 4.669 | 3.688 | 0.00407 |
| 1 | CPU | TR-002 | 119.43 | 8.373 | 9.140 | 9.362 | 4.578 | 3.721 | 0.00402 |
| 1 | Metal | TR-001 | 115.97 | 8.623 | 9.796 | 10.078 | 7.246 | 1.310 | 0.00410 |
| 1 | Metal | TR-002 | 113.96 | 8.775 | 10.505 | 11.142 | 7.417 | 1.292 | 0.00381 |
| 9 | CPU | TR-001 | 119.47 | 8.371 | 9.221 | 9.353 | 4.599 | 3.700 | 0.00335 |
| 9 | CPU | TR-002 | 119.40 | 8.375 | 9.115 | 9.359 | 4.865 | 3.435 | 0.00305 |
| 9 | Metal | TR-001 | 118.53 | 8.437 | 9.260 | 9.355 | 6.284 | 2.084 | 0.00351 |
| 9 | Metal | TR-002 | 112.97 | 8.852 | 11.044 | 11.743 | 7.282 | 1.503 | 0.00250 |
| 17 | CPU | TR-001 | 119.45 | 8.372 | 9.123 | 9.297 | 4.693 | 3.609 | 0.00295 |
| 17 | CPU | TR-002 | 119.23 | 8.387 | 9.101 | 9.351 | 5.368 | 2.945 | 0.00234 |
| 17 | Metal | TR-001 | 113.89 | 8.780 | 9.762 | 10.150 | 8.041 | 0.679 | 0.00260 |
| 17 | Metal | TR-002 | 104.29 | 9.589 | 12.957 | 13.278 | 8.868 | 0.657 | 0.00190 |
| 25 | CPU | TR-001 | 119.41 | 8.375 | 9.184 | 9.340 | 4.679 | 3.621 | 0.00516 |
| 25 | CPU | TR-002 | 119.25 | 8.386 | 9.165 | 9.297 | 4.420 | 3.876 | 0.00539 |
| 25 | Metal | TR-001 | 119.44 | 8.373 | 9.074 | 9.299 | 5.063 | 3.237 | 0.00438 |
| 25 | Metal | TR-002 | 119.33 | 8.380 | 9.199 | 9.383 | 5.643 | 2.664 | 0.00382 |
| 32 | CPU | TR-001 | 119.34 | 8.380 | 9.144 | 9.327 | 4.656 | 3.644 | 0.00239 |
| 32 | CPU | TR-002 | 119.38 | 8.377 | 9.133 | 9.375 | 4.568 | 3.723 | 0.00336 |
| 32 | Metal | TR-001 | 119.06 | 8.399 | 9.083 | 9.360 | 5.301 | 3.018 | 0.00465 |
| 32 | Metal | TR-002 | 114.78 | 8.712 | 11.093 | 11.898 | 6.214 | 2.415 | 0.00290 |

## Serie inicial y repetición al terminar

Toda la serie TR-001 se midió antes de implementar los cambios y la de TR-002 una vez terminados. Se conservan ambas mediciones porque la presentación varió de forma apreciable.

| Planta | Motor | Versión | FPS | Cuadro | P95 | P99 | Dibujo | Presentación | Simulación |
|---:|---|---|---:|---:|---:|---:|---:|---:|---:|
| 1 | CPU | TR-001 | 119.21 | 8.388 | 13.136 | 13.421 | 4.050 | 4.232 | 0.00351 |
| 1 | CPU | TR-002 | 119.36 | 8.378 | 9.138 | 9.309 | 4.598 | 3.689 | 0.00413 |
| 1 | Metal | TR-001 | 68.95 | 14.503 | 17.036 | 17.384 | 8.236 | 6.167 | 0.00334 |
| 1 | Metal | TR-002 | 72.92 | 13.714 | 17.002 | 17.724 | 8.061 | 5.558 | 0.00251 |
| 9 | CPU | TR-001 | 60.25 | 16.596 | 17.071 | 17.250 | 4.981 | 11.527 | 0.00268 |
| 9 | CPU | TR-002 | 126.47 | 7.907 | 13.494 | 15.595 | 4.128 | 3.677 | 0.00281 |
| 9 | Metal | TR-001 | 60.23 | 16.602 | 17.091 | 17.316 | 7.247 | 9.278 | 0.00219 |
| 9 | Metal | TR-002 | 112.79 | 8.866 | 11.178 | 11.950 | 7.135 | 1.660 | 0.00264 |
| 17 | CPU | TR-001 | 60.31 | 16.582 | 17.078 | 17.263 | 4.919 | 11.577 | 0.00286 |
| 17 | CPU | TR-002 | 118.56 | 8.435 | 9.202 | 9.450 | 5.576 | 2.753 | 0.00281 |
| 17 | Metal | TR-001 | 60.06 | 16.650 | 17.078 | 17.320 | 8.236 | 8.311 | 0.00297 |
| 17 | Metal | TR-002 | 107.26 | 9.323 | 12.227 | 12.537 | 8.415 | 0.839 | 0.00245 |
| 25 | CPU | TR-001 | 60.17 | 16.619 | 17.035 | 17.268 | 4.165 | 12.359 | 0.00382 |
| 25 | CPU | TR-002 | 119.31 | 8.381 | 9.077 | 9.346 | 3.962 | 4.331 | 0.00489 |
| 25 | Metal | TR-001 | 60.40 | 16.555 | 17.046 | 17.215 | 6.777 | 9.702 | 0.00288 |
| 25 | Metal | TR-002 | 119.36 | 8.378 | 9.132 | 9.314 | 5.633 | 2.671 | 0.00380 |
| 32 | CPU | TR-001 | 74.32 | 13.455 | 16.986 | 17.308 | 4.271 | 9.052 | 0.00366 |
| 32 | CPU | TR-002 | 119.43 | 8.373 | 9.096 | 9.285 | 4.501 | 3.786 | 0.00254 |
| 32 | Metal | TR-001 | 114.41 | 8.740 | 16.671 | 17.223 | 4.751 | 3.908 | 0.00266 |
| 32 | Metal | TR-002 | 116.49 | 8.585 | 10.068 | 10.680 | 5.940 | 2.543 | 0.00177 |

## Interpretación y límites

- La diferencia más grande en la segunda serie fue Metal en la planta 17. Bajó de 113,89 a 104,29 FPS, un 8,4 %. La media de dibujo subió de 8,04 a 8,87 ms. En CPU el tiempo de dibujo también subió, aunque el total quedó cerca de 8,4 ms. Hay coste adicional en geometría, sin reducción de resolución.
- El pivote de la vista cambia el origen del rayo al girar incluso sin traslado. Por ello no siempre se reutilizan las superficies estáticas preparadas. La adaptación añade cajas, tapas, caras de puerta y máscaras a la entrega de Vortex. La preparación y el envío son hipótesis para el incremento. Se necesitan contadores GPU para separar el coste de geometría, transferencias y sincronización.
- En la primera serie varios casos se agruparon alrededor de 60 o 120 FPS. No se puede atribuir a cambios del port la diferencia completa entre esas medias. La primera planta llegó a un P99 de 17,72 ms con Metal en la serie sin emparejar. No hay garantía de 60 FPS sostenidos.
- En una serie adicional de 180 cuadros en la planta 1 se verificó la textura Metal de 3440 × 1440 y una salida de 1470 × 811 limitada por el escritorio. Se registraron 50,14 FPS, 19,943 ms de media, 27,434 de P95, 30,471 de P99, 19,745 de dibujo, 0,082 de presentación y 0,00236 por paso de simulación. No se ejecutó en Windows ni en un monitor ultrapanorámico nativo.

## Reproducción

Los indicadores se imprimen mediante el comando de [validación](validation.md). Para repetir la serie alternada se necesitan dos compilaciones Release con esos contadores. El archivo temporal del primer binario instrumentado de esta sesión quedó en research/tr2/baseline. Los registros privados son bench-before.log, bench-after.log, paired.log y ultrabench.log. Se preservan fuera de Git.
