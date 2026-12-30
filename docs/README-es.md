# The Terminator: Rampage RE

The Terminator: Rampage RE es una reimplementación nativa y no oficial del juego DOS de 1993 para Vortex Engine, en C++17 y SDL3. La campaña automática recorre las 32 plantas en Easy, Normal y Hard y termina tras restaurar partidas. Desde el menú principal se pueden ver las 27 películas originales en **EXTRAS → CINEMATICS**. Seis se conservan en Additional Footage sin adjudicarles una escena de campaña. El [informe de TR-008](TR-008.md) recoge los contrastes con DOS y los límites de la validación. Se conservan los informes de [TR-001](TR-001.md), [TR-002](TR-002.md) y [TR-003](TR-003.md).

Se necesita una instalación original del usuario, con GLOBAL.BSA, GAME.MIF y las películas FLC. El programa lee estos archivos sin modificarlos. Los archivos propietarios, los volcados de memoria y las capturas quedan fuera del repositorio. Para la iluminación original se lee también RAMPAGE.EXE como archivo de datos, sin ejecutarlo. La edición verificada ocupa 69 044 bytes. Si falta, se avisa y se mantienen los colores sin traducción. Se rechazan ejecutables de firma distinta. Este proyecto es independiente de Bethesda Softworks y de los titulares de The Terminator.

## Instalar la beta

[Descargar la versión 0.1.0-beta.1](https://github.com/xXNukem/Terminator-Rampage-RE/releases/tag/v0.1.0-beta.1) · [Apoyar a xXNukem en Ko-fi](https://ko-fi.com/xxnukem)

Extrae el ZIP completo. En macOS 13 o posterior, abre `TerminatorRampageRE.app`. La aplicación universal incluye Apple Silicon e Intel, tiene firma ad hoc y carece de notarización. En Windows x64, abre `TerminatorRampageRE.exe` y mantén `SDL3.dll` junto al ejecutable. Si los datos están en la carpeta RAMPAGE del escritorio, el port los detecta al arrancar. Si no encuentra la carpeta, te pedirá que la elijas. Para cambiarla utiliza `--browse`.

## Compilar en macOS

Se presupone SDL3 con configuración CMake y Git. CMake descarga la revisión fijada de Vortex y aplica el parche de compatibilidad en el directorio de compilación. Para la presentación de referencia se puede añadir `--original`. Desde el directorio del proyecto, ejecutar lo siguiente.

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 8
build/release/TerminatorRampageRE.app/Contents/MacOS/TerminatorRampageRE --data-dir "$HOME/Desktop/RAMPAGE"
```

También se puede abrir TerminatorRampageRE.app en Finder. El juego busca la carpeta RAMPAGE del escritorio por defecto. Con `--browse` se elige otra. Una tecla o un clic omite la presentación actual. Los créditos de xXNukem y Vortex preceden al arranque DOS. Con `--skip-intro` se entra en el menú. Pulsar O o elegir SETUP → OPTIONS para configurar el port. Aceptar o editar el indicativo cuando aparezca. Elegir la dificultad con izquierda o derecha en el menú, pulsar Intro y, tras la misión, avanzar con W hacia la puerta y usar E. El mapa se abre con Tab y las piezas del V-TEC con V. Esc permite guardar. Hay ocho ranuras nativas.

En **OPTIONS → GAMEPLAY → MOVEMENT**, AUTO iguala la velocidad de todas las direcciones durante el juego normal. Con `--original` usa las velocidades de DOS. También se puede elegir DOS o UNIFORM independientemente de la resolución. Véanse las [mediciones de movimiento y la prueba de puertas](fidelity/movement.md).

Las ranuras TRSV1, TRSV2 y TRSV3 anteriores se pueden cargar. Para reanudar una partida nueva con su semilla de sesión y todos sus estados se requiere TR-005 o posterior. La escritura usa TRSV4 cuando los datos exceden TRSV3. Véanse [compatibilidad](compatibility.md) e [incidencias abiertas](known-issues.md).

## Documentación

- [TR-UI-001 · Opciones y presentaciones](TR-UI-001.md), [teclado y ratón](controls.md) y [recursos de compilación](build.md)
- [TR-008 y evaluación de beta](TR-008.md), [rendimiento](fidelity/performance8.csv) y [comparaciones con DOS](fidelity/visual8.csv)
- [TR-007](TR-007.md), [contrato regional](integration/regional7.md), [ecosistema](testing/ecosystem7.md) y [rendimiento](testing/performance7.md)
- [TR-006](TR-006.md), [materiales e iluminación](integration/indexed6.md), [coordenadas](fidelity/uv6.md) y [rendimiento](testing/performance6.md)
- [TR-005](TR-005.md), [matriz](fidelity/matrix.md), [generador y guardados](fidelity/random5.md), [IA](fidelity/ai5.md), [impactos](fidelity/hits5.md), [mundo](fidelity/world5.md) e [interfaz](fidelity/hud5.md)

- [TR-004](TR-004.md), [mundo](fidelity/world4.md), [armas y películas](fidelity/timing4.md), [impactos](fidelity/hits4.md), [IA y dificultad](fidelity/ai4.md) y [sonido](fidelity/audio4.md)

- [Inventario de películas](fidelity/films3.md), [audio y eventos](fidelity/audio.md) y [contraste de los finales en DOS](fidelity/dos3.md)

- [Compilación y diagnósticos](build.md) y [controles](controls.md)
- [Arquitectura](architecture.md) y [contrato Vortex](integration/vortex.md)
- [Archivo de datos y películas](reverse-engineering/archive.md), [gráficos](reverse-engineering/art.md), [mapas](reverse-engineering/levels.md) y [sonido](reverse-engineering/audio.md)
- [Manual](reverse-engineering/manual.md), [simulación](reverse-engineering/gameplay.md), [interfaz](reverse-engineering/hud.md), [secuencias](reverse-engineering/sequences.md) y [guardado](reverse-engineering/saves.md)
- [Validación](testing/validation.md), [recorrido completo](testing/campaign.md), [compatibilidad](compatibility.md) e [incidencias](known-issues.md)

Se ha utilizado inteligencia artificial como herramienta de apoyo en la ingeniería inversa, el desarrollo, la preparación de pruebas y la documentación. Las fuentes y las limitaciones de las conclusiones figuran en las notas técnicas.
