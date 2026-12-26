#!/usr/bin/env bash
# Packs the libraries the host adds to every LWJGL release (the host core, the stand-ins for GLFW and SDL, the GL layer, the
# shader compilers, audio and fonts) as one archive, with the licences of what is in it. The launcher unpacks it beside the
# natives of the LWJGL release.
# Usage: scripts/package-host.sh   (run the scripts of the host libraries first, scripts/build.sh has them in order)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
WORK=${WORK:-$ROOT/work}
OUT=$WORK/out
STAGE=$WORK/pkg/host
JAR=$OUT/nexira-host-natives-android-arm64.jar
log() { echo "[$(date +%H:%M:%S)] $*"; }

LIBRARIES=(libnxhost.so libglfw.so libSDL3.so libMobileGL.so libSimpleFPEWrapper.so libshaderc.so libspirv-cross.so libopenal.so libfreetype.so)
for f in "${LIBRARIES[@]}" SFPEW-COPYING.txt SFPEW-COPYING.LESSER.txt GLFW-LICENSE.md SDL-LICENSE.txt MobileGL-COPYING.txt MobileGL-COPYING.LESSER.txt \
         Shaderc-LICENSE.txt glslang-LICENSE.txt SPIRV-Tools-LICENSE.txt SPIRV-Cross-LICENSE.txt OpenAL-COPYING.txt FreeType-FTL.txt; do
  [ -f "$OUT/$f" ] || { log "no $OUT/$f, build the host libraries first"; exit 1; }
done
rm -rf "$STAGE" && mkdir -p "$STAGE/linux/arm64" "$STAGE/META-INF/licenses"
for f in "${LIBRARIES[@]}"; do cp "$OUT/$f" "$STAGE/linux/arm64/"; done
cp "$OUT/GLFW-LICENSE.md" "$STAGE/META-INF/licenses/glfw.txt"
cp "$OUT/SDL-LICENSE.txt" "$STAGE/META-INF/licenses/sdl.txt"
cp "$OUT/MobileGL-COPYING.txt" "$STAGE/META-INF/licenses/mobilegl.txt"
cp "$OUT/MobileGL-COPYING.LESSER.txt" "$STAGE/META-INF/licenses/mobilegl-lesser.txt"
cp "$OUT/SFPEW-COPYING.txt" "$STAGE/META-INF/licenses/simplefpewrapper.txt"
cp "$OUT/SFPEW-COPYING.LESSER.txt" "$STAGE/META-INF/licenses/simplefpewrapper-lesser.txt"
cp "$OUT/Shaderc-LICENSE.txt" "$STAGE/META-INF/licenses/shaderc.txt"
cp "$OUT/glslang-LICENSE.txt" "$STAGE/META-INF/licenses/glslang.txt"
cp "$OUT/SPIRV-Tools-LICENSE.txt" "$STAGE/META-INF/licenses/spirv-tools.txt"
cp "$OUT/SPIRV-Cross-LICENSE.txt" "$STAGE/META-INF/licenses/spirv-cross.txt"
cp "$OUT/OpenAL-COPYING.txt" "$STAGE/META-INF/licenses/openal-soft.txt"
cp "$OUT/FreeType-FTL.txt" "$STAGE/META-INF/licenses/freetype.txt"
cp "$ROOT/LICENSE" "$STAGE/META-INF/licenses/nexira-android-lwjgl.txt"
rm -f "$JAR" && (cd "$STAGE" && zip -qr -X -9 "$JAR" .)
sha256sum "$JAR" | awk '{print $1"  nexira-host-natives-android-arm64.jar"}' > "$JAR.sha256"
log "$(du -h "$JAR" | cut -f1) $JAR"
cat "$JAR.sha256"
