#!/usr/bin/env bash
# Builds the JNI libraries LWJGL itself carries, for Android arm64, straight from the tagged source.
# The generated C is committed upstream, so no Kotlin templates are compiled, and nothing is patched:
# the upstream Ant build is for hosts with a gcc, and listing the files is shorter than teaching it the NDK.
. "$(dirname "$0")/common.sh"
M=$SRC/modules/lwjgl
JNI=$(jni_include)
mkdir -p "$OUT"

COMMON=(-std=gnu11 -O2 -fPIC -pthread -DNDEBUG -DLWJGL_LINUX -DLWJGL_arm64 -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=0 -D_GNU_SOURCE
        -D_FILE_OFFSET_BITS=64 -I"$JNI" -I"$JNI/linux" -I"$M/core/src/main/c" -I"$M/core/src/main/c/linux")
LINK=(-shared -Wl,-z,noexecstack -Wl,-z,max-page-size=16384 -Wl,--no-undefined)

# build NAME OUTDIR-IN-JAR CFLAGS... -- SOURCES... -- LDFLAGS...
build() {
  local name=$1 dest=$2; shift 2
  local cflags=() sources=() ldflags=() part=cflags
  for a in "$@"; do
    if [ "$a" = -- ]; then
      case $part in cflags) part=sources ;; sources) part=ldflags ;; esac
      continue
    fi
    case $part in cflags) cflags+=("$a") ;; sources) sources+=("$a") ;; ldflags) ldflags+=("$a") ;; esac
  done
  local objs=$WORK/obj/$VERSION/$name
  rm -rf "$objs" && mkdir -p "$objs" "$OUT/$dest"
  log "compile $name (${#sources[@]} files)"
  for f in "${sources[@]}"; do
    "$CC" "${COMMON[@]}" "${cflags[@]}" -c "$f" -o "$objs/$(basename "$f" .c).o"
  done
  log "link lib$name.so"
  "$CC" "${LINK[@]}" -o "$OUT/$dest/lib$name.so" "$objs"/*.o "${ldflags[@]}"
  "$STRIP" --strip-unneeded "$OUT/$dest/lib$name.so"
}

shopt -s nullglob
# Without the memcpy wrapper some releases name: it picks a glibc symbol version and bionic has none
VS=$WORK/obj/$VERSION/version.script
mkdir -p "$WORK/obj/$VERSION"
grep -v __wrap_memcpy "$SRC/config/linux/version.script" > "$VS"

# core: LWJGL's own natives plus what it calls natives through. liburing is left out (io_uring is not available to an app).
CORE=("$M"/core/src/main/c/*.c "$M"/core/src/generated/c/*.c)
for f in "$M"/core/src/generated/c/linux/*.c; do
  case $f in *liburing*) ;; *) CORE+=("$f") ;; esac
done
# Some releases wrap functions bionic gained after the API level built for
COMPAT=(-include "$ROOT/scripts/compat/bionic_uio.h" -I"$ROOT/scripts/compat/x11")
if [ -d "$M/core/src/main/c/dyncall" ]; then
  [ -f "$DYNCALL/libdyncall_s.a" ] || { log "no dyncall at $DYNCALL, run scripts/dyncall.sh first"; exit 1; }
  build lwjgl org/lwjgl "${COMPAT[@]}" -I"$M/core/src/main/c/dyncall" -- "${CORE[@]}" "$ROOT/scripts/compat/dl_library_path.c" -- \
    -Wl,--version-script,"$VS" "$DYNCALL/libdyncallback_s.a" "$DYNCALL/libdyncall_s.a" "$DYNCALL/libdynload_s.a" -ldl -llog
else
  [ -f "$FFI/lib/libffi.a" ] || { log "no libffi at $FFI, run scripts/libffi.sh first"; exit 1; }
  build lwjgl org/lwjgl "${COMPAT[@]}" -I"$M/core/src/main/c/libffi" -I"$M/core/src/main/c/libffi/aarch64" -- "${CORE[@]}" -- \
    -Wl,--version-script,"$VS" "$FFI/lib/libffi.a" -ldl -llog
fi

GL=()
for f in "$M"/opengl/src/generated/c/*.c; do
  case $f in *_WGL.c) ;; *) GL+=("$f") ;; esac
done
build lwjgl_opengl org/lwjgl/opengl -I"$M/opengl/src/main/c" -- "${GL[@]}" -- \
  -Wl,--version-script,"$VS" -ldl

build lwjgl_stb org/lwjgl/stb -isystem"$M/stb/src/main/c" -- "$M"/stb/src/generated/c/*.c -- \
  -Wl,--version-script,"$VS" -lm

build lwjgl_tinyfd org/lwjgl/tinyfd -I"$M/tinyfd/src/main/c" -- "$M"/tinyfd/src/main/c/*.c "$M"/tinyfd/src/generated/c/*.c -- \
  -Wl,--version-script,"$VS"

log "natives in $OUT"
