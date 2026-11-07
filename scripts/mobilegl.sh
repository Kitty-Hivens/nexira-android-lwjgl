#!/usr/bin/env bash
# Builds libMobileGL.so for Android arm64: the GL and the EGL library in one, the way MobileGL is shipped to launchers.
# Usage: scripts/mobilegl.sh   (no version argument, the pin is versions/mobilegl.env)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
. "$ROOT/toolchain.env"
. "$ROOT/versions/mobilegl.env"
WORK=${WORK:-$ROOT/work}
NDK=${NDK:-$WORK/ndk/android-ndk-$NDK_REV}
SRC=$WORK/mobilegl
BUILD=$WORK/mobilegl-build
OUT=$WORK/out
JOBS=${JOBS:-2}
log() { echo "[$(date +%H:%M:%S)] $*"; }

# The repository keeps its test fixtures in Git LFS, which the build does not need and which a host without
# git-lfs would otherwise fail the checkout over.
NOLFS=(-c filter.lfs.smudge= -c filter.lfs.process= -c filter.lfs.required=false)

if [ ! -d "$SRC/.git" ]; then
  git "${NOLFS[@]}" clone --no-checkout "$UPSTREAM" "$SRC"
fi
# Always start from the pinned tree so the patches apply to what they were made against
git -C "$SRC" "${NOLFS[@]}" reset -q --hard
git -C "$SRC" clean -q -fd
git -C "$SRC" "${NOLFS[@]}" checkout -q "$COMMIT"
git -C "$SRC" "${NOLFS[@]}" submodule update --init --depth 1 --recommend-shallow --jobs "$JOBS"
# glslang wants the SPIR-V tools beside it, which its own script fetches at the versions it was tested with.
[ -d "$SRC/3rdparty/glslang/External/spirv-tools/source" ] || (cd "$SRC/3rdparty/glslang" && python3 update_glslang_sources.py)

for p in "$ROOT"/patches/mobilegl/*.patch; do
  git -C "$SRC" "${NOLFS[@]}" apply "$p"
done

cmake -S "$SRC" -B "$BUILD" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$MOBILEGL_API \
  -DCMAKE_BUILD_TYPE=Release -DMOBILEGL_BUILD_TEST=OFF -DMOBILEGL_BUILD_BENCHMARK=OFF \
  -DMOBILEGL_BUILD_DISAGGREGATED=OFF -DMOBILEGL_BUILD_DISAGGREGATED_INPROC=OFF
ninja -C "$BUILD" -j "$JOBS" libMobileGL.so

mkdir -p "$OUT"
"$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip" --strip-unneeded -o "$OUT/libMobileGL.so" "$BUILD/libMobileGL.so"
cp "$SRC/COPYING" "$OUT/MobileGL-COPYING.txt"
cp "$SRC/COPYING.LESSER" "$OUT/MobileGL-COPYING.LESSER.txt"
sha256sum "$OUT/libMobileGL.so" > "$OUT/libMobileGL.so.sha256"
log "$(du -h "$OUT/libMobileGL.so" | cut -f1) $OUT/libMobileGL.so"
