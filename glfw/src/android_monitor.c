#include "internal.h"

#include <stdlib.h>
#include <string.h>

// The display as the host announced it, with a fallback while it has not
//
static void getDisplay(int* width, int* height, float* refreshRate, float* densityDpi)
{
    _GLFWhostState state;

    _glfwHostGetState(&state);
    if (state.surface)
        ANativeWindow_release(state.surface);

    *width = state.displayWidth > 0 ? state.displayWidth : 1920;
    *height = state.displayHeight > 0 ? state.displayHeight : 1080;
    *refreshRate = state.refreshRate > 0.f ? state.refreshRate : 60.f;
    *densityDpi = state.densityDpi > 0.f ? state.densityDpi : 160.f;
}

static GLFWvidmode getVideoMode(void)
{
    GLFWvidmode mode;
    int width, height;
    float refreshRate, densityDpi;

    getDisplay(&width, &height, &refreshRate, &densityDpi);

    mode.width = width;
    mode.height = height;
    mode.redBits = 8;
    mode.greenBits = 8;
    mode.blueBits = 8;
    mode.refreshRate = (int) (refreshRate + 0.5f);
    return mode;
}

//////////////////////////////////////////////////////////////////////////
//////                       GLFW internal API                      //////
//////////////////////////////////////////////////////////////////////////

void _glfwPollMonitorsAndroid(void)
{
    int width, height;
    float refreshRate, densityDpi;
    _GLFWmonitor* monitor;

    getDisplay(&width, &height, &refreshRate, &densityDpi);

    monitor = _glfwAllocMonitor("Android Display",
                                (int) (width * 25.4f / densityDpi),
                                (int) (height * 25.4f / densityDpi));
    _glfwInputMonitor(monitor, GLFW_CONNECTED, _GLFW_INSERT_FIRST);
}

//////////////////////////////////////////////////////////////////////////
//////                       GLFW platform API                      //////
//////////////////////////////////////////////////////////////////////////

void _glfwFreeMonitorAndroid(_GLFWmonitor* monitor)
{
}

void _glfwGetMonitorPosAndroid(_GLFWmonitor* monitor, int* xpos, int* ypos)
{
    if (xpos)
        *xpos = 0;
    if (ypos)
        *ypos = 0;
}

void _glfwGetMonitorContentScaleAndroid(_GLFWmonitor* monitor, float* xscale, float* yscale)
{
    // The game sees pixels and the size of a pixel is what the density says, 1.0 stays honest here
    if (xscale)
        *xscale = 1.f;
    if (yscale)
        *yscale = 1.f;
}

void _glfwGetMonitorWorkareaAndroid(_GLFWmonitor* monitor,
                                    int* xpos, int* ypos,
                                    int* width, int* height)
{
    const GLFWvidmode mode = getVideoMode();

    if (xpos)
        *xpos = 0;
    if (ypos)
        *ypos = 0;
    if (width)
        *width = mode.width;
    if (height)
        *height = mode.height;
}

GLFWvidmode* _glfwGetVideoModesAndroid(_GLFWmonitor* monitor, int* found)
{
    GLFWvidmode* mode = _glfw_calloc(1, sizeof(GLFWvidmode));
    *mode = getVideoMode();
    *found = 1;
    return mode;
}

GLFWbool _glfwGetVideoModeAndroid(_GLFWmonitor* monitor, GLFWvidmode* mode)
{
    *mode = getVideoMode();
    return GLFW_TRUE;
}

GLFWbool _glfwGetGammaRampAndroid(_GLFWmonitor* monitor, GLFWgammaramp* ramp)
{
    return GLFW_FALSE;
}

void _glfwSetGammaRampAndroid(_GLFWmonitor* monitor, const GLFWgammaramp* ramp)
{
}
