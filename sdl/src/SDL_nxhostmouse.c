#include "SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_NXHOST

#include "../../events/SDL_mouse_c.h"

#include "SDL_nxhostvideo.h"

// What the host core calls them
enum
{
    CURSOR_NORMAL = 0,
    CURSOR_HIDDEN = 1,
    CURSOR_CAPTURED = 2
};

static void TellCursorMode(void)
{
    SDL_VideoData *video = SDL_GetVideoDevice()->internal;
    const int mode = video->relative_mouse ? CURSOR_CAPTURED : SDL_GetMouse()->cursor_visible ? CURSOR_NORMAL : CURSOR_HIDDEN;

    if (mode != video->cursor_mode) {
        video->cursor_mode = mode;
        nxhostSetCursorMode(mode);
    }
}

static bool NXHOST_ShowCursor(SDL_Cursor *cursor)
{
    TellCursorMode();
    return true;
}

static bool NXHOST_SetRelativeMouseMode(bool enabled)
{
    SDL_GetVideoDevice()->internal->relative_mouse = enabled;
    TellCursorMode();
    return true;
}

void NXHOST_InitMouse(void)
{
    SDL_Mouse *mouse = SDL_GetMouse();

    mouse->ShowCursor = NXHOST_ShowCursor;
    mouse->SetRelativeMouseMode = NXHOST_SetRelativeMouseMode;
    SDL_AddMouse(SDL_DEFAULT_MOUSE_ID, "Mouse");
    nxhostSetCursorMode(CURSOR_NORMAL);
}

#endif // SDL_VIDEO_DRIVER_NXHOST
