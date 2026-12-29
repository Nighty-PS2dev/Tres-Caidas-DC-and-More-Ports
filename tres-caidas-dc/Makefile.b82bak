# Tres Caídas — Dreamcast port (KallistiOS)
# Fase 1: luchadores procedurales en el ring.

TARGET = tres-caidas.elf
OBJS = src/main.o src/math3d.o src/mesh.o src/rig.o src/render.o src/fighter.o src/arena.o src/font.o src/tiles.o src/sim.o src/audio.o src/fx.o src/ui.o src/music_data.o src/water_data.o src/kart.o

all: rm-elf $(TARGET) 1st_read.bin
include $(KOS_BASE)/Makefile.rules

clean: rm-elf
	-rm -f $(OBJS)

rm-elf:
	-rm -f $(TARGET) $(OBJS) 1st_read.bin

$(TARGET): $(OBJS)
	kos-cc -o $(TARGET) $(OBJS)

1st_read.bin: $(TARGET)
	$(KOS_OBJCOPY) -R .stack -O binary $(TARGET) 1st_read.bin

# Imagen de disco (.cdi) — requiere mkdcdisc (gitlab.com/simulant/mkdcdisc)
# El .cdi se rellena hasta capacidad de CD (~740 MB), se entrega comprimido.
disc: 1st_read.bin
	$(MKDCDISC) -b 1st_read.bin -o tres-caidas.cdi --allow-overwrite
	gzip -k -f tres-caidas.cdi
	rm tres-caidas.cdi
	@echo "tres-caidas.cdi.gz listo — descomprimir para usar en Flycast/Redream o grabar"

run: $(TARGET)
	$(KOS_LOADER) $(TARGET)

