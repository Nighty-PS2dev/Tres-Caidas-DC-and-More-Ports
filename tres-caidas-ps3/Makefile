PSL1GHT ?= /usr/local/ps3dev
PS3DEV  ?= /usr/local/ps3dev

PORTNAME := tres-caidas-ps3
TITLE    := Tres Caidas PS3
APPID    := TC3PS3001

CFLAGS := -std=gnu99 -O2 -Wall
CFLAGS += -Isrc -I$(PSL1GHT)/ppu/include -I$(PS3DEV)/ppu/include -I$(PS3DEV)/portlibs/ppu/include -I$(PS3DEV)/portlibs/ppu/include/freetype2
CFLAGS += -D__PS3__

SRCS := src/main.c src/math3d.c src/mesh.c src/rig.c src/render.c src/fighter.c src/arena.c src/tiles.c src/sim.c src/audio.c src/fx.c src/ui.c src/font.c src/font_data.c src/music_data.c
OBJS := $(SRCS:.c=.o)

LDFLAGS := -L$(PSL1GHT)/ppu/lib -L$(PS3DEV)/ppu/lib -L$(PS3DEV)/portlibs/ppu/lib
LIBS := -lrsx -lgcm_sys -lio -lsysutil -laudio -llv2 -lfreetype -lz -lm

all: $(PORTNAME).self

%.o: %.c
	$(PS3DEV)/ppu/bin/ppu-gcc $(CFLAGS) -c $< -o $@

$(PORTNAME).elf: $(OBJS)
	$(PS3DEV)/ppu/bin/ppu-gcc $(OBJS) -o $@ $(LDFLAGS) $(LIBS)

$(PORTNAME).self: $(PORTNAME).elf
	$(PS3DEV)/bin/make_self $(PORTNAME).elf $(PORTNAME).self

clean:
	rm -f $(OBJS) *.elf *.self