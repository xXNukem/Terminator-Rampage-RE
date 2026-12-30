# TR-001 · Estado de la sesión

Se completó una primera implementación nativa de la campaña. El [informe de entrega](docs/TR-001.md) contiene el estado de cada criterio, los datos de rendimiento y la lista de pendientes. Las referencias técnicas, pruebas y límites se enlazan desde [README](README.md).

- Ecosistema revisado. Se utilizó VortexEngine 8187cc4 por su interfaz pública y se mantuvo el estado previo de los repositorios hermanos. Repositorio Git local nuevo en main, sin commits, área de preparación vacía y sin remoto.
- Datos comprobados. 1119 entradas, 33 bloques de los cuales 32 son jugables, 27 FLC. El manifiesto de 60 originales se conserva localmente en research/original.sha256. Copia DOS de investigación y referencias privadas en research. Los datos no están en Git.
- Compilaciones de aplicación en build/release y build/debug. Sanitizadores CPU en build/san. Se completaron 13/13 pruebas en las tres configuraciones. Detalles locales en research/matrix-13.log y research/session.log. Simulación Easy desde el inicio hasta la victoria con daño activo, 33 cambios de planta, 167 258 pasos y 76 de salud final. Se comprobaron los menús de carga, victoria, muerte, reinicio y créditos con eventos SDL.
- Ventana macOS probada con la integración Cocoa. Registros privados en research/cocoa-result.log y research/cocoa-events.log. Las últimas 62 capturas de la prueba visual están en captures/play-1XyVgm. Mediciones en research/bench-qa.log y research/wide-actual.log.
- Siguiente trabajo recomendado en TR-002. Contraste con DOS de geometría, temporización y comportamiento, validación humana en varias dificultades y pruebas en Windows y Linux. Persisten limitaciones descritas en docs/known-issues.md.

## TR-002

Base privada en research/tr2/base y tr001, pruebas iniciales Release 13/13. Seguimiento en docs/fidelity/matrix.md. Capturas y volcado de la instalación DOS en research/tr2, métricas instrumentadas en bench-before.log. Distribuir solo código y documentación.

Cierre de TR-002 en docs/TR-002.md. Release, Debug y ASan/UBSan 18/18, 32 escenas Metal, prueba Cocoa y tres victorias tras recarga. Ver docs/fidelity/matrix.md y docs/testing/performance.md. Muestra privada TRSV1, investigaciones DOS, registros y comparativa emparejada en research/tr2. Sin cambios en Vortex ni en los originales.

## TR-003

Informe final en docs/TR-003.md. Base 18/18 y copia de TR-002 en research/tr3/base. Galería de 27 FLC, 21 clips en campaña y seis sin evento demostrado. TRSV3 con lectura de versiones 1 y 2. La [matriz](docs/fidelity/matrix.md) conserva las 13 incidencias, con cuatro resueltas y nueve parciales. Se repitieron las campañas al corregir el paso firmado y otra vez tras medir la columna de impacto. Los resultados definitivos corresponden a research/tr3/proof.log, native8.log, paired5.log y control.log. Release, Debug y ASan con UBSan 19/19. CPU y Metal 32/32. Easy, Normal y Hard 229045 pasos, 2313 disparos, 14 piezas y victoria. Sin cambios en Vortex 8187cc4. Conservar fuera de Git las evidencias DOS, hojas de contacto y binarios locales.

## TR-004

Se investigaron las nueve incidencias de TR-003. Quedan abiertas P1-02, P1-08, P1-10 y P2-01. Las tres campañas terminan en 253 585 subpasos, incluidos tres puntos de guardado y restauración. Pasaron 20/20 pruebas en Release, Debug y con ASan y UBSan. El [informe](docs/TR-004.md) enlaza las nuevas mediciones y delimita las cuatro investigaciones restantes. Las evidencias privadas están en research/tr004. La aplicación macOS está en build/release. Se conservan las fuentes originales de TR-003 para comparación local.

## TR-005

La [entrega](docs/TR-005.md) conserva los criterios de TR-004. Se cierran P1-08, P1-10 y P2-01. P1-02 queda parcialmente resuelta por diferencias de proyección y sombreado, incluidas siete regiones medias de la serie nueva que empeoran. Ver [matriz](docs/fidelity/matrix.md), [rendimiento](docs/testing/performance5.md) y [guardados](docs/fidelity/random5.md). Las pruebas de Release, Debug y ASan con UBSan pasan 21/21. Referencias y copia de entrada en research/tr005. Las hojas de las 32 plantas están en captures/tr005/world. Sin cambios en Vortex ni en los datos comerciales.

## TR-006

[Informe](docs/TR-006.md). P1-02 parcialmente resuelta. El ejecutable de la instalación proporciona las tablas para IndexedLighting y las variantes de la escena. La versión Release conserva la geometría y se ha contrastado con DOS en 128 vistas históricas y 24 oblicuas de reserva. Siguen abiertos el recorte, la fase de textura y la alternancia por píxel. [Auditoría del consumidor](docs/integration/indexed6.md). Sin cambios en Vortex ni en los originales. Laboratorio en research/tr006 y hojas en captures/tr006/world.

## TR-007

[Entrega](docs/TR-007.md) y [auditoría regional](docs/integration/regional7.md). P1-02 parcialmente resuelta. MAE 0,74421 en las 152 vistas, CPU y Metal iguales en los fotogramas completos. Se recuperaron planos, proyección de caras, tramado y orden de decorados. Quedan discrepancias de cobertura y evidencia incompleta sobre puertas móviles y efectos. 27/27 en las tres configuraciones del juego y 71/71 en Vortex. La compilación requiere las sobrecargas de la copia local de VortexEngine. API 2, ABI 5. Los otros cuatro consumidores conservan sus fuentes. Laboratorio en research/tr007 y hojas en captures/tr007.

## TR-008

[Informe y evaluación de beta](docs/TR-008.md). La Release macOS está lista para pruebas privadas. Coincidencia RGB del 97,43211 % y paridad CPU/Metal en 284 vistas. P1-02 parcialmente resuelta. Pendientes de publicación en [incidencias](docs/known-issues.md).

## TR-UI-001

[Opciones y créditos de inicio](docs/TR-UI-001.md) en la Release local. Pendiente de revisión artística del usuario. TR-009 no se ha iniciado.
