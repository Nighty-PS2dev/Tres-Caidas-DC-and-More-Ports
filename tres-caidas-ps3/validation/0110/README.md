# Vestidor PS3 01.10

La referencia es el FULL 01.09 de 60e556d. Esta validación no incluye ejecución
en RPCS3 ni en consola. Los 5,38 FPS de 01.09 y 5,52 de 01.08 son datos del
usuario. El objetivo de 60 FPS requiere 16,67 ms por cuadro completo.

## Comparación visual

- [01.09 a la izquierda y 01.10 a la derecha](antes-despues.png)
- [Original modular a la izquierda y 01.10 a la derecha](vestidor-web-ppu.png)
- [Diferencia RGB absoluta frente al original](diferencia.png)
- [Vista 16:9 por software](panorama.png)

Los fotogramas nativos proceden del código C++ compilado en PC. Se reutilizó
la referencia web de validation/0109. En ambos ejecutables se fijaron el
Ajolote original, el ángulo 0,14 rad, 26 pasos de preparación y la cámara
de la portada. Error absoluto medio por canal en la escala 0 a 255.

| Región de 640 × 480 | 01.09 | 01.10 |
| --- | ---: | ---: |
| Pantalla | 32,27 | 25,84 |
| Modelo y fondo | 22,75 | 19,31 |
| Categorías | 28,10 | 27,82 |

Es una sola pose. La diferencia incluye tipografía, postura y encuadre.
Las manchas originales se conservan. Siguen pendientes la sombra de contacto,
la iluminación por fragmento en software, la posición exacta de estampados
y la adaptación de todas las vistas. Los laterales PPU son estáticos hasta
que cambia la cámara o la paleta. RSX amplía el campo horizontal de la sala.
La UI y el luchador permanecen en el centro. El recorte seguro deja 32 píxeles
a cada lado y 18 arriba y abajo en 1280 × 720.

## Medición por fases

SELECT muestra medias por segundo. SALA incluye preparación de escena y,
en RSX, envío de comandos del entorno. SKIN incluye proyección y expansión
de la silueta en software. LUZ mide sombreado de triángulos visibles en lotes
de hasta 256. RAST incluye descarte, preparación y relleno, además del
sombreado de caras que atraviesan el plano de recorte. BORDE mide la segunda
pasada. UI incluye composición y panel. ESC mide la salida de 640 a 912
columnas. DMA mide barrera y envío de transferencias explícitas. La espera
del flip incluye sincronización vertical. SALA puede incluir el envío DMA
del lobby. Evitar sumar contadores solapados.

En RSX los tiempos miden trabajo del PPU. LUZ refleja preparación de colores,
RAST y BORDE reflejan envío de dibujos. No se mide la ejecución asíncrona
del shader ni el tiempo físico de DMA. En la ruta RSX el panel invalida
la caché del HUD. Medir también con SELECT desactivado. Probar las tres rutas
por separado, con el mismo traje, 30 segundos tras calentar las cachés.

## Costes y decisiones

El PPU conserva 2.457.600 bytes de color y profundidad, 831.744 de laterales,
1.228.800 de interfaz más sus tramos y 2.359.296 de posiciones de contorno.
La reserva de emergencia por búfer pasa de 3 a 4 MiB. Cada flip conserva
sus fuentes DMA. El centro requiere 2.495.232 bytes por cuadro PPU. Los
laterales solo se transfieren al cambiar o salir. La primera visita incluye
dos proyecciones adicionales y descompresión de tarjetas. Las medias en
caliente no cubren esa latencia.

De los 10.290 vértices del lote de sala se regeneran 108 en estado estable.
El mobiliario RSX de 25.344 vértices ya era residente. La segunda pasada de
luchador utiliza el programa de color plano. Con el mismo rsx-cgc, el
código de fragmento del contorno pasa de 201 a 1 bloque de 16 bytes,
el cuerpo de 201 a 197 y model.vp de 21 a 22. Son tamaños estáticos que
incluyen constantes. El coste de cambiar de programa queda por medir.
Los tramos largos de tinta PPU
usan operaciones vectoriales con lectura de profundidad sin escritura.
No se introdujo una ruta SPU. Para el Ajolote, enviar geometría y recuperar
las proyecciones sumaría tráfico y una barrera antes del rasterizado.
La medición en PC da prioridad a cobertura y contornos. No permite justificar
el coste de un traslado a SPU sin perfilar en Cell.

## Intel HD Graphics 5500

Con el controlador local 20.19.15.5171, OpenGL 4.4, tests/gl430.py --probe
rechazó mix entero y aceptó operandos flotantes y selección por componente.
La fuente local failed.vert falló incluso fijando índices de huesos o tipos
de atributo. Las variantes con conversión flotante o extensión de mix entero
compilaron. La captura hd5500.vert compiló sin cambios. Las pruebas fueron
aisladas, sin iniciar ni modificar RPCS3. Los resultados dependen del GLSL
generado por el emulador. Círculo conserva la ruta PPU + DMA.

## Almacenamiento y reproducción

vest.bin pasa de 40.951.296 a 20.706.993 bytes. El índice tiene 529
desplazamientos absolutos big-endian. Cada flujo zlib contiene una tarjeta
ARGB de 153 × 120. tests/wardrobe109.py contrasta los 528 resultados con
las hojas PNG, incluidos los canales alfa. Las pruebas de PC usan fixtures
descomprimidas. La lectura de zlib en PS3 requiere comprobación en ejecución.

Desde tres-caidas-ps3 ejecutar make test con ORIGINAL apuntando a la carpeta
modulerized, python tests/bench110.py y python tests/compare110.py.
Para repetir sin compilar, usar python tests/bench110.py --run.
El proceso extrae solo las fuentes PS3 de 60e556d bajo build. El código
de referencia carece de contadores internos, por lo que se compara el
luchador completo en ambas versiones.

## Resultados de PC

MinGW g++ -O2 con TEST_SIMD. Cuatro tandas de 60 cuadros por versión,
en orden ABBA dos veces tras detenerse QEMU. Se descarta un cuadro de
calentamiento por proceso. Mediana de las medias de cada tanda, en ms.
Las medianas independientes no tienen por qué sumar exactamente el total.

| Trabajo medido | 01.09 | 01.10 |
| --- | ---: | ---: |
| Sala y preparación | 9,854 | 1,548 |
| Luchador con contorno | 11,532 | 7,918 |
| UI | 0,694 | 0,151 |
| Escalado central | 1,177 | 0,816 |
| Total de las cuatro fases | 23,302 | 10,435 |

El total medido bajó un 55,2 %. En 01.10 la proyección ocupa 0,983 ms,
la luz 0,576 ms, el cuerpo 2,909 ms y la tinta 3,434 ms. La tinta es el
mayor coste individual restante. No se incluyen lógica, audio, actualización
del rig, DMA, RSX ni flip. [Muestras en microsegundos](mediciones.txt).
Los ceros de fases sin instrumentar indican ausencia de medición.
El lote RSX de sala en el ensayo aislado de 120 cuadros pasó de 239,74
a 8,53 µs de preparación en PC. No incluye envío ni rasterización RSX.

## Regresión y paquetes

Pasaron make test con ORIGINAL, 444 casos y 8.841 valores de simulación,
19 acciones de misiones, 281.122 valores de presentación, siete escenarios,
seis luchadores y los dos niveles de geometría. Se comparó la capa reutilizada
con una composición nueva en las 26 selecciones. Se comprobó invalidación
por cámara, paleta y reutilización de memoria de escena.

QEMU y PS3DEV generaron el EBOOT con una advertencia de función box sin uso.
Se extrajeron los reempaquetados y se compararon con los directorios de
preparación. Al finalizar reprodujeron los dos PKG byte por byte.
El árbol 01.09 reprodujo el FULL de escritorio. Tras superponer el PATCH
coinciden los 15 archivos del FULL 01.10. Solo cambian PARAM.SFO,
USRDIR/EBOOT.BIN y USRDIR/vest.bin. ICON0.PNG se incluye sin cambios.
Esta prueba de archivos no prueba la instalación.

| TCPS30001 | Bytes | SHA-256 |
| --- | ---: | --- |
| FULL | 69.266.112 | 5c962cd04d139e969e0403211ef672912c2090da17c9107ce7689205b940febc |
| PATCH | 22.901.824 | 7c3e5d302d49ff51858bc9e4c54afbfad4d30dad67d7dcd4a7c4547df90b1ca0 |
