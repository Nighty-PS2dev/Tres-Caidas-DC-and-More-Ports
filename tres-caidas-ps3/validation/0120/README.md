# Tres Caídas PS3 01.20

Base de main `e38a66de82e1c184ae59be4c915464bc536d4efc`. Título TCPS30001. Cambios limitados al port PS3. No se ejecutó RPCS3 ni se modificó su instalación. No hay mediciones de 01.20 en PS3 ni en el emulador.

## Qué demuestra el bloqueo

La muestra WAIT J1/2 A5 T1 R1 indica que se enviaron dos trabajos, se recogió uno y se agotó la espera del siguiente. El ticket 5 corresponde a escalado de lobby. El volumen de 2.405.888 B coincide exactamente con los DMA del primer lobby. El valor de ticks quedó guardado al recoger **el primer trabajo**. El segundo no dejó una duración medida. Tampoco hay evidencia de pérdida de señal.

El [decrementador de RPCS3](https://github.com/RPCS3/rpcs3/blob/b14e9594b1de845b1e6aa3f944da60d43c299305/rpcs3/Emu/Cell/SPUThread.cpp#L5099) descuenta la base de tiempo cuando no está congelado. En la revisión pública b14e9594, sucesora de cf7c9806, [sys_time.cpp](https://github.com/RPCS3/rpcs3/blob/b14e9594b1de845b1e6aa3f944da60d43c299305/rpcs3/Emu/Cell/lv2/sys_time.cpp#L131) fija 80.000.000 Hz. 79.800.000 aparece comentado. 5.631.690 ticks equivalen a 70,396 ms a 80 MHz o 70,573 ms a 79,8 MHz. Confirmar el valor en cada destino con el campo k de 01.20. No se ha identificado el binario instalado por hash.

El contador SPU empieza después de leer la señal y termina tras completar el kernel y sus DMA, antes de publicar el ACK. No incluye cola ni publicación. Entre la señal y receive la PPU escala 456 filas en compat_safe. Por tanto, para una solicitud hipotética de 70,396 ms, ignorando despacho y publicación, 10 ms previos dejan 60,396 ms de espera y 25 ms dejan 45,396 ms. Solo la primera excede los 50 ms de 01.19. La hipótesis de FreeBuff es compatible con los datos y no queda probada como causa única.

### Servicio y trabajo por cuadro

* Se mantienen un grupo persistente, un trabajo pendiente, una señal, dos tags y la salida privada. Los tres tipos de solicitud comparten reloj de sistema, fecha de envío y recogida. El primer envío admite 500 ms y los posteriores 150 ms **desde el envío**. Son límites de seguridad provisionales, muy superiores al presupuesto de cuadro. El sondeo y la planificación pueden sobrepasarlos.
* Antes, un timeout deshabilitaba el servicio durante la sesión. Ahora la PPU descarta la salida, deja bloqueados el descriptor y la señal hasta ver el ticket exacto, consume el ACK tardío con barrera y vuelve a enviar. Un trabajo que nunca responde queda aislado, sin reinicio forzado. Un error de arranque o de envío sigue deshabilitando la ruta. Los buffers fuente tienen vida estática y pueden cambiar en cuadros posteriores. La salida de un trabajo vencido nunca se usa.
* En fallback se completan 228 filas. Antes se recalculaban 684 después de haber hecho 456. Se evitan 415.872 posiciones de salida repetidas. En combate la PPU expande bloques de 40 a 57 con desplazamientos constantes. Se conserva la malla de muestreo.
* La SPU inicializa máscaras una vez, usa shuffle de cuatro píxeles, reutiliza filas de juego dentro del bloque y calcula el contorno vectorial en la rejilla de origen antes de expandir. El fondo se sigue leyendo a su propia resolución. Persisten 1.284.864 B en juego y 2.405.888 B en lobby, sin contar el ACK de 128 B. El ELF de escala suma 180.208 B de texto, datos y BSS según spu-size.
* El camino opaco de blend.h ya multiplicaba y desplazaba. Solo la mezcla anidada con destino semitransparente requiere tres cocientes variables. En SPU se reemplazan por recíproco entero truncado y una corrección. Para n inferior a 65.536 el error al truncar 65.536/d es inferior a uno tras multiplicar por n y desplazar. Se ensayaron todos los numeradores alcanzables para d de 1 a 255. No conocemos la proporción real de esos píxeles ni sus ciclos en Cell. La división constante por 255 es independiente.
* En escena, las cuatro componentes de clip se calculan juntas con VMX. En distritos estáticos se filtran caras con las normales precalculadas antes de transformar los vértices y se comparte cada transformación entre caras visibles. Xochimilco conserva su movimiento. No se cambian geometría, resolución, número de espectadores ni simulación. Parte del tiempo de transformación diferida pasa a estar fuera del contador muestreado de transformación. Comparar el tiempo total de sala.

## RSX y OpenGL

En el SDK local, ppu/librsx/commands_impl.h reserva count palabras para SetNopCommand. En condiciones normales avanza exactamente dos. En ppu/include/rsx/rsx_function_macros.h la reserva puede retornar sin avanzar cuando falla rsxContextCallback. La escritura retrospectiva de divider podía entonces pisar las dos palabras anteriores. Ahora se comprueba el espacio, se llama al callback solo al necesitarlo y se valida la capacidad antes de escribir el método 0x41fc0 y su argumento. El fallo marca failed y corta el lote nativo. El ensayo inyecta fallo y comprueba dos centinelas, después acepta la recarga y comprueba ambas palabras. No se observó un fallo real de reserva en la sesión del usuario.

[Pruebas OpenGL independientes](gl.txt), Intel HD Graphics 5500, 4.4.0 Build 20.19.15.5171, GLSL 430. Fallan mix entero, r8 y la concatenación del sampler 0 con diagnóstico tex00. Compilan los controles con conversión a float, temp8 y unidad 1. En b14e9594 el [lector de atributos](https://github.com/RPCS3/rpcs3/blob/b14e9594b1de845b1e6aa3f944da60d43c299305/rpcs3/Emu/RSX/Program/GLSLSnippets/RSXProg/RSXVertexFetch.glsl) aún invoca la selección de enteros y [el código común](https://github.com/RPCS3/rpcs3/blob/b14e9594b1de845b1e6aa3f944da60d43c299305/rpcs3/Emu/RSX/Program/GLSLSnippets/RSXProg/RSXProgramCommon.glsl) la define como mix. El port entrega microcódigo RSX. No controla ese GLSL. Se conservan instancias, programas y unidad 1 de 01.19. El [assert de la fence](https://github.com/RPCS3/rpcs3/blob/b14e9594b1de845b1e6aa3f944da60d43c299305/rpcs3/Emu/RSX/GL/glutils/sync.hpp#L51) exige un handle válido. Su relación con el fallo de compilación sigue abierta. No hay una recuperación demostrada de Triángulo.

[Recuento simulado](batch.txt) sin pérdidas en siete mapas con y sin cálculo simulado de visibilidad. Arena mantiene 1.717 asientos, 22 draws y 167.916 vértices residentes enviados. Son recuentos del lote de prueba, sin luchadores ni UI. No acreditan ejecución RSX.

## Comparación y equivalencia

La referencia aportada de 01.19 fue 10–11 FPS en lobby, 14–15 en Vestidor y 7–8 en combate. De 127 ms por cuadro, sala y público representaron 66,535 ms, rasterización 23,594 ms, skinning 13,240 ms e interfaz 6,950 ms. Hay trabajo concurrente. No se deben sumar todos los contadores como fases exclusivas. Llegar a 60 FPS exige 16,67 ms. Ni eliminar por completo la espera de escalado garantiza alcanzar ese presupuesto.

[PC, resultados sin QEMU concurrente](bench.txt). Suma de medianas de escenario y público en microsegundos, cuatro ejecuciones por versión, orden ABBA repetido. Cada ejecución promedia 16 pasos por mapa después de calentar. Sin actores ni interfaz. El compilador del anfitrión ejecuta vectores genéricos, sin emular VMX. Las diferencias pequeñas pueden ser ruido.

| Mapa | 01.19 | 01.20 |
|---|---:|---:|
| 0 | 7190,5 | 7092,5 |
| 1 | 4567,5 | 4411,5 |
| 2 | 3866,5 | 3822,5 |
| 3 | 5456 | 5419,5 |
| 4 | 5749 | 5785 |
| 5 | 5526 | 5395 |
| 6 | 6731,5 | 7079,5 |

Dos mapas empeoraron en esta pasada, especialmente el 6. Los 28 cuadros crudos dieron el mismo SHA-256 en ambas versiones. Por separado, coinciden 96 capturas de interfaz y 140 sumas de cuadros de combate manteniendo el sorteo de apertura de 01.19 solo en el ensayo. El ejecutable distribuido incluye el sorteo nuevo. Se verificaron 10.000 muestras de animación frente a Pv del original con error absoluto máximo 0,0000071 en PC.

**Equivalencia funcional de 41/56 (73,2 %).** Se consultaron index.html, systems/app.js y systems/runtime.js del original modularizado. Los botones cGo, cMode y cOut conducen a revancha, modo y lobby. Se ejecutaron f_ y g0 hasta la transición draw con dependencias simuladas, las 42 parejas de mapas distintos y el umbral de 0,8 s. El port asigna X y Cuadrado al iniciador y conserva START para cualquier mando. Se verificaron ambos destinos con mandos simulados. Se excluye la repetición inmediata también al pedir sorteo manual. Se conserva la selección explícita. El generador y su secuencia difieren del navegador.

Avances parciales en 34, 39, 40 y 43. En 29 se comprobó conservación frente a 01.19. No se acreditan nuevos cierres. Falta contrastar la secuencia completa de premios, los cambios de conexión y las transiciones de presentación. Siguen pendientes el orden de simulación (02), presentación y modelos (30, 31), cámara (42), mezcla (44), materiales (45), tienda (47), persistencia física (49), ajustes (55) y catálogo (56). Véase [inventario](../../EQUIVALENCIA.md).

## Reproducción

Desde tres-caidas-ps3 con los recursos y fixtures existentes, MinGW, Node, Python y el SDK local. El primer comando construye el EBOOT en QEMU y genera los paquetes sin publicarlos. Para comprobar el overlay conservar antes de compilar la carpeta build/pkg de 01.19 en build/retained119/pkg y su FULL junto a ella.

```powershell
python build_vm.py ../../work --no-publish *> build/final120.log
python tests/release.py build/final120.log --sdk ../../work
python tests/overlay120.py build/retained119/pkg ../../work "../../pkgs/Tres Caidas PS3 - FULL - 01.19 - e38a66d.pkg"
g++ -std=gnu++11 -O3 -static -Isrc tests/spu113.cpp -o build/dma120.exe
build/dma120.exe
python tests/probe118.py
python tests/dispatch113.py
python tests/batch119.py
python tests/gl120.py
python tests/stands119.py ../original/modulerized
node tests/results120.cjs
python tests/bench120.py
python tests/compare120.py
python tests/session.py
foreach($choice in 'x','square') {$env:TC_RESULTS=$choice; python tests/session.py --run}
Remove-Item Env:TC_RESULTS
```

El simulador difiere los DMA hasta completar el tag y comprueba los límites, profundidad, nueve tamaños de visibilidad y 207.936 píxeles por banda para ocho combinaciones. Emula el shuffle mediante sus máscaras. La prueba de despacho inyecta fallos de señal y ACK antiguo, dos recuperaciones, 128 trabajos consecutivos y cuatro esperas residuales simuladas con servicio de 70,4 ms. El reloj y LV2 son simulados. No se cronometró Cell. La prueba de sesión cubre además 35 inicios mapa/modo, 66 retratos, 700 cuadros de ruleta y sustitución de mando.

## Entrega y prueba en destino

FULL independiente o PATCH sobre FULL 01.19 de TCPS30001. Se reconstruyó el paquete base conservado y coincidió byte por byte con el del escritorio. Los 16 archivos tras aplicar el overlay coinciden con FULL 01.20. Cambian PARAM.SFO y USRDIR/EBOOT.BIN. Ambos paquetes se extrajeron desde una reconstrucción previa a la finalización, se verificaron los contenidos y al finalizar se obtuvieron exactamente los PKG de entrega.

| Paquete | Bytes | SHA-256 |
|---|---:|---|
| FULL | 72701232 | `c599451481b876fae32605464faf00cb0b44454d3f71749d9340c39af81e4797` |
| PATCH | 2302864 | `7a05a6a783dec516ce276a0e3d157ea1534a77c2ab1d292d519ea3a60fae1cbc` |

1. Comparar inicios independientes con Círculo (referencia PPU) y Cuadrado (SPU). Activar SELECT. Anotar los primeros diez acuses y después 300 cuadros por lobby, Vestidor y combate en mapas 0, 4 y 6. Mantener cámara, jugadores, ajustes y condiciones de calentamiento. Repetir tres veces. Medir FPS, mediana y p95 de cuadro por separado de los contadores medios del panel.
2. Registrar J completados/enviados, A último ACK, T timeouts, R repeticiones, L tardíos drenados. P mide microsegundos antes de recoger, W espera y S servicio según el decrementador. k muestra la frecuencia en kHz. P+W mide hasta observar la finalización, una cota superior si ya había terminado. S no incluye despacho ni publicación. Durante DRAIN S vale cero. El panel solo muestra la última muestra y puede ocultar trabajos intermedios de profundidad. Confirmar que J crece y que después de un retraso L crece y vuelve RUN. Si DRAIN no termina, conservar los contadores y el último ticket.
3. Revisar la frontera entre filas 455 y 456, bordes, fondos, transparencias, sombras y público. Comprobar revancha, cambio de modo, retorno al lobby, sustitución de mando y que los premios no se dupliquen.
4. Probar rutas aceleradas por separado, preferiblemente primero en PS3 física. En Intel OpenGL hay riesgo conocido de cierre. Conservar log completo desde el arranque, hash y fuente del primer programa fallido, hora del primer draw y de la fence. No deducir causalidad de la última excepción. Comparar X y Triángulo sin cambiar simultáneamente backend o controlador.
