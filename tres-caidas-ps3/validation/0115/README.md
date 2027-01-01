# 01.15 frente a 0d381dc

## Alcance

QEMU x86 ejecutó Linux y PS3DEV para compilar. No ejecutó el juego.
Las mediciones son de Windows con MinGW, sin emular Cell, LV2 ni RSX.
No se inició RPCS3. No hay datos de PS3 física. El presupuesto de
16,67 ms sigue sin demostrarse en el destino.

## SPU

Se contrastó el servicio con [spudma PPU](https://github.com/ps3dev/PSL1GHT/blob/master/samples/spu/spudma/source/main.c),
[spudma SPU](https://github.com/ps3dev/PSL1GHT/blob/master/samples/spu/spudma/spu/source/main.c)
y la [interfaz LV2](https://github.com/ps3dev/PSL1GHT/blob/master/ppu/include/sys/spu.h).
La entrada de 01.14 era 0xc30 y su segmento ejecutable cubría
[0,0x1340). El segmento de datos terminaba en 0x18290. No se encontró
desbordamiento estático ni punto de entrada fuera del código.
El nuevo ELF tiene entrada 0x1658, RX [0,0x1da0), RW [0x1e00,0x1de90).
Se conserva el arranque de spu-gcc. La marca en 0x30000 queda por encima
de BSS y a 64 KiB del extremo superior de LS. No se ha medido el uso
máximo de pila. La imagen se integra con incbin alineada a 128 bytes.

El BOOT anterior dependía de una escritura DMA a la cuarta EA. Para
aislar errores de entrega de argumentos ahora se envía el destino de
confirmación primero, con eco de las otras tres EA. La SPU valida
los cuatro argumentos de 64 bits, sus 32 bits altos y alineación.
Una barrera de compilador precede al PUT de la confirmación. La PPU
lee la línea volátil y sincroniza antes de consumir datos.
Se conserva el límite de dos segundos. La causa histórica permanece
abierta hasta obtener una traza de ejecución.

| SELECT | Interpretación si falla Cuadrado |
|---|---|
| ENTRY | Sin marca reconocida. 00000115 indica entrada en main antes de validar EA |
| ARGS | Dirección cero, fuera de rango o mal alineada |
| PUT | Marca 116 antes del primer PUT, sin observar la marca posterior |
| VIS | Marca 117 tras esperar la etiqueta DMA, sin confirmación visible |
| LSREAD | Falló la propia lectura LV2. El código es el de la llamada |
| ECHO | No coinciden las direcciones devueltas |
| PING, PONG, DATA | Envío de señal, espera de respuesta o comparación de 32 palabras |
| ZSEND, ZWAIT | Signal o espera de la reducción de profundidad |
| SIGNAL, WAIT | Envío o espera del escalado |

Las marcas son muestras al expirar el plazo. No prueban por sí mismas
por qué se detuvo el progreso. READY exige ida y vuelta con datos.
RUN y J permiten distinguir trabajos completados de intentos.
DMA y ticks describen el último escalado. El trabajo Z usa el mismo
hilo y una sola petición en vuelo. Lee 1.228.800 B en 120 GET y
devuelve 19.200 B en 60 PUT más el protocolo. La PPU espera el resultado,
por lo que el coste de esa espera queda en Público. Si falla, el
búfer privado de salida queda aislado y se reconstruye en PPU.

## Público y escenarios

Av y Pv en original/modulerized/src/systems/scenarios.js separan malla,
disposición y parámetros de animación. Se conserva la distribución del
port, su semilla y el orden de dibujo. Dos pares de matrices base
reemplazan composiciones trigonométricas de brazos y orejas. Una segunda
caja proyectada acota la pose. La rejilla 80 × 60 guarda el mínimo
de profundidad inversa de bloques de 8 × 8. Como el paso opaco solo
aumenta la profundidad, un mínimo antiguo es conservador. Se comprueban
los píxeles de bloques ambiguos. La PPU calcula bloques bajo demanda.
No se eliminaron asientos ni se redujo la malla. No hay instanciación
RSX del público en esta entrega.

Los mapas 2 a 6 precalculan normales geométricas, iluminación plana,
color e índices por cara. Conservan vértices separados en discontinuidades
de material. La PPU mantiene el descarte por esfera y cara. En la ruta
acelerada se sube una vez por mapa la geometría local a memoria RSX
y se escriben índices de 32 bits en un área de 1 MiB por flip. Cada
distrito usa una matriz VP de cuatro registros y una llamada indexada
entre dos tramos opacos. Son hasta dos llamadas adicionales. La cámara
no obliga a reconstruir colores. El mapa 0 no tiene distrito y el 1
se mueve, por lo que sigue usando el recorrido dinámico.

| Mapa | VB residente B | Antes B/cuadro | Índices B/cuadro |
|---|---:|---:|---:|
| 2 | 119264 | 51168 | 6396 |
| 3 | 342272 | 99648 | 12456 |
| 4 | 249088 | 97728 | 12216 |
| 5 | 1168608 | 396960 | 49620 |
| 6 | 2065760 | 1000992 | 125124 |

Cámara central de rsx115.cpp. Se compararon tres vistas por mapa
expandiendo índices y aplicando la matriz en PC. El ahorro de 87,5 %
solo corresponde a los vértices visibles de estos distritos tras la
subida inicial. Se mantiene una copia en memoria principal. No se
midieron tiempos de GPU, presión real de memoria ni sincronización del
driver. Una prueba de CPU no verifica la traducción de shaders de
RPCS3 en Intel HD 5500 ni la rasterización en RSX físico.


## Resultados en PC

Se alternaron 01.14, 01.15, 01.15 y 01.14. Cada recorrido reproduce
20 cuadros por mapa con tres luchadores. Los 140 hashes de imagen
coincidieron en las cuatro ejecuciones. Medianas de 40 muestras por
mapa y versión en ms. Las fases se solapan y no se suman.

| Mapa | Entorno 14 → 15 | Público 14 → 15 | Cuadro 14 → 15 |
|---|---:|---:|---:|
| 0 | 3.986 → 3.259 | 8.095 → 5.447 | 19.987 → 16.296 |
| 1 | 6.058 → 4.657 | 0.857 → 0.693 | 13.816 → 11.633 |
| 2 | 4.345 → 4.274 | 1.380 → 1.323 | 10.808 → 10.814 |
| 3 | 5.290 → 5.154 | 1.582 → 1.577 | 13.209 → 13.416 |
| 4 | 3.615 → 2.689 | 3.413 → 2.836 | 13.460 → 11.549 |
| 5 | 6.418 → 4.620 | 1.197 → 1.099 | 13.227 → 12.586 |
| 6 | 7.457 → 6.620 | 1.563 → 1.461 | 16.590 → 14.345 |

La medición de entorno llega hasta la llamada al público e incluye
objetos. Los mapas 2 y 3 no muestran una mejora de cuadro. En el
banco aislado de escenario se verificaron 28 capturas completas.
En ese banco el público del mapa 5 subió de 1,043 a 1,088 ms.
Con 01.15, el procesamiento paralelo de luchadores midió 11,553 ms
de mediana frente a 14,593 ms en serie. El mapa 0 favoreció la
serie con 14,855 frente a 17,142 ms. No se cambió la política de hilos.

| Prueba | 01.14 ms | 01.15 ms |
|---|---:|---:|
| Lobby, sesión, 6 muestras | 16,210 | 17,303 |
| Tienda 2D, sesión, 24 muestras | 14,615 | 15,046 |
| Lobby, escena aislada | 14,493 | 10,300 |
| Vestidor, escena aislada | 8,365 | 7,734 |

En el Lobby aislado de 01.15, rasterización ocupó 5,304 ms,
iluminación 1,692, skinning 1,137 y escalado 1,672. En Vestidor
ocuparon 3,305, 1,080, 0,657 y 0,770 ms respectivamente. Las rutas
de los luchadores no cambiaron. La dispersión y la discrepancia con
la sesión impiden atribuir esa diferencia al cambio de motor.
No se incorporó una nueva composición panorámica. Las pruebas de
interfaz verifican las vistas y controles existentes.

## Reproducción desde tres-caidas-ps3

Las tablas de datos al final conservan las unidades originales en µs.
En compare las columnas de combate son versión, mapa, muestras,
inicio, entorno, público, transición, actores, HUD, escala y cuadro.

~~~powershell
mingw32-make test 'HOST_CXX=g++ -static -pthread' 'ORIGINAL=../original/modulerized'
python tests/dispatch113.py
g++ -std=gnu++11 -O2 -static -Isrc tests/rsx115.cpp src/math3d.cpp src/mesh.cpp src/rig.cpp src/scenery.cpp -o build/rsx115.exe
./build/rsx115.exe
python tests/bench115.py
python tests/session.py --base114
python tests/session.py
python tests/compare115.py
python tests/views115.py
python tests/parallel114.py
~~~

La regresión incluyó 444 casos y 8.841 valores de los módulos web,
19 acciones de misiones, 3.600 cuadros de gestos, 35 combinaciones
de mapa y modo, 66 retratos y 700 cuadros de ruleta. La simulación
DMA comprueba el orden de etiquetas y las superficies completas.
La prueba de fallos inyecta errores LV2, señales perdidas, respuestas
tardías y datos alterados. No arranca el código SPU en hardware.

Para contrastar Cuadrado y Círculo se recomienda reiniciar el título
entre rutas, mantener mapa, cámara, personajes y fase de ronda, y
capturar SELECT después del calentamiento. Registrar J, A, T, R,
DMA, ticks, SALA y Público. Separar el cierre de ronda con un luchador
del combate con los tres visibles.

## Integridad

Se conservó build/base115pkg antes de compilar. Al reconstruir ese
árbol se obtuvo el mismo PKG que el FULL 01.14 del Escritorio.
La superposición del PATCH en ese árbol produjo los 16 archivos
del FULL 01.15. Solo cambiaron PARAM.SFO y USRDIR/EBOOT.BIN.
El instalador incluye también el icono sin cambios.

~~~text
tres-caidas-ps3-01.14.pkg 72629360 06be068d3e3ca262dfa72e47d4187be25e4aee6b8f7e55ec0fb2d4b0f19e6584
tres-caidas-ps3-01.15.pkg 72633648 ef2e5eb96fbf48ef20a747abfc8de96fca61aa9001c6180138132b8271d8b4b1
tres-caidas-ps3-01.15-patch.pkg 2235280 72593c6ccf607a7267946650ddaabbf63f6c6e1a8d05eb1c6cfd5a2d31f779fb
Overlay OK 16 files. Changed: ['PARAM.SFO', 'USRDIR/EBOOT.BIN']
01.14 retained tree reproduced Desktop PKG byte for byte
~~~

Se extrajeron ambos paquetes reconstruidos antes de finalizarlos,
se compararon todos los archivos y se verificaron 48 bytes de relleno
en EBOOT. Los paquetes finalizados se compararon byte a byte con los
generados por build_vm.py. Se verificaron cabecera, contenido, tamaño,
SHA-1 interno y SHA-256 externo.

~~~powershell
python tests/release.py build/q115.log --sdk ../../work
python tests/overlay115.py build/base115pkg ../../work $fullAnterior
~~~

### compare

~~~text
114 lobby 6 16210.0
114 shop2D 24 14614.5
114 0 40 60.5 3986.5 8095.5 59.0 5896.0 778.0 657.5 19987.0
114 1 40 60.5 6058.0 857.0 72.5 5264.5 654.0 587.0 13816.5
114 2 40 50.5 4344.5 1380.0 42.0 4084.5 487.5 502.5 10808.0
114 3 40 47.5 5290.5 1582.0 55.0 5055.0 522.0 537.5 13209.0
114 4 40 54.0 3614.5 3412.5 48.0 5193.5 485.0 546.5 13460.5
114 5 40 45.0 6418.5 1197.0 51.5 4730.0 485.5 517.5 13227.5
114 6 40 52.0 7457.0 1563.0 54.0 4926.5 458.0 484.0 16590.0
115 lobby 6 17303.0
115 shop2D 24 15046.0
115 0 40 54.0 3258.5 5446.5 51.5 5773.5 468.0 485.0 16296.0
115 1 40 47.0 4657.0 693.0 65.5 4672.5 465.0 474.0 11633.5
115 2 40 48.0 4274.0 1323.0 46.0 4441.5 472.5 481.5 10814.0
115 3 40 51.5 5154.5 1577.5 55.0 5821.0 484.0 484.0 13416.5
115 4 40 41.0 2689.5 2836.0 40.5 4750.5 462.0 475.5 11549.0
115 5 40 42.0 4620.5 1099.0 40.0 4870.0 456.5 475.5 12586.0
115 6 40 51.0 6620.0 1461.0 50.0 5010.0 457.0 479.0 14345.5
~~~

### finalenv

~~~text
9ca833f9f74eafd8f0c349603e3b3026ddc1df6b863495dcc1401cdd8e2edc7d
114 map env_us crowd_us
0.0 3226.0 5376.0
1.0 4459.5 383.5
2.0 4069.5 868.5
3.0 4484.5 1827.5
4.0 3194.5 2775.0
5.0 4749.0 1043.0
6.0 6005.5 1622.0
115 map env_us crowd_us
0.0 2903.0 4338.5
1.0 4136.0 324.0
2.0 3353.5 680.0
3.0 3961.5 1706.0
4.0 3079.5 2759.5
5.0 4516.0 1087.5
6.0 5354.5 1478.5
~~~

### parallel

~~~text
0 17141.5 14854.5
1 12323.0 12726.5
2 9891.0 12199.5
3 10775.5 15248.5
4 10892.0 14685.0
5 10772.0 18659.0
6 13089.5 17619.5
parallel / serial us 11552.5 14592.5
~~~

### views

~~~text
114 software 1771.68 us/frame 0 vertices
switch 1600.03 us/frame
batch 5.01 us/frame 10290 vertices
114 1587 644 1058 3250 103 150 746 0 0 0 0 0 0 0 0 0 us body=5075 total=7558
115 software 1441.64 us/frame 0 vertices
switch 1683.11 us/frame
batch 5.85 us/frame 10290 vertices
115 1574 636 1043 3192 171 149 724 0 0 0 0 0 0 0 0 0 us body=5064 total=7511
115 software 1415.25 us/frame 0 vertices
switch 1524.68 us/frame
batch 5.01 us/frame 10290 vertices
115 1558 638 1031 3165 86 149 729 0 0 0 0 0 0 0 0 0 us body=4940 total=7376
114 software 1557.49 us/frame 0 vertices
switch 1520.42 us/frame
batch 5.87 us/frame 10290 vertices
114 1844 804 1334 4045 300 169 1011 0 0 0 0 0 0 0 0 0 us body=6510 total=9534
114 software 2203.07 us/frame 0 vertices
switch 2285.02 us/frame
batch 6.85 us/frame 10290 vertices
114 1558 632 1034 3216 108 151 715 0 0 0 0 0 0 0 0 0 us body=5012 total=7436
115 software 1435.87 us/frame 0 vertices
switch 1517.83 us/frame
batch 5.83 us/frame 10290 vertices
115 1627 676 1117 3418 124 163 811 0 0 0 0 0 0 0 0 0 us body=5356 total=7957
115 software 1426.58 us/frame 0 vertices
switch 1955.20 us/frame
batch 5.02 us/frame 10290 vertices
115 1915 853 1452 4503 450 178 1127 0 0 0 0 0 0 0 0 0 us body=7284 total=10504
114 software 2107.48 us/frame 0 vertices
switch 1926.85 us/frame
batch 8.59 us/frame 10290 vertices
114 1802 733 1217 3882 487 166 860 0 0 0 0 0 0 0 0 0 us body=6343 total=9171
114 median us (room skin light raster ink UI scale DMA wait env objects crowd transform cull sceneRaster worker body total) 1694.5 688.5 1137.5 3566.0 204.0 158.5 803.0 0.0 0.0 0.0 0.0 0.0 0.0 0.0 0.0 0.0 5709.0 8364.5
115 median us (room skin light raster ink UI scale DMA wait env objects crowd transform cull sceneRaster worker body total) 1600.5 657.0 1080.0 3305.0 147.5 156.0 770.0 0.0 0.0 0.0 0.0 0.0 0.0 0.0 0.0 0.0 5210.0 7734.0
114 lobby triangles room skin light raster ink scale total 132228.0 263.0 1477.5 2209.0 6940.5 867.5 2288.5 14492.5
114 shop triangles room skin light raster ink scale total 132228.0 233.0 1447.5 2181.5 6813.5 470.5 2010.5 13333.5
114 detail triangles room skin light raster ink scale total 48396.0 217.5 684.5 1124.0 3438.5 140.0 1835.0 7463.5
114 game triangles room skin light raster ink scale total 126974.0 231.0 1860.5 915.5 6011.5 763.5 488.0 10297.5
115 lobby triangles room skin light raster ink scale total 132228.0 209.0 1136.5 1691.5 5303.5 208.0 1672.0 10299.5
115 shop triangles room skin light raster ink scale total 132228.0 220.5 1317.0 1950.5 6062.0 404.0 1865.5 11965.0
115 detail triangles room skin light raster ink scale total 48396.0 213.5 656.0 1077.5 3325.0 101.5 1881.0 7274.0
115 game triangles room skin light raster ink scale total 126974.0 231.5 1881.0 919.0 6160.0 600.5 495.5 10309.5
~~~

### rsx

~~~text
2 0 resident 119264 raw 50784 indices 6348
2 1 resident 119264 raw 51168 indices 6396
2 2 resident 119264 raw 51264 indices 6408
3 0 resident 342272 raw 107136 indices 13392
3 1 resident 342272 raw 99648 indices 12456
3 2 resident 342272 raw 99744 indices 12468
4 0 resident 249088 raw 98496 indices 12312
4 1 resident 249088 raw 97728 indices 12216
4 2 resident 249088 raw 98304 indices 12288
5 0 resident 1168608 raw 415104 indices 51888
5 1 resident 1168608 raw 396960 indices 49620
5 2 resident 1168608 raw 419616 indices 52452
6 0 resident 2065760 raw 1016448 indices 127056
6 1 resident 2065760 raw 1000992 indices 125124
6 2 resident 2065760 raw 1002816 indices 125352
~~~
