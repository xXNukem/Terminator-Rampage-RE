# Movimiento y apertura de puertas

## Medición del teclado original

La [sonda](../../tools/motion/keyboard.py) ejecuta en Unicorn las instrucciones de la copia local de DOS desde 1920h hasta 19D3h con los estados de flechas, Alt y Ctrl. Fija el signo del acumulador horizontal en 4D2Ah. Solo en la copia de memoria de la sonda, 10138h devuelve sin cambios el destino solicitado. Así se aísla un ciclo en espacio libre. La prueba excluye el tiempo de respuesta del teclado, las colisiones y el control analógico del ratón DOS. Las [trazas de DOSBox-X](../reverse-engineering/gameplay.md) aportan el contraste en partida.

| Unidades por ciclo | Avance o retroceso | Lateral | Diagonal |
|---|---:|---:|---|
| DOS, andar | 50 | 20 | Suma de ambos ejes |
| DOS, correr | 75 | 40 | Suma de ambos ejes |
| UNIFORM, andar | 50 | 50 | 50 en total |
| UNIFORM, correr | 75 | 75 | 75 en total |

Los valores de DOS son magnitudes anteriores al redondeo. La rutina 19D4h aplica el lateral antes del avance de 19CCh. En 10577h se dobla el operando y se toma la mitad alta con signo de cada producto. En el rumbo inicial 128 se obtienen +49 y −50 en X al caminar y +74 y −75 al correr. La celda mide 128 unidades. La simulación reparte cada ciclo en seis pasos a una frecuencia de 6 × 1193182 / 131072 Hz. El perfil uniforme rota el vector de entrada y limita su módulo antes de resolver el desplazamiento y las colisiones una sola vez por paso.

La [prueba de fidelidad](../../tests/fidelity.cpp) recorre las ocho combinaciones de dirección en los 512 rumbos, andando y corriendo. El resumen FNV-1a de los pares de desplazamientos de DOS es `5f7881fd` para los 8192 ciclos. Se verifica por separado la proyección longitudinal y lateral en UNIFORM. El [conductor de campaña](../../tests/campaign.cpp) recorre las tres dificultades con ambos perfiles y usa dos diagonales simétricas para completar el paso uniforme entre centros de celda.

## Hoja abatible

A 90° la hoja coincide con el muro. Vortex conserva la superficie estática en un empate de profundidad. En la planta 1, celda (45, 2), la imagen con la puerta abierta era idéntica a la obtenida al retirar la hoja. Una unidad de separación todavía permitía empates en la proyección entera VGA.

Durante los seis últimos pasos se separa progresivamente la cara visible del muro hasta 2/128 de celda. La misma posición de apertura da la misma separación durante el cierre. La [presentación](../../src/render/wall_sampling.h) conserva la longitud y las coordenadas de textura. Se mantiene la geometría física de visibilidad y disparo. La corrección solo se aplica ante un muro completo.

La [prueba de imagen](../../tests/materials.cpp) usa las puertas de (19, 28) y (29, 8) en la planta 1, una con transparencia y otra opaca. Compara los recorridos 36 a 42 con el vano sin hoja, desde ambos lados y con dos ángulos. Son 112 imágenes con puerta a 320 × 200 y 960 × 540 en conjunto por dispositivo. Con `TR_INDEXED_METAL=1` exige igualdad RGB entre CPU y Metal en toda la vista VGA y en cada píxel afectado por la puerta en HD. En el fondo HD se observaron diferencias incluso sin la hoja, por ejemplo 87 píxeles de 518 400 al mirar hacia +X desde (18,25, 28,5). Esta prueba comprueba la continuidad de la textura y la equivalencia entre renderizadores. Falta un contraste fotograma a fotograma de la animación con VGA real sincronizada.
