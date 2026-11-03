#include "internal.h"

// LWJGL looks up every function of glfw3native.h in the library and a call through a missing one ends the process.
// These answer the way upstream does on a platform that was not initialised: an error and a null.

GLFWAPI const char* glfwGetWin32Adapter(GLFWmonitor* monitor)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "Win32: Platform not initialized");
    return NULL;
}

GLFWAPI const char* glfwGetWin32Monitor(GLFWmonitor* monitor)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "Win32: Platform not initialized");
    return NULL;
}

GLFWAPI void* glfwGetWin32Window(GLFWwindow* window)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "Win32: Platform not initialized");
    return NULL;
}

GLFWAPI void* glfwGetWGLContext(GLFWwindow* window)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "WGL: Platform not initialized");
    return NULL;
}

GLFWAPI unsigned int glfwGetCocoaMonitor(GLFWmonitor* monitor)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(0);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "Cocoa: Platform not initialized");
    return 0;
}

GLFWAPI void* glfwGetCocoaWindow(GLFWwindow* window)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "Cocoa: Platform not initialized");
    return NULL;
}

GLFWAPI void* glfwGetCocoaView(GLFWwindow* window)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "Cocoa: Platform not initialized");
    return NULL;
}

GLFWAPI void* glfwGetNSGLContext(GLFWwindow* window)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "NSGL: Platform not initialized");
    return NULL;
}

GLFWAPI void* glfwGetX11Display(void)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "X11: Platform not initialized");
    return NULL;
}

GLFWAPI unsigned long glfwGetX11Adapter(GLFWmonitor* monitor)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(0);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "X11: Platform not initialized");
    return 0;
}

GLFWAPI unsigned long glfwGetX11Monitor(GLFWmonitor* monitor)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(0);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "X11: Platform not initialized");
    return 0;
}

GLFWAPI unsigned long glfwGetX11Window(GLFWwindow* window)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(0);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "X11: Platform not initialized");
    return 0;
}

GLFWAPI void glfwSetX11SelectionString(const char* string)
{
    _GLFW_REQUIRE_INIT();
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "X11: Platform not initialized");
}

GLFWAPI const char* glfwGetX11SelectionString(void)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "X11: Platform not initialized");
    return NULL;
}

GLFWAPI void* glfwGetGLXContext(GLFWwindow* window)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "GLX: Platform not initialized");
    return NULL;
}

GLFWAPI unsigned long glfwGetGLXWindow(GLFWwindow* window)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(0);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "GLX: Platform not initialized");
    return 0;
}

GLFWAPI void* glfwGetWaylandDisplay(void)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "Wayland: Platform not initialized");
    return NULL;
}

GLFWAPI void* glfwGetWaylandMonitor(GLFWmonitor* monitor)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "Wayland: Platform not initialized");
    return NULL;
}

GLFWAPI void* glfwGetWaylandWindow(GLFWwindow* window)
{
    _GLFW_REQUIRE_INIT_OR_RETURN(NULL);
    _glfwInputError(GLFW_PLATFORM_UNAVAILABLE, "Wayland: Platform not initialized");
    return NULL;
}
