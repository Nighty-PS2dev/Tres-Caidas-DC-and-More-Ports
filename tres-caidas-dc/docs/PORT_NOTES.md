# Notas de port — Tres Caídas (web → Dreamcast)

Referencia principal: `reference/tres-caidas_bundle_completo.js` (bundle des-minificado, 29.685 líneas).
También: `reference/logica_del_juego.js` (cola del bundle desde el fin de Three.js).

## Mapa del bundle (números de línea verificados)

| Línea aprox. | Contenido |
|---|---|
| 1–8656 | Three.js r188 (renderer, materiales, geometrías) |
| 8656 | `window.__THREE__ = "188"` — fin del núcleo de Three.js |
| 19700–20580 | Cola de Three.js + BufferGeometryUtils (`mergeGeometries`) |
| 20650–20740 | Builder de geometría del juego (helpers `we`, `Ge`, `fn`, `Ve`, `ua`, `so` — primitivas) |
| 20737 | **`_t`** — datos de los 6 luchadores (nombre, colores, apodo, grito) |
| 20877 | Modos de juego con reglas en texto ("Casi no hay gravedad: saltos altísimos…") |
| 21535–21587 | Pintado procedural de la textura de la arena (Canvas 2D → hexágono/azotea) |
| 23131 | Pintado del logo (LUCHA LIBRE / TRES CAÍDAS / SIN LÍMITE DE TIEMPO / DOMINGO 7 DE LA NOCHE) |
| 26828+ | Helpers de DOM y wiring del menú |
| 27728 | Selección de luchadores ("Elijan luchador", "Falta otro jugador"…) |
| ~27700+ | API de debug `window.G` (expone `Sim`, `F`, `fx`, `spots`, `cam`, `MAPS`, `startMatch`, `toMenu`…) |

## Los 6 luchadores (de `_t`, línea 20737)

| Luchador | Color principal | Apodo | Grito |
|---|---|---|---|
| AJOLOTE | `#ff4b97` | El remolino de Xochimilco | ¡YUJU! |
| NOPALÓN | `#17a34f` | La espina que no se dobla | ¡AJOA! |
| TECOLOTE | `#2a4be0` | El ojo de la medianoche | ¡UUU! |
| CATRINA | `#8b35d9` | La elegancia eterna | ¡OLÉ! |
| JAGUAR | `#f79a14` | La garra de la selva | ¡GRRRR! |
| TLACUACHE | `#14bdb4` | El muertito mentiroso | ¡TARÁN! |

Colores globales de UI: `#1d0b1f` (fondo), `#f6ead0` (crema), `#ffc213` (amarillo), `#ff7417` (naranja), `#e31266` (fucsia), `#0c6f7c` (teal), `#d8202f` (rojo).

## Cómo está hecho cada sistema → cómo portarlo

### Personajes (el gran hallazgo)
- Cada luchador es un **títere procedural de ~19 "huesos"** (array `this.b`, índices 0–18) montado con primitivas fusionadas (`mergeGeometries`).
- La animación **no es un archivo de animación**: es código (`idle()`, `update()`, `face()`, `party()`) que setea rotaciones por hueso con lerp (`apply()`). Esto es directamente portable a C: matrices jerárquicas por hueso.
- Tiene squash & stretch global (`sq`/`sqv`, `poke()`), rig facial (ojos, cejas, mandíbula) y props: cinturón (cinturón titular, `belt`) y silla (`chair`, cuando un jugador está "fuera").
- Hay **mesh gemelo de contorno** (`this.line`) para el borde estilo cartoon → en DC: shell escalado con culling invertido, o contorno geometrizado.
- Vestuario: `dress(id)` solo cambia **uniforms de color** (`uTo[4]`, `uFull`, `uPat` patrón) → en DC: paleta por vértice o textura 16-bit repintada al vuelo.

### Física / gameplay
- Estado por jugador: `vx, vy, vz, grounded, dashT, slam, knock, stun, flat, out, pu (power-up)`.
- Acciones: `idle/run(vx 6.5)/dash/slam/jump(vy 5)/knock/fly/fall/bounce/kick`.
- Sistema de **tiles del ring** (losas que se rompen/caen: `Nt`, estados, `tilesLeft`) y lógica de victoria (`bd()`, `em()`: el ganador y los "out").
- Modos de juego (`rule:` texto por modo), al menos uno con "casi no hay gravedad".
- Todo con floats → **portable 1:1 a C sin punto fijo** (el SH-4 tiene FPU con vectores fv4).

### Render
- Three.js r188 con toon shading custom (uniforms `uFr`, `uTo`, `uPat`, `uRim` rim-light, `uBC`, `uGh` fantasma), `uTime` global para shaders de arena (ondas) y público.
- Sombras dinámicas PCF → **DC: modifier volumes** (stencil por hardware) o sombras blob.
- Público: shader instanciado con ripple → DC: billboards con sprite batching.
- Partículas (polvo, confetti, pétalos, plumas) con paletas de colores por evento.
- Cámara con zoom/aspect dinámico, portraits renderizados off-screen a Canvas → DC: render-to-texture PVR directo.

### Audio
- WebAudio: osciladores + buffers de ruido, SFX generados en vivo (`$e("jump")`, `boom`, `tick`…).
- DC: horneamos cada SFX a PCM 22 kHz al iniciar (el SH-4 puede sintetizar en carga) o los generamos offline a un romdisk, y reproducimos por AICA.

### Datos / UI
- Texturas pintadas con Canvas 2D (arena, logotipo, patrones de traje) → DC: mini-rasterizador en C (fillRect/arc/polygon) escribiendo VRAM en RGB565/ARGB4444.
- Fuente League Gothic (woff2 en `asset_1.bin` del repo fuente) → DC: extraer glifos a bitmap (incluye `¡`, `Ó`, `Á` — usados en el texto).
- localStorage (monedas, XP, coronas, trajes, config de teclas) → DC: VMU (1–2 bloques).
- Menús HTML/CSS → DC: sistema de menús propio con la misma paleta y layout simplificado.

## Presupuesto Dreamcast

- SH-4 200 MHz (FPU fv4, `fsca` para sin/cos), 16 MB RAM, 8 MB VRAM, AICA 2 MB.
- El juego entero es procedural: cabe en RAM al boot; GD-ROM solo para archivo.
- Texturas 256×256 RGB565 = 128 KB c/u (~60 caben en VRAM junto a buffers).
- Objetivo: 60 fps con 3 luchadores + ring + público; caer a 30 con efectos llenos es aceptable.

## Orden de port propuesto

1. **Fase 0 (hecho)**: toolchain + triángulo PVR + input + FPS.
2. **Fase 1 (hecho)**: motor propio (math/mesh/rig/render), Ajolote + 5 luchadores más con idle() portada del original, arena con cuerdas, sombra blob, squash & stretch, parpadeo.
3. **Fase 2 (hecho)**: gameplay completo — física portada de BT() (g=25, jump=9.2, dash 17 u/s / cut .42 / cd .72, coyote .1, buffers .12), slam con hang .13 → vy -25, losas hexagonales (91, dmg 2 rompe, shake .55s, restauración 3.2s), cuerdas en 3 lados (rebote min 7.5), orillas abiertas con empuje 30, out bajo y=-9, respawn (em()) con inv 2.6, conteo TRES CAÍDAS (goal 3), animador update() completo (run/jump/dash/slam/knock/flat/fly).

### Constantes de física extraídas del original (hv/rv/PT/CT/IT/S3)
| Nombre original | Valor | Significado |
|---|---|---|
| st.g | 25 | gravedad |
| st.jump | 9.2 | impulso de salto |
| st.goal | 3 | caídas para perder (¡Tres Caídas!) |
| CT | 6.7 | velocidad objetivo de carrera |
| IT | 17 | velocidad de dash |
| rv | 0.2 | duración de dash |
| PT | 0.72 | cooldown de dash |
| to | 0.55 | radio de hitbox de empuje |
| LT | -9 | y de caída → out |
| ki | 5 | anillos del hex de losas (91 losas) |
| Us | 8.35 | distancia de cuerdas (GL = Us/sqrt(3)) |
| S3.run.vx | 6.5 | vel de pose run (para blend de anim) |
2. **Fase 1**: GLdc; cámara perspectiva; builder de primitivas en C (port de `we/Ge/fn/Ve/ua`); un luchador quieto e idle con rig de 19 huesos.
3. **Fase 2**: control de 1 jugador + física (run/jump/dash/slam) + tiles del ring.
4. **Fase 3**: 3 mandos simultáneos, knock/slam/out, victoria, sombras modifier.
5. **Fase 4**: arenas pintadas, público, partículas, audio AICA, VMU.
6. **Fase 5**: menús, vestidor, modos de juego, .cdi final.

## FASE 3 — modelos reales (BUILD 10)

El original NO tiene archivos de modelo: los 6 luchadores son 100% código
(`ry[0..5]` en el bundle, línea 25508). Port hecho por extracción directa:

### Rig real (Mt/Ud/BE/kE, líneas 25228–25866)
- `Mt` = mapa de 19 huesos: hip, torso, head, armL/R, legL/R, cape, eyeL/R,
  pupL/R, brow, jaw, earL/R, tail, foreL/R. `Ud` = padres, `BE` = posiciones
  base (8), `kE(i)` extiende a 19 con ojos/cara. `xt=1.42` = altura cabeza,
  `Od=.52` = radio de cabeza chibi.
- Nodos DC (22): root(squash) → hip(.6) → torso(1.02) → head(1.42); ojos/
  pupilas/ceja/jaw/orejas bajo head; armL/R (±.44) → foreL/R → manos;
  legL/R (.5) → pies. L=−x, R=+x (convención del bundle).
- Joints animados = `HE` del original: hip, torso, head, armL, armR, legL,
  legR, cape, foreL, foreR (10). Pose tables = port exacto de update()
  re-enrutado al orden nuevo (old S(1..7) → legL/legR/armR/armL/foreR/foreL/head).

### Geometría (port de Pl/Ll/kE → fighter.c)
- `mesh.c` nuevas primitivas: `mesh_uv_sphere` (we), `mesh_seg_tube` (Hi,
  tubo entre 2 puntos con tapas), `mesh_lathe` (so, revolución de perfil).
  Winding verificado: normal afuera con orden (i,j)(i,j+1)(i+1,j+1)(i+1,j).
- Cuerpo: pelvis en lathe sobre cadera, torso lathe (abs .62–1.16), pectorales
  esfera achatada, tubito axila→cadera, brazo = hombro+tubo+codo+muñeca+
  antebrazo+cuff+guante+3 nudillos+pulgar, pierna = muslo(main)+rodilla+
  media(soft)+bota lathe+cuff+dedito+suela(gt)+3 agujetas.
- Cabeza: bola-mascara lathe centrada (±.445 max), ojos blancos r .16 sobre
  la superficie (ángulos ay.eye por luchador), pupilas r .09, ceja 5 bolitas,
  mejillas soft. Extras por luchador: AJOLOTE boca+lengua+3 agallas/lado con
  frills #ff86b8+manchas; GALLO cresta+pico acc+papada; CHIVO hocico+6 cuernos
  acc; VACA hocico rosa+fosas+2 cuernos+cinturón 12 esferas; AGUILA pico deep
  +capucha 9 bolitas; CARnero cuernos espiral+cola.
- Paletas reales (_t/DressData): AJOLOTE f59fc0/fde7f3/cd6091/ffe8d6,
  GALLO fff3d6/bde3d9/1e8fa0/eee3c8, CHIVO efe6d8/f8f4ec/3a3546/e8d9be,
  VACA f7f1e6/c7cfdd/39394a/2b2320, AGUILA 1b1f26/3c4552/e8c15c/ffe3c2,
  CARnero 4a4e69/c3cadb/28282e/f3d9c0.

### Toon look (aproximación fixed-function)
- `r_draw_outline()`: cada cara TRASERA se dibuja como quad expandido desde
  el pivote de la parte (silueta sobrevive al z-test) → contorno oscuro.
- `Part.tint`: multiplicador RGB por parte (preparado para dress()/uFr→uTo).
- Sombreado: plano por cara 0.60+0.40·lam (ya existente).

### Presupuesto (verificado en host, test 9)
- Segmentation reducida: esferas 8×5 (64 tris), tubos 6 seg, lathes 20–24 seg.
- AJOLOTE 102 partes/4228 caras (el más pesado); resto 3600–3800.
- Mesh más grande 226 verts < MAX_SCRATCH 420. F_PART_COUNT=F_MESH_COUNT=120.
- Contorno agrega ~45% de caras del luchador como quads de 3 verts.

## FASE 3.1 fix — BUILD 11 (streaks + fighter hecho papilla en BUILD 10)

Diagnostico: el BUILD 10 rompia por (a) OPB overflow del TA — ~3000 tris
opacos apilados sobre los mismos tiles del luchador (sintoma canonico:
triangulos estirados negros por toda la pantalla + geometria garbled),
(b) contorno toon que duplicaba los tris, (c) bugs de doble-offset (usaba
coords absolutas del bundle en partes relativas a nodos), (d) pivotes de
rig equivocados (torso .62 y head 1.08 son los pivotes BE reales; 1.42 es
el CENTRO de la bola-cabeza, no el pivote).

Soluciones BUILD 11:
- STRIPS de TA: mesh_uv_sphere/mesh_seg_tube/mesh_lathe emiten strips
  (1 prim por banda, winding convencion GL = GLdc mapea 1:1). Luchador:
  ~2100 tris en ~190 prims (antes 1800 tris en 1800 prims).
- Sombra toon por strip: shade = .66 + .34 * dot(dir(banda->centro), luz).
- Rig verbatim: BIND = BE/kE (head 1.08, fore +-545/.77, jaw por luchador
  de kE: chivo [0,1.30,.50], jaguar [0,1.18,.42], tlacuache [0,1.16,.48],
  resto lr(0,jaw,1)), part_abs() convierte abs -> local del nodo.
- update() VERBATIM (lineas 26090+): set(k) usa slots = huesos Mt; cape
  (7) recibe pose pero no tiene malla; forearms 17/18 = 0 en gameplay;
  grounded: torso (.06+c*.08, ph*.22c, 0), head (-c*.16, -ph*.16c, ph*.05c);
  Euler Rx*Ry*Rz verificado = three.js XYZ del bundle.
- Lu (ojos): socket soft + rim gt en head, blanco en eye bone (escala
  blink), pupila gt + brillo blanco en pup bone (angulos ay.eye).
- Contorno toon: ELIMINADO del frame (causa del overflow). Rel(drop-out)
  en render.c queda para reintentar con culling de hardware.
- opb_overflow 4 -> 8 (margen extra de OPB por tile).
- Presupuesto verificado: AJOLOTE 58 partes/191 prims/2142 tris max mesh
  100 verts; resto 50-55 partes / ~2000 tris. Test host 9/9 PASS.
- Paletas: las _t base (ff4b97...) son remapeadas por el shader GE
  (uFr->uTo); usamos los colores remapeados (f59fc0...) como aprox del
  color final en pantalla. Nombres reales confirmados: AJOLOTE, NOPALON,
  TECOLOTE, CATRINA, JAGUAR, TLACUACHE + apodos y gritos (!YUJU!, !AJUA!,
  !UUU!, !OLE!, !GRRRR!).

## FASE 3.1 fix 2 — BUILD 12 (root cause encontrado con rasterizador host)

HERRAMIENTA NUEVA (clave para el resto del proyecto): test/dump_render.c =
rasterizador de software en host que reproduce EXACTAMENTE lo que dibuja
render.c (mismo mat4/proyeccion/strips via gancho en pvr_prim del stub).
Genera PNGs en debug/ (cara/frente/lado/atras/3q/correr/dash/slam). Con
esto se VE el bug sin probar en el emulador: el BUILD 11 reproducia el
mismo garabateo en la PC.

ROOT CAUSE del BUILD 11 (y 10): en el path de strips de r_draw_parts se
usaba st->off (offset dentro del array de INDICES m->sidx) como indice de
VERTICE directo -> se leian posiciones del buffer equivocado: prims con
vertices mezclados de toda la malla (el "preso hecho papilla"). Las
mallas eran correctas (verificado con find_broken.c: max edge local OK).

Fix: indexar SIEMPRE via m->sidx[st->off + k] (una linea, 3 usos).
Verificado en host con el rasterizador: Ajolote correcto en las 8 vistas
(cara con ojos/pupila/brillo/boca/agallas, cuerpo con torso/botas/guantes,
poses idle/correr/dash/slam coherentes). Test host 9/9 PASS.
BUILD 12 = fix + marcador. md5 67ea2c161acbc5e33c0b5d4f019e7971.

## FASE 3.2 — la plataforma real (BUILD 14)

Colores oficiales del escenario "arena" (Ln[0], linea 20809): mat
lona #f6ead0, hex #0c6f7c, puntos #ffd253, side #d8202f/#f6ead0, cielo
sky #ffc213/#ff7417/#e31266. La lona del original es un CANVAS 2048
(Cv, linea 21494) mapeado por POSICION MUNDIAL (uv = wp/20.4 + .5):
dibuja hex teal 12, hex blanco 6.82, hex crema 6.6, puntos amarillos
grid hex (fade 6.2->3.4), circulo rojo 3.05 + anillo crema 2.82, y las
JUNTURAS oscurecen el borde de cada losa (hx > .952 * (0.42,.25,.3)).

Port DC: lona procedural 256x256 RGB565 NONTWIDDLED (g_lona en tiles.c,
lona_generate(), escala 20.4 = 2*Lv), r_set_lona() compila el header
texturizado, Part.texmap=1 en los tops -> r_draw_parts llena UVs por
mundo. Faldon alto port de Nv (perfil hasta -1.05, 2 bandas: side
0..-.62 alternando por anillo par/impar + oscuro -.62..-1) SOLO en los
3 lados con cuerda (r=-5, q=-5, s=-5; las 3 orillas abiertas).
Grietas: mesh separada (3 zigzags radiales + centro) con yaw por losa.
Cielo: r_draw_sky() = port del shader Iv (bandas pantalla-fija
c->mix(b,a)->v, z=0.02 depthwrite off, ALWAYS). Piso decorativo
reducido a 18x18 (antes tapaba el cielo en vistas bajas).

BUGS CULPABLES del BUILD 13 (encontrados con dump_render + DBGPRIM):
1) quads en orden cyclic como strip de 4 = cuena sin dibujar
   (bandas del cielo con hueco) -> TODOS los quads van en orden Z
   (LT,RT,LB,RB; diagonal v1-v2). 2) MI edit del Z-reorder BORRO el
   emit_vert del 4o vertice: batch[3] con basura -> el smear del
   luchador y del ring. (El rasterizador del dump triangulaba
   triplets: lo alinee a (k,k+1,k+2) como el PVR.)
STRIPS ELIMINADAS: los strips con vertices compartidos a ras de
horizonte hacen huecos (el TA parte los strips por tiles); todo va
por caras 1-prim (losas incluidas). Luchador ~1000 prims, ring
~1100 prims, presupuesto OK y 60fps reales medidos por el usuario
en BUILD 11 (peor caso) -> BUILD 14 igual o mejor.

## FIX BUILD 15 — UVs de la lona NORMALIZADAS (tu captura BUILD 14)

La captura mostraba el patron de la lona hecho trizas + streaks: mandaba
las UVs en TEXELS (0..255) y el PVR espera NORMALIZADAS (0..1) — la misma
convencion de la fuente (fix BUILD 9). Cada texel se interpretaba como
255 vueltas de textura -> piso revuelto. Fix: uv = wp/20.4 + .5 sin
multiplicar por 255. Dump host ajustado a la misma convencion.
md5 2503ec34e2718e6782c817fd6e9c60ae. Entregable: tres-caidas-BUILD15.cdi.gz.

## BUILD 16 — piso 100% GEOMETRÍA (sin lona texturizada)

La textura de lona quedó apartada (BUILDs 14/15: trizada en hardware, causa
no confirmada). El piso ahora replica el diseño con geometría:

- `mesh_hex_top`/`mesh_hex_skirt`: hexágonos **pointy-top (30°+60k)** — CRÍTICO:
  el primer intento los puso a 0°+60k (rotados 30° respecto al grid) y dejaban
  huecos diamante entre losas por donde se veía el cielo ("triángulos negros").
  `mesh_hex_tile` de F2 ya usaba 30°+60k y por eso se veía bien.
- Juntura por GEOMETRÍA con hexágono-base oscuro (#0d0608, tamaño completo
  ×1.0152, y−0.035) bajo cada losa: línea fina oscura entre losas, y pozo
  oscuro cuando una losa se rompe (losas rotas no emiten top, sí base).
- Anillos por color: crema #f6ead0 (rings 0–3), blanco #fffaf0 (ring 4),
  teal #0c6f7c (ring 5). Disco rojo `mesh_disc` r=3.05 #d8202f en la losa
  central; puntos amarillos `mesh_dots` 0.13 en rings 2–3 (rotación por i).
- Faldón solo en los 3 lados con cuerda (r=−5 / q=−5 / s=−5), como ca[].
- Buffer de partes de tiles_draw: TILE_COUNT×5+16 (base+top+dots+skirt+grietas).
- render.c: eliminado el path de textura de piso (Part.texmap, hdr_tile,
  r_set_lona, UVs). Todo opaco, color por cara.
- **Near-clipping CPU**: caras que cruzan el plano near (R_NEAR=0.12, igual al
  proyector) se recortan y se emiten como fan de tris — un vértice tras la
  cámara proyectaba fuera de pantalla (smear rosa/streaks del BUILD 15).
- tile hex_top = fan de 6 mesh_tri (sin quads degenerados, sin Z-reorder).
- Fix menor: buffer de parts era ×2 y desbordaba con las capas nuevas.

test_host 9/9 PASS · md5 baaea153548a0115df42c870e5a19332 · HUD "BUILD 16".

## BUILD 17 — FIX EOL (smear rosa) + cielo con header por banda

Root cause del smear rosa / streaks confirmado leyendo el parser TA de
Flycast (ta.cpp/ta_vtx.cpp): si una strip no termina en PVR_CMD_VERTEX_EOL,
el parser sigue interpretando el SIGUIENTE header como vértice del polígono.
El luchador emite miles de caras triangulares (esfera/conos/lathe) y el piso
hex_top es fan de 6 tris — todas sin EOL → tras cada cara el header siguiente
se leía como vértice → triángulos gigantes basura desde la esquina superior
izquierda (garbanzos) = el smear. Apareció en BUILD 13 cuando el piso pasó a
triángulos. El hardware real también lo exige (spec TA).

- render.c r_draw_parts: batch[2].flags = PVR_CMD_VERTEX_EOL en caras de 3.
- render.c r_draw_sky: un header por banda (antes 1 header para 24 quads —
  también violaba la spec; el que venía después definía el polígono real,
  por eso funcionaba "de casualidad" hasta BUILD 12 sin cielo).
- El HUD garabateado era el mismo smear cruzando el texto, no un bug propio.

test_host 9/9 PASS · dumps limpios · md5 26f280ef11e470b5aa44372ac9baa3e9.

## BUILD 18 — EOL REAL (el 17 no salió) + oráculo TA en el dump

El fix EOL del BUILD 17 tenía un bug de orden: `batch[2] = vt` pisaba el
flag PVR_CMD_VERTEX_EOL asignado en la línea anterior → el EOL NUNCA salía
en el stream y el smear persistió. Corregido: copiar primero, flag después.

Validación nueva: el dump host ahora incluye un ORÁCULO del parser TA de
Flycast (decodifica ParaType bits 29-31 y EndOfStrip bit 28 de cada palabra
de 32B; simula strips exactamente como ta_poly_data: header con strip
abierta = se interpreta como vértice). Con SIMNOEOL=1 reproduce el bug
(270-312 strips huérfanas por frame); con el fix: 0 en todas las vistas.
El rasterizador viejo reiniciaba por prim y por eso nunca mostró el smear.

test_host 9/9 PASS · md5 44844609bef695137bdbf7c72551f2a6 · HUD "BUILD 18".

## BUILD 19 — cuerdas con color + rebote gelatinoso + header por strip (HUD)

1. **Color de cuerdas (bug visible desde BUILD 14)**: las partes de la
   arena quedaban con tint=0 y el render multiplica el color por el tint
   → rojo/amarillo/teal × 0 = negro. Fix: tint=0xffffff en arena.c.
2. **Cuerdas dinámicas**: cada cuerda es una polilínea Verlet de 9 puntos
   (extremos pineados a los postes, XZ plano) dibujada con 8 segmentos de
   tubo cada uno con su dirección local. arena_rope_impact() empuja los
   puntos con peso campana al chocar el jugador (hook sim_rope_hook desde
   sim.c); resorte hacia la recta de reposo (0.08) garantiza retorno.
   Calibración: impacto power=9 → desplaz 0.9u, vuelve a 0.1 en 40 frames.
   +864 tris (8 segs × 12 tris × 9 cuerdas); presupuesto total ~3.1k tris.
3. **Header por strip (la causa real del HUD garabateado)**: font_text
   emitía todos los glifos tras UN header → del glifo 2 en adelante el
   parser crea un polígono nuevo con TSP/TCW en cero = textura inválida
   = letras garabateadas. Fix: header por glifo. Igual en r_draw_parts:
   header por cara (antes 1 por parte, caras 2+ con ISP en cero).
4. **Oráculo TA corregido**: el dump ahora llama r_init() (los headers
   antes salían en cero = ParaType 0), el stub genera headers realistas
   (ParaType=4, 32B) y la lógica header_pending solo se limpia al cerrar
   strip. Resultado: 0 strips sin header / 0 huérfanas en las 10 vistas;
   con SIMNOEOL reproduce el bug (1545-1867 huérfanas por frame).
5. Fix de build: rope_hook usa el arena global (GCC 15 de KOS rechaza
   static local de main referenciado fuera).

test_host 9/9 PASS · md5 246c553d17fdf966fb7d566c12b591fa · HUD "BUILD 19".

## F3.2 / BUILD 20 — MENU DE SELECCION DE LUCHADOR

Port de la pantalla de seleccion (region 29302 + roster _t 20735 + idle
26064-26082 + fest "brazos" 24954):

- Datos del roster extraidos verbatim: nombres, apodos, main color y
  gritos por luchador (iYUJU! / iAJUA! / iUUU! / iOLE! / iGRRRR! /
  iTARAN!). FIGHTER_GRITOS/FIGHTER_MAIN en fighter.c.
- fighter_menu(): animador de menu, port de idle(e, t, "menu") con las
  6 poses por indice verbatim (AJOLOTE brazo arriba, NOPALON cruzado,
  TECOLOTE giro de cabeza, CATRINA elegante, JAGUAR garras, TLACUACHE
  jugarreta) + respiracion sin(t*2.6+i*1.7) + cola b16 z=s*.25 +
  lookAt camara con desvio .2. celebrate=1 = festejo "brazos" win
  (brazos arriba r*.16, brinco g=.6+|r|*.2). Cola comun reutilizada
  (apply/hip/squash/face).
- Estados en main: mode 0 menu / 1 juego. Menu: D-pad cicla (con poke
  gelatinoso), A/Start celebra 2.3s (grito en pantalla) y entra al
  ring. En juego: Start vuelve al menu; 3 caidas -> menu.
- Los 6 preconstruidos (fs[6]), se dibuja solo el elegido.
- Camara de menu: retrato orbitando lento (r 5.2, y 1.55, fovy 34).
- HUD menu: "ELIGE TU LUCHADOR", roster 3x2 con color main del
  elegido + "> <", nombre + apodo abajo, grito amarillo al confirmar.
- test_host 10/10 (nuevo: menu estable idle+celebration, sin NaN).
- Dump: vistas menu/menuconf — pose y celebracion verificadas.

md5 63a197ccce784f6cb89a72800071fd7d · HUD "BUILD 20".

## F4 / BUILD 21 — LOBBY 3 JUGADORES + SELECCION (personaje/skin/festejo)

Flujo: LOBBY -> CHARSEL -> GAME -> LOBBY.

1. LOBBY: hasta 3 mandos (maple_enum_type(0..2)). Cada mando mueve su
   cursor 1/2/3 con D-pad; A reclama un slot libre y abre CHARSEL;
   B suelta su slot; START (con slot) entra al juego. Slots J1/J2/J3
   con personaje/skin/festejo propios; PERSONAJES SIN REPETIR entre
   slots (ch_step salta los tomados). Mando desconectado libera slot.
2. CHARSEL (del mando editor): D-pad L/R personaje, B cicla skin
   (9 trajes de Fr del original), X/Y festejo (6 de Or), A confirma
   (reconstruye el luchador del slot con la skin). Preview 3D a la
   izquierda que REPRODUCE el festejo elegido en vivo.
3. Datos verbatim del bundle: skins Fr 24878 (ORIGINAL/RAYO/DONA/
   SARAPE/TALAVERA/MEDIANOCHE/FLAMAS/ALEBRIJE/ORO MACIZO con c[3],
   full, m) y festejos Or 24954 (BRAZOS ARRIBA/CUMBIA/FORZUDO/
   TROMPO/LAGARTIJAS/MAROMA).
4. fighter_build_ext(f, ch, skin): repinta la paleta (full: todo;
   no-full: main+deep) ANTES de generar mallas. Fix: build_body/
   build_head recibian PALS[k] literal (JAGUAR oro no repintaba la
   cabeza) — ahora reciben la paleta efectiva.
5. fighter_party(f, dt, fest, camYaw): port de party() 26071 — cumbia
   (cadera/hombros alternando), forzudo (doble biceps 3 fases), trompo
   (giro directo cur+tgt + brazos T), lagartijas (flexiones), maroma
   (salto mortal con giro directo y salto sin(t)*1.05). Rate 9, face
   win (ceja 1, jaw .75). brazos sigue en fighter_menu(celebrate=1).
6. Lobby 3D: luchadores de los slots en fila (x = -3.4/0/3.4), camara
   orbitando; ring completo (tiles_reset en menus).
7. GAME: solo el mando dueno del personaje controla; Start -> lobby;
   3 caidas -> lobby.
8. test_host 11/11: nuevo test 6 festejos x 6 luchadores + 9 skins
   (estabilidad + pivotes + presupuesto).
9. Dump: vistas charsel (JAGUAR+alebrije+trompo), lobby (3 con skins
   alebrije/sarape/oro) — skins verificadas visualmente.

md5 f0bede34a2340f0d81644ca90838a88d · HUD "BUILD 21" · BUILD 20 borrada.

## F5 / BUILD 22 — DOS MODOS: VS AI y VS OP (3 luchadores en el ring)

1. MODOSEL: tras START en el lobby, el mando dueño del slot elige modo
   (D-pad alterna, A juega, B vuelve). VS AI = starter humano + 2 CPU;
   VS OP = todos los slots reclamados, cada uno con su mando.
2. start_game(): Ply[3] = {Sim, Fighter*, slot, ctrl(-1=CPU), ch, elim}.
   Spawns = centros de losa exactos (-3.464,3) (5.196,0) (-1.732,6).
   CPU toma slots no reclamados con personaje libre aleatorio (sin
   repetir) y skin aleatoria (reconstruye fs[ch] con fighter_build_ext).
3. IA (ai_input): persigue al rival vivo mas cercano con ruido de rumbo
   (wob ±0.55 rad), dash si dist<3.6 y cd listo (p~1.4/s), salto
   aleatorio (p~0.9/s); no actua aturdida o cayendo.
4. sim_pair_pass() = port de io() del bundle: atacante = dash o plancha
   cayendo (vy<-5); victima con knock dir*d, vy 4.5, stun .22, ioIv .75
   (sin recibir otro golpe), safe respeta respawn; atacante frena x0.45
   y corta dash/slam. Limpio: separacion suave (mitad por lado).
5. Regla TRES CAIDAS: caidas>=3 = eliminado (sin respawn); gana el
   ultimo en pie (banner "iP# GANA!" + grito del luchador; los vivos
   celebran su festejo del slot durante el banner); empate si caen todos
   juntas. Tras 4.5s vuelve al lobby.
6. Render: 3 luchadores (~5.3k tris) + sombra por jugador; camara sigue
   el promedio de los vivos (+2.5 de radio con 3); HUD: barra de
   jugadores (P1/P2/P3 + [CPU] + caidas x/3, gris si eliminado) y
   tags "P#" sobre la cabeza con r_project() (port de s.tags).
7. test_host 12/12: nuevo — dash conecta (victima stun>0 e ioIv>0.7),
   separacion (dist>0.5), 3 salidas por la orilla abierta +z = 3
   caidas, sin NaN.
8. Fix spawns: los anteriores caian fuera de losa al aparecer.

md5 cc61b8649ec8e47f5d6fbcdc48baeacd · HUD "BUILD 22" · BUILD 21 borrada.

## FASE 6 — BUILD 23: audio (musica + SFX), sol de cartel y reflectores

1. **Audio completo** (`src/audio.c/h`, nuevo): port verbatim del bundle.
   - Secuenciador QE: tema del juego a 98 bpm (percusion bp+sub, bajo
     tri JE_BASS, acordes sq JE, melodia saw KE con octava en rep 3,
     swing .94/1.06), programado por muestra dentro de audio_mix.
   - SFX: jump/dash/hit (pitch por luchador ba[])/slam/land/rope/crack/
     tile/fall/bell/join/tick/cae/boom/fanfare.
   - Publico (audio_crowd) 0.8 en partida, 0 en menus.
   - Salida: snd_stream PCM 22050 Hz mono int16, callback <=512 samples;
     audio_frame() por frame (snd_stream_poll). Host: todo no-op.
   - Fix `yn` -> colision con Bessel de libm: la noise SVF ahora es
     `nzv()`. AU_ON usa `__DREAMCAST__` (no _ARCH_PDC, que no existe).
2. Hooks de eventos en main.c: sim_hit_hook (nuevo en sim.c/h) dispara
   A_HIT con el pitch de la victima; A_ROPE en rope_hook; A_JUMP/A_DASH
   en humano y CPU (por edge); A_TICK al mover cursor; A_JOIN al
   reclamar slot; A_BELL al empezar ronda; A_CAE al eliminar;
   A_FANFARE/A_BOOM al ganar/empatar.
3. **Menus llamativos** (port del shader del lobby 21355-21400):
   - r_set_sky_mode(): 0 partida, 1 lobby/modos, 2 charsel.
   - Modo 1: sol de cartel octogonal OPACO arriba (nucleo crema + 3
     anillos naranja/rojo/morado, z 0.030-0.033 delante del cielo) +
     flash expansivo aditivo fract(t*.22) + 4 reflectores TR aditivos
     barriendo (r_draw_beams).
   - Modo 2: 4 bandas octogonales aditivas que se abren (uRing,
     colores yu/Fe/ro/morado).
   - Nuevo hdr_glow: TR con blend ONE/ONE; la intensidad va en el RGB
     del vertice (con src=ONE el alpha no modula). Dump: lista TR
     aditiva real (ListType TA de TR = 2, no 6; raster_tr suma).
4. **Cartelera**: 6 postes-totem (#2a1030, mesh_taper .17/.22/2.3) con
   bombilla uv_sphere #ffd9a0 a y 2.42 en r=9.4 (arena.h: nodos/parts
   90->96). Las esquinas de lona/pantallas de cartel del original quedan
   para F7 si el usuario las pide (los totems ya dan el look).
5. test_host 13/13: nuevo test 13 — audio_selftest(): 40 s de musica
   programada por bloques, voces finitas (f0/f1/t/dur/gain), seq_step
   ~131 a 98 bpm, sin overflow de seq_acc.
6. Dump: nuevas vistas menu (sol+reflectores) y menuconf (anillos)
   verificadas visualmente en PNG.

md5 320e886c7032893974354634cd208557 · HUD "BUILD 23" · BUILD 22 borrada.

## FIX BUILD 24 — audio corado + vigas gigantes (feedback B23)

1. **Audio corado/pitido**: el callback de snd_stream recibe y devuelve
   BYTES, no samples (mono 16-bit = 2 B/sample). Se trató como samples
   (512) y el driver solo contaba 512 B -> ring de AICA a mitad de
   velocidad, la cabeza de lectura entraba en bytes sin escribir (el
   pitido). Fix: au_cb llena TODO el pedido en trozos de 512 samples,
   buffer ring de 32768 B alineado a 32 (~1.5 s), y resync del
   secuenciador si seq_acc cae a -8 pasos (frame con estiron).
2. **Vigas gigantes / texto doble**: el flash del sol y los anillos del
   charsel emitian headers de lista TR (hdr_glow) DENTRO de la lista
   OP; en hardware el TA los interpreta como vertices basura (el dump
   host ignora el tipo de lista y no lo detectaba). Fix: r_draw_sky
   SOLO lista OP (sol octagonal estatico); TODO el glow vive en
   r_draw_beams() (se llama al abrir la lista TR): reflectores + flash
   del sol (modo 1) y anillos (modo 2).
3. Dump: vistas menu/menuconf/lobby re-verificadas; test_host 13/13.
4. Leccion: el oraculo del dump ahora distingue OP/TR por ListType del
   header (0=OP, 2=TR); un header con lista erronea sigue sin poder
   detectarse automaticamente en host — revisar tipos a mano.

md5 c7744ed8bed3c3b48bf287bcfa8a214b · HUD "BUILD 24" · BUILD 23 borrada.

5. Verificacion byte a byte del fix en el binario (objdump): au_cb con
   cap 0x4000 B + mascara &~3 + trozos 0x400 (BYTES, no samples) y
   r_draw_sky SIN referencias a hdr_glow. Clean rebuild completo (11
   objetos) -> mismo codigo; md5 cambia solo por el timestamp ISO que
   mkdcdisc incrusta. md5 nuevo: dbfdcbae6bb241689ed5d8ab88abcf50.
   Si el HUD dice "BUILD 23" = el jugador esta cargando el .cdi viejo
   extraido antes (borrar y re-extraer el .gz nuevo).

## BUILD 25 — a prueba de confusion de discos (feedback "no se aplico")

1. El usuario reporto los sintomas EXACTOS de B23 (vigas + pitido) tras
   entregar B24; el objdump de B24 probo que los fixes estaban en el
   binario. Diagnostico: Flycast sigue abriendo el .cdi viejo extraido
   (mismo nombre de archivo "tres-caidas.cdi" en Descargas).
2. Anti-confusion: el disco ahora se entrega como
   tres-caidas-f6-BUILD25.cdi.gz (al extraer crea
   tres-caidas-f6-BUILD25.cdi — nombre distinto al viejo).
3. HUD con "BUILD 25" en LOBBY, CHARSEL, MODESEL (nuevo) y GAME.
4. Audio blindado por si hay estirones reales: ring de 65536 B (~3 s);
   el driver llena ondas de buffer/2 = 0.74 s sin rellenar -> tolera
   stalls de ~0.7 s sin underrun.
5. test_host 13/13 tras el cambio.

md5 1abeb30f060ac8ab4bd94e238645b9eb · HUD "BUILD 25" en 4 pantallas ·
BUILD 23/24 .gz borradas.

## BUILD 26 — FIFO de audio: adios rafagas y pitido (feedback B25)

Feedback: congelamientos MAS notorios y pitido "un poco menos". Causa:
el callback de snd_stream llego a pedir 16384 samples de golpe
(ring 65536); mezclarlos en una llamada cuesta ~20 ms de SH4 = el
frame se congela cada ~0.7 s. Y si el pedido no se cubria, la cabeza
de lectura de AICA loopeaba bytes viejos = pitido.

Arquitectura nueva (src/audio.c):
1. FIFO de salida (4096 samples, nivel objetivo 1536): audio_frame()
   produce <=2048 samples/frame (~2 ms SH4 peor caso, repartido) y el
   callback SOLO copia de la FIFO (cero mezcla en la llamada).
2. El callback SIEMPRE devuelve el pedido completo; si la FIFO va
   corta, rellena con silencio -> underrun = silencio breve, JAMAS
   bytes viejos = JAMAS pitido.
3. Ring del driver vuelve a 4096 B (2048 samples, ~93 ms): un ring
   grande NO da estabilidad, solo latencia y rafagas. Latencia total
   ~160 ms.
4. audio_selftest (test 13) ahora valida la FIFO: callback siempre
   lleno (5), nivel acotado (6), drenado total (7/8) y underrun lleno
   de silencio (9). test_host 13/13.

md5 33094dd9b8b54dc9f33efc5e0174c994 · HUD "BUILD 26" en 4 pantallas ·
BUILD 25 borrada.

## FASE 7 (BUILD 27) — particulas, embestidas gelatinosas, KO vertical + 60 fps

1. **Particulas (src/fx.c/h, nuevo):** pool fijo 220, quads TR
   billboarded con alpha por vertice (nuevo header TR con
   SRCALPHA/INVSRCALPHA = hdr_fx). Recetas: confetti, estrellas,
   nieve/puff, fuego, gotas. Culling por distancia a camara.
2. **Embestida gelatinosa:** el hook de impacto ahora recibe
   agresor y victima (sim_hit_hook(atk,vic,power)) y hace
   fx_splat del color del agresor + gelatina: la victima se aplasta
   (poke -4.5-p*2) y el agresor se estira (+2.5). El dash tambien
   estira al arrancar (Ply.stretch, poke +3.2). El resorte sq/sqv ya
   existia del original (fighter_poke).
3. **KO vertical estilo Smash:** al llegar a la 3ª caida el cuerpo
   sale disparado hacia arriba (vy=19, girando, poke degelatina) con
   estallido de 16 estrellas + 2 columnas de chispas (fx_ko_burst) y
   sonido A_CAE + A_BOOM; a los .9 s se elimina. Mientras vuela,
   pair_pass y sombra lo ignoran (sim.out) y no pasa por la fisica.
4. **Confetti** de celebracion en la victoria (fx_confetti x2/frame).
5. **Rendimiento 60 fps:**
   - culling por esfera CONTRA EL FRUSTUM en r_draw_parts (bounds por
     malla cacheados en mesh_bound); corta las partes fuera de vista
     (clave en el lobby con 6 luchadores completos).
   - presupuesto de 4000 vertices/frame (r_budget_begin) que deja de
     emitir si se agota (prioriza lo que ya entro).
   - sim.i ahora SI se asigna (antes el hook recibia siempre 0).
   - HUD "NN FPS" en partida (verde >=55, rojo si baja).
6. test_host 13/13 (selftest de audio con FIFO) · dump host menu/lobby
   verificados cuantitativamente (80 colores en el luchador, cielo
   intacto) · sin cambios visuales de FE.

md5 d12e29259dd8668b6c34eab65614526a · HUD "BUILD 27" · BUILD 26 borrada.

## FIX BUILD 28 — el "juego muy bugueado" de B27 era el PRESUPUESTO

Post-mortem medido (dump host instrumentado con r_faces_total):
- Las vistas usan ~1964 caras / ~2768 tris / ~8000 vertices por frame.
- El presupuesto de B27 era 4000 VERTICES (= 1000 caras): cortaba la
  MITAD de la escena (172350 pixeles de diferencia vs sin limite:
  luchadores/arena mutilados en TODAS las vistas). De ahi el
  "muy bugueado".
- Culling por frustum: 0 pixeles de diferencia en 8 vistas (inocuo
  con camaras de cerca; sigue como red para lejos).
- Fix: presupuesto 30000 (red amplia; el PVR aguanta ~100k) y default
  tambien 30000. Stats instrumentadas (r_faces_total/r_tris_total) y
  print en dump_render.
- Ademas: z de las particulas = K/distancia real (antes 2.0 fija = a
  lo lejos, no se mezclaban) y fuera el HUD fps redundante (queda el
  "FPS: n caras: n cpu: nms" de abajo).
- Verificacion: diff de pixeles inf-vs-30000 = 231 en 8 vistas (ruido
  float) -> completo. test_host 13/13.

md5 972e7e2d6d57abe078889c3abfa69904 · HUD "BUILD 28" · BUILD 27 borrada.

## FASE 8 (BUILD 29) — interfaz de verdad (UI con paneles y botones)

Feedback: "haz lo menos mas estetico, con interfaz de verdad y no puro
texto, con botones mas vistoso" (antes del sistema de ataque).

1. **Modulo nuevo src/ui.c/h:** primitivas en la lista TR con depth
   ALWAYS y sin escribir profundidad (la UI siempre encima, como la
   fuente): ui_quad, ui_panel (borde 2px), ui_button (seleccionado:
   borde amarillo + brillo), ui_bar, ui_card (carta de color),
   ui_arrow (triangulo cursor), ui_text (sombra 2px via font_text).
   Paleta del bundle: panel #1d0b1f, crema #f6ead0, amarillo #ffc213,
   teal #0c6f7c, naranja #ff7417, magenta #e31266.
2. **Lobby:** barra de titulo, panel de instrucciones y 3 tarjetas de
   slot ABAJO (y=338: los luchadores ocupan y~165-330, verificado con
   el dump) con tira de color del luchador, skin/festejo y etiqueta
   "MANDO n" del mando cuyo cursor esta en el slot.
3. **Charsel:** panel derecho (x=356) con rejilla 2x3 de cartas de
   color (placa oscura con el nombre, flecha si es el actual, "OCUP"
   si otro slot lo tiene), filas SKIN/FESTEJO con barra de progreso,
   ayudas y cartel con el apodo bajo la vista 3D. La camara se
   desplaza sobre el vector right (offset .95) para dejar al
   luchador a la izquierda (x~177, verificado por proyeccion) y no
   taparlo con el panel.
4. **Modesel:** panel centrado con dos botones grandes VS AI / VS OP
   (base teal/magenta), flecha de seleccion y tu luchador.
5. **Game:** tarjetas superiores por jugador (chip de color, P#,
   CPU/HUM, nombre y 3 pips de caidas), chip "BUILD 29", panel de
   ayuda abajo, banner de victoria en panel centrado y tags sobre
   la cabeza con fondo oscuro. FPS con sombra en y=454 (antes 476:
   el glifo de 24px se cortaba).
6. **INCIDENTE (documentado):** el primer splice de los bloques de
   dibujo uso el primer "else if (M_CHARSEL/MODESEL)" del archivo —
   que es la rama de INPUT, no la de dibujo — y borro input+update+
   camara+render de main.c (~260 lineas). Se reconstruyo la zona
   completa desde los fragmentos verificados de la sesion y las APIs
   de sim.c (input con sim_input/sim_update/sim_pair_pass por copia
   de Sim[3] por el stride, KO vertical, stretch de dash, ganador y
   confeti), reutilizando intactos los bloques UI ya escritos. CC
   limpio + test_host 13/13. LECCION: buscar anclas por contenido
   UNICO (incluir lineas vecinas del bloque correcto), nunca por el
   primer match de una rama repetida. Quedo respaldo src/main.c.f8bak.

md5 eb103b770803a1c3206c2ee49dbc7553 · HUD "BUILD 29" · BUILD 28 borrada.

## FIX BUILD 30 — el menu de B29 se veia mal (feedback con captura)

Analisis de la captura del usuario (Flycast, lobby): los paneles
superiores se veian, pero las TARJETAS de slot (y=338) y la linea FPS
(y=454) NO aparecian. Patron exacto: todo lo que va sobre el CIELO
(sin depth escrito) se dibuja; todo lo que va sobre el SUELO 3D
(depth escrito por las losas OP) desaparece. El header de UI/fuente
lleva DEPTHCMP_ALWAYS, pero en la practica los quads con z=1.5/2.0
quedan detras del suelo (z=64/dist ~8) y el test los descarta.
Fix: z=300 (primer plano, como el clamp del pipeline 3D) en ui.c
(quad y flecha) y en font.c (glifos). Extra de seguridad: con z=300
la UI ademas ordena de ultimo en la lista TR.

De paso, otros dos defectos visibles en la misma captura:
1. **Vigas gigantes oscuras en el lobby:** los reflectores de
   r_draw_beams se emitian con hdr_tr (blend normal, alpha 255 =
   bandas marrones OPACAS). Cambiado a hdr_glow (aditivo ONE/ONE,
   el que usa el flash del sol) y color premultiplicado mas suave
   (0xff2a1808). En el dump host se veian bien porque el raster TR
   del dump es aditivo — otra divergencia host/hardware.
2. **Cilindro negro tumbado en el ring:** un totem de fondo. Los
   totems estaban a radio 9.4 y la camara del lobby orbita a 8.2:
   al alinearse, el poste pasaba a ~1 unidad y se veia enorme y
   cruzado. Radio de totems 9.4 -> 11.8 (arena.c).
3. Paddings: panel de titulo h34->40 (texto y13->15), instrucciones
   h54->60 (lineas y56/80 -> 62/86: la 2a linea cruzaba el borde
   inferior), charsel ph384->398 (la ayuda desbordaba abajo),
   tarjetas de partida h30->34 con texto/pips re-centrados.
4. "BUILD 30" tambien en MODESEL (abajo a la derecha del panel).

test_host 13/13 · CC limpio. OJO: la UI no se puede verificar con el
dump host (dump_render no ejecuta main ni la UI) — la verificacion
real es la captura en Flycast del usuario.

md5 106b4cfad3827c4260c47f7169750dd7 · HUD "BUILD 30" · BUILD 29 borrada.

## FIX BUILD 31 — menus deformados (z=300) + musica del repo

Feedback B30 (captura en partida, banner "P3 GANA"): ya se veia toda
la UI (tarjetas, FPS, banner), pero los quads salian DEFORMADOS en
cuna (triangulos con apice al centro-izquierda, texto estirado). Solo
se diferencia de B29 en la z de UI/fuente: 300. Evidencia acumulada:
z=0.02 cielo perfecto · z=1.5 paneles perfectos sobre cielo pero
invisibles sobre el suelo · z=2 texto legible sobre cielo/invisible
sobre suelo · z=300 visible en todas partes pero deformado. La
profundidad efectiva en Flycast se comporta como "gana el mayor
invW" (el ALWAYS del header no basta sobre geometria), y la
deformacion crece con invW. Punto dulce elegido: invW=48 (mayor que
todo el 3D: luchadores a distancia >=2 dan invW<=32; suelo <=~21) sin
llegar al extremo deformante. SI EN B31 SIGUE DEFORMADO: bajar a 32;
si desaparece sobre el suelo: subir a 64.

Otros arreglos de la misma captura:
- Totems del fondo flotando en el aire junto al ring (se veian como
  cilindros sueltos): la malla baja a -h desde el local, asi que el
  local y=1.15 dejaba la base a -1.15 bajo el plano. Local y=2.3:
  base en el plano del ring, lampara (2.42) justo arriba.
- El FPS de la captura (40, cpu 18ms) era en el banner con confeti;
  vigilar en B31 si rinde a 60 en partida normal.

MUSICA DEL REPO (pedido del usuario): music.mp3 del repo
Tres-Caidas-Dreamcast-Port (3.3 MB, 192 kbps) -> assets/music.mp3.
Conversion offline: decode a PCM 22050 mono (miniaudio), ganancia a
pico 0.92, recorte de silencios (1.06s ini / 2.38s fin) = 3036591
samples (~137.7s), codificado a ADPCM IMA propio por bloques de 512
(header int16+uint8, 256B nibbles) = 1542060 B, SNR medido 26.7 dB.
Incrustado con .incbin (src/music_data.c). OJO con dos trampas ya
pagadas: (1) las etiquetas asm llevan prefijo _ del ABI SH
(_music_adpcm) o el linker no resuelve; (2) referencia weak = el
linker descarta la seccion y GCC pliega el chequeo de NULL: en DC la
referencia es FUERTE, weak solo en host (sin enlazar music_data.o).
Reproductor en audio.c (mus_next, fundido 0.25s en el loop) mezclado
en audio_mix a ganancia 0.7; audio_music() ahora enciende el ADPCM y
apaga el secuenciador sintetico (SFX intactos). Verificado decodificando
el .adpcm con la misma logica: rmse 386 vs RMS 8366.

test_host 13/13.

md5 f9a313296bd00bfc4a2263e1361092f2 · HUD "BUILD 31" · BUILD 30 borrada.

## FIX BUILD 32 — menus: paneles a la OP y fuente a la PT (fin de la z)

B31 (z=48) seguia deformado igual que B30 (z=300): las tarjetas ya
se veian pero torcidas, el texto estirado. Barrido empirico de z en
TR: 1.5 perfecto sobre cielo/invisible sobre suelo, 2 texto ok sobre
cielo, 48 y 300 deformados. La lista TR de Flycast (sorting/OIT por
invW) es el problema; no se arregla con ningun z. Solucion de raiz,
usando los dos patrones PROBADOS en este codebase:

1. **Paneles/botones/tarjetas/barras/flechas -> lista OPACA**, con el
   mismo patron del cielo (hdr OP, z=0.02, depth ALWAYS, sin escribir
   profundidad), emitidos AL FINAL de la fase OP (despintan sobre el
   3D). Sólidos: la OP ignora alpha (los colores ya eran casi opacos;
   los fondos alpha .4-.66 quedan solidos oscuros, aceptable).
2. **Fuente -> lista PUNCH-THRU** (alpha-test; el bin PT ya estaba
   habilitado en pvr_params[4]=32 — el orden es OP,OP_MOD,TR,TR_MOD,PT
   — sin tocar bins): mismo z=0.02. PT no pasa por el sorting TR.
3. Mecanica: la cadena de UI de main.c se extrajo VERBATIM a
   draw_ui(line, pass) — pasada 0 (paneles, texto apagado) se llama
   en la OP; pasada 1 (textos, quads apagados) en la PT tras
   font_begin(). Guardas ui_set_quad_enabled/ui_set_text_enabled en
   ui.c (ui_quad/ui_arrow/ui_text). El FPS quedo en la pasada PT.
   La TR conserva beams/sombras/particulas.
   Respaldo previo: src/main.c.b31bak / ui.c.b31bak / font.c.b31bak.

Si B32 aun falla: (a) texto invisible sobre el suelo -> el alpha-test
PT no esta tomando el ALWAYS (revisar bits de alpha en el header de
fuente); (b) paneles detras del 3D -> la OP no respeta el orden de
emision en ese Flycast (revisar autosort). Medir con captura.

test_host 13/13 (la UI no entra en el test host; verificacion real
= captura del usuario en Flycast).

md5 e8e09862bd5eaca48a77dc6021407c96 · HUD "BUILD 32" · BUILD 31 borrada.

## FIX BUILD 33 — CAUSA RAIZ de las cuñas: orden de vertices de la strip

B32 (paneles a OP + fuente a PT, z=0.02) REGRESION: los luchadores
del lobby desaparecieron (la OP ya va justa con la escena 3D;
meter ~200 quads de UI la satura y Flycast pierde geometria) y el
texto de las tarjetas no se veia. Experimento revertido.

CAUSA RAIZ (la verdadera, por fin medida): el ORDEN de los 4
vertices de cada quad de UI/fuente. Una strip PVR forma triangulos
(v0,v1,v2) y (v1,v2,v3): en orden PERIMETRAL (TL,TR,BR,BL) ambos
triangulos comparten el borde TR-BR y se solapan en el centro,
dejando una CUÑA sin dibujar del lado opuesto ({TL,BL,centro}).
En orden Z (TL,TR,BL,BR) comparten la diagonal TR-BL y cubren el
quad completo. El cielo ya lo sabia (render.c:206: "en orden
cyclic las 2 triangulaciones dejan una cuña sin dibujar") y la
sombra tambien (:412), pero ui.c/font.c (F8) se escribieron en
orden perimetral. Verificado por escaneo PIL de B32: en la fila
central de la tarjeta P1 el relleno oscuro existe solo de x=112
(centro) a 208; de 16 a 104 se ve el suelo crema a traves del
hueco — exactamente el triangulo predicho. La cuña era IDENTICA
en TR/opaca a cualquier z (B29..B32): por eso ninguna z ni lista
la arreglaba. Las teorias de profundidad e "incompatibilidad de
Flycast" quedan REFUTADAS.

Correcciones (orden Z en todas partes):
- ui.c ui_quad: TL,TR,BL,BR.
- font.c glifos: TL,TR,BL,BR con sus UV (antes TL,BL,BR,TR:
  cuña arriba en cada glifo = texto ilegible en tarjetas).
- fx.c particulas: BL,BR,TL,TR (antes perimetral: hoyo en cada
  particula, invisible por tamaño).
- render.c octagon_ring (anillos del sol: cuña por segmento,
  visible en B32 como muescas oscuras) y r_draw_beams (vigas).
  El cielo y las sombras ya estaban en Z.

Estructura B33 = la de B31 (todo UI en TR, z=48: visibilidad y
luchadores probados buenos en B31), solo cambia el orden de
vertices + "BUILD 33". main.c restaurado de src/main.c.b31bak.
La musica ADPCM de B31+ sigue incluida (sin confirmar aun).

test_host 13/13.

md5 ad3b76b55610d1a2ef65984cca5f48c2 · HUD "BUILD 33" · BUILD 32 borrada.

## F8 CERRADA — BUILD 33 validada por el usuario ("perfecto funciona")

Captura B33: titulo/instrucciones/tarjetas completos y legibles,
anillos del sol enteros, FPS 59 en lobby. La causa raiz era el
orden de vertices de las strips (perimetral -> cuña), no la z ni
la lista. F8 (interfaz) queda cerrada.

## F9 (ultima fase) — modos del original + quitar sonido de choque

Del JS original (reference/logica_del_juego.js, array Ci) hay 5
modos con opciones:
- RONDAS (1/3/5 rondas ganadas, sin respawn en la ronda).
- CONTRARRELOJ (1/2/3/5 min, respawn): tumbar a alguien +1 pto,
  caerte -1; gana el mayor al sonar la campana.
- VIDAS (3/5/7, respawn): caes = pierdes una vida; ultimo con vidas.
- CINTURON (20/30/60 s, respawn): ponte el cinturon para sumar
  segundos; un golpe o una plancha te lo quitan.
- TIEMPO INFINITO (sin final, respawn): caes y regresas; pausa ->
  "Terminar lucha" cierra la cuenta por puntos.
Sonido de choque a quitar: hit_hook en main.c toca A_HIT al
conectar un golpe (se mantiene el splat visual).

## F9 — modos del original (Ci) + fuera el sonido de choque (BUILD 34)

Reglas extraidas de reference/logica_del_juego.js (array Ci, HT, io,
Qp, bd, vv): 5 modos con opciones y defectos del original.

- RONDAS (opts 1/3/5 ganadas, def 3): sin respawn en la ronda; una
  caida = fuera de la ronda (el contador de rondas ganadas vive en
  el campo caidas del original; en el port: Ply.wins). Al quedar
  uno: banner de ronda 2.4 s y reset de posiciones (el original
  colapsa el ring entre rondas; aqui reset directo con tiles_reset).
- CONTRARRELOJ (1/2/3/5 min, def 2): respawn; si te tumban (lastHit
  vigente, ventana 5 s) el agresor +1; caida propia -1. Al llegar
  el reloj a 0 gana el maximo unico (Qp); empate -> PUNTO DE ORO
  (el proximo cambio de puntos decide). Campana A_BELL al acabar.
- VIDAS (3/5/7, def 3): cada caida -1 vida y respawn; a 0, KO y
  eliminado; ultimo con vidas gana.
- CINTURON (20/30/60 s, def 30): el cinturon cae del cielo sobre
  una losa viva interior (belt_in .6 s, caida g=16, aterriza a
  y=.8); recogerlo = proximidad .75+.55*escala y |y+.6-cint| < 1.5.
  El portador suma segundos (pts) y se mueve x0.93. Un golpe
  conectado (hit_hook) o tumbarlo lo pasa al agresor; si cae solo,
  se reinicia (vv). Borde y barra dorados en su placa. Dibujo:
  r_draw_belt (render.c): anillo OP de 8 segmentos con invW real
  (nueva r_project_ex).
- TIEMPO INFINITO: puntos como contrarreloj, reloj hacia arriba;
  START pausa (panel A: Terminar lucha / B: seguir); al terminar
  gana el maximo unico o EMPATE.

HUD por modo: rondas/vidas = pips (ganadas/restantes hasta goal);
cinturon = barra de segundos + etiqueta; tiempo/infinito = puntos
con signo (+3/-2) y reloj arriba a la derecha (sustituye el
distintivo BUILD en esos modos; golden = "PUNTO DE ORO" dorado).

MODESEL rediseñada: 5 filas de modo con su opcion (I/D cambia,
valores del original), descripcion literal recortada, y fila
RIVAL (VS AI / VS OP) como seleccionaba antes. A juega; el modo
elegido se fija al pulsar A.

Sonido de choque eliminado: hit_hook ya no toca A_HIT (solo
queda el comentario). El splat/gelatina siguen. hit_hook ahora
anota lastHit/lastHitT=5 en la victima (lo consume HT) y roba el
cinturon en modo cinturon.

Respaldos: src/{main,render}.{c,h}.b33bak; main.c.b31bak sigue.
test_host 13/13. Pendiente de validacion del usuario en Flycast:
los 5 modos, el cinturon visible, la pausa de infinito y que el
choque ya no suena.

md5 b8def566190f972b5ae28bc844d8ac9e · HUD "BUILD 34" · BUILD 33 borrada.

## BUILD 35 — musica mas baja, batching PVR y START para eliminados

1. Volumen de la musica a la mitad: 0.7 -> 0.35 en mus_next (audio.c).
2. Rendimiento (batching de primitivas): ui.c acumula quads/flechas
   en ui_buf[2048] y los envia con UN pvr_prim (ui_flush; ui_text
   vacia antes de pintar texto para no alterar el orden panel/texto;
   main llama ui_flush tras fx_draw y antes de cerrar la TR).
   font.c acumula los glifos (header+strip por glifo dentro del
   buffer fbuf[1024]) en vez de 5 pvr_prim por glifo. fx.c agrupa
   las particulas igual (fxbuf). Stream TA identico; el coste de
   miles de pvr_prim diminutos por frame cae a unas decenas de
   envios grandes. Verificar con el contador cpu de la captura.
3. START al lobby tambien para eliminados: el chequeo de START
   salio del bucle por ply (que saltaba a los elim) al nivel del
   mando conectado. P1 (o cualquiera) vuelve al lobby aunque haya
   perdido; en INFINITO con partida viva sigue abriendo la pausa.

test_host 13/13. md5 en el mensaje de entrega · HUD "BUILD 35".

## BUILD 36 — bug: el vestidor siempre editaba la primera casilla del mando

Reporte: no se podian elegir los personajes de los 3 jugadores;
siempre salian los mismos 3 y no el elegido. Causa: CHARSEL resolvia
la casilla a editar con slot_of(editor_ctrl) = PRIMERA casilla
reclamada por ese mando. Con un solo mando reclamando varias
casillas, el editor siempre abria la casilla 1: las demas quedaban
con sus valores por defecto (0/1/4) para siempre.

Fix: editor_slot guarda la casilla exacta elegida al entrar al
vestidor (input, vista previa y dibujo usan editor_slot validada
contra claimed == editor_ctrl). Relacionados:
- START en el lobby sale desde la casilla del cursor si es tuya
  (fallback: primera tuya) -> eliges que casilla es el titular.
- B suelta la casilla bajo el cursor (antes la primera tuya).
- Desconectar un mando libera TODAS sus casillas (antes solo una).
- srand() sembrado con el reloj al arrancar: sin esto, rand() era
  determinista y los CPU sin reclamar eran los mismos en cada
  arranque (parte del "siempre los mismos 3").

Nota de diseno (sin cambio): un personaje ya elegido por otra
casilla reclamada se muestra OCUP y no se puede repetir (las
mallas fs[] son por personaje, compartidas; repetir con distinto
skin exigiria mallas por jugador).

md5 en el mensaje de entrega · HUD "BUILD 36" · BUILD 35 borrada.

## BUILD 37 — el titular (P1) seguia al cursor y salia el de la casilla 3

Reporte: "elegi ajolote para jugador 1 y me dieron el tlacuache que
era del jugador 3". Causa: el cambio de B36 (START desde la casilla
del cursor). Al terminar de editar la casilla 3 el cursor quedaba
ahi; al pulsar START, starter_slot=3 y el humano (P1) recibia el
personaje de la casilla 3. Las mallas fs[] estan bien (init
fighter_build(&fs[i], i)); el editor por casilla de B36 si funciona.

Fix: START vuelve a slot_of(c) = primera casilla reclamada por el
mando (la de mas a la izquierda = "Jugador 1"), determinista. El
cursor solo decide que casilla se reclama (A), edita (A en lobby) y
suelta (B). Verificado el mapeo fs[i]=personaje i en el init.

md5 en el mensaje de entrega · HUD "BUILD 37" · BUILD 36 borrada.

## BUILD 38 — Ajolote fiel a la referencia (solo traje ORIGINAL)
Redibujo del Ajolote en `src/fighter.c` siguiendo la captura del original:
- branquias: 3 abanicos por lado (tallo `deep` + 2 petalos alargados rosas
  0xff6fa8/0xff8fbd + punta), en nodos ear; antes 3 tubitos con punta.
- torso/piernas: piel cafe 0x9c6b40 solo si main==0xf59fc0 (clasico);
  guantes en `main` (rosa) en vez de `soft`; pectorales un poco mayores.
- cinturon negro (lathe en N_HIP) + hebilla rosa al frente.
- hocico rosado claro 0xf8c6da + fosas + sonrisa (2 tubos en N_JAW).
- ojos 1.16x y base del ojo en rosa de cabeza (sin parche palido).
Las skins alternativas no cambian (condicion `mainc==0xf59fc0`; `skin` de
PALS no se toca porque las skins no lo sobrescriben). `fighter.c.b37bak` =
respaldo pre-Ajolote. Verificado con dump_render (host) + test_host 13/13.
Pendiente: captura del usuario en Flycast.

## BUILD 39 — Tlacuache fiel a la referencia (solo traje ORIGINAL)
Mismo procedimiento que el Ajolote (B38), con captura del vestidor original:
- `PALS[5]`: main 0x4a4e69 -> 0x14bdb4 (teal) y deep -> 0x0d7a74; solo afecta
  al ORIGINAL (las skins sobrescriben main/deep).
- Cabeza: mascara facial blanca al frente de la bola teal, base del ojo en
  negro (antifaz), ojos 1.22x, hocico blanco, nariz rosada 0xef6f9f, 3 bigotes
  por lado, sonrisa + dientes en N_JAW, orejas redondas negras con interior
  rosado (en vez de los cuernitos naranjas) y mechoncito en la coronilla.
  Cola rosada 0xc79aa2. Los trajes alternativos conservan los cuernos espiral.
- Cuerpo: torso gris 0xb9bdc7 (`skin` condicional, no se toca PALS.skin),
  guantes en `main` teal, sin flecos de pecho (solo alternativos), cinturon
  teal oscuro con hebilla blanca y centro teal.
- `fighter.c.b38bak` = respaldo pre-Tlacuache. dump_render acepta idx por
  argv[3] (uso: `dump_render pref -1 5`; ojo: argv[2]=0 dibuja solo la
  parte 0). Verificado con dump_render + test_host 13/13 + KOS.
  Pendiente: captura del usuario en Flycast.

## BUILD 40 — Jaguar fiel a la referencia (solo traje ORIGINAL)
- `PALS[4]`: main 0x1b1f26 (negro) -> 0xf79a14 (naranja, FIGHTER_MAIN) y
  deep 0xe8c15c (dorado) -> 0x6e421c (cafe); solo afecta al ORIGINAL.
- Cabeza: orejas redondas naranjas con interior claro, marca de flama en la
  frente (3 elipsoides cafes), 5 manchas cafes por lado, cejas fieras
  (tubos), ojos VERDES 0x62d840 (condicional sobre el blanco generico) 1.18x
  con base en naranja, hocico crema, nariz negra, boca abierta en N_JAW
  (interior oscuro + lengua roja + dientes + 2 colmillos blancos).
  Trajes alternativos conservan pico dorado + capucha de bolitas.
- Cuerpo: pelaje 0xc07f30 (`skin` condicional), guantes en `main`, calzas
  cafes 0x7a4a1f (variable `pantsc` en pelvis/muslo/rodilla, = mainc en el
  resto), cinturon cafe con hebilla dorada 0xe8c15c, botas en `deep` cafe;
  las manchas de brazo k==4 heredan el cafe de `deep`.
- `fighter.c.b39bak` = respaldo pre-Jaguar. Verificado con dump_render
  (idx 4) + test_host 13/13 + KOS. Pendiente: captura del usuario en Flycast.
- Roster clasico ya fieles: Ajolote (B38), Tlacuache (B39), Jaguar (B40).
  Restan: Nopalón, Tecolote y Catrina con el mismo tratamiento.

## BUILD 41 — Catrina fiel a la referencia (solo traje ORIGINAL)
- `PALS[3]`: main 0xf7f1e6 (crema) -> 0x8b35d9 (morado) y deep -> 0x5b21b6.
- Cabeza: mascara de calavera blanca sobre la capucha morada, cuencas negras
  (base del ojo 0x14101c, bolita blanca .088 y pupila), anillo de 6 flores
  de colores por ojo (posicionadas sobre el elipsoide de la mascara),
  corona de 7 flores con centro claro + hojas verdes laterales, cavidad
  nasal negra y sonrisa con dientes en N_JAW. Alternativos: hocico rosa y
  cuernos crema de antes.
- Cuerpo: torso del traje en `main` (variable `torsoc`; `skin`=tan solo para
  los brazos descubiertos), costillas blancas (3 barras + esterno) en
  N_TORSO, capa rosa 0xe7549c detras, guantes morados, calzas moradas
  (main), cinturon de esferas soft/deep existente (ahora palido/morado =
  rayado como el original), botas moradas con 2 franjas blancas por pierna.
- `fighter.c.b40bak` = respaldo pre-Catrina. Verificado con dump_render
  (idx 3, frente/atras/3-4) + test_host 13/13 + KOS. Ojo: `make disc` puede
  morir si /tmp esta lleno — usar `TMPDIR=/home/user/tmpbuild make disc`.
  Pendiente: captura del usuario en Flycast.
- Roster clasico fieles: Ajolote (B38), Tlacuache (B39), Jaguar (B40),
  Catrina (B41). Restan: Nopalón y Tecolote.

## BUILD 42 — Tecolote fiel a la referencia (solo traje ORIGINAL)
- `PALS[2]`: main 0xefe6d8 (crema) -> 0x2a4be0 (azul royal, FIGHTER_MAIN);
  deep intacto (botas oscuras).
- Cabeza: disco facial claro 0xe3ecfa, penachos de orejas como conos azules
  con interior celeste (en nodos ear), plumon de mejilla, cejas fieras
  oscuras en V (tubos gruesos), pico naranja 0xf5821f cono hacia abajo +
  base. Alternativos: hocico oscuro + abanico turquesa de antes.
- Ojos: dorados 0xffc21f (condicional como el verde del Jaguar) a 1.25x.
- Cuerpo: pecho descubierto tan 0xd9b48f (`skin` condicional), guantes en
  `main` azul, calzas azules (main via pantsc), cinturon oscuro 0x1c2440
  con hebilla clara y centro azul, botas en `deep`.
- `fighter.c.b41bak` = respaldo pre-Tecolote. Verificado con dump_render
  (idx 2) + test_host 13/13 + KOS (disco con TMPDIR=/home/user/tmpbuild).
  Pendiente: captura del usuario en Flycast.
- Roster clasico fieles: Ajolote (B38), Tlacuache (B39), Jaguar (B40),
  Catrina (B41), Tecolote (B42). Resta solo: Nopalón.

## BUILD 43 — Nopalon fiel a la referencia (solo traje ORIGINAL)
La captura del usuario traia puesto el traje Rayo; se aplico el diseno al
ORIGINAL siguiendo el patron de los otros cinco.
- `PALS[1]`: main 0xfff3d6 (crema) -> 0x17a34f (verde, FIGHTER_MAIN) y
  deep 0x1e8fa0 (teal) -> 0x43284e (morado oscuro, botas como la captura).
- Cabeza: palas de nopal laterales (elipsoides achatadas inclinadas en
  nodos ear) con tuna rosa 0xe63b6e en cada punta, pala central oscura en
  `deep` con su tuna, retoño de mejilla, cejas fieras oscuras y BIGOTAZO
  negro handlebar (volumen central + 2 tubos por lado con la punta hacia
  arriba). Alternativos: cresta + pico + papada de antes.
- Ojos: base en `main` (sin parche palido) a 1.2x.
- Cuerpo: `skin` = mainc (todo el cuerpo nopal verde, incl. pectorales),
  guantes verdes, franja blanca en antebrazo y en la pierna sobre la bota,
  cinturon negro con hebilla clara y centro verde, botas en `deep` morado.
- `fighter.c.b42bak` = respaldo pre-Nopalon. Verificado con dump_render
  (idx 1) + test_host 13/13 + KOS. Pendiente: captura del usuario.
- ROSTER CLASICO COMPLETO fiel a la referencia: Ajolote B38, Tlacuache
  B39, Jaguar B40, Catrina B41, Tecolote B42, Nopalon B43. Todos los
  redibujos solo afectan al traje ORIGINAL (condiciones por color main);
  las 8 skins alternativas conservan el diseno previo.

## BUILD 44 — Trajes alternativos del Ajolote fieles (11 trajes en total)
Capturas del vestidor ORIGINAL (Trajes): Rayo, Dona, Sarape, Talavera,
Medianoche, Flamas, Alebrije, Cempasúchil y Panteón Real.
- Nuevas skins 9 y 10: CEMPASÚCHIL {0x7b2d8e, 0xffcf3f, 0x0a8f97} y
  PANTEÓN REAL {0x26201c, 0xffc21f, 0xe7549c} (full=1). Conteo 9 -> 11 en
  fighter.h/.c (arrays + guarda skin<11) y main.c (rand % 11, ciclo B % 11
  y barra de progreso /11.0f). Total: Original + 10 alternativos.
- Mapeo de paleta solo para el Ajolote (idx 0), segun las capturas:
  * `P.skin = P.main` en build_ext para skins != Sarape (3): el traje
    tiñe torso y brazos (Rayo verde, Dona chocolate, Talavera blanco,
    Medianoche azul, Flamas oscuro, Alebrije rosa, Oro, Cempasúchil
    morado, Panteón negro). Sarape conserva el torso descubierto.
  * Guantes en `main` para todo el Ajolote (condicion `k == 0`).
  * Branqúias siempre rosas 0xff6fa8/0xff8fbd (antes mainc en alternativos).
  El hocico sigue en `soft` (crema/palido en las capturas ✓) y el cinturon
  negro con hebilla en main (de B38) calza con todos.
- Los estampados impresos del original (sprinkles de Dona, llamas de
  Flamas, estrellas de Medianoche, patrones de Talavera) no se replican:
  son texturas; quedan los colores planos por pieza, que es lo que el
  modelo lowpoly del puerto puede expresar.
- `fighter.c.b43bak` / `main.c.b43bak` = respaldos pre-B44. dump_render
  acepta skin por argv[4]. Verificado: Rayo/Dona/Cempasúchil/Panteón por
  dump_render + test_host 13/13 + KOS. Pendiente: captura del usuario.

## BUILD 45 — Correccion Nopalon: Original (rediseño) vs Rayo (base)
Aclaracion del usuario: la PRIMERA captura Nopalon es su traje principal
(rediseño); las demas son alternativos, y el Rayo es el diseño base que
ya teniamos en B43/B44. Se corrige la lectura anterior de B43:
- ORIGINAL (skin 0): cabeza/palas verdes con tunas rosas, TORSO Y BRAZOS
  CAFES descubiertos 0xb26a35, guantes/calzas/botas verdes (PALS[1].deep
  -> 0x1e7a3c verde oscuro), cinturon negro con hebilla verde y centro
  blanco. (Antes B43 lo dejaba todo verde = eso era el Rayo.)
- RAYO (skin 1): traje verde completo (skin=main 0x1fc26a), botas y pala
  central moradas (deep 0x43163c), hebilla blanca con centro verde.
- La geometria del rediseño (palas+tunas, bigote, cejas, franjas blancas,
  cinturon) ahora aplica a TODOS los trajes del Nopalon, teñida por la
  paleta de cada skin: `P.skin = P.main` tambien para idx 1 (excepto
  Sarape, torso tan descubierto 0xc98f5f), guantes en main para k==1,
  franjas/cinturon para k==1, base del ojo en main y es=1.2 para k==1.
  El caso 1 de build_head ya no distingue trajes (sin rama else).
- Verificado con dump_render: skins 0/1/3/10 del Nopalon + test_host 13/13.
  Pendiente: captura del usuario en Flycast.

## BUILD 46 — Trajes de la Catrina fieles (mismo criterio que Ajolote/Nopalon)
Capturas del vestidor ORIGINAL (Trajes de Catrina): Rayo, Dona, Sarape,
Panteon Real, Talavera, Medianoche, Flamas, Alebrije y Cempasuchil.
- La calavera completa (mascara, cuencas negras con bolita blanca, flores
  alrededor de los ojos, corona floral, hojas verdes, cavidad nasal y
  sonrisa) ahora aplica a TODOS los trajes de la Catrina; la mascara es
  blanca en el Original y en el `soft` de la skin en los alternativos
  (menta en Rayo, crema en Dona, dorada en Cempasuchil/Panteon).
- Capa rosa y costillas en todos los trajes (k==3); color de costilla:
  cobalt en Talavera (deep), dorado en Panteon (soft), blanco en el resto.
- `P.skin = P.main` tambien para idx 3 (excepto Sarape): torso/brazos
  del color del traje; Sarape con torso tan 0xc98f5f descubierto.
  Guantes en main (k==3) y franjas blancas de botas en todos los trajes.
  El cinturon de esferas soft/deep ya calza con cada paleta (rayado).
- Verificado con dump_render: Catrina skins 0/1/3/10 + test_host 13/13.
  Pendiente: captura del usuario en Flycast.
- Patron ya aplicado a Ajolote (B44), Nopalon (B45) y Catrina (B46).
  Restan Tlacuache, Jaguar y Tecolote con sus trajes si el usuario
  manda capturas.

## BUILD 47 — Trajes del Jaguar fieles
Mismo patron que Ajolote/Nopalon/Catrina, con las capturas de sus 9 skins:
- El diseño del Original (manchas, flama en la frente, orejas, ojos verdes,
  hocico claro, nariz negra, colmillos/lengua) aplica a TODOS los trajes;
  se borro el pico dorado/capucha de bolitas de los alternativos.
  Manchas en `deep` de la skin (moradas en Rayo, cobalt en Talavera,
  rosas en Panteon, teal en Alebrije); en Medianoche van en `soft`
  (doradas, como las estrellas de la captura). Cejas siempre oscuras.
  Hocico en `soft` salvo Original/Flamas (crema fijo).
- `P.skin = P.main` tambien para idx 4 (excepto Sarape: torso tan
  0xd9a06a). Guantes en main (k==4). Calzas cafes solo en el Original
  (`pantsc` ya lo hacia); en los demas trajes van en main.
- Cinturon en todos los trajes del Jaguar: cafe con hebilla dorada en el
  Original; en los demas, banda en `deep` y hebilla en `soft` (roja en
  Flamas, donde soft no se remapea por full=0), centro en main.
- Ojos verdes y base en main para todo el Jaguar (sin parche palido).
- Verificado con dump_render: Jaguar skins 0/1/3/10 + test_host 13/13.
  Pendiente: captura del usuario en Flycast.
- Patron aplicado a Ajolote (B44), Nopalon (B45), Catrina (B46) y Jaguar
  (B47). Restan Tlacuache y Tecolote con sus trajes.

## BUILD 48 — Trajes del Tlacuache fieles
Mismo patron que Ajolote/Nopalon/Catrina/Jaguar, con las capturas de sus 9 skins:
- El diseño del Original (cara blanca con antifaz negro, ojos grandes,
  orejas negras con interior rosado, nariz rosa, bigotes, sonrisa con
  dientes, mechoncito y cola rosada) aplica a TODOS los trajes; se
  borraron los cuernos espiral y los flecos de pecho de los alternativos.
  La cara/hocico van en blanco en el Original y en el `soft` de la skin
  en los demas (menta en Rayo, crema en Dona, dorada en Cempasuchil/
  Medianoche/Panteon; crema fijo en Flamas, cuyo soft no se remapea).
- `P.skin = P.main` tambien para idx 5 (excepto Sarape: pelaje gris
  0xb9bdc7 y guantes dorados 0xf0a71c). Guantes en main (k==5) con
  pectoral grande como el Original; calzas y botas ya iban por paleta.
- Cinturon en todos los trajes del Tlacuache: banda en `deep`; hebilla
  blanca en el Original, dorada en Sarape/Panteon/Medianoche (`soft`),
  centro en main (rosa en Panteon).
- Verificado con dump_render: Tlacuache skins 0/1/3/10 + test_host 13/13.
  Pendiente: captura del usuario en Flycast.
- Patron aplicado a Ajolote (B44), Nopalon (B45), Catrina (B46), Jaguar
  (B47) y Tlacuache (B48). Resta solo el Tecolote con sus trajes.

## BUILD 49 — Trajes del Tecolote fieles (cierra el roster)
Mismo patron que los demas, con las capturas de sus 9 skins:
- El diseño del Original (disco facial claro, penachos puntiagudos con
  interior claro, cejas fieras, pico naranja y ojos dorados enormes)
  aplica a TODOS los trajes; se borraron el hocico oscuro y el abanico
  turquesa de los alternativos. Disco e interior de penacho en el
  `soft` de la skin (dorados en Medianoche/Panteon/Cempasuchil).
  Cejas en `deep` de la skin: rosas en Panteon, teal en Alebrije/
  Cempasuchil, rojas en Flamas, azul en Talavera (navy fijo en el
  Original). Pico naranja fijo en todos.
- `P.skin = P.main` tambien para idx 2 (excepto Sarape: pecho tan
  0xd9b48f). Guantes en main (k==2) con pectoral grande; las plumas
  de ala del brazo (k==2) ya iban en todos los trajes.
- Cinturon en todos los trajes del Tecolote: banda en `deep` (navy
  fijo en el Original), hebilla clara en el Original, dorada en
  Sarape y en `soft` en el resto; centro en main (rosa/rojo en
  Panteon/Flamas).
- Verificado con dump_render: Tecolote skins 0/1/3/10 + test_host 13/13.
  Pendiente: captura del usuario en Flycast.
- Con esto, los 6 luchadores tienen sus 11 trajes fieles a capturas:
  Ajolote (B44), Nopalon (B45), Catrina (B46), Jaguar (B47), Tlacuache
  (B48) y Tecolote (B49).

## BUILD 50 — Espectadores planos + camara fija (inicio de mejoras de mapas)
- Espectadores en `arena.c`: persona plana gris repetida, sin detalles
  (cuerpo + barra de brazos + cabeza, cajas delgadas de 0.07-0.08 de
  grosor), en 2 tonos de gris alternados. 24 en total (13 + 11) en dos
  filas en arco detras del ring (radios 12.7 y 14.9, segunda fila
  elevada 0.75) mirando al centro; nada entre la camara y el ring.
  A_NODE_COUNT 96->128 y A_PART_COUNT 96->192 para alojarlos.
- Camara de juego FIJA al frente (yaw 0.7): se quito la rotacion
  automatica y el zoom con D-pad arriba/abajo; el foco solo sigue
  suave al grupo (factor 0.45). Radio 13.5 (16 con 3 jugadores),
  altura 0.78*radio y fovy 48 para encuadrar toda la arena.
- Controles humanos ahora relativos a la pantalla: arriba = alejarse
  de la camara, derecha = derecha de la pantalla (rotacion por el
  yaw fijo). La IA sigue en coordenadas de mundo.
- Fix de paso: `arena_update` reponia las cuerdas en partes[7..] pero
  desde que existen los totems las cuerdas empiezan en la parte 19;
  corregido (los totems ya no se movian con las cuerdas y los ultimos
  segmentos si se actualizan).
- Verificado con dump_render (frente/cenital con espectadores tras las
  cuerdas) + test_host 13/13. Pendiente: captura del usuario en
  Flycast para validar encuadre de la camara fija.

## BUILD 51 — Segundo mapa: LA LUNA (azar al empezar la partida)
- `start_game` elige mapa con `rand() & 1`: 0 = arena de lucha,
  1 = luna. Al salir al lobby se restaura el mapa de lucha.
- Luna en `arena.c` (`arena_set_map`, toggle por escala de nodo de
  los rangos tote0/sp0/alm0/moon0..1; ambos entornos conviven):
  - Superficie: disco blanco lavanda (r18) a y=-1.42 bajo el ring.
  - 10 crateres: discos redondos mas oscuros que el fondo (borde
    0xc3c8e2 + centro 0xa9aed0) a y=-1.38, radios 1.5-3.0.
  - Bandera de Mexico visible desde la camara fija: palo de 5.0 en
    (4.2,-1.4,-10.8) mirando a la camara (yaw 0.7), franjas verticales
    verde/blanco/rojo de 0.62x1.05 y escudo (cajita cafe) en el centro.
  - Espectadores ALIEN: misma persona plana + 2 antenitas con bola
    (stem conico inclinado + esferita), en grises lavanda palidos,
    sobre la superficie lunar. En la luna se ocultan los totems y
    los espectadores de tierra.
- Baldosas (`tiles_set_moon`): en la luna faltan 3 losas permanentes
  (axial (-1,-3), (2,1), (0,4)): sin top, sin base, sin piso y sin
  regenerar entre rondas. Al volver a lucha se restauran todas.
- Cielo modo 3 en render.c: gradiente blanco lavanda (sin el
  atardecer naranja). La mecanica "sin gravedad" de la captura NO se
  implemento (solo lo pedido: fondo, crateres, bandera, aliens y
  huecos).
- `tiles` paso a global en main.c (start_game la necesita para
  elegir el mapa). A_NODE_COUNT 160, A_PART_COUNT 384.
- Verificado con dump_render MOON=1 (frente: bandera y aliens;
  cenital: hueco de baldosa) + test_host 13/13 + KOS. El test host
  NO compila main.c: la eleccion al azar se valida en Flycast
  (jugar varias partidas seguidas y ver que alterna los mapas).

## BUILD 52 — Tercer mapa: TRAJINERIA (agua texturizada animada)
Ahora el azar elige entre 3 mapas (lucha/luna/trajinera).
- AGUA CON TEXTURA (primera textura del port): el GIF (400x300, 59f a
  30 ms) se redujo a 20 fotogramas de 128x128 RGB565 lineal
  (`src/water_data.c`, generado con PIL, -calidad a proposito-). En
  `r_init` se copian a VRAM (`pvr_txr_load`) y se compila un header
  PVR por fotograma (no-twiddled, bilinear, UV espejado). `r_draw_water(t)`
  dibuja una rejilla 8x8 a y=-1.4 (UV cada 6 unidades, tile sin
  costuras por el espejo) y avanza el fotograma a ~11 fps. Se llama
  desde main solo en partida con cur_map==2, tras el cielo (lista OP).
- Trajineras (`arena.c`, rango tj0..tj1, solo mapa 2): 5 barcos en
  arco alrededor del ring (casco de color + deck crema + techo con
  4 postes) con 3 personitas grises normales a bordo de cada uno
  (mallas de la persona plana de tierra). Los arcos de espectadores
  de tierra/luna y los totems se ocultan en este mapa.
- Arboles EN el agua: figura 2D plana (tronco + 4 pisos de caja
  delgada verde) con yaw fijo 0.7 = siempre de cara a la camara fija;
  7 arboles en el agua a radios 12-14.5.
- Baldosas (`tiles_set_map` reemplaza a tiles_set_moon): en la
  trajinera faltan 15 losas en 3 triangulos (oeste axial (-2..-4,0..1),
  este (1..3,-1..-2) y sur (-1..1,3..4)) permanentes. La luna conserva
  sus 3 huecos simples (mapa 1).
- Cielo modo 4: gradiente teal. A_NODE_COUNT 192, A_PART_COUNT 512.
  OBJ: src/water_data.o nuevo en el Makefile.
- OJO comando test_host/dump_render: ahora hay que compilar tambien
  `src/water_data.c` (render.c referencia water_frames fuerte).
- Verificado con dump_render TRAJI=1 (el rasterizador de host ahora
  muestra la textura con espejo: agua, huecos triangulares, barco con
  personitas, arbol) + test_host 13/13 + KOS. PENDIENTE Flycast:
  validar la textura en hardware (headers PVR), que el agua se
  anime y que el azar rote los 3 mapas.

## BUILD 53 — Cuarto mapa: LA AZOTEA (azar entre 4 mapas)
- `cur_map = rand() % 4`: 0 lucha, 1 luna, 2 trajinera, 3 azotea.
- Edificios (`arena.c`, rango az0..az1, solo mapa 3): 11 edificios en
  arco detras/lateral (azimut 105..335 grados, radios 15-19, sin el
  sector de la camara), cajas de colores con losa de techo terracota
  y 6 ventanas en la cara al centro (crema encendida / oscura).
  Alturas de techo entre y=0 y y=2.8 sobre una calle oscura a y=-7
  (disco 0x241636 r24).
- Props de techo por edificio (ciclo de 4): antena de TV plana
  (mastil + 3 barras, como los arboles de la trajinera), tendero
  (2 postes + cuerda + 4 planos de ropa de colores inclinados),
  tinaco (cilindro oscuro con tapa sobre base gris) o vacio.
- Personitas: 2 sobre cada azotea cercana (radio <=16.5, 10 en total,
  mallas de la persona plana) + 6 en la calle entre edificios.
- La arena va COMPLETA en este mapa (sin baldosas faltantes).
  Cielo modo 5: atardecer violeta. A_NODE_COUNT 224, A_PART_COUNT 768.
- Verificado con dump_render AZOTEA=1 (edificios, tendero, antena,
  tinaco visibles; cenital sin huecos) + test_host 13/13 + KOS.
  Pendiente Flycast: que rote entre los 4 mapas y encuadre.

## BUILD 54 — Quinto mapa: DIA DE MUERTOS + esqueleto jugable
Azar entre 5 mapas. Entorno (`arena.c`, rango dm0..dm1):
- Disco de suelo oscuro 0x1d1033 (r24) a y=-1.42 con 14 petalos
  naranjas elipticos (discos escalados) repartidos.
- 6 pinos planos (misma tecnica 2D que trajineria/azotea), 8 lapidas
  grises con tope redondeado, 3 sartas de papel picado (2 mastiles +
  8 rectangulos de colores), 4 ramos de cempasuchil (tallo verde +
  esferas naranja/amarilla) y 12 personitas grises con tint naranja
  (cantidad reducida como pidio el usuario).
- Arena: baldosas OSCURAS (top 0x241236) con borde NARANJA (base
  0xe07820 escalada 1.0152 bajo el top; mesh_top[4]/[5] nuevos) y
  6 huecos permanentes en los bordes (axial (5,-2),(4,-4),(-5,2),
  (-4,3),(0,5),(1,4)). Cielo modo 6: noche violeta.
ESQUELETO (`skel_update` en main.c, solo mapa 4):
- A los 10 s de empezar la partida emerge una lapida en una baldosa
  cercana al centro (4 puntos posibles al azar); el esqueleto es la
  malla calavera de la Catrina parada junto a ella.
- Mira siempre al luchador mas cercano; cada 2.2 s, si hay alguien a
  menos de ~2.3 uds, da un golpe que manda volando (vx/vz 8.5, vy 5.5,
  knock .5, stun .35, splat blanco) — empuja hacia la caida.
- Si un luchador lo toca a velocidad (dash/plancha o rapidez >4.5)
  el esqueleto SE TUMBA 4 s (acostado, la lapida se hunde) y vuelve
  a emerger a los 9-13 s en otro punto. Sin recompensa de puntos.
A_NODE_COUNT 256, A_PART_COUNT 896.
Verificado: dump_render MUERTOS=1 (entorno y baldosas oscuras/naranjas
con huecos de borde) + test_host 13/13. El test host NO compila
main.c: el comportamento del esqueleto (emerger/golpear/tumbarse)
solo se valida en Flycast.

## BUILD 55 — Sexto mapa: VOLCAN (lava + meteoros)
Azar entre 6 mapas.
LAVA (`render.c`): los 20 fotogramas del agua convertidos a GRIS en
r_init (luminancia 299/587/114, contraste estirado (lum-45)*255/130,
+655 KB de VRAM) y teñidos naranja por vertice (0xffffa030) en un
plano comun `draw_tex_plane(hdr, frame, argb)` (el agua usa el mismo
plano con tint blanco). Animacion LENTA: ~4 fps (la trajineria va a
~11). El rasterizador host emula gris->tint cuando el vertice no es
blanco. Cielo modo 7: humo oscuro -> resplandor rojo/naranja.
Entorno (`arena.c`, rango lv0..lv1): disco de costra oscura bajo la
lava, 16 picos filosos (mesh_taper de 6 lados inclinados, 1.8-4.7 de
alto), 8 rocas semisumergidas y 3 conos volcanicos lejanos al fondo.
Arena: crater central (7 baldosas: centro + anillo) por donde se ve la
lava hirviendo; anillo exterior basalto rojo (mesh_top[6] 0x57182b).
Spawns a dist 4.6-6.2: ninguno cae en el hueco.
ROCAS FLOTANTES (`lava_update` en main.c): 6 rocas oscuras sobre la
lava avanzando hacia la camara (eje yaw 0.7) a 1.5-2.3 uds/s con
balanceo; al pasar la camara desaparecen y reaparecen atras con otro
offset lateral (|offset| 4.5-11.5, nunca cruzan el ring).
METEOROS (`lava_update`): cada 4-8 s (el primero a los 6 s) elige un
punto cerca de un luchador vivo (radio <=6, nunca a <3 del centro):
aviso = disco rojo pulsante (r~2) en el suelo 1.5 s con tick; luego
el meteoro cae en 0.38 s acelerando en diagonal y explota: a quien
este a <2.1 uds lo manda volando (vx/vz 11, vy 8, knock .6, stun .4,
credito lastHit=-1) con splat naranja y boom. Sin dano a losas.
A_NODE_COUNT 288, A_PART_COUNT 960. Verificado: dump_render LAVA=1
(lava naranja, crater central con lava, basalto exterior, picos) +
test_host 13/13. Rocas/meteoros solo se validan en Flycast (el test
host no compila main.c).

## BUILD 56 — Septimo y ultimo mapa: NEVADO (simple)
Azar entre 7 mapas. Sin peligros, sin huecos: mapa simple como pidio
el usuario.
Terreno uniforme en 4 niveles de nieve escalonados (discos r24/19/
15.5/12.5 a y=-1.48/-1.24/-1.0/-0.8, colores de mas azul a casi blanco
para que se note el escalon) + 10 dunas elipticas a la altura de su
nivel. Cada prop se apoya en la altura de su nivel segun el radio.
PINOS (rango sn0..sn1 en arena.c): 7 pinos ALTOS planos (yaw fijo
0.7, la estrategia de siempre) de ~3-4 uds: tronco + 4 pisos verdes
decrecientes + polvo de nieve (franjas blancas sobre 2 pisos) +
capita blanca en la punta. PERSONITAS: 16 planas grises con tint
celeste en 2 filas en arco abajo (r=11.8 y 14.2).
Arena completa con baldosas nevadas (mesh_top[7] 0xe6f3fb en rings
0-3, blanco en 4-5, sin puntos amarillos). Cielo modo 8: dia
invernal palido (azul -> blanco).
A_NODE_COUNT 320, A_PART_COUNT 1088. Verificado: dump_render
NIEVE=1 (pinos con nieve, niveles, personitas, arena blanca) +
test_host 13/13. Roster de mapas cerrado en 7: lucha, luna,
trajinera, azotea, dia de muertos, volcan, nevado.

## BUILD 57 — Fix luchador fantasma en partida + particulas de meteoro
- BUG: el preview del vestidor (`pv`) se dibujaba en M_GAME por un
  `else` generico del bloque de dibujo de menus (su estado quedaba
  congelado en el centro de la arena, parado sobre el disco rojo, en
  todos los mapas; y pisaba el contador `caras` con `=` en vez de
  `+=`). Fix: dibujarlo solo con `else if (mode == M_CHARSEL)` y
  acumular con `+=`. El test host no compila main.c: validar en
  Flycast que en partida solo esten los luchadores de verdad.
- Meteoro del volcan: al impactar suma `fx_burst(FX_BOOM, 26)` —
  chispas radiales naranja/rojas/crema — al splat que ya habia.

## BUILD 58 — Sombras planas + optimizacion global del renderer
SOMBRAS (`draw_shadow` en main.c): copia del modelo del jugador con
la raiz aplastada en Y (x0.03, x/z x1.05), tint negro total, fijo a
y=0.05 sobre las baldosas siguiendo x/z del luchador (si salta, la
sombra queda en el suelo y cambia con la pose). Se dibuja para cada
jugador vivo en partida (no eliminados, no fuera) y para el
esqueleto activo del mapa muertos. Copia nodos+partes del Fighter
cada frame (19 nodos / <=120 partes) y tiñe shp[] de negro.
OPTIMIZACION de `r_draw_parts` (el costo grande estaba ahi):
1. Nodos con escala 0 (decoracion de los otros 6 mapas, ~700 partes)
   se saltan sin matrices ni transforms (antes se transformaba todo
   y se descartaba recien en el backface).
2. Culling por esfera contra frustum para TODAS las partes (antes
   solo mallas >24 verts: ninguna caja de 24 verts entraba).
3. Un solo transform por vertice (al clip): se eliminan los verts
   al mundo. La luz usa la normal local de la cara precalculada en
   `mesh_bound` (campo nuevo nx/ny/nz en MFace) rotada por la 3x3
   de la parte; el backface usa el signo del area en clip
   (determinante homogeneo, sin divisiones ni crosses).
4. fx_draw reusa la distancia al cuadrado del culling (1 sqrt menos
   por particula).
Verificado: previews host identicas al renderer anterior (MUERTOS
frente/tresquartos) + preview SOMBRA=1 con la silueta del Tecolote
en el suelo + test_host 13/13. El FPS real (objetivo 30-40 desde
12-21) solo se puede medir en Flycast: mirar el contador cpu:ms y
caras: del HUD (caras ahora es el total real tras el fix de B57).

## BUILD 59 — Fix parpadeo + pausa universal + desempate total
PARPADEO DE CARAS (regresion de B58): el culling por esfera en clip
usaba el radio LOCAL de la malla sin escalar por el mundo ->
partes grandes/cercanas (vestidor en primer plano) mal cortadas en
los bordes, prendian/apagaban al moverse. Fix: culling contra los
4 planos laterales del frustum en mundo (Gribb-Hartmann, calculados
en r_set_camera) con radio escalado por la norma de Frobenius de la
3x3 del mundo (conservador). De paso la luz usa la matriz de
cofactores de la parte (normales correctas con squash/escala no
uniforme) en vez de mat4_dir directo.
PAUSA UNIVERSAL: START en partida (todos los modos, cualquier
jugador conectado) abre el menu PAUSA con REANUDAR / SALIR DE LA
LUCHA (D-pad elige, A confirma, B/START reanuda). Reemplaza la
pausa solo-infinito de B34 (`paused_inf` -> `paused`/`pause_sel`);
la escena se congela via la misma via `frozen` (sim/rondas/relojes)
y el menu se dibuja sobre la escena. SALIR vuelve al lobby ya.
Ojo: en INFINITO salir ya no corona al lider (antes "Terminar
lucha" lo hacia); es el comportamiento pedido (reanudar/salir).
DESEMPATE TOTAL: si todos pierden a la vez el juego elige uno de
los eliminados al azar. RONDAS: el chequeo `ec == nply-1` nunca
cerraba la ronda si caian todos (softlock) -> nuevo caso
`ec == nply` con ganador de ronda al azar (suma su ronda). VIDAS:
el ganador ya no se decide en on_fall al instante (el ultimo en
procesar podia cortarse como "superviviente" aunque tambien
cayera); se resuelve tras todas las caidas del frame: 1 vivo ->
ese; 0 vivos -> al azar entre elim/ko. TIEMPO ya tenia punto de
oro y CINTURON termina por reloj del portador, sin cambio.
Verificado: previews host (MUERTOS Tecolote, LAVA Tlacuache skin3)
identicas sin cortes + test_host 13/13 + KOS OK. Pausa/parpadeo/
desempate se validan en Flycast (el test host no compila main.c).
Nota: el usuario reporto en B58 Flycast a 59-60 FPS (cpu 12-16ms
en vestidor) — la optimizacion supero el objetivo 30-40.

## BUILD 60 — Brisa en la azotea + hielo que se rompe en el nevado
AZOTEA (mapa 3, `azotea_update` en main.c): cada 8-13 s (la primera
a los 7 s) viene una rafaga en direccion al azar. Aviso 1.2 s con
24 lineas de brisa (cajas finas celestes) cruzando la arena en esa
direccion; despues 1.5 s de empuje real (aceleracion 9.5 uds/s^2
sobre luchadores vivos no eliminados) con las lineas mas rapidas.
Sirve para sacar a alguien por el borde hacia donde sopla (o para
que te saquen a vos si no te anticipas al aviso).
NEVADO (mapa 6, tiles.c): 6 baldosas de hielo celeste (axial
(0,2),(-2,0),(2,-2),(4,1),(-1,-3),(1,4); ninguna es spawn). Al
pisarlas (luchador grounded sobre ellas, tambien CPU) entran en
temblor 0.55 s (estado T_LS existente, con sonido A_CRACK) y caen;
al terminar de caer quedan como hueco permanente (hole=1): NO se
regeneran entre rondas de la misma partida (tiles_reset respeta
hole); una partida nueva (tiles_set_map) las restaura. Top propio
mesh_top[8] 0x8fd4ee para reconocerlas. La ultima baldosa viva
nunca se rompe (guarda tiles_left>1, como tiles_crack).
Verificado: dump NIEVE=1 cenital (hielos celestes visibles) +
test_host 13/13 + KOS OK. Viento y rotura solo se validan en
Flycast (el test host no compila main.c; tiles_ice_touch si
compila en host pero nadie la ejercita ahi).

## BUILD 61 — El viento de la azotea ahora SI empuja
Bug de B60: el empuje sumaba velocidad directa a vx/vz, pero el
servo de control normal de la sim (accel 62 suelo/27 aire hacia la
velocidad objetivo) la cancelaba en 1-2 pasos: en Flycast se veia
la brisa pero no movia a nadie en el suelo.
Fix: el viento vive en la sim como velocidad objetivo extra
(sim_wind_vx/vz, sim.h/c): el servo apunta a input*6.7 + viento, y
en knock/stun suma aceleracion 2.5*viento. main.c mantiene una
RAMPA: en la rafaga el viento sube a 14 uds/s^2 hasta 9 uds/s
(mas que correr en contra 6.7: hay que dashear o buscar refugio
del lado de barlovento) y amaina a 18 uds/s al terminar (tambien
en la calma). El aviso sigue siendo solo visual 1.2 s.
Verificado: test_host 13/13 (con viento=0 la sim se comporta igual
que siempre) + KOS OK. La sensacion del empuje se valida en Flycast.

## BUILD 62 — Coziyote, Calariachi y golpe normal con X

Roster 6 -> 8 luchadores (indices 6 y 7), ambos con los 11 trajes:
- COZIYOTE ("La cola que nunca falla", grito iAUUU!): antifaz teal sobre
  mascara naranja, orejas puntiagudas, hocico claro con colmillos, pecho
  de pelaje tan, vendas crema, cinturon dorado grande y cola enorme que
  se curva hacia arriba (punta crema; nodo tail, sigue el wag).
- CALARIACHI ("La serenata mortal", grito iAYAYAY!): calavera con flores
  de colores en las cuencas, ojos brillantes (purpura izq / verde der),
  bigote y sonrisa dentada, sombrero enorme con ribete dorado y 14
  pompones de colores, moño rojo, torso de hueso con costillas marcadas
  y hombreras de chaqueta, botones dorados, cinturon con calavera y
  bandas doradas en las botas.

Golpe normal con X (todos los modos, tambien la CPU):
- Sim: campos punchT/punchCd/punchDur/punchDone (sim.h); main.c los
  dispara con el borde de X (0.50 s de recarga); ventana de impacto
  25%-92% del golpe; al conectar usa sim_hit_hook (FX + credito de
  ultimo golpe + robo del cinturon) y A_HIT.
- Normales: puñetazo alterno con las manos (rot.x del brazo + antebrazo,
  giro de torso), rango 1.45, potencia 8.0, recarga 0.50 s.
- Coziyote: la COLA gira vuelta y media (nodo tail rot.y) azotando a
  cualquier lado, rango 1.75, potencia 9.5, recarga 0.62 s.
- Calariachi: GUITARRAZO. La guitarra vive en dos grupos de partes
  (espalda en torso / mano en antebrazo derecho, gtr_vis en fighter.c)
  y se alternan por escala: en la mano solo mientras punchT > 0;
  en dash, salto, movimiento, menu y festejos va a la espalda.
  Rango 1.85, potencia 11.5, recarga 0.68 s.

Plomeria de roster: FIGHTER_*[8], PALS[8], fs[8], ch_step %8, CPU
rand()%8, grid CHARSEL 2x4 (tarjetas h44 paso 48), F_PART_COUNT/
F_MESH_COUNT 120 -> 160 (Calariachi ~120 partes). El bug de etiqueta
SKIN "%d/9" quedo corregido a /11. Respaldo .b61bak de fighter.c/h,
main.c, sim.h/c y dump_render.c (que gano vistas golpe/golpe_lat).
Verificado host: renders frente/atras/lado/menu/golpe de idx 6, 7
(mitad del golpe: guitarra en mano y cola girada visibles) +
test_host 13/13 + KOS OK. md5 .gz b5884a35eade4a8527233c1f077b8836.
Pendiente de validacion en Flycast: sensacion de los 3 golpes.

## BUILD 63 — puños/cola/guitarra gigantes (estilo Mario 64) + más empuje

Al extender el golpe X, el arma del luchador CRECE con la extensión
(curva sin^2 = pop al final), escalando el nodo del antebrazo (puño o
guitarra) o de la cola (Coziyote gira con la cola a ~2.2x):
- Puño (antebrazo que pega, alterno): hasta 1.85x. La pose se bajó a
  altura de pecho (pitch -1.35, antebrazo casi recto, menos giro de
  torso) para que el puño crecido no tape la cara.
- Guitarra (foreR): hasta 2.0x. Cola (nodo tail): hasta 2.2x.
La escala se repone a 1 cada frame y en menu/party.
Empuje mayor: puño pw 8->11 (vy 5.0, stun .28, knock .45), cola
9.5->13 (vy 5.5, .34, .50), guitarra 11.5->15 (vy 6.5, .42, .58).
Nota: el bump de HUD ahora cuenta solo 4 textos entrecomillados
"BUILD 62" (el resto de las menciones eran comentarios).
Verificado host: renders golpe de Ajolote/Jaguar (puño grande al
pecho), Calariachi (guitarra 2x sobre la cabeza) y Coziyote (cola
enorme girando) + test_host 13/13 + KOS OK.
md5 .gz 9d7761811bebcbf98cc6b274f59683fc.

## BUILD 64 — power-ups: jalapeño y silla

Caen del cielo como los meteoros (aviso pulsante 0.8 s en el suelo +
caída de 1.05 s girando), aterrizan sobre una baldosa viva al azar,
flotan a ~1.05u girando sobre su eje con bob, duran 30 s (parpadean
los últimos 4 s) y máximo hay 2 en el mapa (spawn cada 7-13 s).
Se recogen al colisionar (radio 0.95u).
- Jalapeño (verde, simple): boostT 7 s con velocidad x1.45 (main
  escala el input; estela de partículas naranjas). Se refresca al
  volver a agarrarlo.
- Silla de metal plegable (gris azulado, simple): va en la mano
  derecha (foreR, grupo ch_* en fighter.c, visible con sim.chair;
  porte a media altura sin golpear). El sillazo con X usa kind 3:
  pw 19, vy 7, stun .55, knock .65, rango 1.95, y la silla CRECE
  2.15x al extender (como la guitarra). Se suelta SOLO al recibir
  una embestida de dash (hit_hook con dashT>0 del atacante): cae al
  suelo como power-up recogible en el sitio (si hay <2). Si el
  portador sale de la arena, la silla se pierde. Con silla, la
  guitarra del Calariachi se queda en la espalda al golpear.
Modelos de suelo pre-construidos en main (pow_parts por tipo + nodo
por slot; disco de aviso propio). Verificado host: renders silla y
sillazo de Ajolote y Calariachi (guitarra ausente de la mano con
silla) + test_host 13/13 + KOS OK. md5 .gz 679c3b087091c764c5d2ca7207379d25.

## BUILD 65 — esqueleto emerge subiendo + partículas de fuego

Diagnóstico: la lógica del esqueleto no cambió desde B61 (diff limpio)
ni cambiaban los puntos SP (quedan sobre baldosas vivas en el mapa 4).
Lo que se veía "incorrecto" era la animación: en estado 1 la lápida
subía sola con el esqueleto fijo bajo tierra (y=-2) y aparecía de
golpe al pasar a estado 2. Fix: en estado 1 la raíz del esqueleto
sube -2 -> 0 en sincronía con la lápida (sale de la tumba).

Partículas (el sistema FX estaba sano; faltaban efectos):
- Meteoro cayendo: AHORA con estela de fuego (FX_BOOM 2/frame +
  splat naranja cada ~4 frames en la cabeza del meteoro).
- Impacto del meteoro: burst 26 -> 44 FX_BOOM + 12 FX_STAR + splats
  más grandes (2 capas).
- Jalapeño al recogerlo: llamarada FX_BOOM 18 + splat naranja 1.8
  (antes solo puff blanco). Con la silla: chispas FX_STAR.
- Estela del boost: FX_BOOM 2 a frames alternos en los pies (antes
  splat chico y espaciado, casi invisible).
Ojo con el pool FX_MAX=220: la estela usa bursts chicos continuos
para no saturarlo y dejar sitio a la explosión/KO.
Verificado: KOS OK (main.c no entra en test_host ni dump_render).
md5 .gz 104067e1428c0b849bbc6c19b1990161.

## BUILD 66 — pooling, LOD, IA a 20 Hz y niebla

Adaptación de las 3 técnicas clásicas a este motor (C en Dreamcast,
sin GC; los "objetos" por frame ya eran pools estáticos):
1. Object pooling: el pool de partículas FX pasa de arreglo compacto
   (desplazaba structs cada frame) a FREELIST circular con flag on:
   emitir reutiliza el primer slot libre O(1), apagar es marcar on=0.
   Ya eran pools pre-instanciados (sin alloc por frame): meteoros,
   rocas, ráfagas de viento (24), power-ups (2 slots con mallas
   pre-construidas), tiles, arena y los 8 luchadores fs[].
2. LOD: (a) en la niebla, pasado el 55% del factor las partes con
   radio < 0.11 dejan de dibujarse (detalle fino primero en
   desaparecer); (b) la sombra copia solo partes con br >= 0.085
   (antes copiaba las ~160 partes siempre). Los luchadores ya tenían
   LOD de construcción por radio de esfera.
3. Cálculos por frame: la IA de CPU corre cada 3 frames (20 Hz con
   dt x3; in_ix/in_iz ahora persisten para la CPU, el humano se
   reinicia cada frame). tiles_at ya era O(1) (redondeo cúbico).
4. NIEBLA (nueva): mezcla por parte hacia el color del horizonte del
   cielo de cada mapa (tabla en r_set_sky_mode, render.c), near 15 /
   far 28 desde la cámara. Los luchadores (a ~13.5-16 de la cámara)
   quedan nítidos; los bordes de la arena y los espectadores lejanos
   se funden en el color del cielo y a factor 1 dejan de dibujarse.
   El agua/lava texturizada no entra (ruta aparte).
Verificado host: test_host 13/13 + renders cenital/frente con niebla
sutil en el fondo + KOS OK. md5 .gz 5f0efa84f8a28d43e362cb7448bb2ac0.

## BUILD 67 — menu dividido en 3 pantallas (LOBBY / VESTIDOR / MODO)

Redibujo completo de los menus siguiendo las capturas de tres-caidas-v3.html,
con primitivas 2D nuevas en ui.c (ui_tri, ui_quad4 inclinados, ui_line,
ui_disc) y props 3D de menu en main.c (podios por slot y gong-sol):
- Barra superior comun: titulo de la pantalla, 6 botones-icono con relieve
  (play, perchero, trofeo, carrito, correo naranja con insignia 6, engranaje;
  el activo en rosa) y pildoras corona/monedas decorativas a la derecha
  (sin economia en el puerto todavia). BUILD 67 visible en las 3 pantallas.
- LOBBY: cartel TRES/CAIDAS, barras de nivel decorativas, ficha "EN ESTA
  ESQUINA" del primer reclamado, rejilla de retratos del roster (con franja
  del slot que lo usa), luchadores sobre podios de colores P1 rosa/P2 verde/
  P3 azul, tarjetas JUGADOR 1-3 con triangulos-cursor por mando y boton
  JUGAR!/START pulsante. Camara frontal fija con balanceo suave (adiós orbita
  completa, que juntaba a los luchadores al girar).
- VESTIDOR: mismo luchador grande sobre su podio (color de su slot) con
  cartel de nombre/apodo partido en 2 lineas, papel picado y fondo teal
  (sky_mode 4), pestanas J1/J2/J3+ a la izquierda y panel derecho con
  pestanas LUCHADOR/TRAJES/FESTEJOS: rejilla 2x4 de luchadores (chip P# si
  esta ocupado), tarjeta destacada + rejilla 3x4 de trajes, tarjeta
  destacada + rejilla 3x2 de festejos (el preview 3D baila el festejo
  elegido en vivo). Controles: D-pad en rejilla, X/Y cambian de pestana,
  B vuelve de pestana/al lobby, A o START: listo. Nombres abreviados en
  tarjetas chicas (fonte fija de 12 px); el nombre completo va en la
  tarjeta destacada.
- MODO DE JUEGO: escena frontal con los reclamados en el ring y el gong-sol
  con martillo detras, etiquetas J1/J2/J3; nombre del modo grande con
  subrayado de color y selector de duracion con discos numerados; los otros
  4 modos son columnas verticales inclinadas (icono, nombre en letras
  apiladas, semitono) con miniatura del personaje en orden P1, P2, P3, P1
  abajo. Controles pedidos: IZQ/DER cambian el modo, ARR/ABA la duracion;
  X alterna el rival (CPU/HUM, chip amarillo junto al selector) y A/START
  pulsa ¡SORTEAR MAPA!. Barra inferior con Volver, descripcion corta del
  modo y ayudas con flechas dibujadas.
Verificado: test_host 13/13 + KOS make/disc OK. md5 .gz
baa95e14e83ea011d55a4424075428b7.

## BUILD 68 — LOD fuera de luchadores/sombra + carrusel de modos

1. LOD/niebla ya NO aplican a los luchadores ni a su sombra (correccion
   pedida: se veia mal). render.c gana r_set_lod_off(): con la exencion
   activa no se omite detalle fino, no se descarta por niebla total ni se
   mezcla hacia el color de niebla. Se activa al dibujar luchadores de
   partida, sus sombras (draw_shadow vuelve a copiar TODAS las partes; se
   quito el corte br>=0.085 de B66) y los previews de menu. El entorno
   (arena/losas/props) conserva niebla+LOD de B66.
2. Pantalla de modo rehecha como carrusel de puertas corredizas (capturas
   nuevas del usuario): los 5 modos son paneles en fila; el elegido se abre
   a 330 px como ventana con la escena 3D y franja inferior de su color
   (nombre + selector de duracion con discos), los demas quedan como
   columnas verticales inclinadas con icono, nombre apilado, miniatura
   (P1,P2,P3,P1,P2 por modo via (mm+2)%3) y etiqueta de duracion elegida
   (3 RND / 2 MIN / 3 VID / 30 SEG / SIN FIN). La apertura se anima:
   ms_sel_f interpola los rectangulos y la camara desliza su encuadre
   (MODE_CAMX por modo) a la par.
3. Fondo 3D y color predominante por modo: RONDAS gong-sol con martillo
   (cielo 1), CONTRARRELOJ cronometro dorado con pantalla que muestra la
   duracion elegida ("2:00", chip proyectado sobre la campana; cielo 1),
   VIDAS corazon rosa (cielo 6), CINTURON sol + cinturon-medalla
   (cielo 4), TIEMPO INFINITO doble aro rosa/dorado (cielo 4).
4. Rival en dos pasos: A/START en un modo ya no arranca la partida: abre el
   panel "CONTRA QUIEN?" con VS CPU (la maquina) / VS OP (con amigos);
   IZQ/DER elige, A juega, B vuelve a los modos. Se quito el chip X de rival
   de la BUILD 67.
Verificado: test_host 13/13 + KOS make/disc OK. md5 .gz
3f47e79c049e2eaacf4f30df1cf0d960.

## BUILD 69 — limpieza del lobby/barra y movimiento lateral real

Correcciones tras probar la BUILD 67 en Flycast (captura del usuario):
- Barra superior: fuera los iconos de tienda (carrito), notificaciones
  (correo) y ajustes (engranaje), que no existen en el juego; quedan solo
  play/perchero/trofeo centrados. Tambien fuera las pildoras decorativas
  de corona/monedas moradas (economia falsa, igual que el nivel).
- Lobby: fuera las barras NIVEL 3 / TI 156/300 / APRENDIZ y la rejilla de
  retratos del roster (AJO/NOP/...). Las ayudas quedan en un panel oscuro
  legible (antes el texto crema se perdia sobre las losas claras).
- Movimiento lateral: el problema era doble. (a) Los menus solo leian el
  D-pad, pero las flechas del teclado en Flycast mapean al stick analogico:
  ahora el stick tambien cuenta como D-pad en TODOS los menus (sbtn con
  zona muerta 40 + deteccion de borde, prev_btn guarda sbtn). (b) En el
  lobby, IZQ/DER ahora cambian de verdad el luchador del slot bajo el
  cursor (si es tuyo o esta libre, con rebuild del preview en el podio);
  ARR/ABA mueven el cursor de jugador P1/P2/P3.
Verificado: KOS make/disc OK (host sin cambios de logica). md5 .gz
9fc798284683dc827918ff7e4f72f75f.

## BUILD 70 — fase final de ronda: riendas abajo + caida de baldosas

Cierre del contenido original. La ronda (no la partida: se reinicia en
reset_round y en start_game) tiene reloj propio (match_elapsed, solo
avanza en juego sin pausa ni transicion de ronda):
- A los 30 s: cartel central "RIENDAS ABAJO" (naranja) o "SE CAE LA LONA"
  (azul, solo en el mapa 1) + campana. Las 9 cuerdas caen animadas en
  ~1.2 s al piso (arena.rope_drop: bajan por nivel y se aflojan hacia el
  centro) y pierden su rebote (sim_ropes_on / sim.c).
- El mapa Luna ya no tiene cuerdas desde el inicio (arena_set_map oculta
  los nodos de segmentos 16..87 y sim_ropes_on=0 siempre ahi).
- Cada 10 s desde el aviso: tiles_phase_break() rompe una baldosa viva al
  azar (temblor 0.55 s, caida) marcada norestore: NO regenera en la ronda
  (T_ML se queda quieta en tiles_update) y vuelve con el tiles_reset de la
  siguiente ronda, como pidio el usuario. Minimo de ring: no rompe si
  tiles_left<=5. En menus las cuerdas siempre vuelven arriba.
Verificado: test_host 13/13 + KOS make/disc OK. md5 .gz
5dc31109e344bcc4277845fe0bf3f2dd.

## BUILD 71 — fix: OP sincronizados (un mando = un jugador)

Bug reportado: en VS OP, P2 y P3 se movian junto a P1. Causa raiz: el lobby
permitia que UN mando reclamara los 3 slots (mover cursor + A tres veces);
start_game(OP) asignaba ese mismo ctrl a los 3 Ply y la entrada de juego
les escribia a todos el mismo btn/stick en cada frame (sincronizados).
Fix en dos capas:
1. Lobby: al reclamar un slot, el mando suelta cualquier otro que tuviera
   (slot_of + claimed=-1). Un mando solo puede poseer un slot.
2. start_game (rama OP): si dos Ply compartieran ctrl, los duplicados
   pasan a CPU (ctrl=-1); nunca hay dos humanos con el mismo mando.
Nota para Flycast con teclado: para jugar OP de verdad cada puerto debe
ser un dispositivo con teclas DISTINTAS (Config > Controles: teclado en
puerto A/B/C con perfiles diferentes, p.ej. WASD+QER / IJKL+UOP /
flechas+Enter+...); con el mismo perfil en los 3 puertos, los 3 mandos
leen las mismas teclas y el juego solo puede dar un slot por mando fisico.
Verificado: KOS make/disc OK. md5 .gz 4d9ed2f6bb76e44354af8f8257229fc5.

## BUILD 72 — minimo 2 luchadores (AI 1v1 / OP sin CPU) + Coyote y Mariachi

Pedido final del usuario: que minimo se pueda jugar con 2 jugadores en
AI y OP; precisado al preguntarle: "si elegis AI, seria un humano y una
cpu; si elegis OP serian dos humanos y nada mas" (y relleno CPU si OP
arrancara con 1 solo).
- start_game VS AI: entran exactamente 2 luchadores, el titular humano
  + 1 CPU (antes 1 humano + 2 CPU). La CPU usa el personaje/skin del
  primer slot reclamado que no sea el titular; si no hay ninguno,
  sortea un personaje libre (sin repetir el del titular) en un slot
  sin reclamar, como antes.
- start_game VS OP: entran los humanos reclamados y, con 2+, ninguna
  CPU (dos humanos y nada mas; un tercer humano solo entra si un tercer
  mando reclamo su slot). Con 1 solo humano se rellena 1 CPU con
  personaje libre de un slot sin reclamar, para cumplir el minimo de
  2 luchadores.
- Renombres del roster: COZIYOTE -> COYOTE y CALARIACHI (la calavera
  mariachi) -> MARIACHI en FIGHTER_NAMES y en los comentarios de
  fighter.c/fighter.h; abreviaturas de menu COZ -> COY y CAL -> MAR.
  El "coyote time" de sim.c (campo coyote) no se toca: es la mecanica.
Verificado: test_host 13/13 + KOS make/disc OK; strings del ELF con
BUILD 72 / COYOTE / MARIACHI y sin COZIYOTE / CALARIACHI. md5 .gz
8031ed86d87a096c471e1b89098717bb.

## BUILD 73 — pausa nueva, momento campeon y podio final con estadisticas

Pedido con capturas del original (tres-caidas-v3.html):
- PAUSA: fondo oscurecido, "Pausa" grande (texto escalado nuevo
  font_text_s/ui_text_s/tbig) y 3 botones verticales: Seguir luchando
  (rosa al elegir), Como se juega y Salir al menu (vuelve al LOBBY).
  La ayuda es una pantalla sobre la pausa con el objetivo del modo y
  los controles (mover, A salto/plancha, B dash, X golpe, START);
  A/B/START vuelve a la pausa. START ya no abre la pausa durante el
  momento campeon.
- MOMENTO CAMPEON: al ganar la partida la sim se congela; titulo
  "CAMPEON!" grande arriba SIN panel (no tapa al jugador), subtitulo
  segun el modo ("X GANA CON N RONDAS GANADAS", a una sola ronda,
  minutos, vidas, segundos...), el ganador festeja con SU festejo
  (fighter_party, fest de su slot) mirando a la camara que lo enfoca,
  los demas quedan cansados (fighter_tired nueva, idle "sad" del
  original) y hay confeti. Dura ~3 s. El aviso de ronda tambien subio
  arriba sin panel.
- PODIO FINAL (M_PODIUM nuevo): camara frontal baja y cercana sobre el
  mismo anillo (restaurado entero): ganador al frente festejando, los
  demas atras con pose cansada. A la derecha, titulo "Jugador N
  campeon ..." + nombre grande y tabla crema por jugador (orden:
  ganador primero, luego 2a columna y tumbados): RON./VID./SEG./PTS
  segun el modo (rondas ganadas / vidas / segundos / puntos), ABAT.
  (rivales tumbados fuera del ring, credito al ultimo agresor),
  EMB. (dash lanzados), PLA. (planchas lanzadas) y GOL. (golpes X
  conectados) — stats nuevas tumbados/topes/planchas/golpes contadas
  como en el original (topes++ al dash, planchas++ al slam).
  Botones: REVANCHA (start_game mismo modo/rival), CAMBIAR MODO
  (M_MODESEL) y CAMBIAR LUCHADOR (M_LOBBY); cualquier mando elige.
Verificado: test_host 13/13 + KOS make/disc OK; strings del ELF con
BUILD 73 / CAMPEON / botones. md5 .gz ee1e911fb594a029760eaaa9f9020da6.

## BUILD 74 — pantalla de carga del escenario con vista previa

Pedido con captura del original ("El siguiente mapa es..." + marco con
el Volcan): al empezar cada partida (desde MODESEL o desde REVANCHA del
podio) se muestra ~2.8 s la pantalla de carga del escenario elegido:
- Vista previa EN VIVO del mapa real en 3D (arena/tiles/agua/lava/
  cielo del mapa, con los luchadores de la partida en formacion en sus
  puntos de salida mirando a la camara) dentro de un marco dorado
  sobre fondo oscurecido, con paneo suave de camara.
- Titulo "El siguiente mapa es...", nombre grande del mapa
  (LA ARENA / LA LUNA / LA TRAJINERA / LA AZOTEA / DIA DE MUERTOS /
  EL VOLCAN / EL NEVADO) con su regla (card/rule de Ln del original,
  adaptadas a las mecanicas del port), linea del modo elegido
  (ej. "Rondas. Una sola ronda.") y barra de carga dorada.
- A/START salta la carga (pasado 1 s, sin que el pulso salte tambien
  en la lucha); B vuelve a cambiar modo/rival ("Cambiar modo" de la
  captura), con el pulso de B neutralizado para no rebotar al lobby.
  Al entrar la campana suena y los luchadores ya miran al frente.
  Entre rondas NO hay carga (solo al inicio de la partida).
Verificado: test_host 13/13 + KOS make/disc OK. md5 .gz
d040f9ed51010944e07d4188f3f07668.

## BUILD 75 — menu de AJUSTES (sonido, musica, controles, como se juega)

Pedido final con captura de la pantalla AJUSTES del original. Nueva
pantalla M_SETTINGS, accesible con Y desde el LOBBY (linea "Y: AJUSTES"
en su panel de ayudas) y desde MODESEL (sin perder el modo apuntado);
la barra superior gana el cuarto icono de engrane (rosa en Ajustes).
- Tarjetas arriba como la captura: SONIDO (Encendido/Apagado, rosa al
  elegir), MUSICA (Encendida/Apagada), CONTROLES (Ver) y COMO SE
  JUEGA (Ver). Navegacion: flechas (IZQ/DER/ARR/ABA) entre las 4
  tarjetas y el boton Volver inferior; A/START activa, B vuelve a la
  pantalla anterior (lobby o modo).
- SONIDO apaga los SFX (audio_set_sfx nuevo en audio.c; los ya
  sonando terminan). MUSICA apaga la pista y el murmullo del publico
  (audio_music + cama atada a mus_on) pero deja los golpes.
  Los interruptores viven solo en la sesion (sin guardado VMU).
- Panel crema inferior: CONTROLES muestra la cruceta y los botones
  mando por cada Jugador 1/2/3 ("Un mando por jugador en la
  Dreamcast"); COMO SE JUEGA muestra el objetivo del modo elegido y
  los controles (mover, A salto/plancha, B dash, X golpe, START,
  pisos rotos y fase final). Fondo: el anillo del lobby con podios y
  luchadores reclamados, camara/cielo del lobby.
Verificado: test_host 13/13 + KOS make/disc OK (un error de parentesis
en el ternario del cielo corregido y recompilado). md5 .gz
3d8b971f3e81157988fc1a5398bde658.

## BUILD 78 (PS2) — PORT A PS2 (idéntico, sin recortes) + fix crash en negro
- Mismo código del juego (`src/` intacto; solo macros de etiquetas de
  botones en `main.c` bajo `TC_PS2`, inofensivas en DC). Nueva carpeta
  `ps2/` con la plataforma: shims de KOS (`dc/pvr.h`, video, maple,
  timer, stream, biosfont) en `ps2/include`, backend GS en
  `ps2/src/ps2_pvr.c` (traduce el stream PVR header+strips a paquetes
  GIF/libdraw; FB 640×480 PSMCT16 x2 + ZBUF32, texturas perezosas
  RGB565→CT16 y atlas ARGB4444→T8+CLUT, espejado UV por vértice,
  segmentos DMA ≤60000 qwords), `ps2/src/ps2_platform.c` (libpad
  DualShock 2 con bits normalizados a la posición DC, timer del EE,
  snd_stream sobre audsrv/SPU2 con IRX embebido, glifos propios
  12×24 generados por `ps2/tools/gen_glyphs.py`).
- Toolchain: ps2dev precompilado (GCC EE 15.2) en `~/.cache/ps2dev`;
  `ps2/Makefile` lo detecta (o `PS2DEV`/`PS2SDK` del sistema).
  `--defsym music_adpcm=_music_adpcm` por el prefijo SH4 del incbin.
- Salidas: `ps2/tres-caidas-ps2.elf` (2,6 MB, MIPS R3000) e
  `ps2/tres-caidas-ps2.iso` (SYSTEM.CNF NTSC + TC3CAID.ELF;1) vía
  `make` / `make iso` (pycdlib).
- **Crash en negro en PCSX2 (0 FPS)** al primer arranque: fixes —
  buffers de frame propios con `memalign` (nada de `packet_init(300000)`),
  reglist texturado ST (DRAW_STQ_REGLIST) en vez de UV, `InitTimer(0)`
  antes del timer del sistema, audsrv con guarda `audsrv_ok` (si el
  servidor IOP no responde, el poll no bloquea jamás el frame),
  checkpoints `[TC]` por printf (pvr_init / audio / pad / texturas /
  frames 0-2) para localizar un cuelgue, y número de HUD por plataforma
  (`BUILD_TXT`: PS2 = 78, DC = 79 cuando le toque; la siguiente
  build compartida será la 79 en ambas). md5 ELF
  `ae21828dd837cdbcee4161e7f3780273`, ISO
  `e2c105228e0bcaf908da9c54381b5ba3` (entregados como
  `tres-caidas-ps2-BUILD78.{elf,iso}`; los viejos BUILD79 de PS2 se borraron).
- **Segunda prueba (mismo negro, sin ningun `[TC]` en el log):** el
  `printf` del EE no llega al log de PCSX2 por defecto (hace falta
  EnableEEConsole); los checkpoints pasaron a `tc_log` = **`sio_puts`
  por el SIO del EE** (+ printf), con marcas antes/despues de cada
  paso (timer, VRAM, graph_set_mode/initialize, memalign con fallback
  de tamano y sin memset, audsrv paso a paso, padInit, subida de
  texturas, etapas del envio DMA/vsync/flip de los frames 0-2) y
  etapas `[TC]` en `main` bajo `TC_PS2` (r_init/font/audio/arena/
  tiles/fighters). md5 ELF `26d6a787f8d2f26b134385fab5ba2d53`, ISO
  `df45b9d99b9fecb6adda75387c8f0a8e`.
- **Tercera prueba (ELF nuevo por host:, CRC PCSX2 `60B33D72`, mismo
  negro y tampoco `[TC]` con sio_puts):** con el registro EE apagado
  PCSX2 tampoco muestra el SIO. Diagnostico definitivo **en pantalla**:
  `tc_stage(id)` rellena el FB visible con un color por etapa (flip
  antes de esperar vsync): 1 rojo = tras `graph_initialize`, 2 verde =
  `pvr_init` completo (7 naranja = sin buffers), 4 amarillo =
  font_init/mundo construido, 3 azul = audsrv terminado (o degradado),
  5 magenta = texturas del 1er frame subidas, 6 blanco = 1er frame
  enviado. El color congelado senala el paso que cuelga.
- **Resultado: ROJO congelado** (GS ok, nunca verde). El cuelgue estaba
  en `memalign(64, 300000*16)` de los buffers de frame: el heap de
  ps2sdk no entrega bloques de 4,8 MB en PCSX2 (y en la 1a build era el
  NULL que crasheaba con el memset — el crash original). Fix: buffers
  **estaticos en BSS** (`pkdata_bss[2][300000]`, 9,6 MB; BSS total
  10,5 MB), sin memalign ni memset; y `tc_stage` ya no espera
  vsync/finish (el flip basta para el checkpoint). md5 ELF
  `621ad07a109885b2f5892ae30303601c`, ISO
  `9d8b4cb38abc222a23b3305efab77e91`.
- **Siguiente color: AMARILLO (el de tras el verde, = tras font_init)
  congelado.** Cuelgue dentro de `audio_init`/`audsrv_init_once`
  antes de su `tc_stage(3)`. Etapas finas nuevas antes de cada paso
  IOP (8 rojo oscuro = antes de sceSifInitRpc, 9 verde oscuro = antes
  de LIBSD, 10 azul oscuro = antes de audsrv.irx, 11 oliva = antes
  del RPC audsrv_init, 12 purpura = antes de set_format) y guardas:
  si LIBSD o el IRX no cargan (ret<0) se saltea audsrv_init (su RPC
  sin servidor colgaba el frame) y el juego sigue sin audio. md5 ELF
  `91ac7a9b66b2bc8962044aebad801f32`, ISO
  `54feb3e97221a92ffbf190e607115602`.
- **Crash identificado por el log de PCSX2:** `TLB Miss pc=0x12cf4c`
  dentro de `_free_r` (newlib, _mallocr.c:2723) con fd/bk basura =
  **heap corrupto por overflow**. Ocurrio tras pintar AMARILLO, en el
  `packet_free` del checkpoint `tc_stage(4)` (o el malloc siguiente):
  el paquete de `tc_stage` con `packet_init(32)` quedaba corto para
  setup+xyoffset+tests+clear+finish (~26-34 qwords) y pisaba la
  cabecera del chunk vecino (se manifesto al cambiar el layout tras
  los mallocs de r_init/font_init). Fix: `packet_init(128)` en
  tc_stage y `packet_init(256)` en upload_slot. md5 ELF
  `a71fc3a33cda88750289aac99b480b75`, ISO
  `f4e75065ad2d2cd3f7094a00c18f534e`.
- **Tras el fix de packet_init(128): OLIVA (etapa 11) congelada.** LIBSD
  y audsrv.irx cargaron OK (ret>=0); el cuelgue es el RPC
  `audsrv_init()` (libaudsrv reintenta 16x su `sceSifCallRPC`, que
  bloquea para siempre si el servidor IOP no contesta — confirmado
  por desensamblado de libaudsrv.a). Fix: `audsrv_init`+set_format+
  set_volume corren en un **hilo EE con timeout de 2 s** (gp heredado,
  pila estatica 64 KB, espera con DelayThread); si no responde,
  `audsrv_ok=0` y el juego sigue sin audio (poll ya guardado). Ademas
  `tc_stage` reutiliza un paquete estatico sin malloc/free. md5 ELF
  `34c7e615b89f6d1f0f74302e0afc1430`, ISO
  `743e77986c5bf8bdd04c5124625e9f12`.
- **Con el hilo de audio: azul OK y AMARILLO (2o, tras fighters)
  congelado.** Etapas nuevas: 13 cyan tras powers/props, 14 lima
  antes del loop, 15 rosa en la 1a iteracion (antes de audio_frame),
  17 rojo claro antes del 1er `audsrv_wait_audio`, 18 menta tras el
  1er play, 16 teal antes del 1er render, 19 violeta al entrar al
  scene_begin (antes de subir texturas; el magenta 5 sigue tras la
  subida). md5 ELF `6c7d1248dae75b16eb6b50242271bb7c`, ISO
  `e2e992a1b6fe34ecdc20321251fdc06d`.
- **ROSA (15) congelada:** entro al loop y colgo en la 1a iteracion
  antes del render (audio_frame/input/logica). Etapas con BARRAS
  (tc_stage id>=20: fondo negro + id-19 barras blancas): 20=1 barra
  tras audio_frame, 22=3 barras al entrar al poll de audio, 21=2
  barras tras padInit/padPortOpen. md5 ELF
  `0e6f1f731c824ec799d750335902e46c`, ISO
  `6ed2b0f3cbdebefd1c2932a40a42de17`.
- **BLANCO (6) congelado: el 1er frame real salio completo**
  (texturas/DMA/vsync/flip OK en scene_finish frame 0); se traba en
  la 2a iteracion. Barras nuevas iter2: 23=4 barras (antes de
  audio_frame), 24=5 barras (tras audio_frame), 25=6 barras (antes
  de renderizar), 26=7 barras (2o frame enviado en scene_finish),
  27=8 barras (inyeracion 3). libaudsrv no tiene get_audio_space:
  wait_audio bloquea sin timeout conocido. md5 ELF
  `c41ee6922f49a689838f2dc9d71226e1`, ISO
  `9a0cce2eb6de308ad68c2d382eebb0b2`.
- **BLANCO de nuevo sin 4 barras:** cuelgue entre el flip del frame 1
  y el tope de la iteracion 2 (o el blanco era el propio frame 1 y el
  tc_stage(6) colgaba en su dma_wait_fast). Desambiguacion: la marca
  de "frame 1 enviado" pasa a 8 BARRAS (tc_stage 27) sobre negro, y
  las marcas iter2 se mudan a scene_begin (23=4 barras, antes del
  dma_wait_fast) y a la entrada de scene_finish del frame 2 (24=5
  barras); se quitaron las del tope del loop. md5 ELF
  `f61727b48908b62b02554d4d96025849`, ISO
  `12c9592283796483b4a9068c7d86bc3f`.
- **BLANCO otra vez, sin 8 barras:** la marca post-frame-1 nunca
  flippaba. Experimento: se quitaron tc_stage 23/24/26/27 (post
  frame1) y se agrego `dma_wait_fast()` en scene_finish tras enviar
  segmentos (higiene DMAC antes de vsync/flip). Si el juego corre,
  el cuelgue era el checkpoint tras la cadena grande. md5 ELF
  `ec5919e4e585da6a7d895edab327ad2c`, ISO
  `73cacd8aeeb72764ec238396cb0b7561`.
- **Blanco aun sin checkpoints post-frame-1 y aun forzando magenta
  los vertices sin textura:** el blanco NO viene de la geometria
  sin textura. A pedido del usuario: `tc_log` tambien escribe a
  **`host:tc.log`** (PCSX2 lo deja en Descargas junto al ELF) y el
  test magenta ahora fuerza TODOS los vertices. md5 ELF
  `03c689a9437a2f06c35ac6aaa661020a`, ISO
  `993445edd86d7bde64a771af0ec21177`.
- **1er tc.log (usuario):** VRAM fb0=0/fb1=0x25800/zb=0x4b000 sin
  solapes; LIBSD ret=25; audsrv.irx ret=1431616 (0x15D8C0, carga IOP)
  OK; hilo audsrv sin respuesta a los 2 s (timeout, audsrv_ok=0);
  el log muere en `>> padInit` sin la linea << — `padInit(0)` no
  volvio (sospecha: el RPC de audsrv abandonado traba la cola SIF del
  IOP en PCSX2 y el bind de libpad nunca completa). Fixes: tc_log
  escribe al archivo PRIMERO (log fiable aunque printf cuelgue) y
  `pad_init_once()` corre ANTES de audsrv en snd_stream_init (bind
  limpio). Sigue el test sin-tiras-texturadas + vertices magenta.
  md5 ELF `4571b90125a7ec2a29b6a5cdd40aa9da`, ISO
  `4407ae4e9037a5abf66dff497618d532`.
- **2o tc.log:** muere en `>> padInit` ANTES de las lineas de audio:
  al mover pads antes que audio, `padInit` quedo sin `sceSifInitRpc`
  previo y su `sceSifBindRpc` interno (padPortInit x4, confirmado por
  desensamblado de libpad.a) bloquea para siempre. Fix:
  `tc_sif_init_once()` al inicio de snd_stream_init (antes de pads y
  de audio; audsrv_init_once lo reutiliza). md5 ELF
  `0bfd4e62e6a9399444a3cb3ba4d76cd2`, ISO
  `3af3f920c04af43f749fef5d534205cc`.
- **2o tc.log:** sigue muriendo en `>> padInit` aun con SIF
  inicializado antes (padInit→padPortInit→sceSifBindRpc/CallRpc sin
  timeout: el manager/padman no responde pegado al InitRpc en PCSX2;
  en las corridas que llegaron al frame blanco padInit corria tarde,
  en el loop). Estrategia final de audio: **sondeo bind
  no-bloqueante** (`sceSifBindRpc(mode=1)` + poll a
  `sceSifCheckStatRpc` 500 ms, sid audsrv `0x0870884e` sacado de
  libaudsrv.a); sin servidor no hay hilo ni CallRpc (sin wedge SIF
  para padInit). Pads vuelven a lazy en el loop. md5 ELF
  `9b04a0e3992b7bfe39e37f6268850adb`, ISO
  `cf5b147dc5784f80c667fe4337d0abd5`.
- **3er tc.log:** bind audsrv `br=0 bound=1 server=NULL` (servidor
  registrado) pero el hilo de audsrv_init sigue sin responder a los
  2 s; el abandono traba la cola SIF y padInit (en el loop) muere
  otra vez en `>> padInit`. Fix: `pad_init_once()` + DelayThread
  300 ms ANTES de lanzar el hilo de audsrv_init (despues de cargar
  LIBSD/IRX y del sondeo, antes de cualquier CallRpc de audsrv).
  md5 ELF `2340cadef2fc6d06672b760a3b2d5bf4`, ISO
  `fd9c2d4b8825591215c4762fb4ebf468`.
- **4o tc.log:** muere en `>> padInit` aun tras cargar modulos +
  300 ms: el padman del IOP todavia no esta registrado en ese
  instante en PCSX2 (las corridas buenas lo llamaban segundos
  despues, en el loop). Fix: sondeo no-bloqueante del padman (sid
  `0x80000100` de libpad.a, poll a CheckStatRpc hasta 2,5 s) dentro
  de pad_init_once; padInit solo si bound=1; si no, reintento cada
  2 s desde maple_enum_type. md5 ELF
  `e54911a0a5497091f59fbc726f42c55b`, ISO
  `d58dbbbd72f6293d0fc42216c943449c`.
- **5o tc.log:** el sondeo miente: `bound=1 server=0x0` y padInit
  igual se cuelga (CheckStatRpc con bind modo 1 completa sin que
  haya servidor servible). El padman tarda en registrarse en el
  PCSX2 del usuario y todo BindRpc/CallRpc bloqueante de libpad
  espera sin timeout. Fix definitivo: padInit+padPortOpen en un
  **hilo trabajador** (stack estatico 64 KB, patron audsrv, sin
  loguear adentro); el loop recoge `pad_thr_done` -> `pads_inited`
  + tc_stage(21); `maple_dev_status` no lee hasta estar inited.
  El juego jamas bloquea por los pads. md5 ELF
  `aab7a0b73efa27d837b480a470a7e9a9`, ISO
  `0af7611a1fe1692b4a5c433c7a693056`.
- **6o tc.log + captura (breakthrough):** el loop llega a frames
  (frame 0: 18688 qwords, 41 texturas subidas) PERO pantalla con
  slabs magenta gigantes y el log muere en `>> draw_wait_finish`
  (el DMA escribe directo al FB visible: se ve el frame 0 congelado).
  Causa raiz por desensamblado de libdraw: `draw_prim_start` deja
  un global a q+48 y `draw_prim_end` calcula NLOOP como
  `(((q-global)>>4)-1)<<1 / regs`; sin la **rellena a 16 bytes**
  que hace la muestra texture.c, un conteo impar de qwords corre
  el NLOOP -> la cadena GIF se desincroniza -> triangulos basura
  enormes + la senal FINISH se consume como dato -> cualquier
  draw_wait_finish gira para siempre (esto era el "blanco" de
  todas las builds: frame 0 desincronizado cubriendo la pantalla).
  Fixes: (1) pad de 1 qword cero si `q & 15` antes de
  draw_prim_end; (2) UV del GS = bits float de (u*Q, v*Q) como
  draw_convert_st (antes fijo x65536: basura texturada);
  (3) tiras texturadas reactivadas y magenta forzado eliminado;
  (4) espera FINISH acotada (~0,8 s spin al CSR 0x12001000) con
  log si no llega. md5 ELF `7fec880b7a6790efae306f908134cd86`,
  ISO `8f69f24067da3b84526d99f9c6764add`.
- **7o tc.log + captura:** el loop corre y hace flip (2613 tiras,
  898 texturadas, overflow=0) pero FINISH nunca llega
  (CSR=0x551b600c fijo, spin completo cada frame -> FPS 2) y la
  imagen son rayas estiradas de colores. Bug real de unidades:
  `qword_t` = 16 bytes (2 dw) y yo avanzaba `q += 2`/`q += 3`
  como si regs fueran qword_t -> huecos de ceros entre vertices
  y `dw[2]` pisando el qword siguiente; la rellena por paridad
  absoluta tampoco aplicaba en flujo multi-tira. Fix: cursor
  `u64 *dw` continuo como las muestras, rellena si `V*regs` impar.
  md5 ELF `3bf03b29680d7dd0d141bddb6f0b93bb`, ISO
  `e83d9f472219b9e40cc5f876ee6ed7fd`.
- **8a captura:** la imagen ya es el juego (lobby completo, ring,
  textos, BUILD 78) pero el HUD marcaba `cpu: 840ms` por frame.
  Causa: `graph_wait_vsync` reescribe el CSR completo al entrar
  (limpia VSINT) y **borra un FINISH ya puesto**; yo esperaba el
  FINISH despues del vsync -> spin completo cada frame. Fix:
  poll FINISH acotado (DelayThread 500us, max 200ms) ANTES del
  vsync, orden de las muestras. md5 ELF
  `7160ed36344f539f6fa397b725c47098`, ISO
  `4173d9618cf29c1f1a0233b6439bfc30`.
- **9a captura:** lobby completo a 25 FPS (cpu 40ms). Fixes:
  (1) fuente: el generador escalaba uniforme para caber en 12px
  -> O/S quedaban bajas e I pegada a la izquierda; ahora comprime
  solo horizontal + centra (como el BIOS font DC), verificado en
  fonttest.png. (2) clamp de XYZ2 a [0,65535]: vertices fuera de
  pantalla desbordaban el u16 y reaparecian como slabs negros.
- **10a captura:** fuente perfecta en pantalla. Quedaba una linea
  negra fina en el cielo + fragmentos en el borde (triangulos del
  cielo cruzando la ventana sin recorte). Fix: clip
  Sutherland-Hodgman por triangulo a [-32,672]x[-32,512] en
  flush_strip (solo si la tira sale del rect; recursivo con la
  misma emision). md5 ELF `e34fe00efe527ff3db12f2452aa173a5`,
  ISO `cd61c09a2357c77cd01c4604bc341358`. Siguiente: verificar
  gameplay completo (controles/modos/match) en PCSX2.
- **Botones muertos:** el log confirma que padInit nunca termina
  (sin linea "listo"). Por desensamblado: padInit enlaza sids
  0x80000100/10f/11f y reintenta hasta que `cd->server` (offset 36)
  sea no-cero; en este PCSX2 la respuesta nunca lo completa y
  libpad gira para siempre. Diagnostico directo al padman en el
  hilo: binds modo 1 (100/11f), OPEN rpc1 sid11f (layout de
  padPortOpen: {1,port,slot,?,buf}), vigilar buffer 256B, READ
  rpc2 sid100 {port,slot}, y padInit al final. md5 ELF
  `ddcec9f4b72caa10d031e0a6fdaeb54f`, ISO
  `440b6dd6e178979162e1b6d997984524`.
- **Diag pads 1 (tc-6):** OPEN rpc1 sid11f OK (ret=0 res=0); READ
  rpc2 sid100 **cuelga para siempre** (sin servidor 100 en este
  PCSX2 -> padInit tampoco puede pasar su primer bind); buffer sin
  cambios tras 0xFF (padman no escribio o sin dispositivo).
  Diag 2: READ rpc2 sobre 11f, bind modo0 sid100, OPEN sobre 100,
  buffer prellenado 0xA5. md5 ELF
  `667a6ecf6e75441f4cbe515c3b41fb9e`, ISO
  `d6c4344f748ef52dffaf594ad2237b87`.
- **Diag pads 2 (tc-7):** OPEN 11f OK pero buffer intacto tras
  500 ms (0xA5...) y READ rpc2 cuelga tambien en 11f: el padman
  acepta el registro pero no polea (sospecha: sin dispositivo en
  puerto 1 y/o BIOS HLE en PCSX2). Diag 3 no-bloqueante: vigia del
  buffer 30 s (cualquier palabra) + READ asincrono 11f + bind
  modo0 100 al final. md5 ELF `c7f0c6abe6d6ce8bde9bc0b0b043e54d`, ISO
  `c4b51a5d50ed2ec3ab51104a53982067`.
- **Diag pads 3 (tc-8):** config de usuario CORRECTA (Port1
  DualShock2 + teclado, BIOS europea). Buffer jamas escrito;
  READ asincrono sin respuesta; bind100 modo0 sin retorno.
  Diag 4: secuencia exacta de libpad (cmd16 registra array de
  puertos 160B/puerto + cmd1 OPEN) + dump del array + vigia.
  md5 ELF `61e6c18d8ea3f62d471ec65d1e100329`, ISO
  `6411663ab0d21a1847206f2deafbc28e`.
- **Diag pads 4 (tc-9):** el registro de array (cmd16) **nunca
  responde** (stuck en etapa 3): el padman de este PCSX2 solo
  contesta el OPEN suelto y nada mas (stub/HLE parcial, sospecha
  backend SDL vs plugin LilyPad). Diag 5: bind modo0 a 11f (existe)
  y a 100, para aislar si el reply SIF funciona en nuestro hilo.
  md5 ELF `32b85f03ad68ea9df64023deba1214ff`, ISO
  `35a8f59d9899a608533f20b4f1c34eb6`.
- **Diag pads 5 (tc-10):** los binds modo0 DEVUELVEN (ret=0) en
  ambos sids pero `cd->server` siempre 0 -> padInit reintenta
  para siempre (quirk del padman HLE de PCSX2; en hardware real
  server = hilo del padman, no-cero). Restaurado el trabajador
  de produccion (padInit en hilo) para probar con plugin
  LilyPad. md5 ELF `87832e697174c8140bf5faff07a46ff2`, ISO
  `73e43a3e0f8445afcdc7211702ce4e78`.
- **Diag pads 6:** OPEN@100 (nunca probado; antes se abria en 11f
  y leia en 100) + READs asincronos rpc2 en ambos sids + vigia de
  buffer. md5 ELF `2078f757ace4d44864fecbffe4151f02`, ISO
  `46d3735b46792b6a8475bea70b1c4c05`..
- Verificado: compilación EE limpia (solo warnings preexistentes del
  código DC), KOS de `main.c` recompila igual, host 13/13. Pendiente
  de prueba en PCSX2/hardware (mismo ciclo que Flycast); el backend
  sigue los samples oficiales de libdraw (cube/teapot/texture/font).
  Detalle completo en `ps2/README.md`.

## BUILD 78 — nadie nace sobre baldosa vacía + CPU que evita huecos
- **Generación segura** (`tiles_safe_idx` / `tiles_nearest_safe` en
  tiles.c): baldosa sana = presente (no hueco del mapa), intacta
  (T_XI: no temblando/caída/restaurándose) y sin hielo.
  `spawn_pos()` en main.c elige, para cada jugador, la sana más
  cercana a su punto fijo GM_SPAWN y distinta de las ya asignadas.
  Aplicado en `start_game` (las 4 generaciones: VS AI humano/CPU,
  OP humanos y CPU de relleno) y en `reset_round`, que ahora hace
  `tiles_reset` ANTES de recolocar (antes recolocaba sobre el piso
  de la ronda anterior). La foto del podio también se aparta de un
  hueco a la sana más cercana (p. ej. el cráter del volcán); en
  mapas normales las posiciones no cambian.
- **Respawn tras caer** (sim.c): el azar solo acepta baldosas
  sanas (antes el fallback era `tiles_at(0,0)`, ¡el hueco central
  del volcán!); si nada sale sano, la sana más cercana al centro;
  si no hay ninguna, sigue cayendo y reintenta.
- **CPU que evita huecos** (`ai_input`, BUILD 78): sondea el piso
  con `ai_bad_at/ai_bad_dir` (hueco, caída, temblor, restaurándose,
  hielo, fuera del ring; margen lateral ±0.38). Si está parada
  sobre baldosa mala, huye a la sana más cercana. Si no, puntúa
  giros de 0–180° sobre la dirección al rival restando penalización
  por piso malo a 0.8/1.45/2.1 m y camina al mejor; si todas las
  salidas cercanas están cortadas, frena en vez de entrar al hueco.
  El dash usa la dirección ya corregida y no se dispara frenado.
- Verificado: host 13/13; chequeo propio por mapa (los 3 puntos
  fijos son sanos en los 7 mapas —layout inicial intacto—, el
  centro del volcán se salta a la sana más cercana y una baldosa
  ML nunca se elige); KOS + disco OK. md5 `.cdi.gz`
  `e467851bec5f383162e431a826b81d6f`.
  Entregado como `tres-caidas-f9-BUILD78.cdi.gz` (+ `.cdi`).

## BUILD 77 — fase final solo Rondas + centro de baldosas rojas + sin niebla
- **Fase final solo en modo Rondas**: riendas abajo a los 30 s y
  baldosa cada 10 s quedan dentro de `if (gm_mode == GM_RONDAS)`;
  en los demás modos `sim_ropes_on` se mantiene encendido y no cae
  nada. `match_elapsed` solo avanza en Rondas.
- **Centro del ring**: eliminado el disco plano rojo (malla
  `mesh_disc` r=3.05 colgada de la losa central, que cortaba las
  baldosas caídas). Las baldosas de anillo ≤1 ahora usan la malla
  `mesh_top[9]` roja (0xd8202f) como top, así que el centro se ve
  como círculo de baldosas tintadas y si una cae, se ve el hueco y
  la base. Los conjuntos de puntos amarillos en anillos 2–3 no
  cambian.
- **Sin niebla**: retirado el factor de distancia por parte en
  `render.c` (ya no hay mezcla hacia color de niebla ni recorte
  LOD por niebla); todo se dibuja con su color entero. El culling
  por frustum sigue activo.
- Verificado: host 13/13, KOS + disco OK. md5 `.cdi.gz`
  `d1c1b4d98cdd36d2477e11a2fb2edb5b`.
  Entregado como `tres-caidas-f9-BUILD77.cdi.gz` (+ `.cdi`).

## BUILD 76 — fix textos escalados + camara de ronda ganada

Reporte del usuario con captura Flycast del podio (BUILD 75):
los textos con escala (tbig/ui_text_s de BUILD 73-75) se veian
bugueados/solapados, los encabezados de la tabla se pegaban entre
columnas y el subtitulo del campeon se cortaba a la derecha.
- Todos los textos vuelven a la fuente normal tamano 1 en negrita
  (tbig ahora ignora la escala y usa tcenb; botones de pausa/podio,
  tarjetas y Volver de ajustes, ayudas y subtitulo del podio con
  ui_text comun). Titulos mas chicos pero nitidos, como el resto
  de la UI del port.
- Tabla del podio: encabezados de 3 letras sin solapar (RON/VID/
  SEG/PTS segun el modo, ABT abatidos, EMB embestidas, PLA planchas,
  GOL golpes) y subtitulo corto "J1 campeon a una sola ronda" para
  que entre en la tabla. Se quito la ayuda inferior del podio (se
  pisaba con la linea de FPS).
- RONDA GANADA (pedido): durante round_over la camara se acerca
  suavemente al ganador de la ronda (radio animado cam_rad_cur:
  entra de 13.5 a 9.0 y vuelve al reiniciar) y el ganador reproduce
  su pose/festejo de victoria mirando a la camara, igual que en el
  momento campeon (fighter_party con su fest).
Verificado: test_host 13/13 + KOS make/disc OK; sin llamadas
ui_text_s en main.c. md5 .gz 64b3d04e830152403b6ab6eaa43b24b3.

## BUILD 79 (DC) — Carreras de Karts (primera parte)
- Nuevo modo GM_CARRERAS (6.º en el carrusel): solo aparecen los slots
  conectados (1-3), cada uno en el auto elegido en la pestaña AUTOS del
  vestidor (7 autos rojos sin techo de la imagen con flecha amarilla).
- src/kart.c/h: modelos abiertos con volante agarrado (pose fighter_drive),
  sombra de auto, pista elipse celeste sin decoracion (sky_mode 9),
  camara detras del jugador, HUD de vuelta/posicion/velocidad.
- Controles: A acelera, B frena, R salto; R mantenido girando = derrape
  (0.5s amarillo, 1.1s verde, 1.8s rojo) y al soltar sale el impulso;
  pasarse de 2.6s = trompo hasta velocidad 0. L sin objetos (aun):
  L+izq/der empuja de costado, L+arriba salto fuerte que empuja al caer.
- Fixes de fisica al probar en host: tope de velocidad real 17 (el
  empuje ya no suma sobre el tope), agarre de derrape 2.6 + giro 1.15
  para derrape sostenido. Verificado en host: assets, salto, derrape
  nivel 3 -> boost, exceso -> trompo a vel 0, IA da vueltas, suite 13/13.
- Pendiente: objetos con L (siguiente parte), validacion en Flycast.
- Disco: tres-caidas-f9-BUILD79.cdi.gz md5 c2dab5c8978acd2c3c731496898c0b3f
  (.cdi e292ea5312f1077b7c91426ee2ef81fb).

## BUILD 80 (DC) — Acapulco: primera carrera real
- Pista generica por spline cerrada (Catmull-Rom, 192 muestras por arco,
  perimetro ~394 uds) en vez de la elipse de pruebas; salida en la recta
  de playa mirando +X. Escenario segun boceto: edificios grises modernos
  en sectores 4x4 con LOD cerca (pisos muro/vidrio) / lejos (caja+c remate)
  por distancia a camara + corte a 260 uds, culling de frustum existente,
  far plane dinamico 280 solo en carreras (r_set_far).
- Arena movediza: 2 parches en la recta de playa (discos de arena mojada);
  dentro: tope 4.5, empuje x0.35, arrastre fuerte, hundimiento visual y
  aviso en HUD. Derrape carga lento sobre la arena.
- Vuelta por puertas (25/50/75/meta en orden); atajar ya no cuenta.
  Solo P1 (titular) en esta carrera, sin CPU ni otros jugadores.
- Fix empuje L: combinacion MANTENIDA L+dir (antes solo valia el flanco
  exacto de L) + flanco de direccion con L apretado; respuesta whoosh
  aun sin blanco. L+ARR sigue requiriendo el flanco.
- HUD: sin paneles de lucha en carreras, titulo con panel, minimapa
  estilo MK64, avisos de arena/al reves, meta con tiempo final.
- Verificado en host: perimetro/radios, IA 3 vueltas (111 s), atajo no
  cuenta, arena frena, derrape nivel3+boost, suite 13/13.
- Disco: tres-caidas-f9-BUILD80.cdi.gz (md5 abajo en la entrega).

## BUILD 81 (DC) — fixes de la B79/80 reportados en Flycast
- CAUSA RAIZ "el mapa no aparece": el winding de los quads planos de
  pista (tq) y de los discos de arena quedaba al reves para la regla
  de backface por area en clip de render.c; asfalto, bordes, suelo,
  agua y meta se cullaban desde arriba (solo se salvaba lo recortado
  por el near en la ruta lenta). Fix: mesh_quad(0,3,2,1) en tq y
  triangulos de disco invertidos. Verificado con kcull (draw counts
  por categoria) y dump host (pista completa visible).
- Monster: ruedas nuevas (rin gris + bocina oscura + rayos finos
  contenidos; antes los rayos cruzaban todo el neumatico como moños),
  neumaticos de 10 lados, piso de caja oscuro, estribos, escapes
  verticales tras la cabina y parrilla.
- Hover: dos rectangulos laterales oscuros que conectan proa/tomas/
  abanico; aro del ventilador continuo (anillo de tubos uniendo los
  cubitos); aspas+bocina en nodo RLSP que gira en Z proporcional a
  la velocidad (en las ruedas el giro sigue en X). Detenido no gira.
- Empuje L: ademas de la combinacion mantenida (B80), respaldo de
  teclado X=L / Y=R en carreras por si el gatillo analogico no llega
  como eje; puff de aire al fallar el empuje lateral.
- Presupuesto de dibujo en carreras 30000 -> 60000 (Acapulco dibuja
  mas caras; el resto de modos queda igual).
- Verificado: kcull, dump visual (pista/monster/hover), kfan (giros),
  acap_check TODO OK, suite host 13/13, KOS disc OK.
- Disco: tres-caidas-f9-BUILD81.cdi.gz (md5 en la entrega).

## BUILD 82 (DC) — feedback B81: mapa nuevo, agua de barcos, LOD/culling
- (1) Arenas movedizas FUERA (fisica, dibujo, aviso HUD y hundimiento;
  revocado lo pedido en B80). En la playa se va a fondo (vel max 17.1).
- (2) Edificios que desaparecian: NO era el frustum (mesh_bound es
  conservador correcto) sino el corte de distancia del LOD (260) por
  chunks 4x4 y el presupuesto de caras agotado antes de dibujarlos.
  Ahora LOD por edificio: completo <110 uds, caja simple <=400 uds,
  far plane de carreras 280 -> 420 y presupuesto 60000 -> 90000. El
  frustum por esfera sigue descartando solo lo que no se ve ni un
  pixel (fuera de pantalla, detras del jugador).
- (3) Mapa nuevo mas grande segun boceto image-149 (19 controles,
  perimetro 461, bounds x[-84..94] z[-48..44], salida en la recta de
  playa). Dos atajos verdes como cintas de 11.9 de ancho que unen
  recta norte<->oeste y este<->sureste; el progreso se interpola
  entre extremos (las puertas de vuelta siguen mandando) y el HUD
  avisa "¡ATAJO!". Ancho de calle 10.4 -> 14 (calles grandes).
- (4) Agua con la textura/animacion del mar de los barcos del modo
  normal (hdr_water, 20 frames): variante rectangular
  r_draw_water_rect(x0,x1,z0,z1,t,camx,camz) en render.c/h, franja
  sur z=44..170 tras la espuma de la orilla (z=46).
- (5) Personitas: asomadas en ventanas (torso+cabeza tras el vidrio),
  en balcones (cuerpo completo tras la baranda) y en la calle/playa
  (54 repartidas en 4 mallas por cuadrante). Bordillos: cinta
  blanca/roja alternada a HW+0.55..HW+1.65 a ras del borde en todo
  el circuito y los atajos delimitan el paso.
- Verificado en host: acap2 TODO OK (min-dist no-vecina 17.5 > ancho
  14, IA 3 vueltas 82 s, atajos detectados, sin freno en playa,
  derrape regresion), suite 13/13, dumps visuales (cenital con
  agua/atajos/bordillos, atajo con personita en ventana, seccion
  ciudad->playa->mar). KOS disc OK, BUILD 82 en 1st_read.bin x1.
- Disco: tres-caidas-f9-BUILD82.cdi.gz md5 51b1720465ca8712f066f0cc3685e2a1
  (cdi md5 f486120dcc35f67caa07fca3a4189bc4).

## BUILD 83 (DC) — feedback B82: sin LOD, paredes, cajas en atajos, camara
- SIN LOD en los mapas de carreras: edificios siempre completos (sin
  caja lejana ni corte por distancia; solo frustum por esfera + far
  420). Ventanas como quads planos (antes cajas) para compensar
  caras. Presupuesto de carreras 90000 -> 120000.
- Bordillos 3D como PAREDES (barrera roja/blanca de 0.85 de alto a
  HW+1.05) que bloquean la salida del circuito: clamp de posicion +
  quita de velocidad hacia afuera en kart_track_info, con huecos en
  las bocas de los atajos (anclas +-2.5 muestras / extremos del
  atajo). Las personitas quedan DETRAS de las paredes (offsets desde
  HW+2.6, rechazo >= HW+1.9 en playa).
- Atajos de ASFALTO (ya no verdes) con lineas blancas de borde y
  barrera de CAJAS DE MADERA (18: 3 filas x 3 por atajo, t=0.34/0.5/
  0.66): al atropellarlas salen volando girando, rebotan y se achican
  hasta desvanecerse (0.85 s); renacen al completar la vuelta
  (crates_respawn en el gate de meta). Solo se rompen si el kart va
  clasificado on_shortcut (pasando por el principal quedan intactas).
- Camara del vestidor: pestana AUTOS mas lejana (radio 5.6 -> 8.2,
  fovy 34 -> 40, ojo y 1.7 -> 2.7) para ver el auto entero.
- BUGS DE RAIZ corregidos (causaban mallas invisibles):
  * mesh_new() no inicializaba bok/bounds (malloc): si el byte era
    basura != 0, mesh_bound nunca corria y el culling descartaba la
    malla. Inicializado en mesh_new.
  * render.c saltaba en silencio toda malla con nv > MAX_SCRATCH
    (420): la malla unica de paredes (7920 verts) no se dibujaba.
    Scratch s_clip/s_wpos ahora CRECIENTE (scratch_ensure).
- Verificado en host: acap2 TODO OK (pared clamp=7.85 exacto, hueco
  en boca sin clamp, cajas rotas al cruzar el atajo y ninguna rota
  por la IA en el principal, IA 3 vueltas), suite 13/13, dumps
  (pared de cerca, atajo con cajas y paredes, calle con ciudad
  completa y gente detras de los bordillos, cenital). KOS disc OK.
- Disco: tres-caidas-f9-BUILD83.cdi.gz md5 4f0351807ff2ded4a3a75f09d26a3d45
  (cdi md5 11dcf6639bfba2b60a8826d3d89e0ded).

## BUILD 84 (DC) — feedback B83: camara centrada, atajos separados, meta por cruce
- Camara de carrera CENTRADA en el personaje: objetivo sobre el kart
  (0.4 adelante, y+0.9; antes 3.5 adelante y el kart quedaba abajo),
  ojo y 2.5, yaw sigue mas rapido (4.5) y ojo suaviza a 6.0. Vestidor
  AUTOS: camara corrida 1.9 uds a la izquierda del encuadre para que
  el panel derecho no tape el auto.
- Atajos rediseñados: largos y PARALELOS al circuito (izq: recta
  norte -> arco oeste; der: bajada este -> recta sur), mismo ancho
  que la principal (HW 7.0, antes 5.95), separados ~35 uds en el
  medio con edificios entremedio (verificado en cenital). SC_NPTS
  17 -> 25; cajas mas adentro del corredor (offsets +-4.2).
- Colisiones mejoradas: clamp por UNION de corredores (principal |
  atajos) en kart_track_info usando distancias firmadas a ambos
  (last_main_sd/last_sc_sd): fuera de ambos se devuelve al borde mas
  cercano (exceso <6), sin fugas por las bocas hacia el campo o entre
  edificios; ya no depende de huecos visuales. Clasificacion de atajo
  hasta HW+0.85.
- Meta por CRUCE real: la vuelta cuenta solo al cruzar s=0 hacia
  adelante (prev >=85% y actual <15%); antes disparaba en la ventana
  del 5.5% (~25 uds antes de la linea).
- Verificado en host: acap84 TODO OK (IA 3 vueltas con meta por cruce,
  meta antes/cruzando, pared=limite exacto, corredor de atajo sin
  clamp, fuga contenida, cajas solo en atajo), suite 13/13, dumps
  (cenital con edificios entre calles, atajo con cajas, kart centrado
  en calle y en recta de playa). KOS disc OK.
- Disco: tres-caidas-f9-BUILD84.cdi.gz md5 e22e9b90d40156010e55b8124ab5cb9d
  (cdi md5 f5677cd7d52a96ab011941700b29869d).

## BUILD 85 (DC) — feedback B84: niebla + LOD grande, barricadas, muros recortados
- Niebla de colores en carreras: r_set_fog(120,330) en render.c,
  mezcla por parte hacia el color de horizonte (sky_mode) segun
  distancia del centro del mesh a la camara; apagada fuera de carreras
  (default 100000/101000). Reemplaza el anulado desde B77.
- LOD de edificios en 3 niveles con rangos grandes: full (ventanas,
  balcones, personitas) <140 uds; mid (bandas de piso sin ventanas ni
  personas) 140-320; far (caja simple con remate, shade x0.88) 320-420;
  mas lejos ni se envia. Detras de la niebla va el LOD mas extremo.
  Esto supersede la orden B83 de "sin LOD" (FPS 14 / 945 caras en B84).
- Muros-bordillo recortados: los segmentos que invaden el otro
  corredor (a <HW+1.3 del eje del atajo/principal) se omiten, para que
  no queden paredes sin colision cruzando las bocas de atajo.
- Barricadas de cajas: en las entradas (t=0.05) y salidas (t=0.95) de
  AMBOS atajos, piramide de 3 niveles (11+10+9 cajas, paso 1.26,
  tapando todo el ancho), mas fila central de 3 a mitad de atajo:
  126 cajas en total (CRATE_MAX 168, campo hy para respawn por nivel).
  Romperlas exige estar sobre el atajo (on_shortcut) y claramente del
  lado del atajo (discriminador |last_sc_sd| < |last_main_sd|-3.0),
  asi la IA por la principal ya no las rompe rozandolas.
- Verificado en host: acap84 TODO OK (IA 3 vueltas 83.1 s, barricada de
  entrada: 0 rotas sin entrar / 5 al cruzar), suite 13/13, dumps
  k85 (cenital, atajo con barricada, niebla en extremo este, calle,
  pared-bordillo). KOS disc OK.
- Disco: tres-caidas-f9-BUILD85.cdi.gz md5 09a85325e950bd3e195a58ea5f2f1ad9
  (cdi md5 36f219de866d49a7db1da481a02931c4).

## BUILD 86 (DC) — vestidor: pestanas corredizas, colores, estilos y piezas
- Fila de pestanas del vestidor CORREDIZA: 7 pestanas (LUCHADOR,
  TRAJES, FESTEJOS, AUTOS, COLORES, ESTILOS, PIEZAS); al cambiar, la
  fila se mueve a la izquierda con la activa siempre visible dentro
  del panel (ventana deslizante, sin superposiciones). La cajita
  contador/J1 de AUTOS se corrio a x548 y los flavor se acortaron
  para que no se pisen.
- Velocidades por auto (topsp x12 = KM/H en pantalla): FORMULA
  17.5/210, MUSCLE 17.2/206, SUPER 17.0/204, HOVER 16.5/198,
  SEDAN 16.2/194, BUGGY 15.8/190, MONSTER 15.0/180. En la rejilla de
  AUTOS el subtitulo "SIN TECHO" paso a "VEL XXX KM/H". Factor de
  aceleracion propio por modelo (accel_f 0.88..1.08).
- COLORES: 15 (rojo, azul, amarillo, verde, rosa, naranja, purpura,
  negro, blanco, gris, marron, celeste, cian, gris oscuro, fucsia).
  La carroceria se construye con paleta derivada del color elegido
  (base, oscura x0.62, clara x1.16); tarjeta y celdas de AUTOS toman
  el color elegido.
- ESTILOS (disenos/vinilos, tenidos por el color base): LISO,
  LLAMAS (lenguas amarillo/naranja barriendo el costado + capot),
  PUNTOS (cuadrados negro/lima en catarata trasera), RAYAS (bandas
  blancas/negra laterales + capot/tapa) y SALPICADURA (tajos
  diagonales amarillo/negro).
- PIEZAS (tuning, bits por slot, se adaptan por auto via tabla
  ANCH): ALERON GT, ALA RALLY, COLA DE PATO, LABIO TRASERO, TOMA DE
  AIRE, VENTILACIONES, FALDONES, ESCAPE DOBLE (titanio azul/morado),
  ESCAPE VERT. (chimenea cromo) y TANQUES LAT. (cromo). Alerones y
  tomas/vent se pintan con el color del auto. En PIEZAS, A activa/
  desactiva y la camara se mueve (foco/direccion/distancia locales
  por pieza en kart_part_focus) para ver la pieza en detalle.
- Sistema de variantes: assets base rojos intactos (IA); cada slot
  humano (0..2) construye su variante (car+color+estilo+piezas)
  perezosamente (kart_set_paint/kart_paint_asset, KartState.paint).
  KART_MAX_PARTS/POOL 128 -> 208 (variante maxima probada: buggy
  todas las piezas + llamas = 117 parts).
- Verificado en host: suite 13/13, acap84 TODO OK, dumps v86
  (sedan azul llamas+GT+toma+escape, formula amarilla puntos+rally+
  vents, muscle verde rayas+pato+tanques, monster fucsia
  salpicadura+chimenea+GT, buggy cian todo, hover negro liso).
  KOS disc OK.
- Disco: tres-caidas-f9-BUILD86.cdi.gz md5 f1360dd188af2a05a98194878bd8d66c
  (cdi md5 3727c82cf2e4edb54482218bbb81bea1).
- Nota operativa: mkdcdisc usa TMPDIR para scratch (~740 MB);
  /tmp es tmpfs de 992 MB y se lleno (bus error). Empaquetar con
  TMPDIR=/home/user/tmpbuild. Se borraron los discos BUILD78..85.

## BUILD 87 (DC) — feedback B86: camaras, cajas, ayudas, bordillos, nadadores, nubes
- Camara de PIEZAS corregida: no aplica la corrida lateral de 1.9 uds
  de la camara de AUTOS (a 3 uds de distancia sacaba el auto del
  cuadro); foco = punto local rotado por sway, distancia +0.6.
  Lista de piezas desplazable (7 filas visibles, filas de 25 uds).
- Cajas con colision real: crates_touch reescrita: radio 1.55; rompe
  al atropellar en el atajo o por solape profundo (<1.02) desde
  cualquier lado; si solo roza de costado, empuja como pared (sale
  del solape y cancela la velocidad entrante). Sin puerta de
  velocidad minima ni discriminador de corredores.
- ¡ATAJO!/derrape/trompo/cuenta regresiva ya no se dibujan sobre la
  pausa (guard !paused en los banners de carrera).
- Ayudas segun el modo: la pausa en CARRERAS muestra controles y
  objetivo de carreras. Ajustes > CONTROLES: dos columnas, MODO
  PELEA (un solo diagrama, los controles son iguales para todos) y
  CARRERAS. Ajustes > COMO SE JUEGA: texto de OBJETIVOS de todos los
  modos, desplazable con ARR/ABA (14 lineas, ventana de 9).
- Vestidor: L/R (gatillos analogicos del editor) giran al personaje
  y al personaje+auto (vest_rot_off sumado al sway; se reinicia al
  entrar). Camara de luchador mas arriba (ojo y 2.3, centro y 1.18).
  Hints acortados para que no se corten en el panel.
- Bordillos: hueco solo del lado que diverge el atajo (wall_gap_side
  por signo lateral, +-1.2 muestras), recorte contra el corredor
  opuesto de HW+1.3 a HW+0.35, cajas mas largas (l*1.22+0.3) para
  cerrar los huecos en curva. Orilla: arena hasta z=50, espuma
  z46..49.2 y agua desde z=47 (el bordillo ya no flota sobre el agua).
- Personitas en el agua (z>=47): sumergidas (y0=-0.72) con flotador
  (anillo de 8 cajitas naranja/blanco). Nubes: 9 puffs de cajas
  achatadas a y58..84 que derivan lento sobre Acapulco.
- Arranque de carrera: durante la cuenta regresiva brake=0 y
  velocidad en cero (antes brake=1 por 3 s dejaba el kart yendo en
  reversa a -5 u/s: el "auto-retroceso" al largar).
- Verificado en host: suite 13/13, acap84 TODO OK, dumps k87
  (cenital con bordillos continuos y nubes, playa con orilla nueva,
  curva este). KOS disc OK (TMPDIR en disco grande).
- Disco: tres-caidas-f9-BUILD87.cdi.gz md5 14f9446353e92577f6a45b6d8ecb4a37
  (cdi md5 c7f9bcc6e6cdae9f504d721c6f9afb65).

## BUILD 88 (feedback Flycast B87: imagenes 183-191)
- Vestidor: L/R ya NO gira el modelo; orbita la CAMARA (csway =
  sway + vest_rot_off solo para la camara del editor, personaje y
  auto/piezas; el modelo queda con el sway puro). Hint: L/R: ORBITAR.
- Steering del jugador humano invertido en el input de carrera
  (ki->steer = -ki->steer tras dpad/joystick; la IA no pasa por ahi).
- Cajas: TODAS se las lleva el auto en movimiento (o en el atajo):
  contacto 1.55 sin filtro de altura para el golpe (el filtro Y de
  1.45 dejaba las altas inamovibles); quieto contra una caja empuja
  como pared. Derrumbe en cadena: al romper una caja, las de arriba
  de la columna (misma huella 1.05, hasta +3.6 de altura) caen con
  vy menor. Sin regeneracion por vuelta (fuera crates_respawn);
  kart_crates_reset() solo al largar cada carrera (start_game).
- Bordillos: largo compensado por curvatura (l*1.12+0.3 + WO*|dyaw|
  *0.6) para cerrar los huecos del lado exterior en curva; orilla
  corrida: arena hasta z=58, espuma z55.5..58.5, agua visible desde
  z=54 (nunca bajo los bordillos de la recta de playa). 14 nadado-
  res sembrados en el agua (z54.5..62, lejos de la pista) con
  flotador.
- Nubes blancas puras y mas bajas (y34..48, cajas mas grandes):
  visibles en el cielo de juego; la niebla solo las lava de lejos.
- Sombra del auto como la de los luchadores: copia aplastada del
  MISMO modelo (escala local Y 0.05, XZ x1.07, tinte negro opaco),
  dibujada dentro de kart_draw en la lista OP justo antes del auto;
  fuera el quad semitransparente anterior.
- Empuje lateral MUY fuerte: rival 18.0 horizontal / 7.5 vertical
  (antes 9.5/2.5); slam aereo 20.0/11.0 (antes 10.5/5.0). El propio
  conserva retroceso corto.
- Verificado en host: suite 13/13, acap84 TODO OK (barricada
  rotas/volando=36, derrumbe en cadena), dumps k88 (cenital:
  bordillos continuos, arena ancha entre bordillo y agua, nubes
  sobre la pista; playa: sombra negra bajo el auto, bordillos
  continuos, nadadores; cielo: nubes visibles).
- Disco: tres-caidas-f9-BUILD88.cdi.gz md5 bc762e17daa6ab29801a6ba344ae1dba
  (cdi md5 eebf7ee6d06dc8c51ab1061c9e64d7dc).

## BUILD 89 (feedback Flycast B88: imagenes 192-201, vestidor)
- Sombra del auto apoyada en la superficie bajo el kart: piso de la
  pista en carrera (kart_set_shadow_floor(0)) y superficie del
  podio en el vestidor (0.58, la altura del preview; antes la
  sombra caia al piso del ring y se veia flotante bajo el podio).
  En el aire la sombra se queda en el piso y se achica apenas.
- FORMULA: brazos de suspension delanteros (2 por rueda, desde el
  monocasco hasta la rueda) y traseros cortos: las ruedas ya no
  flotan desconectadas de la nariz angosta.
- Piezas adaptadas al FORMULA (add_tune, caso car==0):
  * ALERON GT / ALA RALLY estilo F1 en la posicion del alerón de
    fabrica (y1.32/1.44, z-1.90, plano ancho con endplates y
    soportes centrales); con pieza de aleron el de fabrica NO se
    construye (formula_no_wing en kart_paint_asset: ya no hay
    doble aleron flotante sobre el motor).
  * TOMA DE AIRE: sobre el motor detras del cockpit (airbox F1),
    no sobre la nariz.
  * VENTILACIONES: sobre los pontones laterales, no sobre el capo.
  * COLA DE PATO / LABIO TRASERO: sobre el fin de la cubierta del
    motor (z-1.42/-1.52) en vez de rear_z (aire sobre el difusor).
  * TANQUES LATERALES pegados a los pontones (x=wid/2+0.03,
    centrados en z=-0.35).
  * ESCAPE VERTICAL mas bajo e integrado (techo floor+1.12).
  * kart_part_focus del Formula: alerones (1.32/-1.85), toma
    (1.08/-0.62) y ventilaciones (ponton 0.62/0.62/-0.35).
- Verificado en host: suite 13/13, acap84 TODO OK (barricada 36),
  dumps k89 del Formula (base/GT/Rally, 3/4 y lateral: suspension
  completa, alerones F1 sin duplicar, toma sobre el motor,
  ventilaciones en pontones, tanque pegado, sombra en el asfalto).
- Disco: tres-caidas-f9-BUILD89.cdi.gz md5 a2a8a8dc971ef9b9256963c80a08afe8
  (cdi md5 781e7be6e7899a1a0117f160dbe03766).

## BUILD 90 (feedback Flycast B89: imagenes 202-207, Formula)
- TOMA DE AIRE eliminada del FORMULA: add_tune no la dibuja en
  car==0 y la lista PIEZAS del vestidor la omite para ese auto
  (navegacion que esquiva el bit 4 + dibujo con mapeo fila->bit;
  normalizacion al cambiar de auto a Formula).
- Alerones EXCLUYENTES: encender GT apaga Rally y viceversa (toggle
  en main.c; add_tune ademas prioriza GT si vienen ambos bits). Un
  solo aleron por vez, en todos los autos.
- FALDONES del Formula: lamina HORIZONTAL negra bajo el monocasco
  (y0.29, ancho 1.20: sobresale apenas por los lados), pegada al
  chasis entre ejes. Adios al rectangulo vertical flotante.
- ESCAPE DOBLE del Formula pegado: sale del monocasco trasero,
  baja bajo la cubierta y termina en el difusor apenas
  sobresaliendo, con las puntas de color.
- ESTILOS del Formula re-apoyados en su carroceria real
  (add_livery_formula): LLAMAS dentro del ponton (sin las que
  volaban arriba) + llama central sobre la nariz inclinada como
  ella; PUNTOS en 2 filas dentro del ponton + sobre el techo del
  monocasco (ya no flotan); RAYAS laterales en el ponton y dobles
  sobre la nariz siguiendo su angulo; SALPICADURA con barras mas
  cortas dentro del ponton y dos sobre el monocasco (sin el bloque
  amarillo volando fuera de la nariz angosta).
- Verificado en host: suite 13/13, acap84 TODO OK, dumps k90 del
  Formula con los 4 estilos + faldones/escape (3/4 y lateral):
  todo pegado a pontones/monocasco/nariz, faldon horizontal bajo
  el auto, escapes al difusor.
- Disco: tres-caidas-f9-BUILD90.cdi.gz md5 0d6a3cdc07bf1a60303cff9608fb841a
  (cdi md5 10379a499c61f6bc2c97d119d0599af3).

## BUILD 91 (feedback Flycast B90: imagenes 208-212 + optimizaciones)
- COLA DE PATO y LABIO TRASERO excluyentes (toggle en main + precedencia
  en add_tune: con pato no hay labio). Un solo accesorio de cola.
- ESTILOS del SUPER re-apoyados (add_livery_super): llamas dentro del
  lateral (sin las que volaban sobre el borde), puntos en 2 filas
  dentro del cuerpo + sobre la cuna inclinada, rayas laterales/cuna/
  tapa siguiendo pendientes, salpicadura con barras dentro del
  contorno y dos sobre la cuna. Nada flotando.
- MONSTER: escape doble remontado a la caja trasera (sale bajo el
  porton, puntas apenas sobresaliendo; antes colgaba bajo el chasis
  entre las ruedas). Piloto mas arriba: la altura del fighter suma
  el exceso de floor_y (Monster +0.48, Hover +0.14) en carrera y en
  el preview del vestidor.
- CARGA de carrera: camara frontal-3/4 del kart foco (recto, de
  frente con paneo suave) mostrando su auto configurado con
  colores/piezas/estilos, en vez de de espaldas.
- OPTIMIZACIONES (objetivo >=25-30 FPS en carreras):
  * CHUNKING de pista: suelo/asfalto/atajos/checker/bordillos
    fusionados en mallas por celda espacial de 48 uds (8x9 celdas)
    con bounds propios. Antes cada quad era su propia malla/part
    (~900 draws por frame); ahora ~50 chunks y el frustum culling
    descarta celdas enteras fuera de pantalla. Normales por cara:
    fusionar es seguro.
  * Frustum culling ya existia por part (render.c); con chunks por
    celda ahora descarta de verdad. Occlusion: la niebla (120/330)
    + far 340 recortan lo invisible tras curvas; no hay occlusion
    queries en PVR, el recorte por distancia cumple ese rol.
  * Far de carreras 420->340 y LOD de edificios afinado
    (full<110, mid<230, corte 340): menos prims enviados, aspecto
    identico tras la niebla.
  * IA escalonada: rivales a >45 uds del jugador actualizan su
    input cada 3 frames (cache), fisica completa siempre.
  * Colisionadores primitivos: ya era el sistema (segmentos con
    normal para paredes, circulos para cajas); el rayo de
    suspension no aplica (kart arcade, suelo plano en carreras).
  * Audio: el mezclador ya acota voces (sin overflow, test 13); no
    hay motores continuos por kart que priorizar.
  * Pooling: FX/particulas ya pooled con arrays fijos; las cajas
    rotas reutilizan su nodo/malla. Sin instancing en PVR: el
    batching por chunk cumple el rol de envio unico por celda.
- Verificado en host: suite 13/13, acap84 TODO OK, dumps k91
  (cenital identico a B88: el chunking no rompe nada; Super con
  los 4 estilos pegados; Monster con escape a la caja).
- Disco: tres-caidas-f9-BUILD91.cdi.gz md5 0208b4cc73ca903cdad048c4cae3a2ce
  (cdi md5 f34835b51aea3c1f299346947ad8ca18).

## BUILD 92 (feedback Flycast B91: imagenes 213-217)
- DERRAPE con limite de 45°: en kart_update, tras aplicar el giro,
  clamp del angulo entre yaw y la velocidad a ±0.785 rad.
- FUEGO del derrape/boost desde las LLANTAS TRASERAS: dos llamas
  (una por rueda trasera, ±wheel_x a la altura del eje) en vez de
  una sola centrada tras el auto.
- CAMARA del vestidor (LUCHADOR) siempre centrada: el offset lateral
  del objetivo (1.05) ahora rota con la orbita L/R (eje derecho de
  vista), igual que en AUTOS; al orbitar el personaje ya no se
  descentra en pantalla.
- TOMAS DE AIRE y VENTILACIONES apoyadas con la pendiente real de
  cada capot/cuna: campo hood_rx en ANCH (Super 0.18, Buggy 0.34,
  Hover 0.25, Monster 0.16) y las piezas se rotan/offsetan con
  tan(rx). Muscle: toma sobre el blower (y 1.16) y ventilaciones
  frente al blower (z 1.66). Los estilos de capot genericos tambien
  heredan la pendiente.
- MENU DE MODOS: al resaltar CARRERAS (ms_row; gm_mode recien se fija
  al confirmar) cada slot reclamado se muestra CON SU AUTO
  configurado (color/estilo/piezas via kart_set_paint + instancia
  por slot) con el piloto sentado; espaciamiento centrado por
  cantidad de jugadores y MODE_CAMX[5] -2.40 -> -1.10.
- CARAS sin parpadeo: capas de los ojos separadas (.97/.995/1.02/
  1.08/1.14 en vez de .985/.992/1.0/1.055/1.11) y corregida la capa
  rim del ojo derecho, que reusaba el centro .97 en vez del .995.
- Verificado en host: suite 13/13, acap92 TODO OK, dumps k92
  (fuego en ambas ruedas traseras del F1; tomas/ventilaciones
  apoyadas en Sedan/Super/Buggy/Hover/Muscle/Monster; cara limpia).
- Disco: tres-caidas-f9-BUILD92.cdi.gz md5 1dc1783d55a4e579406821b55d480b9c
  (cdi md5 21114f85cbf11c2685fbab8e5380190a).

## BUILD 93 (feedback Flycast B92: imagenes 218-221 + desarrollo del modo)
- Fuera el texto "¡ATAJO!" flotante (el atajo en si sigue igual).
- JALAPEÑOS VERDES: pads con forma de jalapeño en los 3 puntos del
  boceto (s145 curva superior izquierda, s88 superior derecha, s26
  recta de la playa). Al pasarlos: boost nivel 2 (llama verde,
  pow 6, 1.15 s); renacen a los 8 s con pop-in. Sirven para todos.
- CUENTA REGRESIVA: bips en 3-2-1 (A_TICK) + campana y cartel
  "¡VAMOS!" verde al salir; el acelerador queda bloqueado hasta 0.
- RIVALES en CARRERAS: al confirmar el modo ahora se elige rival
  como en los demas modos. VS CPU llena la grilla de 3 (P1 + 2 CPU,
  o 2 humanos + 1 CPU); VS OP corren los humanos reclamados
  (P1+P2+P3) y suma 1 CPU solo si hay un solo humano.
- CPU ALEATORIA: personaje (distinto, skin al azar), auto, color,
  estilo y piezas al azar por slot libre. Antes de largar elige:
  tomar atajos (si/no) y usar derrape (si/no) — la IA apunta a la
  boca del atajo y lo recorre si eligio; si no, sigue el principal.
- RUBBER-BAND: factor de velocidad maxima segun la brecha con el
  titular (atras: hasta +14%; adelante: hasta -14%), suave.
- L+ARR (salto fuerte): bocanada de humo grande (FX_SMOKE nuevo)
  y el rival mas cercano (a <=15 u, CPU u humano) gira 2 s / 2
  vueltas sobre su eje hasta estabilizarse (kart_start_spin con
  duracion/giros; el trompo de derrape y el slam mantienen lo suyo).
  La IA salta rara vez (solo con un rival a <9 u, cada ~13-31 s).
- ESTIRADO CTR: al saltar el kart se estira (escala Y +32% en el
  aire segun altura/vy) y al aterrizar se aplasta 0.18 s.
- SALIDA RECTA: la grilla paso a la recta plena tras la linea
  (s 3.0/1.2; antes salia en s~190 justo tras la kink del 187,
  torcido). La pantalla de carga de carreras dice ACAPULCO con su
  regla ("El circuito de la playa: arena, mar y derrapes.").
- Verificado: suite host 13/13, acap84 TODO OK, test93 nuevo
  (salida recta, jalapeño+respawn 8 s, IA con/sin atajo, trompo
  de 2 s, estirado CTR) TODO OK; dumps k93 (jalapeño en s26,
  grilla recta de 3). Compila DC OK (BUILD 93 en el binario).
- Disco: tres-caidas-f9-BUILD93.cdi.gz md5 2e54afbbaf204d2678354b6b707061b2
  (cdi md5 c126dfea18df46ed56da066fcd1a0f1b).

## Port PC (BUILD 93) — 2026-12-29
- `TresCaidas-PC-BUILD93.exe` (3.463.680 B, md5 `94d9c5b41a2ce88ce8a18082f578c1d5`): UN solo .exe con todo adentro (musica, agua, fuentes y codigo compilados; sin simbolos: enlazado con `-s`). Nada suelto para abrir.
- Backend en `pc/`: rasterizador PVR por software (`pc_raster.c`, consume el mismo stream de primitivas: strips, texturas RGB565/ARGB4444, bilinear, listas OP/TR, depth segun header), plataforma Win32 con Zig cc (`pc_platform.c`: ventana 640x480 DIB, teclado + XInput en runtime, audio WinMM 22050 Hz mono via el mismo snd_stream), fuente BIOS horneada DejaVu en atlas 12x24 (`pc_bfont.c` + `pc_glyphs.h`), musica ADPCM como array C (`pc/music_pc.c`, generada de `assets/music.adpcm` porque el `.incbin` ELF no va en PE). Shims KOS/PVR en `pc/shim/`.
- El juego compila con `-DTC_PC`: `main.c` renombra `main` a `tc_game_main` y `audio.c` habilita el stream tambien en PC. Subsistema PE parcheado a GUI (2) tras enlazar.
- Validacion: harness Linux (mismo codigo, plataforma falsa) corrio 2600 frames sin crash; capturas PPM->PNG de lobby, vestidor (Ajolote con trajes/festejos), selector de modo y combates en arena con agua bilinear, HUD y puntajes OK.
- Controles PC: flechas = D-Pad/stick; A=confirmar/salto, S=dash, W/D = X/Y, Enter=START, Q/E = gatillos L/R (E acelera). Gamepad Xbox (XInput) tambien.

## Port PC BUILD 94 — 2026-12-29 (WASD + mouse + optimizacion)
- `TresCaidas-PC-BUILD94.exe` (3.524.096 B, md5 `0e9ef691cf4f1636c979e8a903d8631c`), un solo .exe GUI sin simbolos.
- **WASD** por defecto (menus y gameplay; flechas siguen como alternativo): Espacio=A, F/J=B, G/K=X, H/L=Y, Enter=START, Q/E gatillos L/R. En CARRERAS: Espacio acelera, F frena, E (o H) derrape/salto, Q (o G) accion; en PELEA: Espacio salto, F dash, G golpe. Gamepad XInput con gatillos analogicos LT/RT.
- **Mouse en menus** (`tc_mouse_augment` en main.c, solo TC_PC): lee el estado real y las mismas coordenadas del dibujo — lobby (tarjetas: hover mueve cursor, click une/edita, bordes cambian luchador, JUGAR, iconos), vestidor (7 pestanas clicables + grillas de luchador/trajes/festejos/autos/colores/estilos/piezas, hover selecciona, click en la elegida = LISTO/toggle), modo de juego (columnas del carrusel, dots de duracion, Volver, iconos), paso rival (VS CPU/VS OP), ajustes (tarjetas + Volver + rueda/Click en la ayuda), podio (REVANCHA/MODO/LUCHADOR) y carga (click salta). Pulsos cada 6 frames; clicks con destino pendiente se completan solos (mueven y confirman). Textos de ayuda del PC bajo #ifdef TC_PC.
- **Optimizacion** (el rasterizador era el cuello): pc_raster.c reescrito con scanline por segmentos + 54 variantes especializadas por macro (textura x blend x depth x perspectiva) generadas de `pc/tri_list.inc`; se decodifica el bit FLAT y se rellena con color constante sin divisiones; depth ALWAYS ya no toca zb; el framebuffer se dibuja directo en el DIB de la ventana (present sin memcpy). Medido en el harness: cpu de 35-46 ms a 7-11 ms (110-140 fps en este servidor lento; en una PC real va a 60 fps de sobra). Verificado con frames: lobby, vestidor (trajes), carrusel CARRERAS, rival, carrera Acapulco con minimapa y kart acelerando.

## BUILD 94 (DC) + BUILD 95 (PC) — 2026-12-29: vestidor sin salir + JKL + boton PESTANA
- **Vestidor (DC y PC)**: A confirma la eleccion SIN salir (se sigue editando traje/festejo/auto/colores/estilos/piezas sin re-entrar); salir con el boton VOLVER (B) o START. Textos DC: "A: ON/OFF  B: VOLVER" / "XY: PESTANA  B: VOLVER".
- **DC**: `tres-caidas-f9-BUILD94.cdi.gz` (BUILD_TXT DC = "BUILD 94").
- **PC**: `TresCaidas-PC-BUILD95.exe` (3.530.240 B, md5 `903d9e12f355b42fd36e62a65bdf7849`).
  - Controles: **J=golpear (X), K=saltar (A), L=dash (B)**; alternativos Espacio=A, F=B, G=X, H=Y. WASD sigue moviendo. Textos de ayuda PC actualizados (lobby, HUD pelea/carreras, AJUSTES>CONTROLES).
  - Boton "PESTANA >" al pie del panel del vestidor (click = pestana siguiente); la tarjeta del luchador y el icono play salen con VOLVER (B). Las pestanas de arriba siguen clickeables.
  - Validado en harness: trajes por mouse, boton a AUTOS, salida por tarjeta (B) conservando el traje en lobby, carrera con K=acelerar (HUD "K: acelera L: frena E: derrape Q: empuja", BUILD 95).

## BUILD 95 (DC) + BUILD 96 (PC) — 2026-12-30: titulo + attract + mouse click-only
- **Pantalla de titulo (DC y PC)**: el juego arranca en M_TITLE con "TRES" (celeste) y "CAIDAS" (rosa) en grande (ui_text_s escala 4.0) sobre la escena del ring con los 3 luchadores en podios; aviso parpadeante "PULSA ENTER/START PARA JUGAR" + BUILD_TXT. A/START (o click en PC) entra al lobby.
- **Attract automatico**: sin pulsar nada durante 10 s, start_attract() corre una pelea demo solo-CPU de GM_RONDAS opcion 1 (3 rondas) con 2 o 3 luchadores al azar (personaje sin repetir, skin y festejo al azar) en mapa sorteado (rand % 7). SIN interfaz: ni HUD ni pantalla de carga, solo el aviso parpadeante. Sale con A/START (click en PC = A; en carga tambien B) -> titulo; al terminar las rondas, setup_podium() devuelve al titulo sin pasar por el podio. En M_GAME attract no hay pausa.
- **Font**: font_text_s ahora avanza FONT_ADV_PX * scale (antes el glifo escalaba pero el avance no; el titulo se veia corrupto). Los textos a escala 1 no cambian.
- **PC**: Enter = confirmar (CONT_A), I = Y, P = START (pausa/jugar/unierse). Textos actualizados: lobby "I: AJUSTES" y unirse con P, pausa con P. Alternativos previos se mantienen (Espacio=A, F=B, G=X; J/K/L = X/A/B).
- **Mouse click-only (PC)**: mover el mouse ya NO cambia la seleccion (retirado el hover de B94/B95). El click fija un destino pendiente (tc_m_pend 1..9: columnas/dots/rival de modosel, tarjetas de ajustes, podium, pestanas y rejillas del vestidor con subfiltro, tarjeta/izq/der del lobby) y pulsos automaticos cada 6 frames lo completan y confirman; confirmar una celda ya elegida manda A sin salir (toggle en PIEZAS). En titulo el click = A; en attract el click sale de la demo.
- **Validacion (harness Linux, reloj virtual dt~33ms)**: ciclo natural titulo->10s->attract->fin de rondas->titulo repetido 2 veces (sin HUD, con aviso); click en attract -> titulo -> click -> lobby; hover no cambia seleccion en vestidor ni modosel (AJO se mantiene con el mouse encima de otra celda; el click pasa a TECOLOTE); lobby conserva el personaje tras VOLVER; modo CARRERAS + VS CPU y carrera Acapulco a 63 km/h con HUD K/L/E/Q y BUILD 96.
- **DC**: `tres-caidas-f9-BUILD95.cdi.gz` (4.121.088 B, md5 `fad0bbe57e381cbffcb3a0960e979522`); CDI crudo de 740.076.137 B (misma estructura padded que B94). OJO: mkdcdisc NO comprime el .gz (escribio el CDI crudo con extension .gz) -> gzip -9 externo. Tambien: su temp por defecto en /tmp tmpfs se lleno (618M residuales) y moria por OOM; usar --temp-dir en el workspace.
- **PC**: `TresCaidas-PC-BUILD96.exe` (3.540.480 B, md5 `10f7d8073d74ebda4e5be04e8e295709`), un solo .exe GUI sin simbolos. El port PC es C puro: src/*.c + pc/*.c con zig cc.

## Port Android (BUILD 97) — 2026-12-30: APK tactil completo
- `TresCaidas-Android-BUILD97.apk` (5,4 MB, md5 `2bf104e4ac91c49402e029d4783394b1`), paquete `com.trescaidas`, minSdk 28 (Android 9+), ABIs arm64-v8a + armeabi-v7a + x86_64, firma debug. Rebuild con `bash android/build.sh` (SDK/NDK 27 en `~/.cache/android/sdk`).
- **Arquitectura**: mismo C que PC (`src/*.c` menos `music_data.c` + `pc_raster.c`/`pc_bfont.c`/`music_pc.c`) con `-DTC_PC -DTC_ANDROID`, compilado con clang del NDK (target android28) a `libtrescaidas.so`. Java: `MainActivity` con `GameView` (SurfaceView RGBA_8888) + `OverlayView` tactil transparente encima; d8 + aapt2 + zipalign + apksigner (sin Gradle).
- **android/native/android_platform.c** (espeja a pc_platform.c): timer CLOCK_MONOTONIC; `maple_dev_status` arma el pad desde el estado tactil JNI (joystick/dpad/botones/gatillos) y llama a `tc_mouse_augment`; mouse/wheel los provee Java (coordenadas ya en 640x480 con el mismo letterbox); audio `snd_stream` sobre AAudio PCM16 22050 Hz mono (el callback pide BYTES como en KOS — a diferencia del WinMM de PC que interpretaba mal el tamano); present copia el fb 640x480 a un ANativeWindow con letterbox y pacing a 60 fps. El juego corre en un pthread propio lanzado desde `surfaceCreated`; `tc_get_mode()`/`tc_get_attract()` (nuevos en main.c) le dicen al overlay cuando hay gameplay.
- **Overlay tactil (SOLO en gameplay, no en attract)**: joystick virtual abajo-izquierda + D-pad arriba-izquierda, stick derecho decorativo abajo-derecha, diamante **A/B/X/Y** arriba-derecha con los colores/simbolos del mando (verdes/rojos/azules/amarillos como la foto), gatillos **L/R** en pills arriba y **Start triangular** al centro (simbolo DC). Multitouch real: cada dedo maneja su control y deslizar entre botones del diamante reasigna.
- **Menus 100% tactiles** (el overlay no dibuja nada): el dedo es el mouse — mover/arrastrar posiciona, soltar = click. Arrastrar vertical genera rueda (ayuda de ajustes). En el titulo, tocar la pantalla empieza (= A/Start). En attract, tocar sale de la demo. Vestidor/lobby/modosel/ajustes/podio funcionan con los mismos destinos del mouse de PC.
- **MODESEL Android**: 1 toque elige el modo (sin confirmar); el 2do toque en el mismo modo manda A y auto-confirma **VS CPU** (pend 2) -> arranca la pelea directo, sin pasar por la pantalla de rival.
- **Textos Android**: titulo/attract "TOCA LA PANTALLA PARA JUGAR"; lobby "TOCA: UNIRSE/EDITAR", "TOCA 2 VECES: EDITAR", "AJUSTES", JUGAR "TOCA TU TARJETA"; vestidor "TOCA: ELEGIR", "TOCA: PIEZA (ON/OFF)", "TARJETA: VOLVER". El resto de las guardas de texto PC excluyen TC_ANDROID y caen a los textos de botones (los del overlay), p.ej. HUD de carrera "A: acelera B: frena R: derrape L: empuja". BUILD_TXT Android = "BUILD 97".
- **Validacion**: APK verificado (apksigner Verifies, badging, 3 ELF correctos por ABI, 7 simbolos JNI exportados). Sin emulador en el sandbox: la logica tactil se valido con harness Linux `-DTC_ANDROID` (reloj virtual): titulo --tap--> lobby --tap tarjeta--> vestidor --tap tarjeta--> lobby --tap JUGAR--> modosel --tap CARRERAS--> queda elegido sin confirmar --2do tap--> VS CPU -> carrera Acapulco a 63 km/h con HUD de botones, BUILD 97. Falta la prueba en un telefono real (pendiente del usuario).

## Port Android BUILD 97 — correccion de cierre al arrancar (minimo Android 11)
- Reporte del usuario: el APK "se cierra solo" al abrirlo. Sin emulador utilizable en el sandbox (el emulator actual exige KVM y no hay /dev/kvm; TCG x86_64 eliminado), se diagnostico por analisis: las .so no tenian simbolos indefinidos raros (45-51, todos de sistema) ni TEXTREL.
- **Causa mas probable**: el stack por defecto de un pthread en Bionic/Android es de 1 MB (en PC/Linux, 8 MB); el arranque del juego (arena_build, tiles, fighter_build x8, fonts) desborda ese stack y el proceso muere apenas abre. Arreglo: `pthread_attr_setstacksize(16 MB)` al crear el hilo del juego.
- Refuerzos en la misma pasada: (a) `ANativeWindow_setBuffersGeometry(RGBA_8888)` al asignar la ventana y chequeo de `buf.format`/stride en present antes de escribir (evita buffer overflow si SurfaceFlinger entrega otro formato); (b) minimo **Android 11 (API 30)**: clang target android30, manifest minSdk 30, d8 --min-api 30 (los simbolos quedan garantizados en el baseline del usuario); (c) `loadLibrary` protegido con try/catch + Toast si falla; (d) logs a logcat con tag `TresCaidas` (arranque del hilo, rc de pthread_create, apertura de AAudio) para diagnosticar si volviera a cerrar.
- Nuevo APK: `TresCaidas-Android-BUILD97.apk` (5,4 MB, md5 `d8195fd9d1c1b7b98e0887fad4929f19`), sdkVersion 30, target 34, firma debug, `apksigner verify` OK. Pendiente: retest en el telefono; si sigue cerrando, pedir logcat (adb logcat AndroidRuntime:T TresCaidas:T *:S).

## Informe de bugs corregido — DC BUILD 96 / PC BUILD 97 / Android BUILD 98
Los 12 items del informe del usuario + menores, arreglados en la base comun (las tres plataformas se benefician):
1. **Acentos rotos** (¡VAMOS!/¡TROMPO!/¡VAS AL REVES!, "Cuña filosa", "CEMPASÚCHIL", "PANTEÓN REAL" salian como "Â¡VAMOS!" etc.): el atlas de fuente indexa Latin-1 byte a byte y los literales iban en UTF-8. Todos los textos de usuario ahora usan escapes octales Latin-1. Verificado: ya no quedan literales no-ASCII fuera de comentarios.
2. **Particulas FX_PUFF con colores basura**: fx_palette() devolvia un literal compuesto local que moria al salir. Ahora devuelve PUFF estatico como las demas paletas.
3. **Fanfarria = acorde**: la tabla tm[] nunca se aplicaba. AuV gano campo `delay` + qt_at(); las 8 notas suenan en su tiempo (melodia).
4. **Mando desconectado en plena lucha**: in_ix/in_iz persistian y cero solo en la rama conectado. Ahora en M_GAME, si el ctrl del jugador no esta conectado, se soltan inputs (direccion, botones) y el kart_in, y se sigue.
5. **Pausa no congelaba peligros**: skel/lava/azotea_update corrian en pausa. Ahora van bajo `if (!paused)`.
6. **En carreras A/B sonaban a salto/dash**: los edges de pelea disparaban A_JUMP/A_DASH tras el bloque de kart. SFX suprimido en GM_CARRERAS (la accion sigue para el input).
7. **Tiempos dependientes del framerate**: kart_draw_track avanzaba agua/nubes/cajas/jalapeños 1/60 por frame dibujado y kart_update recortaba dt a 50 ms. Ahora kart_draw_track recibe dt real y kart_update corre en subpasos de <=50 ms (max 4).
8. **Aviso "VUELTA" desfasado**: el central usaba K->lap (completadas) — "VUELTA 0/3". Ahora lap+1 con tope, igual que el HUD superior.
9. **MODESEL atado al titular**: si se desconectaba en esa pantalla ya no habia mando usable. Si starter_ctrl no esta conectado, el primer mando conectado toma el menu.
10. **Sombra sin header PVR**: r_draw_shadow no emitia cabecera por tira (dependia de la unica TR de main.c; posible parpadeo en DC). Emite su hdr_tr como todo lo demas.
11. **Harness**: el stub YA tenia uv_flip/PVR_UVFLIP_UV (el item del informe estaba desactualizado; compila). test_host cubre ahora 8 luchadores / 11 skins (antes 6/9) y hay test/run_host.sh que ademas chequea sintaxis de main.c en PC. 13/13 + main.c OK.
- Menores: BA[8] (Coyote y Mariachi con tono propio); A_SLAM al aterrizar la plancha + A_TILE si rompe baldosa (hook sim_slam_hook + tiles_at) + A_FALL al consumarse la eliminacion por caida; fx_splat acotado (max 56, pool 220); gtr_reg/ch_reg no registran parte anterior al tope de 160; malloc/realloc verificados en mesh.c (sin memoria = se saltea la primitiva) y scratch_ensure devuelve 0 (el llamador se saltea); grietas visibles desde el primer golpe (tiles.c ya no tiene el `if (0 && ...)`); <stdlib.h> duplicado en render.c eliminado.
- Builds: DC BUILD 96 (1st_read.bin 2759524 B, tres-caidas-f9-BUILD96.cdi.gz 4122190 B md5 7c3ffe41fbfba415735693e3ac27bf7f), PC BUILD 97 (TresCaidas-PC-BUILD97.exe 3564544 B md5 48bfe84fa5d244355f77c3f56905c736), Android BUILD 98 (TresCaidas-Android-BUILD98.apk 5579788 B md5 286fc0c8b003c18aacc9134fd6d4f4fe, versionCode 98, minSdk 30). Validado: test_host 13/13, harness Linux -DTC_ANDROID (titulo->lobby->vestidor->modosel->carrera, BUILD 98 visible), apksigner OK.

## BUILD 98 PC / 99 Android / 97 DC — logo HTML, 60 fps, F11, ESC, agua shader, skybox, sombras, graficos y panoramico
- **Logo del titulo estilo HTML** (las 3 plataformas): nueva `logo_text()` en main.c — sombra dura negra desplazada + contorno blanco en 8 direcciones + color plano (celeste TRES / rosa CA\315DAS con acento), en titulo (escala 4) y lobby (escala 2). Con la fuente pixel del juego no hay curvas de burbuja, pero el look blanco/contorno/sombra es el mismo cartel.
- **60 fps limitados**: PC no tenia limite (75+ segun monitor). `tc_platform_present` (pc_platform.c) ahora espera hasta la deadline de 16,7 ms bombeando mensajes. El timer paso de GetTickCount64 (cuantizado a 15,6 ms) a QueryPerformanceCounter. Android ya limitaba (pacing nanosleep 16,67 ms, verificado, sin cambios). DC intacto.
- **PC F11 = pantalla completa** (tambien Alt+Enter), sin repeticion por keydown repetido; restaura ventana al salir. Ventana ahora redimensionable (WS_THICKFRAME) y el present estira el DIB con letterbox conservando aspecto a cualquier tamano de cliente; el mouse se mapea cliente->fb->logico.
- **PC ESC** (tecla o BACK del gamepad -> bit CONT_C): en menus/titulo/lobby/vestidor abre confirmacion "SALIR DEL JUEGO?" (Si=A/click, No=B/click/ESC); en partida actua como START (pausa). Sale con tc_request_quit (ExitProcess tras apagar el audio). La X de la ventana sigue cerrando directo.
- **Agua con shader ligero (SOLO PC)**: r_draw_water_rect con r_water_fancy subdivide cada celda en 2x2, desplaza Y con olas senoidales, destellos de sol por vertice (potencia 5 de dos senos) y bruma de distancia; la textura animada de siempre va debajo. DC/Android: camino clasico intacto.
- **Skybox de Acapulco (SOLO PC)**: foto subida convertida a RGB565 512x256 en src/skybox_data.c (vacio en Android/DC por guarda) + cilindro texturizado (R=205, 3 vueltas de foto, tapa al cenit) dibujado en r_draw_sky cuando sky_mode==9. Sin z-write, detras de todo.
- **Sombras dinamicas (SOLO PC)**: r_sun_x/z + r_dyn_shadow en render.c; r_draw_shadow desplaza la mancha segun el sol y el alto, con culling por distancia a la camara (180 m); nuevo r_draw_blob para cajas volando (kart.c) e items que caen/flotan (main.c); la sombra del kart se desplaza con la altura. En Acapulco el sol va de mediodia (r_set_sun chico en begin_match para GM_CARRERAS), en lucha inclinado normal.
- **Apartado GRAFICOS en AJUSTES (SOLO PC)**: pagina set_page=1 con AGUA (shader/clasica), SOMBRAS (si/no), CIELO (skybox/clasico), PANTALLA (panoramica 16:9 / 4:3 clasica) y RESOLUCION (960x540..1920x1080 en 16:9; 640x480..1280x960 en 4:3). Entrada por tarjeta GRAFICOS (5 tarjetas angostas en PC; DC/Android siguen con 4). Mouse con pend 12 y clicks por zonas.
- **Panoramico real (SOLO PC)**: el fb pasa a 960x540 con aspecto de camara 16:9 (r_set_view en render.c: proyeccion, emit_vert, cielo, sombras) y la UI se dibuja en espacio logico 640x480 transformada al centro (r_ui_scale/ox en font.c y ui.c). r_project devuelve espacio logico (tags HUD consistentes); r_project_ex queda en pixeles de vista. pc_raster.c: W/H son variables fb_w/fb_h (max 1920x1080, defaults 640x480 en Android/DC). El modo 4:3 vuelve a 640x480 identico al clasico (800x600 etc. por estirado de ventana).
- **Bug cazado por el harness**: ui_push_strip + ui_push aplicaban el transform dos veces (minimapa corrido); corregido dejando el transform solo en ui_push.
- **Validacion**: nuevo test/harness_pc.c (persistente) con flujo completo PC: titulo->lobby->ajustes->graficos (toggle 16:9<->4:3 verificado en dumps 960x540/640x480)->ESC dialogo->reclamo->modesel->Acapulco (skybox+agua visibles en dump)->ESC pausa/reanudar->salir al menu->ESC->salida confirmada. test_host 13/13. Builds: PC BUILD 98 exe 3960320 B md5 2bb33fab0745f89b18ae7873694b7138; Android BUILD 99 apk 5583884 B md5 753fd2f8bd2ccc4136fea85a4a1926d5 (versionCode 99, minSdk 30, firmado v3); DC BUILD 97 cdi.gz 4122819 B md5 ad89cadb2f222ebf2b5092f18e733444.
- Pendiente de prueba del usuario: el feel de F11/pantalla completa en su monitor, el pacing de 60 fps con su GPU/CPU, y el aspecto del agua/skybox en movimiento (el harness es estatico por frames).

## PC BUILD 99 — correcciones tras la prueba del usuario (solo PC)
- **Interfaces adaptadas al panoramico**: en PC el espacio logico arranca en el borde izquierdo (`r_ui_ox=0` en r_set_view, solo TC_PC sin Android) y `ui_w()`/`ui_extra()`/`ui_cx()` en main.c dan el ancho logico real (640 en 4:3, 854 en 16:9). Barra superior a todo el ancho con iconos a la derecha; ficha de esquina, BUILD, tarjetas del lobby estiradas y JUGAR pegados al borde; HUD de carrera (minimapa, km/h, reloj, BUILD) a la derecha; pausa con velo a todo ancho y botones centrados; vestidor con `ui_set_offset_x()` (nuevo en ui.c/font.c) empujando su panel al borde derecho; modo de juego y ajustes centrados con offset/2; podio y dialogo de salida centrados; textos centrados usan ui_cx(). DC/Android sin cambios (offset 0, ox clasico).
- **Movimiento a la derecha en menus**: el umbral del stick analogico para DPAD en menus bajo de 40 a 14 (con la zona muerta aplicada el stick apenas pasaba del 40 y parecia muerto, sobre todo a la derecha); las tarjetas del lobby ahora se pican por tercios (izq/der cambian luchador, centro edita) en vez de franjas de 24px.
- **Mouse visible en pantalla completa**: pc_platform ya no oculta el cursor al entrar en fullscreen (ShowCursor(TRUE) en tc_toggle_fullscreen). Ademas WM_LBUTTONDOWN actualiza tc_mx/tc_my (antes solo WM_MOUSEMOVE: el primer click sin movimiento previo podia caer en otra posicion).
- **Enter = JUGAR y clicks en todo**: Enter emite CONT_A|CONT_Z en PC; en el lobby, si ya hay slot reclamado, CONT_Z arranca la partida como START (sin abrir el vestidor). Clicks nuevos: opciones del menu de pausa (pausa en partida, con pend 10), y rects espejo de la nueva geometria en todas las pantallas (lobby, vestidor con px, modo/ajustes centrados con mxe, podio, dialogo de salida).
- **FPS**: el fb panoramico por defecto baja de 960x540 a 854x480 y la resolucion por defecto de 1280x720 a 854x480 (el raster es lo que cuesta). Gobernador en main.c: si el costo medio del fotograma supera ~26 ms sostenido, baja solo las sombras dinamicas y luego el agua fancy (sin tocar AJUSTES; vuelven cuando sobra aire).
- **Validacion**: test_host 13/13; harness_pc actualizado a la geometria panoramica — flujo completo OK (titulo->lobby->ajustes/graficos 4:3<->16:9->vestidor->modo->carrera->pausa->salida confirmada) con dumps verificados (lobby/vestidor/carrera/pausa adaptados). Sintaxis DC (kos-cc) y Android (clang30) OK. Build: PC BUILD 99 exe 3891712 B md5 165b1eeb24c1291f7d6902d34496e86e. Android/DC no re-compiladas esta tanda (sin cambios funcionales ahi: BUILD 99 / BUILD 97 vigentes).

## PC BUILD 100 — segunda ronda de correcciones (solo PC)
- **Titulo centrado**: el logo grande de la pantalla de titulo tenia posiciones absolutas de 640 (224/172) y en panoramico quedaba a la izquierda; ahora se desplaza con ui_cx() (centro real). El logo chico del lobby sigue a la izquierda por diseno.
- **Shader de lava (solo PC)**: r_draw_lava con camino fancy espejo del agua (misma opcion GRAFICOS > AGUA): plano subdividido 2x2, burbujeo por vertice (olas +-0.09 de Y) y destellos amarillo-blanco. DC/Android: tint clasico intacto.
- **Minimizado/sin foco = controles apagados** (solo PC): poll_pad devuelve todo en cero si la ventana esta minimizada o no es la ventana en primer plano (y limpia clicks pendientes del mouse).
- **Error "D siempre presionada"**: blindajes en la entrada PC — zona muerta del stick XInput 8000->11000 y clamp a [-127,127] antes del cast a int8 (el cast desbordaba y podia dar positivo con el stick a fondo a la izquierda); umbral de menu del stick 14->22. En main.c: timeout de seguridad de 5 s para los pend del mouse (un pend atascado podia emitir bits direccionales eternos) y lectura de debug en la linea FPS (`joy:N b:XXX` = eje y botones crudos del P1) para diagnosticar cualquier eje/tecla fantasma. Si el sintoma sigue, probar sin gamepad conectado y leer joy/b en la esquina.
- **Validacion**: test_host 13/13, harness_pc completo OK (logo centrado verificado en dump de titulo, joy:0 b:000 en el HUD), sintaxis Android OK. Build: PC BUILD 100 exe 3907584 B md5 7c5afd6bc283c7bd64b66b35f8b12b8d. Android/DC sin re-compilar (BUILD 99 / 97 vigentes).
