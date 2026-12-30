"""Compila el port de PC (Windows) con el gcc de MSYS2.

Uso (desde cualquier carpeta):
  python pc/build.py             -> TresCaidas-PC-BUILD101.exe
  python pc/build.py harness     -> ejecutable de pruebas sin ventana
"""
import concurrent.futures as cf
import glob
import os
import subprocess
import sys
import threading
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
BIN = r"C:\msys64\mingw64\bin"
os.environ["PATH"] = BIN + os.pathsep + os.environ["PATH"]
GCC = os.path.join(BIN, "gcc.exe")

harness = "harness" in sys.argv[1:]
srcs = [f for f in glob.glob("src/*.c") if not f.endswith("music_data.c")]
srcs += ["pc/pc_raster.c", "pc/pc_bfont.c", "pc/music_pc.c"]
srcs += ["test/harness_pc.c"] if harness else ["pc/pc_platform.c", "pc/pc_main.c"]
out = "../tmpbuild/harness.exe" if harness else "TresCaidas-PC-BUILD101.exe"
obj_dir = "../tmpbuild/obj_" + ("harness" if harness else "pc")
os.makedirs(obj_dir, exist_ok=True)

flags = ["-O3", "-flto", "-ffast-math", "-fno-strict-aliasing", "-DTC_PC",
         "-Isrc", "-Ipc/shim", "-Ipc", "-Wall", "-Wextra",
         "-Wno-unused-parameter", "-Wno-misleading-indentation"]


def compile_one(src):
    obj = f"{obj_dir}/{os.path.basename(src)}.o"
    p = subprocess.run([GCC, *flags, "-c", src, "-o", obj], capture_output=True, text=True, errors="replace")
    return obj, p


def beat():
    while True:
        time.sleep(10)
        print(".", flush=True)


threading.Thread(target=beat, daemon=True).start()
with cf.ThreadPoolExecutor(os.cpu_count()) as ex:
    results = list(ex.map(compile_one, srcs))
log = "".join(p.stderr for _, p in results)
with open(obj_dir + "/avisos.txt", "w", encoding="utf-8") as f:
    f.write(log)
failed = [p for _, p in results if p.returncode]
if failed:
    print("\n".join(l for l in log.splitlines() if "error" in l)[:5000])
    sys.exit(1)

link = [GCC, "-O3", "-flto=auto", "-static", "-o", out, *[o for o, _ in results], "-lm"]
if not harness:
    link += ["-mwindows", "-lgdi32", "-luser32", "-lwinmm"]
p = subprocess.run(link, capture_output=True, text=True, errors="replace")
print(p.stderr[-4000:])
if p.returncode:
    sys.exit(1)
print("OK ->", out, "| avisos:", log.count("warning:"))
