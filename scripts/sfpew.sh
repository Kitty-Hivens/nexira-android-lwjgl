#!/usr/bin/env bash
# Builds libSimpleFPEWrapper.so for Android arm64: the library a game opens for GL and EGL, over the backend SFPEW_EGL names.
# Usage: scripts/sfpew.sh   (no version argument, the pin is versions/sfpew.env)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
. "$ROOT/toolchain.env"
. "$ROOT/versions/sfpew.env"
WORK=${WORK:-$ROOT/work}
NDK=${NDK:-$WORK/ndk/android-ndk-$NDK_REV}
SRC=$WORK/sfpew
BUILD=$WORK/sfpew-build
OUT=$WORK/out
JOBS=${JOBS:-2}
log() { echo "[$(date +%H:%M:%S)] $*"; }

if [ ! -d "$SRC/.git" ]; then
  git clone --no-checkout "$UPSTREAM" "$SRC"
fi
# Always start from the pinned tree so the patches apply to what they were made against
git -C "$SRC" reset -q --hard
git -C "$SRC" clean -q -fd
git -C "$SRC" checkout -q "$COMMIT"
git -C "$SRC" submodule update --init --depth 1 --recommend-shallow --jobs "$JOBS"
for p in "$ROOT"/patches/sfpew/*.patch; do
  git -C "$SRC" apply "$p"
done

cmake -S "$SRC" -B "$BUILD" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$SFPEW_API \
  -DANDROID_STL=c++_static -DCMAKE_BUILD_TYPE=Release
ninja -C "$BUILD" -j "$JOBS" libSimpleFPEWrapper.so

mkdir -p "$OUT"
"$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip" --strip-unneeded -o "$OUT/libSimpleFPEWrapper.so" "$BUILD/libSimpleFPEWrapper.so"
cp "$SRC/COPYING" "$OUT/SFPEW-COPYING.txt"
cp "$SRC/COPYING.LESSER" "$OUT/SFPEW-COPYING.LESSER.txt"
sha256sum "$OUT/libSimpleFPEWrapper.so" > "$OUT/libSimpleFPEWrapper.so.sha256"
log "$(du -h "$OUT/libSimpleFPEWrapper.so" | cut -f1) $OUT/libSimpleFPEWrapper.so"
