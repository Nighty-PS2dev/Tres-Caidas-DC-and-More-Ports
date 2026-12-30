#!/bin/bash
# Tres Caidas - port Android (BUILD 97). Compila el mismo C del port de PC
# (src/*.c + raster/fuente/musica de pc/) con el NDK, lo empaqueta como
# APK con la actividad Java de la superficie y el overlay tactil.
set -euo pipefail
cd "$(dirname "$0")/.."
ROOT="$PWD"
SDK="${ANDROID_SDK:-$HOME/.cache/android/sdk}"
NDK="$SDK/ndk/27.0.12077973"
BT="$SDK/build-tools/34.0.0"
LLVM="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin"
ANDROID_JAR="$SDK/platforms/android-34/android.jar"
WORK="$ROOT/android/out"
OUT="$ROOT/TresCaidas-Android-BUILD99.apk"
mkdir -p "$WORK/classes" "$WORK/dex"
rm -rf "$WORK/pkg"; mkdir -p "$WORK/pkg"

SRCS=$(ls src/*.c | grep -v music_data.c)
SRCS="$SRCS pc/pc_raster.c pc/pc_bfont.c pc/music_pc.c android/native/android_platform.c"
CFLAGS="-DTC_PC -DTC_ANDROID -Isrc -Ipc/shim -Ipc -O3 -fPIC -shared"

build_abi() {
  local abi="$1" cc="$2"; shift 2
  echo "== nativo $abi =="
  mkdir -p "$WORK/pkg/lib/$abi"
  $LLVM/$cc $CFLAGS "$@" -o "$WORK/pkg/lib/$abi/libtrescaidas.so" $SRCS -lm -laaudio -landroid -llog
}

build_abi arm64-v8a aarch64-linux-android30-clang
build_abi armeabi-v7a armv7a-linux-androideabi30-clang -march=armv7-a
build_abi x86_64 x86_64-linux-android30-clang

echo "== Java =="
rm -rf "$WORK/classes"; mkdir -p "$WORK/classes"
javac -source 11 -target 11 -cp "$ANDROID_JAR" -d "$WORK/classes" \
  android/java/com/trescaidas/MainActivity.java
$BT/d8 --min-api 30 --output "$WORK/dex" $(find "$WORK/classes" -name '*.class')
cp "$WORK/dex/classes.dex" "$WORK/pkg/classes.dex"

echo "== recursos + APK =="
$BT/aapt2 compile --dir android/res -o "$WORK/res.zip"
$BT/aapt2 link -o "$WORK/unsigned.apk" -I "$ANDROID_JAR" \
  --manifest android/AndroidManifest.xml "$WORK/res.zip"
(cd "$WORK/pkg" && python3 -c "
import zipfile
z = zipfile.ZipFile('../unsigned.apk', 'a', zipfile.ZIP_DEFLATED)
import os
for root, dirs, files in os.walk('.'):
    for f in files:
        p = os.path.join(root, f)
        z.write(p, os.path.relpath(p, '.'))
z.close()
print('dex+libs agregados')
")
$BT/zipalign -f 4 "$WORK/unsigned.apk" "$WORK/aligned.apk"

KS="$ROOT/android/debug.keystore"
if [ ! -f "$KS" ]; then
  keytool -genkeypair -keystore "$KS" -storepass android -keypass android \
    -alias trescaidas -keyalg RSA -keysize 2048 -validity 10000 \
    -dname "CN=Tres Caidas Debug,O=Arena,C=AR" >/dev/null 2>&1
fi
$BT/apksigner sign --ks "$KS" --ks-pass pass:android --key-pass pass:android \
  --out "$OUT" "$WORK/aligned.apk"
echo "== verificar =="
$BT/apksigner verify --verbose "$OUT" | head -5
ls -lh "$OUT"; md5sum "$OUT"
