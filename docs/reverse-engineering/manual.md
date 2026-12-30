# Referencia del manual original

Se consultó el [manual DOS en inglés, edición de Bethesda Softworks de 1992–93](https://d1.xp.myabandonware.com/f/m367/The-Terminator-Rampage_Manual_DOS_EN.pdf), también [catalogado en OldGames](https://www.oldgames.sk/en/game/terminator-the-rampage/download/5458). La copia de consulta es un escaneo de 48 páginas y 6 774 671 bytes. Las referencias siguientes usan la paginación impresa. Se suman ocho páginas para localizarla en el PDF. El repositorio excluye el PDF, sus imágenes y las transcripciones de trabajo.

Esta guía documenta la intención editorial del original. Una indicación del manual por sí sola no acredita una prueba en DOS ni la implementación de la función en el port.

## Acciones, pp. 27–30

| Entrada DOS | Función descrita |
|---|---|
| Flechas verticales | Avance y retroceso |
| Flechas horizontales | Giro, con Alt desplazamiento lateral |
| Ctrl y flechas | Mayor velocidad de desplazamiento o giro |
| Intro, botón izquierdo | Disparo. Ante una puerta, el botón izquierdo también permite abrirla |
| Espacio | Abrir puerta |
| Ratón | El eje vertical desplaza, el horizontal gira o desplaza lateralmente con Alt. El botón derecho permite avanzar |
| F1–F8 | Selección de arma |
| F7, F8 repetidas | Cambio de granada o potencia del V-TEC |
| +, − | Subir o bajar la potencia del V-TEC en pasos de 50 W o cambiar de granada |
| A | Alternar disparo automático en armas compatibles |
| T | Activar o desactivar la identificación del objetivo |
| D | Soltar el objeto elegido |
| V | Esquema de las piezas del V-TEC |
| M | Alternar el mapa local |
| Tab, Escape | Configuración |

El manual distingue el ratón normal, el dispositivo Cyberman y el joystick. Los botones 1 y 2 del joystick disparan y abren puertas. Los ejes de Cyberman permiten avanzar, girar y deslizarse. Su tercer botón abre puertas. Hay diferencias deliberadas con una asignación WASD y Tab para el mapa.

## Lectura de la pantalla, pp. 12–14 y 30

La salud es verde y la armadura azul. Puede perderse salud pese a conservar armadura. La munición activa cambia de rojo a amarillo al activar el disparo automático. La identificación del enemigo aparece al tenerlo en el punto de mira. El indicador izquierdo del panel de objetivo muestra el daño del enemigo. El mapa local empieza activado. Ascenso, descenso, puerta y pared se representan en verde, rojo, azul claro y azul oscuro respectivamente. En el esquema del V-TEC las piezas obtenidas aparecen en rojo y las pendientes en gris.

## Equipo y objetivos, pp. 12–24

- Las armas de F1 a F8 son Beretta, Uzi, M-16, AK-47, SPAS-12, HK-95, M-30 y V-TEC. Esta secuencia concuerda con las ubicaciones de los objetos de [GAME.MIF](levels.md). Los índices de sonido intercambian el orden de SPAS y HK-95.
- Las armas convencionales comparten munición salvo la escopeta y el lanzagranadas. En el M-30 se describen tres cargas en orden creciente de potencia. La primera dispersa entre ocho y doce submuniciones. La segunda es de concusión y la última de alto explosivo con metralla.
- El rango publicado del V-TEC va de 50 a 200 W. Las unidades proceden de una ficha ficticia y se desconoce la fórmula exacta que las convierte en daño. La lista de componentes de las pp. 21–23 contiene catorce piezas. Una repetida no vuelve a abrir el menú de montaje. El objetivo es destruir el Meta-Node con el arma ensamblada.
- La recogida se produce al pasar sobre el objeto. Salud y reparación tienen efecto inmediato si se necesitan. El orden de mayor a menor potencia es paquete, kit y estimulante para salud, o paquete, kit y arreglo rápido para armadura. La guía no da cantidades numéricas.
- Las tarjetas se usan automáticamente al acceder a los ascensores. El manual presenta 24 plantas conocidas y anticipa niveles inferiores sin enumerarlos. Los archivos de esta instalación contienen [32 plantas jugables](levels.md). El cristal de Cyberdyne se describe como resistente a disparos.
- Los Seekers explotan al contactar. Los Skimmers exploran y esquivan. El infiltrado imita aspecto humano. El Meta-Borg es lento y el Meta-Guard más rápido. El Meta-Node cuenta con dos cañones de pulsos. Estos datos no fijan velocidades, umbrales de detección ni frecuencia de ataque.

## Menús, pp. 33–34

La selección de dificultad ofrece tres niveles. La configuración incluye almacenamiento, borrado de partidas, luces, tres combinaciones de texturizado de planos, música, efectos, dispositivo de entrada y profundidad de visualización. El listado de partidas incluye descripción, nivel y puntuación, admite sobrescribir una entrada o crear otra. Queda por contrastar la representación de estos datos en los archivos de guardado de DOS.
