#include "../include/nxhost.h"

#include <android/native_window.h>
#include <errno.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define QUEUE_SIZE 4096

static struct
{
    pthread_mutex_t     lock;
    pthread_cond_t      changed;
    NxHostState         state;
    NxHostEvent         queue[QUEUE_SIZE];
    int                 head;
    int                 count;
    NxHostGamepad       gamepads[NXHOST_GAMEPADS];
    int                 gamepadUsed[NXHOST_GAMEPADS];
    int                 cursorMode;
    char*               clipboard;
    NxHostHandler       handler;
} host = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER };

static void push(int type, int source, int a, int b, int meta, double x, double y, double z)
{
    const NxHostEvent event = { type, source, a, b, meta, x, y, z };

    pthread_mutex_lock(&host.lock);

    // A full queue drops the newest: a game that stopped polling has no use for more
    if (host.count < QUEUE_SIZE)
    {
        host.queue[(host.head + host.count) % QUEUE_SIZE] = event;
        host.count++;
    }

    pthread_cond_broadcast(&host.changed);
    pthread_mutex_unlock(&host.lock);
}

static struct timespec after(double seconds)
{
    struct timespec t;

    clock_gettime(CLOCK_REALTIME, &t);
    t.tv_sec += (time_t) seconds;
    t.tv_nsec += (long) ((seconds - (double) (time_t) seconds) * 1e9);
    if (t.tv_nsec >= 1000000000L)
    {
        t.tv_sec++;
        t.tv_nsec -= 1000000000L;
    }
    return t;
}

static int gamepadSlot(int deviceId)
{
    int i;
    for (i = 0;  i < NXHOST_GAMEPADS;  i++)
    {
        if (host.gamepadUsed[i] && host.gamepads[i].id == deviceId)
            return i;
    }
    return -1;
}

//////////////////////////////////////////////////////////////////////////
//////                        the host posts                        //////
//////////////////////////////////////////////////////////////////////////

void nxhostSetDisplay(int widthPx, int heightPx, float refreshHz, float densityDpi)
{
    pthread_mutex_lock(&host.lock);
    host.state.displayWidth = widthPx;
    host.state.displayHeight = heightPx;
    host.state.refreshRate = refreshHz;
    host.state.densityDpi = densityDpi;
    pthread_cond_broadcast(&host.changed);
    pthread_mutex_unlock(&host.lock);
}

void nxhostAttachSurface(struct ANativeWindow* window)
{
    pthread_mutex_lock(&host.lock);

    if (window)
        ANativeWindow_acquire(window);
    if (host.state.surface)
        ANativeWindow_release(host.state.surface);

    host.state.surface = window;
    host.state.generation++;

    pthread_cond_broadcast(&host.changed);
    pthread_mutex_unlock(&host.lock);
}

void nxhostPostKey(int androidKeyCode, int action, int metaState)
{
    push(NXHOST_EVENT_KEY, NXHOST_SOURCE_DEVICE, androidKeyCode, action, metaState, 0, 0, 0);
}

void nxhostPostText(unsigned int codepoint)
{
    push(NXHOST_EVENT_TEXT, NXHOST_SOURCE_DEVICE, (int) codepoint, 0, 0, 0, 0, 0);
}

void nxhostPostPointerMove(double x, double y, int source)
{
    push(NXHOST_EVENT_POINTER_MOVE, source, 0, 0, 0, x, y, 0);
}

void nxhostPostPointerButton(int button, int action, int metaState, int source)
{
    push(NXHOST_EVENT_POINTER_BUTTON, source, button, action, metaState, 0, 0, 0);
}

void nxhostPostScroll(double dx, double dy)
{
    push(NXHOST_EVENT_SCROLL, NXHOST_SOURCE_DEVICE, 0, 0, 0, dx, dy, 0);
}

void nxhostPostRelativeMotion(double dx, double dy, int source)
{
    push(NXHOST_EVENT_RELATIVE_MOTION, source, 0, 0, 0, dx, dy, 0);
}

void nxhostPostTouch(int fingerId, int action, double x, double y, double pressure)
{
    push(NXHOST_EVENT_TOUCH, NXHOST_SOURCE_TOUCH, fingerId, action, 0, x, y, pressure);
}

void nxhostPostFocus(int focused)
{
    push(NXHOST_EVENT_FOCUS, NXHOST_SOURCE_DEVICE, focused ? 1 : 0, 0, 0, 0, 0, 0);
}

void nxhostPostClose(void)
{
    push(NXHOST_EVENT_CLOSE, NXHOST_SOURCE_DEVICE, 0, 0, 0, 0, 0, 0);
}

void nxhostGamepadAdd(int deviceId, const char* name, int vendor, int product, int axisCount, int buttonCount)
{
    int slot, i;

    pthread_mutex_lock(&host.lock);

    slot = gamepadSlot(deviceId);
    for (i = 0;  slot < 0 && i < NXHOST_GAMEPADS;  i++)
    {
        if (!host.gamepadUsed[i])
            slot = i;
    }

    if (slot >= 0)
    {
        NxHostGamepad* pad = &host.gamepads[slot];
        memset(pad, 0, sizeof(*pad));
        pad->id = deviceId;
        strncpy(pad->name, name ? name : "", sizeof(pad->name) - 1);
        pad->vendor = vendor;
        pad->product = product;
        pad->axisCount = axisCount;
        pad->buttonCount = buttonCount;
        host.gamepadUsed[slot] = 1;
    }

    pthread_mutex_unlock(&host.lock);

    if (slot >= 0)
        push(NXHOST_EVENT_GAMEPAD_ADDED, NXHOST_SOURCE_GAMEPAD, deviceId, 0, 0, 0, 0, 0);
}

void nxhostGamepadRemove(int deviceId)
{
    int slot;

    pthread_mutex_lock(&host.lock);
    slot = gamepadSlot(deviceId);
    if (slot >= 0)
        host.gamepadUsed[slot] = 0;
    pthread_mutex_unlock(&host.lock);

    if (slot >= 0)
        push(NXHOST_EVENT_GAMEPAD_REMOVED, NXHOST_SOURCE_GAMEPAD, deviceId, 0, 0, 0, 0, 0);
}

void nxhostPostGamepadAxis(int deviceId, int axis, double value)
{
    push(NXHOST_EVENT_GAMEPAD_AXIS, NXHOST_SOURCE_GAMEPAD, deviceId, axis, 0, value, 0, 0);
}

void nxhostPostGamepadButton(int deviceId, int button, int action)
{
    push(NXHOST_EVENT_GAMEPAD_BUTTON, NXHOST_SOURCE_GAMEPAD, deviceId, button, action ? 1 : 0, 0, 0, 0);
}

//////////////////////////////////////////////////////////////////////////
//////                       a consumer takes                       //////
//////////////////////////////////////////////////////////////////////////

void nxhostGetState(NxHostState* state)
{
    pthread_mutex_lock(&host.lock);
    *state = host.state;
    // The caller owns a reference of its own, the host may drop its reference at any time
    if (state->surface)
        ANativeWindow_acquire(state->surface);
    pthread_mutex_unlock(&host.lock);
}

int nxhostDrain(NxHostEvent* events, int max)
{
    int n, i;

    pthread_mutex_lock(&host.lock);

    n = host.count < max ? host.count : max;
    for (i = 0;  i < n;  i++)
        events[i] = host.queue[(host.head + i) % QUEUE_SIZE];
    host.head = (host.head + n) % QUEUE_SIZE;
    host.count -= n;

    pthread_mutex_unlock(&host.lock);
    return n;
}

int nxhostWaitSurface(int timeoutMs)
{
    const struct timespec deadline = after(timeoutMs / 1000.0);
    int present;

    pthread_mutex_lock(&host.lock);
    while (!host.state.surface)
    {
        if (pthread_cond_timedwait(&host.changed, &host.lock, &deadline) == ETIMEDOUT)
            break;
    }
    present = host.state.surface != NULL;
    pthread_mutex_unlock(&host.lock);

    return present;
}

void nxhostWait(double timeoutSeconds)
{
    pthread_mutex_lock(&host.lock);

    if (host.count == 0)
    {
        if (timeoutSeconds < 0.0)
            pthread_cond_wait(&host.changed, &host.lock);
        else
        {
            const struct timespec deadline = after(timeoutSeconds);
            pthread_cond_timedwait(&host.changed, &host.lock, &deadline);
        }
    }

    pthread_mutex_unlock(&host.lock);
}

void nxhostWake(void)
{
    push(NXHOST_EVENT_WAKE, NXHOST_SOURCE_DEVICE, 0, 0, 0, 0, 0, 0);
}

int nxhostGetGamepad(int deviceId, NxHostGamepad* out)
{
    int slot, found = 0;

    pthread_mutex_lock(&host.lock);
    slot = gamepadSlot(deviceId);
    if (slot >= 0)
    {
        *out = host.gamepads[slot];
        found = 1;
    }
    pthread_mutex_unlock(&host.lock);

    return found;
}

int nxhostGamepadIds(int* ids, int max)
{
    int i, n = 0;

    pthread_mutex_lock(&host.lock);
    for (i = 0;  i < NXHOST_GAMEPADS && n < max;  i++)
    {
        if (host.gamepadUsed[i])
            ids[n++] = host.gamepads[i].id;
    }
    pthread_mutex_unlock(&host.lock);

    return n;
}

//////////////////////////////////////////////////////////////////////////
//////                      state both sides share                  //////
//////////////////////////////////////////////////////////////////////////

void nxhostSetCursorMode(int mode)
{
    void (*notify)(int);

    pthread_mutex_lock(&host.lock);
    host.cursorMode = mode;
    notify = host.handler.cursorMode;
    pthread_mutex_unlock(&host.lock);

    if (notify)
        notify(mode);
}

int nxhostGetCursorMode(void)
{
    int mode;

    pthread_mutex_lock(&host.lock);
    mode = host.cursorMode;
    pthread_mutex_unlock(&host.lock);

    return mode;
}

void nxhostSetClipboard(const char* utf8)
{
    void (*notify)(const char*);
    char* copy = utf8 ? strdup(utf8) : NULL;

    pthread_mutex_lock(&host.lock);
    free(host.clipboard);
    host.clipboard = copy;
    notify = host.handler.clipboard;
    pthread_mutex_unlock(&host.lock);

    if (notify && utf8)
        notify(utf8);
}

char* nxhostCopyClipboard(void)
{
    char* copy;

    pthread_mutex_lock(&host.lock);
    copy = host.clipboard ? strdup(host.clipboard) : NULL;
    pthread_mutex_unlock(&host.lock);

    return copy;
}

void nxhostSetHandler(const NxHostHandler* handler)
{
    pthread_mutex_lock(&host.lock);
    if (handler)
        host.handler = *handler;
    else
        memset(&host.handler, 0, sizeof(host.handler));
    pthread_mutex_unlock(&host.lock);
}

void nxhostRequestTextInput(int active)
{
    void (*notify)(int);

    pthread_mutex_lock(&host.lock);
    notify = host.handler.textInput;
    pthread_mutex_unlock(&host.lock);

    if (notify)
        notify(active);
}
