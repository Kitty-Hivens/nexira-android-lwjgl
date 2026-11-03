#!/usr/bin/env bash
# libffi for the target as a static archive: LWJGL's core library links against it, and the upstream
# build fetches a prebuilt one that is not for bionic.
. "$(dirname "$0")/common.sh"
verify "$DL/libffi-$LIBFFI_VERSION.tar.gz" "$LIBFFI_SHA256"
FFI=$WORK/libffi-android
[ -f "$FFI/lib/libffi.a" ] && { log "libffi already built"; exit 0; }
build=$WORK/libffi-build
rm -rf "$build" "$FFI" && mkdir -p "$build" "$FFI"
tar -xzf "$DL/libffi-$LIBFFI_VERSION.tar.gz" -C "$build" --strip-components=1
cd "$build"
CC=$CC AR=$AR RANLIB=$LLVM/bin/llvm-ranlib CFLAGS="-O2 -fPIC" \
  ./configure --host=aarch64-linux-android --prefix="$FFI" --disable-shared --enable-static --disable-docs \
  --disable-exec-static-tramp
make -j"$JOBS"
make install
log "libffi $LIBFFI_VERSION in $FFI"
