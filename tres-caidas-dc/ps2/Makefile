# Tres Caídas — port PS2 (mismo código del juego que el port Dreamcast).
#
# Compila ../src/*.c TAL CUAL (sin tocar) contra los shims de KOS/PVR de
# ps2/include + el backend GS/libpad/audsrv de ps2/src. Ver README.md.
#
# Toolchain: ps2dev precompilado (https://github.com/ps2dev/ps2dev/releases).
# En este workspace vive en ~/.cache/ps2dev; si tienes PS2DEV/PS2SDK de un
# install sistema, exporta esas variables y el Makefile las respeta.

HOME_DIR := $(HOME)
PS2DEV  ?= $(HOME_DIR)/.cache/ps2dev
PS2SDK  ?= $(PS2DEV)/ps2sdk
GSKIT   ?= $(PS2DEV)/gsKit

EE_CC    = $(PS2DEV)/ee/bin/mips64r5900el-ps2-elf-gcc
EE_STRIP = $(PS2DEV)/ee/bin/mips64r5900el-ps2-elf-strip
BIN2C    = $(PS2SDK)/bin/bin2c
export PATH := $(PS2DEV)/ee/bin:$(PS2SDK)/bin:$(PATH)

EE_BIN  = tres-caidas-ps2.elf
BUILD   = build

# mismo codigo del juego que en Dreamcast (Makefile de la raiz)
GAME_SRCS = main math3d mesh rig render fighter arena font tiles sim \
            audio fx ui music_data water_data kart
# plataforma PS2 (equivalentes a PVR/maple/video/timer/stream/biosfont)
PLAT_SRCS = ps2_pvr ps2_platform ps2_glyphs

OBJS = $(addprefix $(BUILD)/,$(GAME_SRCS:=.o) $(PLAT_SRCS:=.o) audsrv_irx.o)

# -D__DREAMCAST__ activa en audio.c la misma ruta de mezcla que en DC,
# pero servida por nuestro snd_stream (audsrv) en vez de por AICA.
# -I.. deja encontrar assets/music.adpcm para el .incbin de music_data.c.
EE_CFLAGS = -D_EE -G0 -O2 -Wall \
            -Iinclude -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include \
            -I../src -I.. \
            -D__DREAMCAST__ -DTC_PS2 -Wa,-I..
EE_LDFLAGS = -L$(PS2SDK)/ee/lib -Wl,-zmax-page-size=128 \
             -Wl,--defsym,music_adpcm=_music_adpcm -Wl,--defsym,music_adpcm_end=_music_adpcm_end
EE_LIBS    = -ldraw -lgraph -lpacket -ldma -lpad -laudsrv -lc -lm
LINKFILE   = $(PS2SDK)/ee/startup/linkfile

all: $(EE_BIN)

$(EE_BIN): $(OBJS)
	$(EE_CC) -T$(LINKFILE) -O2 -o $@ $(OBJS) $(EE_LDFLAGS) $(EE_LIBS)
	$(EE_STRIP) --strip-all $@

$(BUILD)/%.o: ../src/%.c
	@mkdir -p $(BUILD)
	$(EE_CC) $(EE_CFLAGS) -c $< -o $@

$(BUILD)/%.o: src/%.c
	@mkdir -p $(BUILD)
	$(EE_CC) $(EE_CFLAGS) -c $< -o $@

$(BUILD)/audsrv_irx.c: $(PS2SDK)/iop/irx/audsrv.irx
	@mkdir -p $(BUILD)
	$(BIN2C) $< $@ audsrv_irx

$(BUILD)/audsrv_irx.o: $(BUILD)/audsrv_irx.c
	$(EE_CC) $(EE_CFLAGS) -c $< -o $@

# ISO de PS2 (SYSTEM.CNF + ELF) con pycdlib: pip install pycdlib
iso: $(EE_BIN)
	python3 make_iso.py

clean:
	rm -rf $(BUILD) $(EE_BIN) tres-caidas-ps2.iso

run: $(EE_BIN)   ## por ps2client (red): ps2client execee host:tres-caidas-ps2.elf
	ps2client execee host:$(EE_BIN)

.PHONY: all clean iso run
