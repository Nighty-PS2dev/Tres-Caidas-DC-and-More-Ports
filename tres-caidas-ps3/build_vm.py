"""Build with a local Linux/PS3DEV initramfs when WSL is unavailable."""
import base64
import gzip
from publish import RESOURCES, PATCH_FILES, classify, publish, metadata
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
SDK = Path(sys.argv[1]).resolve()
BUILD = ROOT / "build"
EBOOT = "build/pkg/USRDIR/EBOOT.BIN"
INIT = b"""#!/bin/sh
mount -t devtmpfs devtmpfs /dev
mount -t proc proc /proc
mount -t sysfs sys /sys
export PS3DEV=/usr/local/ps3dev
export PSL1GHT=$PS3DEV
export PATH=$PS3DEV/bin:$PS3DEV/ppu/bin:/bin:/usr/bin
cd /game
if make -j3 build/dispatch.o build/gpu.o && make -j3 build/pkg/USRDIR/EBOOT.BIN; then
    echo BEGINOUT
    gzip -c build/pkg/USRDIR/EBOOT.BIN | base64
    echo ENDOUT
fi
poweroff -f
"""


def write_image(path):
    # Append the sources to the uncompressed newc archive, before its trailer.
    with gzip.open(path,"wb",compresslevel=1) as out, (SDK / "base.img").open("rb") as base:
        shutil.copyfileobj(base, out)
        entries = set()

        def put(name, data=b"", mode=0o100755):
            if name in entries:
                return
            if "/" in name:
                put(name.rsplit("/", 1)[0], b"", 0o40755)
            entries.add(name)
            filename = name.encode() + b"\0"
            fields = [len(entries), mode, 0, 0, 1, 0, len(data), 0, 0, 0, 0, len(filename), 0]
            header = b"070701" + "".join(f"{i:08x}" for i in fields).encode() + filename
            out.write(header + bytes(-len(header) % 4))
            out.write(data + bytes(-len(data) % 4))

        for folder in ("dev", "sys", "proc", "tmp", "game/build"):
            put(folder, b"", 0o40755)
        for pattern in ("Makefile", "shaders/*.fp", "shaders/*.vp", "src/*.cpp", "src/*.h", "src/*.hpp", "src/*.inc", "assets/*.ttf","assets/*.adpcm","assets/*po","assets/season.bin"):
            for file in ROOT.glob(pattern):
                if file.is_file():
                    put("game/" + file.relative_to(ROOT).as_posix(), file.read_bytes())
        put("usr/local/ps3dev/portlibs/ppu/include/ft2build.h",
            (SDK / "freetype/include/ft2build.h").read_bytes())
        for file in ROOT.glob("spu/*.cpp"):
            put("game/"+file.relative_to(ROOT).as_posix(), file.read_bytes())
        import tarfile
        with tarfile.open(SDK/"sdk.tar.gz","r|gz") as archive:
            for item in archive:
                if (item.isfile() and item.name.startswith("ps3dev/spu/")
                    and (item.size < 8000000 or Path(item.name).name in
                         {"cc1plus","as","ld","spu-as","spu-ld","spu-g++","collect2"})):
                    put("usr/local/"+item.name,archive.extractfile(item).read())
        if "--spu-test" in sys.argv:
            put("game/ink.cpp",(ROOT/"spu/ink.cpp").read_bytes())
            put("init",INIT.split(b"if make")[0]+b"""
export PATH=$PS3DEV/spu/bin:$PATH
spu-g++ -O3 -Isrc -I$PS3DEV/spu/include -fno-exceptions -fno-rtti -c ink.cpp -o ink.o &&
spu-size ink.o && spu-gcc -fno-use-linker-plugin ink.o -L$PS3DEV/spu/lib -lsputhread -o ink.elf &&
spu-size ink.elf && echo SPU_OK
poweroff -f
""")
        else:
            put("init", INIT)
        put("TRAILER!!!")


def compile_game():
    BUILD.mkdir(exist_ok=True)
    if "--spu-test" not in sys.argv: compile_shaders()
    run_vm()

def compile_shaders():
    for name, flags in [("fabric",[]),("fabric_game",["-DCOMBAT=1"])]:
        subprocess.run([SDK/"rsx-cgc.exe",*flags,"-DFABRIC=1","-profile","rsx_fp","-bin",
                        "-o","assets/"+name+".fpo","shaders/model.fp"],cwd=ROOT,check=True)
    for shader in ("canvas.fp","layer.fp","flat.vp","canvas.vp"):
        subprocess.run([SDK/"rsx-cgc.exe","-profile","rsx_"+shader[-2:],"-bin",
                        "-o","assets/"+shader+"o","shaders/"+shader],cwd=ROOT,check=True)
    subprocess.run([SDK/"rsx-cgc.exe","-DCOMBAT=1","-profile","rsx_fp","-bin",
                    "-o","assets/combat.fpo","shaders/model.fp"],cwd=ROOT,check=True)
    for shader in ("rigid.vp","stands.vp","stands.fp"):
        subprocess.run([SDK/"rsx-cgc.exe","-profile","rsx_"+shader[-2:],"-bin",
                        "-o","assets/"+shader+"o","shaders/"+shader],cwd=ROOT,check=True)
    subprocess.run([SDK/"rsx-cgc.exe","-nostdlib","-profile","rsx_vp","-bin",
                    "-o","assets/district.vpo","shaders/district.vp"],cwd=ROOT,check=True)
    subprocess.run([SDK/"rsx-cgc.exe", "-profile", "rsx_fp", "-bin",
                    "-o", "assets/dressing.fpo", "shaders/dressing.fp"], cwd=ROOT, check=True)
    subprocess.run([SDK/"rsx-cgc.exe", "-nostdlib", "-profile", "rsx_vp", "-bin",
                    "-o", "assets/dressing.vpo", "shaders/dressing.vp"], cwd=ROOT, check=True)
    for name,profile,flags in [('model','vp',['-nostdlib']),('world','vp',['-nostdlib','-DWORLD_SPACE=1']),('model','fp',[])]:
        subprocess.run([SDK/'rsx-cgc.exe',*flags,'-profile','rsx_'+profile,'-bin','-o',
                        f'assets/{name}.{profile}o',f'shaders/model.{profile}'],cwd=ROOT,check=True)

    for name in ("model","combat","fabric","fabric_game","dressing","stands","canvas","layer"):
        b=(ROOT/"assets"/(name+".fpo")).read_bytes()
        if b[:8]!=b"RSXS\0\1\0\2" or not 2<=b[46]<=8:
            raise ValueError("Invalid RSXS or register budget: "+name)
        print(name,"FP registers",b[46],"bytes",int.from_bytes(b[16:20],"big"))


def run_vm():
    with tempfile.TemporaryDirectory(dir=BUILD) as tmp:
        image = Path(tmp) / "vm.img"
        write_image(image)
        subprocess.run([SDK / "q/qemu-system-x86_64.exe", "-L", SDK / "q/share",
                        "-m", "1344", "-accel", "tcg,tb-size=64", "-smp", "3", "-cpu", "max", "-kernel", SDK / "kernel",
                        "-initrd", image, "-append", "console=ttyS0 quiet rootfstype=ramfs panic=1 nokaslr",
                        "-display", "none", "-serial", "file:vm.log", "-no-reboot",
                        "-nic", "none"], cwd=tmp, check=True, timeout=3600)
        log = (Path(tmp) / "vm.log").read_bytes()
        if "--spu-test" in sys.argv:
            print(log.decode(errors="replace"))
            if b"SPU_OK" not in log: raise RuntimeError("SPU build failed")
            return
        messages, _, result = log.partition(b"BEGINOUT")
        print(messages.decode(errors="replace"))
        payload, end, _ = result.partition(b"ENDOUT")
        if not end:
            raise RuntimeError("No se recibió el EBOOT de la PPU")
        binary = gzip.decompress(base64.b64decode(b"".join(payload.split()), validate=True))
        if not binary.startswith(b"SCE\0"):
            raise RuntimeError("EBOOT incorrecto")
        (ROOT / EBOOT).parent.mkdir(parents=True, exist_ok=True)
        (ROOT / EBOOT).write_bytes(binary)


def package():
    def run(tool, *args):
        subprocess.run([SDK / (tool + ".exe"), *args], cwd=ROOT, check=True)

    from vest_pack import pack
    pack()
    for name in sorted(RESOURCES):
        shutil.copyfile(ROOT / "assets" / name, BUILD / "pkg/USRDIR" / name)
    app = "TCPS30001"
    template = (SDK / "psl1ght/tools/sfo_pkg/sfo.xml").read_text()
    release = template.replace("01.00", "01.20")
    (BUILD/"pkg.xml").write_text(release)
    run("sfo", "--title", "Tres Caidas PS3", "--appid", app, "-f",
        BUILD/"pkg.xml", BUILD/"pkg/PARAM.SFO")
    shutil.copyfile(ROOT/"assets/ICON0.PNG", BUILD/"pkg/ICON0.PNG")
    for kind, folder, suffix in (("FULL", "pkg", ""), ("PATCH", "patch", "-patch")):
        stage = BUILD / folder
        target = f"build/tres-caidas-ps3-01.20{suffix}.pkg"
        if kind == "PATCH":
            # The base is a bootable HDD title. Overlay its executable and
            # metadata without replacing its launcher with disc game data.
            # Preserve any prior staging tree with a different overlay set.
            existing = {f.relative_to(stage).as_posix() for f in stage.rglob("*") if f.is_file()}
            if existing - PATCH_FILES:
                backup = Path(tempfile.mkdtemp(prefix="previous-", dir=BUILD))
                stage.rename(backup/"patch")
            (stage/"USRDIR").mkdir(parents=True, exist_ok=True)
            for name in sorted(PATCH_FILES):
                shutil.copyfile(BUILD/"pkg"/name, stage/name)
        fields = metadata((stage/"PARAM.SFO").read_bytes())
        if classify(stage) != kind or fields["APP_VER"] != "01.20" or fields["BOOTABLE"] != 1:
            raise ValueError(f"Invalid {kind} metadata")
        run("pkg", "--contentid", f"UP0001-{app}_00-TRESCAIDASPS3001", f"build/{folder}/", target)
        run("pkg", "-l", target)
        run("package_finalize", target)
        if "--no-publish" not in sys.argv:
            publish(ROOT / target, stage)


if __name__ == "__main__":
    if "--package-only" not in sys.argv:
        compile_game()
    if "--spu-test" not in sys.argv: package()
