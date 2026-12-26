#!/usr/bin/env bash
# Builds libSDL3.so for Android arm64: upstream SDL at the pinned tag, with a video driver on top of it that takes the
# surface and the input from the host core. Needs scripts/host.sh run first, the library links against it.
# The driver is the sdl/ directory (copied into src/video/nxhost/) plus the patch that registers it in the upstream files.
#
# The compiler is the NDK's and the C library is bionic, but SDL is configured as if this were Linux. What SDL calls Android
# is an application it owns: its hints, environment, files and events all go through JNI to its SDLActivity, and in the
# game's process there is neither that class nor the VM it would be in. As Linux it asks nothing but the C library.
# Usage: scripts/sdl.sh   (no version argument, the pin is versions/sdl.env)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
. "$ROOT/toolchain.env"
. "$ROOT/versions/sdl.env"
WORK=${WORK:-$ROOT/work}
NDK=${NDK:-$WORK/ndk/android-ndk-$NDK_REV}
LLVM=$NDK/toolchains/llvm/prebuilt/linux-x86_64
SRC=$WORK/sdl-$VERSION
BUILD=$WORK/sdl-build
OUT=$WORK/out
JOBS=${JOBS:-2}
log() { echo "[$(date +%H:%M:%S)] $*"; }

[ -d "$NDK" ] || { log "no NDK at $NDK, set NDK"; exit 1; }
[ -f "$OUT/libnxhost.so" ] || { log "no $OUT/libnxhost.so, run scripts/host.sh first"; exit 1; }
[ -d "$SRC/.git" ] || git clone -q --depth 1 --branch "$TAG" "$UPSTREAM" "$SRC"
[ "$(git -C "$SRC" rev-parse HEAD)" = "$COMMIT" ] || { log "$SRC is not at $COMMIT"; exit 1; }

# Always start from the pinned tree so the patches apply to what they were made against
git -C "$SRC" reset -q --hard "$COMMIT"
git -C "$SRC" clean -fdq
for p in "$ROOT"/patches/sdl-$VERSION/*.patch; do
  git -C "$SRC" apply "$p"
done
mkdir "$SRC/src/video/nxhost"
cp "$ROOT"/sdl/src/* "$SRC/src/video/nxhost/"

# Nothing of the build host may be found, and what an app cannot open (input devices, cameras, a desktop's services) is
# switched off by name: SDL still exports the functions, and they answer that there is no such device
cmake -S "$SRC" -B "$BUILD" -G Ninja \
  -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64 \
  -DCMAKE_C_COMPILER="$LLVM/bin/aarch64-linux-android${ANDROID_API}-clang" \
  -DCMAKE_CXX_COMPILER="$LLVM/bin/aarch64-linux-android${ANDROID_API}-clang++" \
  -DCMAKE_AR="$LLVM/bin/llvm-ar" -DCMAKE_RANLIB="$LLVM/bin/llvm-ranlib" \
  -DCMAKE_FIND_ROOT_PATH="$LLVM/sysroot" -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
  -DCMAKE_FIND_ROOT_PATH_MODE_LIBRARY=ONLY -DCMAKE_FIND_ROOT_PATH_MODE_INCLUDE=ONLY -DCMAKE_FIND_ROOT_PATH_MODE_PACKAGE=ONLY \
  -DCMAKE_DISABLE_FIND_PACKAGE_PkgConfig=ON -DCMAKE_PLATFORM_NO_VERSIONED_SONAME=ON -DCMAKE_SKIP_RPATH=ON \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_FLAGS=-DSDL_ANDROID_AS_LINUX \
  -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-z,max-page-size=16384 -Wl,--no-undefined" \
  -DSDL_NXHOST=ON -DNXHOST_INCLUDE_DIR="$ROOT/host/include" -DNXHOST_LIBRARY="$OUT/libnxhost.so" \
  -DNXHOST_EGL_LIBRARY="$EGL_LIBRARY" -DNXHOST_OPENGL_LIBRARY="$OPENGL_LIBRARY" \
  -DNXHOST_GLESV2_LIBRARY="$GLESV2_LIBRARY" -DNXHOST_GLESV1_LIBRARY="$GLESV1_LIBRARY" \
  -DSDL_SHARED=ON -DSDL_STATIC=OFF -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF -DSDL_INSTALL=OFF \
  -DSDL_RPATH=OFF -DSDL_DLOPEN_NOTES=OFF -DSDL_UNIX_CONSOLE_BUILD=ON \
  -DSDL_X11=OFF -DSDL_WAYLAND=OFF -DSDL_KMSDRM=OFF -DSDL_RPI=OFF -DSDL_ROCKCHIP=OFF \
  -DSDL_OFFSCREEN=OFF -DSDL_DUMMYVIDEO=OFF -DSDL_VULKAN=OFF \
  -DSDL_DBUS=OFF -DSDL_IBUS=OFF -DSDL_LIBURING=OFF -DSDL_LIBUDEV=OFF -DSDL_TRAY=OFF -DSDL_DIALOG=OFF \
  -DSDL_ALSA=OFF -DSDL_JACK=OFF -DSDL_PIPEWIRE=OFF -DSDL_PULSEAUDIO=OFF -DSDL_SNDIO=OFF -DSDL_OSS=OFF \
  -DSDL_HIDAPI=OFF -DSDL_CAMERA=OFF -DHAVE_LINUX_INPUT_H=OFF
ninja -C "$BUILD" -j "$JOBS" SDL3-shared

mkdir -p "$OUT"
"$LLVM/bin/llvm-strip" --strip-unneeded -o "$OUT/libSDL3.so" "$(readlink -f "$BUILD/libSDL3.so")"

# LWJGL looks the functions up by name, class by class, and one that is missing fails the whole class: all of SDL's list
# must be exported
EXPORTED=$("$LLVM/bin/llvm-nm" -D --defined-only "$OUT/libSDL3.so" | awk '{print $3}' | cut -d@ -f1 | sort -u)
EXPECTED=$(grep -oE '\bSDL_[A-Za-z0-9_]+' "$SRC/src/dynapi/SDL_dynapi.sym" | sort -u)
MISSING=$(comm -13 <(echo "$EXPORTED") <(echo "$EXPECTED"))
if [ -n "$MISSING" ]; then
  log "not exported:"; echo "$MISSING"
  exit 1
fi
cp "$SRC/LICENSE.txt" "$OUT/SDL-LICENSE.txt"
sha256sum "$OUT/libSDL3.so" > "$OUT/libSDL3.so.sha256"
log "$(du -h "$OUT/libSDL3.so" | cut -f1) $OUT/libSDL3.so, $(echo "$EXPORTED" | grep -c '^SDL_') SDL functions exported, needs libnxhost.so"
