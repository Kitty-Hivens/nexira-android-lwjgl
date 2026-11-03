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
| `libnxhost.so`   | The host core: surface, display, input events, gamepads, clipboard. Knows nothing of GLFW or SDL | Runs on a device under libglfw |
| `libglfw.so`     | GLFW 3.4 with a platform of our own for Android, a thin layer over the host core, see below | Runs on a device, draws and takes input |

`scripts/mobilegl.sh` builds it from the pinned commit of upstream (LGPL-3.0, linked dynamically so it stays replaceable). On the test phone (an Adreno 619) a headless program gets an EGL 1.5 display, a pbuffer and a 4.6 core context from it, reads back the pixel it cleared, and reports `Direct (GLES) Backend`.

## The host core

`host/` is the one place that knows what Android hands a game: the surface it draws into, the size and refresh rate of the display, keys, text, the mouse, fingers with their ids, gamepads, the clipboard and the cursor mode. It is plain C (`host/include/nxhost.h`), thread safe, and works before the game has started anything. The launcher's process posts what happens to it, and a library that stands in for GLFW or SDL takes it out and turns it into the events of its own API. A new windowing API is therefore a new thin layer and not a new path for events, and the touch controller, the gamepads and the stand-ins all read the same things.

The core is built by `scripts/host.sh` and loaded by its path before the game starts, so that the stand-ins, which depend on it by name, find it already there.

## GLFW

GLFW has no Android backend, so `scripts/glfw.sh` takes upstream GLFW at the pinned tag and adds one: the new files in `glfw/src` are copied into its `src` and `patches/glfw-3.4` registers the platform in the upstream files (a platform ID, the state macros, the platform table). The result is the real GLFW with its own event handling, input state and context code, only the layer under it is new, and that layer reads the host core. It is modelled on the null backend and differs from it in the window, the monitor, the events and the EGL surface.

There is exactly one window and it is the surface, so setting its size does nothing, the surface decides. When the surface goes away the EGL surface is destroyed and made again for the next one, and the context is made current again if it was current on the polling thread. Creating the window waits up to 15 seconds for the host to hand over a surface.

The context code opens `libMobileGL.so` for EGL and for desktop GL. An app cannot rely on a bare library name being found from where the game's JVM runs, so the host loads `libMobileGL.so` by its absolute path first, and the later open by name finds it loaded. Android has no native context API, so a request for one is answered with EGL.

The functions of `glfw3native.h` that only exist for another platform (X11, Win32, Cocoa, Wayland, GLX, WGL) are exported and answer the way upstream does when that platform was not initialised: an error and a null, because LWJGL looks every function up by name and a call through a missing one ends the process.

Not there yet: gamepads in the joystick API (the core carries them, GLFW does not read them yet), cursor shapes, Vulkan, text input for the on-screen keyboard. LWJGL 3.4 looks up ten functions that GLFW 3.4 does not have (text preedit and a few native handles), and since 26.3 Minecraft uses SDL instead of GLFW, so its stand-in is a second layer on this core.

Not built yet, and not in the upstream source either, since upstream downloads them prebuilt: `libopenal.so` (OpenAL Soft), `libjemalloc.so`, `libfreetype.so`.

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
    scripts/host.sh
    scripts/glfw.sh

The result is `work/out/lwjgl-<version>-natives-android-arm64.jar` (and `work/out/libglfw.so`), laid out as `linux/arm64/<module path>` the way LWJGL looks for natives on the class path, with the licences of what is inside. `WORK` moves the work directory, `NDK` points at an NDK that is already unpacked, `JOBS` sets the parallelism.

liburing is left out: an app cannot use io_uring and nothing in Minecraft calls it. `libffi` is built here because the one the upstream build fetches is not for bionic.

## Licences

The scripts are BSD 3-Clause, the licence of LWJGL. The archive carries the LWJGL and libffi licences in `META-INF/licenses`. OpenAL Soft will be LGPL and is linked dynamically so it can be replaced.
