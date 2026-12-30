# Validación reproducible

Los comandos parten de la raíz del proyecto y de las [compilaciones](../build.md) Release y Debug. La carpeta de datos debe existir al configurar. Si falta, CTest registra malformed y preferences. Con los datos se esperan veintiuna pruebas.

```sh
TR_AUDIO_FULL=1 ctest --test-dir build/release --output-on-failure --parallel 4
ctest --test-dir build/debug --parallel 4 --output-on-failure
cmake -S . -B build/san -DCMAKE_BUILD_TYPE=Debug -DVORTEX_ENABLE_GPU=OFF -DCMAKE_CXX_FLAGS="-O1 -fsanitize=address,undefined -fno-omit-frame-pointer" -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build/san --parallel 6
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build/san --parallel 3 --output-on-failure
```

| Prueba | Comprobación |
|---|---|
| malformed | Truncar un BSA mínimo en cada byte, tamaños, entradas duplicadas, nombres y cabecera de película |
| data | Comparar el contenido y la posición acumulada de las 1119 entradas, mayúsculas y rutas |
| levels | Cabecera y bloques, topología, referencias, coordenadas, pasos y archivos corruptos |
| art | Recuentos de imágenes, contenido indexado, paletas, compresión y tamaños |
| hud | Píxeles de interfaz, vida, animación de las ocho armas, radar, identificación, zoom y desplazamiento, inventario |
| visual | Observar el recorrido, componer vistas y reproducir secuencias con el cliente nativo de presentación |
| audio | Señal no nula y temporización de las dos familias de pistas, bucles, cambio, pausa y formas de onda de efectos |
| films | Lectura, variación, enlace al estado inicial con paleta y rechazo de truncamientos |
| gallery | 27 películas individuales y miniaturas, montajes DOS, reproducción continua, navegación, pausa, orden, huellas RGB y retrazos |
| encounters | Activación, movimiento, máscaras, vuelo, contacto, ataques, regeneración y cola aleatoria |
| save | Persistencia de varias plantas, proyectiles y puertas, escrituras fallidas, corrupción y 600 pasos tras restauración |
| game | Contacto, paso por puerta, ocho armas, granadas tras cambio de arma, cámara destructible, enemigo, muerte y reproducción a varias tasas |
| preferences | Lectura, escritura atómica, valores inválidos, conflictos de acciones, perfil aislado y exclusión del diagnóstico |
| settings | Sesiones con ventana SDL de prueba, cambios por teclado, rechazo de F1 reservada, reinicio y restauración de valores |
| fidelity | Velocidades por eje, colisión, reapertura, H, botín, armadura, recuperación, transformación, ocho armas y siete familias |
| campaign, normal, hard | [Recorrido desde la planta 1 hasta la victoria](campaign.md) |
| session | Pulsaciones por SDL en la sesión real, arranque, cargas, victoria, muerte, reinicio y créditos |
| render | Escenas CPU de las 32 plantas con muestreo de color, complementado con capturas y revisión visual |

En TR-002 los tres grupos completaron 18/18. Los tiempos se indican en el [informe](../TR-002.md). Solo Release activó la variante larga de audio de esta serie. No se comprobó fuga de memoria con LeakSanitizer. Los análisis clang-tidy con la política local de Vortex se limitaron a los archivos de C++ revisados, sin diagnósticos propios al final.

## TR-005 · Repetición final

[TR-005](../TR-005.md) detalla los diagnósticos y el resultado final. A las veinte pruebas se añade replay. Comprueba las renovaciones del generador en cuatro órbitas de prueba y la equivalencia del estado restaurado con las mismas entradas y distinta frecuencia de presentación. Para el control explícito con Metal y una sesión de ventana, ejecutar los comandos siguientes sin forzar SDL_VIDEO_DRIVER a dummy.

```sh
TR_REPLAY_METAL=1 SDL_AUDIO_DRIVER=dummy build/release/tr_tests replay "$PWD/research/tr005/original"
TR_GALLERY_METAL=1 SDL_AUDIO_DRIVER=dummy build/release/tr_tests gallery "$PWD/research/tr005/original"
```

## TR-004 · Repetición final

Con las tres ranuras reales privadas y síntesis completa, se ejecutó el siguiente bloque. Si no se dispone de las ranuras, omitir las tres variables de migración. La prueba sigue cubriendo el formato actual y las fronteras del generador.

```sh
export TR_V1_PATH="$PWD/research/tr2/v1.sav" TR_V2_PATH="$PWD/research/tr3/v2.sav"
export TR_V3_PATH="$PWD/research/camp3/branch.sav" TR_AUDIO_FULL=1
export ASAN_OPTIONS=detect_leaks=0:strict_string_checks=1:halt_on_error=1
export UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1
for d in release debug san; do
    ctest --test-dir "build/$d" -j 3 -V --output-on-failure --no-tests=error
done
```

Pasaron 20/20 en Release (15,78 s), 20/20 en Debug (105,82 s) y 20/20 en CPU con ambos sanitizadores (48,76 s). Las configuraciones se ejecutaron concurrentemente. `leaks --atExit` midió cero fugas en procesos separados de galería y campaña Easy en Release. Los controles de dispositivo, película y capturas pareadas se detallan en [TR-004](../TR-004.md) y [la guía de reproducción](../fidelity/timing4.md).

## TR-003 · Repetición final

Antes de editar se recompiló Release y se ejecutaron los 18 casos previos. Se conservaron el ejecutable y dos ranuras de prueba externas a los perfiles de juego. Se añadió `gallery`. Para los 19 casos se activaron el audio completo y las dos migraciones con ranuras reales creadas por las revisiones anteriores. El diagnóstico de fugas se ejecutó en procesos separados de Release.

```sh
export TR_V1_PATH="$PWD/research/tr2/v1.sav" TR_V2_PATH="$PWD/research/tr3/v2.sav"
for config in release debug san
do
  ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 TR_AUDIO_FULL=1 ctest --test-dir "build/$config" --parallel 4 --output-on-failure
done
for test in gallery campaign
do
  SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy leaks --atExit -- ./build/release/tr_tests "$test" "$HOME/Desktop/RAMPAGE"
done
TR_GALLERY_METAL=1 SDL_AUDIO_DRIVER=dummy ./build/release/tr_tests gallery "$HOME/Desktop/RAMPAGE"
```

Las variables de ranuras son opcionales para un árbol sin material de laboratorio. No se deben dirigir a ranuras de trabajo. El ejecutable de prueba crea sus archivos en un perfil temporal. Se compiló la prueba Cocoa con `cmake --build build/release --target tr_controls`. Se utilizó `open -n -W` con una copia privada en TMPDIR y capturas nuevas para cada proceso.

| Configuración final | Resultado | Tiempo total |
|---|---:|---:|
| Release | 19/19 | 14,18 s |
| Debug | 19/19 | 119,87 s |
| Debug, ASan + UBSan, GPU desactivada | 19/19 | 50,66 s |
| leaks, galería y Easy | 0 bytes perdidos en cada proceso | Procesos independientes |

La prueba de galería compara 1 355 cuadros dibujados a 320 × 200 contra una segunda lectura de los FLC, incluidos los cambios de paleta. Prueba pausa de 15 segundos simulados en el primer cuadro, la mitad y el último, avance de clips, conservación de selección, modalidades de grupo, interrupciones y navegación desde el menú. Se comprueba cada píxel en superficie SDL y en presentación Metal. Se usan el mismo decodificador y dos instancias para esta prueba. El contraste con la captura DOS es una medición distinta y cubre los casos especificados en [trazas](../fidelity/dos3.md). La prueba de FLC verifica aparte los 27 bloques de retorno.

Los eventos reales de Cocoa enviados por `tr_controls` se dirigieron al programa de prueba que compila la sesión del juego. En ventana de 640 × 480 con solicitud de mundo CPU y `--original`, y a pantalla completa con solicitud panorámica Metal y salida HiDPI de 2940 × 1846, se comprobó la entrada, navegación, reproducción, pausa, regreso y salida. El jugador de prueba abrió una puerta, avanzó, disparó y guardó. El [informe](../TR-003.md) enlaza las imágenes. El mensaje de alternativa CPU al final del caso de galería sin dispositivo de mundo se refiere a la escena 3D del ensayo de sesión. La ventana Cocoa usó un presentador SDL de GPU en ambos recorridos del menú. El recorrido completo de imágenes se comprobó también en la superficie SDL de software. En ambas ventanas coinciden las huellas de las capturas 30 y 33 durante la pausa y las de 20 y 42 antes y después de la reproducción.

## Capturas y eventos

```sh
mkdir -p captures
export TR_CAPTURE_DIR="$(mktemp -d "$PWD/captures/play-XXXXXX")"
SDL_AUDIO_DRIVER=dummy SDL_VIDEO_DRIVER=dummy build/release/tr_tests visual "$HOME/Desktop/RAMPAGE"
unset TR_CAPTURE_DIR
app=build/release/TerminatorRampageRE.app/Contents/MacOS/TerminatorRampageRE
"$app" --data-dir "$HOME/Desktop/RAMPAGE" --validate-scenes --renderer gpu --windowed --width 960 --height 720
"$app" --data-dir "$HOME/Desktop/RAMPAGE" --headless --level 1 --renderer gpu --frames 2
cmake --build build/release --target tr_controls --parallel 6
open -n -W --stdout "$PWD/build/cocoa-result.log" --stderr "$PWD/build/cocoa-events.log" build/release/tr_controls.app --args --data-dir "$HOME/Desktop/RAMPAGE"
cat build/cocoa-result.log
```

El ensayo de Cocoa crea un directorio temporal y dirige los NSEvent a su propia ventana. Se ejecuta sin tocar teclado ni ratón. Un primer intento perdió el foco en el paso 51 y no creó la ranura. La repetición completó la sesión. La ejecución por LaunchServices obtuvo 62 pasos del guion, cero esperas de foco, x = 18,6874, un disparo y la puerta abierta después de leer la ranura creada por menú. El guion pasa por dos pulsaciones de Tab. La lectura posterior es programática. No simula la pulsación de la opción Load. Es una prueba de integración y no una sesión humana.

La prueba session sí atraviesa la opción Load. Toma la última oportunidad de disparo de la campaña, escribe una partida y comprueba que al disparar se vence. En una segunda rama, espera sin disparar hasta un paso antes de morir. Guarda en una segunda ranura y utiliza el mismo ejecutable de sesión C++ con pantalla y audio SDL de prueba. Un observador de presentación inyecta eventos SDL de teclado entre cuadros. Se comparan 3200 muestras de color de cada página con los recursos de la instalación, con tolerancia en las páginas que llevan texto superpuesto. LOGO1, METDEATH, PCDEATH, INTXT03 y CREDIT coincidieron en 3200 muestras. La prueba lee una tercera ranura creada desde el menú después de reiniciar y comprueba que se vuelve a la planta 1 con salud 100, sin piezas, solo la Beretta y ningún disparo. Los archivos temporales se eliminan al terminar.

La prueba visual escribe 62 imágenes de 640 × 480. Comprende las 32 llegadas, combate, una cámara alcanzada, armas, dos mapas, montaje, inventario, jefe, puntuación, secuencias y créditos. La secuencia de muerte se dispara por separado. El muestreo de tiempo de película se hizo en incrementos de 50 ms. Se observaron 89,05 s de apertura, 29,70 s de misión, 2,30 s de montaje, 35,75 s de muerte, 47,95 s de victoria y 5,60 s de créditos. Se revisó una selección de capturas a ojo y se compararon regiones de referencia del [HUD y menú](../reverse-engineering/hud.md). Una vista no uniforme solo demuestra salida, no paridad artística.

El ensayo de determinismo aplica las mismas decisiones durante 9 831 subpasos en 180 segundos al reloj con entradas de 30, 60, 144 y 240 cuadros por segundo. Compara posición, ángulo, munición, generador y exploración. La prueba de guardado añade comparación del estado serializado. No se ha demostrado identidad numérica entre arquitecturas.

### Comprobaciones adicionales en macOS

Se verificó en Metal la presentación 4:3 original a 960 × 720, la planta 9 en 16:9 a 1280 × 720, la 17 a 21:9 con 1260 × 540, la 25 a pantalla completa con salida 1470 × 923 y una ventana Retina de 640 × 480 con densidad 2 y salida 1280 × 960 usando `--hidpi`. Se inspeccionó la presentación de los indicadores y de las armas en una selección. La prueba `--headless --renderer gpu` seleccionó CPU y lo informó. La prueba de migración se puede activar con `TR_V1_PATH` apuntando a la muestra histórica descrita en [guardados](../reverse-engineering/saves.md). Los comandos de la batería no requieren esa muestra privada.

## Rendimiento

La comparación actual se encuentra en [TR-005](performance5.md). Se mantiene [TR-004](performance4.md). Se conserva la [serie TR-003](performance3.md). Los comandos históricos siguen disponibles a continuación.

```sh
"$app" --data-dir "$HOME/Desktop/RAMPAGE" --benchmark --windowed --frames 360 --level 1 --renderer gpu --width 1280 --height 720 --fov 78 --aspect auto --no-vsync
```

Se repite para cada combinación del [informe de mediciones](performance.md). Se excluyen 15 presentaciones de calentamiento. Se gira desde el punto de diagnóstico de la planta. Las medidas incluyen presentación de SDL y trabajo por fotograma. El coste por paso incluye el envío de eventos al audio. VSync se solicita desactivado. La prueba de superficie sin ventana no representa rendimiento Metal.


Para la prueba ultrapanorámica se usó el siguiente comando. Si la pantalla limita la ventana, el modo benchmark conserva la resolución solicitada para el mundo. Se comprueba el ancho y la altura de la textura entregada antes de escalarla al destino SDL. El modo interactivo sigue el tamaño de la ventana.

```sh
"$app" --data-dir "$HOME/Desktop/RAMPAGE" --windowed --renderer gpu --level 1 --benchmark --width 3440 --height 1440 --frames 180 --aspect auto --fov 78 --no-vsync
```

## Verificación complementaria de tr_contacts

Se compiló el destino opcional en Release, Debug y con ASan y UBSan. Las tres ejecuciones produjeron el mismo listado de 27 entradas, los mismos 27 mosaicos y la misma vista de conjunto que la primera ejecución. Se compararon los archivos completos. Se usó una copia de laboratorio para comprobar el rechazo de un destino dentro de la instalación a través de un enlace simbólico, sin crear el subdirectorio. También se rechazó un destino ya ocupado.
