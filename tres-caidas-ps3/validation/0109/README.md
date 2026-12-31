# Vestidor 01.09 · comparación de referencia

![Original web a la izquierda y C++ en PC a la derecha](vestidor-web-ppu.png)

[Mapa de diferencias RGB absolutas](diferencia.png). Cada mitad mide 640 × 480, sin escalado. El separador de 10 píxeles queda fuera del cálculo. La derecha procede del framebuffer de la ruta de software antes de la ampliación para TV. La captura no evalúa los programas Cg, la salida HDMI ni el rendimiento de PS3.

## Condiciones

Se ejecutó index.html desde la copia modular del Escritorio. Se cotejaron por SHA-256 el índice, presentation.js, characters.js, geometry.js, ui.js y vestidor-tienda.css con la copia del repositorio. Las funciones de prueba se expusieron en memoria. Ambos lados usan Ajolote, Original, Brazos arriba, foco en Luchador, pose de menú con tiempo 0,40 s, 26 pasos de 0,06 s, sin parpadeo y giro de 0,14 rad. La comparación fija los parámetros de animación, sin presuponer que las matrices resultantes sean idénticas.

La cámara de 30° parte de (1,315694, 1,700469, 8,264795) y mira hacia (1,315694, 1,073384, −0,080655). El rectángulo de la figura se midió en el DOM. Las coordenadas de la cámara web se comprueban con tolerancia 0,00001. La pantalla conserva el título solicitado aunque la regla web lo oculta a esta anchura.

| Región | Error absoluto medio por canal, escala 0–255 |
|---|---:|
| Imagen completa | 32,27 |
| Luchador con fondo, x 80–284 e y 95–370 | 22,75 |
| Categorías, x 358–639 e y 74–451 | 28,10 |

Se observan diferencias de tono, sombras, contornos interiores, estampado, luces del podio, encuadre de las tarjetas y tipografía. La CPU sigue iluminando por caras. El shader RSX tiene su propia ruta por fragmento. No se deduce de esta imagen que hayan desaparecido las manchas de 01.08.

## Reproducción desde tres-caidas-ps3

Después de compilar los recursos, ejecutar en orden los comandos siguientes. El último necesita Playwright y Edge con WebGL 2.

~~~sh
python tests/wardrobe109.py
python tests/fixtures.py
python tests/session.py
python tests/compare109.py ../original/modulerized
~~~

La escena se congela al capturar el fotograma. El navegador y el controlador gráfico pueden cambiar la rasterización. Las capturas adjuntas al encargo corresponden a otras condiciones y se excluyeron de las métricas.
