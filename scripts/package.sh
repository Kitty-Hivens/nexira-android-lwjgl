#!/usr/bin/env bash
# Packs the natives as a jar laid out the way LWJGL looks for them on the class path
# (linux/arm64/<module path>), with the licences of what is in it.
. "$(dirname "$0")/common.sh"
stage=$WORK/pkg/$VERSION
jar=$WORK/out/lwjgl-$VERSION-natives-android-arm64.jar
rm -rf "$stage" && mkdir -p "$stage/linux" "$stage/META-INF/licenses"
cp -r "$WORK/out/$VERSION/linux/arm64" "$stage/linux/"
cp "$SRC/LICENSE.md" "$stage/META-INF/licenses/lwjgl.txt"
tar -xzOf "$DL/libffi-$LIBFFI_VERSION.tar.gz" "libffi-$LIBFFI_VERSION/LICENSE" > "$stage/META-INF/licenses/libffi.txt"
rm -f "$jar" && (cd "$stage" && zip -qr -X -9 "$jar" .)
sha256sum "$jar" > "$jar.sha256"
log "$(du -h "$jar" | cut -f1) $jar"
cat "$jar.sha256"
