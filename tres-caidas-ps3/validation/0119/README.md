# Tres Caídas PS3 · 01.19

Base de comparación `a9aebc07fa7660124590fd5abe379a4ac25741a3`. Solo se modificó el port PS3. No se ejecutó RPCS3. El objetivo de 60 FPS exige terminar un cuadro en 16,67 ms. No se ha medido esa duración en el destino.

## Diagnóstico del bloqueo

El registro de RPCS3 0.0.44-20820-cf7c9806 identifica TCPS30001 01.18, OpenGL, Intel HD 5500 y GLSL 4.30, compilación 20.19.15.5171. A los 3,818 s se anuncia la recompilación asíncrona por falta de texturas bindless para el intérprete. A los 4,37–4,41 s aparecen errores de compilación y enlace. Los dos grupos SPU se crean después, a los 11,36 s. Por tanto la tarea de público de la SPU no pudo generar esos errores anteriores.

[Reproducción local de los cinco GLSL](gl.txt) con `python tests/gl119.py RUTA_AL_LOG` en un contexto OpenGL independiente. Se recompiló cada fuente original y después una variante aislada. Las variantes son controles de diagnóstico en memoria. El juego distribuye microcódigo RSX y carece de acceso al GLSL generado en el anfitrión.

| Fuente del registro | Correspondencia y evidencia | Resultado |
|---|---|---|
| 5702DB0CC2B347FF.vp | model.vp, posición 0, normal 2, color 3, tres filas de hueso c0–2 y cámara c3–6 | Error sin mensaje |
| 852CAE4C3E818E2B.vp | world.vpo, variante WORLD_SPACE con posición y normal ya transformadas y cámara c0–3 | Error sin mensaje |
| F77E80E0B115EBA2.vp | canvas.vp, posición 0 y UV en 3 hacia TEXCOORD0 | Error sin mensaje |
| 42EC299D55F3FA32.fp | model.fp de 01.18, WPOS, color, normal, vista, rebote y estilo. La línea 453 declara el temporal r8 | Compila al renombrar solo ese identificador |
| CBB820C00970202.fp | canvas.fp, una sola lectura TEX2D(0, tc0.xy). Se declara tex0, TEX_NAME concatena tex e índice, el diagnóstico cita tex00 | Compila al cambiar uniform y uso a la unidad 1 |

En los tres VP, el bloque compartido de lectura de atributos invoca `_select(bits - 65536, bits, sign_check)` con `_select` definido como mix. Convertir los dos operandos a vec4 y devolver ivec4 hizo compilar los tres. También funcionó habilitar GL_EXT_shader_integer_mix en las tres copias. Este código está presente incluso en el cuadrilátero de interfaz sin huesos. El formato F32 elegido por el port no elimina el decodificador general. Las dos rutas de geometría siguen expuestas en esa combinación. No se propone modificar el emulador.

El error de sobrecarga de texture y el de asignación siguen al identificador de sampler inválido. Los fallos de enlace indican etapas sin compilar. El mensaje ROP sobre r0 por sí solo no identifica un comando mal formado. El volcado FIFO al fallar contiene cargas de tres filas por matriz (constantes 0, 1 y 2), invalidaciones y draws indexados de triángulos, coherentes con IndexStream de luchadores. A 11,451 s falla la verificación de la fence en sync.hpp:51. No hay evidencia suficiente para establecer si el fallo de la fence depende causalmente de los programas fallidos. A 45,912 s, tras detenerse los hilos, rpcs3.exe lee 0x68 en el hilo principal y genera 0xC0000005. No identifica un acceso de la PPU a esa dirección.

## Cambios de renderizado

* El selector de iluminación del personaje valía exactamente cero en combate y uno en presentación. Se compilan las dos expresiones por separado para que el compilador elimine cálculos muertos. El FP anterior ocupaba 3.152 bytes de microcódigo y declaraba 9 registros. Los nuevos usan 1.248 y 3.056 bytes, con 6 y 7 registros. Las variantes textiles usan 1.360 y 3.184 bytes. La compilación de distribución rechaza presupuestos mayores que ocho. No se ha observado todavía el GLSL que generará RPCS3 para estos binarios.
* Canvas y Vestidor pasan juntos a TEXUNIT1, con carga, activación, filtro, wrap y desactivación en 1. En canvas.fpo la primera palabra cambia de 9e011700 a 9e011702. TEXCOORD0 sigue llevando UV. El índice de coordenada y el del sampler son independientes.
* En los trajes RSX, ATTR4 transporta los dos pares UV y ATTR5 las máscaras. TEXCOORD4 entrega UV y cobertura. Se selecciona la proyección cilíndrica para los índices 3 y 6, con SKIN_FULL por traje. Una textura 256 × 256 por traje se convierte a RGB lineal de 8 bits y se sube al primer uso. Se aplica alfa antes de la luz y el contorno conserva su FP plano. El filtro es bilineal con repetición. En characters.js el original decide la proyección por fragmento y elige mip por derivadas. Aquí se interpolan coordenadas precomputadas y hay un solo nivel. Revisar uniones y aliasing. Se añaden 3.945.648 bytes de atributos de vestuario para seis modelos y hasta 2.621.440 de patrones antes de alineación. La ruta software mantiene el material anterior.
* La SPU evalúa el frustum de cuatro asientos, calcula el salto por candidato y vuelve a probar los planos superiores con la altura animada. Solapa lecturas de bloques de 64 filas de cuatro asientos mediante dos tags. Se recoge al terminar el agrupamiento de la sala. La PPU compacta en el buffer del flip, conserva orden y prepara la misma animación en el primer cuadro o si no hay acuse válido. El RSX mantiene las 264 esquinas por figura, brazos, orejas, luz, niebla y semitono. El VP pasa de 93 a 43 instrucciones de 16 bytes. En Arena el trabajo de datos DMA sube de 27.648 a 62.176 bytes más el acuse de 128. El área fija de filas sube de 172.032 a 458.752 bytes. El público deja de consumir 336.384 bytes de asientos en VRAM.
* Cuadrado reduce profundidad por grupos de cuatro enteros sin perder precisión de los valores positivos. En páginas planas de cuenta con fondo y flip reutilizables se trasladan solamente las bandas modificadas, incluyendo vecinos del contorno. Se omite el escalado SPU de la franja inferior en esas actualizaciones. Un cuadro idéntico elegible pasa de 2.495.232 bytes centrales a cero. Es un límite calculado, no una medición de bus.

## Comparación reproducible

[Envíos simulados](batch.txt) mediante `python tests/batch119.py`. Misma cámara frameRing de [01.18](../0118/README.md), t=1,2, intensidad 0,7, una onda en origen. Segunda pasada de cielo, ring, losas, escenario y público. Se excluyen luchadores, efectos e interfaz. La ruta sin SPU y el cálculo de SPU simulado producen iguales recuentos. Los bytes son datos dinámicos preparados, no incluyen cabeceras de comandos, la DMA interna de la SPU ni lecturas físicas de memoria. El número de vértices de esta tabla excluye los 144 del cielo.

| Mapa | Asientos | Draws 01.18 con SPU → 01.19 | Vértices 01.18 → 01.19 | Bytes 01.18 → 01.19 |
|---|---:|---:|---:|---:|
| 0 | 1.717 | 39 → 22 | 184.812 → 167.916 | 32.624 → 68.608 |
| 1 | 804 | 27 → 20 | 82.494 → 80.910 | 28.592 → 34.688 |
| 2 | 1.083 | 29 → 20 | 61.515 → 60.459 | 31.728 → 40.384 |
| 3 | 362 | 30 → 20 | 89.052 → 81.924 | 32.624 → 44.352 |
| 4 | 615 | 34 → 21 | 122.712 → 112.944 | 30.896 → 50.496 |
| 5 | 215 | 26 → 20 | 109.548 → 101.628 | 28.656 → 35.968 |
| 6 | 456 | 32 → 21 | 181.488 → 178.320 | 31.472 → 44.480 |

En Arena, 563 espectadores enviados frente a 627 antes. Son 148.632 invocaciones lógicas de vértice de público frente a 165.528. La cifra de instrucciones estáticas del VP por vértices baja de 15.394.104 a 6.391.176. No equivale al tiempo de GPU. El coste de la nueva lectura de CELL, de evaluar sin y exp en SPU y de compactar en PPU puede variar según cámara y máquina.

### Comprobaciones y límites

* `python tests/stands119.py ../original/modulerized` coteja los registros RSXS y 10.000 muestras de salto, brazos y desplazamiento en X e Y con Pv de scenarios.js. Error absoluto máximo 0,000007092 en la implementación C++ ejecutada en PC y expresiones de VP trasladadas a Node. El cilindro del brazo se centra en ±0,5 y altura 1,35 al compensar el origen superior de mesh_taper. En software se escala la fila de salida vertical para los brazos y la horizontal para las orejas. Quedan por contrastar normales y apariencia real.
* `g++ -O2 -std=gnu++11 -Isrc tests/spu113.cpp -o build/spu119.exe` y ejecución del binario. DMA diferida con nueve tamaños hasta 512 filas, 7.612 posiciones, 4.800 mínimos de profundidad y 207.936 píxeles por modo. La sonda y el servicio sí enlazan con PS3DEV. Su texto, datos y BSS suman 4.456 y 172.256 bytes respectivamente. La pila no se incluye.
* `python tests/compare119.py` compara 01.18 con 01.19 en la ruta de software de PC. Coinciden los 96 hashes de ocho vistas repetidas. Difieren los 140 cuadros de combate de siete mapas. Sustituyendo solo crowd.cpp por el anterior vuelven a coincidir los 140. La sesión ejercitó ajustes, 12 entradas de tienda, misiones, editor, ronda, 35 arranques de mapa y modo, 66 retratos, 700 cuadros de sorteo y sustitución de mando. No cubre el hardware gráfico ni persistencia en consola.
* El registro de 01.18 muestra creación de ambos grupos, cierre del primero y una escritura SNR. Eso es coherente con haber superado la sonda y alcanzado el ping, sin acreditar retorno del ping o trabajos de combate. No se ha diagnosticado un bloqueo de SPU independiente del fallo gráfico en esa sesión.

**Equivalencia funcional** según el [inventario](../../EQUIVALENCIA.md), 41 de 56 sistemas completos, 73,2 %. Se mantienen 15 parciales. Hay avances en las filas 31, 43 y 45, pero el conteo no asigna puntos por mejoras parciales. No mide similitud visual.

## Pruebas en destino

1. Instalar FULL por separado o PATCH sobre TCPS30001 01.18. Comprobar 01.19 en pantalla. Anotar versión del emulador, backend y ruta. Usar un arranque independiente por botón. No es necesario cambiar archivos del emulador.
2. Empezar con Círculo. Probar Lobby, desplazamiento por Tienda y Pase, detenerse en una página fija y volver al Lobby. Buscar bandas antiguas, restos de contornos o parpadeo al alternar buffers. Jugar una ronda en Arena y una en Luna.
3. Repetir con Cuadrado. Activar SELECT. Comprobar si aparece RUN o ZRUN, si los trabajos J progresan y si aumentan T o R. Registrar el primer estado y código en caso de retorno a PPU. Comprobar que en pantallas estáticas pueda detenerse el incremento de J.
4. En un destino cuya ruta 3D sea funcional, probar Triángulo y después X. En Intel HD 5500 con OpenGL 20820 existe riesgo de cierre en ambas. Si se ensayan, guardar el registro de cada arranque antes del siguiente. Distinguir mensajes durante la carga inicial de programas y el primer dibujo real. Revisar enlaces, r8, tex00, fence y el primer método RSX afectado.
5. Contrastar trajes 3 y 6 por la costura cilíndrica, 9 y 10 por los datos de temporada, los demás y el traje base. Comparar primer plano, silueta, material al cambiar de luchador, retrato de Vestidor y HUD. Verificar que la textura de una pasada no aparece en otra.
6. Con X comprobar VRUN a partir del segundo cuadro de combate, J creciente y ausencia de reintentos. Girar la cámara, provocar tres impactos sucesivos y comprobar bordes del encuadre y orejas en Luna. Comparar con Triángulo. En los siete mapas revisar sombras, losas, cuerdas y objetos.
7. Para comparar rendimiento, usar la misma ruta, mapa, personajes y cámara en 01.18 y 01.19. Separar arranque y carga inicial. Tomar tres series de 60 s tras 15 s de calentamiento por escenario. Registrar FPS, tiempo de cuadro, picos, esperas y contadores. Separar consola y emulación. Conservar fallos y caídas bajo 60 FPS en el informe.

## Entrega y verificación

PS3DEV en Linux bajo QEMU x86_64. Se comprimió el initramfs y se usó ramfs con 1.344 MiB de RAM de invitado para poder compilar en este equipo. Cg se compiló con rsx-cgc del SDK. El empaquetador del SDK generó ambos PKG. Se verificaron contenido extraído de la reconstrucción, igualdad binaria al finalizar, digest interno, identificador TCPS30001, categoría HG, APP_VER y VERSION 01.19 y BOOTABLE=1.

El árbol conservado de 01.18 reprodujo byte por byte el FULL anterior del escritorio. Tras superponer el PATCH coinciden los 16 archivos del FULL nuevo. Cambian PARAM.SFO y USRDIR/EBOOT.BIN. El PATCH incluye también el icono sin cambios. El FULL anterior medía 72.678.768 bytes. Ningún paquete se incluye en Git.

| Paquete | Bytes | SHA-256 |
|---|---:|---|
| FULL | 72.693.360 | `b074359e6b86d7d72c36dc33cdc896e13878e0c86eac11a900f483df56e2e8a3` |
| PATCH | 2.294.992 | `3d2740eb11b2b942d39a5fece733aaf880f3db4a2a5d8ec43ad9a15332051fad` |
