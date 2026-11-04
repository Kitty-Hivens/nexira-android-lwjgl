#!/usr/bin/env bash
# Builds libfreetype.so for Android arm64. LWJGL holds no native code of its own for this module and looks the functions
# up by name, so one build serves every LWJGL release. Nothing optional is linked in: no zlib, PNG, Brotli or HarfBuzz.
# Usage: scripts/freetype.sh   (no version argument, the pin is versions/freetype.env)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
. "$ROOT/toolchain.env"
. "$ROOT/versions/freetype.env"
WORK=${WORK:-$ROOT/work}
NDK=${NDK:-$WORK/ndk/android-ndk-$NDK_REV}
SRC=$WORK/freetype-$TAG
BUILD=$WORK/freetype-build
OUT=$WORK/out
JOBS=${JOBS:-2}
log() { echo "[$(date +%H:%M:%S)] $*"; }

[ -d "$NDK" ] || { log "no NDK at $NDK, set NDK"; exit 1; }
[ -d "$SRC/.git" ] || git clone -q --depth 1 --branch "$TAG" "$UPSTREAM" "$SRC"
[ "$(git -C "$SRC" rev-parse HEAD)" = "$COMMIT" ] || { log "$SRC is not at $COMMIT"; exit 1; }

cmake -S "$SRC" -B "$BUILD" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$ANDROID_API \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-z,max-page-size=16384" \
  -DFT_DISABLE_ZLIB=TRUE -DFT_DISABLE_BZIP2=TRUE -DFT_DISABLE_PNG=TRUE -DFT_DISABLE_HARFBUZZ=TRUE -DFT_DISABLE_BROTLI=TRUE
ninja -C "$BUILD" -j "$JOBS" freetype

mkdir -p "$OUT"
"$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip" --strip-unneeded -o "$OUT/libfreetype.so" "$(readlink -f "$BUILD/libfreetype.so")"
cp "$SRC/docs/FTL.TXT" "$OUT/FreeType-FTL.txt"
sha256sum "$OUT/libfreetype.so" > "$OUT/libfreetype.so.sha256"
log "$(du -h "$OUT/libfreetype.so" | cut -f1) $OUT/libfreetype.so"
