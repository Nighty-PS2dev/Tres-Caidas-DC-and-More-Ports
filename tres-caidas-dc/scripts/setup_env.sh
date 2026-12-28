#!/usr/bin/env bash
# Setup del entorno de desarrollo Dreamcast para Tres Caídas (Linux x86_64).
# Baja el toolchain precompilado (GCC 15.1 + KOS 2.2.1) y compila mkdcdisc.
# Uso:  ./scripts/setup_env.sh          (luego: source ~/.cache/dctc/kos/environ.sh)
set -e

DCTC="${DCTC:-$HOME/.cache/dctc}"
PREFIX="$DCTC/prefix"
BUILD="$DCTC/build"
mkdir -p "$BUILD" "$PREFIX/bin"

# --- 1) Toolchain precompilado ---
if [ ! -f "$DCTC/kos/environ.sh" ]; then
  echo "== Descargando toolchain (451 MB) =="
  curl -sL -o "$DCTC/tc.tar.gz" \
    https://github.com/drpaneas/dreamcast-toolchain-builds/releases/download/gcc15.1.0-kos2.2.1/dreamcast-toolchain-gcc15.1.0-kos2.2.1-linux-x86_64.tar.gz
  tar xzf "$DCTC/tc.tar.gz" -C "$DCTC" && rm "$DCTC/tc.tar.gz"
fi
echo "== Toolchain OK: $DCTC (KOS 2.2.1, GCC 15.1) =="

# --- 2) mkdcdisc (generador de .cdi) ---
if [ ! -x "$PREFIX/bin/mkdcdisc" ]; then
  echo "== Compilando libisofs =="
  cd "$BUILD"
  curl -sL -o libisofs.tar.gz https://files.libburnia-project.org/releases/libisofs-1.5.6.pl01.tar.gz
  tar xzf libisofs.tar.gz
  (cd libisofs-1.5.6 && ./configure --prefix="$PREFIX" --disable-shared --enable-static -q \
     && make -j4 > /dev/null && make install > /dev/null)
  echo "== Compilando mkdcdisc =="
  git clone --depth 1 https://gitlab.com/simulant/mkdcdisc.git || true
  (cd mkdcdisc \
     && PKG_CONFIG_PATH="$PREFIX/lib/pkgconfig" meson setup builddir --buildtype=release \
     && ninja -C builddir && cp -f builddir/mkdcdisc "$PREFIX/bin/")
fi
echo "== mkdcdisc OK: $PREFIX/bin/mkdcdisc =="

cat <<EOF

Listo. Para compilar el juego:
  source $DCTC/kos/environ.sh
  cd tres-caidas-dc && make
  make disc MKDCDISC=$PREFIX/bin/mkdcdisc
EOF
