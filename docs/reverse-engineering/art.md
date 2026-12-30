# Recursos gráficos de GLOBAL.BSA

La prueba se hizo con el archivo de 8 796 434 bytes y SHA-256 `564b52e8c941d2d614e9a5c2352921e60839fe840c72ee47608659ceb975538f`. Los lectores residen en [art.cpp](../../src/assets/art.cpp). Todos los campos de varios bytes documentados aquí se leen en orden little-endian. Los datos se decodifican bajo demanda desde la instalación del usuario. La caché permanece en memoria durante la vida de `Art`.

## Alcance comprobado

| Grupo | Recursos | Imágenes o entradas de fuente que ofrece Art | Índices expandidos |
|---|---:|---:|---:|
| IMG, incluido SMTXT | 759 | 855 | 3 664 495 |
| SET | 91 | 360 | 1 474 560 |
| CFA | 75 | 750 | 8 331 758 |
| DFA | 43 | 530 | 3 544 672 |
| CIF | 1 | 9 | 576 |
| MNU | 5 | 5 | 320 000 |
| FONT.DAT | 1 | 95 | 3 619 |
| BITENG.COL | 1 | Una paleta | 0 |
| **Total** | **976** | **2 604** | **17 339 680** |

La cuenta incluye dos avances en blanco añadidos para el espacio y las posiciones reservadas de SMTXT. La prueba lee cada recurso, dimensiones, recuento y contenido. Solo parte de las imágenes se revisó visualmente. El número de entradas que carga una partida concreta depende del recorrido. `RAMPAGE.TFA` lleva la identificación de Turbo Profiler y la ruta de un ejecutable DOS. No hay indicios de que sea una animación.

## Paletas

`BITENG.COL` empieza por los valores de 32 bits 776 y 0xB123, seguidos de 256 ternas RGB de 8 bits por componente. Para las paletas locales de IMG y MNU los componentes están entre 0 y 63. El menú principal de DOSBox-X confirma la expansión de seis bits de Vortex `ChannelEncoding::nearestSixBits` en los 768 canales. La variante que replica bits altos difería en 137 componentes. El adaptador publica colores opacos 0xRRGGBBFF con `vortex::palette`. El índice 0 se enmascara al componer armas y actores. Las superficies opacas conservan el color 0.

## IMG, MNU, SET y CIF

- 411 IMG son matrices de índices de 64 × 64 sin cabecera. La prueba de tipo también comprueba que los bytes del comienzo no representen una cabecera plausible. Así se detectan imágenes con cabecera truncadas a 4096 bytes.
- 345 IMG tienen seis palabras de 16 bits para X, Y, ancho, alto, banderas y longitud de datos. Las 306 imágenes con el byte bajo de banderas a cero contienen índices sin comprimir. Las otras 39 utilizan tipo 8. El bit 0x0100 anuncia una paleta local de 768 bytes tras el bloque. Aparece en las ocho INTXT, las dos DEATHTX y CREDIT. No se asigna significado concluyente al bit 0x0800.
- Los otros tres IMG son `SMTXT.IMG` y dos texturas sin cabecera. La longitud y la máxima correlación vertical apuntan a 63 × 79 para `TT02L25.IMG` y 64 × 49 para `TSD01L14.IMG`. La revisión visual muestra formaciones de cueva y un panel, respectivamente. Sus dimensiones lógicas en el DOS siguen siendo una deducción.
- Los cinco MNU son imágenes completas 320 × 200 con la misma cabecera, banderas 0x0904 y paleta propia. Contienen los fondos y el texto de las acciones. La selección de botones se estudia en [HUD](hud.md).
- Cada SET se divide en imágenes contiguas de 4096 índices. Las definiciones INF y NUMF concuerdan con la expansión de los grupos. `PART8X8.CIF` contiene 576 bytes sin cabecera que forman nueve imágenes de 8 × 8. En la [captura de memoria](sequences.md), 47BEh carga el nombre en DS:0ED2h y pasa AX y BX a 8. La rutina de carga 82CCh guarda estas dimensiones en 82E6h y 82E8h. En 47B5h se carga FONT.DAT. El uso concreto de cada imagen de PART8X8 sigue pendiente.

El tipo 4 de MNU usa una ventana circular de 4096 bytes inicializada con espacios y cursor inicial 4078. Cada bit de control, empezando por el menos significativo, selecciona un literal si vale uno o una copia si vale cero. En los dos bytes de la copia se codifican doce bits de posición absoluta y cuatro de longitud menos tres. Se permiten copias solapadas. En todas las imágenes de menú coinciden la longitud de entrada y los 64 000 índices de salida.

El tipo 8 de IMG comienza por una palabra con la longitud descomprimida, que debe coincidir con el área. A continuación se reutiliza el [mismo decodificador](../../src/assets/codec.h) que para MAP1 y FLOR. La [descripción de los niveles](levels.md) cubre el alfabeto adaptativo y la ventana.

## Animaciones

Los paquetes RLE comunes a CFA y DFA tienen longitud de uno más los siete bits inferiores de la cabecera. Si el bit superior está activo se repite el siguiente byte. En caso contrario siguen tantos literales como indica la longitud. Se verifica el final exacto de cada bloque.

**CFA.** Las cinco primeras palabras son ancho, alto, bytes empaquetados por fila, X e Y. En los bytes 10 y 11 se guardan profundidad y número de fotogramas. A partir del byte 12 hay 31 posibles posiciones absolutas de inicio de fotograma. La palabra en 74 indica el tamaño total. Desde el byte 76 hasta el inicio del primer fotograma se encuentra una tabla de traducción para profundidades menores de ocho. Los bloques RLE de cada fotograma se validan de forma independiente. Los píxeles empiezan por los bits más significativos y se reinician en cada fila. Se observaron 2 archivos de 3 bits, 2 de 5, 8 de 6, 33 de 7 y 30 de 8. Los de ocho bits carecen de tabla local.

**DFA.** La cabecera tiene seis palabras con número de fotogramas, X, Y, ancho, alto y longitud del primer bloque RLE. Cada bloque posterior indica su tamaño en bytes excluida la palabra de tamaño, el número de cambios y una lista de triples con posición lineal, longitud y bytes de reemplazo. Cada imagen posterior se obtiene a partir de la primera. En los 43 ficheros sigue un bloque adicional al final de las imágenes declaradas. Está vacío salvo en AUTO02, MISC012 y FOUNT1A. Se valida sin exponerlo como fotograma. Falta contrastar si el original lo muestra durante el bucle.

**Fuentes.** `FONT.DAT` tiene altura 7, 94 avances para los caracteres imprimibles desde ! hasta ~ y 100 matrices de siete palabras, con la tinta en los bits de mayor peso. `SMTXT.IMG` contiene seis filas de 48 bytes para 96 posiciones de cuatro bits. La primera posición es ! y cada byte agrupa dos glifos. El avance de espacio adoptado es cuatro. La fuente compacta del HUD se ha contrastado con una captura de la planta inicial.

## Diagnóstico y pruebas

Desde la raíz del proyecto con la configuración Release generada se puede inspeccionar una imagen individual en formato PPM. El índice de fotograma comienza en cero. Los ejemplos escriben en la carpeta privada de compilación.

```sh
cmake --build build/release --target tr_art
build/release/tr_art "$HOME/Desktop/RAMPAGE" MAINMENU.MNU > build/menu.ppm
build/release/tr_art "$HOME/Desktop/RAMPAGE" MUZBERTA.CFA 1 > build/shot.ppm
ctest --test-dir build/release -R '^(art|hud)$' --output-on-failure
```

[tests/art.cpp](../../tests/art.cpp) cubre longitudes, paleta, glifos, offsets de arma, cambios entre fotogramas, parches de DFA y datos truncados. Los resúmenes numéricos de los índices son controles de regresión de esta implementación. La evidencia visual independiente se detalla en [HUD](hud.md).

## Referencias de formato

Se consultaron la descripción de [IMG de ArenaToolBox](https://github.com/Dysperia/ArenaToolBox-BSATool) y las implementaciones de referencia de [compresión](https://github.com/afritz1/OpenTESArena/blob/main/OpenTESArena/src/Assets/Compression.h), [CFA](https://github.com/afritz1/OpenTESArena/blob/main/OpenTESArena/src/Assets/CFAFile.cpp), [DFA](https://github.com/afritz1/OpenTESArena/blob/main/OpenTESArena/src/Assets/DFAFile.cpp) e [IMG](https://github.com/afritz1/OpenTESArena/blob/main/OpenTESArena/src/Assets/IMGFile.cpp) de OpenTESArena, bajo [licencia MIT](https://github.com/afritz1/OpenTESArena/blob/main/LICENSE.txt). Se escribió un lector propio a partir de las estructuras contrastadas con los datos de Rampage. El proyecto no incorpora código ni datos de Arena.
