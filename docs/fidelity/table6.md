# TR-006 · P1-02 · Tablas de color, caras de muro y sprites

**Las 4096 entradas de la tabla convencional coinciden con DOS.** [El lector](../../src/simulation/shade_table.cpp) obtiene las 13 filas ordinarias del archivo original del usuario y reproduce la inicialización de las tres restantes. Las pruebas de extremos de muro y de selección radial también coinciden. El contraste de color de pantalla completa debe considerar además la proyección y la interpolación dentro de cada cara.

## Procedencia y alcance del lector

B792h reserva 1000h bytes y guarda el segmento en DS:8AD4h. B7A1h elige el segmento reubicado 1E07h, D0h párrafos antes del segmento de datos 1ED7h. B7ACh copia D00h bytes. En la imagen del laboratorio se encuentran entre 16070h y 16D6Fh. En el módulo del ejecutable corresponden al intervalo semiabierto [15200h,15F00h). La secuencia de 3328 bytes coincide con las filas 0–12 de la captura DOS. No se encontró en GLOBAL.BSA.

El [adaptador](../../src/simulation/shade_table.h) lee RAMPAGE.EXE como datos mediante `Data`. Se verificó la edición MZ PKLITE de 69 044 bytes, SHA-256 `396bee932d597202540ceee1fd487225e372a721813e30d21f79c6b00cc4da14`. La versión nativa identifica esta edición por tamaño y FNV-1a. El flujo comienza en 0330h. Los bits se leen desde el menos significativo de cada palabra y se recarga la siguiente al agotar el decimosexto bit, antes de consumir el byte asociado. Se usa una ventana circular de 8192 bytes y se detiene la lectura al alcanzar 15F00h. Solo se retienen las traducciones. La aplicación no ejecuta el programa DOS ni necesita emulador, archivos extraídos o capturas.

Si falta RAMPAGE.EXE se avisa por la salida de errores y se devuelven 16 filas identidad. La iluminación histórica por índices requiere el archivo. Si está presente con tamaño o firma incompatibles, se rechaza. [La prueba de regresión](../../tests/table.cpp) comprueba las firmas independientes de cada fila, los índices protegidos, la ausencia del archivo y dos archivos sintéticos inválidos, uno de ellos del tamaño comercial.

| Filas | Memoria convencional | Copia de banco en BE64h |
|---|---|---|
| 0 | Identidad en las 256 entradas | Misma fila |
| 1–12 | Remapeos propios. Mantienen 0–15 y ningún índice superior entra en ese intervalo | Mismas filas |
| 13–14 | 0–15 se sustituyen por 0. El resto por DS:81D8h | Todos los índices pasan a DS:81D8h |
| 15 | B798h–B7E7h no escribe esta fila. Vale cero en las 96 capturas | Todos los índices pasan a DS:81D8h |

La intersección de índices invariables en las filas 0–12 contiene 43 entradas. DS:81D8h vale 112 con iluminación activa. La rama 112Fh lo cambia a 147 si 26E3h & 10h es cero. La prueba aislada de ambas ramas precargó memoria con 42 para distinguir un borrado de una fila intacta. Las dos copias coincidieron con las reglas anteriores. Se conserva el cero observado para la última fila en la modalidad estándar.

El [comparador](../../tools/tr006/table/compare.cpp) cotejó byte a byte cada tabla con las tres vistas por planta de [world.py](../../tools/tr005/world.py). Coincidieron 393 216 de 393 216 entradas y las 96 tablas tienen SHA-256 `29d3a65af2332b6af3e50b80edb19759a275761e590cb88b51feef38164d0dca`. La máscara de cobertura depende del índice fuente. El remapeo de color se aplica al texel cubierto.

## Selección radial

Se ejecutaron C467h y EA75h con todas las distancias enteras entre 0 y radio + 1, usando los radios 300, 320, 480, 500, 640, 800, 1000, 1100 y 1500. Las dos rutas coinciden en 6658/6658 casos cada una con [lighting.h](../../src/simulation/lighting.h). En ambas la distancia es el mayor desplazamiento absoluto más el cuarto entero del menor. Sea `h = radio/2` con división entera.

* **Muros y sprites.** C467h devuelve 0 si `d < h`. Desde `h`, la fila es `1 + (d-h)/max(1,h/13)`. Si supera 12 o se excede el radio, devuelve 14. C410h conserva el mínimo por fuente y C459h limita el resultado ordinario a 12.
* **Suelo y techo.** E957h llama a EA75h para los extremos de intervalos de pantalla. Por debajo de `h` devuelve la fila 0. En `[h,radio)` calcula `(d-h)*13/h`. Al agotarse todas las fuentes queda la fila 13. Esta comparación aísla los extremos de las muestras y deja fuera la interpolación y la elección de las coordenadas del texel.

## Caras de muro y alternancia

B91Eh copia los dos extremos en el mundo antes de recortar por profundidad. C354h promedia por eje truncando hacia abajo. C39Bh clasifica una vez por lámpara, incluidas las móviles. C436h suma la penalización por lámpara antes de elegir el mínimo de cada extremo. El coste de B90Ah es 8 filas, o 2 si 81AAh & 04h está activo. Las caras marcadas con −1 y las diagonales de tipo 0Dh evitan esa penalización.

| Cara DOS según 955Ch | Condición de penalización en C499h con centro (X,Y) |
|---|---|
| 0, norte | Y de lámpara ≥ Y |
| 1, este | X de lámpara < X |
| 2, sur | Y de lámpara < Y |
| 3, oeste | X de lámpara ≥ X |

La igualdad del ojo se trata al revés que la de la fuente porque BAFDh resta ojo a centro y C499h resta centro a fuente. El ensayo aislado de C339h confirmó 300 aristas con tres fuentes, dos costes y ambos signos, 185 con extremos de distinto nivel. El contraste directo adicional de `Field::wall` cubrió 750 aristas con luz del jugador y una luz móvil, las cuatro caras y ambas diagonales. Coincidieron **1500/1500 extremos** en el modo estándar. Se contrastan extremos dados, sin determinar por esta vía la geometría elegida por el trazador.

* BA54h conserva en 78D8h la profundidad del extremo izquierdo proyectado tras el recorte de BD39h. B95Ch y B98Eh ya habían restado 30 a la componente frontal. Se verificó el umbral en ambas orientaciones con 499, 500 y 501.
* Hasta 500 inclusive, C8A6h usa `q = filaInicial * 256` y suma después de cada columna `trunc((filaFinal-filaInicial)*256/(ancho+2))`. La pareja es `min(13,q>>8)` y `min(13,(q+320)>>8)`. Coincidieron 845 incrementos y 2535 pares comprobados por separado. Con extremos ordinarios la primera fila queda en 0–12. La segunda puede alcanzar 13. C57Eh parte de la segunda cuando `(x XOR y) & 1`. C63Ah intercambia las tablas incluso al saltar un texel 0 de reja. Se confirmaron 512 decisiones con índices sintéticos, máscara activa e inactiva y ambas paridades por eje.
* Por encima de 500, BB49h usa el máximo de los desplazamientos absolutos proyectados entre los extremos superiores como divisor. La ruta BC0Ch suma el incremento antes de seleccionar la fila, sin alternar las dos tablas. Las columnas con fila ≥14 se omiten. En cinco recorridos controlados se verificaron 76 columnas. Con extremos 0 y 12 en doce pasos llegó a 13 en la última columna. Al invertirlos omitió la última por desbordamiento de la resta. Son entradas sintéticas de rutina.
* Hay una selección excepcional en C339h si 896Bh & 01h está activo. Toma la fila 896Ch sin calcular los extremos. E0E9h puede asignar hasta 13 mediante una lista de 16 posiciones en 80D4h. Las 16 posiciones estaban vacías en las cuatro instantáneas de planta usadas para contrastar atributos. Falta demostrar su activación en partida.

La política regional de Vortex recibe la posición sobre el segmento. Se han verificado las reglas de los extremos. Quedan fuera de esa garantía la secuencia exacta de columnas recortadas, el acumulador 8.8 de pantalla y la alternancia por píxel.

## Sprites y atributos de INF

D107h, D38Bh y D558h llaman a C3DBh con las coordenadas de 65D0h y 65D2h. En 240 casos controlados se variaron los bits de iluminación y representación, la posición y el estado anterior de las luces móviles. Las tres rutas omiten la tabla con 81AAh & 8000h u 8BA9h & 2. En la ruta CFA de D354h, 8BA9h & 20h selecciona directamente la fila 1 mediante el segmento desplazado 10h párrafos.

FF8Ch–FF93h copia el campo F de INF en 8BB3h + 5 por índice. Se probaron los 64 valores y 256 combinaciones con los bits de ficha en CDE1h. De 2444 definiciones de las 32 plantas hay 1992 con F igual a 0, 379 con 1, 8 con 5, 61 con 32 y 4 con 33. Se cotejaron 333 bytes de atributo con los registros reales de las plantas 4, 13, 24 y 32, sin diferencias.

* 8BA9h & 20h se activa con F & 16 o el bit 0020h de la ficha en +0Fh. F & 32 modifica la altura por DEAFh. No se hallaron definiciones con F & 16.
* 8BA9h & 2 se activa con F & 8 o el bit 0200h de la ficha. Ningún F lo solicita. Sí aparece la escritura de 0200h en 51C0h para efectos contra pared y en 39E2h para el efecto adicional del Meta-Node.
* Las tres rutas borran de 87A9h tantos bytes como fuentes fijas y jugador indique 81EEh. Un indicador residual de lámpara móvil puede conservar la penalización de un muro. El efecto se reprodujo al preparar ese byte a 1. Las muestras libres de CFA disponibles no muestran una discrepancia atribuible a este estado. Falta una traza enlazada de la superficie previa y del sprite para reproducirla en condiciones de partida.

Se reutilizaron los cinco barridos de [colors.py](../../tools/tr005/hits/colors.py). El comparador usa posición, pose de ataque y fotograma de DOS, además de los índices fuente de [palette.py](../../tools/tr005/hits/palette.py) y el fondo medido. Recalcula la selección con la luz del jugador, las lámparas de INF y el fogonazo del actor mediante `lighting::Field`. La tabla medida se consulta solo para contrastar el resultado.

| Comprobación | Resultado |
|---|---:|
| Filas completas de CFA | 230/230, equivalentes a 58 880 índices |
| Distribución de las filas seleccionadas | 188 en 0, 1 en 2, 41 en 3 |
| Índices finales de columna con fondo | 46 000/46 000 |
| Texeles fuente muestreados | 1785 opacos y 2979 transparentes |
| Opacos que reproducen el índice de fondo | 88 |

En `color7` el Meta-Borg pasa de fila 3 a 0 en los pulsos relativos 26, 30, 36 y 44 por su fogonazo en el fotograma 8. En `color9` la lámpara fija de (6208,2496) permite pasar de 1 a 0 en 45 dibujos del Meta-Guard. El ensayo verifica la traducción y conservación del fondo en una columna sincronizada. La posición, los texeles de entrada y el fondo son condiciones del ensayo.

## Reproducción privada

El test `table` del proyecto solo necesita la instalación comercial. Para contrastar además el corpus histórico, [dos.py](../../tools/tr006/table/dos.py) requiere Unicorn y las capturas privadas de TR-005 y de la imagen de investigación. El comparador usa la biblioteca del punto de partida para el lector de mapas, junto con los nuevos selectores de cabecera y el lector de tablas. Desde la raíz en macOS se ejecutó lo siguiente.

```sh
mkdir -p research/tr006/lut
clang++ -O2 -Wall -Wextra -Wpedantic -std=c++17 -I../VortexEngine/include \
  -Isrc -I/opt/homebrew/include src/simulation/shade_table.cpp \
  tools/tr006/table/compare.cpp build/baseline6/librampage.a -o research/tr006/lut/compare
research/tr006/lut/compare
research/env/bin/python tools/tr006/table/dos.py research/tr006/lut/compare
```

El lector y su prueba aislada se ejecutaron con AddressSanitizer y UndefinedBehaviorSanitizer. Los datos del juego, el código DOS y los volcados se mantienen fuera del código distribuible.
