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
    int key, mods;

    switch (event->type)
    {
        case _GLFW_HOST_EVENT_WAKE:
            break;

        case _GLFW_HOST_EVENT_KEY:
        {
            const int count = (int) (sizeof(_glfw.android.keycodes) / sizeof(_glfw.android.keycodes[0]));

            key = event->i0 >= 0 && event->i0 < count ? _glfw.android.keycodes[event->i0] : GLFW_KEY_UNKNOWN;
            _glfw.android.mods = _glfwTranslateModsAndroid(event->meta);
            _glfwInputKey(window, key, event->i0,
                          event->i1 ? GLFW_PRESS : GLFW_RELEASE,
                          _glfw.android.mods);
            break;
        }

        case _GLFW_HOST_EVENT_CHAR:
            _glfwInputChar(window, (uint32_t) event->i0, _glfw.android.mods, GLFW_TRUE);
            break;

        case _GLFW_HOST_EVENT_CURSOR:
            _glfw.android.xcursor = event->d0;
            _glfw.android.ycursor = event->d1;

            if (!_glfw.android.cursorInside)
            {
                _glfw.android.cursorInside = GLFW_TRUE;
                _glfwInputCursorEnter(window, GLFW_TRUE);
            }

            if (window->cursorMode != GLFW_CURSOR_DISABLED)
                _glfwInputCursorPos(window, event->d0, event->d1);
            break;

        case _GLFW_HOST_EVENT_RELATIVE:
            if (window->cursorMode == GLFW_CURSOR_DISABLED)
            {
                _glfwInputCursorPos(window,
                                    window->virtualCursorPosX + event->d0,
                                    window->virtualCursorPosY + event->d1);
            }
            break;

        case _GLFW_HOST_EVENT_BUTTON:
            mods = _glfwTranslateModsAndroid(event->meta);
            _glfwInputMouseClick(window, event->i0, event->i1 ? GLFW_PRESS : GLFW_RELEASE, mods);
            break;

        case _GLFW_HOST_EVENT_SCROLL:
            _glfwInputScroll(window, event->d0, event->d1);
            break;

        case _GLFW_HOST_EVENT_FOCUS:
            _glfw.android.focused = event->i0 ? GLFW_TRUE : GLFW_FALSE;
            _glfwInputWindowFocus(window, _glfw.android.focused);
            break;

        case _GLFW_HOST_EVENT_CLOSE:
            _glfwInputWindowCloseRequest(window);
            break;
    }
}
