#!/usr/bin/env bash
# run.sh [SECONDS] : compiles Window.java against the LWJGL jars, stages them with the Android natives and the host libraries
# in the app's external directory on the connected phone, and starts the test through the launcher's own game host (the probe
# activity's `window` scenario, which gives the test 30 seconds). JDK=url|sha256|version installs the runtime from that address
# first, for a phone that does not have one. INPUT=1 sends a tap, a key and a swipe while the pointer is free and a swipe
# once it is captured. STAGE_ONLY=1 stops before the phone is touched. Needs the debug APK installed and work/out filled by
# scripts/natives.sh, host.sh, sdl.sh, mobilegl.sh, sfpew.sh, shaderc.sh and spvc.sh.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd)
WORK=${WORK:-$ROOT/work}
VERSION=${VERSION:-3.4.3}
MODULES=(lwjgl lwjgl-sdl lwjgl-opengl lwjgl-shaderc lwjgl-spvc)
JARS=${JARS:?directory with the $VERSION jars of ${MODULES[*]}}
NATIVES=${NATIVES:-$WORK/out/$VERSION/linux/arm64}
PKG=dev.hivens.nexira
SECONDS_TO_RUN=${1:-40}
ADB=${ADB:-adb}

STAGE=$WORK/sdl-stage
rm -rf "$STAGE" && mkdir -p "$STAGE/classes"
for m in "${MODULES[@]}"; do cp "$JARS/$m-$VERSION.jar" "$STAGE/"; done
javac --release 8 -Xlint:-options -cp "$STAGE/*" -d "$STAGE/classes" "$HERE/Window.java"
(cd "$STAGE/classes" && jar cf "$STAGE/window.jar" Window*.class)
cp "$NATIVES/org/lwjgl/liblwjgl.so" "$NATIVES/org/lwjgl/opengl/liblwjgl_opengl.so" "$STAGE/"
for lib in libnxhost libSDL3 libMobileGL libSimpleFPEWrapper libshaderc libspirv-cross; do cp "$WORK/out/$lib.so" "$STAGE/"; done
[ -z "${STAGE_ONLY:-}" ] || { echo "staged in $STAGE"; exit 0; }

DEST=/sdcard/Android/data/$PKG/files/window
$ADB shell "rm -rf $DEST && mkdir -p $DEST"
$ADB push "$STAGE"/*.jar "$STAGE"/*.so "$DEST/" > /dev/null
echo "staged $(ls "$STAGE" | grep -E '\.(jar|so)$' | wc -l) files to $DEST"

$ADB shell am force-stop $PKG
$ADB logcat -c
# the value holds pipes, so it is quoted for the shell on the phone
$ADB shell "am start -n $PKG/.ProbeActivity --es host window ${JDK:+--es jdk '$JDK'}" > /dev/null
echo "started, waiting $SECONDS_TO_RUN s"
if [ -n "${INPUT:-}" ]; then
  # Each one goes out only while the game's own screen has the focus, so nothing lands on whatever else the phone shows.
  game_on_top() { $ADB shell dumpsys window | grep -q "mCurrentFocus=.*GameActivity"; }
  sleep 10
  if game_on_top; then $ADB shell input tap 1200 540; fi
  sleep 1
  if game_on_top; then $ADB shell input keyevent KEYCODE_A; fi
  sleep 1
  if game_on_top; then $ADB shell input swipe 600 500 1800 500 400; fi
  sleep 15
  if game_on_top; then $ADB shell input swipe 600 500 1800 500 400; fi
  sleep $((SECONDS_TO_RUN - 27))
else
  sleep "$SECONDS_TO_RUN"
fi
$ADB logcat -d -s NexiraProbe NexiraJvm NexiraJvm.out NexiraGame NexiraHost AndroidRuntime DEBUG | cut -c1-320
