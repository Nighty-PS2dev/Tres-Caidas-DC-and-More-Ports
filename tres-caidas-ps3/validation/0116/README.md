# 01.16 frente a 4c9c25f

Compilación de prueba cdbd3f5 para TCPS30001. QEMU x86 ejecutó PS3DEV sobre Linux.
La ejecución del juego en RPCS3 y PS3 física queda pendiente. No se ha demostrado el presupuesto de 16,67 ms.

## Cuadrado

Antes de iniciar el escalador, dispatch carga un ELF independiente de 3376 bytes
(text + data + bss según spu-size). Sigue el ejemplo
[spudma](https://github.com/ps3dev/PSL1GHT/tree/master/samples/spu/spudma).
El controlador PPU permanece integrado en el juego. No hay PKG de prueba separado.
Por cuatro argumentos recibe dos direcciones, un testigo y una máscara. Lee
128 bytes, transforma 31 palabras y devuelve la línea por DMA. El grupo se
destruye antes de iniciar el servicio persistente. Círculo omite ambas etapas.

- PROBE indica que el testigo no llegó en dos segundos. No separa una salida temprana de un error de DMA.
- GETPUT indica que llegó el testigo pero el contenido no coincide.
- BOOT/LS indica que venció el plazo del escalador después de la prueba y falló la consulta posterior.
- RUN exige una finalización del servicio. Registrar también DMA, ticks y tiempos de espera.

[sys_spu_thread_read_ls](https://github.com/RPCS3/rpcs3/blob/master/rpcs3/Emu/Cell/lv2/sys_spu.cpp)
comprueba el estado del grupo y puede devolver CELL_ESTAT. La consulta anterior
a 0x30000 con tamaño 4 está alineada. El error 8001000F por sí solo no identifica la causa
de la ausencia de respuesta. El código consultado es de la rama principal, no una reproducción del build 20816.

## Imagen y hardware

El compositor de actores combina cuatro profundidades por vector y conserva la
prioridad de la escena en empates. El rasterizador evita divisiones para mitades
de triángulo sin centros de píxel. No cambia la resolución ni el contenido.
La [matriz de controladores de RPCS3](https://github.com/RPCS3/rpcs3/wiki/Graphics-Driver-Issues)
sitúa las Intel HD 2000–6000 fuera del soporte de Windows. No identifica qué
shader falla en esa HD 5500 ni predice el resultado en RSX físico. Sin cambios
en geometría residente, materiales, reparto de hilos o interfaz.

compare_dom.py usa las capturas web conservadas del 30 de diciembre y el
framebuffer de PC. El error absoluto medio RGB en escala 0–255 es 53,922
en Lobby, 35,286 en Tienda, 66,038 en Pase y 50,605 en Vestidor. No se
sincronizaron la animación y el estado de cuenta del navegador con cada toma.
No se acredita equivalencia visual. Se mantienen 41/56 sistemas.

## Paquetes

FULL 72 636 656 bytes, SHA-256 c859af82079944e6b1f55f95c07d6361ab9ff053bac308ebe89a79661fe08f8b

PATCH 2 238 288 bytes, SHA-256 3399804f07a0b2a1dfffc8a56b745ad3bd5bb7af9128e5964452e1d9de171023

Se reprodujo el FULL 01.15 del escritorio byte a byte. La superposición de
PATCH coincide en los 16 archivos del FULL. Solo cambian PARAM.SFO y
USRDIR/EBOOT.BIN. release.py extrajo ambos reempaquetados antes de finalizar,
comparó el contenido y comprobó la identidad binaria tras la finalización.
No se probó una instalación en consola.

## Reproducción en Windows

Desde tres-caidas-ps3 con los recursos y las herramientas de la versión base.
Conservar build/pkg de 01.15 como build/retained116 antes de generar los paquetes.

```
mingw32-make test "HOST_CXX=g++ -static"
python tests/bench116.py
python tests/views116.py
python tests/session.py --base115
python tests/session.py
python tests/compare116.py
python build_vm.py <SDK> --no-publish > build/q116.log
python tests/overlay116.py build/retained116 <SDK> <FULL-01.15>
python tests/release.py build/q116.log --sdk <SDK>
```

## Resultados Windows MinGW

Pasó make test con enlace estático (la carga dinámica de geometry_test había
fallado en Windows). Incluye 420 casos con 8649 valores frente al HTML.
Se completaron 35 arranques de mapa y modo. Coincidieron los hashes FNV
de 140 cuadros de tres luchadores y ocho vistas de cuenta. También coincidieron
los bytes de cuatro vistas y el SHA-256 de 28 imágenes de sala.

Medianas en microsegundos. compare116 ejecuta 115, 116, 116, 115.
Las columnas de combate indican versión, mapa, muestras, preparación,
entorno, público, transición a actores, actores, HUD, escalado y total.
Cuatro mapas empeoran y tres mejoran. El 2 sube de 10,19 a 12,63 ms.
Las capturas individuales incluyen preparación de escena con solo dos muestras
por versión. No son medidas de régimen estable. views116 mide por separado
escenas sintéticas y muestra un coste mayor de raster en las cuatro vistas.
No se acredita una aceleración general.

### compare116

```
115 ../shot-free.bgra 2 5122.0
115 ../shot-gold.bgra 2 7737.0
115 ../shot-last.bgra 2 5253.0
115 ../shot-locked.bgra 2 4469.0
115 ../shot-misiones.bgra 2 4453.0
115 ../shot-pase-recompensa.bgra 2 5400.5
115 ../shot-vestidor-trajes.bgra 2 38091.5
115 ../shot-vestidor.bgra 2 51716.0
115 lobby 6 15703.0
115 shop2D 24 11880.0
115 0 40 57.5 3839.0 5680.0 50.0 4774.0 470.5 471.0 17011.5
115 1 40 47.5 4839.0 768.5 79.0 4947.5 485.5 484.0 12024.0
115 2 40 48.5 3847.0 1463.0 43.5 4463.5 501.5 514.5 10189.0
115 3 40 46.0 4939.0 1542.0 48.0 4928.5 476.0 493.0 12875.0
115 4 40 48.0 3151.0 3159.0 41.5 4981.5 454.0 471.0 12897.0
115 5 40 42.0 5084.5 1084.0 39.0 4921.0 454.5 466.5 12169.0
115 6 40 51.0 6083.5 1439.5 43.5 4860.5 465.0 473.5 13785.0
116 ../shot-free.bgra 2 7157.5
116 ../shot-gold.bgra 2 7615.0
116 ../shot-last.bgra 2 4370.0
116 ../shot-locked.bgra 2 5605.5
116 ../shot-misiones.bgra 2 4230.5
116 ../shot-pase-recompensa.bgra 2 4807.5
116 ../shot-vestidor-trajes.bgra 2 36332.0
116 ../shot-vestidor.bgra 2 47380.5
116 lobby 6 15074.5
116 shop2D 24 12249.5
116 0 40 53.5 2859.5 5576.0 46.0 5429.0 461.0 487.0 15276.0
116 1 40 47.0 4936.0 688.0 62.0 4878.5 463.5 476.0 11749.0
116 2 40 49.5 4401.0 1442.5 52.5 5517.5 477.0 491.5 12634.0
116 3 40 45.5 4354.5 1644.5 62.0 5303.5 460.0 463.0 11901.5
116 4 40 42.0 3098.0 3421.0 45.5 5413.5 451.5 469.5 13669.5
116 5 40 42.5 4998.0 1121.0 44.5 5386.0 453.5 468.5 12580.5
116 6 40 51.0 6811.5 1447.0 42.5 4950.0 453.5 477.5 14206.0
```

### room116

```
9ca833f9f74eafd8f0c349603e3b3026ddc1df6b863495dcc1401cdd8e2edc7d
115 map env_us crowd_us
0.0 3212.5 4743.0
1.0 4177.0 331.5
2.0 3183.0 665.5
3.0 3821.5 1666.0
4.0 3195.0 2736.5
5.0 4430.0 1100.5
6.0 5288.5 1461.5
116 map env_us crowd_us
0.0 3222.5 4961.0
1.0 4105.0 331.0
2.0 3184.0 667.5
3.0 3853.0 1663.5
4.0 3031.0 2737.0
5.0 4428.5 1068.0
6.0 5299.0 1474.0
```

### isolated116

```
115 median us (room skin light raster ink UI scale DMA wait env objects crowd transform cull sceneRaster worker body total) 1576.0 652.0 1067.0 3276.5 113.0 154.5 741.5 0.0 0.0 0.0 0.0 0.0 0.0 0.0 0.0 0.0 5156.5 7634.0
116 median us (room skin light raster ink UI scale DMA wait env objects crowd transform cull sceneRaster worker body total) 1581.0 631.5 1031.5 3231.0 135.5 148.5 727.5 0.0 0.0 0.0 0.0 0.0 0.0 0.0 0.0 0.0 5082.5 7534.5
115 lobby triangles room skin light raster ink scale total 132228.0 221.5 1138.5 1654.5 5204.0 186.0 1657.5 10195.5
115 shop triangles room skin light raster ink scale total 132228.0 218.0 1132.5 1636.0 5192.5 162.0 1597.5 10092.5
115 detail triangles room skin light raster ink scale total 48396.0 210.5 635.5 1052.5 3221.0 88.0 1782.0 7000.5
115 game triangles room skin light raster ink scale total 126974.0 219.5 1846.0 882.5 5890.5 668.5 486.0 10085.5
116 lobby triangles room skin light raster ink scale total 132228.0 231.5 1190.0 1740.0 5544.5 172.0 1720.5 10763.0
116 shop triangles room skin light raster ink scale total 132228.0 222.0 1131.0 1660.0 5303.0 149.5 1594.0 10178.5
116 detail triangles room skin light raster ink scale total 48396.0 223.5 677.0 1110.5 3459.5 176.0 1930.0 7628.0
116 game triangles room skin light raster ink scale total 126974.0 225.5 1817.0 860.5 5963.0 672.0 484.0 10055.0
```

