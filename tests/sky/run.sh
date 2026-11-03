#!/usr/bin/env bash
# run.sh COVERAGE T... : builds skytest with the NDK, runs the sky shader headless on the connected phone through
# libMobileGL.so, and writes sky_<T>.png frames to work/sky. Needs adb, and work/out/libMobileGL.so from scripts/mobilegl.sh.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd)
. "$ROOT/toolchain.env"
WORK=${WORK:-$ROOT/work}; NDK=${NDK:-$WORK/ndk/android-ndk-$NDK_REV}
[ -d "$NDK" ] || { echo "no NDK at $NDK: run scripts/fetch.sh first or set NDK" >&2; exit 1; }
[ -f "$WORK/out/libMobileGL.so" ] || { echo "no $WORK/out/libMobileGL.so: run scripts/mobilegl.sh first" >&2; exit 1; }
CC=$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android${ANDROID_API}-clang
CLOUD=$1; shift; mkdir -p "$WORK/sky"
"$CC" -O1 -o "$WORK/skytest" "$HERE/skytest.c" -ldl
adb shell 'mkdir -p /data/local/tmp/nxsky'
adb push "$HERE/sky.vert" "$HERE/sky.frag" "$HERE/cloud.frag" "$WORK/skytest" "$WORK/out/libMobileGL.so" /data/local/tmp/nxsky/ > /dev/null
adb shell "cd /data/local/tmp/nxsky; chmod +x skytest; ./skytest /data/local/tmp/nxsky/libMobileGL.so sky.vert sky.frag cloud.frag 1280 720 $CLOUD ${STRIPS:-16} /data/local/tmp/nxsky $*" | grep -E '^t=|^Espryt|failed|cloud target|missing|ERROR: 0:[0-9]{2}'
for t in "$@"; do
  adb pull "/data/local/tmp/nxsky/sky_$t.ppm" "$WORK/sky/" > /dev/null
  python3 - "$WORK/sky/sky_$t.ppm" <<'P'
import sys, zlib, struct
p = sys.argv[1]; d = open(p, 'rb').read().split(b'\n', 3); w, h = map(int, d[1].split()); raw = d[3]
rows = b''.join(b'\x00' + raw[y * w * 3:(y + 1) * w * 3] for y in range(h))
def ch(t, b): c = struct.pack('>I', len(b)) + t + b; return c + struct.pack('>I', zlib.crc32(t + b) & 0xffffffff)
open(p[:-4] + '.png', 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(rows, 6)) + ch(b'IEND', b''))
P
done
