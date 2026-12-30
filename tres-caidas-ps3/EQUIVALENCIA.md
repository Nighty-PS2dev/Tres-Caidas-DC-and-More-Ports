# Tres Caídas PS3 · Inventario 01.04

**34 completas de 56 (60,7 %), 18 parciales, 2 simplificadas y 2 ausentes.**
En 778e004 (01.03) había 33 completas (58,9 %). Se conserva el denominador.
La fila 53 pasa de P a C por la compra y prueba de Oro. La 54 pasa de S a P
por el cobro conjunto y avisos. El arte y la composición siguen pendientes.

## Referencia principal y comparación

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

## Motor y compatibilidad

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

| ID | Alcance y referencia web | 01.03 | 01.04 | Evidencia y diferencias en src/ |
|---|---|---|---|---|
| 01 | Generador Si y semillas DT | C | C | D sim.cpp, secuencias en em, yv, zT y skStep |
| 02 | Paso uv y orden tm | P | P | I main.cpp, 1/120, rotación y pares. Quedan diferencias en el orden de eventos |
| 03 | Inicio gu, mv, OT y pv | C | C | I world.cpp y main.cpp, dos o tres luchadores, altura y ajuste al suelo |
| 04 | Carrera, giro, aceleración y fricción BT | C | C | D sim.cpp con escenarios. I multiplicador del portador |
| 05 | Salto, margen y búfer de BT | C | C | D sim.cpp, 0,1 y 0,12 s |
| 06 | Tope aéreo, recarga y amortiguación BT | C | C | H sim.cpp, aire, chile y hielo |
| 07 | Contacto pasivo Yp | C | C | D sim.cpp, reparto por masas y velocidad de cierre |
| 08 | Ángulo, protección y máscara de impacto Yp | C | C | D sim.cpp, dirección, inv y dashHit |
| 09 | Choque doble y prioridad de silla Yp | C | C | D sim.cpp con semillas fijas |
| 10 | Golpe cv, aturdimiento y retroceso | C | C | D sim.cpp, fuerza, recarga y consumo |
| 11 | Impulso io y crédito de cinco segundos | C | C | D sim.cpp, atribución sin autorrobo |
| 12 | Plancha kT, aplastamiento y onda | C | C | H sim.cpp y main.cpp, daño en losas y empuje de piñata |
| 13 | Caída HT y reentrada em | P | P | D world.cpp, nueve candidatos y altura 12. Falta probar el cierre simultáneo |
| 14 | Puntería, recarga y tiro GT | C | C | D world.cpp, tiro inicial. I retícula con mando y seis proyectiles |
| 15 | Arco e impacto de Ir en tm | C | C | D world.cpp, vuelo de 0,72 s y radio 1,75 |
| 16 | Suelo no, Rr, Jp y UT | C | C | D tiles.cpp, coordenadas cúbicas y seis sondas |
| 17 | Daño _d y transición de losas | C | C | H tiles.cpp, dos daños, caída y retorno |
| 18 | Colapso yv, vd y suelo mínimo | C | C | D world.cpp, cinco oleadas y tres patrones |
| 19 | Cuerdas, ciclo VT y restauración _v | C | C | H world.cpp, 14 restauraciones. I modos sin reaparición |
| 20 | Rebote BT y deformación de cuerdas | P | P | I sim.cpp y arena.cpp, física conectada a Verlet del port |
| 21 | Objetos Cr, Kp, la, caducidad y recogida | C | C | D premios. I world.cpp, cuatro plazas, altura, duración y distribución |
| 22 | Chile, tamal y silla Ds | C | C | D/H sim.cpp, masa, caducidad y multiplicadores |
| 23 | Piñatas gv, patada, bote, fusible y zT | C | C | D world.cpp, explosión, daño y dos premios |
| 24 | Máscaras de los siete mapas Ln y mu | C | C | D tiles.cpp, las 637 decisiones de suelo |
| 25 | Hielo y gravedad lunar en BT e io | C | C | D sim.cpp, salto, fricción y empuje |
| 26 | Viento WT y marcas de rocas Fs | C | C | H ciclos de mapa. I world.cpp, fases, predicción, caída e impulso |
| 27 | Caminos skNext y persecución skStep | C | C | D cemetery.cpp, BFS inversa, esquiva, objetivos y ataque |
| 28 | Pan de muerto PAN y protección io | C | C | D cemetery.cpp, caída y consumo. I sim.cpp, protección |
| 29 | Entornos Ev, público y fondos Ln | P | P | I render.cpp y tiles.cpp, paletas y formas. Faltan decorados y público específicos |
| 30 | Presentación Uv y SKvis | P | P | I props.cpp, 14 mallas originales. Faltan contornos, interpolación y parte de las partículas |
| 31 | Plantel y deformación de seis luchadores | P | P | H roster.h, gpu.cpp y compat.cpp, geometría extraída y LOD del port |
| 32 | Gestos, daño y poses en juego | P | P | I fighter.cpp, faltan estados faciales y transiciones |
| 33 | Seis festejos Or | P | P | I fighter.cpp, no se cotejó la secuencia completa |
| 34 | Rondas Ci, HT, bd y xv | P | P | I main.cpp, última caída y objetivos. Falta igualar la transición de victoria |
| 35 | Contrarreloj Qp y punto de oro | C | C | I main.cpp, 1, 2, 3 o 5 min, empate y desempate |
| 36 | Vidas HT y GT | C | C | I main.cpp, 3, 5 o 7 vidas y eliminados con jitomates |
| 37 | Cinturón Zt, $p y vv | C | C | I main.cpp, posesión, robo, peso y segundos |
| 38 | Infinito, reloj y empate | C | C | I main.cpp, fin voluntario con START |
| 39 | Entrada local Kt y asignación de mandos | P | P | I main.cpp, tres mandos. Faltan reasignación y opciones de control |
| 40 | Lobby, selección de luchador y vista previa | P | P | I main.cpp, la imagen base aún contiene indicadores fijos |
| 41 | Selección y presentación de mapa Ln | P | P | I main.cpp, elección manual L1/R1, sin ruleta original |
| 42 | Seguimiento y encuadres de cámara | S | S | I main.cpp, órbita, centro y zoom heredados |
| 43 | Efectos, público, avisos y HUD Rt | P | P | I fx.cpp y main.cpp, faltan transiciones, eventos y estadísticas |
| 44 | Música, mezcla y sonidos It | P | P | H audio.cpp, prueba de conversión PCM. Faltan eventos y variaciones por mapa |
| 45 | Catálogo Fr, once trajes y aplicación | P | P | H roster.h, dos patrones nuevos. El muestreo sigue por vértice |
| 46 | Propiedad, equipar y compras cr, Cm, Ry, Il | C | C | H profile.cpp, precios, descuento sobre faltantes y equipo por personaje |
| 47 | Tienda visual y vistas de paquete | S | S | I account.cpp, lista con coste y compra. Falta la presentación original |
| 48 | Economía Cy, qd, t3 y coronas | C | C | D profile.cpp, 46 resultados consecutivos |
| 49 | Perfil persistente Ey y zu | P | P | H profile.cpp, dos generaciones en USRDIR. Falta prueba de escritura en PS3 |
| 50 | Pase, XP, nivel y límite bpAddXP | C | C | D profile.cpp, nivel inicial 3 y máximo 12 |
| 51 | Pistas y 24 premios BP_TIERS y bpGrant | C | C | D profile.cpp, monedas, trajes, festejos, títulos y marcos |
| 52 | Misiones BP_QUEST_DEFS y bpBumpQ | P | P | D metas y XP. Falta igualar la interacción de las tarjetas |
| 53 | Compra de nivel y Pase Oro | P | C | H account.cpp y profile.cpp, 120 y 500 fichas, confirmación y prueba si saldo < 500. Arte en 54 |
| 54 | Navegación, arte, insignias y cobro conjunto bpClaimAll | S | P | D 24 cobros dobles, dos pistas, avisos y contador. Faltan ilustraciones y confeti |
| 55 | Ajustes de vídeo, sonido y accesibilidad web | A | A | I las tres rutas de vídeo PS3 son propias del port |
| 56 | Fotos de catálogo, atlas y escenas de presentación | A | A | I faltan _startAsyncPhoto, _poseForPhoto y su composición |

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
