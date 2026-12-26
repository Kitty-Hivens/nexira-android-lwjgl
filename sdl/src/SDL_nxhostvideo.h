#ifndef SDL_nxhostvideo_h_
#define SDL_nxhostvideo_h_

#include <android/native_window.h>
#include <nxhost.h>

#include "../SDL_sysvideo.h"
#include "../SDL_egl_c.h"

#define NXHOST_TOUCH_ID 1

struct SDL_VideoData
{
    SDL_Window *shown;          // the window that is the host's surface, null while no window is shown
    ANativeWindow *surface;     // held only while a window is shown, null while the host has none
    unsigned int generation;    // of the surface looked at last
    int width;                  // of the surface, kept while there is none
    int height;
    bool focused;
    SDL_DisplayMode mode;       // of the display, as the host announced it last
    int cursor_mode;            // what the host core was told last
    bool relative_mouse;
};

struct SDL_WindowData
{
    EGLSurface egl_surface;     // on the host's surface
    EGLSurface offscreen;       // what a context is current on while the window has no surface, made when it is needed
};

// Display
extern void NXHOST_FollowDisplay(SDL_VideoDevice *_this, const NxHostState *state);

// Windows and the surface
extern bool NXHOST_CreateWindow(SDL_VideoDevice *_this, SDL_Window *window, SDL_PropertiesID create_props);
extern void NXHOST_DestroyWindow(SDL_VideoDevice *_this, SDL_Window *window);
extern void NXHOST_ShowWindow(SDL_VideoDevice *_this, SDL_Window *window);
extern void NXHOST_HideWindow(SDL_VideoDevice *_this, SDL_Window *window);
extern bool NXHOST_SetWindowPosition(SDL_VideoDevice *_this, SDL_Window *window);
extern void NXHOST_SetWindowSize(SDL_VideoDevice *_this, SDL_Window *window);
extern SDL_FullscreenResult NXHOST_SetWindowFullscreen(SDL_VideoDevice *_this, SDL_Window *window, SDL_VideoDisplay *display, SDL_FullscreenOp fullscreen);
extern bool NXHOST_SetWindowIcon(SDL_VideoDevice *_this, SDL_Window *window, SDL_Surface *icon);
extern bool NXHOST_SetWindowMouseGrab(SDL_VideoDevice *_this, SDL_Window *window, bool grabbed);
extern void NXHOST_FollowSurface(SDL_VideoDevice *_this, const NxHostState *state);

// OpenGL
extern bool NXHOST_GL_LoadLibrary(SDL_VideoDevice *_this, const char *path);
extern SDL_GLContext NXHOST_GL_CreateContext(SDL_VideoDevice *_this, SDL_Window *window);
extern bool NXHOST_GL_MakeCurrent(SDL_VideoDevice *_this, SDL_Window *window, SDL_GLContext context);
extern bool NXHOST_GL_SwapWindow(SDL_VideoDevice *_this, SDL_Window *window);
extern SDL_EGLSurface NXHOST_GL_GetEGLSurface(SDL_VideoDevice *_this, SDL_Window *window);

// Vulkan, which this driver does not have
extern bool NXHOST_Vulkan_LoadLibrary(SDL_VideoDevice *_this, const char *path);
extern char const *const *NXHOST_Vulkan_GetInstanceExtensions(SDL_VideoDevice *_this, Uint32 *count);

// Events
extern void NXHOST_PumpEvents(SDL_VideoDevice *_this);
extern int NXHOST_WaitEventTimeout(SDL_VideoDevice *_this, Sint64 timeoutNS);
extern void NXHOST_SendWakeupEvent(SDL_VideoDevice *_this, SDL_Window *window);
extern bool NXHOST_DrainWithoutWindow(SDL_VideoDevice *_this);

// Keyboard and text
extern void NXHOST_InitKeyboard(void);
extern void NXHOST_SendKey(int keycode, bool down, int meta);
extern void NXHOST_SendText(Uint32 codepoint);
extern void NXHOST_FollowModifiers(int meta);
extern bool NXHOST_StartTextInput(SDL_VideoDevice *_this, SDL_Window *window, SDL_PropertiesID props);
extern bool NXHOST_StopTextInput(SDL_VideoDevice *_this, SDL_Window *window);

// Mouse
extern void NXHOST_InitMouse(void);

// Clipboard
extern bool NXHOST_SetClipboardText(SDL_VideoDevice *_this, const char *text);
extern char *NXHOST_GetClipboardText(SDL_VideoDevice *_this);
extern bool NXHOST_HasClipboardText(SDL_VideoDevice *_this);

#endif // SDL_nxhostvideo_h_
