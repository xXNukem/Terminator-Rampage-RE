# TR-003 · Siete encuentros de laboratorio

Se utilizó DOSBox-X con núcleo normal a 30 000 ciclos, control de teclado programado y una sonda INT 1Ch en copias independientes. La sonda llega al ascensor de la primera planta, cambia el número de origen para que el ejecutable cargue el mapa elegido y avanza la puntuación. En el pulso 866 coloca al jugador mirando al actor, a cuatro celdas, sin disparar. Los siete actores pertenecen a los mapas originales. No se crearon actores para esta medición. El cambio de posición y la alteración de la planta hacen que las pruebas sean exclusivamente diagnósticas.

Entre los pulsos 850 y 959 se leyeron la planta, la salud del jugador y los 28 bytes del actor. Se identificó el registro desde DS:101E por sus coordenadas iniciales y se comprobó su familia en +19h. La tabla compara posiciones en unidades de 1/128 de celda. La columna de activación mide el primer pulso relativo con el bit 10h en la palabra +14h. Los instantes DOS de comparación son +55 y +91 pulsos de BIOS, aproximadamente 3 y 5 segundos. El comparador nativo construye la misma planta con su distribución original, coloca la cámara en la posición de prueba y avanza con entrada vacía hasta los pasos 180 y 300. Los generadores aleatorios no se sincronizaron.

| Familia | Planta | Jugador | Actor inicial | HP actor | Bit 10h | DOS 3 s | Nativo 3 s | DOS 5 s | Nativo 5 s | Salud jugador DOS / nativa a 5 s |
|---|---:|---|---|---:|---:|---|---|---|---|---|
| Skimmer | 4 | 7872,448 | 7360,448 | 25 | +2 | 7828,477 | 7789,465 | 8296,474 | 7789,465 | 100 / 100 |
| Seeker | 4 | 704,448 | 192,448 | 50 | +2 | 591,448 | 591,448 | 591,448 | 591,448 | 100 / 100 |
| Terminator | 13 | 6976,4416 | 7488,4416 | 100 | +2 | 7488,4416 | 7488,4416 | 7488,4416 | 7488,4416 | 100 / 100 |
| Infiltrator | 13 | 9024,3264 | 9024,2752 | 100 | +2 | 9024,2752 | 9024,2752 | 9024,2752 | 9024,2752 | 100 / 100 |
| Meta-Borg | 24 | 6848,5696 | 7360,5696 | 150 | +1 | 7360,5696 | 7360,5696 | 7360,5696 | 7360,5696 | 100 / 100 |
| Meta-Guard | 24 | 6208,2880 | 6208,2368 | 200 | +1 | 6208,2368 | 6208,2368 | 6208,2368 | 6208,2368 | 100 / 100 |
| Meta-Node | 32 | 6208,6976 | 6208,6464 | 2000 | +1 | 6208,6464 | 6208,6464 | 6208,6464 | 6208,6464 | 100 / 94 |

## Corrección de P1-08

El primer comparador nativo avanzaba el Seeker hacia +X en pasos de 20 y llegaba a X=592 en veinte avances. En DOS las muestras de los pulsos +4, +6 y +8 muestran 211, 230 y 249. El último movimiento llega a 591 en +44. Dos pulsos después la distancia almacenada es 127 y la palabra de estado cambia de 16h a 13h. Quedan 21 avances de 19 unidades desde el punto 192. La posición que conserva la tabla después del contacto es la del registro del actor, no una prueba de que siga en pantalla.

4AC0h utiliza interpolación entera de octantes y refleja el ángulo con 127, 255 y 511. 354Dh multiplica por el seno con signo y consume la palabra alta. El máximo positivo de la tabla es 32767 y el negativo llega a −32768. Para la velocidad 40 de la instrucción en 2DFCh, la diferencia entre redondear hacia abajo o usar coma flotante se hace visible en los dos sentidos del pasillo. El port calcula los pasos de las siete familias con esta convención. Se contrastaron los 640 valores de seno y coseno de DS:6DD0h con los calculados. Algunos difieren en una unidad, pero los desplazamientos resultantes coincidieron para los cinco operandos 25, 30, 35, 40 y 80. La prueba `seekerSteps` exige cada avance y el momento de contacto en los dos sentidos.

El Skimmer empieza en el rumbo DOS cero y mantiene su orientación al quedar dentro de ocho unidades de giro. Las posiciones de su evasión siguen divergiendo. Las cinco familias que permanecieron en la misma celda durante estas muestras también la conservaron en el port. La diferencia de salud en el último ensayo requiere comparar aparte las tiradas, la protección y la temporización de las ráfagas. No se ha demostrado coincidencia de las trayectorias al atravesar puertas o bordear plataformas.

Las copias de laboratorio, incluidos los siete READ.RAW de 3 520 bytes, están en `research/tr3/enemy0` a `enemy6`. Tres procesos de la primera tanda no terminaron. Se repitieron con directorios de usuario separados y las tres trazas válidas sustituyeron a esos intentos en la tabla. El comparador y sus salidas se conservan localmente como `follow.cpp`, `follow.log` y `motion.log`. Las pruebas de victoria solo usan las acciones del conductor y no consumen estos archivos.
