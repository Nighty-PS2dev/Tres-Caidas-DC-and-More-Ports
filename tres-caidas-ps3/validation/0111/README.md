# Tres Caídas PS3 01.11

Base 727e43d. Compilación 1f2de0f. La equivalencia sigue en 40/56.
RPCS3 permaneció cerrado. Las únicas cifras de FPS del emulador son las
aportadas para versiones anteriores. El objetivo de 60 FPS requiere
16,67 ms por cuadro completo en la máquina de destino.

## Prueba controlada en Windows

Medianas de cuatro ejecuciones por variante en microsegundos, MinGW -O2
con TEST_SIMD. El código 112 del registro designa 01.11 en serie.
Se alternan las tres compilaciones en orden directo e inverso dos veces.
Cada una descarta un cuadro inicial y promedia 60 de Vestidor y 30 por
cada otra carga. Se mantiene el mismo número de triángulos.

| Carga | Triángulos | 01.10 | 01.11 serie | 01.11 paralela | Reducción frente a 01.10 |
| --- | ---: | ---: | ---: | ---: | ---: |
| Vestidor | 48396 | 10308 | 11108,5 | 7504,5 | 27,2 % |
| Lobby | 132228 | 17722 | 15973 | 13742 | 22,5 % |
| Tienda | 132228 | 16432 | 15699,5 | 12962 | 21,1 % |
| Detalle | 48396 | 9830,5 | 10328 | 7027 | 28,5 % |
| Tres modelos de combate | 126974 | 16385 | 17136,5 | 10105,5 | 38,3 % |

[Datos por fase](mediciones.txt). Vestidor incluye sala, modelo, HUD
central de referencia y escala. Las otras pruebas aíslan preparación,
modelos y escala. No incluyen la UI completa, simulación, escenario
de combate, público, transferencia física ni espera de flip. Detalle
usa la cámara de prueba del Vestidor. El combate usa poses de menú,
cámara fija y parámetros de material y LOD de juego.
El host crea tareas con std::async. PS3 usa un hilo persistente.
La PPU comparte recursos entre hilos. La ganancia puede desaparecer
si hay contención. [Con QEMU y otras compilaciones concurrentes](con-carga.txt)
el Lobby pasó de 26764 a 34058,5 µs y el Vestidor de 15577,5 a 16407,5 µs.
La carga de fondo cambió durante ese ensayo. No se puede aislar su efecto.

## Motor

La ruta de compatibilidad heredaba una proyección 640 × 480 y dos
recorridos secuenciales de triángulos. El contorno monocromo se pintaba
después del cuerpo sin escribir Z. Por eso basta comparar la mayor
profundidad inversa del contorno con la Z final en cada píxel.
El hilo auxiliar proyecta la envolvente y rasteriza caras posteriores.
El principal ilumina y rasteriza el cuerpo. Dos semáforos protegen un único
trabajo pendiente. Se resuelve antes del siguiente actor para conservar
oclusiones. Sin hilo disponible se ejecuta en serie. Los fantasmas omiten
la envolvente. La fase BORDE incluye espera y resolución. En serie el
trabajo inicial se contabiliza en SKIN. El tiempo de luz del Vestidor
aumentó de 563,5 a 1039,5 µs por el material adicional.

Se reutiliza una proyección de tinta entre seis modelos. Se liberan
2621440 bytes de esos arrays y se añaden 1228800 de profundidad,
3840 de límites de fila y 831744 de píxeles laterales, además de la pila
de 65536 y metadatos. Se mantienen los bucles AltiVec de cuatro muestras
en tramos largos. Los triángulos sin cobertura evitan dos divisiones.
En cada flip se conserva el DMA central de 912 × 684 y se invalidan
los laterales por cambios del HUD o de la sala. El contador DMA mide
el envío de comandos. No mide la finalización de la transferencia.

Una proyección de 32768 vértices ocupa 512 KiB. Una SPU necesitaría
partición, remapeo de índices y DMA por bloques para alojar código,
datos y resultados en su memoria local. No se implementó ni se midió
una variante SPU. Tampoco se midió el coste RSX real. Las rutas RSX
conservan sus lotes y shaders. El nuevo trabajo paralelo se aplica a PPU + DMA.

## Fidelidad y validación

Se conserva el color base, incluidas las manchas. Se aproxima el realce
superior de characters.js en sRGB y se aplica la máscara de contraluz por
normal mundial. Falta reproducir la iluminación lineal por fragmento,
rebotes, sombras y efectos completos. No se alteró el material del combate.
La interfaz del Vestidor cambia sus anclajes en PPU + DMA. Otras pantallas
y rutas aún requieren adaptación panorámica. Las capturas de catálogo
usan la pose y la cámara de portada para aislar el HUD.

[01.10](../0110/panorama.png) · [Portada](vestidor-0.png) ·
[Luchador](vestidor-1.png) · [Trajes](vestidor-2.png) · [Festejos](vestidor-3.png)

La regresión contra los módulos originales pasó 444 casos y 8841 valores,
19 acciones de misiones, 281122 valores de presentación y 3600 cuadros
de gestos. Se probaron siete escenarios, seis modelos, ambos niveles de
geometría, 528 tarjetas y 26 selecciones. Prueba adicional de profundidad
inmediata frente a diferida en 12 cuadros con 12000 triángulos de entrada,
sin diferencias. La captura de referencia de las dos variantes 01.11
coincide byte por byte. La prueba del motor anterior al cambio de iluminación
también coincidió con 01.10. Los cambios de material y HUD sí alteran RGB.

Intel HD 5500, OpenGL 4.4.0, controlador 20.19.15.5171. El selector mix entero
falló en 430, sin uso, con enteros sin signo y en 440. Compilaron la extensión
GL_EXT_shader_integer_mix explícita, operandos flotantes y selección por
componente. Los registros locales no contenían el shader 8CAA542CC7EE9955.
La prueba mínima no confirma que el programa completo compile. El lector
GLSL lo genera el emulador fuera del Cg del juego. Sin cambios al emulador.

## Reproducción

Desde tres-caidas-ps3 con MinGW al inicio de PATH y los recursos disponibles.
Guardar el árbol de 01.10 antes de generar 01.11. Sustituir SDK y FULL_0110
por el directorio de herramientas y el archivo original del escritorio.

```text
mingw32-make test ORIGINAL="../original/modulerized"
python tests/compare111.py
python tests/bench111.py
python tests/gl430.py --probe
python tests/rsx108.py
python build_vm.py SDK --no-publish > build/check111.log
python tests/release.py build/check111.log --sdk SDK
python tests/overlay111.py build/retained111 SDK FULL_0110
```

El registro de compilación debe estar en UTF-8. QEMU y PS3DEV emitieron
una advertencia por dressing::box sin uso. Se extrajeron y cotejaron los
reempaquetados y se reprodujeron los dos PKG finalizados byte por byte.
El árbol retenido reprodujo el FULL 01.10 del escritorio. La superposición
coincidió en los 15 archivos del FULL 01.11. Solo cambiaron PARAM.SFO y
USRDIR/EBOOT.BIN. No se ha probado la instalación ni el arranque.

| TCPS30001 | Bytes | SHA-256 |
| --- | ---: | --- |
| FULL | 69274432 | b10a558b7506fe7f6b262fe9f9b97e505f074f826734365be758d08520913ae0 |
| PATCH | 2203088 | 6cf62689ffd00a2ccc37bf7820940af27062a4b433ccfdf433ccab8cf9d6cec0 |
