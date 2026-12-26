#include "SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_NXHOST

/* The host has one surface, and the window that is shown is that surface: its size and place are the surface's whatever
 * was asked for. Any number of hidden windows may exist beside it. An application makes its GL context on one before it
 * opens the window it draws to, and such a window has a surface of its own that nobody sees.
 */

#include "../../events/SDL_keyboard_c.h"
#include "../../events/SDL_mouse_c.h"
#include "../../events/SDL_windowevents_c.h"

#include "SDL_nxhostvideo.h"

#define SURFACE_WAIT_MS 1000

static void ReleaseSurface(SDL_VideoData *video)
{
    if (video->surface) {
        ANativeWindow_release(video->surface);
        video->surface = NULL;
    }
}

/* The EGL surface dies with the native window, so it goes first. An application goes on drawing while its window has no
 * surface, as it would minimized on a desktop, and every call it makes has to land in its context: textures, buffers
 * and the state it keeps a copy of. So the context moves to an offscreen surface rather than being let go of.
 */
static void DropSurface(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_WindowData *data = window->internal;
    const EGLSurface egl_surface = data->egl_surface;

    if (egl_surface != EGL_NO_SURFACE) {
        data->egl_surface = EGL_NO_SURFACE;
        if (SDL_GL_GetCurrentWindow() == window) {
            if (window->is_destroying) {
                SDL_EGL_MakeCurrent(_this, EGL_NO_SURFACE, NULL);
            } else if (!NXHOST_GL_MakeCurrent(_this, window, SDL_GL_GetCurrentContext())) {
                SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "The context could not be kept without a surface: %s", SDL_GetError());
            }
        }
        SDL_EGL_DestroySurface(_this, egl_surface);
    }

    ReleaseSurface(_this->internal);
}

// Takes over the reference to the surface in state, whether it works out or not
static bool TakeSurface(SDL_VideoDevice *_this, SDL_Window *window, const NxHostState *state)
{
    SDL_VideoData *video = _this->internal;
    SDL_WindowData *data = window->internal;

    video->surface = state->surface;
    video->generation = state->generation;

    if (window->flags & SDL_WINDOW_OPENGL) {
        data->egl_surface = SDL_EGL_CreateSurface(_this, window, (NativeWindowType)video->surface);
        if (data->egl_surface == EGL_NO_SURFACE) {
            ReleaseSurface(video);
            return false;
        }

        if (SDL_GL_GetCurrentWindow() == window) {
            if (!NXHOST_GL_MakeCurrent(_this, window, SDL_GL_GetCurrentContext())) {
                SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "The context could not be moved to the new surface: %s", SDL_GetError());
            }
            // EGL keeps the interval with the surface, SDL with the context
            SDL_EGL_SetSwapInterval(_this, _this->egl_data->egl_swapinterval);
        }
    }
    return true;
}

static void FollowSize(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_VideoData *video = _this->internal;
    const int width = ANativeWindow_getWidth(video->surface);
    const int height = ANativeWindow_getHeight(video->surface);

    if (width > 0 && height > 0) {
        video->width = width;
        video->height = height;
    }
    SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_RESIZED, video->width, video->height);
}

/* A surface exists only while the application is on screen, and a player may look at something else while a game loads.
 * So there is no limit to this wait: the application stays here until they come back or close it.
 */
static bool WaitForSurface(SDL_VideoDevice *_this, NxHostState *state)
{
    for (;;) {
        nxhostWaitSurface(SURFACE_WAIT_MS);
        nxhostGetState(state);
        if (state->surface) {
            return true;
        }
        if (!NXHOST_DrainWithoutWindow(_this)) {
            return SDL_SetError("The application was closed before its window was shown");
        }
    }
}

static bool ShowOnSurface(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_VideoData *video = _this->internal;
    NxHostState state;

    if (video->shown) {
        return SDL_SetError("Only one window can be shown at a time");
    }

    for (;;) {
        if (!WaitForSurface(_this, &state)) {
            return false;
        }
        if (TakeSurface(_this, window, &state)) {
            break;
        }

        // The system may take a surface back before it could be used, and then the next one is waited for
        nxhostGetState(&state);
        if (state.surface) {
            ANativeWindow_release(state.surface);
        }
        if (state.generation == video->generation) {
            return false;
        }
    }

    video->shown = window;
    video->width = window->w;
    video->height = window->h;
    SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_MOVED, 0, 0);
    FollowSize(_this, window);
    return true;
}

static void LeaveSurface(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_VideoData *video = _this->internal;

    if (video->shown == window) {
        DropSurface(_this, window);
        video->shown = NULL;
    }
}

// Picks up what the host did to the surface since the last look, and takes over the reference in state
void NXHOST_FollowSurface(SDL_VideoDevice *_this, const NxHostState *state)
{
    SDL_VideoData *video = _this->internal;
    SDL_Window *window = video->shown;

    if (!window || state->generation == video->generation) {
        if (state->surface) {
            ANativeWindow_release(state->surface);
        }
        return;
    }

    DropSurface(_this, window);
    video->generation = state->generation;

    if (!state->surface) {
        SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_MINIMIZED, 0, 0);
        return;
    }

    if (!TakeSurface(_this, window, state)) {
        // Most likely it is gone again already. The window stays minimized until the host hands over the next one.
        SDL_LogWarn(SDL_LOG_CATEGORY_VIDEO, "The new surface cannot be drawn to: %s", SDL_GetError());
        SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_MINIMIZED, 0, 0);
        return;
    }

    FollowSize(_this, window);
    SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_RESTORED, 0, 0);
    SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_EXPOSED, 0, 0);
}

bool NXHOST_CreateWindow(SDL_VideoDevice *_this, SDL_Window *window, SDL_PropertiesID create_props)
{
    // The window's own flags say hidden until SDL shows it, whatever was asked for
    const bool hidden = (SDL_GetNumberProperty(create_props, SDL_PROP_WINDOW_CREATE_FLAGS_NUMBER, 0) & SDL_WINDOW_HIDDEN) ||
                        SDL_GetBooleanProperty(create_props, SDL_PROP_WINDOW_CREATE_HIDDEN_BOOLEAN, false);

    window->internal = (SDL_WindowData *)SDL_calloc(1, sizeof(*window->internal));
    if (!window->internal) {
        return false;
    }

    return hidden || ShowOnSurface(_this, window);
}

void NXHOST_DestroyWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_WindowData *data = window->internal;

    if (!data) {
        return;
    }

    LeaveSurface(_this, window);
    SDL_EGL_DestroySurface(_this, data->offscreen);
    SDL_free(data);
    window->internal = NULL;
}

void NXHOST_ShowWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_VideoData *video = _this->internal;

    if (video->shown != window && !ShowOnSurface(_this, window)) {
        SDL_LogError(SDL_LOG_CATEGORY_VIDEO, "The window stays offscreen: %s", SDL_GetError());
        return;
    }
    if (video->focused) {
        SDL_SetKeyboardFocus(window);
    }
}

void NXHOST_HideWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    if (SDL_GetMouseFocus() == window) {
        SDL_SetMouseFocus(NULL);
    }
    if (SDL_GetKeyboardFocus() == window) {
        SDL_SetKeyboardFocus(NULL);
    }
    LeaveSurface(_this, window);
}

/* An application keeps the place and the size it asked for until it hears otherwise, and SDL tells it only of ones that
 * differ from the window's. So the window takes what was asked for, and then goes back to what it is.
 */
bool NXHOST_SetWindowPosition(SDL_VideoDevice *_this, SDL_Window *window)
{
    if (_this->internal->shown == window) {
        window->x = window->pending.x;
        window->y = window->pending.y;
        SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_MOVED, 0, 0);
    } else {
        SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_MOVED, window->pending.x, window->pending.y);
    }
    return true;
}

void NXHOST_SetWindowSize(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_VideoData *video = _this->internal;

    if (video->shown == window) {
        window->w = window->pending.w;
        window->h = window->pending.h;
        SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_RESIZED, video->width, video->height);
    } else {
        SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_RESIZED, window->pending.w, window->pending.h);
    }
}

SDL_FullscreenResult NXHOST_SetWindowFullscreen(SDL_VideoDevice *_this, SDL_Window *window, SDL_VideoDisplay *display, SDL_FullscreenOp fullscreen)
{
    return SDL_FULLSCREEN_SUCCEEDED;
}

bool NXHOST_SetWindowIcon(SDL_VideoDevice *_this, SDL_Window *window, SDL_Surface *icon)
{
    return true;
}

// The pointer cannot leave a window that is the whole screen
bool NXHOST_SetWindowMouseGrab(SDL_VideoDevice *_this, SDL_Window *window, bool grabbed)
{
    return true;
}

#endif // SDL_VIDEO_DRIVER_NXHOST
