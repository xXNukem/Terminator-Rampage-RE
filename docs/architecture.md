# Arquitectura nativa

TerminatorRampageRE consume las interfaces instalables de Vortex y SDL3. La biblioteca local rampage reúne la adaptación de la distribución y las reglas de este juego. El ejecutable es propietario de la sesión. Los diagnósticos visuales y el recorrido automatizado se construyen como clientes de esa misma biblioteca. Véase la [revisión de integración](integration/vortex.md).

| Límite | Archivos de src | Responsabilidad |
|---|---|---|
| Proceso | main, options | Argumentos, datos, configuración por usuario, errores y vida de SDL |
| Instalación | data, codec, levels, art | BSA, descompresión compartida, MIF e INF, imágenes y fuente |
| Reglas | game, combat, simulation/enemies, simulation/inventory, simulation/geometry | Estado de campaña, actores, uso, puertas, armas y decisiones por paso |
| Persistencia | save, storage | Representación TRSV, validación y sustitución del archivo |
| Escena | scene, scene_materials, door_pages, wall_sampling, simulation/lighting, simulation/shade_table | Publicar caras, regiones, tablas de índices, variantes y poses a Vortex |
| Interfaz | app, hud, benchmark | Eventos, pantallas, confirmaciones, indicadores, inventario y mapa |
| Secuencias | movie, flc | Orden de escenas, temporización, deltas y señales por cuadro |
| Audio | audio | Interpretación de VOC, XMIDI y bancos, cambios de música y efectos |

## Propiedad y tiempo

Data y los niveles tienen vida superior a la sesión. La escena toma referencias a recursos estables. El estado mutable guarda cada planta con sus actores, puertas, munición caída y mapa. El retorno por ascensor reconstruye MAP1, conserva bajas y tarjetas y mantiene la exploración. Una restauración directa conserva la situación instantánea. La lista de proyectiles solo permite continuar disparos de antiguas partidas TRSV1. Se reconstruyen las caras al entrar, al cargar y al cambiar la apertura de puertas. Las vistas preparadas se reutilizan cuando la cámara solo gira y no cambia la geometría. Texturas, catálogos y bancos de sprites se mantienen entre cuadros. La caché de arte decodificado se conserva durante la sesión. Los cambios de nivel reconstruyen los enlaces de materiales y el índice espacial. El sonido prepara efectos y partituras antes de usarlos. La salida se destruye antes de sus datos de síntesis.

SDLInput entrega acciones continuas y pulsaciones. FixedFrameClock consume seis subpasos por cada dos pulsos de BIOS, 54,619537 subpasos por segundo. El reloj de presentación es independiente. La entrada relativa se consume una sola vez cuando hay varios pasos pendientes. El juego conserva la pose anterior e interpola la cámara por el arco corto. Los cuadros largos se limitan a 200 ms de tiempo acumulable. Pausa, mapa e inventario detienen la simulación. El reloj musical y las películas tienen temporización propia. El orden de llamadas y el estado del generador de números determinan el combate. Los efectos de interfaz y la posición musical no forman parte del estado guardado.

## Escena y presentación

La vista usa proyección de referencia 4:3. Ensanchar añade campo horizontal. El HUD, los menús y las películas se componen en una región centrada con coordenadas 320 × 200 y aspecto de pantalla 4:3. Un fotograma del mundo usa el tamaño de destino salvo el modo VGA solicitado. El renderizado en CPU y GPU comparte materiales, geometría, planos y sprites. El presentador de SDL puede estar acelerado mientras la escena la genera la CPU. El registro se basa en el resultado de la entrega de la escena. La proyección usa 90° de referencia por defecto, con el pivote cuantizado por el producto de seno de DOS y una cota local de apoyo. Los volúmenes se publican mediante superficies de Vortex. Véase [geometría](fidelity/geometry.md).

## Sesión y presentación en TR-003

La sesión separa EXTRAS y la lista de películas del juego activo. `cinema/gallery` organiza selección, miniaturas y listas. Cada miniatura se obtiene con el decodificador FLC y se conserva en caché. Los clips, el montaje y la campaña comparten `Movie`, las mismas señales de audio y la presentación VGA. El reproductor recibe el tiempo transcurrido. La pausa detiene tanto el avance como el audio. La galería descarta sus propios eventos, conserva la selección y no serializa el mundo. `ui/entry.h` mantiene borradores de texto independientes de los archivos.

La selección de blancos consulta la pose del sprite y una máscara derivada de la transparencia original con resolución lógica independiente de la salida. El actor conserva la orden de movimiento. La política de luz traduce las fuentes del mapa a un campo de Vortex compartido por los dos renderizadores. Véanse [combate](fidelity/combat3.md) y [representación](fidelity/world3.md).

## TR-005 · Orden de simulación y datos de presentación

La captura del reloj local pertenece a la aplicación. La transformación al contador BIOS y el descarte de menú se aplican al iniciar la sesión. Las pruebas y el acceso por planta mantienen un origen repetible. El generador, el estado de percepción, la selección por máscara CFA y los efectos activos pertenecen a la simulación. El guardado explicita esos datos. La lógica de juego no consulta un búfer de imagen ni el ritmo de presentación.

La escena consume el mismo campo de luz de Vortex en CPU y Metal. No hay un rasterizador ni una mezcla de audio suplementarios. Los comparadores de [imagen](fidelity/world5.md) e [interfaz](fidelity/hud5.md) se compilan bajo demanda y nunca intervienen al jugar. La limitación actual de traducción de color por índice y de proyección de planos se documenta en P1-02.

## TR-006 · Traducciones de paleta

El [adaptador de escena](integration/indexed6.md) proporciona las filas originales y selectores a IndexedLighting. La geometría regional conserva las alturas, puertas y máscaras. Las texturas se expanden con las traducciones resueltas por Vortex. Las superficies permanecen residentes por planta y las variantes de actor se crean cuando aparecen. Ambas rutas de presentación reciben las mismas decisiones. El estado de juego y el guardado siguen independientes del dispositivo.

## TR-007 · Muestreo regional

El [perfil optativo](integration/regional7.md) amplía la preparación de la escena regional en Vortex. La aplicación entrega bases de dirección, cuantización, selecciones de material, máscaras y ejes de animación. Vortex proyecta, recorta, recorre los intervalos y resuelve las superficies con la profundidad y los recursos de la escena. El perfil se activa para la referencia de 320 × 200 a 90°. El modo moderno conserva sus muestras horizontales independientes y el FOV configurado. No se modifican la iluminación dinámica ni los contratos de guardado. La prueba [del SDK externo](../tools/tr007/consumer/main.cpp) y los [consumidores sin perfil](testing/ecosystem7.md) documentan la compatibilidad.


## TR-008 · Propiedad y compatibilidad

- Vortex calcula intersecciones, recorrido de regiones y proyección de tapas. El tamaño de las celdas depende de la escala geométrica. Un rectángulo validado aporta un intervalo cerrado. Se conserva el orden de prioridad y el tratamiento general de contornos. El perfil de pared sin períodos de tapa mantiene la ruta anterior.
- Rampage selecciona los ejes, las unidades, la fase y los índices de cada recurso. `DoorPages` usa el blit indexado público. Comparte las siete páginas adicionales por material y movimiento, mantiene direcciones estables y descarta esas páginas al pasar al modo continuo. La colisión pertenece a la simulación.
- `Scene::View` invalida la identidad del mapa antes de sustituir materiales y comprueba la capacidad de los identificadores. Reinicia la textura e invalida residentes antes de cambiar las fuentes prestadas. Un fallo obliga a reconstruir en el intento siguiente.
- `BenchmarkTarget` posee la textura opcional y restablece el destino antes de destruirla. `BenchmarkStats` centraliza los tiempos. La sesión sigue reuniendo navegación, entrada y dibujo. Audio y HUD siguen siendo unidades grandes. Su separación adicional queda como mantenimiento.
- Las pruebas de `cpu_scene`, `plane_regions` y `wall_sampling` cubren las rutas genéricas. El cliente externo, la compilación contra SDK y los consumidores se validan con el mismo manifiesto. La revisión propia considera conformes los cambios de responsabilidad revisados. La evidencia es insuficiente para certificar plataformas no ejecutadas o compatibilidad binaria con un SDK de otra huella.
