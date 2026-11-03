# nexira-android-lwjgl

The native libraries of LWJGL 3 for Android (arm64, bionic) that the Nexira launcher gives to Minecraft on a phone. LWJGL's own natives for Linux arm64 are linked against glibc and do not load on Android.

## What is built

The JNI libraries LWJGL itself carries, straight from the tagged upstream source, with no patches: the generated C is committed upstream, and the scripts list the files and call the NDK compiler instead of teaching the upstream Ant build a new platform. The Java side is the unchanged LWJGL from Maven Central, so each LWJGL release needs its own build.

| Library             | Module  | State                                    |
|---------------------|---------|------------------------------------------|
| `liblwjgl.so`       | core    | Loads and runs on a device (8, 17, 21)   |
| `liblwjgl_opengl.so`| opengl  | Built, needs a GL library at run time    |
| `liblwjgl_stb.so`   | stb     | Decodes an image on a device             |
| `liblwjgl_tinyfd.so`| tinyfd  | Loads on a device                        |

| Library          | What it is                                                                             | State                          |
|------------------|----------------------------------------------------------------------------------------|--------------------------------|
| `libMobileGL.so` | MobileGL: a desktop OpenGL 4.6 implementation, both the GL and the EGL library in one  | Creates a 4.6 core context on a device (headless), see below |

`scripts/mobilegl.sh` builds it from the pinned commit of upstream (LGPL-3.0, linked dynamically so it stays replaceable). On the test phone (an Adreno 619) a headless program gets an EGL 1.5 display, a pbuffer and a 4.6 core context from it, reads back the pixel it cleared, and reports `Direct (GLES) Backend`.

Not built yet, and not in the upstream source either, since upstream downloads them prebuilt: `libglfw.so` (GLFW has no Android port, so this one is our own implementation over EGL and Android input), `libopenal.so` (OpenAL Soft), `libjemalloc.so`, `libfreetype.so`.

| LWJGL | Used by Minecraft | State       |
|-------|-------------------|-------------|
| 3.3.3 | 1.21.x            | built       |
| 3.3.1 | 1.20.x            | not yet     |
| 3.2.2 | 1.13 to 1.16.5    | not yet     |

LWJGL 2 (1.12.2 and older) is not ported: its natives are bound to X11 and GLX, so those versions need a Java layer that implements the LWJGL 2 API on LWJGL 3.

## Building

Needs a Linux x86_64 host with `curl`, `unzip`, `zip`, `git` and a JDK (only for its `jni.h`).

    scripts/fetch.sh 3.3.3
    scripts/libffi.sh 3.3.3
    scripts/natives.sh 3.3.3
    scripts/package.sh 3.3.3

The result is `work/out/lwjgl-<version>-natives-android-arm64.jar`, laid out as `linux/arm64/<module path>` the way LWJGL looks for natives on the class path, with the licences of what is inside. `WORK` moves the work directory, `NDK` points at an NDK that is already unpacked, `JOBS` sets the parallelism.

liburing is left out: an app cannot use io_uring and nothing in Minecraft calls it. `libffi` is built here because the one the upstream build fetches is not for bionic.

## Licences

The scripts are BSD 3-Clause, the licence of LWJGL. The archive carries the LWJGL and libffi licences in `META-INF/licenses`. OpenAL Soft will be LGPL and is linked dynamically so it can be replaced.
