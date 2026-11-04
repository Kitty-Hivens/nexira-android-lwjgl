#!/usr/bin/env bash
# Builds libopenal.so for Android arm64. LWJGL holds no native code of its own for this module and looks the functions
# up by name, so one build serves every LWJGL release. OpenSL ES is the backend: AAudio is reached only through Oboe.
# 1.25 does not compile against the NDK's libc++. The host's own audio libraries are switched off by name, CMake finds them.
# Usage: scripts/openal.sh   (no version argument, the pin is versions/openal.env)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
. "$ROOT/toolchain.env"
. "$ROOT/versions/openal.env"
WORK=${WORK:-$ROOT/work}
NDK=${NDK:-$WORK/ndk/android-ndk-$NDK_REV}
SRC=$WORK/openal-$TAG
BUILD=$WORK/openal-build
OUT=$WORK/out
JOBS=${JOBS:-2}
log() { echo "[$(date +%H:%M:%S)] $*"; }

[ -d "$NDK" ] || { log "no NDK at $NDK, set NDK"; exit 1; }
[ -d "$SRC/.git" ] || git clone -q --depth 1 --branch "$TAG" "$UPSTREAM" "$SRC"
[ "$(git -C "$SRC" rev-parse HEAD)" = "$COMMIT" ] || { log "$SRC is not at $COMMIT"; exit 1; }

cmake -S "$SRC" -B "$BUILD" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$ANDROID_API \
  -DANDROID_STL=c++_static -DCMAKE_BUILD_TYPE=Release -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-z,max-page-size=16384" \
  -DALSOFT_UTILS=OFF -DALSOFT_EXAMPLES=OFF -DALSOFT_TESTS=OFF -DALSOFT_INSTALL=OFF \
  -DALSOFT_REQUIRE_OPENSL=ON -DALSOFT_RTKIT=OFF -DALSOFT_BACKEND_OBOE=OFF -DALSOFT_BACKEND_WAVE=OFF \
  -DALSOFT_BACKEND_PIPEWIRE=OFF -DALSOFT_BACKEND_PULSEAUDIO=OFF -DALSOFT_BACKEND_ALSA=OFF -DALSOFT_BACKEND_OSS=OFF \
  -DALSOFT_BACKEND_JACK=OFF -DALSOFT_BACKEND_SNDIO=OFF -DALSOFT_BACKEND_SOLARIS=OFF -DALSOFT_BACKEND_PORTAUDIO=OFF -DALSOFT_BACKEND_SDL2=OFF -DALSOFT_BACKEND_SDL3=OFF
ninja -C "$BUILD" -j "$JOBS" OpenAL

mkdir -p "$OUT"
"$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip" --strip-unneeded -o "$OUT/libopenal.so" "$(readlink -f "$BUILD/libopenal.so")"
cp "$SRC/COPYING" "$OUT/OpenAL-COPYING.txt"
sha256sum "$OUT/libopenal.so" > "$OUT/libopenal.so.sha256"
log "$(du -h "$OUT/libopenal.so" | cut -f1) $OUT/libopenal.so"
