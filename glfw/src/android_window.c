#include "internal.h"

#include <stdlib.h>
#include <string.h>

#define SURFACE_WAIT_MS 1000
#define DRAIN_BATCH     256

// How long a poll waits for the host while the window has no surface: a game keeps drawing in the background, and
// nothing it draws is seen until the player comes back
#define ICONIFIED_POLL_WAIT 0.05

// Not in GLFW's EGL subset
#define EGL_HEIGHT 0x3056
#define EGL_WIDTH  0x3057

typedef EGLSurface (APIENTRY * PFN_eglCreatePbufferSurface)(EGLDisplay,EGLConfig,const EGLint*);

static void acquireMonitor(_GLFWwindow* window)
{
    _glfwInputMonitorWindow(window->monitor, window);
}

static void releaseMonitor(_GLFWwindow* window)
{
    if (window->monitor->window != window)
        return;

    _glfwInputMonitorWindow(window->monitor, NULL);
}

static GLFWbool createEGLSurface(_GLFWwindow* window)
{
    EGLint attribs[3];
    int index = 0;

    if (!window->doublebuffer)
    {
        attribs[index++] = EGL_RENDER_BUFFER;
        attribs[index++] = EGL_SINGLE_BUFFER;
    }
    attribs[index] = EGL_NONE;

    window->context.egl.surface =
        eglCreateWindowSurface(_glfw.egl.display,
                               window->context.egl.config,
                               (EGLNativeWindowType) _glfw.android.surface,
                               attribs);
    if (window->context.egl.surface == EGL_NO_SURFACE)
    {
        _glfwInputError(GLFW_PLATFORM_ERROR,
                        "Android: Failed to create window surface: 0x%04x",
                        (unsigned int) eglGetError());
        return GLFW_FALSE;
    }

    return GLFW_TRUE;
}

// Tells the game where the cursor is, as a move, whether or not it moved since the last one
//
void _glfwReportCursorAndroid(_GLFWwindow* window)
{
    if (window->cursorMode == GLFW_CURSOR_DISABLED)
        return;

    window->virtualCursorPosX = _glfw.android.xcursor;
    window->virtualCursorPosY = _glfw.android.ycursor;
    if (window->callbacks.cursorPos)
    {
        window->callbacks.cursorPos((GLFWwindow*) window,
                                    _glfw.android.xcursor,
                                    _glfw.android.ycursor);
    }
}

// A 1x1 surface the context stays current on while the window has none, made once and kept for the next time
//
static EGLSurface placeholderSurface(_GLFWwindow* window)
{
    static PFN_eglCreatePbufferSurface createPbuffer;
    const EGLint attribs[] = { EGL_WIDTH, 1, EGL_HEIGHT, 1, EGL_NONE };

    if (window->android.placeholder)
        return window->android.placeholder;

    if (!createPbuffer)
    {
        createPbuffer = (PFN_eglCreatePbufferSurface)
            _glfwPlatformGetModuleSymbol(_glfw.egl.handle, "eglCreatePbufferSurface");
        if (!createPbuffer)
            return EGL_NO_SURFACE;
    }

    window->android.placeholder =
        createPbuffer(_glfw.egl.display, window->context.egl.config, attribs);
    return window->android.placeholder;
}

// The EGL surface dies with the native window, so it goes first. A game goes on drawing while it has no window, as it
// would minimised on a desktop, and every call it makes then has to land in the context: textures, buffers and the
// state the game keeps a copy of. So the context moves to the placeholder rather than being let go of. Only where no
// placeholder can be made is it let go of, and then the game's view of its own state is lost until it rebuilds it.
//
static void releaseEGLSurface(_GLFWwindow* window)
{
    EGLSurface placeholder;

    if (!window->context.egl.surface)
        return;

    window->android.contextWasCurrent =
        _glfwPlatformGetTls(&_glfw.contextSlot) == window;

    if (window->android.contextWasCurrent)
    {
        placeholder = placeholderSurface(window);
        if (!placeholder ||
            !eglMakeCurrent(_glfw.egl.display, placeholder, placeholder, window->context.egl.handle))
        {
            _glfwInputError(GLFW_PLATFORM_ERROR,
                            "Android: Failed to keep the context current without a window: 0x%04x",
                            (unsigned int) eglGetError());
            eglMakeCurrent(_glfw.egl.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        }
    }

    eglDestroySurface(_glfw.egl.display, window->context.egl.surface);
    window->context.egl.surface = EGL_NO_SURFACE;
}

static void announceSize(_GLFWwindow* window)
{
    window->android.sizeUnannounced = GLFW_FALSE;
    _glfwInputFramebufferSize(window, window->android.width, window->android.height);
    _glfwInputWindowDamage(window);
    _glfwInputWindowSize(window, window->android.width, window->android.height);
}

static void followSurfaceSize(_GLFWwindow* window)
{
    int width, height;

    if (!_glfw.android.surface)
        return;

    width = ANativeWindow_getWidth(_glfw.android.surface);
    height = ANativeWindow_getHeight(_glfw.android.surface);
    if (width <= 0 || height <= 0)
        return;

    if (window->android.width != width || window->android.height != height)
    {
        window->android.width = width;
        window->android.height = height;
        announceSize(window);
    }
}

// Picks up what the host did to the surface since the last poll
//
static void applySurface(_GLFWwindow* window)
{
    _GLFWhostState state;

    nxhostGetState(&state);

    if (state.generation == _glfw.android.surfaceGeneration)
    {
        if (state.surface)
            ANativeWindow_release(state.surface);
        return;
    }

    _glfw.android.surfaceGeneration = state.generation;

    releaseEGLSurface(window);

    if (_glfw.android.surface)
        ANativeWindow_release(_glfw.android.surface);
    _glfw.android.surface = state.surface;

    if (!_glfw.android.surface)
    {
        if (!window->android.iconified)
        {
            window->android.iconified = GLFW_TRUE;
            _glfwInputWindowIconify(window, GLFW_TRUE);
        }
        return;
    }

    if (window->context.client != GLFW_NO_API &&
        window->context.source != GLFW_OSMESA_CONTEXT_API)
    {
        // A surface the system took back before it could be used cannot carry one: the window stays iconified and the
        // context where it was, and the next surface the host hands over is tried the same way
        if (!createEGLSurface(window))
            return;

        if (window->android.contextWasCurrent)
        {
            eglMakeCurrent(_glfw.egl.display,
                           window->context.egl.surface,
                           window->context.egl.surface,
                           window->context.egl.handle);
        }

        window->android.contextWasCurrent = GLFW_FALSE;
    }

    followSurfaceSize(window);

    if (window->android.iconified)
    {
        window->android.iconified = GLFW_FALSE;
        _glfwInputWindowIconify(window, GLFW_FALSE);
    }
}

static void processEvents(void)
{
    _GLFWhostEvent events[DRAIN_BATCH];
    _GLFWwindow* window = _glfw.android.window;
    int count;

    if (window)
    {
        applySurface(window);

        if (window->android.sizeUnannounced)
            announceSize(window);

        // Windows reports a warped cursor as a move on the next poll, and games written against it count on that:
        // Cleanroom skips the next two moves after letting the mouse go, one of them meant to be this one, and
        // without it a finger's first tap on a menu lands where the cursor was put instead of where the finger is.
        // The move goes out even when the cursor was already there, the usual case after a pause menu, which is why
        // this bypasses _glfwInputCursorPos and its check for an unchanged position.
        if (_glfw.android.cursorWarped)
        {
            _glfw.android.cursorWarped = GLFW_FALSE;
            _glfwReportCursorAndroid(window);
        }
    }

    do
    {
        count = nxhostDrain(events, DRAIN_BATCH);

        // With no window there is nobody to tell, what the host posted by then is dropped
        if (window)
        {
            int i;
            for (i = 0;  i < count;  i++)
                _glfwDispatchHostEventAndroid(window, &events[i]);
        }
    } while (count == DRAIN_BATCH);
}


//////////////////////////////////////////////////////////////////////////
//////                       GLFW platform API                      //////
//////////////////////////////////////////////////////////////////////////

GLFWbool _glfwCreateWindowAndroid(_GLFWwindow* window,
                                  const _GLFWwndconfig* wndconfig,
                                  const _GLFWctxconfig* ctxconfig,
                                  const _GLFWfbconfig* fbconfig)
{
    _GLFWhostState state;

    if (_glfw.android.window)
    {
        _glfwInputError(GLFW_PLATFORM_ERROR, "Android: Only one window is supported");
        return GLFW_FALSE;
    }

    // A surface exists only while the game is on screen, and a player may look at something else while a game loads.
    // So there is no limit to this wait: the game stays here until they come back or close it. What else arrives
    // before the window exists has nobody to go to, except the focus, which the window starts with.
    for (;;)
    {
        _GLFWhostEvent events[DRAIN_BATCH];
        int count, i;

        nxhostWaitSurface(SURFACE_WAIT_MS);
        nxhostGetState(&state);
        if (state.surface)
            break;

        do
        {
            count = nxhostDrain(events, DRAIN_BATCH);
            for (i = 0;  i < count;  i++)
            {
                if (events[i].type == NXHOST_EVENT_FOCUS)
                    _glfw.android.focused = events[i].a ? GLFW_TRUE : GLFW_FALSE;
                else if (events[i].type == NXHOST_EVENT_CLOSE)
                {
                    _glfwInputError(GLFW_PLATFORM_ERROR,
                                    "Android: The game was closed before it was shown");
                    return GLFW_FALSE;
                }
            }
        } while (count == DRAIN_BATCH);
    }

    if (_glfw.android.surface)
        ANativeWindow_release(_glfw.android.surface);
    _glfw.android.surface = state.surface;
    _glfw.android.surfaceGeneration = state.generation;

    window->android.width = ANativeWindow_getWidth(state.surface);
    window->android.height = ANativeWindow_getHeight(state.surface);
    if (window->android.width <= 0 || window->android.height <= 0)
    {
        window->android.width = wndconfig->width;
        window->android.height = wndconfig->height;
    }

    // The window is the surface whatever size was asked for, and a game keeps the size it asked for until it hears
    // otherwise. Its callbacks are set after this returns, so it hears on the first poll.
    window->android.sizeUnannounced =
        window->android.width != wndconfig->width || window->android.height != wndconfig->height;

    window->android.visible = wndconfig->visible || window->monitor != NULL;
    window->android.maximized = GLFW_TRUE;

    if (ctxconfig->client != GLFW_NO_API)
    {
        if (ctxconfig->source == GLFW_OSMESA_CONTEXT_API)
        {
            if (!_glfwInitOSMesa())
                return GLFW_FALSE;
            if (!_glfwCreateContextOSMesa(window, ctxconfig, fbconfig))
                return GLFW_FALSE;
        }
        else
        {
            // There is no native context API here, EGL is what answers for it
            if (!_glfwInitEGL())
                return GLFW_FALSE;
            if (!_glfwCreateContextEGL(window, ctxconfig, fbconfig))
                return GLFW_FALSE;
        }

        if (!_glfwRefreshContextAttribs(window, ctxconfig))
            return GLFW_FALSE;
    }

    _glfw.android.window = window;

    if (window->monitor)
    {
        acquireMonitor(window);

        if (wndconfig->centerCursor)
            _glfwCenterCursorInContentArea(window);
    }

    if (window->android.visible && wndconfig->focused)
        _glfwInputWindowFocus(window, _glfw.android.focused);

    return GLFW_TRUE;
}

void _glfwDestroyWindowAndroid(_GLFWwindow* window)
{
    if (window->monitor)
        releaseMonitor(window);

    if (_glfw.android.window == window)
        _glfw.android.window = NULL;

    // A warp the window did not live to report is not the next window's
    _glfw.android.cursorWarped = GLFW_FALSE;

    if (window->context.destroy)
        window->context.destroy(window);

    if (window->android.placeholder)
    {
        eglDestroySurface(_glfw.egl.display, window->android.placeholder);
        window->android.placeholder = EGL_NO_SURFACE;
    }
}

void _glfwSetWindowTitleAndroid(_GLFWwindow* window, const char* title)
{
}

void _glfwSetWindowIconAndroid(_GLFWwindow* window, int count, const GLFWimage* images)
{
}

void _glfwSetWindowMonitorAndroid(_GLFWwindow* window,
                                  _GLFWmonitor* monitor,
                                  int xpos, int ypos,
                                  int width, int height,
                                  int refreshRate)
{
    if (window->monitor == monitor)
        return;

    if (window->monitor)
        releaseMonitor(window);

    _glfwInputWindowMonitor(window, monitor);

    if (window->monitor)
        acquireMonitor(window);
}

void _glfwGetWindowPosAndroid(_GLFWwindow* window, int* xpos, int* ypos)
{
    if (xpos)
        *xpos = 0;
    if (ypos)
        *ypos = 0;
}

void _glfwSetWindowPosAndroid(_GLFWwindow* window, int xpos, int ypos)
{
}

void _glfwGetWindowSizeAndroid(_GLFWwindow* window, int* width, int* height)
{
    if (width)
        *width = window->android.width;
    if (height)
        *height = window->android.height;
}

// The window is the surface, the host decides how big that is
//
void _glfwSetWindowSizeAndroid(_GLFWwindow* window, int width, int height)
{
}

void _glfwSetWindowSizeLimitsAndroid(_GLFWwindow* window,
                                     int minwidth, int minheight,
                                     int maxwidth, int maxheight)
{
}

void _glfwSetWindowAspectRatioAndroid(_GLFWwindow* window, int n, int d)
{
}

void _glfwGetFramebufferSizeAndroid(_GLFWwindow* window, int* width, int* height)
{
    if (width)
        *width = window->android.width;
    if (height)
        *height = window->android.height;
}

void _glfwGetWindowFrameSizeAndroid(_GLFWwindow* window,
                                    int* left, int* top,
                                    int* right, int* bottom)
{
    if (left)
        *left = 0;
    if (top)
        *top = 0;
    if (right)
        *right = 0;
    if (bottom)
        *bottom = 0;
}

void _glfwGetWindowContentScaleAndroid(_GLFWwindow* window, float* xscale, float* yscale)
{
    if (xscale)
        *xscale = 1.f;
    if (yscale)
        *yscale = 1.f;
}

void _glfwIconifyWindowAndroid(_GLFWwindow* window)
{
}

void _glfwRestoreWindowAndroid(_GLFWwindow* window)
{
}

void _glfwMaximizeWindowAndroid(_GLFWwindow* window)
{
}

GLFWbool _glfwWindowMaximizedAndroid(_GLFWwindow* window)
{
    return window->android.maximized;
}

GLFWbool _glfwWindowHoveredAndroid(_GLFWwindow* window)
{
    return _glfw.android.cursorInside;
}

GLFWbool _glfwFramebufferTransparentAndroid(_GLFWwindow* window)
{
    return GLFW_FALSE;
}

void _glfwSetWindowResizableAndroid(_GLFWwindow* window, GLFWbool enabled)
{
}

void _glfwSetWindowDecoratedAndroid(_GLFWwindow* window, GLFWbool enabled)
{
}

void _glfwSetWindowFloatingAndroid(_GLFWwindow* window, GLFWbool enabled)
{
}

void _glfwSetWindowMousePassthroughAndroid(_GLFWwindow* window, GLFWbool enabled)
{
}

float _glfwGetWindowOpacityAndroid(_GLFWwindow* window)
{
    return 1.f;
}

void _glfwSetWindowOpacityAndroid(_GLFWwindow* window, float opacity)
{
}

void _glfwSetRawMouseMotionAndroid(_GLFWwindow* window, GLFWbool enabled)
{
}

GLFWbool _glfwRawMouseMotionSupportedAndroid(void)
{
    return GLFW_TRUE;
}

void _glfwShowWindowAndroid(_GLFWwindow* window)
{
    window->android.visible = GLFW_TRUE;
}

void _glfwRequestWindowAttentionAndroid(_GLFWwindow* window)
{
}

void _glfwHideWindowAndroid(_GLFWwindow* window)
{
    window->android.visible = GLFW_FALSE;
}

void _glfwFocusWindowAndroid(_GLFWwindow* window)
{
}

GLFWbool _glfwWindowFocusedAndroid(_GLFWwindow* window)
{
    return _glfw.android.focused;
}

GLFWbool _glfwWindowIconifiedAndroid(_GLFWwindow* window)
{
    return window->android.iconified;
}

GLFWbool _glfwWindowVisibleAndroid(_GLFWwindow* window)
{
    return window->android.visible;
}

void _glfwPollEventsAndroid(void)
{
    _GLFWwindow* window = _glfw.android.window;

    // A game polls once a frame. Without a surface none of its frames is seen, so each one waits a little, which keeps
    // a game left in the background from spending the battery at full speed. Anything the host posts ends the wait.
    if (window && window->android.iconified)
        nxhostWait(ICONIFIED_POLL_WAIT);

    processEvents();
}

void _glfwWaitEventsAndroid(void)
{
    nxhostWait(-1.0);
    processEvents();
}

void _glfwWaitEventsTimeoutAndroid(double timeout)
{
    nxhostWait(timeout);
    processEvents();
}

void _glfwPostEmptyEventAndroid(void)
{
    nxhostWake();
}

void _glfwGetCursorPosAndroid(_GLFWwindow* window, double* xpos, double* ypos)
{
    if (xpos)
        *xpos = _glfw.android.xcursor;
    if (ypos)
        *ypos = _glfw.android.ycursor;
}

void _glfwSetCursorPosAndroid(_GLFWwindow* window, double x, double y)
{
    _glfw.android.xcursor = x;
    _glfw.android.ycursor = y;
    _glfw.android.cursorWarped = GLFW_TRUE;
}

void _glfwSetCursorModeAndroid(_GLFWwindow* window, int mode)
{
    // The host core knows three modes, the values of GLFW's are not the ones it uses
    nxhostSetCursorMode(mode == GLFW_CURSOR_DISABLED ? 2 : mode == GLFW_CURSOR_HIDDEN ? 1 : 0);
}

GLFWbool _glfwCreateCursorAndroid(_GLFWcursor* cursor,
                                  const GLFWimage* image,
                                  int xhot, int yhot)
{
    return GLFW_TRUE;
}

GLFWbool _glfwCreateStandardCursorAndroid(_GLFWcursor* cursor, int shape)
{
    return GLFW_TRUE;
}

void _glfwDestroyCursorAndroid(_GLFWcursor* cursor)
{
}

void _glfwSetCursorAndroid(_GLFWwindow* window, _GLFWcursor* cursor)
{
}

void _glfwSetClipboardStringAndroid(const char* string)
{
    nxhostSetClipboard(string);
}

// The core keeps the text and hands out copies, this one lives until the next call
const char* _glfwGetClipboardStringAndroid(void)
{
    free(_glfw.android.clipboardString);
    _glfw.android.clipboardString = nxhostCopyClipboard();
    return _glfw.android.clipboardString;
}

const char* _glfwGetScancodeNameAndroid(int scancode)
{
    static const char* const letters[26] =
    {
        "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m",
        "n", "o", "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z"
    };
    static const char* const digits[10] =
    {
        "0", "1", "2", "3", "4", "5", "6", "7", "8", "9"
    };
    const int count = (int) (sizeof(_glfw.android.keycodes) / sizeof(_glfw.android.keycodes[0]));
    int key;

    if (scancode < 0 || scancode >= count)
    {
        _glfwInputError(GLFW_INVALID_VALUE, "Invalid scancode %i", scancode);
        return NULL;
    }

    key = _glfw.android.keycodes[scancode];

    if (key >= GLFW_KEY_A && key <= GLFW_KEY_Z)
        return letters[key - GLFW_KEY_A];
    if (key >= GLFW_KEY_0 && key <= GLFW_KEY_9)
        return digits[key - GLFW_KEY_0];
    if (key >= GLFW_KEY_KP_0 && key <= GLFW_KEY_KP_9)
        return digits[key - GLFW_KEY_KP_0];

    switch (key)
    {
        case GLFW_KEY_APOSTROPHE:
            return "'";
        case GLFW_KEY_COMMA:
            return ",";
        case GLFW_KEY_MINUS:
        case GLFW_KEY_KP_SUBTRACT:
            return "-";
        case GLFW_KEY_PERIOD:
        case GLFW_KEY_KP_DECIMAL:
            return ".";
        case GLFW_KEY_SLASH:
        case GLFW_KEY_KP_DIVIDE:
            return "/";
        case GLFW_KEY_SEMICOLON:
            return ";";
        case GLFW_KEY_EQUAL:
        case GLFW_KEY_KP_EQUAL:
            return "=";
        case GLFW_KEY_LEFT_BRACKET:
            return "[";
        case GLFW_KEY_RIGHT_BRACKET:
            return "]";
        case GLFW_KEY_KP_MULTIPLY:
            return "*";
        case GLFW_KEY_KP_ADD:
            return "+";
        case GLFW_KEY_BACKSLASH:
            return "\\";
        case GLFW_KEY_GRAVE_ACCENT:
            return "`";
    }

    return NULL;
}

int _glfwGetKeyScancodeAndroid(int key)
{
    return _glfw.android.scancodes[key];
}

EGLenum _glfwGetEGLPlatformAndroid(EGLint** attribs)
{
    return 0;
}

EGLNativeDisplayType _glfwGetEGLNativeDisplayAndroid(void)
{
    return EGL_DEFAULT_DISPLAY;
}

EGLNativeWindowType _glfwGetEGLNativeWindowAndroid(_GLFWwindow* window)
{
    return (EGLNativeWindowType) _glfw.android.surface;
}

void _glfwGetRequiredInstanceExtensionsAndroid(char** extensions)
{
}

GLFWbool _glfwGetPhysicalDevicePresentationSupportAndroid(VkInstance instance,
                                                          VkPhysicalDevice device,
                                                          uint32_t queuefamily)
{
    return GLFW_FALSE;
}

VkResult _glfwCreateWindowSurfaceAndroid(VkInstance instance,
                                         _GLFWwindow* window,
                                         const VkAllocationCallbacks* allocator,
                                         VkSurfaceKHR* surface)
{
    return VK_ERROR_EXTENSION_NOT_PRESENT;
}
