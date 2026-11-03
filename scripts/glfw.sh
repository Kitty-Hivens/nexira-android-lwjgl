#!/usr/bin/env bash
# Builds libglfw.so for Android arm64: upstream GLFW at the pinned tag, with the Android platform on top of it.
# Needs scripts/host.sh run first: the platform is built on the host core and the library links against it.
# The platform is the glfw/ directory (new files copied into src/) plus the patches that register it in the upstream files.
# Usage: scripts/glfw.sh   (no version argument, the pin is versions/glfw.env)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
. "$ROOT/toolchain.env"
. "$ROOT/versions/glfw.env"
WORK=${WORK:-$ROOT/work}
NDK=${NDK:-$WORK/ndk/android-ndk-$NDK_REV}
LLVM=$NDK/toolchains/llvm/prebuilt/linux-x86_64
CC=$LLVM/bin/aarch64-linux-android${ANDROID_API}-clang
STRIP=$LLVM/bin/llvm-strip
NM=$LLVM/bin/llvm-nm
SRC=$WORK/glfw-$TAG
OBJ=$WORK/obj/glfw
OUT=$WORK/out
log() { echo "[$(date +%H:%M:%S)] $*"; }

[ -d "$NDK" ] || { log "no NDK at $NDK, set NDK"; exit 1; }
[ -d "$SRC/.git" ] || git clone -q --depth 1 --branch "$TAG" "$UPSTREAM" "$SRC"
[ "$(git -C "$SRC" rev-parse HEAD)" = "$COMMIT" ] || { log "$SRC is not at $COMMIT"; exit 1; }

# Always start from the pinned tree so the patches apply to what they were made against
git -C "$SRC" reset -q --hard "$COMMIT"
git -C "$SRC" clean -fdq
for p in "$ROOT"/patches/glfw-$TAG/*.patch; do
  git -C "$SRC" apply "$p"
done
cp "$ROOT"/glfw/src/* "$SRC/src/"
[ -f "$OUT/libnxhost.so" ] || { log "no $OUT/libnxhost.so, run scripts/host.sh first"; exit 1; }

SOURCES=(context init input monitor platform vulkan window egl_context osmesa_context
         null_init null_monitor null_window null_joystick posix_time posix_thread posix_module
         android_init android_input android_joystick android_monitor android_native_stubs android_window)
FLAGS=(-std=gnu11 -O2 -fPIC -fvisibility=hidden -Wall -D_GNU_SOURCE -D_GLFW_BUILD_DLL -D_GLFW_ANDROID -DNDEBUG
       "-D_GLFW_EGL_LIBRARY=\"$EGL_LIBRARY\"" "-D_GLFW_OPENGL_LIBRARY=\"$OPENGL_LIBRARY\""
       "-D_GLFW_GLESV2_LIBRARY=\"$GLESV2_LIBRARY\"" "-D_GLFW_GLESV1_LIBRARY=\"$GLESV1_LIBRARY\""
       -I"$SRC/include" -I"$SRC/src" -I"$ROOT/host/include")

rm -rf "$OBJ" && mkdir -p "$OBJ" "$OUT"
log "compile ${#SOURCES[@]} files"
for f in "${SOURCES[@]}"; do
  "$CC" "${FLAGS[@]}" -c "$SRC/src/$f.c" -o "$OBJ/$f.o"
done

log "link libglfw.so"
"$CC" -shared -Wl,-soname,libglfw.so -Wl,-z,noexecstack -Wl,-z,max-page-size=16384 -Wl,--no-undefined \
  -o "$OUT/libglfw.so" "$OBJ"/*.o -L"$OUT" -lnxhost -landroid -llog -ldl -lm
"$STRIP" --strip-unneeded "$OUT/libglfw.so"

# LWJGL looks every GLFW function up by name and a call through a missing one ends the process: all of them must be exported
EXPORTED=$("$NM" -D --defined-only "$OUT/libglfw.so" | awk '{print $3}' | sort -u)
EXPECTED=$(cat "$SRC/include/GLFW/glfw3.h" "$SRC/include/GLFW/glfw3native.h" | grep -o 'glfw[A-Za-z0-9]*(' | tr -d '(' | sort -u)
MISSING=$(comm -13 <(echo "$EXPORTED") <(echo "$EXPECTED") | grep -v -E '^glfw(Init|Terminate)Allocator$' || true)
if [ -n "$MISSING" ]; then
  log "not exported:"; echo "$MISSING"
  exit 1
fi
cp "$SRC/LICENSE.md" "$OUT/GLFW-LICENSE.md"
sha256sum "$OUT/libglfw.so" > "$OUT/libglfw.so.sha256"
log "$(du -h "$OUT/libglfw.so" | cut -f1) $OUT/libglfw.so, $(echo "$EXPORTED" | grep -c '^glfw') GLFW functions exported, needs libnxhost.so"
