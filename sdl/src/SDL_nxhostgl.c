#include "SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_NXHOST

#include "SDL_nxhostvideo.h"

bool NXHOST_GL_LoadLibrary(SDL_VideoDevice *_this, const char *path)
{
    if (!SDL_EGL_LoadLibrary(_this, path, EGL_DEFAULT_DISPLAY, 0)) {
        return false;
    }

    // SDL compares the path of a later call with this one, and the EGL code has left its default name there
    if (path) {
        SDL_strlcpy(_this->gl_config.driver_path, path, sizeof(_this->gl_config.driver_path));
    }

    // One context goes between the shown window, the hidden ones and the offscreen surfaces, so one config serves all
    _this->egl_data->egl_surfacetype = EGL_WINDOW_BIT | EGL_PBUFFER_BIT;
    return true;
}

SDL_EGLSurface NXHOST_GL_GetEGLSurface(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_WindowData *data = window->internal;

    if (data->egl_surface != EGL_NO_SURFACE) {
        return data->egl_surface;
    }

    if (data->offscreen == EGL_NO_SURFACE) {
        // A hidden window may be drawn to, one that lost its surface only has to keep the context current
        const bool shown = (_this->internal->shown == window);

        data->offscreen = SDL_EGL_CreateOffscreenSurface(_this, shown ? 1 : window->w, shown ? 1 : window->h);
        if (data->offscreen == EGL_NO_SURFACE) {
            SDL_EGL_SetError("Could not create an offscreen surface", "eglCreatePbufferSurface");
        }
    }
    return data->offscreen;
}

SDL_GLContext NXHOST_GL_CreateContext(SDL_VideoDevice *_this, SDL_Window *window)
{
    const EGLSurface surface = NXHOST_GL_GetEGLSurface(_this, window);

    return surface != EGL_NO_SURFACE ? SDL_EGL_CreateContext(_this, surface) : NULL;
}

bool NXHOST_GL_MakeCurrent(SDL_VideoDevice *_this, SDL_Window *window, SDL_GLContext context)
{
    EGLSurface surface = EGL_NO_SURFACE;

    if (window) {
        surface = NXHOST_GL_GetEGLSurface(_this, window);
        if (surface == EGL_NO_SURFACE) {
            return false;
        }
    }
    return SDL_EGL_MakeCurrent(_this, surface, context);
}

bool NXHOST_GL_SwapWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    return SDL_EGL_SwapBuffers(_this, NXHOST_GL_GetEGLSurface(_this, window));
}

#endif // SDL_VIDEO_DRIVER_NXHOST
