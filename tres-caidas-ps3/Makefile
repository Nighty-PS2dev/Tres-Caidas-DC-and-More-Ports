PSL1GHT ?= /usr/local/ps3dev
PS3DEV  ?= /usr/local/ps3dev

PORTNAME := tres-caidas-ps3
TITLE    := Tres Caidas PS3
APPID    := TC3PS3001

PPU_CXX := $(PS3DEV)/ppu/bin/ppu-g++
CXXFLAGS := -std=gnu++11 -O2 -Wall -MMD -MP -D__PS3__
CXXFLAGS += -Isrc -I$(PSL1GHT)/ppu/include -I$(PS3DEV)/ppu/include -I$(PS3DEV)/portlibs/ppu/include -I$(PS3DEV)/portlibs/ppu/include/freetype2
SRCS := $(wildcard src/*.cpp)
OBJS := $(patsubst src/%.cpp,build/%.o,$(SRCS))
TARGET := build/$(PORTNAME)

LDFLAGS := -L$(PSL1GHT)/ppu/lib -L$(PS3DEV)/ppu/lib -L$(PS3DEV)/portlibs/ppu/lib
LIBS := -lrsx -lgcm_sys -lio -lsysutil -laudio -llv2 -lfreetype -lz -lm

.PHONY: all clean test
all: $(TARGET).self

build:
	mkdir build

build/%.o: src/%.cpp Makefile | build
	$(PPU_CXX) $(CXXFLAGS) -c $< -o $@

build/font_data.o: assets/font.ttf
build/music_data.o: assets/music.adpcm

$(TARGET).elf: $(OBJS)
	$(PPU_CXX) $(OBJS) -o $@ $(LDFLAGS) $(LIBS)

$(TARGET).self: $(TARGET).elf
	$(PS3DEV)/bin/make_self $< $@

-include $(OBJS:.o=.d)

HOST_CXX ?= g++
test: | build
	$(HOST_CXX) -std=gnu++11 -Isrc tests/combat.cpp src/sim.cpp src/tiles.cpp src/mesh.cpp src/rig.cpp src/math3d.cpp src/render.cpp src/fx.cpp src/arena.cpp src/fighter.cpp -o build/combat_test.exe
	./build/combat_test.exe

clean:
	rm -f $(OBJS) $(OBJS:.o=.d) $(TARGET).elf $(TARGET).self build/combat_test.exe
