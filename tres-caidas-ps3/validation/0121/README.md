# Tres Caídas PS3 01.21

Base de main en 48625cc60ec978425ff0ade0a7b9fe38c1bb2aae. FULL independiente y PATCH para TCPS30001 01.20. Compilación cruzada PPU y SPU en QEMU con PSL1GHT. Sin ejecución de RPCS3 ni pruebas en consola.

## Qué se puede afirmar

La PPU ya puede tener cinco trabajos en vuelo. La ruta software de Cuadrado solapa la reducción de profundidad, la animación de espectadores y las pruebas iniciales de cámara. Los mismos cuatro trabajadores de público pueden proyectar luchadores. La ruta X comparte la preparación del público con el renderizador RSX. Círculo sigue disponible como control. No se ha demostrado un aumento de FPS. X y Triángulo conservan riesgo de cierre.

## Distribución y memoria

- Se conserva la sonda de arranque separada. El grupo de servicio solicita cinco hilos de seis inicializados. El primero mantiene profundidad y escalado. Los otros cuatro ejecutan la misma imagen y consumen lotes según disponibilidad. Si falla el arranque, continúa la PPU. No hay redimensionamiento del grupo después del arranque.
- CellQueue tiene un productor PPU. Cada trabajador tiene un ACK de 128 B, entrada de público de 8192 B y salida de 65.536 B. El siguiente lote se asigna al primer trabajador disponible al sondear. Cada señal lleva número y operación. No se sobrescribe una ranura pendiente. Las barreras separan publicación de datos, envío y lectura tras ACK. Se acepta cualquier orden de finalización y se recompone el orden original.
- Un vencimiento retira los trabajos aún activos. Las confirmaciones tardías liberan las ranuras sin publicar datos viejos. Un tamaño DMA incorrecto invalida toda la solicitud. Una señal rechazada deja ese canal apartado. Si no queda capacidad se usa la PPU. No se han provocado excepciones MFC físicas. El servicio anterior conserva sus propios tickets y recuperación.
- Público en filas SIMD de cuatro. Cada lote cubre hasta 64 filas y mueve 256 + 144 × filas B sin contar el ACK. Se guardan posiciones, fases, velocidades, amplitudes y ángulos por mapa. En software se desactivan los planos del kernel para conservar ambas pruebas de proyección originales. Se mantiene la rejilla conservadora de 80 × 60 y los espectadores se dibujan en orden. El movimiento se calcula para todos los asientos, incluso fuera de pantalla. Este coste puede penalizar escenarios con mucha oclusión.
- Luchadores con un hueso de peso unitario por vértice. La PPU compone las 19 matrices y conserva la caché por hueso. Si cambia más de la mitad de los vértices, el productor principal distribuye bloques de hasta 4096. Cada punto de reposo ocupa 16 B con índice óseo. Las seis reservas inmutables suman 3 MiB. Un trabajo transfiere 1280 + 32 × vértices B más ACK. El kernel transforma XYZW en SIMD, aplica el intervalo de profundidad y calcula pantalla y límites de píxel. Alterna dos pares de buffers de 2048 B con tags 0 y 1. Los actores aislados del segundo contexto PPU siguen en CPU para evitar productores concurrentes.
- SPU enlazada con 16.464 B de texto, 816 B de datos y 173.712 B de BSS. El segmento RW empieza en 0x4080 y termina en 0x2EA90. Quedan 5488 B antes de la marca en 0x30000 y 71.024 B hasta 0x40000 contando ese espacio. La pila real queda por medir. Las bandas de escala reservan 89.088 B. El mayor comando del escalador es como máximo 15.360 B, inferior a 16 KiB.
- La salida privada protege la caché de pantalla de escrituras tardías. Se paga una copia intermedia y otra a destino cuando se valida el conjunto. El plazo de 150 ms para lotes es de recuperación y puede exceder ampliamente el objetivo de 16,67 ms. La cola solo admite un conjunto de público o proyección a la vez y se rellena al sondearla. No se ha transferido la rasterización, clipping, iluminación del modelo ni mezcla de contornos a SPU. Una partición de color y Z de 640 × 480 en bandas de 8 filas costaría 40.960 B por banda y 81.920 B para dos, sin índices ni triángulos. No cabe como reserva adicional en esta imagen. Se mantienen las mallas estáticas precalculadas y la instanciación RSX existentes.

## Hallazgos

El contador del escalador coincide con los GET y PUT simulados. En lobby hay 831.744 B de salida, otros 831.744 B de fondo y 742.400 B de fuente. Total 2.405.888 B. Fuera del lobby son 1.284.864 B. Cuatro patrones por modo, 207.936 píxeles por patrón. No se modificó la contabilidad.

El lector RSXS usa símbolos de fin de los binarios para comprobar tamaño real, firma, tipo, alineación, instrucciones, registros y tabla de constantes VP antes de subirlos. Los 17 archivos pasaron junto con pruebas negativas. Se añadieron reglas explícitas para flat.vpo, canvas.vpo y layer.fpo. Los programas model y world usan ATTR0, 2, 3, 4 y 5. Los fragmentos model y fabric usan máscaras de coordenadas 0x0F y 0x1F respectivamente. El README recoge las constantes por dibujo.

gpu_ui_lost antes carecía de asignación. Señala un envío inválido de superficie en gpu_ui y se reinicia en el siguiente envío o cambio de escenario. No detecta una valla nula del emulador. failed queda enclavado porque también protege asignaciones parciales de VRAM y errores del FIFO. Reiniciarlo al borrar poses permitiría reutilizar direcciones no válidas. Tras fallo de inicialización se mantiene la ruta PPU. No hay reconstrucción en caliente de todos los recursos tras un fallo de ejecución.

En la Intel HD 5500, OpenGL 4.4.0 Build 20.19.15.5171, los controles GLSL aislados fallaron con mezcla entera, tex0 expandido como tex00 y r8. Pasaron conversión explícita a float, unidad 1 y temp8. Estos resultados solo caracterizan los fragmentos mínimos en este controlador. No se dispone de trazas de los cierres de 01.20 ni de un diagnóstico de la valla. Se preservan los programas nativos y la ruta de compatibilidad PPU. No se modificó la instalación del emulador.

Hay escalas no uniformes en raíz, piernas y cara. rigid.vp usa cofactores. El núcleo skinnormal_vertex de three.js del original aplica skinMatrix a la normal con w cero antes de la normalMatrix del objeto. model.vp conserva el producto directo del hueso. localDir normaliza la dirección multiplicada por la traspuesta y sigue siendo una aproximación bajo escala anisótropa. No se sustituyó indiscriminadamente por cofactores. Queda por separar y cotejar la transformación de objeto y hueso en poses extremas.

La UI conserva las capas por flip, el atlas y las regiones existentes. font.cpp precalcula el primer y último píxel activo de cada fila. Con las mismas máscaras en PC, 23.079 visitas frente a 64.512 en el conjunto de glifos, con igualdad de framebuffer incluso con recortes. Esto no mide el tiempo total de UI. No hay nueva caché general para canvas ni cambios de diseño.

## Comparación reproducible

La telemetría suministrada corresponde a 01.20. DMA 8 son 8 microsegundos. En RPCS3 con Cuadrado se registraron 128,7 ms de cuadro, 58,921 de escenario y público, 21,663 de rasterización, 15,830 de skinning, 8,314 de UI, 2,003 de iluminación y 1,505 de escalado. Hay intervalos solapados. Círculo dio 10–11 FPS en lobby, 13–15 en vestidor y 7–8 en combate. Falta el perfil equivalente de 01.21.

En PC se ejecutaron cuatro muestras por versión en orden alternado con una cámara fija, 16 cuadros medidos por mapa y una pasada de calentamiento. El kernel de público de 01.21 se simula en serie. Hubo carga concurrente de compilación. Medianas en microsegundos de esta ejecución, sin extrapolación a Cell.

| Mapa | Entorno 01.20 | Entorno 01.21 | Público 01.20 | Público 01.21 |
|---|---:|---:|---:|---:|
| 0 | 5464,5 | 4576,5 | 7631 | 7427 |
| 1 | 6369 | 6444 | 485,5 | 609 |
| 2 | 5059,5 | 4992,5 | 996 | 1160 |
| 3 | 6114,5 | 7365 | 2952,5 | 2546,5 |
| 4 | 5282 | 5466,5 | 4559 | 5615 |
| 5 | 7094 | 9376,5 | 1592 | 1809 |
| 6 | 8592,5 | 9228,5 | 2314 | 3118 |

El público simulado tardó más en cinco de siete mapas. Las 28 imágenes coinciden con 01.20. SHA-256 conjunto 7add2fcd2d8bc650f04453c13e0e92385622adcfb58151a252e2ed7dc1bfe13e. El ensayo de sesión comparó 96 capturas y 140 comprobaciones de combate con y sin los kernels simulados. No representa la aritmética exacta SPU.

## Equivalencia y pruebas

Se mantienen 41/56 completos, 73,2 %. El punto de entrada de referencia es original/modulerized/index.html. Se contrastaron módulos de simulación, presentación, interfaz, escenarios, cierre y la transformación de normales de three.js. No se completó una inspección visual exhaustiva de todos los recursos y módulos. No hay pares de capturas WebGL y PS3 en destino.

- 29 y 31. Los siete mapas y las proyecciones preservaron los resultados de las pruebas del port. Se evaluaron 16.384 saltos con las expresiones de Pv del original traducidas a C++ escalar. Error absoluto máximo 0,0000411571. Faltan sombras, niebla, suelos y deformaciones contrastados en destino.
- 30, 43 y 45. Doce cuadros de contorno inmediato y diferido, máscaras de texto, gestos de detalle, 528 tarjetas y estructura de atributos. Falta comparar materiales, avisos, HUD y partículas con la presentación WebGL.
- 02, 34, 39, 40, 42, 44, 47, 49, 55 y 56 permanecen parciales. Las regresiones incluyen 444 casos con 8841 valores del original, 19 acciones de misiones, cuerdas, caídas, 42 transiciones de escenario del original, 35 arranques mapa/modo, 66 retratos, 700 cuadros de ruleta, ajustes, tienda, mandos, cuenta, PCM y búfer circular. No se acredita paridad audiovisual ni persistencia física.

Desde tres-caidas-ps3, con Python, Pillow, Node, MinGW y el SDK local, ejecutar las pruebas siguientes. La sesión requiere fixtures preparados. Ejecutar los comparadores secuencialmente porque comparten la extracción de la base.

~~~powershell
mingw32-make test ORIGINAL=../original/modulerized "HOST_CXX=g++ -static -pthread"
python tests/rsxs121.py
python tests/pv121.py
python tests/font121.py
node tests/results120.cjs
python tests/gl120.py
python tests/bench121.py
python tests/compare121.py
python -B build_vm.py ../../work --no-publish *> build/final121.log
python tests/release.py build/final121.log --sdk ../../work
python tests/overlay121.py build/base120check/pkg
~~~

Para el último ensayo se conservó antes de compilar el árbol build/pkg de 01.20 y su PKG en build/base120check. La prueba de cola simuló cuatro trabajos, tickets incorrectos, finalización inversa, 24 lotes completados, tres ACK tardíos, tamaño incorrecto y envíos rechazados.

En destino, usar SELECT con el mismo mapa, cámara, rivales y backend. Registrar Círculo y Cuadrado por separado, las esperas, L de tardías, C de lotes completados y E de errores de cola. J sigue contando el servicio de profundidad y escala. Para X y Triángulo hacen falta registros independientes antes de atribuir un cierre al port, al traductor GLSL o al controlador.

## Integridad de la entrega

Se extrajeron los archivos y se reprodujeron ambos PKG byte por byte. La base retenida reproduce el FULL de Escritorio 01.20. El PATCH aplicado sobre esa base coincide con los 16 archivos del FULL 01.21. Cambian PARAM.SFO y USRDIR/EBOOT.BIN. ICON0.PNG es idéntico.

| PKG | Bytes | SHA-256 |
|---|---:|---|
| FULL | 72.711.728 | cecaff302f9c9bec893ce47fcda3c6a7ec2f6e6b8e9c6781ed91aac9e5e73a15 |
| PATCH | 2.313.360 | e138f28d9613068940988a54495ff2ec4370af90b36fb1827e4f95223671187a |
