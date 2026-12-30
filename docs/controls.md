# Guía rápida

## Menú

Nueva partida está seleccionada al arrancar. Las flechas verticales mueven la selección y las horizontales cambian la dificultad. Easy está un paso a la izquierda de Normal. Intro o espacio confirman y Esc retrocede. También se puede pulsar sobre los botones. N empieza y L abre la carga. Una tecla o un clic omite cada uno de los dos créditos de inicio. Después, una pulsación pasa de los logotipos DOS a la introducción y otra al menú. Usar `--skip-intro` para saltar todo el arranque. Durante la victoria avanza un clip. El texto de misión tiene su propia secuencia tras iniciar partida.

## EXTRAS → CINEMATICS

Pulsar X en el menú principal o elegir EXTRAS y abrir CINEMATICS. Todas las películas están disponibles desde el inicio. La lista muestra título, miniatura y nombre original. En Additional Footage se conservan los fragmentos cuya función en el juego se desconoce.

| Acción | Entrada |
|---|---|
| Cambiar categoría | Izquierda y derecha o flechas de la cabecera |
| Elegir película | Arriba y abajo o clic. Inicio y Fin saltan a los extremos |
| Ver la película entera | Intro, espacio, PLAY o PLAY CLIP, clic en la miniatura o en la fila seleccionada |
| Ver el montaje de la categoría | S o botón de secuencia si hay un montaje conocido |
| Ver las 27 por orden de galería | A o PLAY ALL |
| Pausar o reanudar | Espacio, P, Intro o clic durante la reproducción |
| Pasar a otra película | Izquierda y derecha durante la reproducción |
| Volver a la lista sin perder la selección | Esc. Otro Esc vuelve a EXTRAS y otro al menú |

La reproducción individual conserva los fotogramas del archivo. Los montajes reproducen los tiempos y señales de la campaña. Salir restablece la música del menú, sin prometer la misma posición musical exacta.

## Identificación y ranuras

Al salir de la introducción aparece la entrada de indicativo. Intro acepta la propuesta y Esc cancela la edición. El arranque directo la omite. F2 en el menú principal edita el indicativo de la partida siguiente. F2 en la pantalla de guardar edita el título de la ranura seleccionada. El primer carácter sustituye la propuesta inicial. Retroceso borra, Intro acepta y Esc cancela. Se admiten 9 y 24 caracteres ASCII respectivamente. La escritura de la partida sigue requiriendo elegir la ranura y confirmar cuando proceda. El indicativo se conserva dentro de la partida.

## Partida

| Acción | Entrada inicial |
|---|---|
| Avanzar y retroceder | W y S, flechas verticales, botón derecho para avanzar |
| Desplazamiento lateral | A y D o Alt con flechas horizontales |
| Girar | Eje horizontal del ratón o flechas horizontales |
| Correr | Mayúsculas izquierda o Ctrl izquierdo |
| Usar puerta o ascensor | E o espacio, mirando de cerca al panel |
| Disparar | Botón izquierdo o Intro. Un clic ante una puerta cerrada intenta abrirla |
| Elegir arma | 1–8, F1–F8 o rueda entre las armas disponibles |
| Cambiar granada o potencia | Repetir 7 u 8 para recorrer los modos, o usar menos e igual hasta alcanzar un extremo |
| Alternar ráfaga cuando es posible | B |
| Mapa explorado | Tab. La rueda o menos e igual cambian la escala, las flechas desplazan la vista e Inicio la centra |
| Alternar radar e identificación | M y T, respectivamente |
| Inventario de piezas V-TEC | V o I. F1 alterna la lista. Con I también se incluye el resumen de armamento y tarjeta |
| Estadísticas | F9 |
| Configurar o pausar | Esc, P o F10 |
| Pantalla completa | F11 |
| Guardar y cargar | Esc, luego S o L, flechas e Intro. Confirmar con Y o cancelar con N |
| Tras morir | Intro reinicia, L abre la carga y Esc vuelve al menú |

Una tecla normal cierra las páginas de información.

## Opciones del port

Pulsar **O** en el menú principal o en SETUP. También se puede elegir **SETUP → OPTIONS**, incluso al pausar una partida. La pantalla ocupa el área original 4:3. Las bandas exteriores quedan fuera de los controles.

| Página | Ajustes |
|---|---|
| G · GRAPHICS | Resolución, pantalla completa, renderizador, aspecto, VSync, límite de FPS y campo de visión (FOV) |
| S · SOUND | Activación y diez niveles de volumen para música y efectos por separado |
| C · CONTROLS | Velocidad del ratón, inversión del giro y acceso al teclado |
| KEYBOARD | Avance, retroceso, desplazamientos laterales, uso, carrera y mapa |
| P · GAMEPLAY | Interpolación, escala del HUD y movimiento |

**GRAPHICS → FOV** ajusta el ángulo horizontal de referencia 4:3 de 60 a 120 grados en pasos de 5. El original es 90. Auto amplía los lados en pantallas panorámicas. Desactiva VSync para usar el límite de FPS.

**GAMEPLAY → MOVEMENT** se aplica tanto a WASD como a las flechas, Alt y el avance con el botón derecho. Se puede cambiar durante una partida.

- **AUTO** es el valor inicial. Usa UNIFORM en el arranque normal y DOS con `--original`.
- **UNIFORM** mantiene la misma velocidad al avanzar, retroceder o desplazarse de lado. Combinar dos direcciones conserva la velocidad total. Correr aumenta la velocidad un 50 %.
- **DOS** conserva los pasos laterales más cortos, la suma de ejes al moverse en diagonal y el redondeo del original. Se puede elegir también en panorámico.

Tab y Mayús+Tab cambian de página. También sirven Re Pág, Av Pág y los botones superiores. Arriba y abajo eligen una fila. Izquierda y derecha ajustan el valor. Intro o espacio activa la selección. Con ratón, pulsar la flecha izquierda para disminuir, la derecha para aumentar o el nivel deseado de la barra de volumen.

En KEYBOARD, elegir la acción y pulsar Intro o hacer clic. Pulsar la nueva tecla cuando aparezca PRESS KEY. Esc cancela la asignación. Si una tecla ya estaba asignada a otra acción editable, se intercambian ambas. Las teclas reservadas se rechazan.

DEFAULTS restablece todos los ajustes y asignaciones. RETURN o Esc vuelve a la pantalla anterior. Los cambios se guardan en el perfil habitual al salir de OPTIONS en una sesión interactiva. Las ejecuciones de diagnóstico conservan la protección de escritura descrita en la guía de compilación.


## Orientación

Los objetos se recogen al entrar en su celda. La salud y las reparaciones se conservan cuando no hacen falta. Buscar tarjetas antes de descender, revisar la indicación del neuroescáner y completar el V-TEC con 14 componentes distintos. En las plantas 14 y 15 hay sectores separados. Conservar una partida antes de bajar y explorar los dos ascensores, volviendo a 14 si hace falta. Para el Meta-Node, el conductor probado usa V-TEC a 200 W, alterna fuego y cobertura y deja que se recargue la energía. El blindaje del jefe absorbe 145 puntos por disparo. B conserva un ajuste independiente para M-16, AK-47 y V-TEC.

## Trucos

Mantener R, G, K y O a la vez habilita Ctrl con una cifra de la fila superior. 1 revela la planta, 2 entrega el arsenal y munición, 3 alterna munición ilimitada, 4 alterna invulnerabilidad y 5 concede la tarjeta local. Se interpretó cheats.txt de la instalación. La prueba de campaña prescinde de estos atajos. El acceso directo por línea de órdenes usa ranuras distintas.


## Frecuencia y resolución

El límite inicial de un perfil nuevo es 120 FPS. Para jugar sin ese límite ni sincronización vertical, añadir `--fps 0 --no-vsync`. El monitor y el compositor pueden seguir regulando la presentación. Para pantalla ultraancha usar `--aspect auto`. El modo `--original` activa la referencia de 320 × 200 a 90° con puertas por fases y muestreo discreto. La elección explícita de DOS o UNIFORM prevalece sobre AUTO con cualquier resolución.
