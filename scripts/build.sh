#!/usr/bin/env bash
# Everything a release of the natives publishes: the JNI libraries of one LWJGL release and the libraries the host adds
# to every release. Usage: scripts/build.sh <lwjgl version>
. "$(dirname "$0")/common.sh"
S=$ROOT/scripts
"$S/fetch.sh" "$VERSION"
if git -C "$SRC" cat-file -e "HEAD:modules/lwjgl/core/src/main/c/dyncall/dyncall.h" 2>/dev/null; then
  "$S/dyncall.sh"
else
  "$S/libffi.sh" "$VERSION"
fi
"$S/natives.sh" "$VERSION"
"$S/package.sh" "$VERSION"
"$S/host.sh"
"$S/glfw.sh"
"$S/sdl.sh"
"$S/mobilegl.sh"
"$S/sfpew.sh"
"$S/shaderc.sh"
"$S/spvc.sh"
"$S/openal.sh"
"$S/freetype.sh"
"$S/package-host.sh"
