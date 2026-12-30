"""Audit the QEMU package listing, staging trees, base resources and final PKG."""
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root))
from publish import CONTENT, RESOURCES, classify, metadata, publish

build = root / "build"
listing = Path(sys.argv[1]).read_text(encoding="utf8", errors="replace")
base = "ed0d4a7"
for name in sorted(RESOURCES):
    original = subprocess.check_output(
        ["git", "show", f"{base}:tres-caidas-ps3/assets/{name}"], cwd=root)
    assert original == (build / "pkg/USRDIR" / name).read_bytes(), name
print("Base 01.02:", len(RESOURCES), "unchanged resources")
# The PPU reads the two ARGB textures and fourteen big-endian meshes in order.
season = (root / "assets/season.bin").read_bytes()
pos = 2 * 256 * 256 * 4
for n in (534, 930, 72, 1258, 262, 424, 108, 808, 1334, 172, 100, 3224, 552, 728):
    assert struct.unpack_from(">I", season, pos)[0] == n <= 24 * 140
    pos += 4 + n * 40
assert pos == len(season)
jobs = []
for kind, folder, suffix in [("FULL", "pkg", ""), ("PATCH", "patch", "-patch")]:
    stage = build / folder
    filename = f"tres-caidas-ps3-01.04{suffix}.pkg"
    path = build / filename
    assert classify(stage) == kind
    if kind == "PATCH":
        for name in ("PARAM.SFO", "ICON0.PNG", "USRDIR/EBOOT.BIN"):
            assert (stage / name).read_bytes() == (build / "pkg" / name).read_bytes()
    fields = metadata((stage / "PARAM.SFO").read_bytes())
    assert fields["APP_VER"] == fields["VERSION"] == "01.04"
    assert fields["CATEGORY"] == "HG" and fields["BOOTABLE"] == 1
    entries = {p.relative_to(stage).as_posix(): p.stat().st_size if p.is_file() else 0
               for p in stage.rglob("*")}
    marker = f'Listing: "build/{filename}"'
    assert listing.count(marker) == 1
    section = listing.split(marker)[1].split("Listing:")[0]
    actual = {name: int(size) for size, name in re.findall(
        r"(?m)^\s*(?:directory|NPDRM SELF|raw data):\+\s*(\d+): ([^\r\n]+)", section)}
    assert actual == entries, (actual, entries)
    data = path.read_bytes()
    count, size, offset, length = struct.unpack_from(">IQQQ", data, 20)
    assert data[:8] == b"\x7fPKG\x80\0\0\1" and data[48:84] == CONTENT
    assert count == len(entries) and size == len(data) and offset + length <= size - 32
    assert hashlib.sha1(data[:-32]).digest() == data[-32:-12]
    print(kind, fields["TITLE_ID"], fields["APP_VER"], count, size, hashlib.sha256(data).hexdigest())
    jobs.append((path, stage))
if "--publish" in sys.argv:
    for path, stage in jobs:
        dest = publish(path, stage)
        assert dest.read_bytes() == path.read_bytes()
