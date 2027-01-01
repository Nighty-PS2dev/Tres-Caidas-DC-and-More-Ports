"""Prepare little-endian test fixtures from the unchanged PS3 resources."""
from pathlib import Path
import struct
from array import array
import sys

root = Path(__file__).resolve().parents[1]
out = root / "build" / "fixtures"
out.mkdir(exist_ok=True, parents=True)

def convert(data, offset, length, kind):
    a = array(kind, data[offset:offset+length])
    if sys.byteorder == "little":
        a.byteswap()
    data[offset:offset+length] = a.tobytes()
    return offset + length

for name in ["wide.argb","vest.bin","scenery.bin","atlas.bin", "shop.bin", "lobby.argb", "shop-lobby.argb", "shop-detail.argb", "patterns.argb", "stars.argb", "dress.bin", "roster.bin", "lod.bin"]:
    data = bytearray((root / "assets" / name).read_bytes())
    if name == "vest.bin":
        import zlib
        start = 25344*16+512*864*4
        offsets = struct.unpack_from(">529I", data, start)
        data[start:] = b"".join(zlib.decompress(data[a:b]) for a,b in zip(offsets,offsets[1:]))
    if name in ("roster.bin", "lod.bin"):
        pos = 0
        for model in range(6):
            if name == "roster.bin":
                n, count = struct.unpack_from(">II", data, pos)
                header = 312 + 36*n
            else:
                count, = struct.unpack_from(">I", data, pos)
                header = 4
            pos = convert(data, pos, header, "I")
            pos = (convert(data, pos, count*2, "H")+3)&~3
        assert pos == len(data)
    else:
        convert(data, 0, len(data), "I")
    (out / name).write_bytes(data)
