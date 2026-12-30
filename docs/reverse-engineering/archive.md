# Instalación, archivo BSA y películas

## Medidas de conservación

Se preparó un manifiesto SHA-256 de los 60 archivos de la instalación. La comparación posterior al desarrollo conservó esos 60 contenidos. El análisis en DOSBox-X utilizó una copia privada independiente. La distribución contiene RAMPAGE.COM, un EXE con cabecera MZ y marca PKLITE, DEFAULT.CFG, HELP.TXT, cheats.txt, controladores ADV y bancos. Los ejecutables 16 bits, sus controladores y los registros de investigación quedan fuera del camino de ejecución nativo.

## GLOBAL.BSA

El contador little-endian de 16 bits en cero es 1119. El directorio empieza en 8 796 434 − 1119 × 18 = 8 776 292. Cada registro tiene 14 bytes de nombre terminable en NUL y un tamaño little-endian de 32 bits. Los datos se concatenan en el mismo orden a partir del byte 2. La última posición libre coincide exactamente con el principio del directorio. La prueba data confronta los bytes de cada entrada con los del bloque acumulado.

[Data](../../src/assets/data.cpp) comprueba primero si cabe el número de registros. Cada tamaño se compara con el espacio restante antes de avanzar. Se rechazan nombres vacíos, separadores, secuencias de navegación, caracteres fuera del intervalo DOS usado, duplicados al normalizar mayúsculas ASCII, entradas vacías y datos sobrantes. La lectura externa solo usa los nombres enumerados en la carpeta y limita cada archivo a 128 MiB. El adaptador mantiene el contenido de cada entrada y memoriza los externos bajo demanda. La caché se regenera al iniciar, sin escritura en el juego original. No hay suma de integridad interna por recurso.

Las variantes se describen por separado en [arte](art.md), [audio](audio.md) y [niveles](levels.md). El contenido de RAMPAGE.TFA es compatible con datos de perfilado de Turbo Profiler, no se interpreta en la partida.

## FLC

[Film](../../src/assets/flc.cpp) requiere cabecera de 128 bytes, tamaño declarado coherente, identificador AF12h, 320 × 200 a 8 bits, recuento y periodo válidos. El decodificador salta el prefijo F100h y la miniatura de tipo 18. Procesa las imágenes F1FAh con cambios de paleta de tipo 4, líneas BRUN de tipo 15 y deltas por palabras de tipo 7. Las lecturas se limitan al contenedor padre y se verifican las coordenadas antes de escribir en la superficie. Los índices y la paleta se mantienen de una imagen a la siguiente. Se consultaron las descripciones del formato de [CompuPhase](https://compuphase.com/flic.htm) y [Steve Hollasch](https://steve.hollasch.net/cgindex/formats/fli.html).

Se decodificaron las 1355 imágenes declaradas y los 27 enlaces de retorno adicionales. En los 27 casos se recuperan los índices y la paleta iniciales al aplicar el enlace y se consume todo el archivo. El enlace queda fuera de una reproducción normal. El diagnóstico individual usa los milisegundos de la cabecera. La campaña cuantiza al contador DOS y dispara eventos en los cuadros atravesados, también si se presentan menos imágenes. Véanse las [llamadas, duraciones y señales](sequences.md). Quedan pendientes tiempos de carga, fundidos y comprobación de sincronía acústica con una tarjeta DOS.
