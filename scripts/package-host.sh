#!/usr/bin/env bash
# Packs the libraries the host adds to every LWJGL release (the host core, the stand-in for GLFW, the GL layer) as one
# archive, with the licences of what is in it. The launcher unpacks it beside the natives of the LWJGL release.
# Usage: scripts/package-host.sh   (run scripts/host.sh, glfw.sh and mobilegl.sh first)
set -euo pipefail
ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
WORK=${WORK:-$ROOT/work}
OUT=$WORK/out
STAGE=$WORK/pkg/host
JAR=$OUT/nexira-host-natives-android-arm64.jar
log() { echo "[$(date +%H:%M:%S)] $*"; }

for f in libnxhost.so libglfw.so libMobileGL.so GLFW-LICENSE.md MobileGL-COPYING.txt MobileGL-COPYING.LESSER.txt; do
  [ -f "$OUT/$f" ] || { log "no $OUT/$f, build the host libraries first"; exit 1; }
done
rm -rf "$STAGE" && mkdir -p "$STAGE/linux/arm64" "$STAGE/META-INF/licenses"
cp "$OUT/libnxhost.so" "$OUT/libglfw.so" "$OUT/libMobileGL.so" "$STAGE/linux/arm64/"
cp "$OUT/GLFW-LICENSE.md" "$STAGE/META-INF/licenses/glfw.txt"
cp "$OUT/MobileGL-COPYING.txt" "$STAGE/META-INF/licenses/mobilegl.txt"
cp "$OUT/MobileGL-COPYING.LESSER.txt" "$STAGE/META-INF/licenses/mobilegl-lesser.txt"
cp "$ROOT/LICENSE" "$STAGE/META-INF/licenses/nexira-android-lwjgl.txt"
rm -f "$JAR" && (cd "$STAGE" && zip -qr -X -9 "$JAR" .)
sha256sum "$JAR" | awk '{print $1"  nexira-host-natives-android-arm64.jar"}' > "$JAR.sha256"
log "$(du -h "$JAR" | cut -f1) $JAR"
cat "$JAR.sha256"
