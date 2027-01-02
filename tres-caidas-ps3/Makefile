PSL1GHT ?= /usr/local/ps3dev
PS3DEV  ?= /usr/local/ps3dev

PORTNAME := tres-caidas-ps3
TITLE    := Tres Caidas PS3
APPID    := TCPS30001

PPU_CXX := $(PS3DEV)/ppu/bin/ppu-g++
CXXFLAGS := -std=gnu++11 -O3 -fno-exceptions -fno-rtti -fno-math-errno -Wall -MMD -MP -D__PS3__
CXXFLAGS += -Isrc -I$(PSL1GHT)/ppu/include -I$(PS3DEV)/ppu/include -I$(PS3DEV)/portlibs/ppu/include -I$(PS3DEV)/portlibs/ppu/include/freetype2
SRCS := $(wildcard src/*.cpp)
# Set COMPAT=1 for the PPU fallback.
COMPAT ?= 0
ifeq ($(COMPAT),1)
CXXFLAGS += -DRSX_COMPAT
SRCS := $(filter-out src/gpu.cpp,$(SRCS))
endif
OBJS := $(patsubst src/%.cpp,build/%.o,$(SRCS))
TARGET := build/$(PORTNAME)

LDFLAGS := -L$(PSL1GHT)/ppu/lib -L$(PS3DEV)/ppu/lib -L$(PS3DEV)/portlibs/ppu/lib
LIBS := -lrsx -lgcm_sys -lio -lsysutil -laudio -lfreetype -lz -lm

.PHONY: all clean test
all: $(TARGET).self

build:
	mkdir build

build/%.o: src/%.cpp Makefile | build
	$(PPU_CXX) $(CXXFLAGS) -c $< -o $@

build/gpu.o build/render.o: CXXFLAGS += -maltivec
RSX_CGC ?= rsx-cgc
assets/model.vpo: shaders/model.vp
	$(RSX_CGC) -nostdlib -profile rsx_vp -bin -o $@ $<
assets/world.vpo: shaders/model.vp
	$(RSX_CGC) -nostdlib -DWORLD_SPACE=1 -profile rsx_vp -bin -o $@ $<
assets/fabric.fpo: shaders/model.fp
	$(RSX_CGC) -DFABRIC=1 -profile rsx_fp -bin -o $@ $<
assets/fabric_game.fpo: shaders/model.fp
	$(RSX_CGC) -DFABRIC=1 -DCOMBAT=1 -profile rsx_fp -bin -o $@ $<
assets/combat.fpo: shaders/model.fp
	$(RSX_CGC) -DCOMBAT=1 -profile rsx_fp -bin -o $@ $<
assets/canvas.fpo: shaders/canvas.fp
	$(RSX_CGC) -profile rsx_fp -bin -o $@ $<
assets/model.fpo: shaders/model.fp
	$(RSX_CGC) -profile rsx_fp -bin -o $@ $<
assets/district.vpo: shaders/district.vp
	$(RSX_CGC) -nostdlib -profile rsx_vp -bin -o $@ $<
assets/dressing.vpo: shaders/dressing.vp
	$(RSX_CGC) -nostdlib -profile rsx_vp -bin -o $@ $<
assets/dressing.fpo: shaders/dressing.fp
	$(RSX_CGC) -profile rsx_fp -bin -o $@ $<
assets/rigid.vpo assets/stands.vpo: assets/%.vpo: shaders/%.vp
	$(RSX_CGC) -profile rsx_vp -bin -o $@ $<
assets/stands.fpo: shaders/stands.fp
	$(RSX_CGC) -profile rsx_fp -bin -o $@ $<
assets/flat.vpo assets/canvas.vpo: assets/%.vpo: shaders/%.vp
	$(RSX_CGC) -profile rsx_vp -bin -o $@ $<
assets/layer.fpo: shaders/layer.fp
	$(RSX_CGC) -profile rsx_fp -bin -o $@ $<
build/gpu.o: assets/flat.vpo assets/layer.fpo assets/canvas.vpo assets/fabric.fpo assets/fabric_game.fpo assets/combat.fpo assets/canvas.fpo assets/rigid.vpo assets/stands.vpo assets/stands.fpo assets/model.vpo assets/world.vpo assets/model.fpo assets/dressing.vpo assets/dressing.fpo $(wildcard assets/*po)
build/font_data.o: assets/font.ttf
build/props.o: assets/season.bin
build/music_data.o: assets/music.adpcm

SPU_BIN := $(PS3DEV)/spu/bin
build/%.elf: spu/%.cpp src/blend.h src/boot.h src/sight.h src/skin_dma.h | build
	$(SPU_BIN)/spu-g++ -std=gnu++0x -O3 -Isrc -I$(PS3DEV)/spu/include -fno-exceptions -fno-rtti -c $< -o build/$*.o
	$(SPU_BIN)/spu-gcc -fno-use-linker-plugin build/$*.o -L$(PS3DEV)/spu/lib -lsputhread -lm -o $@
	$(SPU_BIN)/spu-size $@
	$(PS3DEV)/ppu/bin/ppu-readelf -l $@

build/dispatch.o: build/scale.elf build/probe.elf
$(TARGET).elf: $(OBJS)
	$(PPU_CXX) $(OBJS) -o $@ $(LDFLAGS) $(LIBS)
	$(PS3DEV)/ppu/bin/ppu-strip -s $@
	$(PS3DEV)/bin/sprxlinker $@

$(TARGET).self: $(TARGET).elf
	$(PS3DEV)/bin/make_self $< $@

-include $(OBJS:.o=.d)

HOST_CXX ?= g++
HOST_SRCS := src/scenery.cpp src/crowd.cpp src/cemetery.cpp src/world.cpp  src/sim.cpp src/tiles.cpp src/mesh.cpp src/rig.cpp src/math3d.cpp src/render.cpp src/fx.cpp src/arena.cpp src/fighter.cpp
test: assets/vest.bin assets/model.vpo assets/model.fpo assets/world.vpo | build
	$(HOST_CXX) -O2 -std=gnu++11 -Isrc tests/spu113.cpp -o build/spu113.exe
	./build/spu113.exe
	$(HOST_CXX) -O2 -std=gnu++11 -Isrc tests/cell121.cpp -o build/cell121.exe
	./build/cell121.exe
	python tests/wardrobe109.py
	$(HOST_CXX) -O2 -std=gnu++11 -Isrc tests/presentation.cpp src/fighter.cpp src/math3d.cpp src/rig.cpp -o build/presentation.exe
	$(HOST_CXX) -std=gnu++11 -Isrc tests/combat.cpp $(HOST_SRCS) -o build/combat_test.exe
	./build/combat_test.exe
	$(HOST_CXX) -std=gnu++11 -Isrc tests/reference.cpp src/profile.cpp $(HOST_SRCS) -o build/reference.exe
	$(HOST_CXX) -std=gnu++11 -Isrc tests/input.cpp -o build/input_test.exe
	./build/input_test.exe
	$(HOST_CXX) -std=gnu++11 -Isrc tests/account.cpp src/account.cpp src/profile.cpp -o build/account_test.exe
	./build/account_test.exe
	node tests/equivalence.cjs $(if $(ORIGINAL),"$(ORIGINAL)")
	$(HOST_CXX) -std=gnu++11 -Isrc tests/rope.cpp $(HOST_SRCS) -o build/rope.exe
	$(HOST_CXX) -std=gnu++11 -Isrc tests/falls.cpp $(HOST_SRCS) -o build/falls.exe
ifdef ORIGINAL
	node tests/rope.cjs "$(ORIGINAL)"
	node tests/falls.cjs "$(ORIGINAL)"
	node tests/presentation.cjs "$(ORIGINAL)"
	node tests/interface.cjs "$(ORIGINAL)"
endif
	$(HOST_CXX) -O2 -std=gnu++11 -Isrc tests/detail.cpp src/fighter.cpp src/math3d.cpp src/rig.cpp -o build/detail.exe
	./build/detail.exe
	python tests/shop_assets_test.py
	python tests/assets.py
	python tests/fixtures.py
	$(HOST_CXX) -O2 -std=gnu++11 -Isrc -DTEST_SIMD tests/geometry.cpp src/compat.cpp $(HOST_SRCS) -o build/geometry_test.exe
	./build/geometry_test.exe
	$(HOST_CXX) -O2 -std=gnu++11 -Isrc -DTEST_SIMD tests/room110.cpp src/compat.cpp $(HOST_SRCS) -o build/room110.exe
	./build/room110.exe
	$(HOST_CXX) -O2 -std=gnu++11 -Isrc -DTEST_SIMD -DCHECK_WIDE -DSHADOW113 tests/view110.cpp src/compat.cpp src/account.cpp src/profile.cpp src/canvas.cpp src/shop.cpp src/ui.cpp $(HOST_SRCS) -o build/view110.exe
	./build/view110.exe

clean:
	rm -f $(OBJS) $(OBJS:.o=.d) $(TARGET).elf $(TARGET).self $(TARGET).pkg build/pkg/USRDIR/EBOOT.BIN build/combat_test.exe

CONTENTID := UP0001-$(APPID)_00-TRESCAIDASPS3001
.PHONY: pkg
build/pkg/USRDIR/EBOOT.BIN: $(TARGET).elf
	mkdir -p build/pkg/USRDIR
	$(PS3DEV)/bin/make_self_npdrm $< $@ $(CONTENTID)

assets/vest.bin: vest_pack.py $(wildcard assets/vest/*)
	python vest_pack.py

pkg: build/pkg/USRDIR/EBOOT.BIN assets/ICON0.PNG assets/vest.bin
	cp assets/*.argb assets/*.bin build/pkg/USRDIR/
	cp assets/ICON0.PNG build/pkg/
	sed 's/01[.]00/01.18/g' $(PS3DEV)/bin/sfo.xml > build/pkg.xml
	$(PS3DEV)/bin/sfo --title "$(TITLE)" --appid "$(APPID)" -f build/pkg.xml build/pkg/PARAM.SFO
	$(PS3DEV)/bin/pkg --contentid $(CONTENTID) build/pkg/ $(TARGET).pkg
	$(PS3DEV)/bin/package_finalize $(TARGET).pkg

