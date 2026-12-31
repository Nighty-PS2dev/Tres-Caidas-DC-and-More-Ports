"""Validate the PS3 package and its staging tree before publishing on Windows."""
import ctypes
import hashlib
from pathlib import Path
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parent
CONTENT = b"UP0001-TCPS30001_00-TRESCAIDASPS3001"
RESOURCES = {"scenery.bin", "atlas.bin", "lobby.argb", "roster.bin", "lod.bin", "stars.argb", "patterns.argb", "dress.bin", "shop.bin", "shop-lobby.argb", "shop-detail.argb"}
# The 01.05 base already contains the five unchanged resources.  The patch
# carries the changed legacy resources and all modular resources introduced
# by this reconstruction.
PATCH_RESOURCES = {"scenery.bin", "atlas.bin", "lobby.argb", "shop.bin", "shop-lobby.argb", "shop-detail.argb"}
PATCH_FILES = {"USRDIR/EBOOT.BIN", "PARAM.SFO", "ICON0.PNG"} | {"USRDIR/"+name for name in PATCH_RESOURCES}


def metadata(data):
    if data[:4] != b"\0PSF":
        raise ValueError("PARAM.SFO")
    keys, values, count = struct.unpack_from("<III", data, 8)
    fields = {}
    for i in range(count):
        key, fmt, size, capacity, offset = struct.unpack_from("<HHIII", data, 20+i*16)
        if size > capacity or values+offset+size > len(data):
            raise ValueError("SFO bounds")
        name = data[keys+key:values].split(b"\0", 1)[0].decode()
        value = data[values+offset:values+offset+size]
        fields[name] = int.from_bytes(value, "little") if fmt == 0x404 else value.rstrip(b"\0").decode()
    return fields


def classify(stage):
    sfo = metadata((stage/"PARAM.SFO").read_bytes())
    if sfo["TITLE_ID"] != "TCPS30001" or sfo["TITLE"] != "Tres Caidas PS3":
        raise ValueError("Título incorrecto")
    files = {p.relative_to(stage).as_posix() for p in stage.rglob("*") if p.is_file()}
    required = {"USRDIR/"+name for name in RESOURCES} | {"USRDIR/EBOOT.BIN", "PARAM.SFO", "ICON0.PNG"}
    if not files <= required:
        raise ValueError("Archivos inesperados")
    if "USRDIR/EBOOT.BIN" in files and (stage/"USRDIR/EBOOT.BIN").read_bytes()[:4] != b"SCE\0":
        raise ValueError("EBOOT")
    for name in RESOURCES:
        if "USRDIR/"+name in files and (stage/"USRDIR"/name).read_bytes() != (ROOT/"assets"/name).read_bytes():
            raise ValueError(name)
    if sfo["CATEGORY"] == "HG" and sfo["BOOTABLE"] == 1 and files == required:
        return "FULL"
    if (stage == ROOT/"build/patch" and sfo["CATEGORY"] == "HG" and sfo["BOOTABLE"] == 1
            and files == PATCH_FILES):
        base = ROOT/"build/pkg"
        if classify(base) == "FULL" and all((base/f).read_bytes() == (stage/f).read_bytes() for f in files):
            return "PATCH"
    if sfo["CATEGORY"] == "GD" and "USRDIR/EBOOT.BIN" in files and any("USRDIR/"+n not in files for n in RESOURCES):
        return "PATCH"
    raise ValueError("Paquete ambiguo o incompleto")


def publish(pkg, stage):
    kind = classify(stage)
    data = pkg.read_bytes()
    items, total, start, size = struct.unpack_from(">IQQQ", data, 20)
    if (data[:8] != b"\x7fPKG\x80\0\0\1" or data[48:84] != CONTENT or total != len(data)
            or start+size > total-32 or items != len(list(stage.rglob("*")))
            or hashlib.sha1(data[:-32]).digest() != data[-32:-12]):
        raise ValueError("Cabecera o integridad PKG")
    desktop = ctypes.create_unicode_buffer(32768)
    if ctypes.windll.shell32.SHGetFolderPathW(None, 0x10, None, 0, desktop):
        raise OSError("Escritorio de Windows")
    folders = {"FULL": Path(desktop.value)/"pkgs", "PATCH": Path(desktop.value)/"patches"}
    for folder in folders.values():
        folder.mkdir(exist_ok=True)
    digest = hashlib.sha256(data).hexdigest()
    try:
        def git(*args):
            return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()
        version = git("rev-parse", "--short=7", "HEAD")
        if git("status", "--porcelain", "--", "."):
            version += "-local-" + digest[:8]
    except (OSError, subprocess.CalledProcessError):
        version = metadata((stage/"PARAM.SFO").read_bytes())["APP_VER"] + "-" + digest[:8]
    folder = folders[kind]
    for existing in folder.glob("Tres Caidas PS3 - *.pkg"):
        if existing.stat().st_size == total and hashlib.sha256(existing.read_bytes()).hexdigest() == digest:
            print(existing, total, digest)
            return existing
    release = metadata((stage/"PARAM.SFO").read_bytes())["APP_VER"]
    dest = folder/f"Tres Caidas PS3 - {kind} - {release} - {version}.pkg"
    if dest.exists():
        dest = dest.with_stem(dest.stem + "-" + digest[:12])
    with dest.open("xb") as out:
        out.write(data)
    if hashlib.sha256(dest.read_bytes()).hexdigest() != digest:
        raise OSError("SHA-256")
    print(dest, total, digest)
    return dest


if __name__ == "__main__":
    publish(Path(sys.argv[1]), ROOT/"build/pkg")
