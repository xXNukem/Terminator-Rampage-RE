# TR-003 · Inventario de conservación

Se abre cada FLC, con sus colores y deltas originales. El tiempo individual es el producto de los fotogramas por los milisegundos de cabecera. Los montajes utilizan el reloj del programa DOS, cartelas, pausas y fundidos. El último fotograma visible tiene índice N−1. El retorno es el siguiente bloque de datos y se comprueba por separado, sin añadirlo a la duración. Los sonidos usan índices de cuadro desde cero.

Cada fila tiene una hoja de contacto local con doce muestras entre los extremos. Las columnas de cambios y píxeles iguales miden actualizaciones efectivas de paleta tras el primer cuadro y coincidencias RGB entre primer y último cuadro sobre 64 000. Un bucle puede repetir el mismo dibujo al principio y al final. No se deduce el orden narrativo de estos números.

| Archivo | N | ms por cuadro | Duración en s | Cambios | Píxeles iguales | Descripción visual | Uso en DOS y evento en campaña | Evidencia | Música | Efectos y cuadro | Galería | Validación nativa |
|---|---:|---:|---:|---:|---:|---|---|---|---|---|---|---|
| [AWAY.FLC](../../captures/tr3/AWAY.FLC.png) | 37 | 57 | 2.109 | 1 | 54155 | Apertura de una compuerta a franjas y salida de un módulo cilíndrico. | Uso sin demostrar, fuera de campaña | Sin literal | Sin asociación | — | Sí | RGB y retorno |
| [BOMB.FLC](../../captures/tr3/BOMB.FLC.png) | 19 | 71 | 1.349 | 0 | 21556 | Contador rojo junto a una estructura metálica. Un fogonazo blanco ocupa el plano. | Uso sin demostrar, fuera de campaña | Sin literal | Sin asociación | — | Sí | RGB y retorno |
| [CHEYENNE.FLC](../../captures/tr3/CHEYENNE.FLC.png) | 83 | 128 | 10.624 | 0 | 62091 | Entrada en la ladera de Cheyenne y vehículo en movimiento. | Introducción 3 | DS 0B5E · VGA | INTRO | — | Sí | RGB y retorno |
| [CTEST.FLC](../../captures/tr3/CTEST.FLC.png) | 11 | 71 | 0.781 | 0 | 63967 | Salida del vehículo vista desde arriba. | Victoria 5 | DS 09D8 · VGA, RAM, PCM | WIN | DRVFAST 0 | Sí | RGB y retorno |
| [CYBOR.FLC](../../captures/tr3/CYBOR.FLC.png) | 20 | 171 | 3.420 | 0 | 57715 | Una explosión envuelve el edificio de noche. | Victoria 7 | DS 09ED · VGA, RAM, PCM | WIN | EXPLODE5 3 | Sí | RGB y retorno |
| [DESERT.FLC](../../captures/tr3/DESERT.FLC.png) | 111 | 100 | 11.100 | 0 | 51928 | Desierto de Gobi a la luz de la luna. Una nube se expande. | Introducción 1 | DS 0B4A · VGA | INTRO | THUNDER 53,57,63, TERMX 95 | Sí | RGB y retorno |
| [ENDFLC.FLC](../../captures/tr3/ENDFLC.FLC.png) | 31 | 171 | 5.301 | 0 | 18878 | Montañas y luna. La imagen cede paso al texto del epílogo. | Victoria 8 | DS 09F7 · VGA, RAM, PCM | WIN | FIRESOFT 0 | Sí | RGB y retorno |
| [GETCAR.FLC](../../captures/tr3/GETCAR.FLC.png) | 44 | 185 | 8.140 | 2 | 15275 | El protagonista corre hacia el coche y ocupa el asiento del conductor. | Victoria 4 | DS 09CD · VGA, RAM, PCM | WIN | LIGHTS 12, START 23, DRIVE 26 | Sí | RGB y retorno |
| [HAND.FLC](../../captures/tr3/HAND.FLC.png) | 62 | 100 | 6.200 | 0 | 63608 | Una mano metálica emerge y se ven descargas frente a la luna. | Introducción 2 | DS 0B55 · VGA | INTRO | SPARK1 1 | Sí | RGB y retorno |
| [HANDWIN.FLC](../../captures/tr3/HANDWIN.FLC.png) | 26 | 171 | 4.446 | 0 | 19119 | Una mano mecánica se levanta con las llamas al fondo. | Victoria 9 | DS 0A02 · VGA, RAM, PCM | WIN | FIRELOUD 0 | Sí | RGB y retorno |
| [LOGO1.FLC](../../captures/tr3/LOGO1.FLC.png) | 37 | 71 | 2.627 | 1 | 41844 | Letras rojas giratorias sobre un campo de estrellas. | Inicio 1 | DS 0998 · VGA | LOGO | — | Sí | RGB y retorno |
| [LOGO2.FLC](../../captures/tr3/LOGO2.FLC.png) | 9 | 71 | 0.639 | 0 | 63194 | Logotipo de Bethesda con la línea de presentación. | Inicio 2 | DS 09A2 · VGA | LOGO | — | Sí | RGB y retorno |
| [METDEATH.FLC](../../captures/tr3/METDEATH.FLC.png) | 75 | 171 | 12.825 | 0 | 7731 | Arcos eléctricos y explosiones sobre el núcleo. El protagonista se aleja. | Victoria 1 | DS 09AC · VGA, RAM, PCM | WIN | SPARK1 0, VTEC 3,7,11, EXP1 5,16, SEEKERX 9,21, EXPLODE5 14,54,68, SPARK2 28, EXPLODE3 33, EXPLODE1 46, EXPLODE6 58 | Sí | RGB y retorno |
| [MORPH.FLC](../../captures/tr3/MORPH.FLC.png) | 102 | 114 | 11.628 | 0 | 29959 | Descarga en un pasillo y aparición de una figura humana. | Introducción 4 | DS 0B6B · VGA | INTRO | SPARK2 23 | Sí | RGB y retorno |
| [NUKE1.FLC](../../captures/tr3/NUKE1.FLC.png) | 49 | 28 | 1.372 | 0 | 51104 | Destello sobre el horizonte y nube de la detonación. | Muerte 2 | DS 08EA · VGA, RAM, PCM | INTRO | EXP1 1, FLASHOLD 33 | Sí | RGB y retorno |
| [NUKE2.FLC](../../captures/tr3/NUKE2.FLC.png) | 25 | 28 | 0.700 | 0 | 31 | Onda expansiva sobre edificios hasta saturar la pantalla. | Muerte 3 | DS 08F4 · VGA, RAM, PCM | INTRO | EXP1 1 | Sí | RGB y retorno |
| [NUKT800.FLC](../../captures/tr3/NUKT800.FLC.png) | 83 | 128 | 10.624 | 0 | 33 | Paisaje devastado, visión de máquina y texto. | Muerte 5 | DS 0909 · VGA, RAM, PCM | INTRO | LASER2 1,10, LASER1 8,15,25, BEEP 42,46,50,54,58, BEEP2 62,64,66 | Sí | RGB y retorno |
| [NUKTED.FLC](../../captures/tr3/NUKTED.FLC.png) | 29 | 128 | 3.712 | 0 | 1 | Una figura humana se consume en un destello. | Muerte 4 | DS 08FE · VGA, RAM, PCM | INTRO | TED 1, FLAME1 6, FLASHOLD 8 | Sí | RGB y retorno |
| [PAN_DOWN.FLC](../../captures/tr3/PAN_DOWN.FLC.png) | 113 | 114 | 12.882 | 0 | 47414 | La cámara baja desde la luna y las estrellas hasta la plataforma orbital. | Uso sin demostrar, fuera de campaña | Sin literal | Sin asociación | — | Sí | RGB y retorno |
| [PCDEATH.FLC](../../captures/tr3/PCDEATH.FLC.png) | 14 | 142 | 1.988 | 0 | 34635 | El personaje armado recibe impactos y cae junto a la pared. | Muerte 1 | DS 08DE · VGA, RAM, PCM | INTRO | AK47 1,7,10, CSM2T800 3 | Sí | RGB y retorno |
| [RENTRY.FLC](../../captures/tr3/RENTRY.FLC.png) | 62 | 71 | 4.402 | 0 | 44369 | Un módulo desciende hacia la atmósfera de la Tierra. | Uso sin demostrar, fuera de campaña | Sin literal | Sin asociación | — | Sí | RGB y retorno |
| [RUNELEV.FLC](../../captures/tr3/RUNELEV.FLC.png) | 20 | 142 | 2.840 | 0 | 18880 | El protagonista alcanza las puertas del ascensor seguido del fuego. | Victoria 2 | DS 09B9 · VGA, RAM, PCM | WIN | SEEKERX 1 | Sí | RGB y retorno |
| [SEQ.FLC](../../captures/tr3/SEQ.FLC.png) | 8 | 185 | 1.480 | 0 | 63572 | El personaje se coloca el casco en el garaje. | Victoria 3 | DS 09C5 · VGA, RAM, PCM | WIN | HELMET1 0, HELMET2 6 | Sí | RGB y retorno |
| [SKYNET.FLC](../../captures/tr3/SKYNET.FLC.png) | 182 | 71 | 12.922 | 0 | 43346 | Un mecanismo se abre bajo la estación, explosión y desplazamiento hacia la Tierra. | Uso sin demostrar, fuera de campaña | Sin literal | Sin asociación | — | Sí | RGB y retorno |
| [TIMEDIS.FLC](../../captures/tr3/TIMEDIS.FLC.png) | 24 | 100 | 2.400 | 0 | 64000 | Un objeto cruza una esfera brillante con arcos de energía. | Uso sin demostrar, fuera de campaña | Sin literal | Sin asociación | — | Sí | RGB y retorno |
| [TUNNEL.FLC](../../captures/tr3/TUNNEL.FLC.png) | 41 | 142 | 5.822 | 2 | 18893 | Interior del vehículo a gran velocidad y explosión tras la salida del túnel. | Victoria 6 | DS 09E2 · VGA, RAM, PCM | WIN | DRVFAST 0, EXPLODE3 28 | Sí | RGB y retorno |
| [VTEC.FLC](../../captures/tr3/VTEC.FLC.png) | 38 | 71 | 2.698 | 0 | 63821 | Montaje de las piezas y descarga del arma ensamblada. | Ensamblaje 1 | DS 0AD4 · RAM, VGA y PCM en quiet4 | Sin cambio específico | VTECDONE previo | Sí | RGB y retorno |

Duración nominal de los 1 355 cuadros en Play All, 145.031 s. No incluye esperas debidas a la frecuencia de presentación. El paso entre archivos siempre empieza con el primer cuadro. Las 27 comparaciones de retorno reconstruyen exactamente plano de índices y paleta.

## Reproducción del análisis

Desde el proyecto se puede generar la [vista general](../../captures/tr3/all.png) y todas las hojas con el lector nativo. Las imágenes se mantienen fuera del control de versiones. Usar una ruta de salida nueva.

```sh
cmake --build build/release --target tr_contacts
build/release/tr_contacts "$HOME/Desktop/RAMPAGE" "$(mktemp -d)"
```

La prueba gallery lee los 86 720 000 píxeles presentados a 320 × 200 a través de Movie en dos rutas, superficie SDL y presentador Metal. Los compara con el plano de índices y la paleta del mismo decodificador. Detecta pérdidas en la presentación, selección de cuadro y publicación de colores. Su referencia interna no es un segundo decodificador. Las comparaciones independientes se describen en [trazas](dos3.md) y [secuencias](../reverse-engineering/sequences.md).

## Seis películas de Additional Footage

- **PAN_DOWN** sitúa la plataforma en agosto de 2029 en sus propios rótulos. Termina con la estación completa. SKYNET comienza debajo de una estructura orbital. El motivo común permite proponer un montaje posible, sin demostrar el corte.
- **SKYNET** muestra la estación, el desprendimiento de un objeto, una explosión y la Tierra. La palabra aislada en DS 05C4h pertenece a otro grupo de palabras. No se encontró una llamada a ese desplazamiento en el reproductor.
- **AWAY** permite ver de cerca una salida por la compuerta. Se observa un cambio de paleta posterior al primer cuadro. Ni la forma cilíndrica ni la coincidencia temática con SKYNET y RENTRY determinan su posición exacta.
- **RENTRY** comienza sobre el planeta y termina con un destello atmosférico. Es compatible visualmente con un descenso previo a DESERT. La existencia de RENTRY.VOC en el BSA no acredita que el programa los active juntos.
- **TIMEDIS** vuelve a la misma imagen de campo estelar tras el tránsito de un objeto. La descarga es parecida a la de MORPH, pero sus fondos y puntos de vista son distintos.
- **BOMB** muestra una cuenta y una explosión en un entorno mecánico. No se encontró deriva del flujo de victoria, derrota ni alternativa de cuenta atrás que la activase.

Se contrastó la distinción de ediciones recogida por [MobyGames](https://www.mobygames.com/game/2520/the-terminator-rampage/trivia/) y [PCGamingWiki](https://www.pcgamingwiki.com/wiki/The_Terminator%3A_Rampage). Esas fichas mencionan escenas extendidas en CD. La segunda remite a la primera. Ninguna proporciona una lista de llamadas que pueda aplicarse a este ejecutable. No se ha ejecutado un segundo binario de otra edición. Los seis clips están íntegros, sin música ni efectos atribuidos por semejanza. Su orden de archivo en la galería es editorial.

## Referencias indirectas

Se revisaron las posiciones relativas al volcado documentado en TR-001. Los nombres se pasan en SI y las tablas de efectos en AX. La rutina 21E4h hace la búsqueda mediante 6D80h (INT 21h, AH 4Eh), instala la devolución de llamada de 221Ah, llama a 72BAh y retira el puntero al terminar. 72BAh prepara el registro del reproductor y pasa a 6DACh. La enumeración de llamadas cercanas a 21E4h arroja 21 sitios. El seguimiento del valor inmediato de SI en los cinco grupos da 21 cadenas diferentes. El operando BE de HAND es la dirección de la tabla de sonido 0CBEh, distinta del nombre en 0B55h. Se comprobaron también los puntos de entrada auxiliares 6DA7h y 72B5h y punteros lejanos con el segmento de código de la instantánea. No apareció otra tabla de índices que invocara estas seis películas.

En RAMPAGE.COM, el EXE empaquetado, GAME.MIF, la configuración, GLOBAL.BSA y los 32 INF decodificados no aparecieron esos nombres de FLC. El análisis de dos imágenes de memoria encontró 22 extensiones FLC y 21 nombres diferentes. LOGO2 se repite en el búfer de búsqueda del primer volcado. Se consultaron las aperturas reales de arranque, partida nueva y ambas ramas finales. La construcción dinámica de otros nombres en ramas no ejecutadas sigue siendo posible. La prueba `namewait` dejó el menú sin entradas tras aceptar el indicativo. En 134,92 segundos de vídeo gráfico, las últimas 53 muestras tomadas a un segundo de intervalo fueron idénticas y mostraron el menú principal. El registro no contiene una apertura cinematográfica posterior a LOGO2 en esa toma con introducción interrumpida. Las tomas `still` y `lobby` siguieron la introducción completa hasta la solicitud del indicativo. `idle` se quedó en esa petición, con el cursor intermitente. Ninguna abrió una de las seis películas. Este resultado acota la inactividad observada. No excluye una demostración que requiera un tiempo mayor, una configuración distinta ni otras condiciones posteriores a los créditos.
