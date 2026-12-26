# nexira-android-lwjgl

The native libraries of LWJGL 3 for Android (arm64, bionic) that the Nexira launcher gives to Minecraft on a phone. LWJGL's own natives for Linux arm64 are linked against glibc and do not load on Android.

## What is built

The JNI libraries LWJGL itself carries, straight from the tagged upstream source, with no patches: the generated C is committed upstream, and the scripts list the files and call the NDK compiler instead of teaching the upstream Ant build a new platform. The Java side is the unchanged LWJGL from Maven Central, so each LWJGL release needs its own build.

| Library              | Module | State                                  |
|----------------------|--------|----------------------------------------|
| `liblwjgl.so`        | core   | Loads and runs on a device (8, 17, 21) |
| `liblwjgl_opengl.so` | opengl | Built, needs a GL library at run time  |
| `liblwjgl_stb.so`    | stb    | Decodes an image on a device           |
| `liblwjgl_tinyfd.so` | tinyfd | Loads on a device                      |

| Library                  | What it is                                                                                                              | State                                                        |
|--------------------------|-------------------------------------------------------------------------------------------------------------------------|--------------------------------------------------------------|
| `libMobileGL.so`         | MobileGL: a desktop OpenGL 4.6 implementation, both the GL and the EGL library in one                                   | Creates a 4.6 core context on a device (headless), see below |
| `libSimpleFPEWrapper.so` | SimpleFPEWrapper: the fixed-function pipeline and GLSL 1.x over a core GL or GLES 3, what the game opens for GL and EGL | Built, not yet run on a device                               |
| `libnxhost.so`           | The host core: surface, display, input events, gamepads, clipboard. Knows nothing of GLFW or SDL                        | Runs on a device under libglfw                               |
| `libglfw.so`             | GLFW 3.4 with a platform of our own for Android, a thin layer over the host core, see below                             | Runs on a device, draws and takes input                      |
| `libSDL3.so`             | SDL 3.4.14 with a video driver of our own, a thin layer over the host core, see below                                   | Built, not yet run on a device                               |
| `libshaderc.so`          | Shaderc 2026.3 with glslang and SPIRV-Tools: GLSL to SPIR-V                                                             | Built, not yet run on a device                               |
| `libspirv-cross.so`      | The C API of SPIRV-Cross: SPIR-V back to GLSL                                                                           | Built, not yet run on a device                               |

`scripts/mobilegl.sh` builds it from the pinned commit of upstream (LGPL-3.0, linked dynamically so it stays replaceable). On the test phone (an Adreno 619) a headless program gets an EGL 1.5 display, a pbuffer and a 4.6 core context from it, reads back the pixel it cleared, and reports `Direct (GLES) Backend`.

MobileGL is core profile only, and everything before 1.17 draws with the fixed-function pipeline and legacy shaders. `scripts/sfpew.sh` builds SimpleFPEWrapper from its pinned commit (LGPL-3.0, linked dynamically) for that. The backend is whatever library `SFPEW_EGL` names. A context asking for the core profile gets the backend's own functions, so a modern game goes through it untouched.

## The host core

`host/` is the one place that knows what Android hands a game: the surface it draws into, the size and refresh rate of the display, keys, text, the mouse, fingers with their ids, gamepads, the clipboard and the cursor mode. It is plain C (`host/include/nxhost.h`), thread safe, and works before the game has started anything. The launcher's process posts what happens to it, and a library that stands in for GLFW or SDL takes it out and turns it into the events of its own API. A new windowing API is therefore a new thin layer and not a new path for events, and the touch controller, the gamepads and the stand-ins all read the same things.

The core is built by `scripts/host.sh` and loaded by its path before the game starts, so that the stand-ins, which depend on it by name, find it already there.

## GLFW

GLFW has no Android backend, so `scripts/glfw.sh` takes upstream GLFW at the pinned tag and adds one: the new files in `glfw/src` are copied into its `src` and `patches/glfw-3.4` registers the platform in the upstream files (a platform ID, the state macros, the platform table). The result is the real GLFW with its own event handling, input state and context code, only the layer under it is new, and that layer reads the host core. It is modelled on the null backend and differs from it in the window, the monitor, the events and the EGL surface.

There is exactly one window and it is the surface, so setting its size does nothing, the surface decides. When the surface goes away the EGL surface is destroyed and made again for the next one, and the context is made current again if it was current on the polling thread. Creating the window waits up to 15 seconds for the host to hand over a surface.

The context code opens `libSimpleFPEWrapper.so` for EGL and for desktop GL. An app cannot rely on a bare library name being found from where the game's JVM runs, so the host loads it by its absolute path first, and the later open by name finds it loaded. Android has no native context API, so a request for one is answered with EGL.

The functions of `glfw3native.h` that only exist for another platform (X11, Win32, Cocoa, Wayland, GLX, WGL) are exported and answer the way upstream does when that platform was not initialised: an error and a null, because LWJGL looks every function up by name and a call through a missing one ends the process.

Not there yet: gamepads in the joystick API (the core carries them, GLFW does not read them yet), cursor shapes, Vulkan, text input for the on-screen keyboard. LWJGL 3.4 looks up ten functions that GLFW 3.4 does not have (text preedit and a few native handles).

## SDL

Minecraft opens its window through SDL3 instead of GLFW from 26.3 on, so its stand-in is a second layer on the same core. `scripts/sdl.sh` takes upstream SDL at the pinned tag, the release LWJGL 3.4.3 is bound to, copies the video driver in `sdl/src` into its `src/video/nxhost` and applies `patches/sdl-3.4.14`, which registers the driver. The driver is called `nxhost` and is the only one in the library.

SDL has an Android driver, and it cannot be used here. It takes the surface, the input, the clipboard and the text from its own `SDLActivity`, whose methods it looks up through JNI, and the game's process has neither that class nor SDL loaded by the VM it belongs to. The tie is not the driver's alone: what SDL compiles for Android asks the activity for its hints, environment, files, locale and links too. So the library is compiled by the NDK against bionic but configured as Linux (`SDL_ANDROID_AS_LINUX` in the patch), where all of that asks nothing but the C library.

The host has one surface, and the one window that is shown is that surface: asking for another size or place changes nothing, and the application is told what they are. A second window cannot be shown. Any number of hidden ones can exist, each with an offscreen surface of its own, because the game makes its GL context on a hidden window before it opens the one it draws to. Opening the window waits for the surface as long as it takes, and closing the game ends the wait. When the surface goes away the window is minimized and the context moves to an offscreen surface, and the next surface restores the window.

The context code opens the library it is given, or `libSimpleFPEWrapper.so` when it is given none, for both EGL and OpenGL. The driver has no Vulkan and says so, so the game goes on to OpenGL.

Fingers are SDL's touch events. SDL would also make mouse events out of them, which the driver turns off by default (`SDL_TOUCH_MOUSE_EVENTS`), because the host does that itself where a mouse is wanted. The host is told when the game starts and stops taking text (`textInput` in `NxHostHandler`), and SDL passes typed text on only in between.

Not there yet: gamepads (the core carries them, SDL does not read them yet), cursor shapes, message boxes, opening links. The functions are there and report that they failed.

`scripts/shaderc.sh` and `scripts/spvc.sh` build Shaderc and SPIRV-Cross (both Apache-2.0) at the commits LWJGL 3.4.3 builds its own natives from. From 26.3 on the game puts every shader through both, whatever it draws with: Shaderc compiles it to SPIR-V, and for OpenGL SPIRV-Cross turns that back into GLSL 3.30. The third library of that set, the Vulkan Memory Allocator (`lwjgl-vma`), is used by the Vulkan renderer only and is not built. LWJGL holds no native code of its own for Shaderc, SPIRV-Cross and SDL, so one build of each serves every release.

`tests/sdl` opens a window the way the game does, draws a triangle whose shaders go through both compilers, and prints the events it gets.

## Audio and fonts

`scripts/openal.sh` builds OpenAL Soft (LGPL-2.1+, a separate replaceable library, OpenSL ES backend) and `scripts/freetype.sh` builds FreeType (FreeType License). LWJGL holds no native code of its own for these two and looks their functions up by name, so one build of each serves every release, like the host libraries. No jemalloc is built: the launcher runs LWJGL on the system allocator.

## LWJGL releases

| LWJGL | Used by Minecraft         | Calls natives through | State                              |
|-------|---------------------------|-----------------------|------------------------------------|
| 3.4.3 | 26.3, Cleanroom on 1.12.2 | libffi 3.8.0          | built                              |
| 3.4.1 | 26.1, 26.2                | libffi 3.5.0          | built                              |
| 3.3.3 | 1.20.5 to 1.21.11         | libffi 3.4.4          | built, runs Minecraft on a device  |
| 3.3.2 | 1.20.2 to 1.20.4          | libffi 3.4.4          | built                              |
| 3.3.1 | 1.19 to 1.20.1            | libffi 3.4.4          | built                              |
| 3.2.2 | 1.14.3 to 1.18.2          | dyncall               | built                              |
| 3.2.1 | 1.14 to 1.14.2, 1.14.4 on | dyncall               | built                              |
| 3.1.6 | 1.13                      | dyncall               | not built, no generated C upstream |

3.1.6 commits no generated C, so it first needs the Kotlin templates run with the toolchain of its time.

LWJGL 2 (1.12.2 and older) is not ported: its natives are bound to X11 and GLX, so those versions need a Java layer that implements the LWJGL 2 API on LWJGL 3.

## Building

Needs a Linux x86_64 host with `curl`, `unzip`, `zip`, `git`, `cmake`, `ninja`, `python3` and a JDK (only for its `jni.h`).

    scripts/build.sh 3.3.3

Everything lands under `work/out`: `lwjgl-<version>-natives-android-arm64.jar` and `nexira-host-natives-android-arm64.jar`, each with a `.sha256` file. `WORK` moves the work directory, `NDK` points at an NDK already there, `JOBS` sets the parallelism. The steps can also run on their own, see `scripts/build.sh` for the order.

## Releases

A release is a tag `lwjgl-<version>` (for example `lwjgl-3.3.3`). A later one for the same LWJGL version ends in `-r2`, `-r3` and so on, and the first stays as it was, because launchers already out hold its digests. The workflow builds it and attaches both archives and their SHA-256 files. The launcher pins the digests in its own source, with `scripts/pin-android-natives.py`.
