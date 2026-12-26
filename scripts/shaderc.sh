#!/usr/bin/env bash
# Builds libshaderc.so for Android arm64, with glslang and SPIRV-Tools inside. LWJGL holds no native code of its own for
# this module and looks the functions up by name, so one build serves every LWJGL release. It looks for the C interfaces of
# glslang and SPIRV-Tools in the same library, so they are exported with it.
# Usage: scripts/shaderc.sh   (no version argument, the pin is versions/shaderc.env)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
. "$ROOT/toolchain.env"
. "$ROOT/versions/shaderc.env"
WORK=${WORK:-$ROOT/work}
NDK=${NDK:-$WORK/ndk/android-ndk-$NDK_REV}
LLVM=$NDK/toolchains/llvm/prebuilt/linux-x86_64
SRC=$WORK/shaderc
BUILD=$WORK/shaderc-build
OUT=$WORK/out
JOBS=${JOBS:-2}
log() { echo "[$(date +%H:%M:%S)] $*"; }

[ -d "$NDK" ] || { log "no NDK at $NDK, set NDK"; exit 1; }
[ -d "$SRC/.git" ] || git clone -q --depth 1 --branch "$TAG" "$UPSTREAM" "$SRC"
[ "$(git -C "$SRC" rev-parse HEAD)" = "$COMMIT" ] || { log "$SRC is not at $COMMIT"; exit 1; }

# Always start from the pinned tree so the patches apply to what they were made against
git -C "$SRC" reset -q --hard "$COMMIT"
for p in "$ROOT"/patches/shaderc/*.patch; do
  git -C "$SRC" apply "$p"
done

# utils/git-sync-deps would also fetch what only the tests need
dependency() {
  local dir=$SRC/third_party/$1 url=https://github.com/KhronosGroup/$2.git rev
  rev=$(awk -F"'" -v key="$3" '$2 == key { print $4 }' "$SRC/DEPS")
  [ -n "$rev" ] || { log "no $3 in $SRC/DEPS"; exit 1; }
  [ -d "$dir/.git" ] || git init -q "$dir"
  if [ "$(git -C "$dir" rev-parse -q --verify HEAD || true)" != "$rev" ]; then
    git -C "$dir" fetch -q --depth 1 "$url" "$rev"
    git -C "$dir" checkout -q "$rev"
  fi
}
dependency glslang glslang glslang_revision
dependency spirv-headers SPIRV-Headers spirv_headers_revision
dependency spirv-tools SPIRV-Tools spirv_tools_revision

cmake -S "$SRC" -B "$BUILD" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-$ANDROID_API \
  -DANDROID_STL=c++_static -DCMAKE_BUILD_TYPE=Release -DCMAKE_SHARED_LINKER_FLAGS="-Wl,-z,max-page-size=16384" \
  -DSHADERC_SKIP_TESTS=ON -DSHADERC_SKIP_EXAMPLES=ON -DSHADERC_SKIP_EXECUTABLES=ON \
  -DSHADERC_SKIP_COPYRIGHT_CHECK=ON -DSHADERC_ENABLE_WERROR_COMPILE=OFF -DSPIRV_WERROR=OFF
ninja -C "$BUILD" -j "$JOBS" libshaderc/libshaderc_shared.so

mkdir -p "$OUT"
"$LLVM/bin/llvm-strip" --strip-unneeded -o "$OUT/libshaderc.so" "$BUILD/libshaderc/libshaderc_shared.so"

EXPORTED=$("$LLVM/bin/llvm-nm" -D --defined-only "$OUT/libshaderc.so" | awk '{print $3}' | sort -u)
EXPECTED=$(cat "$SRC/libshaderc/include/shaderc/shaderc.h" "$SRC/third_party/glslang/glslang/Include/glslang_c_interface.h" \
  "$SRC/third_party/glslang/glslang/Public/resource_limits_c.h" "$SRC/third_party/spirv-tools/include/spirv-tools/libspirv.h" |
  grep -vE '^ *(//|#)' | grep -oE '\b(shaderc_|glslang_|spv[A-Z])[A-Za-z0-9_]+ *\(' | tr -d ' (' | sort -u)
MISSING=$(comm -13 <(echo "$EXPORTED") <(echo "$EXPECTED"))
if [ -n "$MISSING" ]; then
  log "not exported:"; echo "$MISSING"
  exit 1
fi
cp "$SRC/LICENSE" "$OUT/Shaderc-LICENSE.txt"
cp "$SRC/third_party/glslang/LICENSE.txt" "$OUT/glslang-LICENSE.txt"
cp "$SRC/third_party/spirv-tools/LICENSE" "$OUT/SPIRV-Tools-LICENSE.txt"
sha256sum "$OUT/libshaderc.so" > "$OUT/libshaderc.so.sha256"
log "$(du -h "$OUT/libshaderc.so" | cut -f1) $OUT/libshaderc.so"
