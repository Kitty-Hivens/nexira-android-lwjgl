#include "SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_NXHOST

// SDL calls the extension query without asking whether the driver has one, so it is here to answer that there are none

#include "SDL_nxhostvideo.h"

bool NXHOST_Vulkan_LoadLibrary(SDL_VideoDevice *_this, const char *path)
{
    return SDL_SetError("The nxhost video driver has no Vulkan support");
}

char const *const *NXHOST_Vulkan_GetInstanceExtensions(SDL_VideoDevice *_this, Uint32 *count)
{
    if (count) {
        *count = 0;
    }
    SDL_SetError("The nxhost video driver has no Vulkan support");
    return NULL;
}

#endif // SDL_VIDEO_DRIVER_NXHOST
