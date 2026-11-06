#!/usr/bin/env bash
# Packs the libraries the host adds to every LWJGL release (the host core, the stand-in for GLFW, the GL layer, audio and fonts) as one
# archive, with the licences of what is in it. The launcher unpacks it beside the natives of the LWJGL release.
# Usage: scripts/package-host.sh   (run scripts/host.sh, glfw.sh, mobilegl.sh, sfpew.sh, openal.sh and freetype.sh first)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
WORK=${WORK:-$ROOT/work}
OUT=$WORK/out
STAGE=$WORK/pkg/host
JAR=$OUT/nexira-host-natives-android-arm64.jar
log() { echo "[$(date +%H:%M:%S)] $*"; }

for f in libnxhost.so libglfw.so libMobileGL.so libSimpleFPEWrapper.so SFPEW-COPYING.txt SFPEW-COPYING.LESSER.txt libopenal.so libfreetype.so GLFW-LICENSE.md MobileGL-COPYING.txt MobileGL-COPYING.LESSER.txt OpenAL-COPYING.txt FreeType-FTL.txt; do
  [ -f "$OUT/$f" ] || { log "no $OUT/$f, build the host libraries first"; exit 1; }
done
rm -rf "$STAGE" && mkdir -p "$STAGE/linux/arm64" "$STAGE/META-INF/licenses"
cp "$OUT/libnxhost.so" "$OUT/libglfw.so" "$OUT/libMobileGL.so" "$OUT/libSimpleFPEWrapper.so" "$OUT/libopenal.so" "$OUT/libfreetype.so" "$STAGE/linux/arm64/"
cp "$OUT/GLFW-LICENSE.md" "$STAGE/META-INF/licenses/glfw.txt"
cp "$OUT/MobileGL-COPYING.txt" "$STAGE/META-INF/licenses/mobilegl.txt"
cp "$OUT/MobileGL-COPYING.LESSER.txt" "$STAGE/META-INF/licenses/mobilegl-lesser.txt"
cp "$OUT/SFPEW-COPYING.txt" "$STAGE/META-INF/licenses/simplefpewrapper.txt"
cp "$OUT/SFPEW-COPYING.LESSER.txt" "$STAGE/META-INF/licenses/simplefpewrapper-lesser.txt"
cp "$OUT/OpenAL-COPYING.txt" "$STAGE/META-INF/licenses/openal-soft.txt"
cp "$OUT/FreeType-FTL.txt" "$STAGE/META-INF/licenses/freetype.txt"
cp "$ROOT/LICENSE" "$STAGE/META-INF/licenses/nexira-android-lwjgl.txt"
rm -f "$JAR" && (cd "$STAGE" && zip -qr -X -9 "$JAR" .)
sha256sum "$JAR" | awk '{print $1"  nexira-host-natives-android-arm64.jar"}' > "$JAR.sha256"
log "$(du -h "$JAR" | cut -f1) $JAR"
cat "$JAR.sha256"
