#!/usr/bin/env bash
# run.sh [SECONDS] : compiles Window.java against the LWJGL jars, stages them with the Android natives, libglfw.so,
# libMobileGL.so and libSimpleFPEWrapper.so in the app's external directory on the connected phone, and starts the window test through the
# launcher's own game host (the probe activity's `window` scenario). JDK=url|sha256|version installs the runtime from
# that address first, for a phone that does not have one. INPUT=1 sends a tap, a key and a swipe while the game is up. Needs the debug APK installed and work/out filled by
# scripts/natives.sh, scripts/host.sh, scripts/glfw.sh, scripts/mobilegl.sh and scripts/sfpew.sh.
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd)
WORK=${WORK:-$ROOT/work}
VERSION=${VERSION:-3.3.3}
JARS=${JARS:?directory with lwjgl-$VERSION.jar, lwjgl-glfw-$VERSION.jar and lwjgl-opengl-$VERSION.jar}
NATIVES=${NATIVES:-$WORK/out/$VERSION/linux/arm64}
PKG=dev.hivens.nexira
SECONDS_TO_RUN=${1:-30}
ADB=${ADB:-adb}

STAGE=$WORK/window-stage
rm -rf "$STAGE" && mkdir -p "$STAGE/classes"
javac --release 8 -Xlint:-options -cp "$JARS/lwjgl-$VERSION.jar:$JARS/lwjgl-glfw-$VERSION.jar:$JARS/lwjgl-opengl-$VERSION.jar" -d "$STAGE/classes" "$HERE/Window.java"
(cd "$STAGE/classes" && jar cf "$STAGE/window.jar" Window*.class)
cp "$JARS/lwjgl-$VERSION.jar" "$JARS/lwjgl-glfw-$VERSION.jar" "$JARS/lwjgl-opengl-$VERSION.jar" "$STAGE/"
cp "$NATIVES/org/lwjgl/liblwjgl.so" "$NATIVES/org/lwjgl/opengl/liblwjgl_opengl.so" "$STAGE/"
cp "$WORK/out/libnxhost.so" "$WORK/out/libglfw.so" "$WORK/out/libMobileGL.so" "$WORK/out/libSimpleFPEWrapper.so" "$STAGE/"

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
  # INPUT=1 sends a tap, a key and a swipe once the game is up. Each one goes out only while the game's own screen has
  # the focus, so nothing lands on whatever else the phone shows.
  game_on_top() { $ADB shell dumpsys window | grep -q "mCurrentFocus=.*GameActivity"; }
  sleep 10
  if game_on_top; then $ADB shell input tap 1200 540; fi
  sleep 1
  if game_on_top; then $ADB shell input keyevent KEYCODE_A; fi
  sleep 1
  if game_on_top; then $ADB shell input swipe 600 500 1800 500 400; fi
  sleep $((SECONDS_TO_RUN - 12))
else
  sleep "$SECONDS_TO_RUN"
fi
$ADB logcat -d -s NexiraProbe NexiraJvm NexiraJvm.out NexiraGlfw NexiraGame NexiraHost AndroidRuntime DEBUG | cut -c1-260
