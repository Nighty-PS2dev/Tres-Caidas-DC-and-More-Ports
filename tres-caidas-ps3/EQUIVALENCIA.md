# Tres Caídas PS3 · Inventario 01.21

## 01.21

41/56 completos (73,2 %). En 29 se contrastan 16.384 desplazamientos del shader Pv
y 28 imágenes de los siete mapas contra el port anterior. En 31 se verifica
la proyección por hueso en la simulación de la ruta Cell. En 43 se comparan
las composiciones de texto con recorte. Las pruebas de materiales de 45
cubren los atributos del binario RSXS, sin verificar iluminación final.
No se cierra ningún sistema con una comparación que solo use el port de referencia.
Véase el [informe](validation/0121/README.md).

## 01.20

41/56 completos (73,2 %). Se mantienen 15 parciales. En 34, 39, 40 y 43
se amplía el cierre de partida. El iniciador puede pedir revancha con X o
cambiar modo con Cuadrado cuando aparece el panel. START vuelve al lobby.
El sorteo evita repetir mapa. La prueba del original cubre las 42 parejas de
mapas distintos y el umbral de 0,8 s. En el port se ensayan ambos destinos
con mando simulado. Falta cotejar cierre, premios, cambios de conexión y
secuencia audiovisual completos. En 29 se comprueba la conservación del
escenario y público de 01.19, sin acreditar equivalencia visual con la web.
[Informe y alcance por sistema](validation/0120/README.md).

## 01.19

41/56 (73,2 %), 15 parciales. En 31 y 45 hay muestreo por fragmento
en RSX con las dos proyecciones UV de dress.bin. La proyección de origen
por fragmento, el nivel de mip y la inspección visual siguen pendientes.
En 43 se cotejó la animación del público y se ajustaron los brazos y las
orejas. Faltan efectos y avisos. Ninguna fila recibe crédito parcial.
[Pruebas 01.19](validation/0119/README.md).

## 01.18

Se mantienen 41 de 56 sistemas acreditados. La ruta RSX amplía el
encuadre de combate y mueve materiales de sala y animación de público
a shaders. Se han contrastado fórmulas de Pv y lotes de siete mapas.
Falta comprobar los píxeles de la ruta acelerada, las transiciones y
el resto de los efectos. [Evidencias y límites](validation/0118/README.md).


01.17 mantiene 41/56. La fila 42 incorpora impulsos de cámara y ajuste temporal de entrada y cierre. Se compararon 180 desplazamientos con el original. Siguen pendientes las cámaras de presentación y eventos adicionales. [Validación 01.17](validation/0117/README.md).

01.16 conserva 41/56 (73,2 %). [Pruebas y resultados](validation/0116/README.md).

**41 de 56 unidades funcionales completas (73,2 %), 15 parciales.**

## Cambio 01.15 sobre 0d381dc

La fila 29 conserva la población, los movimientos y los materiales de
01.14. Se reutilizan las transformaciones de las extremidades y la
profundidad del escenario. La comparación con el port anterior no
acredita por sí sola paridad con el motor web. No se reclasifican filas.
Continúan pendientes las interfaces panorámicas y el cierre de las
15 unidades parciales. [Validación](validation/0115/README.md).

## Cambio 01.14 sobre 10fa51e

La fila 34 avanza con el contraste de las cinco configuraciones Ci,
la espera de 3,3 s entre rondas y el festejo en suelo tras 0,9 s.
La sesión fuerza tres caídas simultáneas y comprueba el reinicio
con una victoria acumulada. Siguen pendientes la secuencia final
de resultados y la temporización completa de entrada y salida.
La fila 29 cambia el procesamiento del público sin alterar su imagen.
Se conserva el recuento anterior. [Mediciones](validation/0114/README.md).

## Cambio 01.13 sobre 9e5dc28

Solo se acredita la fila 32. Se retiró el encogimiento artificial al recibir
un golpe. La protección de reentrada sigue usando la visibilidad de loop.js.
Se compararon los diez grupos de rotación, cadera, escala, giro, cola,
apertura de ojos, ceja, mandíbula y temporizadores de parpadeo con gm.update,
apply y face. Para cada luchador se encadenaron 144 pares ordenados de
doce condiciones, incluidos caída por altura, rebote tras aplastamiento,
silla, aturdimiento y retroceso. En 1.728 pasos adicionales hubo 70 con
parpadeo activo. Se inyectó la misma serie aleatoria en la referencia.
La fila cubre el controlador de poses en juego. Los materiales y la
deformación fina siguen en 31 y la presentación de objetos en 30.

El Lobby panorámico, la caché de tarjetas, la iluminación y la nueva opción
SPU no suman filas completas. [Ensayos y límites](validation/0113/README.md).

## Punto de partida histórico

La base PS3 es 307df59, con 36 de 56. Las altas son 13, 20, 41 y 54.
Se conserva el peso original de cada fila. La cifra describe la cobertura
de la matriz. Quedan pendientes la fidelidad visual y el rendimiento
en consola. No se ejecutó RPCS3.

## Continuidad 01.11 sobre 727e43d

Las filas 31, 40, 45 y 47 conservan su estado parcial. La ruta PPU
aplica iluminación superior y contorno direccional a las presentaciones.
El Vestidor reparte controles y catálogo por los dos bordes seguros.
Quedan el material por fragmento, otras proporciones, la presentación
del trío y las diferencias de las demás pantallas. [Pruebas](validation/0111/README.md).

## Continuidad 01.10 sobre 60e556d

Se mantienen las 16 parciales. Las filas 31, 40 y 45 avanzan con la
iluminación del modelo, el escenario panorámico del Vestidor y los retratos
sin pérdida. Faltan materiales por fragmento en PPU, navegación local y
transiciones. El cambio de almacenamiento no añade funciones al catálogo.
Véanse las [pruebas 01.10](validation/0110/README.md).

## Continuidad 01.09 sobre a825026

La fila 40 avanza y sigue parcial. El porcentaje se mantiene. Se conserva
la Tienda 01.07 y el Pase y Misiones 01.08.

- De presentation.yE proceden los 8.448 triángulos de taquillas, máscaras,
  botas y mobiliario. El cartel xE y las tres plantillas ME se aplican a
  superficies 3D. El papel tiene dos tiras de nueve elementos con movimiento.
  La alfombra RSX incorpora las franjas y los flecos de Yv. Faltan los
  retratos pequeños de taquilla, las sombras proyectadas y partes del podio.
- Las funciones modulares By, Fg, k3 y ky generan las capas de 528 tarjetas
  durante la extracción. C++ elige por luchador, traje y pose. Los retratos
  son imágenes precalculadas. El luchador principal conserva el rig nativo.
  Queda adaptar la interfaz a otras relaciones de aspecto, las fuentes,
  las transiciones y el recorte interno del catálogo.
- El contorno compartido usa los índices del cuerpo y la expansión de 0,028
  de geometry.wi. La PPU prueba profundidad sin escribirla en esa pasada.
  El shader de modelo incorpora la trama de qT, brillo de exponente 26,
  rebote, contraluz y conversión sRGB. La luz directa sigue dependiendo de
  una dirección fija. Faltan el muestreo de patrón por fragmento, las
  sombras de Three.js y comprobar los artefactos en hardware.
- El lote dinámico de la sala midió 8.418 vértices, 269.376 bytes sin
  desbordamientos. La geometría fija ocupa 811.008 bytes en RSX y se carga
  una vez. La caché por búfer evita limpiar y componer 1.228.800 bytes de
  interfaz en fotogramas estables. La textura sigue leyéndose desde memoria
  Cell. Los shaders y la malla completa del contorno pueden aumentar el
  coste gráfico. No se ha medido el tiempo de RSX, la DMA ni los FPS.
- [Comparación y condiciones](validation/0109/README.md). Las pruebas de host
  cubrieron 444 casos, 8.841 valores, 19 acciones de misiones, 35 arranques
  de mapa y modo, 66 retratos, 700 fotogramas de ruleta y las 528 tarjetas.
  Compilar los programas RSX no acredita su ejecución.

### Paquetes 01.09

QEMU, PS3DEV y PSL1GHT generaron el EBOOT. La compilación avisó de una
función box sin uso en dressing.inc. El reempaquetado de la base 01.08
coincidió byte a byte con el FULL publicado a825026. La superposición de
PATCH produjo los mismos 15 archivos que FULL 01.09. Cambiaron PARAM.SFO
y USRDIR/EBOOT.BIN y se añadió USRDIR/vest.bin. Es una validación de
archivos y metadatos. Falta probar la instalación y el arranque.

## Continuidad 01.08 sobre la versión 01.07

- `make test` (que ahora ejecuta `input_test.exe` y `account_test.exe`), la
  ejecución explícita de `./build/account_test.exe` y `python3 tests/session.py`
  terminaron con código 0 en la revisión actual. `tests/input.cpp` también
  comprueba cada campo de botones y la máscara combinada con una estructura fake.
- Las 24 recompensas se cotejaron con `battle-pass.json` y `catalog.json`. Las
  pruebas de `tests/account.cpp` comprueban los identificadores de traje/festejo,
  los títulos y marcos, el destino de equipación en un luchador distinto del
  inicial y la repetición de `progress.Cm` para un artículo ya equipado.
- `Círculo` en el Vestidor vuelve de una categoría a las categorías y sólo una
  segunda pulsación sale al lobby. La navegación del Pase modifica nivel y pista,
  pero no cambia `passCast`; Triángulo es el cambio explícito de luchador de prueba.
- La cruceta horizontal en las categorías y el recorrido legado del Vestidor no
  cambian `dressChar`. `tests/account.cpp` también cubre la última fila incompleta
  de Trajes y la persistencia de `passCast` al salir y reabrir el Pase.
- La fila 40 sigue parcial. El Vestidor cuenta con malla procedural,
  cámara de 30°, dos programas Cg, tres categorías y navegación de tres
  columnas. Faltan detalles de iluminación, mobiliario, poses y retratos.
- Las filas 50 a 54 conservan su valoración funcional. Se corrigieron el
  desplazamiento hasta la octava misión, el orden del escaparate Oro y las
  marcas de reclamación y bloqueo. La nueva evidencia no completa otra fila.
- Las [comparaciones 640 × 480](validation/0108-native/README.md) miden la
  salida CPU del host. El porcentaje funcional no mide semejanza visual.
  El resultado del shader RSX, el mando físico y los FPS quedan sin verificar.
- Las capturas de Arena se conservan en `validation/0108-host/` y
  `validation/0108-compare-640/`. El informe de Arena describe su commit
  original, previo al trabajo de continuidad.

- El código ea046d4 compiló en QEMU con PS3DEV y PSL1GHT. FULL y PATCH
  01.08 comparten TCPS30001 y el ejecutable. El ensayo estático sobre los
  archivos de preparación de 01.07 reprodujo 14 de 14 archivos del FULL.
  Se registran los hashes en la [validación](validation/0108-native/README.md).

## Evidencia de 01.06

- `tests/falls.cjs` ejecuta HT del módulo simulation. Compara 240 casos,
  12.891 valores y error máximo 0,000000259. Varían modo, número y orden
  de caídas, autoría, punto de oro y posesión. Se cotejan eventos out, back,
  win y belt, reentrada a altura 12 y restauración de una losa en aviso
  sin recuperar una que ya cae. Prueba el controlador de caídas aislado.
- `tests/rope.cjs` ejecuta BT y los métodos de Dv. Compara 30 impactos,
  60 pasos por impacto, extremos y altura de los tubos, desplazamiento
  y velocidad de rebote. 308.040 valores, máximo 0,000001977. El cálculo
  sinusoidal del shader se evalúa en JS sin ejecutar GLSL.
- `tests/interface.cjs` ejecuta bpKeyNav y bpTotalBadge para 960 acciones
  en 12 niveles con y sin Oro. Compara 420 cuadros con qy usando nodos
  de prueba, selección directa, sorteo normal y con sobrepaso. Se comprueban
  escala y, cuando son visibles, desplazamientos de la foto y tira.
  Error máximo de la tira 0,00509 px. No se mide la imagen resultante.
- `tests/session.py` recorre 35 inicios, los 12 artículos y los 34 estados
  de las páginas de pase, misiones y compra. Simula tres caídas simultáneas,
  comprueba una victoria y la reentrada del superviviente. Verifica 66
  retratos no vacíos con centinelas, los límites del atlas y 700 cuadros
  de sorteo. Guarda BGRA de host con compat_safe. Sustituye sonido,
  periféricos, objetos de season.bin y fuente de diagnóstico. La pantalla
  de resultados se fuerza para inspección. Los glifos del atlas sí se dibujan.
- Se repitieron las pruebas de V3 de progreso, simulación y recursos,
  los 444 casos anteriores, 19 acciones de misión, 281.122 valores de
  presentación y las regresiones de combate, PCM, profundidad y geometría.
  En la muestra de siete escenarios el máximo fue 21.752 triángulos
  de escena en La Arena, sin desbordamiento. No es una cota de peor caso.
- El inventario antes y después conserva el SHA-256 de los 197 archivos
  del modular fuera de .git. Se usó el HTML histórico en lectura.

## Arquitectura y procedencia

El contraste con `tres-caidas-dc/src` se hizo en lectura. Como indicio
reproducible, se compararon líneas únicas de 30 bytes o más, recortando
espacios y omitiendo las que empiezan por //, /* o *. En arena.cpp
las coincidencias con arena.c bajan de 78 a 6 y en main.cpp de 186 a 135.
La coincidencia textual por sí sola no establece el origen ni la fidelidad.

| Sistemas modulares cotejados | Decisión para PS3 |
|---|---|
| simulation, modes, loop | Se conserva el paso fijo y la resolución de pares. FallStep desacopla HT de efectos y de cuenta. La rotación termina incluso con victoria. |
| scenarios, geometry | Se reemplaza Verlet por la deformación Dv y los lados de 18 tramos. Se convierten 77.219 caras de seis mallas Ev en 720 bloques espaciales de hasta 140 caras. La Arena usa su geometría propia. Se conservan mesh, math3d y rig compartidos. |
| characters, animation, roster | Se mantienen el rig, poses verificadas y celebraciones. Se corrige la persistencia visual del traje aleatorio CPU al volver al lobby. |
| app, input, runtime | Se mantiene el arranque PSL1GHT y el sondeo de tres mandos. Se separan ajustes de perfil, se restaura la plaza al cancelar y se usa F3 al inicio. |
| renderer, presentation, particles | Se conservan las tres rutas, la proyección y los lotes de mundo. Se mantiene parte de fx y el rasterizador de origen DC. Se descarta la expansión de UI a tramos de color. |
| ui, photos, portraits, draw | Se sustituyen las placas impresas y cartas planas. G3 genera las fotos y Fg los retratos de Rayo antes de empaquetar. La PPU compone sprites, glifos y animación según CSS y estado del mando. |
| progress, battlePass, battlePassView | Se mantienen economía y perfil 103. Se integran catálogo, nombres y descripciones JSON, emblemas originales y selección de nivel y pista. |
| audio | Se conserva el mezclador con código compartido y la salida PS3, sin sustituir la música ni medir la mezcla en hardware. |

El atlas ARGB de 9.746.152 bytes se carga una vez. Las rutas RSX reservan
13 MiB por cuadro en memoria Cell mapeada en lugar de 16. El lienzo ocupa
1.228.800 bytes más cuatro vértices de 16 bytes en la reserva de 2 MiB.
La PPU escribe directamente en la superficie que muestrea canvas.fp.
PPU + DMA usa el mismo compositor antes del escalado y transferencia.
Se mantienen AltiVec en proyección y skinning y mallas locales en VRAM.
Sin perfiles Cell no se trasladó trabajo a SPU. QEMU compila el EBOOT,
pero no prueba su ejecución ni los shaders en RSX.

## Distribución 01.06

`python tests/release.py build/release106.log --sdk ../../work` verifica
TCPS30001, HG, BOOTABLE y ambas versiones SFO, el listado, la extracción
y la reproducción byte a byte. EBOOT tiene 32 bytes de relleno en PKG.
PATCH superpone PARAM.SFO, ICON0.PNG, EBOOT.BIN, lobby.argb, atlas.bin y
scenery.bin. Requiere 01.05. Los cinco recursos restantes coinciden con
307df59. La superposición en memoria de los archivos del PATCH sobre los recursos de esa revisión coincide con el árbol FULL. No se probó la instalación en hardware.

| Paquete | Bytes | SHA-256 |
|---|---:|---|
| FULL | 34.696.240 | 33b5b28e96f6f76e4dcdc6ba219ba9998132a6b0c31bc8432e07920b4aa79a97 |
| PATCH | 16.661.280 | 95de81939706a57712938d6d606831cc07b684a416530653f68b72a74c861cf0 |

## Inventario histórico 01.05

**36 completas de 56 (64,3 %), 20 parciales.** En 5860ae5 había 34 completas
(60,7 %). Las dos altas son los seis festejos (33) y la interacción de las
misiones (52). Las mejoras parciales reciben cero puntos. Se conservan
las columnas históricas y las mismas 56 unidades.

## Evidencia de 01.05

- En `tests/presentation.cjs` se ejecutan los cuerpos de los métodos de
  characters.js con nodos de prueba. Las seis celebraciones se comparan
  durante 180 pasos para cada uno de los seis personajes. Se comprueban
  30 componentes de rotación, altura de cadera, squash, objetivos suavizados
  de ojos, ceja y mandíbula, y rotación de cola. Incluye intervalos de
  45 ms, giros directos y los cambios de pose de Forzudo. Se usan los tiempos
  acumulados de C++ como entrada. El parpadeo aleatorio no entra en la métrica.
- Otras 1.080 muestras recorren carrera, dash, plancha, golpe, aplastamiento,
  caída, silla y salto. Se comparan 32 encuadres con runtime.F3 y 1.210
  posiciones de ruleta con draw.qy. Total de esta suite, 8.802 filas y
  281.122 valores, error absoluto máximo 0,00004529. Quedan fuera el
  montaje de escenas, el seguimiento con mando y la comparación de píxeles.
- `tests/equivalence.cjs` pasa los 444 casos y 8.841 valores modulares
  previos y compara por separado 19 acciones con los manejadores onclick de
  battlePassView.js. Comprueba progreso, máscara de cobro, nivel, XP y
  desaparición del botón. La prueba de cuenta rechaza cobros duplicados.
- `tests/session.py` compila el flujo de main.cpp en un directorio temporal,
  sustitye mandos y reloj, omite la salida RSX, objetos externos y sonido,
  y comprueba límites de texto con avance de 12 píxeles. Recorre ajustes,
  los 12 artículos, pase, selección, ruleta y 35 inicios de mapa y modo. Al colocar tres luchadores
  debajo del umbral se acredita una sola ronda. Falta comparar la posición
  del superviviente y el orden de eventos con V3.
- Las pruebas de V3 de simulación, progreso y recursos pasaron. El original
  modular se utiliza en lectura. No se ejecutó RPCS3. No hay datos de FPS
  para 01.04 o 01.05.

## Motor 01.05

La auditoría de Nemotron se contrastó con 5860ae5. El lote de escena pasa de
5 a 8 MiB por flip, 87.381 triángulos de 96 bytes. El contador de presupuesto
de caras es informativo. Se cuentan y avisan los excesos de escena y UI.
Las filas idénticas de UI comparten quads y conservan los píxeles de FreeType.
Se prueba un desbordamiento intencional con centinela y siete escenas con
público, arena y losas. La mayor muestra fue La Arena con 20.184 triángulos,
17.472 del público. No es una cota de peor caso. Los personajes RSX utilizan
sus propios índices.

En PPU + DMA se conservan proyecciones por modelo y hueso mientras la matriz
completa siga igual. La iluminación plana se calcula después de descartar
caras traseras y triángulos sin centros de píxel. El rasterizador usa bloques
AltiVec de cuatro profundidades en tramos largos, con extremos escalares.
Se comprueba oclusión del público tras dibujar el ring. Hay recorte homogéneo
en seis planos para triángulos de mallas que cruzan los límites de profundidad.
La prueba de host usa vectores GCC. La compilación PPU incluye -maltivec.
Faltan perfiles en Cell antes de justificar una transferencia a SPU.

En RSX, model.vpo usa ATTR0/2/3 y tres filas fijas por hueso. Los índices
absolutos de cada hueso son independientes para malla completa y LOD,
con reservas alineadas a 128 bytes. Las pruebas cubren los seis modelos,
rangos vacíos e índices inválidos. Aumentan los dibujos por personaje.
En la Intel HD 5500, OpenGL 4.4.0 Build 20.19.15.5171, la prueba mínima
GLSL 430 rechazó mix entero y aceptó operandos flotantes y selección por
componente. Se consulta GL_COMPILE_STATUS. El lector de atributos generado
por RPCS3 queda fuera del programa Cg. Las dos rutas RSX siguen sin validar.

## Referencia y cotejo de partida en 01.04

Se leyó TRESCAIDASACTUALIZADO13 sin modificarlo. tests/inventory.py recorre
197 archivos fuera de .git, incluidos backups, uploads, docs, scripts y tests.
La huella SHA-256 del listado ordenado de 136 archivos de src es
`fccc8e010040966b95772a283d47891b33b94daa6861ecef97cdd196fa8bf749`.
La entrada index.html → src/main.js carga AssetManager, los tres JSON y
runtime/legacy.js. A diferencia del README de fase 1, el arranque declara
fase 2. Hay 22 sistemas, dos módulos core, vendor/three.js y nueve CSS.

El [HTML histórico](../original/tres-caidas.html) tiene SHA-256
`251284424b7c3959d0310e75380ef88d2863ac11283628b49fad093fb297129f`.
La copia V2.9.3 incluida en V3 tiene
`00d626e36389593e8ab1f299dbfa94172ea9c0bb9e4e531298ec9acee92043b9`.
Los bytes coinciden al normalizar CRLF a LF. Los 89 WebP de V3 coinciden
por contenido con ambos HTML. validate_assets.py valida también 4 WOFF2 y
3 SVG. El port conserva sus seis recursos externos de 01.02.

| Sistemas en src/systems de V3 | Evidencia y alcance PS3 |
|---|---|
| simulation, scenarios, modes | 62/63 líneas largas de simulation coinciden tras normalización limitada, incluidas BT, Yp, HT y tm. Cinco modos, siete mapas, 91 losas. Se prueban muestras de reglas y máscaras, sin inferir paridad del bucle. |
| input, loop, runtime, app | La web inyecta dependencias entre módulos. main.cpp conserva el bucle fijo y mandos locales. No se verificó la secuencia entera de eventos. |
| geometry, characters, animation, particles | 14/27 líneas largas de animation coinciden con ambos HTML. characters.party conserva cumbia. Persisten diferencias en gestos, poses, capas y efectos. |
| renderer, draw, presentation | Three.js y sus shaders siguen en la web. El port usa lotes, mallas y proyección propia. Faltan fondos, cámara y público. |
| audio | 11/11 líneas largas coinciden con ambos HTML. El mezclador PS3 conserva diferencias de eventos y ambiente. |
| progress, battlePass, battlePassView, ui | Cy y bpGrant se cotejan con catalog.json y battle-pass.json. Se replican bpClaimAll y la condición de bpOpenModal. El diálogo usa texto en lugar de miniaturas. |
| roster, photos, portraits | Se mantienen fotos asíncronas, atlas y retratos web. Las seis mallas nativas no cubren ese proceso. |

El recuento textual considera líneas de al menos 80 caracteres según
tests/inventory.py. Una discrepancia puede deberse a inyección de dependencias
o formato. No mide equivalencia. Las anclas de la matriz conservan los nombres
del HTML para facilitar el seguimiento en los módulos.

## Motor y compatibilidad en 01.04

- Cruz, PPU + RSX. skinWorld procesa cuatro vértices por grupo con extensiones
  vectoriales GCC y -maltivec en gpu.o. Conserva la cola escalar y el formato
  de 24 bytes. Invalida la caché de vértices RSX tras cambiar el flujo.
- Triángulo, skinning RSX. Conserva los shaders y las 19 matrices. El cambio
  de ruta invalida las poses de ambos buffers. No se verificó ni se da por
  resuelto el error de compilación de mix entero en ciertos controladores.
- Círculo, PPU + DMA. compat_safe copia 204 líneas repetidas fuera del lobby.
  El fondo del lobby requiere muestreo independiente. geometry.cpp verifica
  las dos composiciones píxel a píxel y las transformaciones de seis modelos
  contra la referencia escalar en host. No se ejecutó VMX en hardware.
- No se añadieron trabajos SPU sin un perfil de costes de transferencia.
  120 Hz es el paso lógico. Los 60 FPS siguen como objetivo sin medir.

## Matriz

Cada fila delimita una unidad funcional de igual peso. C indica que se
transcribió el alcance anotado. P indica cobertura parcial, S una adaptación
simplificada y A ausencia. El porcentaje estricto cuenta solo C. No asigna
crédito fraccionario a las otras filas. Es una medida de cobertura del
inventario y no una probabilidad de fidelidad o compatibilidad. D indica
comparación diferencial de muestras, H prueba de host e I revisión de código.
La marca C no acredita todos los casos límite ni ejecución en consola.

| ID | Alcance y referencia web | 01.03 | 01.04 | 01.05 | 01.06 | 01.13 | Evidencia y diferencias en src/ |
|---|---|---|---|---|---|---|---|
| 01 | Generador Si y semillas DT | C | C | C | C | C | D sim.cpp, secuencias en em, yv, zT y skStep |
| 02 | Paso uv y orden tm | P | P | P | P | P | D rotación de BT, caídas y pares. Falta cotejar la secuencia completa de tm con objetos y reloj. |
| 03 | Inicio gu, mv, OT y pv | C | C | C | C | C | I world.cpp y main.cpp, dos o tres luchadores, altura y ajuste al suelo |
| 04 | Carrera, giro, aceleración y fricción BT | C | C | C | C | C | D sim.cpp con escenarios. I multiplicador del portador |
| 05 | Salto, margen y búfer de BT | C | C | C | C | C | D sim.cpp, 0,1 y 0,12 s |
| 06 | Tope aéreo, recarga y amortiguación BT | C | C | C | C | C | H sim.cpp, aire, chile y hielo |
| 07 | Contacto pasivo Yp | C | C | C | C | C | D sim.cpp, reparto por masas y velocidad de cierre |
| 08 | Ángulo, protección y máscara de impacto Yp | C | C | C | C | C | D sim.cpp, dirección, inv y dashHit |
| 09 | Choque doble y prioridad de silla Yp | C | C | C | C | C | D sim.cpp con semillas fijas |
| 10 | Golpe cv, aturdimiento y retroceso | C | C | C | C | C | D sim.cpp, fuerza, recarga y consumo |
| 11 | Impulso io y crédito de cinco segundos | C | C | C | C | C | D sim.cpp, atribución sin autorrobo |
| 12 | Plancha kT, aplastamiento y onda | C | C | C | C | C | H sim.cpp y main.cpp, daño en losas y empuje de piñata |
| 13 | Caída HT y reentrada em | P | P | P | C | C | D falls.h y world.cpp. HT y em en cinco modos, perdedor, ganador, autor, vidas, cinturón, orden y coordenadas de eventos. |
| 14 | Puntería, recarga y tiro GT | C | C | C | C | C | D world.cpp, tiro inicial. I retícula con mando y seis proyectiles |
| 15 | Arco e impacto de Ir en tm | C | C | C | C | C | D world.cpp, vuelo de 0,72 s y radio 1,75 |
| 16 | Suelo no, Rr, Jp y UT | C | C | C | C | C | D tiles.cpp, coordenadas cúbicas y seis sondas |
| 17 | Daño _d y transición de losas | C | C | C | C | C | H tiles.cpp, dos daños, caída y retorno |
| 18 | Colapso yv, vd y suelo mínimo | C | C | C | C | C | D world.cpp, cinco oleadas y tres patrones |
| 19 | Cuerdas, ciclo VT y restauración _v | C | C | C | C | C | H world.cpp, 14 restauraciones. I modos sin reaparición |
| 20 | Rebote BT y deformación de cuerdas | P | P | P | C | C | D sim.cpp y arena.cpp frente a BT, Dv.pluck y Dv.update. Tres lados, tres alturas, aviso, impulso normal y tope. Geometría de 18 segmentos. |
| 21 | Objetos Cr, Kp, la, caducidad y recogida | C | C | C | C | C | D premios. I world.cpp, cuatro plazas, altura, duración y distribución |
| 22 | Chile, tamal y silla Ds | C | C | C | C | C | D/H sim.cpp, masa, caducidad y multiplicadores |
| 23 | Piñatas gv, patada, bote, fusible y zT | C | C | C | C | C | D world.cpp, explosión, daño y dos premios |
| 24 | Máscaras de los siete mapas Ln y mu | C | C | C | C | C | D tiles.cpp, las 637 decisiones de suelo |
| 25 | Hielo y gravedad lunar en BT e io | C | C | C | C | C | D sim.cpp, salto, fricción y empuje |
| 26 | Viento WT y marcas de rocas Fs | C | C | C | C | C | H ciclos de mapa. I world.cpp, fases, predicción, caída e impulso |
| 27 | Caminos skNext y persecución skStep | C | C | C | C | C | D cemetery.cpp, BFS inversa, esquiva, objetivos y ataque |
| 28 | Pan de muerto PAN y protección io | C | C | C | C | C | D cemetery.cpp, caída y consumo. I sim.cpp, protección |
| 29 | Entornos Ev, público y fondos Ln | P | P | P | P | P | H scenery.cpp recupera los seis decorados Ev y movimiento de Xochimilco. Quedan suelo procedural, niebla, sombras y diferencias del público. |
| 30 | Presentación Uv y SKvis | P | P | P | P | P | I props.cpp, silla ligada al torso. Quedan interpolación, SKvis, partículas y contornos. |
| 31 | Plantel y deformación de seis luchadores | P | P | P | P | P | H seis modelos, huesos, LOD y dos rutas de skinning compiladas. Quedan materiales y deformación fina. |
| 32 | Gestos, daño y poses en juego | P | P | P | P | C | D gm.update, apply y face en tests/presentation.cjs. Seis luchadores, 144 pares de transición por luchador y parpadeo con azar compartido. |
| 33 | Seis festejos Or | P | P | C | C | C | D fighter_party frente a idle y party de characters.js. 6.480 pasos con cadera, capa, cola, cara y diez articulaciones |
| 34 | Rondas Ci, HT, bd y xv | P | P | P | P | P | D xv, bd y HT en falls.h. H una sola ronda tras tres caídas. Ci verificado en 01.14. Falta el cierre completo de la partida. |
| 35 | Contrarreloj Qp y punto de oro | C | C | C | C | C | I main.cpp, 1, 2, 3 o 5 min, empate y desempate |
| 36 | Vidas HT y GT | C | C | C | C | C | I main.cpp, 3, 5 o 7 vidas y eliminados con jitomates |
| 37 | Cinturón Zt, $p y vv | C | C | C | C | C | I main.cpp, posesión, robo, peso y segundos |
| 38 | Infinito, reloj y empate | C | C | C | C | C | I main.cpp, fin voluntario con START |
| 39 | Entrada local Kt y asignación de mandos | P | P | P | P | P | H selección, cancelación, tres mandos simulados y sustitución de mando en partida local de dos jugadores. Faltan mandos físicos y opciones de entrada. |
| 40 | Lobby, selección de luchador y vista previa | P | P | P | P | P | H Lobby 1216 × 684 con nivel, avisos, fichas, coronas, placas, vestidor y retratos dinámicos. Quedan transiciones de foco y diferencias de navegación local. |
| 41 | Selección y presentación de mapa Ln | P | P | P | C | C | D draw.qy, 7 fotos G3, selección manual, barajado, salto, encuadre cover, traslación, zoom y fundido. H 700 cuadros. Diferencias de ornamento y resolución. |
| 42 | Seguimiento y encuadres de cámara | S | S | P | P | P | D 32 encuadres F3. I altura de entrada, seguimiento y cierre. Faltan sacudidas y cámaras de presentación. |
| 43 | Efectos, público, avisos y HUD Rt | P | P | P | P | P | H HUD con retratos, reloj, vidas y estadísticas individuales. Quedan avisos y efectos de Rt. |
| 44 | Música, mezcla y sonidos It | P | P | P | P | P | H PCM y controles persistentes. Falta cotejar mezclas, ambientes y sincronización de eventos. |
| 45 | Catálogo Fr, once trajes y aplicación | P | P | P | P | P | H 66 retratos y selección de 11 trajes. I color por vértice en software y textura por fragmento en RSX. Pendientes costuras, mip y validación visual. |
| 46 | Propiedad, equipar y compras cr, Cm, Ry, Il | C | C | C | C | C | H profile.cpp, precios, descuento sobre faltantes y equipo por personaje |
| 47 | Tienda visual y vistas de paquete | S | S | P | P | P | H catálogo de 12 entradas, miniaturas, fichas y vista 3D de traje o festejo. Feria alterna los trajes en un modelo. Falta la escena 3D del trío. |
| 48 | Economía Cy, qd, t3 y coronas | C | C | C | C | C | D profile.cpp, 46 resultados consecutivos |
| 49 | Perfil persistente Ey y zu | P | P | P | P | P | H dos generaciones de perfil sin cambio de esquema. Ajustes en archivo independiente. Sin prueba de escritura en PS3. |
| 50 | Pase, XP, nivel y límite bpAddXP | C | C | C | C | C | D profile.cpp, nivel inicial 3 y máximo 12 |
| 51 | Pistas y 24 premios BP_TIERS y bpGrant | C | C | C | C | C | D profile.cpp, monedas, trajes, festejos, títulos y marcos |
| 52 | Misiones BP_QUEST_DEFS y bpBumpQ | P | P | C | C | C | D/H account.cpp, ocho tarjetas con +1, reclamación, bloqueo, progreso, XP y contadores. Arte y confeti en 54 |
| 53 | Compra de nivel y Pase Oro | P | C | C | C | C | H account.cpp y profile.cpp, 120 y 500 fichas, confirmación y prueba si saldo < 500. Arte en 54 |
| 54 | Navegación, arte, insignias y cobro conjunto bpClaimAll | S | P | P | C | C | D bpKeyNav y bpTotalBadge, 24 cobros conjuntos dobles. H 24 premios, 11 emblemas y dos pistas. Confeti propio. Se acredita alcance funcional, sin comparación de píxeles. |
| 55 | Ajustes de vídeo, sonido y accesibilidad web | A | A | P | P | P | H música, efectos, movimiento, luces y botones guardados. Ruta gráfica por sesión. Faltan controles de mezcla y opciones de vídeo. |
| 56 | Fotos de catálogo, atlas y escenas de presentación | A | A | P | P | P | H atlas de 1.020 regiones, 89 WebP, 7 fotos y 66 retratos. Fg se ejecuta al preparar recursos. No hay cola asíncrona ni recorte dinámico en consola. |

El HTML no expone una acción independiente de agarre en BT, Yp, cv o GT.
Las apariciones textuales de grab están en CSS de cursor y cadenas de datos.
No se añadió esa mecánica. Los luchadores comparten las reglas de BT.
El rival CPU de 01.02 sigue disponible como opción del port. No se identificó
una rutina web equivalente a ese rival. La IA de las calacas sí está en skStep.
Ambos asuntos se excluyen del denominador.

## Reproducción

Desde tres-caidas-ps3, ejecutar `mingw32-make test` con Python, Node y MinGW.
El ejecutable de referencia se lanza en una carpeta temporal. El script
`tests/equivalence.cjs` evalúa en memoria las funciones del HTML sin DOM.
Se contrastan 420 filas y 8.649 valores, con error absoluto menor que 0,0001.
Las filas son 256 contactos, 16 reapariciones, 5 oleadas, 1 explosión,
9 muestras de tiro, 7 mapas, 28 muestras de movimiento, 20 de Panteón,
46 resultados, 24 premios y 8 misiones. Se comprueban aparte el rechazo
de compras duplicadas, el perfil truncado y dos ciclos por mapa.
No se simula una sesión completa con mandos reales ni se mide rendimiento.

Con la carpeta V3 como argumento, ejecutar después de mingw32-make test

```powershell
python -B tests/inventory.py "$src"
node tests/equivalence.cjs "$src"
node tests/presentation.cjs "$src"
node tests/rope.cjs "$src"
node tests/falls.cjs "$src"
node tests/interface.cjs "$src"
python -B tests/session.py
python -B tests/gl430.py --probe
node "$src/tests/simulation.test.mjs"
node "$src/tests/progress.test.mjs"
python -X utf8 -B "$src/tests/validate_assets.py"
```

El diferencial modular usa un contexto aislado con enlaces internos expuestos,
sin DOM y con efectos de presentación simulados. Resultado de 01.04 con V3,
444 casos y 8.841 valores. Añade 24 combinaciones de nivel y Oro con doble
cobro a los 420 casos históricos. tests/account.cpp comprueba el diálogo con
499, 500 y 501 fichas, bloqueo de navegación, guardado y rechazo de duplicados.
tests/release.py coteja listado, SFO, integridad y EBOOT común de FULL y PATCH.

## Paquetes 01.05

Con el listado de esta compilación, `python tests/release.py build/release105.log --sdk "$sdk"`
recreó ambos paquetes, extrajo los ficheros antes de finalizar y comparó cada
uno con el árbol de instalación. Los 32 bytes extra del EBOOT son ceros de
alineación según tools/sfo_pkg/pkg.c. Los dos resultados finalizados fueron
idénticos byte a byte a los generados por build_vm.py. Se verificaron además
el SHA-1 del contenedor, TCPS30001, HG, BOOTABLE, APP_VER y VERSION.
El PATCH contiene EBOOT, PARAM.SFO e icono. Conserva los seis recursos
externos de 5860ae5 y requiere la instalación base. No comprueba la versión
instalada en tiempo de ejecución.

| Paquete | Bytes | SHA-256 |
|---|---:|---|
| FULL | 22.897.952 | 49512f79a2a9dc43e209432879689e3144aaba363a89fcd77a289b6d9060b0b2 |
| PATCH | 2.098.128 | ba9ee21c1285f57c8135042829ed5c85d1a15f7f44fd71096b2e1b27bf7ed244 |

### Corrección de lobby 01.06

Sin cambio de puntuación. Capturas de host a 912 × 684 con el área útil del port frente al navegador modular. Reproducir tras generar la paleta y los recursos habituales con `python cards.py ORIGINAL EDGE --dom`, `python atlas.py ORIGINAL`, `python tests/fixtures.py`, `python tests/session.py` y `python tests/compare_dom.py SALIDA`. El exportador usa index.html y sus nueve hojas de estilo. Extrae componentes, estados e insignias. El compositor C++ controla selección, perfil, mando y entrada de los tres elementos de #star. Los rótulos de mando difieren del teclado.

Error absoluto medio RGB (0–255) de una captura del lobby frente a la misma referencia web, 43,148 antes y 22,425 después. Barra superior 55,643 y 0,072. Cambian el instante de animación, las poses, los materiales y las oclusiones. Las capturas de tienda, pase y vestidor evidencian diferencias estructurales pendientes. No se acredita paridad visual.

El fondo escalado y las capas DOM se reutilizan por revisión. Las rutas RSX omiten la transferencia de interfaz vacía y su borrado redundante. La ruta de software copia filas libres respetando vecinos del contorno. En PC, cuatro tandas alternadas de 180 llamadas a compat_safe sobre el mismo primer plano de lobby dieron medianas de 9,03 y 4,33 ms por llamada, con compilaciones concurrentes. No incluyen simulación, geometría, espera de presentación ni ejecución en consola. El dato comunicado de 6,22 FPS requiere nueva medición en el destino.
