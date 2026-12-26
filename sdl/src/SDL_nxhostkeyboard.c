#include "SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_NXHOST

#include <android/input.h>
#include <android/keycodes.h>

#include "../../events/SDL_keyboard_c.h"

#include "SDL_nxhostvideo.h"

// Where the keys are, by what Android calls them. One that is not here is SDL_SCANCODE_UNKNOWN, which is 0.
static const SDL_Scancode scancodes[] = {
    [AKEYCODE_0] = SDL_SCANCODE_0,
    [AKEYCODE_1] = SDL_SCANCODE_1,
    [AKEYCODE_2] = SDL_SCANCODE_2,
    [AKEYCODE_3] = SDL_SCANCODE_3,
    [AKEYCODE_4] = SDL_SCANCODE_4,
    [AKEYCODE_5] = SDL_SCANCODE_5,
    [AKEYCODE_6] = SDL_SCANCODE_6,
    [AKEYCODE_7] = SDL_SCANCODE_7,
    [AKEYCODE_8] = SDL_SCANCODE_8,
    [AKEYCODE_9] = SDL_SCANCODE_9,
    [AKEYCODE_A] = SDL_SCANCODE_A,
    [AKEYCODE_B] = SDL_SCANCODE_B,
    [AKEYCODE_C] = SDL_SCANCODE_C,
    [AKEYCODE_D] = SDL_SCANCODE_D,
    [AKEYCODE_E] = SDL_SCANCODE_E,
    [AKEYCODE_F] = SDL_SCANCODE_F,
    [AKEYCODE_G] = SDL_SCANCODE_G,
    [AKEYCODE_H] = SDL_SCANCODE_H,
    [AKEYCODE_I] = SDL_SCANCODE_I,
    [AKEYCODE_J] = SDL_SCANCODE_J,
    [AKEYCODE_K] = SDL_SCANCODE_K,
    [AKEYCODE_L] = SDL_SCANCODE_L,
    [AKEYCODE_M] = SDL_SCANCODE_M,
    [AKEYCODE_N] = SDL_SCANCODE_N,
    [AKEYCODE_O] = SDL_SCANCODE_O,
    [AKEYCODE_P] = SDL_SCANCODE_P,
    [AKEYCODE_Q] = SDL_SCANCODE_Q,
    [AKEYCODE_R] = SDL_SCANCODE_R,
    [AKEYCODE_S] = SDL_SCANCODE_S,
    [AKEYCODE_T] = SDL_SCANCODE_T,
    [AKEYCODE_U] = SDL_SCANCODE_U,
    [AKEYCODE_V] = SDL_SCANCODE_V,
    [AKEYCODE_W] = SDL_SCANCODE_W,
    [AKEYCODE_X] = SDL_SCANCODE_X,
    [AKEYCODE_Y] = SDL_SCANCODE_Y,
    [AKEYCODE_Z] = SDL_SCANCODE_Z,
    [AKEYCODE_F1] = SDL_SCANCODE_F1,
    [AKEYCODE_F2] = SDL_SCANCODE_F2,
    [AKEYCODE_F3] = SDL_SCANCODE_F3,
    [AKEYCODE_F4] = SDL_SCANCODE_F4,
    [AKEYCODE_F5] = SDL_SCANCODE_F5,
    [AKEYCODE_F6] = SDL_SCANCODE_F6,
    [AKEYCODE_F7] = SDL_SCANCODE_F7,
    [AKEYCODE_F8] = SDL_SCANCODE_F8,
    [AKEYCODE_F9] = SDL_SCANCODE_F9,
    [AKEYCODE_F10] = SDL_SCANCODE_F10,
    [AKEYCODE_F11] = SDL_SCANCODE_F11,
    [AKEYCODE_F12] = SDL_SCANCODE_F12,
    [AKEYCODE_SPACE] = SDL_SCANCODE_SPACE,
    [AKEYCODE_APOSTROPHE] = SDL_SCANCODE_APOSTROPHE,
    [AKEYCODE_COMMA] = SDL_SCANCODE_COMMA,
    [AKEYCODE_MINUS] = SDL_SCANCODE_MINUS,
    [AKEYCODE_PERIOD] = SDL_SCANCODE_PERIOD,
    [AKEYCODE_SLASH] = SDL_SCANCODE_SLASH,
    [AKEYCODE_SEMICOLON] = SDL_SCANCODE_SEMICOLON,
    [AKEYCODE_EQUALS] = SDL_SCANCODE_EQUALS,
    [AKEYCODE_LEFT_BRACKET] = SDL_SCANCODE_LEFTBRACKET,
    [AKEYCODE_BACKSLASH] = SDL_SCANCODE_BACKSLASH,
    [AKEYCODE_RIGHT_BRACKET] = SDL_SCANCODE_RIGHTBRACKET,
    [AKEYCODE_GRAVE] = SDL_SCANCODE_GRAVE,
    [AKEYCODE_ESCAPE] = SDL_SCANCODE_ESCAPE,
    // The phone's way back is what Escape is to a game
    [AKEYCODE_BACK] = SDL_SCANCODE_ESCAPE,
    [AKEYCODE_ENTER] = SDL_SCANCODE_RETURN,
    [AKEYCODE_TAB] = SDL_SCANCODE_TAB,
    [AKEYCODE_DEL] = SDL_SCANCODE_BACKSPACE,
    [AKEYCODE_INSERT] = SDL_SCANCODE_INSERT,
    [AKEYCODE_FORWARD_DEL] = SDL_SCANCODE_DELETE,
    [AKEYCODE_DPAD_RIGHT] = SDL_SCANCODE_RIGHT,
    [AKEYCODE_DPAD_LEFT] = SDL_SCANCODE_LEFT,
    [AKEYCODE_DPAD_DOWN] = SDL_SCANCODE_DOWN,
    [AKEYCODE_DPAD_UP] = SDL_SCANCODE_UP,
    [AKEYCODE_PAGE_UP] = SDL_SCANCODE_PAGEUP,
    [AKEYCODE_PAGE_DOWN] = SDL_SCANCODE_PAGEDOWN,
    [AKEYCODE_MOVE_HOME] = SDL_SCANCODE_HOME,
    [AKEYCODE_MOVE_END] = SDL_SCANCODE_END,
    [AKEYCODE_CAPS_LOCK] = SDL_SCANCODE_CAPSLOCK,
    [AKEYCODE_SCROLL_LOCK] = SDL_SCANCODE_SCROLLLOCK,
    [AKEYCODE_NUM_LOCK] = SDL_SCANCODE_NUMLOCKCLEAR,
    [AKEYCODE_SYSRQ] = SDL_SCANCODE_PRINTSCREEN,
    [AKEYCODE_BREAK] = SDL_SCANCODE_PAUSE,
    [AKEYCODE_NUMPAD_0] = SDL_SCANCODE_KP_0,
    [AKEYCODE_NUMPAD_1] = SDL_SCANCODE_KP_1,
    [AKEYCODE_NUMPAD_2] = SDL_SCANCODE_KP_2,
    [AKEYCODE_NUMPAD_3] = SDL_SCANCODE_KP_3,
    [AKEYCODE_NUMPAD_4] = SDL_SCANCODE_KP_4,
    [AKEYCODE_NUMPAD_5] = SDL_SCANCODE_KP_5,
    [AKEYCODE_NUMPAD_6] = SDL_SCANCODE_KP_6,
    [AKEYCODE_NUMPAD_7] = SDL_SCANCODE_KP_7,
    [AKEYCODE_NUMPAD_8] = SDL_SCANCODE_KP_8,
    [AKEYCODE_NUMPAD_9] = SDL_SCANCODE_KP_9,
    [AKEYCODE_NUMPAD_DOT] = SDL_SCANCODE_KP_PERIOD,
    [AKEYCODE_NUMPAD_COMMA] = SDL_SCANCODE_KP_COMMA,
    [AKEYCODE_NUMPAD_DIVIDE] = SDL_SCANCODE_KP_DIVIDE,
    [AKEYCODE_NUMPAD_MULTIPLY] = SDL_SCANCODE_KP_MULTIPLY,
    [AKEYCODE_NUMPAD_SUBTRACT] = SDL_SCANCODE_KP_MINUS,
    [AKEYCODE_NUMPAD_ADD] = SDL_SCANCODE_KP_PLUS,
    [AKEYCODE_NUMPAD_ENTER] = SDL_SCANCODE_KP_ENTER,
    [AKEYCODE_NUMPAD_EQUALS] = SDL_SCANCODE_KP_EQUALS,
    [AKEYCODE_SHIFT_LEFT] = SDL_SCANCODE_LSHIFT,
    [AKEYCODE_CTRL_LEFT] = SDL_SCANCODE_LCTRL,
    [AKEYCODE_ALT_LEFT] = SDL_SCANCODE_LALT,
    [AKEYCODE_META_LEFT] = SDL_SCANCODE_LGUI,
    [AKEYCODE_SHIFT_RIGHT] = SDL_SCANCODE_RSHIFT,
    [AKEYCODE_CTRL_RIGHT] = SDL_SCANCODE_RCTRL,
    [AKEYCODE_ALT_RIGHT] = SDL_SCANCODE_RALT,
    [AKEYCODE_META_RIGHT] = SDL_SCANCODE_RGUI,
    [AKEYCODE_MENU] = SDL_SCANCODE_APPLICATION,
};

static const struct
{
    int meta;
    int meta_right;
    SDL_Scancode left;
    SDL_Scancode right;
    SDL_Keymod mod_left;
    SDL_Keymod mod_right;
} modifiers[] = {
    { AMETA_SHIFT_ON, AMETA_SHIFT_RIGHT_ON, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_RSHIFT, SDL_KMOD_LSHIFT, SDL_KMOD_RSHIFT },
    { AMETA_CTRL_ON, AMETA_CTRL_RIGHT_ON, SDL_SCANCODE_LCTRL, SDL_SCANCODE_RCTRL, SDL_KMOD_LCTRL, SDL_KMOD_RCTRL },
    { AMETA_ALT_ON, AMETA_ALT_RIGHT_ON, SDL_SCANCODE_LALT, SDL_SCANCODE_RALT, SDL_KMOD_LALT, SDL_KMOD_RALT },
    { AMETA_META_ON, AMETA_META_RIGHT_ON, SDL_SCANCODE_LGUI, SDL_SCANCODE_RGUI, SDL_KMOD_LGUI, SDL_KMOD_RGUI },
};

/* SDL works the modifiers out from their keys, which it sees only while its window has the focus. Android's meta state
 * says what is held whether or not the key arrived. A key SDL does see held stays held, because a host that presses one
 * on its own, a button on the screen for example, sends no meta state with the keys that follow.
 */
void NXHOST_FollowModifiers(int meta)
{
    const bool *keys = SDL_GetKeyboardState(NULL);
    SDL_Keymod mod = SDL_GetModState();
    int i;

    for (i = 0; i < SDL_arraysize(modifiers); ++i) {
        if (keys[modifiers[i].left] || keys[modifiers[i].right]) {
            continue;
        }
        mod &= ~(modifiers[i].mod_left | modifiers[i].mod_right);
        if (meta & modifiers[i].meta) {
            mod |= (meta & modifiers[i].meta_right) ? modifiers[i].mod_right : modifiers[i].mod_left;
        }
    }

    mod &= ~(SDL_KMOD_CAPS | SDL_KMOD_NUM);
    if (meta & AMETA_CAPS_LOCK_ON) {
        mod |= SDL_KMOD_CAPS;
    }
    if (meta & AMETA_NUM_LOCK_ON) {
        mod |= SDL_KMOD_NUM;
    }
    SDL_SetModState(mod);
}

void NXHOST_SendKey(int keycode, bool down, int meta)
{
    SDL_Scancode scancode = SDL_SCANCODE_UNKNOWN;

    if (keycode >= 0 && keycode < SDL_arraysize(scancodes)) {
        scancode = scancodes[keycode];
    }

    // SDL turns a lock over itself when its key goes down, the meta state having done it already would undo that
    if (scancode != SDL_SCANCODE_CAPSLOCK && scancode != SDL_SCANCODE_NUMLOCKCLEAR) {
        NXHOST_FollowModifiers(meta);
    }
    SDL_SendKeyboardKey(0, SDL_DEFAULT_KEYBOARD_ID, keycode, scancode, down);
}

void NXHOST_SendText(Uint32 codepoint)
{
    char text[5];

    *SDL_UCS4ToUTF8(codepoint, text) = '\0';
    SDL_SendKeyboardText(text);
}

bool NXHOST_StartTextInput(SDL_VideoDevice *_this, SDL_Window *window, SDL_PropertiesID props)
{
    nxhostRequestTextInput(1);
    return true;
}

bool NXHOST_StopTextInput(SDL_VideoDevice *_this, SDL_Window *window)
{
    nxhostRequestTextInput(0);
    return true;
}

void NXHOST_InitKeyboard(void)
{
    SDL_AddKeyboard(SDL_DEFAULT_KEYBOARD_ID, "Keyboard");
}

#endif // SDL_VIDEO_DRIVER_NXHOST
