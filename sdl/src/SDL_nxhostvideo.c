#include "SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_NXHOST

/* A video driver over the host core (nxhost.h): the display, the surface and the input are the host's, which hands them
 * over in the process the application runs in. SDL's own Android driver takes all of that from its SDLActivity through
 * JNI and cannot work under an application it does not own.
 */

#include "../../SDL_hints_c.h"
#include "../../events/SDL_touch_c.h"

#include "SDL_nxhostvideo.h"

static void GetDisplayMode(const NxHostState *state, SDL_DisplayMode *mode)
{
    SDL_zerop(mode);
    mode->format = SDL_PIXELFORMAT_XRGB8888;
    mode->w = state->displayWidth > 0 ? state->displayWidth : 1920;
    mode->h = state->displayHeight > 0 ? state->displayHeight : 1080;
    mode->refresh_rate = state->refreshRate > 0.0f ? state->refreshRate : 60.0f;
}

void NXHOST_FollowDisplay(SDL_VideoDevice *_this, const NxHostState *state)
{
    SDL_VideoData *video = _this->internal;
    SDL_VideoDisplay *display = _this->displays[0];
    SDL_DisplayMode mode;

    GetDisplayMode(state, &mode);
    if (mode.w == video->mode.w && mode.h == video->mode.h && mode.refresh_rate == video->mode.refresh_rate) {
        return;
    }

    // SDL ignores a new desktop mode under an exclusive fullscreen window, so it is announced once that is over
    if (display->fullscreen_active) {
        return;
    }

    video->mode = mode;
    SDL_ResetFullscreenDisplayModes(display);
    SDL_SetDesktopDisplayMode(display, &mode);
}

static bool NXHOST_GetDisplayModes(SDL_VideoDevice *_this, SDL_VideoDisplay *display)
{
    SDL_AddFullscreenDisplayMode(display, &display->desktop_mode);
    return true;
}

static bool NXHOST_VideoInit(SDL_VideoDevice *_this)
{
    SDL_VideoData *video = _this->internal;
    SDL_VideoDisplay display;
    NxHostState state;

    nxhostGetState(&state);
    if (state.surface) {
        ANativeWindow_release(state.surface);
    }

    GetDisplayMode(&state, &video->mode);

    SDL_zero(display);
    display.name = "Android Display";
    display.desktop_mode = video->mode;
    if (!SDL_AddVideoDisplay(&display, false)) {
        return false;
    }

    // The host turns fingers into a mouse itself where one is wanted, SDL doing it too would click everything twice
    SDL_SetHintWithPriority(SDL_HINT_TOUCH_MOUSE_EVENTS, "0", SDL_HINT_DEFAULT);
    SDL_AddTouch(NXHOST_TOUCH_ID, SDL_TOUCH_DEVICE_DIRECT, "Touchscreen");

    NXHOST_InitKeyboard();
    NXHOST_InitMouse();
    return true;
}

static void NXHOST_VideoQuit(SDL_VideoDevice *_this)
{
    SDL_DelTouch(NXHOST_TOUCH_ID);
}

static void NXHOST_DeleteDevice(SDL_VideoDevice *device)
{
    SDL_free(device->internal);
    SDL_free(device);
}

static SDL_VideoDevice *NXHOST_CreateDevice(void)
{
    SDL_VideoDevice *device = (SDL_VideoDevice *)SDL_calloc(1, sizeof(*device));
    if (!device) {
        return NULL;
    }

    device->internal = (SDL_VideoData *)SDL_calloc(1, sizeof(*device->internal));
    if (!device->internal) {
        SDL_free(device);
        return NULL;
    }
    device->internal->focused = true;

    // The window is the surface: a fullscreen mode changes neither the display nor the size of the window
    device->device_caps = VIDEO_DEVICE_CAPS_MODE_SWITCHING_EMULATED | VIDEO_DEVICE_CAPS_SENDS_FULLSCREEN_DIMENSIONS;

    device->VideoInit = NXHOST_VideoInit;
    device->VideoQuit = NXHOST_VideoQuit;
    device->GetDisplayModes = NXHOST_GetDisplayModes;
    device->free = NXHOST_DeleteDevice;

    device->CreateSDLWindow = NXHOST_CreateWindow;
    device->DestroyWindow = NXHOST_DestroyWindow;
    device->ShowWindow = NXHOST_ShowWindow;
    device->HideWindow = NXHOST_HideWindow;
    device->SetWindowPosition = NXHOST_SetWindowPosition;
    device->SetWindowSize = NXHOST_SetWindowSize;
    device->SetWindowFullscreen = NXHOST_SetWindowFullscreen;
    device->SetWindowIcon = NXHOST_SetWindowIcon;
    device->SetWindowMouseGrab = NXHOST_SetWindowMouseGrab;

    device->GL_LoadLibrary = NXHOST_GL_LoadLibrary;
    device->GL_UnloadLibrary = SDL_EGL_UnloadLibrary;
    device->GL_GetProcAddress = SDL_EGL_GetProcAddressInternal;
    device->GL_CreateContext = NXHOST_GL_CreateContext;
    device->GL_DestroyContext = SDL_EGL_DestroyContext;
    device->GL_MakeCurrent = NXHOST_GL_MakeCurrent;
    device->GL_SwapWindow = NXHOST_GL_SwapWindow;
    device->GL_SetSwapInterval = SDL_EGL_SetSwapInterval;
    device->GL_GetSwapInterval = SDL_EGL_GetSwapInterval;
    device->GL_GetEGLSurface = NXHOST_GL_GetEGLSurface;

    device->Vulkan_LoadLibrary = NXHOST_Vulkan_LoadLibrary;
    device->Vulkan_GetInstanceExtensions = NXHOST_Vulkan_GetInstanceExtensions;

    device->PumpEvents = NXHOST_PumpEvents;
    device->WaitEventTimeout = NXHOST_WaitEventTimeout;
    device->SendWakeupEvent = NXHOST_SendWakeupEvent;

    device->StartTextInput = NXHOST_StartTextInput;
    device->StopTextInput = NXHOST_StopTextInput;

    device->SetClipboardText = NXHOST_SetClipboardText;
    device->GetClipboardText = NXHOST_GetClipboardText;
    device->HasClipboardText = NXHOST_HasClipboardText;

    return device;
}

VideoBootStrap NXHOST_bootstrap = {
    "nxhost", "Nexira host core video driver",
    NXHOST_CreateDevice,
    NULL, // no ShowMessageBox implementation
    false
};

#endif // SDL_VIDEO_DRIVER_NXHOST
