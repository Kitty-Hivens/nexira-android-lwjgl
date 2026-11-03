#!/usr/bin/env bash
# Downloads the NDK, the LWJGL source at the tag and the libffi source, checking what can be checked.
. "$(dirname "$0")/common.sh"
mkdir -p "$DL" "$WORK/ndk"

if [ ! -d "$NDK" ]; then
  [ -f "$DL/$(basename "$NDK_URL")" ] || curl -fL --retry 5 -C - -o "$DL/$(basename "$NDK_URL")" "$NDK_URL"
  verify "$DL/$(basename "$NDK_URL")" "$NDK_SHA256"
  unzip -q "$DL/$(basename "$NDK_URL")" -d "$WORK/ndk"
fi

if [ ! -d "$SRC/.git" ]; then
  log "clone $UPSTREAM $TAG"
  git clone --depth 1 --branch "$TAG" "$UPSTREAM" "$SRC"
fi

[ -f "$DL/libffi-$LIBFFI_VERSION.tar.gz" ] || curl -fL --retry 5 -o "$DL/libffi-$LIBFFI_VERSION.tar.gz" "$LIBFFI_URL"
log "sources ready at $SRC"
