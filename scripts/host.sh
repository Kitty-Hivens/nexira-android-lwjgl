#!/usr/bin/env bash
# Builds libnxhost.so for Android arm64: the host core that the stand-ins for GLFW and SDL, and the launcher's bridge, share.
# Usage: scripts/host.sh   (no version argument, it does not depend on a LWJGL release)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
. "$ROOT/toolchain.env"
WORK=${WORK:-$ROOT/work}
NDK=${NDK:-$WORK/ndk/android-ndk-$NDK_REV}
LLVM=$NDK/toolchains/llvm/prebuilt/linux-x86_64
CC=$LLVM/bin/aarch64-linux-android${ANDROID_API}-clang
OUT=$WORK/out
log() { echo "[$(date +%H:%M:%S)] $*"; }

[ -d "$NDK" ] || { log "no NDK at $NDK, set NDK"; exit 1; }
mkdir -p "$OUT"
"$CC" -std=gnu11 -O2 -fPIC -fvisibility=hidden -Wall -D_GNU_SOURCE -shared -Wl,-soname,libnxhost.so \
  -Wl,-z,noexecstack -Wl,-z,max-page-size=16384 -Wl,--no-undefined \
  -o "$OUT/libnxhost.so" "$ROOT/host/src/nxhost.c" -landroid
"$LLVM/bin/llvm-strip" --strip-unneeded "$OUT/libnxhost.so"
sha256sum "$OUT/libnxhost.so" > "$OUT/libnxhost.so.sha256"
log "$(du -h "$OUT/libnxhost.so" | cut -f1) $OUT/libnxhost.so, $("$LLVM/bin/llvm-nm" -D --defined-only "$OUT/libnxhost.so" | grep -c ' T nxhost') functions exported"
