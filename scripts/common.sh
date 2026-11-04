# Sourced by the other scripts: loads the version file for the release and fixes the work layout.
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
VERSION=${1:?usage: $(basename "$0") <lwjgl version>}
. "$ROOT/toolchain.env"
. "$ROOT/versions/$VERSION.env"
WORK=${WORK:-$ROOT/work}
DL=$WORK/dl
SRC=$WORK/lwjgl-$VERSION
NDK=${NDK:-$WORK/ndk/android-ndk-$NDK_REV}
LLVM=$NDK/toolchains/llvm/prebuilt/linux-x86_64
CC=$LLVM/bin/aarch64-linux-android${ANDROID_API}-clang
AR=$LLVM/bin/llvm-ar
STRIP=$LLVM/bin/llvm-strip
OUT=$WORK/out/$VERSION/linux/arm64
JOBS=${JOBS:-2}
# Releases before 3.3 call natives through dyncall and later ones through libffi, whose version follows the release
FFI=$WORK/libffi-$LIBFFI_VERSION-android
DYNCALL=$WORK/dyncall-android

log() { echo "[$(date +%H:%M:%S)] $*"; }

verify() {
  echo "$2  $1" | sha256sum -c --quiet - || { log "checksum mismatch: $1"; exit 1; }
}

# The JNI headers come from whatever JDK is on the host: they carry no platform code that matters here.
jni_include() {
  local home=${JAVA_HOME:-$(dirname "$(dirname "$(readlink -f "$(command -v javac)")")")}
  [ -f "$home/include/jni.h" ] || { log "no jni.h under $home/include, set JAVA_HOME"; exit 1; }
  echo "$home/include"
}
