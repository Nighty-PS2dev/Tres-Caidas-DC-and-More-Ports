# Tres Caídas PS3 01.18

El punto de comparación es f483b776785459d947a06085c6f0333f32545dc7. No se inició ni se modificó RPCS3. Sin mediciones en PS3. El objetivo sigue siendo 16,67 ms por cuadro. Las pruebas de Windows, la compilación cruzada en una máquina virtual x86 y el funcionamiento del juego en consola son comprobaciones distintas.

## Elegir la prueba

| Botón al arrancar | Camino inicial |
| --- | --- |
| X | RSX, huesos en GPU y solicitud de SPU para visibilidad |
| Triángulo | RSX, huesos en PPU, sin arrancar SPU |
| Círculo | Respaldo PPU y DMA |
| Cuadrado | PPU con solicitud de SPU para profundidad y escalado |

X y Triángulo intercambian posición respecto de 01.17. SELECT muestra el panel. En una partida con X, a partir del segundo cuadro del mapa, buscar VRUN y contadores J crecientes. El primer cuadro prepara las posiciones. Un fallo de la SPU deja el RSX con todas las gradas. Con Cuadrado se esperan ZRUN o RUN. Al cambiar de ruta dentro de una sesión el servicio ya iniciado persiste. Para aislar las pruebas conviene arrancar de nuevo. En la ruta acelerada, los tiempos de rasterización son envío de comandos desde PPU. El campo de triángulos del panel cuenta los modelos de personajes. Para la sala se usa el banco aparte.

Comprobar primero la silueta, manchas oscuras y articulaciones del trío del Lobby. Después comprobar en Arena la cara superior de las losas, cuerdas, profundidad, límites del encuadre, asiento y brazos al golpear. En el escenario lunar comprobar las orejas. Repetir con Triángulo para separar un fallo de huesos de un fallo de los nuevos shaders. Si el controlador se bloquea al traducir el primer programa, Círculo sigue disponible al reiniciar. No se atribuye el error histórico de mix a una instrucción concreta sin el GLSL generado y el registro del controlador.

## Sala y materiales

En 01.17 r_draw_parts proyectaba las mallas, calculaba normales y luz por cara y expandía los triángulos aceptados a vértices de 32 bytes. Los mapas 2 a 6 mantenían posiciones locales en RSX pero se reconstruía una lista de índices por cámara. r_hidden devuelve falso al usar SceneBatch porque la profundidad del RSX no se encuentra en el zbuf de la PPU. En el camino software la profundidad sí es válida.

En 01.18 la primera utilización empaqueta posición, normal plana y color de cada esquina en 36 bytes. Los distritos 1 a 6 se agrupan por escenario y el mapa 0 usa el ring común. El balanceo del mapa 1 es una transformación del conjunto. Las mallas compartidas de postes, cuerdas, losas, grietas y objetos se suben una vez. Cada instancia añade tres filas de matriz y un tinte en 64 bytes al buffer del flip. Los lotes agrupan por malla. La normal usa cofactores para escalas no uniformes. La prueba de profundidad y el descarte trasero quedan en RSX. Esto evita leer profundidad de vuelta a la PPU. No hay consulta de oclusión previa al vertex shader. Hay que revisar empates de profundidad entre mallas reordenadas y el winding en hardware.

El método NV4097 0x1fc0 selecciona módulo para atributos de malla y división para atributos de instancia. El SDK local antiguo expone la frecuencia en rsxBindVertexArrayAttrib. Para emitir el método se reservan dos palabras con rsxSetNopCommand y se restaura la máscara a cero al terminar. Se usan draws no indexados, inicio cero y grupos contiguos. El periodo es la longitud de la plantilla. Una malla de más de 60.000 vértices se divide en fronteras de triángulo. Referencias de contraste [PSL1GHT](https://github.com/ps3dev/PSL1GHT/blob/master/ppu/librsx/commands_impl.h#L962-L968) y [lectura de frecuencias de RPCS3](https://github.com/RPCS3/rpcs3/blob/master/rpcs3/Emu/RSX/RSXThread.cpp#L78-L118). No se supone soporte de drawInstanced de WebGL.

La plantilla de público conserva 264 vértices por figura. Cada asiento ocupa 64 bytes locales y el bloque de animación ocupa 112 bytes por cuadro. stands.vp y stands.fp aplican la fase individual, ola de potencia 14, tres ondas, brazos, orejas, luz, paleta lineal, semitono, niebla y conversión de color. El original modular en src/systems/scenarios.js, funciones Av y Pv, usa geometría instanciada. El port conserva el generador determinista y las mallas de 01.17. La colocación aleatoria, las normales soldadas, el tamaño del punto y el color final requieren contraste visual.

El combate RSX amplía el campo horizontal con factor 0,75 en la primera fila de proyección y viewport 1216 × 684, centrado en 1280 × 720. El HUD mantiene 912 × 684. Los efectos que pasan por coordenadas de pantalla pueden conservar recortes del encuadre antiguo. La interfaz sigue pintando en CPU con composición de textura en RSX. El trío usa la ruta de rangos de hueso existente sin indexación indirecta de matrices. Se conservan materiales, índices y niveles de detalle de luchadores, ritmo de simulación y recursos.

## Arranque y concurrencia

sysSpuThreadArgument en PSL1GHT tiene cuatro u64. [RPCS3 en su rama pública](https://github.com/RPCS3/rpcs3/blob/master/rpcs3/Emu/Cell/lv2/sys_spu.cpp#L1244-L1247) carga r3 a r6. No se identificó el código exacto de 20816. El [desensamblado de la sonda de 01.17](crt.txt) explica por qué la asignación de r6 en el emulador no basta. En 0x418 crt1 guarda r6 como __ea_local_store. Conserva r3 a r5 en r80 a r82. Después de _init y atexit restaura esos tres y llama a main en 0x478. No garantiza el cuarto argumento. Eso explica la pérdida de la máscara y pone en riesgo la dirección de salida del servicio. No se observó en ejecución la instrucción que dejó el cero.

Ambos ELF reciben en r3 una única dirección. Launch ocupa una línea alineada de 128 bytes. Se comprueban firma, versión, longitud, función, direcciones y suma XOR de los campos. La sonda usa la máscara transferida. La PPU reutiliza el descriptor solo tras unir el primer grupo. Se conservan eco, transformación de prueba, barreras y acuses por ticket. Tamaño text + data + bss según spu-size de 4.456 bytes para probe y 165.656 para scale, sin contar pila de ejecución.

En X la PPU prepara seis planos expandidos por el volumen máximo de animación. La SPU lee en bloques de hasta 12.288 bytes, evalúa cuatro asientos en paralelo y devuelve máscaras. El trabajo se envía al empezar la sala, y se recoge al cerrar la preparación opaca. Los huecos cortos se agrupan para limitar cambios de atributos. La simulación y los 1.717 asientos de Arena se conservan. No se usan resultados del cuadro anterior. En Cuadrado la reducción 8 × 8 se solapa con la selección y animación del público antes de escribir profundidad. El escalado conserva el reparto de franjas. Hay una petición en vuelo y el consumidor aún puede esperar. El servicio no ejecuta skinning.

## Banco de comandos en PC

[Datos completos](batch.txt). Cámara fija frameRing, tiempo 1,2, intensidad 0,7, onda en origen, segunda pasada por mapa. Incluye cielo, ring, losas, distrito y público. Excluye actores, objetos de partida, interfaz y efectos. El banco usa el código de preparación real con llamadas RSX simuladas y el cálculo SIMD compilado para PC. Las cifras de 01.17 incluyen vértices expandidos e índices. Las de 01.18 incluyen cielo, instancias y animación. Son bytes lógicos preparados, sin cabeceras FIFO, constantes comunes, lecturas de caché ni transferencias físicas medidas.

| Mapa | Asientos | Bytes 01.17 | Bytes 01.18 | Draws 01.17 | Draws 01.18 sin / con SIMD | Vértices residentes enviados sin / con SIMD |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| 0 | 1717 | 2043264 | 32624 | 1 | 26 / 39 | 472572 / 184812 |
| 1 | 804 | 846144 | 28592 | 1 | 23 / 27 | 267822 / 82494 |
| 2 | 1083 | 623292 | 31728 | 3 | 24 / 29 | 310467 / 61515 |
| 3 | 362 | 927144 | 32624 | 3 | 21 / 30 | 128916 / 89052 |
| 4 | 615 | 1221048 | 30896 | 3 | 22 / 34 | 194256 / 122712 |
| 5 | 215 | 737940 | 28656 | 3 | 20 / 26 | 128028 / 109548 |
| 6 | 456 | 990084 | 31472 | 3 | 22 / 32 | 244848 / 181488 |

En Arena desaparecen 63.708 escrituras de vértice de la PPU por cuadro y quedan 144 del cielo. El trabajo de visibilidad añade 27.648 bytes DMA de datos y 128 de acuse. El almacenamiento de mallas y asientos de los siete mapas, redondeado por carga a 128 bytes, pasa de 3.945.088 a 8.737.024 bytes de VRAM estimada. No incluye la memoria interna del asignador. Los dos buffers de cuadro mantienen 14 MiB cada uno. Los límites SIMD ocupan 172.032 bytes de memoria principal. El coste de más draws, lectura de instancias en CELL y ejecución de shaders puede compensar parte del ahorro. No se infieren FPS de estos datos.
## Comprobaciones de PC

- [Arranque](crt.txt). La sonda simulada detectó 104 alteraciones de respuesta y once cambios del descriptor. Otra máscara produjo la salida correspondiente. Los seis tamaños de trabajo SIMD comprobaron 6.844 límites, incluidos los extremos de bloque. Se comprobaron 4.800 mínimos de profundidad y 207.936 píxeles por modo de escalado con DMA diferido.
- El comprobador de RSXS verificó los registros de entrada, las constantes de Cg y la separación de literales. Se ejecutaron en Node las expresiones escalares extraídas de Pv y stands.vp para salto, brazos y coordenadas locales de las extremidades. En 10.000 muestras el error máximo en doble precisión fue 8,88 × 10⁻¹⁶. No reproduce la precisión del vertex shader ni compara sus fragmentos.
- Las sesiones de Windows ejercitan 35 arranques de modo y escenario, 66 retratos, 700 cuadros de ruleta, tres mandos simulados y sustitución. Las huellas de 140 cuadros de combate y ocho vistas de cuenta coinciden con 01.17. Las cuatro imágenes de poses fijas coinciden byte a byte. El banco de sala verifica el resumen SHA-256 de 28 imágenes por ejecución. Estos controles usan el camino software.
- Se mantiene la valoración de 41/56. Los avances del público y del encuadre no cierran todos los criterios de las filas parciales. Quedan sin validar en destino los materiales, la interfaz, las cámaras de presentación, los efectos y la equivalencia temporal completa.


## Tiempos de Windows

Medianas en ms con el orden de ejecución invertido en la segunda serie. A corresponde a 01.17 y B a 01.18. Combate con tres luchadores y 40 muestras por mapa y columna, Tienda 2D, Vestidor y Pase con 24 cada una. Lobby usa la vista de trío con 132.228 triángulos y dos ejecuciones de 30 cuadros por versión. El primer intento de sesiones se interrumpió por espacio temporal. Se aislaron las partidas y se compartieron los recursos inmutables por enlaces físicos. Se repitieron los bancos con QEMU cerrado.

| Vista | A en ABBA | B en ABBA | A en BAAB | B en BAAB |
| --- | ---: | ---: | ---: | ---: |
| Mapa 0 | 15,971 | 12,945 | 15,566 | 13,392 |
| Mapa 1 | 10,851 | 9,678 | 14,268 | 9,781 |
| Mapa 2 | 11,449 | 8,938 | 12,861 | 11,265 |
| Mapa 3 | 11,893 | 10,601 | 16,531 | 10,812 |
| Mapa 4 | 11,419 | 11,047 | 16,407 | 11,018 |
| Mapa 5 | 12,760 | 10,809 | 14,444 | 13,057 |
| Mapa 6 | 13,656 | 12,684 | 16,367 | 13,574 |
| Lobby | 12,614 | 12,300 | 14,480 | 13,035 |
| Tienda | 13,302 | 11,623 | 16,262 | 12,363 |
| Vestidor | 9,710 | 12,796 | 8,522 | 10,129 |
| Pase | 4,994 | 6,275 | 3,640 | 3,450 |

[Sesiones ABBA](session.txt) y [BAAB](reverse-session.txt) incluyen por mapa las muestras y tiempos en microsegundos de preparación, entorno, público, transición, actores, HUD, escalado y total. [Vistas ABBA](views.txt) y [BAAB](reverse-views.txt) desglosan triángulos, sala, skinning, luz, rasterización, contorno, escalado y total. [Sala](room.txt) separa entorno y público. Las medianas de fases no se suman.

Los siete mapas de combate completo dieron tiempos inferiores en las dos series de sesión. El banco aislado de sala, con distinta cámara y trabajo, dio tiempos mayores de entorno y público en 0 a 5. En esa ruta de respaldo se separan preparación de poses y rasterización para permitir que la SPU lea profundidad sin escrituras concurrentes. En Windows no hay SPU que amortice el recorrido adicional. Los tiempos aislados tampoco permiten atribuirle el cambio del entorno. No se acredita una mejora general ni se extrapolan estos resultados al camino acelerado.

En Vestidor la mediana inicial empeoró en ambos órdenes. La [repetición larga](vest.txt) invirtió el resultado. En 320 muestras por versión y vista, la mediana pasó de 9,688 a 8,511 ms en la habitación y de 9,483 a 8,343 ms en trajes. Las huellas se mantuvieron. La variación entre ejecuciones supera la diferencia entre versiones. No se confirmó una regresión estable del Vestidor en PC.

## Reproducción

Desde tres-caidas-ps3 con fixtures disponibles, PowerShell, el SDK local en ../../work y la ruta del original modular en $original. Guardar una copia de build/pkg de 01.17 como build/retained118 antes de generar la nueva versión. No ejecutar los bancos de tiempos mientras QEMU esté activo.

~~~powershell
python tests/abi118.py ../../work
python build_vm.py ../../work --no-publish > build/final118.log
python tests/probe118.py
g++ -O2 -std=gnu++11 -Isrc tests/spu113.cpp -o build/spu118.exe
./build/spu118.exe
python tests/stands118.py $original
python tests/bench118.py --compile
python tests/batch118.py
python tests/session.py --base117 --compile
python tests/session.py --compile
python tests/compare118.py
python tests/compare118.py --reverse
python tests/vest118.py
python tests/views118.py
python tests/views118.py --run --reverse
python tests/bench118.py --run
python tests/overlay118.py build/retained118 ../../work $fullAnterior
python tests/release.py build/final118.log --sdk ../../work
~~~

## Paquetes

QEMU x86 ejecutó Linux con PS3DEV y PSL1GHT. rsx-cgc compiló los shaders. Los dos paquetes son TCPS30001, HG, 01.18. Se comprobó la estructura, listado, integridad y extracción del reempaquetado previo a la finalización. Una vez finalizado, cada reempaquetado fue idéntico al PKG correspondiente. El árbol conservado reprodujo el FULL 01.17 b651b07 del escritorio. Aplicar el PATCH sobre esos archivos produce los 16 archivos del FULL 01.18, con cambios solo en PARAM.SFO y USRDIR/EBOOT.BIN. No se instaló en consola.

| PKG | Bytes | SHA-256 |
| --- | ---: | --- |
| FULL | 72678768 | d8d4919d356f187834a6a2bb1219d3edc3a8d992688beeb296903cae0f414b99 |
| PATCH | 2280400 | b5cad2d34686053388e1d2c37f9432fdd9a99d0ef58724da0543203a86fdbd22 |
