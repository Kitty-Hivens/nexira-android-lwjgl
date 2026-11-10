#include "internal.h"

#include <android/keycodes.h>
#include <android/input.h>
#include <string.h>

#define MAP(from, to) _glfw.android.keycodes[from] = (to)

void _glfwInitKeyTablesAndroid(void)
{
    int code, key;

    memset(_glfw.android.keycodes, -1, sizeof(_glfw.android.keycodes));
    memset(_glfw.android.scancodes, -1, sizeof(_glfw.android.scancodes));

    for (code = 0;  code < 10;  code++)
    {
        MAP(AKEYCODE_0 + code, GLFW_KEY_0 + code);
        MAP(AKEYCODE_NUMPAD_0 + code, GLFW_KEY_KP_0 + code);
    }

    for (code = 0;  code < 26;  code++)
        MAP(AKEYCODE_A + code, GLFW_KEY_A + code);

    for (code = 0;  code < 12;  code++)
        MAP(AKEYCODE_F1 + code, GLFW_KEY_F1 + code);

    MAP(AKEYCODE_SPACE,         GLFW_KEY_SPACE);
    MAP(AKEYCODE_APOSTROPHE,    GLFW_KEY_APOSTROPHE);
    MAP(AKEYCODE_COMMA,         GLFW_KEY_COMMA);
    MAP(AKEYCODE_MINUS,         GLFW_KEY_MINUS);
    MAP(AKEYCODE_PERIOD,        GLFW_KEY_PERIOD);
    MAP(AKEYCODE_SLASH,         GLFW_KEY_SLASH);
    MAP(AKEYCODE_SEMICOLON,     GLFW_KEY_SEMICOLON);
    MAP(AKEYCODE_EQUALS,        GLFW_KEY_EQUAL);
    MAP(AKEYCODE_LEFT_BRACKET,  GLFW_KEY_LEFT_BRACKET);
    MAP(AKEYCODE_BACKSLASH,     GLFW_KEY_BACKSLASH);
    MAP(AKEYCODE_RIGHT_BRACKET, GLFW_KEY_RIGHT_BRACKET);
    MAP(AKEYCODE_GRAVE,         GLFW_KEY_GRAVE_ACCENT);
    MAP(AKEYCODE_ESCAPE,        GLFW_KEY_ESCAPE);
    MAP(AKEYCODE_BACK,          GLFW_KEY_ESCAPE);
    MAP(AKEYCODE_ENTER,         GLFW_KEY_ENTER);
    MAP(AKEYCODE_TAB,           GLFW_KEY_TAB);
    MAP(AKEYCODE_DEL,           GLFW_KEY_BACKSPACE);
    MAP(AKEYCODE_INSERT,        GLFW_KEY_INSERT);
    MAP(AKEYCODE_FORWARD_DEL,   GLFW_KEY_DELETE);
    MAP(AKEYCODE_DPAD_RIGHT,    GLFW_KEY_RIGHT);
    MAP(AKEYCODE_DPAD_LEFT,     GLFW_KEY_LEFT);
    MAP(AKEYCODE_DPAD_DOWN,     GLFW_KEY_DOWN);
    MAP(AKEYCODE_DPAD_UP,       GLFW_KEY_UP);
    MAP(AKEYCODE_PAGE_UP,       GLFW_KEY_PAGE_UP);
    MAP(AKEYCODE_PAGE_DOWN,     GLFW_KEY_PAGE_DOWN);
    MAP(AKEYCODE_MOVE_HOME,     GLFW_KEY_HOME);
    MAP(AKEYCODE_MOVE_END,      GLFW_KEY_END);
    MAP(AKEYCODE_CAPS_LOCK,     GLFW_KEY_CAPS_LOCK);
    MAP(AKEYCODE_SCROLL_LOCK,   GLFW_KEY_SCROLL_LOCK);
    MAP(AKEYCODE_NUM_LOCK,      GLFW_KEY_NUM_LOCK);
    MAP(AKEYCODE_SYSRQ,         GLFW_KEY_PRINT_SCREEN);
    MAP(AKEYCODE_BREAK,         GLFW_KEY_PAUSE);
    MAP(AKEYCODE_NUMPAD_DOT,    GLFW_KEY_KP_DECIMAL);
    MAP(AKEYCODE_NUMPAD_DIVIDE, GLFW_KEY_KP_DIVIDE);
    MAP(AKEYCODE_NUMPAD_MULTIPLY, GLFW_KEY_KP_MULTIPLY);
    MAP(AKEYCODE_NUMPAD_SUBTRACT, GLFW_KEY_KP_SUBTRACT);
    MAP(AKEYCODE_NUMPAD_ADD,    GLFW_KEY_KP_ADD);
    MAP(AKEYCODE_NUMPAD_ENTER,  GLFW_KEY_KP_ENTER);
    MAP(AKEYCODE_NUMPAD_EQUALS, GLFW_KEY_KP_EQUAL);
    MAP(AKEYCODE_SHIFT_LEFT,    GLFW_KEY_LEFT_SHIFT);
    MAP(AKEYCODE_CTRL_LEFT,     GLFW_KEY_LEFT_CONTROL);
    MAP(AKEYCODE_ALT_LEFT,      GLFW_KEY_LEFT_ALT);
    MAP(AKEYCODE_META_LEFT,     GLFW_KEY_LEFT_SUPER);
    MAP(AKEYCODE_SHIFT_RIGHT,   GLFW_KEY_RIGHT_SHIFT);
    MAP(AKEYCODE_CTRL_RIGHT,    GLFW_KEY_RIGHT_CONTROL);
    MAP(AKEYCODE_ALT_RIGHT,     GLFW_KEY_RIGHT_ALT);
    MAP(AKEYCODE_META_RIGHT,    GLFW_KEY_RIGHT_SUPER);
    MAP(AKEYCODE_MENU,          GLFW_KEY_MENU);

    // Several Android keys can mean one GLFW key (Back and Escape), the lowest Android code is its scancode
    for (code = (int) (sizeof(_glfw.android.keycodes) / sizeof(_glfw.android.keycodes[0])) - 1;  code >= 0;  code--)
    {
        key = _glfw.android.keycodes[code];
        if (key >= 0 && key <= GLFW_KEY_LAST)
            _glfw.android.scancodes[key] = (int16_t) code;
    }
}

int _glfwTranslateModsAndroid(int meta)
{
    int mods = 0;

    if (meta & AMETA_SHIFT_ON)
        mods |= GLFW_MOD_SHIFT;
    if (meta & AMETA_CTRL_ON)
        mods |= GLFW_MOD_CONTROL;
    if (meta & AMETA_ALT_ON)
        mods |= GLFW_MOD_ALT;
    if (meta & AMETA_META_ON)
        mods |= GLFW_MOD_SUPER;
    if (meta & AMETA_CAPS_LOCK_ON)
        mods |= GLFW_MOD_CAPS_LOCK;
    if (meta & AMETA_NUM_LOCK_ON)
        mods |= GLFW_MOD_NUM_LOCK;

    return mods;
}

void _glfwDispatchHostEventAndroid(_GLFWwindow* window, const _GLFWhostEvent* event)
{
    int key;

    switch (event->type)
    {
        case NXHOST_EVENT_WAKE:
            break;

        case NXHOST_EVENT_KEY:
        {
            const int count = (int) (sizeof(_glfw.android.keycodes) / sizeof(_glfw.android.keycodes[0]));

            key = event->a >= 0 && event->a < count ? _glfw.android.keycodes[event->a] : GLFW_KEY_UNKNOWN;
            _glfw.android.mods = _glfwTranslateModsAndroid(event->meta);
            _glfwInputKey(window, key, event->a,
                          event->b ? GLFW_PRESS : GLFW_RELEASE,
                          _glfw.android.mods);
            break;
        }

        case NXHOST_EVENT_TEXT:
            _glfwInputChar(window, (uint32_t) event->a, _glfw.android.mods, GLFW_TRUE);
            break;

        case NXHOST_EVENT_POINTER_MOVE:
            _glfw.android.xcursor = event->x;
            _glfw.android.ycursor = event->y;

            if (!_glfw.android.cursorInside)
            {
                _glfw.android.cursorInside = GLFW_TRUE;
                _glfwInputCursorEnter(window, GLFW_TRUE);
            }

            if (window->cursorMode != GLFW_CURSOR_DISABLED)
                _glfwInputCursorPos(window, event->x, event->y);
            break;

        case NXHOST_EVENT_RELATIVE_MOTION:
            if (window->cursorMode == GLFW_CURSOR_DISABLED)
            {
                _glfwInputCursorPos(window,
                                    window->virtualCursorPosX + event->x,
                                    window->virtualCursorPosY + event->y);
            }
            break;

        case NXHOST_EVENT_POINTER_BUTTON:
            _glfwInputMouseClick(window, event->a, event->b ? GLFW_PRESS : GLFW_RELEASE,
                                 _glfwTranslateModsAndroid(event->meta));
            break;

        case NXHOST_EVENT_SCROLL:
            _glfwInputScroll(window, event->x, event->y);
            break;

        case NXHOST_EVENT_FOCUS:
            _glfw.android.focused = event->a ? GLFW_TRUE : GLFW_FALSE;
            _glfwInputWindowFocus(window, _glfw.android.focused);
            // GLFW drops a cursor warp asked for without focus, and a game that lets the mouse go as it loses focus
            // asks for exactly that, then waits for the move the warp would have brought (Cleanroom skips one). The
            // move comes when the focus does, as it does where the pointer re-enters a desktop window.
            if (_glfw.android.focused)
                _glfwReportCursorAndroid(window);
            break;

        case NXHOST_EVENT_CLOSE:
            _glfwInputWindowCloseRequest(window);
            break;

        // GLFW has no touch, and gamepads are not wired to its joystick API yet
        case NXHOST_EVENT_TOUCH:
        case NXHOST_EVENT_GAMEPAD_ADDED:
        case NXHOST_EVENT_GAMEPAD_REMOVED:
        case NXHOST_EVENT_GAMEPAD_AXIS:
        case NXHOST_EVENT_GAMEPAD_BUTTON:
            break;
    }
}
