# Incidencias de la beta 0.1.0-beta.1

- En las [puertas abatibles](fidelity/movement.md) se ha corregido la pérdida de la textura contra el muro. La comparación con VGA de la animación completa sigue pendiente. En alta resolución hay pequeñas diferencias de muestreo entre CPU y Metal en el fondo.
- La prueba de cadencia en un panel ultraancho de más de 60 Hz sigue pendiente. La validación de Windows en el servidor de compilación no mide el rendimiento de una partida en una GPU de usuario.
- La aplicación macOS tiene firma ad hoc y carece de notarización. La versión Windows se distribuye sin firma. Consulta [compatibilidad](compatibility.md) y [compilación](build.md).

## Resultados históricos de TR-008

**P1-02 sigue abierta.** En 15-2 quedan 60 píxeles distintos en la máscara de mundo. En 11-2 cambian ocho píxeles respecto a TR-007 y aumenta ligeramente el error absoluto. Faltan una secuencia VGA de apertura con fase observada y una captura DOS continua de emisión, receptor y color de un efecto móvil. Las referencias históricas de 26 y 32 se mantienen en el total. La región inferior coincide en los giros sincronizados. Véanse la [matriz](fidelity/matrix.md) y el [informe](TR-008.md).

## Incidencias después de TR-007

Queda **P1-02 · PARTIALLY RESOLVED**. Ninguna P0, P2 o P3. Se mantiene la condición de TR-005.

| ID | Hallazgo reproducible | Evidencia necesaria para cerrar |
|---|---|---|
| P1-02 | [TR-007](TR-007.md) reproduce las sondas de plano, pared, reja y ventilador. CPU y Metal coinciden. En 15-2 persisten residuos en frente y tapas. La fase de puertas móviles y la recepción de luz de efectos siguen sin contraste completo. | Registrar y reproducir texel, fila y color en planos, muros y sprites a ambos lados de una reja. Completar el contraste de ancla, radio y fase de los efectos visibles. Repetir CPU y Metal con el mismo estado. |

Para cerrar falta localizar el primer desacuerdo de superficie y fase en las zonas residuales con los extremos DOS actualizados. Se requiere una traza simultánea del emisor móvil, el receptor visible y la transformación de índice. Los giros de control separan un defecto de captura histórico de las diferencias de la aplicación.

## Incidencias después de TR-006

Una P1 parcialmente resuelta. Ninguna P0, P2 o P3. Se conserva el criterio de TR-005.

| ID | Hallazgo reproducible | Evidencia necesaria para cerrar |
|---|---|---|
| P1-02 | [Las tablas y variantes](integration/indexed6.md) sustituyen las ganancias. [La escena](fidelity/uv6.md) difiere en recorte, dirección de texel y selección por píxel. Hay bordes de plano distintos entre CPU y Metal. | Registrar y reproducir texel, fila y color en planos, muros y sprites a ambos lados de una reja. Completar el contraste de ancla, radio y fase de los efectos visibles. Repetir CPU y Metal con el mismo estado. |

El [informe](TR-006.md) separa las coincidencias de las sondas DOS de las de la aplicación y documenta el límite de las interfaces. Las tablas siguientes registran las circunstancias de las entregas anteriores.

## Incidencias después de TR-005

Queda **una incidencia P1 parcialmente resuelta**. No quedan P0, P2 ni P3. La [matriz](fidelity/matrix.md) y el [informe](TR-005.md) conservan la evidencia y los criterios usados.

| ID | Hallazgo reproducible | Evidencia necesaria para cerrar |
|---|---|---|
| P1-02 | [Mundo](fidelity/world5.md). Los planos divergen en U,V. La fila final se limita a 12 y todavía se aproxima mediante una ganancia RGB. En 11-2 empeora el error de la región media. Se conservan diferencias de borde en 43 cámaras nuevas entre renderizadores. | Registrar y reproducir texel, fila y color en planos, muros y sprites a ambos lados de una reja. Completar el contraste de ancla, radio y fase de los efectos visibles. Repetir CPU y Metal con el mismo estado. |

Se cierran [P1-08](fidelity/ai5.md), [P1-10](fidelity/hits5.md) y [P2-01](fidelity/hud5.md) en la distribución probada. El reloj histórico de algunas capturas se reconstruyó usando campos independientes de la selección. Los controles con otra semilla siguen dando resultados distintos. La [continuación nativa](fidelity/random5.md) puede requerir TRSV4. Se conserva la lectura de TRSV1 a TRSV3. Los contrastes de rendimiento de la planta 17 quedan en [las mediciones](testing/performance5.md).

El registro siguiente conserva las condiciones de aceptación anteriores y su contexto original.

## Incidencias después de TR-004

Quedan **cuatro abiertas** de las nueve heredadas. No se detectaron bloqueos de campaña ni daños de guardado en las rutas recorridas. El [informe](TR-004.md) y la [matriz](fidelity/matrix.md) distinguen los cierres de las mejoras parciales.

| ID | Hallazgo reproducible | Qué permitiría el cierre |
|---|---|---|
| P1-02 | [Mundo](fidelity/world4.md). Las 626 luces y las listas fijas cercanas coinciden. El error RGB frente a DOS persiste en los planos y materiales. La fase de varias luces de impacto sigue incompleta. | Registrar texel, fila de sombreado y color final de suelo, techo, muros y sprites a ambas caras de una reja, además de posición, radio y duración de cada impacto. Reproducirlos por las interfaces de Vortex y repetir las parejas CPU y Metal. |
| P1-08 | [IA](fidelity/ai4.md). Coinciden los siete encuentros, aislados y poblados. Esos recorridos no aíslan audición, puertas parciales, desniveles, pérdida y recuperación del contacto o recuperación bajo fuego para cada familia. | Pares con cola y orden de actores registrados en cada transición, control de visibilidad y ruido por separado, daño, cronómetros y movimiento durante el obstáculo y después. |
| P1-10 | [Selección](fidelity/hits4.md). 470/470 con pose y fase fijadas, 462/470 con IA libre. De otras 658 quedan 8 discrepancias con pose fijada y 14 libres. | Registrar simultáneamente la cola, todos los actores, los propietarios y los índices de color de la columna durante oclusiones, distintas aperturas de puerta, heridas, muerte y granadas. Las cinco tomas históricas carecen de la semilla. |
| P2-01 | [Interfaz](fidelity/world4.md). Las 36 vistas de radar coinciden y vuelve la entrada de indicativo. El mapa ampliado, la configuración y las ranuras son adaptaciones. | Capturas y entradas sincronizadas del mapa, zoom, límites de desplazamiento, opciones y textos de ranura. Distinguir las funciones de plataforma de los estados que sí existen en DOS. |

### Cierres en TR-004

Se verificaron P1-11, P1-16, P1-17 y P1-18 en esta edición y configuración de referencia. P2-05 corresponde al comportamiento DOS. Véanse [cadencia, D y películas](fidelity/timing4.md) y [controladores digitales y FM](fidelity/audio4.md). No se atribuye a otras ediciones la ausencia de eventos de esta distribución.

### Otros límites observados en TR-004

- El reloj musical se calibró en DOSBox-X con SBFM a 30 000 ciclos. Quedan fuera la latencia acústica, otras placas y la respuesta a toda velocidad de CPU.
- Las tres campañas completas son nativas. La igualdad en DOS está probada en los nueve cálculos directos encontrados y las ventanas muestreadas. El recorrido dirigido conoce los mapas.
- Una partida nueva requiere TR-004 para continuar exactamente su cola aleatoria. Se mantiene la lectura de TRSV1, TRSV2 y TRSV3 históricos. TRSV1 no contiene todos los valores de puntería y protección. No se importan guardados DOS. El cursor musical de la sesión, los avisos transitorios y ajustes temporales del radar no forman parte del guardado.
- [Rendimiento](testing/performance4.md). Hay una bajada reproducible en dos series sin límite en Metal, planta 17. El resultado depende del intervalo y se reduce al igualar los pasos de simulación. No se certifican otros equipos o sistemas operativos.
