#!/bin/bash
# Tests en host: suite del juego (stub PVR) + chequeo de compilacion de
# main.c con el shim de PC (cubre lo que el stub de test/ no alcanza).
set -e
cd "$(dirname "$0")/.."
gcc -Isrc -Itest/stub -O1 -o /tmp/test_host test/test_host.c test/stub/pvr_hook.c \
  src/math3d.c src/mesh.c src/rig.c src/render.c src/fighter.c src/arena.c \
  src/font.c src/tiles.c src/sim.c src/audio.c src/fx.c src/ui.c \
  src/water_data.c src/kart.c -lm
timeout 300 /tmp/test_host
gcc -fsyntax-only -Isrc -Ipc/shim -Ipc -DTC_PC src/main.c
echo "host OK: test_host + main.c (sintaxis PC)"
