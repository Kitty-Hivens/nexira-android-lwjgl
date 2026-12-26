#!/usr/bin/env bash
# Builds libspirv-cross.so for Android arm64, the C API of SPIRV-Cross. LWJGL holds no native code of its own for this module
# and looks the functions up by name, so one build serves every LWJGL release.
# Usage: scripts/spvc.sh   (no version argument, the pin is versions/spvc.env)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
. "$ROOT/toolchain.env"
. "$ROOT/versions/spvc.env"
WORK=${WORK:-$ROOT/work}
NDK=${NDK:-$WORK/ndk/android-ndk-$NDK_REV}
LLVM=$NDK/toolchains/llvm/prebuilt/linux-x86_64
SRC=$WORK/spirv-cross
BUILD=$WORK/spirv-cross-build
OUT=$WORK/out
JOBS=${JOBS:-2}
log() { echo "[$(date +%H:%M:%S)] $*"; }

[ -d "$NDK" ] || { log "no NDK at $NDK, set NDK"; exit 1; }
[ -d "$SRC/.git" ] || git clone -q --depth 1 --branch "$TAG" "$UPSTREAM" "$SRC"
[ "$(git -C "$SRC" rev-parse HEAD)" = "$COMMIT" ] || { log "$SRC is not at $COMMIT"; exit 1; }

cmake -S "$SRC" -B "$BUILD" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$ANDROID_API \
  -DANDROID_STL=c++_static -DCMAKE_BUILD_TYPE=Release -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-z,max-page-size=16384" \
  -DSPIRV_CROSS_SHARED=ON -DSPIRV_CROSS_STATIC=OFF -DSPIRV_CROSS_CLI=OFF -DSPIRV_CROSS_ENABLE_TESTS=OFF -DSPIRV_CROSS_SKIP_INSTALL=ON
ninja -C "$BUILD" -j "$JOBS" spirv-cross-c-shared

mkdir -p "$OUT"
"$LLVM/bin/llvm-strip" --strip-unneeded -o "$OUT/libspirv-cross.so" "$(readlink -f "$BUILD/libspirv-cross-c-shared.so")"

EXPORTED=$("$LLVM/bin/llvm-nm" -D --defined-only "$OUT/libspirv-cross.so" | awk '{print $3}' | sort -u)
EXPECTED=$(grep -oE '\bspvc_[a-z0-9_]+\(' "$SRC/spirv_cross_c.h" | tr -d '(' | sort -u)
MISSING=$(comm -13 <(echo "$EXPORTED") <(echo "$EXPECTED"))
if [ -n "$MISSING" ]; then
  log "not exported:"; echo "$MISSING"
  exit 1
fi
cp "$SRC/LICENSE" "$OUT/SPIRV-Cross-LICENSE.txt"
sha256sum "$OUT/libspirv-cross.so" > "$OUT/libspirv-cross.so.sha256"
log "$(du -h "$OUT/libspirv-cross.so" | cut -f1) $OUT/libspirv-cross.so"
