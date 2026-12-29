PS2SDK ?= C:/ps2dev/ps2sdk
GSKIT  ?= C:/ps2dev/gsKit

PORTNAME := tres-caidas-ps2
TITLE    := Tres Caidas PS2
APPID    := TC3PS2001

EE_BIN = $(PORTNAME).elf

EE_OBJS = src/main.o src/math3d.o src/mesh.o src/rig.o src/render.o \
          src/sim.o src/fighter.o src/arena.o src/tiles.o src/fx.o \
          src/ui.o src/font.o src/audio.o

EE_CFLAGS = -std=gnu99 -O2 -Wall -Isrc -I$(PS2SDK)/ee/include -I$(GSKIT)/include -D__PS2__ -D__PS2SDK__
EE_LDFLAGS = -L$(PS2SDK)/ee/lib -L$(GSKIT)/lib
EE_LIBS = -lgskit -ldmakit -lpad -lgraph -lgs -lm -lc

all: $(EE_BIN)

clean:
	rm -f $(EE_OBJS) $(EE_BIN)

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal