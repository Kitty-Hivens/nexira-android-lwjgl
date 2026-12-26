#include "SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_NXHOST

#include "../../events/SDL_events_c.h"
#include "../../events/SDL_keyboard_c.h"
#include "../../events/SDL_mouse_c.h"
#include "../../events/SDL_touch_c.h"
#include "../../events/SDL_windowevents_c.h"

#include "SDL_nxhostvideo.h"

#define DRAIN_BATCH 256

/* How long a pump waits for the host while the window has no surface: an application keeps drawing in the background,
 * and nothing it draws is seen until the player comes back.
 */
#define MINIMIZED_PUMP_WAIT 0.05

// A surface that changes between a pump and the wait after it leaves nothing in the queue, so no wait is longer than this
#define LONGEST_WAIT 0.1

static void SendTouch(SDL_Window *window, const NxHostEvent *event)
{
    // SDL has no finger 0
    const SDL_FingerID finger = (SDL_FingerID)event->a + 1;
    const float x = (float)event->x / window->w;
    const float y = (float)event->y / window->h;

    switch (event->b) {
    case 1:
        SDL_SendTouch(0, NXHOST_TOUCH_ID, finger, window, SDL_EVENT_FINGER_DOWN, x, y, (float)event->z);
        break;
    case 2:
        SDL_SendTouchMotion(0, NXHOST_TOUCH_ID, finger, window, x, y, (float)event->z);
        break;
    default:
        SDL_SendTouch(0, NXHOST_TOUCH_ID, finger, window, SDL_EVENT_FINGER_UP, x, y, (float)event->z);
        break;
    }
}

static Uint8 TranslateButton(int button)
{
    switch (button) {
    case 0:
        return SDL_BUTTON_LEFT;
    case 1:
        return SDL_BUTTON_RIGHT;
    case 2:
        return SDL_BUTTON_MIDDLE;
    default:
        return (Uint8)(button + 1);
    }
}

static void Dispatch(SDL_VideoDevice *_this, SDL_Window *window, const NxHostEvent *event)
{
    const bool captured = SDL_GetMouse()->relative_mode;

    switch (event->type) {
    case NXHOST_EVENT_KEY:
        NXHOST_SendKey(event->a, event->b != 0, event->meta);
        break;

    case NXHOST_EVENT_TEXT:
        NXHOST_SendText((Uint32)event->a);
        break;

    // Where the pointer is means nothing while it is captured, and how far it moved means nothing while it is not
    case NXHOST_EVENT_POINTER_MOVE:
        if (!captured) {
            SDL_SendMouseMotion(0, window, SDL_DEFAULT_MOUSE_ID, false, (float)event->x, (float)event->y);
        }
        break;

    case NXHOST_EVENT_RELATIVE_MOTION:
        if (captured) {
            SDL_SendMouseMotion(0, window, SDL_DEFAULT_MOUSE_ID, true, (float)event->x, (float)event->y);
        }
        break;

    case NXHOST_EVENT_POINTER_BUTTON:
        // A finger standing in for the mouse knows nothing of the keyboard
        if (event->source == NXHOST_SOURCE_DEVICE) {
            NXHOST_FollowModifiers(event->meta);
        }
        SDL_SendMouseButton(0, window, SDL_DEFAULT_MOUSE_ID, TranslateButton(event->a), event->b != 0);
        break;

    case NXHOST_EVENT_SCROLL:
        SDL_SendMouseWheel(0, window, SDL_DEFAULT_MOUSE_ID, (float)event->x, (float)event->y, SDL_MOUSEWHEEL_NORMAL);
        break;

    case NXHOST_EVENT_TOUCH:
        SendTouch(window, event);
        break;

    case NXHOST_EVENT_FOCUS:
        _this->internal->focused = (event->a != 0);
        SDL_SetKeyboardFocus(_this->internal->focused ? window : NULL);
        break;

    case NXHOST_EVENT_CLOSE:
        SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_CLOSE_REQUESTED, 0, 0);
        break;

    // Gamepads are not wired to SDL's joystick API yet
    default:
        break;
    }
}

/* What arrives with no window shown has nobody to go to, except the focus, which the window will start with, and the
 * wish to close, after which this returns false.
 */
bool NXHOST_DrainWithoutWindow(SDL_VideoDevice *_this)
{
    NxHostEvent events[DRAIN_BATCH];
    bool open = true;
    int count, i;

    do {
        count = nxhostDrain(events, DRAIN_BATCH);
        for (i = 0; i < count; ++i) {
            if (events[i].type == NXHOST_EVENT_FOCUS) {
                _this->internal->focused = (events[i].a != 0);
            } else if (events[i].type == NXHOST_EVENT_CLOSE) {
                open = false;
            }
        }
    } while (count == DRAIN_BATCH);

    if (!open) {
        SDL_SendQuit();
    }
    return open;
}

void NXHOST_PumpEvents(SDL_VideoDevice *_this)
{
    SDL_VideoData *video = _this->internal;
    NxHostEvent events[DRAIN_BATCH];
    NxHostState state;
    int count, i;

    if (video->shown && (video->shown->flags & SDL_WINDOW_MINIMIZED)) {
        nxhostWait(MINIMIZED_PUMP_WAIT);
    }

    nxhostGetState(&state);
    NXHOST_FollowDisplay(_this, &state);
    NXHOST_FollowSurface(_this, &state);

    if (!video->shown) {
        NXHOST_DrainWithoutWindow(_this);
        return;
    }

    do {
        count = nxhostDrain(events, DRAIN_BATCH);
        for (i = 0; i < count; ++i) {
            // An event watcher of the application may have closed the window meanwhile
            if (video->shown) {
                Dispatch(_this, video->shown, &events[i]);
            }
        }
    } while (count == DRAIN_BATCH);
}

int NXHOST_WaitEventTimeout(SDL_VideoDevice *_this, Sint64 timeoutNS)
{
    const double seconds = (double)timeoutNS / SDL_NS_PER_SECOND;

    nxhostWait(timeoutNS >= 0 && seconds < LONGEST_WAIT ? seconds : LONGEST_WAIT);

    // The caller pumps, looks at its clock and waits again if there was nothing
    return 1;
}

void NXHOST_SendWakeupEvent(SDL_VideoDevice *_this, SDL_Window *window)
{
    nxhostWake();
}

#endif // SDL_VIDEO_DRIVER_NXHOST
