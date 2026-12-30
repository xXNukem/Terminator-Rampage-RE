# TR-008 · Estado de fidelidad

P1-02 permanece **PARTIALLY RESOLVED**. Se conserva el conjunto histórico completo. Las [284 comparaciones](visual8.csv) se desglosan en el [informe](../TR-008.md).

| Frente | Resultado verificado | Pendiente |
|---|---|---|
| Tapas y paredes | Proyección y UV discretas. 15-2 baja de 536 a 60 píxeles distintos | Resolver las uniones restantes y el aumento local de error en 11-2 |
| Puertas | 24 páginas DOS, tres movimientos y ocho fases. La hoja partida conserva una proyección | Contrastar una apertura VGA completa y su instante de cambio |
| Efectos | Receptor 11-2, anclas controladas, radios 300, 500 y 1000, activación y caducidad | Seguir un disparo DOS hasta el índice visible durante varios cuadros |
| Plantas 26 y 32 | Error inferior cero tras giro sincronizado en ambas. Protección automática | Mantener separadas las tomas antiguas con vectores desfasados |

## TR-007 · Estado de fidelidad

| ID | Estado TR-006 | Corrección | Evidencia | Estado TR-007 |
|---|---|---|---|---|
| P1-02 | PARTIALLY RESOLVED | Proyección y fase discretas, variantes por tramo, trama, máscaras y orden de decorados | [Informe](../TR-007.md). 59 724 planos, 69 517 muestras de pared y 5447 del ventilador. MAE 0,74421 en 152 cámaras. Persisten discrepancias de cobertura y falta contrastar los efectos móviles | PARTIALLY RESOLVED |

Queda una P1. Se mantienen los [criterios](../known-issues.md) y las clasificaciones de P1-08, P1-10 y P2-01. Detalles de [muros](walls7.md), [sprites](sprites7.md) y [comprobación de regresiones](../testing/ecosystem7.md).

## TR-006 · Estado de fidelidad

| ID | Estado TR-005 | Corrección | Evidencia | Estado TR-006 |
|---|---|---|---|---|
| P1-02 | PARTIALLY RESOLVED | Tablas nativas, selectores de Bethesda y materiales residentes de Vortex | [128 cámaras y 24 de reserva](../TR-006.md). Mejoran las siete zonas que habían empeorado. Persisten [fase, recorte y alternancia](uv6.md) | PARTIALLY RESOLVED |

Queda una P1. [Criterios originales](../known-issues.md) sin cambios. No se reabren P1-08, P1-10 ni P2-01. En la tabla histórica de TR-005 la etiqueta «planos» abarcaba 59 724 muestras de planos y 8 987 de paredes.

## TR-005 · Estado de las cuatro incidencias restantes

| ID | Estado TR-004 | Corrección | Evidencia | Estado TR-005 |
|---|---|---|---|---|
| P1-02 | OPEN | Fila final de luz, ancla y duración de impactos y bajas | [128 parejas y 68 711 muestras de planos](world5.md). Persisten diferencias de coordenadas y color | PARTIALLY RESOLVED |
| P1-08 | OPEN | [Cola BIOS](random5.md), percepción, puertas y ciclo de movimiento y reacción | [650 ciclos previos, 26 189 registros libres y 31 155 preparados hasta el fin](ai5.md) | RESOLVED AND VERIFIED |
| P1-10 | OPEN | Orden aleatorio, percepción, paso 8.8 de CFA y contacto de distancia cero | [470 + 658 + 470 identidades en cada modalidad con inicio equivalente](hits5.md) | RESOLVED AND VERIFIED |
| P2-01 | OPEN | Capas, avisos, arma, estadísticas, V-TEC, radar, opciones y archivos | [137 comparaciones, 36 radares y entradas del mapa ampliado](hud5.md) | RESOLVED AND VERIFIED |

Una P1 pendiente. Se preservan las prioridades y [condiciones de cierre](../known-issues.md) de la entrega anterior. Véase [TR-005](../TR-005.md).

## TR-004 · Estado de las nueve incidencias de TR-003

La [tabla de entrega](../TR-004.md) incluye causa, contraste, corrección y validación. Los [requisitos pendientes](../known-issues.md) se mantienen por identificador. Se conservan las matrices históricas debajo.

| Identificador | Alcance | Resultado |
|---|---|---|
| P1-02 | [Geometría e iluminación](world4.md) | ABIERTA |
| P1-08 | [IA](ai4.md) | ABIERTA |
| P1-10 | [Adquisición y daño](hits4.md) | ABIERTA |
| P1-11 | [Cadencia de las ocho armas](timing4.md) | RESOLVED AND VERIFIED |
| P1-16 | [VOC y prioridades de SBDIG mono](audio4.md) | RESOLVED AND VERIFIED |
| P1-17 | [Sincronización SBFM y retorno a galería](audio4.md) | RESOLVED AND VERIFIED |
| P1-18 | [Atribución y cortes de películas](timing4.md) | RESOLVED AND VERIFIED |
| P2-01 | [Interfaz, radar y mapa](world4.md) | ABIERTA |
| P2-05 | [Acción D del manual](timing4.md) | ORIGINAL DOS BEHAVIOUR CONFIRMED |

Se pasa de siete P1 y dos P2 a tres P1 y una P2. Sin P0 ni P3. La ampliación de [P1-07](world4.md) y [P1-15](ai4.md) no aumenta el denominador.

## TR-003 · Seguimiento de las trece incidencias heredadas

Cada fila conserva el identificador, la prioridad y el alcance de la matriz original, incluida más abajo. «Parcial» cuenta como abierta. Los cierres se refieren a esta distribución y a la diferencia concreta medida. El [informe de TR-003](../TR-003.md) recoge además incidencias nuevas.

| ID | Subsistema y punto de partida | Evidencia y causa | Corrección y prueba | Estado y límites |
|---|---|---|---|---|
| P1-02 | Mundo. Iluminación fija y caras A0 invertidas | [Emisores, tablas y capturas](world3.md). U invertida en huecos asimétricos | 626 emisores, 210 caras, campo de luz común, niveles y comparación de 44 pares de imágenes | Parcial. Patrones de techo y pavimento, oclusión y conversión RGB |
| P1-07 | Desembarco de ascensor. Búsqueda de otra casilla | [1042Fh y llegada 1→2](world3.md). Se mantiene el pivote y cambia el rumbo | Se elimina el reposicionamiento. Se comprueba cada dirección en 36 enlaces y la pantalla de puntuación en sesión | Resuelta para el desembarco. El desplazamiento del ojo conserva hasta una unidad de diferencia en la muestra |
| P1-08 | IA. Faltaba seleccionar destinos | [35FEh, 36D5h](combat3.md) y [siete encuentros](encounters3.md) | Ventana 8 × 8, destino persistente, desvío, giro y producto entero. Seeker reproduce 21 avances | Parcial. Evasión del Skimmer, ritmo, obstáculos y tiradas |
| P1-10 | Impactos. Blanco aproximado | [Rectángulo y composición](combat3.md). El fondo puede atravesar una columna transparente | CFA, pivote y solapamiento, movimiento de cámara y pared. 450/470 muestras en cinco barridos | Parcial. Veinte discrepancias y composición de varios objetos |
| P1-11 | Ciclos de arma. Cambio sin bajada | [Traza de F2 y F4](combat3.md). UP inverso y solicitud en 1004h | Bajada previa, cambio diferido, bloqueo si hay animación. Pruebas de las ocho armas | Parcial. Falta cronometrar cada cadencia absoluta |
| P1-15 | Dificultad. Faltaba comprobar las tres selecciones en DOS | [Tres copias y nueve parejas de desplazamientos](combat3.md). El bit 2 nunca actúa solo en esos menús | Se conserva el selector sin escalar las cantidades. Dos recogidas y un disparo por modo, tres campañas y carga | Resuelta para las operaciones localizadas. No se afirma identidad de toda ruta DOS |
| P1-16 | VOC. Nueve sin vínculo, pausa y mezcla | [Inventario](audio.md), referencias INF, duplicados y [correlación PCM](dos3.md) | Pausa sin consumir voz, diagnóstico de los 77, finales y VTEC capturados | Parcial. Nueve sin disparador demostrado, prioridades y volumen |
| P1-17 | Música. Desfase en INTRO | [Cuatro capturas DRO](dos3.md). Cursor de voces tras LOGO y retardo variable | Herencia del cursor FM. 1 645 ataques de INTRO por toma y control de las 28 pistas | Parcial. Hasta 167,7 ms en la pasada larga, sin ajuste global de tempo |
| P1-18 | Cinemáticas. Faltaba validar finales DOS y dar acceso a seis | [Aperturas y 27 hojas](films3.md), [montaje y PCM](dos3.md) | Reproductor compartido, temporización de cortes y galería. 1 355 cuadros y 27 retornos. Muerte y victoria DOS | Parcial en atribución. Preservación accesible 27/27. Seis sin uso probado en esta edición |
| P2-01 | HUD y automapa. Indicadores, DAC y transición | [Radar y HUD](../reverse-engineering/hud.md), SCORE y BITENG | Corrección de paleta, radar y página entre plantas. Cuatro muestras de radar y 3 197/3 200 puntos de fondo tras el ascensor | Parcial. Mapa grande y presentación moderna adaptados |
| P2-04 | Cámara. Salto instantáneo al bajar | [106F8h y sonda en planta 4](world3.md) | Velocidad inicial 4 y duplicación por paridad. Se prueban las dos fases, la subida y la persistencia | Resuelta para la caída medida |
| P2-05 | Inventario. D descrita en manual | [Lectura de controles y sonda con Uzi](combat3.md). D consumida sin cambiar 0F92h | Se conserva D para movimiento lateral. Prueba de sesión tras guardar y cargar | Parcial. Sin confirmación de una acción de soltar en otras pantallas |
| P3-02 | Perfil. Nombre y descripción fijos | [Límites en 4CF8h y 4D23h](../reverse-engineering/saves.md) | F2, borrador, cancelación, validación y persistencia TRSV3. Prueba de teclado con KYLE y FIRST MISSION | Resuelta en las ranuras nativas |

En las trece filas hay dos P1 resueltas y siete parciales, una P2 resuelta y dos parciales y una P3 resuelta. No se abrió ninguna P0. El recuento excluye las filas ya cerradas en TR-002.

## TR-002 · Matriz histórica de fidelidad

Cada fila cuenta una incidencia. Parcial significa abierta. Las direcciones remiten al volcado de la ejecución DOS de TR-001. Los cambios se verifican con los datos de esta instalación.

| ID | Subsistema | Problema | DOS | TR-001 | Evidencia | Cambio | Prueba | Estado |
|---|---|---|---|---|---|---|---|---|
| P1-01 | Mundo | Volúmenes | Cotas BOX | Plano | MAP1 y FLOR | Cotas independientes en 6250 cajas, techos y pasos inferiores | levels y 60 vistas de cajas | Resuelta |
| P1-02 | Mundo | Materiales y transparencias | Variantes | Simplificación | INF | Máscaras y caras revisadas. Faltan luz, A0 y caras altas exhaustivas | levels y contraste parcial DOS | Parcial |
| P1-03 | Cámara | Proyección | 160 focal y ojo 60 | 78° | 115B y BAC4 | FOV 90°, pivote 15/128, ojo y escala vertical | SHOT24, cinco regiones | Resuelta |
| P1-04 | Control | Diagonales y lateral | 50/20 y 75/40 | Normalizado | 18FF | Ejes separados, relación 50/20 y 75/40. Tiempo absoluto aproximado | Dos trazas BIOS y fidelity | Resuelta |
| P1-05 | Colisión | Escalones | Altura de paso | Plano | 10138 | Acceso con altura máxima 48, gálibo de 60 y contactos diagonales | levels y campaign | Resuelta |
| P1-06 | Puertas | Retención | Vecindad de dos celdas | 240 ticks | DA50 | Retención por celdas, paso inicial, siete fases, cuatro tipos | Traza B, 1978 instancias, fidelity | Resuelta |
| P1-07 | Ascensor | Desembarco | Giro de media vuelta | Primera celda libre | 10489 | Media vuelta y posición si libre. Faltan todas las entradas DOS | 33 transiciones por campaña | Parcial |
| P1-08 | IA | Detección, movimiento y ráfagas | Por familia | Umbral global | 28B5 y 3BF8 | Distancia DOS, alerta, ráfagas y recarga. Pendiente elección de destinos | fidelity y tres campañas | Parcial |
| P1-09 | Enemigos | Resistencia y caída | Umbrales con signo | Mueren a cero | 26FA y 38BF | Defensa plana, umbral negativo, reactivación y transformación | Siete familias en fidelity y campaña | Resuelta |
| P1-10 | Armas | Impactos | Objetivo centrado | Dispersión y proyectil | 4FED | Impacto único, umbral H. Falta paridad de la máscara central | game y fidelity | Parcial |
| P1-11 | Armas | Ciclos | CFA y recarga | Periodos estimados | 3CA6 | CFA, tiros extra, subida y recarga. Falta bajada y medida absoluta | Traza A y ocho pruebas de gatillo | Parcial |
| P1-12 | V-TEC | Coste y daño | Potencia en unidades | Calor porcentual | 501D y 529C | Coste igual a potencia, energía 1000 y recarga de 11 | fidelity y victoria a 200 W | Resuelta |
| P1-13 | Jugador | Absorción | Diez zonas | Un porcentaje | 4D79 | Protección local y traslado del exceso a salud | Diez zonas, contacto 30 y 31 | Resuelta |
| P1-14 | Objetos | Cantidades y recogida | Por celda y tipo | Radio, fijos | 1BCB | Celda, intervalos, repetidos, botín, piezas y reparaciones | Censo, fidelity y campaña | Resuelta |
| P1-15 | Dificultad | Modificador | Bits 1,0,3 | Escala lineal | 596F | Retirado escalado artificial. Faltan partidas DOS por dificultad | Tres victorias con trazas iguales | Parcial |
| P1-16 | VOC | Eventos y mezcla | Tabla de índices | Parcial | INF | 68 conectados, una voz, control de reinicio. Nueve sin evento confirmado | 77 VOC y PCM de arranque | Parcial |
| P1-17 | Música | Síntesis y cambios | AIL | FM parcial | XFM | Voces, bancos y cambios por compás. Queda diferencia temporal y de nivel | 25423 notas en 28 capturas de controlador | Parcial |
| P1-18 | FLC | Uso y tiempos | Secuencias DOS | 21 integradas | EXE | Fundidos, interrupción y temporización. Falta comparar finales en DOS | 1355 cuadros, 27 anillos, 404 muestras de arranque | Parcial |
| P2-01 | Interfaz | HUD y automapa | VGA | Parcial | Capturas | Precisión por arma, color al recibir daño y modos individuales. Mapa ampliado adaptado | hud y session | Parcial |
| P2-02 | Opciones | Configuración | Ampliación moderna | Parcial | Código | Persistencia atómica, teclas reservadas, aplicación y HiDPI opcional | settings, preferences, Cocoa, Metal a densidad 2 | Resuelta |
| P2-03 | Persistencia | Nuevos campos | Sin equivalente | TRSV1 | Código | TRSV2 y migración sin convertir el archivo de origen | save, TRSV1 real, tres recargas por dificultad | Resuelta |
| P3-01 | Arma | Oscilación | Fase de marcha | Reloj global | 3E12 | Fase retenida durante parada, avance ligado al desplazamiento | fidelity y hud | Resuelta |
| P2-04 | Cámara | Caída al bajar | Aceleración | Plano | 10728h | Apoyo inmediato en la nueva cota | levels | Parcial |
| P2-05 | Inventario | Soltar objetos | Acción descrita | Ausente | Manual | Se conserva pendiente la acción manual. El botín de enemigos sí funciona | Solo recogida | Abierta |
| P3-02 | Perfil | Nombre y descripción | Edición DOS | PLAYER y ranuras | 4CF8h, 4D23h | Pendiente | session solo comprueba la ranura | Abierta |

## Recuento de cierre

| Prioridad | Abiertas incluidas las parciales | Resueltas |
|---|---:|---:|
| P0 | 0 | 0 |
| P1 | 9 | 9 |
| P2 | 3 | 2 |
| P3 | 1 | 1 |

La resolución se limita al defecto descrito en la fila. No se hallaron problemas de corrupción o de progreso que persistan en la ruta probada. Un fallo del conductor, una hipótesis pendiente y una regresión del juego se tratan por separado. La búsqueda inicial cubrió marcadores TODO, FIXME, HACK y placeholder, comentarios de aproximación, alternativas automáticas, constantes numéricas, ramas sin cobertura y las limitaciones publicadas en TR-001. La mayor parte de los hallazgos procedía de comparar reglas concretas y rutas de recursos con DOS. Los retornos a CPU ante ausencia de GPU son una característica soportada.

Véanse [geometría](geometry.md), [colocaciones](placements.md), [armas, movimiento y actores](../reverse-engineering/gameplay.md), [audio y cine](audio.md) y [recorrido](../testing/campaign.md).
