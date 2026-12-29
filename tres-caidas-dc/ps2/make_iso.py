#!/usr/bin/env python3
"""Genera tres-caidas-ps2.iso (ISO9660 con SYSTEM.CNF) desde el ELF.
Requiere pycdlib: pip install pycdlib"""
import os, sys

try:
    import pycdlib
except ImportError:
    sys.exit("Falta pycdlib: pip install pycdlib")

HERE = os.path.dirname(os.path.abspath(__file__))
ELF = os.path.join(HERE, "tres-caidas-ps2.elf")
OUT = os.path.join(HERE, "tres-caidas-ps2.iso")
BOOT = "TC3CAID.ELF;1"   # 7 caracteres: nivel 1 ISO9660 (max 8+3)

if not os.path.exists(ELF):
    sys.exit(f"No existe {ELF}; compila primero con make")

cnf = os.path.join(HERE, "build", "SYSTEM.CNF")
os.makedirs(os.path.dirname(cnf), exist_ok=True)
with open(cnf, "w") as f:
    f.write(f"BOOT2 = cdrom0:\\{BOOT}\n")
    f.write("VER = 1.00\n")
    f.write("VMODE = NTSC\n")

iso = pycdlib.PyCdlib()
iso.new(vol_ident="TC3CAIDAS")
iso.add_file(cnf, iso_path="/SYSTEM.CNF;1")
iso.add_file(ELF, iso_path=f"/{BOOT}")
iso.write(OUT)
iso.close()
print(f"OK {OUT} ({os.path.getsize(OUT)} bytes)")
