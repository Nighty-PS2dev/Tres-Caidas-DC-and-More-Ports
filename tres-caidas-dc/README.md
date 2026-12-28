# Tres Caídas — Dreamcast Port

Port del party game **Tres Caídas** (lucha libre para 3 jugadores, de Landy) a Sega Dreamcast,
usando KallistiOS + PVR. Juego original web: un solo HTML con Three.js.

> Créditos del juego original: **Landy** (repo fuente: Nighty-PS2dev/Tres-Caidas-Dreamcast-Port).

## Estado: FASE 3 en curso (BUILD 11: modelos reales con strips de TA) — FASE 2 ✅ gameplay

Ver `docs/PORT_NOTES.md` para el mapa completo del código original y el plan por fases.

## Requisitos para compilar

- KallistiOS 2.2.x con toolchain SH-4 (`dc-chain`), o el toolchain precompilado de
  [drpaneas/dreamcast-toolchain-builds](https://github.com/drpaneas/dreamcast-toolchain-builds).
- `mkdcdisc` (opcional, para generar el .cdi): https://gitlab.com/simulant/mkdcdisc

### Compilar

```sh
source /ruta/a/kos/environ.sh
make            # produce tres-caidas.elf y 1st_read.bin
```

### Empaquetar disco (requiere mkdcdisc)

```sh
make disc MKDCDISC=/ruta/a/mkdcdisc   # produce tres-caidas.cdi.gz
gunzip tres-caidas.cdi.gz       # -> tres-caidas.cdi (~740 MB, pista rellena)
```

### Probar

- **Flycast / Redream**: abrir `tres-caidas.cdi` (descomprimido).
- **Consola real**: GDEMU/MODE con el .cdi, o CD-R si tu Dreamcast es MIL-CD.

### Setup automático del entorno (Linux x86_64)

`scripts/setup_env.sh` baja el toolchain precompilado (GCC 15.1 + KOS 2.2.1) a
`~/.cache/dctc/`, compila `libisofs` + `mkdcdisc` y deja todo listo para compilar el juego.
Úsalo igual en tu máquina local o dentro del sandbox.

## Estructura

```
src/            código C del port (main.c = demo Fase 0)
docs/           PORT_NOTES.md — mapa del original + plan de port
reference/      bundle web des-minificado (referencia de la lógica)
```

## Controles del demo (Fase 0)

| Botón | Acción |
|---|---|
| Start | salir al BIOS |
| A | ciclar paleta |
| D-pad izq/der | velocidad de rotación |
