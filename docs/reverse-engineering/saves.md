# Partidas guardadas

## Evidencia DOS

La instalación inicial no incluye un ejemplo de partida. En la [captura de memoria](sequences.md) las funciones 4CF8h y 4D23h solicitan un nombre de hasta 9 caracteres y una descripción de hasta 24. La rutina 56CCh incrementa el número de ranura desde uno y utiliza la cadena de formato de DS:396F y el sufijo de DS:275E. En 5617h..5649h se escribe un bloque a partir de DS:0F52 con longitud tomada de DS:26E1 y se cambia la extensión a la de DS:2762. Los nombres resultantes son `GAME%d.SAV` y `GAME%d.SAE`. En esta captura DS:26E1 vale 178Fh, equivalente a 6031 bytes. La carga en 553Dh..5586h usa ambos nombres.

En B63Eh..B695h se observan escrituras de FA00h, 300h y DE7h bytes y una llamada adicional a B364h. Las dos primeras longitudes y el origen de la segunda son compatibles con una imagen VGA y su paleta. Queda por reconstruir el resto del estado DOS y comprobar el contenido de ranuras creadas durante una partida. El port usa un formato propio y no importa ni modifica partidas DOS.

## Formato nativo TRSV 1

La implementación está en `src/persistence/save.cpp`. Los enteros son de 32 bits little-endian, con signo según el campo. Los booleanos admiten un byte 0 o 1. Posiciones, velocidades y ángulos usan IEEE 754 de 64 bits little-endian. Se guardan los campos explícitamente, sin volcar estructuras C++.

| Orden | Contenido |
|---|---|
| Cabecera | Firma ASCII TRSV, versión 1, FNV-1a de geometría MAP1/FLOR y posiciones e identificadores de entidades |
| Partida | Planta, dificultad, contador de combate, reloj lógico, generador aleatorio, victoria |
| Jugador | Posición, ángulo, salud, armadura, armas, piezas, granada, calor, temporizadores, puntuación, contadores, cinco reservas de munición, disparo automático, potencia de 1 a 4 y dos ventajas |
| Plantas | Recuento y por planta tarjeta, bytes del automapa, puertas y actores. Las tres colecciones llevan longitud. Las puertas conservan índice, espera, desplazamiento y sentido. Los actores conservan posición, ítem, salud, temporizadores, pose, orientación y retirada |
| Proyectiles | Recuento y por proyectil posición, dirección, vida y clase |
| Cierre | FNV-1a de los bytes anteriores para detectar daños accidentales |

La escritura crea un directorio temporal exclusivo junto a la ranura y comprueba el cierre antes del reemplazo por renombrado. Un fallo de serialización conserva la ranura anterior. No hay garantía de persistencia ante corte eléctrico entre el cierre y el vaciado del sistema de archivos. El límite de lectura es 16 MiB. La carga valida la huella, referencias, coordenadas y recuentos en un estado independiente. El mapa y las puertas se reconstruyen con las API de Vortex. La cola de sonidos ya emitidos, el cursor musical, los mensajes transitorios y la interpolación visual no forman parte del estado de simulación.

`tests/save.cpp` comprueba la restauración de una planta inactiva, proyectil en vuelo, apertura solicitada en reposo, cierre parcial y equivalencia binaria tras 600 pasos adicionales con las mismas entradas y eventos sonoros. También comprueba truncamiento, cambio de byte, incompatibilidad de mapa, conservación de la sesión tras error y conservación de la ranura tras fallo de guardado.

## Formato nativo TRSV 2 y migración

TR-002 escribe la versión 2. La versión 1 anterior sigue siendo un formato de entrada. Al cargar se comprueba la huella calculada con la convención histórica de FLOR en la diagonal D114 de (58,53) en la planta 9. El actor cambia de ID 21 a 19 manteniendo su estado de recogida. La huella antigua se reconstruye desde los mapas y las posiciones. No se acepta una campaña distinta por el hecho de usar un archivo de versión 1.

La versión 2 añade al estado general el índice del objetivo reconocido. En el bloque del jugador se incluyen energía de 0 a 1000, máscara de disparo automático, fase de marcha, cuenta de detonación, gatillo, diez durabilidades, ocho contadores de disparos, ocho de impactos y siete de bajas. Tras las puertas de cada planta se guardan las posiciones de munición caída y sus referencias INF con longitud y validación de duplicados. Cada actor añade transformación, primera alerta, recuperación, marca de botín, ráfaga y fase de ataque. Las puertas pasan de 32 a 42 unidades de recorrido con conversión proporcional al leer la versión 1.

Al leer una partida antigua se conserva la munición, incluso si difiere de una partida nueva. Se reparte la protección porcentual entre las diez zonas conservando el total. La energía se reconstruye a partir del calor y el modo compartido se traslada a las tres armas conmutables. Una transformación antigua T-800 en la posición de un infiltrado pasa a CSM-101 transformado. No existen estadísticas históricas por arma en TRSV1. Se mantienen los totales y el desglose empieza en cero. Los proyectiles antiguos pueden terminar su vuelo. La geometría y reglas nuevas se aplican al continuar.

La prueba opcional TR_V1_PATH recibió una ranura creada con la compilación anterior al cambio, Normal en el primer paso. Se comprobó que mantuviese 50 balas al leerla, guardarla en otra ruta y volver a cargar. No se abrieron ni convirtieron automáticamente partidas del perfil personal. La migración de todos los posibles estados de TR-001 no se ha probado. La sustitución de opciones y ranuras comparte la utilidad de almacenamiento de src/persistence/storage.h.

## Formato nativo TRSV 3

Después de los datos comunes se guardan indicativo, descripción, arma solicitada durante la bajada, separación del apoyo y velocidad de caída. La posición objetivo de cada actor se conserva al serializar su planta. Se comprueban longitudes y caracteres, inventario, fase del cambio, límites del mapa y velocidad de caída. Las versiones 1 y 2 recuperan los valores iniciales para campos ausentes. Los datos se validan antes de publicar la partida restaurada.

Se ensayó la lectura de dos ranuras generadas por las implementaciones anteriores. Con `TR_V2_PATH` se leyó una copia de TR-002, se verificó la restauración y se guardó en un archivo distinto con versión 3, comprobando la igualdad byte por byte del original. Se mantiene la prueba `TR_V1_PATH`. Las partidas del usuario no se convierten al arrancar. Guardar de nuevo utiliza TRSV 3. Un ejecutable anterior no podrá leer esa nueva versión.

## TR-004 · Continuación y retorno por ascensor

Se mantiene la disposición binaria de TRSV3. Los residuos impares del campo de 32 bits en el desplazamiento 28 corresponden a partidas antiguas. Los valores pares codifican el número de extracciones de la nueva cola DOS multiplicado por dos. TRSV1 y TRSV2 se restauran con la secuencia anterior. El índice nuevo admite 31 bits y una semilla reproducible. Una versión anterior del port no reanudará correctamente la aleatoriedad nueva. Se verifican las fronteras de relleno y el ancla visual del Seeker en [save](../../tests/save.cpp). Véase [la regla de extracción](../fidelity/ai4.md).

La restauración directa conserva los estados de la planta actual. Al volver en ascensor se reconstruyen la posición y la salud de los supervivientes, los objetos ordinarios y las puertas, con conservación de las bajas, la tarjeta y el inventario del jugador. [Dos trazas de ida y vuelta](../fidelity/world4.md) comprueban la diferencia. No cambia el formato ni se importan guardados comerciales.

## TR-005 · Formato nativo TRSV 4

Se leen las versiones 1–3 y se conserva la escritura de 3 cuando representa todo el estado. Las partidas con semilla de sesión, persecución activa, efectos activos, cursor largo o un ancla distinta del ojo pueden requerir TRSV4. La nueva versión conserva el generador y su fase, los temporizadores de impacto, las coordenadas del sector iluminado y los nuevos campos de percepción, banco, giro y persecución. Un binario más antiguo no lee TRSV4. No se convierte el perfil por lotes. Se probaron copias de las tres versiones y otra guardada por TR-004 tras 511 extracciones.

La [sonda de carga](../fidelity/random5.md) confirmó que DOS recupera la posición y las balas pero mantiene el consumo aleatorio posterior al guardado. Las ranuras nativas recuperan también la secuencia para permitir una continuación determinista. [replay](../../tests/replay.cpp) y [campaña](../testing/campaign.md) contrastan los bytes del estado sin incluir el cursor musical, las notificaciones ni la presentación.
