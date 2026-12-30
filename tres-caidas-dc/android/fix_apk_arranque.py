"""Arregla el crash al iniciar del APK BUILD 99 sin necesitar el codigo Java.

MainActivity.onCreate llamaba a hideSystemBars() antes de setContentView():
Window.getInsetsController() lanza NullPointerException si aun no hay DecorView.
Se anula esa llamada con NOPs; onWindowFocusChanged ya oculta las barras despues.

Uso (desde tres-caidas-dc):  python android/fix_apk_arranque.py
"""
import glob
import hashlib
import os
import struct
import subprocess
import sys
import zipfile
import zlib

SRC = "TresCaidas-Android-BUILD99.apk"
OUT = "TresCaidas-Android-BUILD100.apk"
TMP = "../tmpbuild/sin_alinear.apk"
ALIGNED = "../tmpbuild/alineado.apk"

# invoke-direct {v4}, MainActivity.hideSystemBars (method@0056), solo en onCreate
CALL = bytes.fromhex("701056000400")


def patch_dex(dex):
    if dex.count(CALL) != 1:
        sys.exit("No se encontro la llamada esperada; este APK no es el BUILD 99")
    d = bytearray(dex.replace(CALL, bytes(len(CALL))))
    d[12:32] = hashlib.sha1(d[32:]).digest()
    d[8:12] = struct.pack("<I", zlib.adler32(bytes(d[12:])))
    return bytes(d)


sdk = os.environ.get("ANDROID_SDK") or os.path.join(os.environ["LOCALAPPDATA"], "Android", "Sdk")
bt = sorted(glob.glob(os.path.join(sdk, "build-tools", "*")))[-1]
exe, bat = (".exe", ".bat") if os.name == "nt" else ("", "")

os.makedirs("../tmpbuild", exist_ok=True)
with zipfile.ZipFile(SRC) as zin, zipfile.ZipFile(TMP, "w") as zout:
    for info in zin.infolist():
        if info.filename.startswith("META-INF/"):
            continue  # firma vieja
        data = zin.read(info)
        if info.filename == "classes.dex":
            data = patch_dex(data)
        zout.writestr(info, data, compress_type=info.compress_type)

subprocess.run([os.path.join(bt, "zipalign" + exe), "-f", "4", TMP, ALIGNED], check=True)
signer = os.path.join(bt, "apksigner" + bat)
subprocess.run([signer, "sign", "--ks", "android/debug.keystore", "--ks-pass", "pass:android",
                "--key-pass", "pass:android", "--out", OUT, ALIGNED], check=True)
subprocess.run([signer, "verify", "--print-certs", OUT], check=True)
subprocess.run([signer, "verify", "--print-certs", SRC], check=True)
print("OK ->", OUT)
