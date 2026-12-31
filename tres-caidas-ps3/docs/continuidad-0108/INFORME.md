# Continuidad 01.08 — Tres Caídas PS3

Rama de trabajo: `arena-ai/ps3-01.08`
Base: `618a8f81324e1e0e5e52e6945b05e185f70f1e8d` (`main` remoto)
Commits incrementales:

- `969d92c` — vistas nativas de Pase/Misiones, Vestidor modular, corrección de escala del retrato, leyenda del Pase con cuadros de color, desplazamiento de Misiones.
- `3ad7388` — comparaciones web/host a 640×480 en `validation/0108-compare-640/`.
- Commit de documentación de este informe (ver `git log`).

## 1. Estado real

La 01.08 **no está completa**. Lo que sigue está verificado solo en el arnés host (`tests/*.py`, `tests/account.cpp`). No hay compilación PS3, ni RPCS3, ni QEMU en este entorno.

### Implementado

- **Vestidor modular** (`src/vestidor_view.inc`): categorías, estante, placas y retratos, integrados en `src/account.cpp`.
- **Escala del retrato del Vestidor** (`src/main.cpp`): `N_ROOT.scl` se fija en cada cuadro (`.84` en estante, `1.0` en categorías) y se llama `rig_update`.
- **Pase/Misiones nativos** (`src/pass_views.inc`, `src/pass_views_body.inc`): paneles, tarjetas, botones, modal Oro.
- **Leyenda de la pista del Pase**: cuadros de color con `ui_quad` y texto en lugar de `●` (que el arnés mostraba como `???`).
- **Desplazamiento de Misiones**: la tarjeta seleccionada queda entera sobre el pie (`y` entre 241 y 466); no se dibujan tarjetas parcialmente tapadas.
- **Auditoría de `prizeArt`** (24 entradas): verificada contra `battle-pass.json` y `art-manifest.json`. 13 entradas de arte de personaje/festejo coinciden con su índice de manifest (`sf:`, `st:`, `mt:`); 11 entradas de fichas, títulos y marcos apuntan a `prize*.png` en el orden alfabético del atlas (113–123). No hay que regenerar el atlas.

### Pruebas superadas (host)

- `python3 tests/fixtures.py`: código 0.
- `python3 tests/session.py`: código 0. Mensaje final `OK settings, shop (12), quests, editor, draw, round, 35 map/mode starts, 66 portraits, 700 roulette frames, local pads and takeover`.
- `g++ -std=gnu++11 -Isrc tests/account.cpp src/account.cpp src/profile.cpp -o build/account_test.exe && ./build/account_test.exe`: código 0.
- `python3 tests/assets.py && python3 tests/shop_assets_test.py`: código 0 (atlas de tienda 47 sprites, 7.508.556 bytes).
- `g++ -fsyntax-only` sobre `account.cpp`, `pass_views_body.inc` (vía include): sin errores.
- **No probado**: `main.cpp` compilado para PS3 (no hay `ppu-g++` local).

### Pendientes exactos

**Misiones** (`pass_views_body.inc`, `passQuests`, `questCard`):
- Las tarjetas del host difieren visualmente de la referencia en proporción y altura. El alto de la tarjeta de referencia no está medido en este informe; medirlo sobre `/tmp/ref-0108-640/quests-dom.json` o recapturar antes de ajustar.
- Faltan los acentos de color de las cabeceras "RETOS DEL DÍA" y "DESAFÍOS DE PANTEÓN" (la referencia tiene barra amarilla/azul a la izquierda).
- Tamaño de texto de títulos de tarjeta menor que la referencia.
- Comparación: `validation/0108-compare-640/misiones-web-vs-host.png`.

**Pase** (`pass_views.inc`, `pass_views_body.inc`):
- Panel principal (`passHero`): revisar proporciones del spot y del bloque de información frente a `bp-hero` de referencia (ref: `0,94,640,211.8` con columnas `210px 390px`).
- Recompensas (`passTrackCard`): la cinta de 12 niveles y los nodos no están comparados píxel a píxel.
- Carril Oro: estado bloqueado/activo y el botón "Pase Oro · 500" deben compararse con `shot-gold`.
- Comparación: `validation/0108-compare-640/pase-recompensas-web-vs-host.png`.

**Vestidor** (`vestidor_view.inc`, `main.cpp`, `shop-detail.argb`):
- **Escenario 3D procedural NO transcrito.** La referencia construye el escenario en `presentation.js` (función `Yv`, líneas ~163–258 del archivo desminificado): fondo `cam-muro`, mueble `cam-mueble`, podio `cam-escalon`, espejo, iluminación `uSol/uLuz`. El fondo nativo `assets/shop-detail.argb` ya incluye el podio como imagen estática.
- Cámara: referencia usa `oi.fit` (fov 30, inclinación `rq` por pantalla); el nativo usa `drawVestidor` con cámara fija. No está alineada.
- Tarjetas originales (`m3`, `_o` en `ui.js`): el nativo replica estructura pero no el encuadre de `art` ni los acentos de rareza.
- Comparación: `validation/0108-compare-640/vestidor-categorias-web-vs-host.png` y `vestidor-trajes-web-vs-host.png`.

**General**:
- Capturas nativas 640×480 de PS3/RPCS3: no existen. Las capturas host son 912×684.
- Build PS3 de `main.cpp` y de las vistas nuevas: pendiente para Codex (QEMU).

## 2. Inventario del original (sin modificar)

Fuente: `original/modulerized/src/systems/presentation.js` (SHA-256 en `referencia-presentation/SHA256SUMS`).
Versión desminificada (solo separación por `;` antes de declaraciones; no es un formateador completo): `referencia-presentation/presentation.pretty.js`.

| Función | Línea (pretty) | Responsabilidad |
|---|---|---|
| `mE(n)` | 70 | Grupo raíz del lobby. |
| `Wv(n,e,t)` | 107 | Escena del **lobby** (`$t`): cámara `fit`, cast de luchadores, rayos, partículas, `stage`. |
| `Yv(n)` | 163 | Escena del **Vestidor** (`oi`): `cam-muro`, `cam-mueble`, `cam-escalon` (podio), espejo, `fit`, `stage`. |
| `jv(n,e,t)` | 259 | Escena de **modo de juego** (`un`): ring de rondas, tira de mapas, `fit`, `letrero`, `centra`. |

Otras funciones relevantes en el original:

- `systems/runtime.js`:
  - `ur()` línea de `Jy(...)`: llama `oi.fit` para la vista `ropero` (`#doll`), para `e.fest` y `Jy(s,...)`.
  - `Jy(n,e,t,i)`: `oi.fit(t.getBoundingClientRect(), W, H, R3)`, `oi.tint(e)`, `ns[e]` con `mode:"win"|"menu"`.
  - `jy(n,e)`: actualiza cámara con `Ca/Gr` lerp, `calma` y temblor `ai`.
- `systems/renderer.js` `initializeRenderer`: crea `oi = presentation.Yv($n)`, `$t = Wv(...)`, `un = jv(...)`, `hr = scenarios.Iv`, `Zu = scenarios.Pv`, `is = scenarios.Nv`, `Ss = scenarios.Dv`, `En = characters.oy`, `ec = scenarios.Uv`, `e_ = scenarios.Fv`, `d0 = scenarios.Rv`, `jl = animation.Id`, `ze = particles.Bv`.
- `systems/ui.js`:
  - `_o()`: vista ropero (`m3` = categorías, `_o` con `#shelf`/`#grid`).
  - `t0()`: tienda.
  - `Wu()`: vista de compra/`#ver`.
  - `eg()`: abre `#ver`.
- `systems/presentation.js` `Wv`/`Yv`/`jv` usan `__dependencies.geometry.Gn` (materiales procedurales con `shade`), `geometry.Ve`, `geometry.weldGeo`, `geometry.Ot`, `animation.Id` (mallas de escena), `animation.Cd`, `animation.da`, `animation.oo`, `animation.Pr` (trig/clamp), `animation.El`, `animation.wl`.
- Shaders: `cam-muro` (suelo de cuadros, panel de lateral, halo `uLuz`), `cam-mueble` (color por vértice, espejo), `cam-escalon` (anillo con patrón de estrellas `pA/pB/pC`, detalle dorado `oro`).
- Iluminación: `uSol` (vec3 posición del sol en pantalla) y `uLuz` (color de luz). `Yv` define `i = {uSol, uLuz}` y los inyecta en shaders con `onBeforeCompile`.
- Renderizador: `vendor.pd` (WebGL), `shadowMap` `vendor.$a`, `toneMapping` `vendor.gs`.

## 3. Instrucciones para el siguiente agente

1. **No empezar por la limpieza ni por la auditoría de recompensas.** Están cerradas.
2. Trabajar sobre la rama `arena-ai/ps3-01.08` y no tocar `main`, Dreamcast ni `original/`.
3. Para el Vestidor:
   - Partir de `referencia-presentation/presentation.pretty.js` líneas 163–258 (`Yv`).
   - Los generadores se encuentran en `systems/geometry.js` (`weldGeo`, `Gn` y otros) y `systems/animation.js` (`Id`). Confirmar las definiciones exactas de `Ve` y `Ot` antes de transcribir; no están verificadas en este informe.
   - Los shaders (`cam-muro`, `cam-mueble`, `cam-escalon`) requieren Cg/RSX compilado. Sin toolchain, la transcripción queda como geometría simplificada o como constantes.
   - Constantes de cámara: `oi.fit` (fov 30, `rq`, `a.d`, `a.t`) y su aplicación en `runtime.js` `Jy` y `ur()`.
4. Para Pase/Misiones: comparar con `validation/0108-compare-640/` y corregir según la lista de pendientes arriba. No volver a generar atlas.
5. Verificación host mínima tras cambios:
   ```
   cd tres-caidas-ps3
   python3 tests/fixtures.py && python3 tests/session.py
   g++ -std=gnu++11 -Isrc tests/account.cpp src/account.cpp src/profile.cpp -o build/account_test.exe && ./build/account_test.exe
   python3 tests/assets.py && python3 tests/shop_assets_test.py
   ```
6. Capturas host: `build/shot-*.bgra` son 912×684 BGRA; convertir con Pillow `Image.frombytes('RGBA',(912,684),data,'raw','BGRA')`. Los `.argb` de assets se leen con `'ARGB'`.
7. No subir binarios compilados ni `build/`.

## 4. Referencias de la web

- `/tmp/ref-0108-640/` (no versionado): capturas web 640×480 de la referencia. Las copias usadas en las comparaciones están en `validation/0108-compare-640/` (lado web en la mitad izquierda de cada imagen).
- Medidas de referencia (640×480): barra `0,0,640,46`; `#pase` y `#ropero` `0,46,640,434`; Pase `.bp-hero` `0,94,640,211.8` con columnas `210px 390px`; `#bp-grid` desde `64,341.8` con 11 columnas de 94 px y final de 120 px, gap 8 px; Vestidor `#doll` `51.2,74.8,256×280.4`; `#cats` desde `x≈358.4`; `.cat` de 120 px; `.art` desde `x≈499.7`.
