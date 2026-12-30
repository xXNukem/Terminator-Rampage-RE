# TR-UI-001 · Interfaz y presentación del port

**Pendiente de aprobación artística.** La intervención se limita al port y mantiene la campaña y la galería de TR-008.

## Revisión local

En `captures/TR-UI-001/` se encuentran la lámina `menus.png`, las seis capturas `graphics.png`, `sound.png`, `controls.png`, `keyboard.png`, `binding.png` y `gameplay.png`, además de `original.png` y `panoramic.png`. Los vídeos `xXNukem.mp4` y `Vortex-Engine.mp4` incluyen los efectos de la secuencia. Los archivos de revisión son privados y se excluyen de Git.

```sh
./build/release/TerminatorRampageRE.app/Contents/MacOS/TerminatorRampageRE --data-dir "$HOME/Desktop/RAMPAGE" --renderer gpu
```

Una tecla o un clic omite el crédito actual. Para acceder directamente al menú, añadir `--skip-intro` y pulsar O. [Controles y persistencia](controls.md).

## Dirección artística

- OPTIONS usa una página VGA completa. MAINMENU.MNU aporta la cabecera y los botones. LOADSAVE.MNU aporta el marco y la marca de fondo. SETUP.MNU aporta la escala de volumen, las casillas y el retrato doble. Las ilustraciones adicionales usan la instalación local. Las pestañas cambian de forma inmediata y se iluminan mediante la traducción azul a naranja del juego.
- Se comparte la lectura de FONT.DAT y SMTXT.IMG con el HUD. El puntero de 9 × 11 se lee en el bloque de datos descomprimido de RAMPAGE.EXE, desplazamiento 20D10h, paso 16 y punto activo (1,1). El sistema recupera su cursor al salir. Los avisos de navegación usan los VOC BEEP, BEEP2 y CLICK.
- Las dos secuencias tienen 60 cuadros a 71 ms, como la cadencia de LOGO1 y LOGO2, con 320 × 200 índices, presentación 4:3, canales VGA de seis bits y salida a negro en cinco pasos. Ambas preceden a la secuencia DOS. El montaje de la galería sigue empezando en LOGO1.
- La primera utiliza los cuadros 32 a 38 de NUKT800 como material para el barrido y la adquisición de los ojos. La firma conserva las dos alturas de xXNukem. Como ambos juegos de caracteres repiten las mayúsculas en las posiciones de las minúsculas, se ajustaron los trazos de u, k, e y m a partir de FONT.DAT. La segunda revela el PNG oficial de Vortex por sectores, con muestreo para píxeles VGA no cuadrados. Los efectos se disparan por número de cuadro. La música original entra cuando empieza LOGO1.
- Los vídeos de revisión se codificaron a 960 × 720 con escala por vecino más próximo. Los efectos se sincronizaron fuera de línea según la misma tabla de eventos y el volumen predeterminado. La reproducción del juego usa el mezclador normal.

## Comprobaciones

Vortex local y HEAD remoto coincidieron en `b700d5f6057e9f6d44f306c624266913fc1e2141`. Se conservó la huella de fuentes de TR-008, `b7c9f59476efb45435276b96a2dae692c9b0abeed09412ca39eecc5c86de6ef3`. El ejecutable enlaza la copia hermana. No se modificó el motor.

Autoevaluación con vortex-architecture-review, **COMPLIANT** en las rutas revisadas. [SettingsMenu](../src/ui/settings_menu.cpp) selecciona los recursos y las acciones. [Branding](../src/cinema/branding.cpp) controla el guion. [Plate](../src/ui/plate.h) comparte el lienzo, los blits indexados, el recorrido de glifos y la textura de presentación de Vortex. La sesión destruye las texturas antes de liberar el dispositivo.

- 28/28 pruebas en Release y 28/28 con ASan y UBSan, con detección de fugas desactivada. Incluyen las tres campañas, audio completo, galerías, partidas y cierre de ciclo de los 27 FLC. Clang-tidy sin diagnósticos propios en las unidades analizadas.
- [Comparación nativa](../tests/branding.cpp) de 120 cuadros y diez estados de opciones con coincidencia RGB completa entre CPU y Metal. Las seis capturas a 960 × 720 coincidieron también entre ambos presentadores. Se verificaron en ventana el modo original y el formato panorámico.
- [Pruebas de entrada](../tests/preferences.cpp) con teclado, reasignación, valores predeterminados y persistencia tras reiniciar. Clics en superficies de 320 × 240 y 3440 × 1440. [Prueba de sesión](../tests/session.cpp) con arranque completo y saltos alternando ratón y teclado. La ejecución Windows queda fuera de esta revisión de macOS.

Para repetir la comprobación visual en macOS, ejecutar desde la raíz con los datos locales y un directorio de salida nuevo.

```sh
cmake --build build/release --target tr_ui_review --parallel 6
TR_INDEXED_METAL=1 ctest --test-dir build/release -R '^(branding|settings|session|gallery)$' --output-on-failure
out=$(mktemp -d "$PWD/captures/revision-XXXXXX")
build/release/tr_ui_review "$HOME/Desktop/RAMPAGE" "$out" --gpu 960 720
```
