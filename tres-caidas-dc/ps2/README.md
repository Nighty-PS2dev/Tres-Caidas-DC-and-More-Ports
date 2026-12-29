# Tres Caídas — Port a PlayStation 2

Port **idéntico** del juego de Dreamcast (BUILD 79): mismo código del
juego en `../src/` **sin tocar** (única excepción: en `main.c` las
ayudas en pantalla nombran los botones del mando cuando se compila con
`TC_PS2`; en Dreamcast quedan las letras A/B/X/Y de siempre). Todo lo
específico de PS2 vive en esta carpeta:

| Pieza de Dreamcast (KOS) | Equivalente PS2 |
|---|---|
| PVR (`pvr_prim`, listas OP/TR, headers) | `src/ps2_pvr.c`: traduce el mismo stream (headers + primitivas strip) a paquetes GIF del GS con libdraw; doble buffer, TEST/ZBUF/ALPHA/TEX0 por estado |
| `vid_set_mode(DM_640x480)` | GS 640×480 entrelazado NTSC, framebuffers PSMCT16 + ZBUF32 |
| Maple (`CONT_*`, `joyx/joyy`) | `src/ps2_platform.c`: libpad DualShock 2, puertos 0–2, bits ya normalizados a la posición Dreamcast |
| `timer_ms_gettime64` | timer del EE (`GetTimerSystemTime`) |
| `snd_stream` (AICA) | audsrv (IOP) sobre SPU2: mismo mezclador PCM 22050 Hz mono de `audio.c`, IRX embebido en el ELF |
| BIOS font (`bfont_draw_ex`) | `src/ps2_glyphs.c`: glifos Latin-1 12×24 propios (generados por `tools/gen_glyphs.py`), atlas ARGB4444 → PSMT8+CLUT en el GS |
| Agua/lava texturada | frames RGB565 → PSMCT16; el espejado UV del PVR se pliega por vértice |

## Controles (DualShock 2)

Misma posición en diamante que el mando de Dreamcast:

- **CRUZ (✕)**: salto/plancha (DC A) · **CIRCULO (◯)**: dash/tope (DC B)
- **CUADRADO (□)**: golpe (DC X) · **TRIANGULO (△)**: ajustes (DC Y)
- **START**: pausa · D-pad y **stick izquierdo**: moverse (zona muerta
  y escalas idénticas a las del stick DC: >40, /126)

## Compilar

Necesitas el toolchain precompilado de ps2dev (GCC EE 15.2 + PS2SDK +
gsKit) — sin compilar GCC desde cero:

```sh
mkdir -p ~/.cache/ps2dev && cd ~/.cache/ps2dev
curl -fL -o ps2dev-latest.tar.gz \
  https://github.com/ps2dev/ps2dev/releases/download/latest/ps2dev-ubuntu-latest.tar.gz
tar -xzf ps2dev-latest.tar.gz --strip-components 1
cd <repo>/ps2
make          # tres-caidas-ps2.elf
make iso      # tres-caidas-ps2.iso (pip install pycdlib)
```

Si tienes `PS2DEV`/`PS2SDK` de un install de sistema, el `Makefile` las
respeta. `make run` lo lanza por red con `ps2client`.

## Presupuesto de VRAM (4 MB del GS)

- 2 framebuffers 640×480 PSMCT16: 1,23 MB
- ZBUF32 640×480: 1,23 MB
- Atlas de fuente PSMT8 256×512 + CLUT: ~0,13 MB
- Agua 20 frames PSMCT16: 0,64 MB · Lava 20 frames: 0,64 MB
- **Total ≈ 3,9 MB**

## Estado de validación

Compila limpio con `mips64r5900el-ps2-elf-gcc` 15.2 (solo los warnings
preexistentes del código Dreamcast), enlaza y genera ELF (MIPS R3000)
e ISO9660 con `SYSTEM.CNF`. El backend GS sigue el patrón de los
samples oficiales de libdraw (cube/teapot/texture/font de PS2SDK).

Pendiente de prueba en hardware/emulador (PCSX2 o PS2 real) en el
mismo ciclo que Flycast para Dreamcast: si algo se ve mal (p. ej. el
CLUT del atlas o el filtrado), el punto de ajuste es `ps2/src/ps2_pvr.c`
(el juego no se toca). La suite host de Dreamcast (13/13) y la
compilación KOS del código compartido siguen verdes con el port.

## Notas técnicas

- `-D__DREAMCAST__` al compilar para PS2: activa en `audio.c` la misma
  ruta de mezcla que en DC, servida por el `snd_stream` de audsrv.
- `--defsym music_adpcm=_music_adpcm`: `music_data.c` incrusta la
  música con etiquetas SH4 (prefijo `_`); MIPS no lo usa.
- El Frame packet se parte en segmentos DMA de ≤60000 qwords (límite
  QWC de 16 bits), un `send_chain` por segmento.
- La niebla sigue desactivada (BUILD 77) y la fase final
  (riendas/baldosas) sigue siendo solo de modo Rondas (BUILD 77),
  la CPU sigue evitando huecos (BUILD 78) y la generación segura de
  luchadores (BUILD 78) es el mismo código en ambas plataformas.
