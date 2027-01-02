"""Audit the QEMU package listing, staging trees, base resources and final PKG."""
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root))
from publish import CONTENT, RESOURCES, PATCH_RESOURCES, classify, metadata, publish

build = root / "build"
listing = Path(sys.argv[1]).read_text(encoding="utf8", errors="replace")
base = "48625cc"
unchanged=RESOURCES-PATCH_RESOURCES
# Apply the PATCH in memory over the tracked data of 48625cc. All launch
# metadata and the executable are supplied by the patch itself.
base_files = {f"USRDIR/{name}":subprocess.check_output(
    ["git","show",f"{base}:tres-caidas-ps3/assets/{name}"],cwd=root)
    for name in unchanged if name!="vest.bin"}
# vest.bin is generated, not tracked. Digest retained from the 01.20 FULL tree
# independently reproduced by overlay121.py against the shipped package.
vest=(root/"assets/vest.bin").read_bytes()
assert hashlib.sha256(vest).hexdigest()=="0ca2b6bfa3c1a820dcdb72dece3cd27fffcde2504b0608c148031d30e266d059"
base_files["USRDIR/vest.bin"]=vest
def contents(stage):
    return {p.relative_to(stage).as_posix():p.read_bytes() for p in stage.rglob("*") if p.is_file()}
assert (base_files | contents(build/"patch")) == contents(build/"pkg")
print("01.20 plus patch matches FULL, including all data and metadata")
# The PPU reads the two ARGB textures and fourteen big-endian meshes in order.
season = (root / "assets/season.bin").read_bytes()
pos = 2 * 256 * 256 * 4
for n in (534, 930, 72, 1258, 262, 424, 108, 808, 1334, 172, 100, 3224, 552, 728):
    assert struct.unpack_from(">I", season, pos)[0] == n <= 24 * 140
    pos += 4 + n * 40
assert pos == len(season)
assert (root/"assets/wide.argb").stat().st_size==1216*684*4
jobs = []
for kind, folder, suffix in [("FULL", "pkg", ""), ("PATCH", "patch", "-patch")]:
    stage = build / folder
    filename = f"tres-caidas-ps3-01.21{suffix}.pkg"
    path = build / filename
    assert classify(stage) == kind
    if kind == "PATCH":
        patch_files = ["PARAM.SFO", "ICON0.PNG", "USRDIR/EBOOT.BIN"] + [
            "USRDIR/"+name for name in sorted(PATCH_RESOURCES)]
        for name in patch_files:
            assert (stage / name).read_bytes() == (build / "pkg" / name).read_bytes()
    fields = metadata((stage / "PARAM.SFO").read_bytes())
    assert fields["APP_VER"] == fields["VERSION"] == "01.21"
    assert fields["CATEGORY"] == "HG" and fields["BOOTABLE"] == 1
    entries = {p.relative_to(stage).as_posix(): p.stat().st_size if p.is_file() else 0
               for p in stage.rglob("*")}
    marker = f'Listing: "build/{filename}"'
    assert listing.count(marker) == 1
    section = listing.split(marker)[1].split("Listing:")[0]
    actual = {name: int(size) for size, name in re.findall(
        r"(?m)^\s*(?:directory|NPDRM SELF|raw data):\+\s*(\d+): ([^\r\n]+)", section)}
    # PSL1GHT tools/sfo_pkg/pkg.c aligns only the executable after 0x30.
    boot = "USRDIR/EBOOT.BIN"
    original_size = entries[boot]
    entries[boot] = ((original_size - 0x30 + 63) & ~63) + 0x30
    assert actual == entries, (actual, entries)
    if "--sdk" in sys.argv:
        sdk = Path(sys.argv[sys.argv.index("--sdk")+1]).resolve()
        with TemporaryDirectory(dir=build) as tmp:
            check = Path(tmp) / "check.pkg"
            subprocess.run([sdk/"pkg.exe", "--contentid", CONTENT.decode(),
                            f"build/{folder}/", check], cwd=root, check=True, stdout=subprocess.DEVNULL)
            subprocess.run([sdk/"pkg.exe", "-x", check.name], cwd=tmp, check=True, stdout=subprocess.DEVNULL)
            extracted = Path(tmp) / CONTENT.decode()
            assert {f.relative_to(extracted).as_posix() for f in extracted.rglob("*")} == set(entries)
            for name in entries:
                if (stage/name).is_dir():
                    continue
                expected = (stage/name).read_bytes()
                if name == boot:
                    expected += bytes(entries[boot] - original_size)
                assert (extracted/name).read_bytes() == expected, name
            subprocess.run([sdk/"package_finalize.exe", check], check=True, stdout=subprocess.DEVNULL)
            assert check.read_bytes() == path.read_bytes(), "final package differs from verified rebuild"
            print(kind, "exact repack, extracted files match, EBOOT padding", entries[boot]-original_size)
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
