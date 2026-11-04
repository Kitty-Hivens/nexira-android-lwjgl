#!/usr/bin/env bash
# dyncall for the target as static archives: LWJGL before 3.3 links its core library against them, and the upstream
# build fetches prebuilt ones that are not for bionic.
# Usage: scripts/dyncall.sh   (no version argument, the pin is versions/dyncall.env)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
. "$ROOT/toolchain.env"
. "$ROOT/versions/dyncall.env"
WORK=${WORK:-$ROOT/work}
NDK=${NDK:-$WORK/ndk/android-ndk-$NDK_REV}
SRC=$WORK/dyncall-src
BUILD=$WORK/dyncall-build
OUT=$WORK/dyncall-android
JOBS=${JOBS:-2}
log() { echo "[$(date +%H:%M:%S)] $*"; }

[ -d "$NDK" ] || { log "no NDK at $NDK, set NDK"; exit 1; }
[ -d "$SRC/.git" ] || git clone -q --branch "$BRANCH" "$UPSTREAM" "$SRC"
git -C "$SRC" checkout -q "$COMMIT"
cmake -S "$SRC" -B "$BUILD" -G Ninja \
  -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$ANDROID_API \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-fPIC -DCMAKE_ASM_FLAGS=-fPIC
ninja -C "$BUILD" -j "$JOBS" dyncall_s dyncallback_s dynload_s
mkdir -p "$OUT"
cp "$BUILD"/dyncall/libdyncall_s.a "$BUILD"/dyncallback/libdyncallback_s.a "$BUILD"/dynload/libdynload_s.a "$OUT/"
cp "$SRC/LICENSE" "$OUT/LICENSE"
log "dyncall in $OUT"
