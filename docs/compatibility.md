# Compatibilidad de la beta 0.1.0-beta.1

| Entorno | Situación |
|---|---|
| macOS 26.6.2 arm64, Apple M5, 16 GiB | Compilado y probado localmente en Debug y Release. Ventana nativa y ejecución desde terminal. Metal y CPU comprobados. Pantalla completa y ventana HiDPI 2× probadas |
| macOS Intel | Binario universal para macOS 13 o posterior. Las 28 pruebas pasaron en la variante x86_64 bajo Rosetta, incluida la comprobación de Metal. Falta probar en hardware Intel |
| Ventana sin dispositivo de escena GPU | Selección de CPU en superficie SDL comprobada. La prueba de una compilación del port sin GPU corresponde a TR-006 |
| Windows x64 | Compilación Release x64 con MSVC en Windows Server 2022. Pasaron el arranque con `--help` y las pruebas `malformed` y `preferences`. El paquete incluye SDL3.dll. Faltan pruebas interactivas con datos DOS, Direct3D 12, Vulkan, rutas Unicode y resolución real |
| Linux | Código común y ruta de CPU previstos. Sin compilación ni prueba local |
| SDK Vortex instalado | API 2, ABI 5 con las nuevas sobrecargas. Consumidor externo C++17 y 128 vistas de la prueba del port contra el prefijo instalado. [Comprobaciones](testing/ecosystem7.md) |
| Datos DOS | Se probó la instalación de 60 archivos del usuario. BSA de 8 796 434 bytes y MIF de 155 896. Se necesitan los FLC externos para la campaña completa y el [ejecutable verificado](fidelity/table6.md) como fuente de las tablas de sombreado |
| Guardado | Ocho ranuras. Lectura de TRSV1 a TRSV4, incluidos los dos usos históricos de TRSV3. Los estados de sesión nuevos pueden exigir versión 4. [Detalles del estado](reverse-engineering/saves.md). Diagnóstico separado. No se leen ni escriben las parejas SAV y SAE del juego DOS |
| Audio | Voz digital VOC y síntesis OPL2 en software con los timbres originales. Sin ruta de hardware ARIA o Roland MT-32 |
| Idioma y entrada | Interfaz en inglés, teclado y ratón. Documentación en español. Sin joystick o Cyberman |

El ZIP universal incluye SDL3 estática y se distribuye con firma ad hoc, sin notarización. El binario de desarrollo puede enlazar la instalación local de SDL3. El proyecto no empaqueta, descarga ni publica el videojuego. Véanse las [incidencias](known-issues.md) y la [guía de compilación](build.md).
