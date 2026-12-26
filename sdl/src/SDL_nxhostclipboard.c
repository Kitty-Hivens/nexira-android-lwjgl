#include "SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_NXHOST

#include <stdlib.h>

#include "SDL_nxhostvideo.h"

bool NXHOST_SetClipboardText(SDL_VideoDevice *_this, const char *text)
{
    nxhostSetClipboard(text);
    return true;
}

// The core's copy comes from the C library's malloc, and SDL frees what it is given with its own
char *NXHOST_GetClipboardText(SDL_VideoDevice *_this)
{
    char *copy = nxhostCopyClipboard();
    char *text = SDL_strdup(copy ? copy : "");

    free(copy);
    return text;
}

bool NXHOST_HasClipboardText(SDL_VideoDevice *_this)
{
    char *copy = nxhostCopyClipboard();
    const bool result = copy && *copy;

    free(copy);
    return result;
}

#endif // SDL_VIDEO_DRIVER_NXHOST
