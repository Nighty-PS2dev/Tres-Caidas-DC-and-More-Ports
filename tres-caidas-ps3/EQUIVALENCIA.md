# Tres Caídas PS3 · Inventario 01.05

**36 completas de 56 (64,3 %), 20 parciales.** En 5860ae5 había 34 completas
(60,7 %). Las dos altas son los seis festejos (33) y la interacción de las
misiones (52). Las mejoras parciales reciben cero puntos. Se conservan
las columnas históricas y las mismas 56 unidades.

## Evidencia nueva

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

| ID | Alcance y referencia web | 01.03 | 01.04 | 01.05 | Evidencia y diferencias en src/ |
|---|---|---|---|---|---|
| 01 | Generador Si y semillas DT | C | C | C | D sim.cpp, secuencias en em, yv, zT y skStep |
| 02 | Paso uv y orden tm | P | P | P | I main.cpp, 1/120, rotación y pares. Quedan diferencias en el orden de eventos |
| 03 | Inicio gu, mv, OT y pv | C | C | C | I world.cpp y main.cpp, dos o tres luchadores, altura y ajuste al suelo |
| 04 | Carrera, giro, aceleración y fricción BT | C | C | C | D sim.cpp con escenarios. I multiplicador del portador |
| 05 | Salto, margen y búfer de BT | C | C | C | D sim.cpp, 0,1 y 0,12 s |
| 06 | Tope aéreo, recarga y amortiguación BT | C | C | C | H sim.cpp, aire, chile y hielo |
| 07 | Contacto pasivo Yp | C | C | C | D sim.cpp, reparto por masas y velocidad de cierre |
| 08 | Ángulo, protección y máscara de impacto Yp | C | C | C | D sim.cpp, dirección, inv y dashHit |
| 09 | Choque doble y prioridad de silla Yp | C | C | C | D sim.cpp con semillas fijas |
| 10 | Golpe cv, aturdimiento y retroceso | C | C | C | D sim.cpp, fuerza, recarga y consumo |
| 11 | Impulso io y crédito de cinco segundos | C | C | C | D sim.cpp, atribución sin autorrobo |
| 12 | Plancha kT, aplastamiento y onda | C | C | C | H sim.cpp y main.cpp, daño en losas y empuje de piñata |
| 13 | Caída HT y reentrada em | P | P | P | D em y H session.py con tres caídas simultáneas. Falta cotejar estado final y eventos |
| 14 | Puntería, recarga y tiro GT | C | C | C | D world.cpp, tiro inicial. I retícula con mando y seis proyectiles |
| 15 | Arco e impacto de Ir en tm | C | C | C | D world.cpp, vuelo de 0,72 s y radio 1,75 |
| 16 | Suelo no, Rr, Jp y UT | C | C | C | D tiles.cpp, coordenadas cúbicas y seis sondas |
| 17 | Daño _d y transición de losas | C | C | C | H tiles.cpp, dos daños, caída y retorno |
| 18 | Colapso yv, vd y suelo mínimo | C | C | C | D world.cpp, cinco oleadas y tres patrones |
| 19 | Cuerdas, ciclo VT y restauración _v | C | C | C | H world.cpp, 14 restauraciones. I modos sin reaparición |
| 20 | Rebote BT y deformación de cuerdas | P | P | P | I arena.cpp evita trigonometría en segmentos. La deformación sigue con Verlet propio |
| 21 | Objetos Cr, Kp, la, caducidad y recogida | C | C | C | D premios. I world.cpp, cuatro plazas, altura, duración y distribución |
| 22 | Chile, tamal y silla Ds | C | C | C | D/H sim.cpp, masa, caducidad y multiplicadores |
| 23 | Piñatas gv, patada, bote, fusible y zT | C | C | C | D world.cpp, explosión, daño y dos premios |
| 24 | Máscaras de los siete mapas Ln y mu | C | C | C | D tiles.cpp, las 637 decisiones de suelo |
| 25 | Hielo y gravedad lunar en BT e io | C | C | C | D sim.cpp, salto, fricción y empuje |
| 26 | Viento WT y marcas de rocas Fs | C | C | C | H ciclos de mapa. I world.cpp, fases, predicción, caída e impulso |
| 27 | Caminos skNext y persecución skStep | C | C | C | D cemetery.cpp, BFS inversa, esquiva, objetivos y ataque |
| 28 | Pan de muerto PAN y protección io | C | C | C | D cemetery.cpp, caída y consumo. I sim.cpp, protección |
| 29 | Entornos Ev, público y fondos Ln | P | P | P | H crowd.cpp, siete distribuciones Av, paletas, ola y tres ondas Pv. Faltan decorados, tramado y fondos completos |
| 30 | Presentación Uv y SKvis | P | P | P | I props.cpp, silla vinculada al torso. Quedan interpolación, contornos y partículas |
| 31 | Plantel y deformación de seis luchadores | P | P | P | H roster.h y gpu.cpp verifican huesos y LOD. Persisten diferencias de materiales y deformación |
| 32 | Gestos, daño y poses en juego | P | P | P | D fighter.cpp, nueve estados y seis modelos. Quedan gestos de presentación, parpadeo y transiciones visuales |
| 33 | Seis festejos Or | P | P | C | D fighter_party frente a idle y party de characters.js. 6.480 pasos con cadera, capa, cola, cara y diez articulaciones |
| 34 | Rondas Ci, HT, bd y xv | P | P | P | H main.cpp, festejo de ronda y acercamiento. Falta igualar xv y la secuencia final |
| 35 | Contrarreloj Qp y punto de oro | C | C | C | I main.cpp, 1, 2, 3 o 5 min, empate y desempate |
| 36 | Vidas HT y GT | C | C | C | I main.cpp, 3, 5 o 7 vidas y eliminados con jitomates |
| 37 | Cinturón Zt, $p y vv | C | C | C | I main.cpp, posesión, robo, peso y segundos |
| 38 | Infinito, reloj y empate | C | C | C | I main.cpp, fin voluntario con START |
| 39 | Entrada local Kt y asignación de mandos | P | P | P | I main.cpp, sustitución de mando desconectado y cambio X/O. Faltan opciones y pruebas físicas |
| 40 | Lobby, selección de luchador y vista previa | P | P | P | H session.py, selección y texto. Persisten indicadores del fondo fijo |
| 41 | Selección y presentación de mapa Ln | P | P | P | D presentation.h, curva de sorteo, salto y siete destinos. Faltan fotos y zoom de las tarjetas |
| 42 | Seguimiento y encuadres de cámara | S | S | P | D frameRing frente a F3 a 4:3. I seguimiento y cierre. Faltan intro completa, sacudidas y otras cámaras de presentación |
| 43 | Efectos, público, avisos y HUD Rt | P | P | P | H session.py, HUD y tarjetas. I ondas y avisos. Faltan estadísticas y transiciones |
| 44 | Música, mezcla y sonidos It | P | P | P | I audio.cpp, nuevos eventos de sorteo, viento, reloj, silla y público. H PCM. Mezcla y ambientes pendientes |
| 45 | Catálogo Fr, once trajes y aplicación | P | P | P | H roster.h, dos patrones nuevos. El muestreo sigue por vértice |
| 46 | Propiedad, equipar y compras cr, Cm, Ry, Il | C | C | C | H profile.cpp, precios, descuento sobre faltantes y equipo por personaje |
| 47 | Tienda visual y vistas de paquete | S | S | P | H tienda con modelo y festejo, alternancia del paquete Feria. Falta la composición de catálogo original |
| 48 | Economía Cy, qd, t3 y coronas | C | C | C | D profile.cpp, 46 resultados consecutivos |
| 49 | Perfil persistente Ey y zu | P | P | P | H profile.cpp, dos generaciones en USRDIR. Falta prueba de escritura en PS3 |
| 50 | Pase, XP, nivel y límite bpAddXP | C | C | C | D profile.cpp, nivel inicial 3 y máximo 12 |
| 51 | Pistas y 24 premios BP_TIERS y bpGrant | C | C | C | D profile.cpp, monedas, trajes, festejos, títulos y marcos |
| 52 | Misiones BP_QUEST_DEFS y bpBumpQ | P | P | C | D/H account.cpp, ocho tarjetas con +1, reclamación, bloqueo, progreso, XP y contadores. Arte y confeti en 54 |
| 53 | Compra de nivel y Pase Oro | P | C | C | H account.cpp y profile.cpp, 120 y 500 fichas, confirmación y prueba si saldo < 500. Arte en 54 |
| 54 | Navegación, arte, insignias y cobro conjunto bpClaimAll | S | P | P | D 24 cobros dobles, dos pistas, avisos y contador. Faltan ilustraciones y confeti |
| 55 | Ajustes de vídeo, sonido y accesibilidad web | A | A | P | H ajustes de sesión de sonido, movimiento y botones. Faltan persistencia y opciones de vídeo web |
| 56 | Fotos de catálogo, atlas y escenas de presentación | A | A | P | I main.cpp, pose de foto y neutralización en tienda. Faltan atlas, recorte automático y cola asíncrona |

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
