# 01.17 frente a 7eca4c8

Compilación de prueba. QEMU x86 ejecutó Linux con PS3DEV. Sin iniciar RPCS3 ni medir PS3 física. El tiempo de 16,67 ms sigue siendo un objetivo.

## Diagnóstico con Cuadrado

En 01.16, A278 era el testigo 0x116. El primer fallo de las 31 palabras provocaba el retorno antes de lanzar el segundo grupo. J0/0, T0, R0, DMA y ticks a cero no indican el resultado de las transferencias de la prueba. En el ensamblador generado con spu-g++ -O3 para probe.cpp de esa versión, tras escribir el comando GET en ch21 se programa máscara 1 y actualización 2, se lee ch24 y después se carga la línea para XOR. No se observó una lectura adelantada en ese código.

La [implementación de RPCS3](https://github.com/RPCS3/rpcs3/blob/master/rpcs3/Emu/Cell/lv2/sys_spu.cpp#L1244-L1247) asigna los argumentos a r3–r6. No se ha verificado el arranque de la revisión 20816. El [ejemplo de PSL1GHT](https://github.com/ps3dev/PSL1GHT/blob/master/samples/spu/spudma/spu/source/main.c) usa cuatro argumentos de 64 bits y separa resultado y aviso.

01.17 conserva el diagnóstico en el juego. El destino de 512 B y la fuente están alineados a 128 B. Cada transferencia usa tag 0 y espera finalización. Hay barreras de compilador para memoria local y de PPU antes del arranque y tras el testigo. El informe se envía al final, con 0x117 (A279). La línea W muestra índice desde cero, EXP y GOT hexadecimales. Se comprueban en orden

- ARGHI y ARGLO, las dos mitades de cada argumento, destino, fuente, testigo y máscara.
- PUT, patrón independiente 504F5400 + i.
- GET, copia de las palabras i + 7. Una anomalía aquí también puede estar en el PUT de retorno.
- XOR, testigo y 31 palabras transformadas con 00000ACE.
- ECHO y DATA, arranque y transformación del servicio persistente. RUN y ZRUN corresponden a trabajos terminados.

PROBE significa ausencia del aviso en dos segundos. No localiza una dirección de destino inválida. Círculo conserva la ruta PPU. No se conoce todavía la palabra incorrecta de 01.16 ni se acredita la corrección en consola.

## Trabajo concurrente

El servicio alterna dos bloques de profundidad de ocho filas. Cada tag protege su entrada y su salida. La lectura siguiente puede solaparse con la reducción actual de mínimos 8×8. Los dos PUT finales se drenan antes del aviso. El tamaño text + data + bss de scale.elf es 143088 B y el del diagnóstico 4160 B. Se mantiene una petición PPU en vuelo. El resultado de profundidad aún bloquea al consumidor.

En el segundo hilo PPU la adquisición atómica evita ejecutar dos veces una tarea si se pierde una señal. Una espera de 50 ms permite reclamar trabajo pendiente. Una tarea ya iniciada conserva sus buffers hasta terminar. No recupera un trabajador colgado durante el cálculo. Sin traza del bloqueo de Lobby se desconoce su origen.

## Imagen

La fila 42 incorpora la atenuación, fase e intensidad de jy y Qi para golpes, silla y explosión de bomba. Se ajustan la aproximación de entrada y el umbral del cierre. La prueba sincronizada compara el desplazamiento, no la escena completa. Quedan eventos y cámaras de presentación.

Corrección a 01.16. La fila HD 2000 a HD 6000 de la [tabla de RPCS3](https://github.com/RPCS3/rpcs3/wiki/Graphics-Driver-Issues) es de AMD. No identifica el fallo GLSL de Intel. El juego compila programas RSX con rsx-cgc. Haría falta el GLSL traducido y el mensaje del controlador para atribuir el fallo. Se mantienen los índices residentes de modelos, los índices dinámicos de distrito en CELL y la caché de poses por buffer de presentación. No se cambian los shaders, el rasterizador, el contenido ni la resolución. Quedan pendientes la reconstrucción RSX y el combate panorámico.

## Reproducción desde tres-caidas-ps3

Con fixtures de PC y recursos disponibles, ejecutar en orden

```powershell
python tests/probe117.py
python tests/worker117.py
python tests/camera117.py $originalModular
g++ -O2 -std=gnu++11 -Isrc tests/spu113.cpp -o build/spu117.exe
./build/spu117.exe
python tests/bench117.py --compile
python tests/session.py --base116 --compile
python tests/session.py --compile
python tests/compare117.py
python tests/views117.py
python tests/bench117.py --run
```

El banco de DMA diferido comprueba los 4800 mínimos y 207936 píxeles por variante de escalado. La prueba de sonda detectó 104 corrupciones individuales y rechazó un destino desalineado. La de semáforos simuló 5000 entregas, incluidas señales perdidas y tardías, con una ejecución por entrega. No simula el planificador de Cell. La comparación de cámara obtuvo un error absoluto máximo de 2,34 × 10⁻⁷ en 180 muestras.

Las sesiones ejercitan 35 arranques de modo y mapa, 66 retratos, 700 cuadros de ruleta, tres mandos simulados y sustitución. Los ocho controles de interfaz coincidieron entre versiones. Cambiaron 133 de 140 imágenes de combate por secuencia con la nueva cámara. Se exige repetibilidad dentro de cada versión. Los hashes por sí solos no acreditan fidelidad visual.

En views117.py se midieron dos series de 30 cuadros tras tres de calentamiento. Los cuatro fotogramas de control con poses fijas coincidieron byte a byte. Lobby conservó 132228 triángulos. La mediana de los promedios subió de 12,009 a 14,240 ms y Tienda de 11,698 a 13,216 ms. Ambos ejecutables de esta prueba sin main.cpp tienen la misma sección .text de 402928 bytes, SHA-256 fb1f67c9e70a90c77d7a953d01726796ee920fd7c588857fa5ec96719037e40e. La variación impide atribuir estos tiempos al cambio de motor. Las ramas de SPU y semáforos PS3 no se ejecutan en PC.

## Paquetes TCPS30001

FULL y PATCH publicados localmente con sufijo b651b07. La extracción del reempaquetado previo a finalización coincidió con staging. Tras finalizarlo se comprobó identidad binaria con cada paquete. La base retenida reprodujo el FULL 01.16 cdbd3f5 del escritorio. La superposición deja los 16 archivos del FULL 01.17 y cambia únicamente PARAM.SFO y USRDIR/EBOOT.BIN. No se realizó una instalación en consola.

```powershell
python build_vm.py ../../work --no-publish > build/q117.log
python tests/overlay117.py build/retained117 ../../work $fullAnterior
python tests/release.py build/q117.log --sdk ../../work
```

## Sesiones de PC

Medianas en ms. A es 01.16 y B es 01.17. Cada columna de combate contiene 40 muestras por escenario con tres luchadores. Las vistas de cuenta tienen 24 muestras por columna. El primer ensayo measure.txt coincidió con la auditoría PKG y queda aparte. clean.txt y reverse.txt invierten el orden sin empaquetado simultáneo.

| Escenario | A en ABBA | B en ABBA | A en BAAB | B en BAAB |
|---|---:|---:|---:|---:|
| 0 | 14.917 | 17.733 | 13.665 | 14.098 |
| 1 | 10.129 | 13.415 | 10.245 | 10.217 |
| 2 | 9.328 | 13.025 | 9.341 | 9.037 |
| 3 | 10.953 | 15.118 | 11.216 | 11.009 |
| 4 | 11.209 | 14.280 | 11.082 | 11.277 |
| 5 | 10.874 | 14.185 | 10.801 | 10.797 |
| 6 | 12.755 | 14.479 | 12.743 | 12.769 |
| shop2D | 13.521 | 12.185 | 14.595 | 11.992 |
| shot-vestidor.bgra | 8.187 | 8.398 | 8.076 | 8.392 |
| shot-pase-recompensa.bgra | 3.420 | 3.420 | 3.378 | 3.365 |

En los registros de sesión, las filas de combate indican versión, mapa, muestras y microsegundos de preparación, entorno, público, transición a actores, actores, HUD, escalado y total. Las medianas de fases no se suman. En views.txt figuran versión, escena, triángulos, sala, skinning, luz, rasterización, contorno, escalado y total. room.txt compara 28 imágenes de entorno por ejecución, con cuatro ejecuciones por versión.

### SHA-256

- FULL 72638896 bytes `2001607d59f08080c86e867c5892aa454d6954243d9560f74eaf0d312f6315a0`
- PATCH 2240528 bytes `9d2694f9c87ebbf2f83e9189b7697898a740111d2c81b0ccc2f440787ac16ab9`

En ABBA los siete escenarios fueron más lentos. En BAAB cambiaron de signo 1, 2, 3 y 5. En 0, 4 y 6 persistió un coste mayor, de 0,433, 0,195 y 0,026 ms en BAAB. No hay evidencia de aceleración general. El cambio de encuadre modifica la carga y se conserva por fidelidad. El banco de PC no ejecuta las optimizaciones específicas de Cell.
