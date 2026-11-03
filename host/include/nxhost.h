/*
 * The host core: everything Android knows that a game needs, and nothing about which windowing library the game uses.
 *
 * The launcher's process posts what happens (a surface, the display, keys, fingers, a gamepad) through the post
 * functions, and a library that stands in for GLFW or SDL takes it out through the consumer functions and turns it into
 * the events of its own API. All of it is plain C, thread safe, and works before the game has started anything, so a
 * surface can be handed over while the VM is still coming up.
 */
#pragma once

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NXHOST_API __attribute__((visibility("default")))

struct ANativeWindow;

/* What the host last said about the display and the surface. */
typedef struct NxHostState
{
    struct ANativeWindow*   surface;        /* null while there is none, see nxhostGetState for who releases it */
    unsigned int            generation;     /* changes with every attach, so a replaced surface is noticed */
    int                     displayWidth;   /* pixels */
    int                     displayHeight;
    float                   refreshRate;    /* hertz */
    float                   densityDpi;
} NxHostState;

typedef enum NxHostEventType
{
    NXHOST_EVENT_WAKE = 0,          /* nothing happened, a waiter was asked to look again */
    NXHOST_EVENT_KEY,               /* a = Android key code, b = 1 down or 0 up, meta = Android meta state */
    NXHOST_EVENT_TEXT,              /* a = Unicode code point typed */
    NXHOST_EVENT_POINTER_MOVE,      /* x, y = position in window pixels. source tells a mouse from a finger acting as one */
    NXHOST_EVENT_POINTER_BUTTON,    /* a = button (0 left, 1 right, 2 middle), b = 1 down or 0 up, meta */
    NXHOST_EVENT_SCROLL,            /* x, y = wheel steps */
    NXHOST_EVENT_RELATIVE_MOTION,   /* x, y = movement, counted only while the game has the cursor captured */
    NXHOST_EVENT_TOUCH,             /* a = finger id, unique for one touch and never given out again, b = 1 down, 2 move or 0 up,
                                       x, y = window pixels, z = pressure */
    NXHOST_EVENT_FOCUS,             /* a = 1 gained or 0 lost */
    NXHOST_EVENT_CLOSE,             /* the player asked to close the game */
    NXHOST_EVENT_GAMEPAD_ADDED,     /* a = device id, see nxhostGetGamepad */
    NXHOST_EVENT_GAMEPAD_REMOVED,   /* a = device id */
    NXHOST_EVENT_GAMEPAD_AXIS,      /* a = device id, b = axis index, x = value from -1 to 1 */
    NXHOST_EVENT_GAMEPAD_BUTTON     /* a = device id, b = button index, meta = 1 down or 0 up */
} NxHostEventType;

typedef enum NxHostSource
{
    NXHOST_SOURCE_DEVICE = 0,       /* a physical keyboard or mouse */
    NXHOST_SOURCE_TOUCH = 1,        /* a finger, as itself or standing in for a mouse */
    NXHOST_SOURCE_GAMEPAD = 2
} NxHostSource;

typedef struct NxHostEvent
{
    int         type;
    int         source;
    int         a;
    int         b;
    int         meta;
    double      x;
    double      y;
    double      z;
} NxHostEvent;

#define NXHOST_GAMEPADS 16

typedef struct NxHostGamepad
{
    int         id;
    char        name[128];
    int         vendor;
    int         product;
    int         axisCount;
    int         buttonCount;
} NxHostGamepad;

/* ---- the host posts, from any thread ---- */

NXHOST_API void nxhostSetDisplay(int widthPx, int heightPx, float refreshHz, float densityDpi);

/* A reference is taken. Null says the surface is gone. Call again when it changes size: the window follows it. */
NXHOST_API void nxhostAttachSurface(struct ANativeWindow* window);

NXHOST_API void nxhostPostKey(int androidKeyCode, int action, int metaState);
NXHOST_API void nxhostPostText(unsigned int codepoint);
NXHOST_API void nxhostPostPointerMove(double x, double y, int source);
NXHOST_API void nxhostPostPointerButton(int button, int action, int metaState, int source);
NXHOST_API void nxhostPostScroll(double dx, double dy);
NXHOST_API void nxhostPostRelativeMotion(double dx, double dy, int source);
NXHOST_API void nxhostPostTouch(int fingerId, int action, double x, double y, double pressure);
NXHOST_API void nxhostPostFocus(int focused);
NXHOST_API void nxhostPostClose(void);

NXHOST_API void nxhostGamepadAdd(int deviceId, const char* name, int vendor, int product, int axisCount, int buttonCount);
NXHOST_API void nxhostGamepadRemove(int deviceId);
NXHOST_API void nxhostPostGamepadAxis(int deviceId, int axis, double value);
NXHOST_API void nxhostPostGamepadButton(int deviceId, int button, int action);

/* ---- a library standing in for GLFW or SDL takes it out ---- */

/* Copies the state. The surface it carries is a reference of the caller's own, to give back with ANativeWindow_release. */
NXHOST_API void nxhostGetState(NxHostState* state);

/* Moves up to max queued events into events and returns how many. */
NXHOST_API int nxhostDrain(NxHostEvent* events, int max);

/* Blocks until a surface exists or the time is up. Returns 1 with a surface. */
NXHOST_API int nxhostWaitSurface(int timeoutMs);

/* Blocks until something is queued or the surface changes. A negative time waits for good. */
NXHOST_API void nxhostWait(double timeoutSeconds);
NXHOST_API void nxhostWake(void);

/* The gamepads that are connected now. Returns 1 and fills out when the id is known. */
NXHOST_API int nxhostGetGamepad(int deviceId, NxHostGamepad* out);
NXHOST_API int nxhostGamepadIds(int* ids, int max);

/* ---- state that both sides share and the game can change ---- */

/* 0 normal, 1 hidden, 2 captured (looking around). The host reads it to hide the pointer or start sending relative motion. */
NXHOST_API void nxhostSetCursorMode(int mode);
NXHOST_API int nxhostGetCursorMode(void);

/* The clipboard the game sees. The text is copied. The host may mirror it to the system's, see nxhostSetClipboardHandler. */
NXHOST_API void nxhostSetClipboard(const char* utf8);
NXHOST_API char* nxhostCopyClipboard(void);    /* malloc'd, free() it. Null when empty. */

typedef struct NxHostHandler
{
    void (*cursorMode)(int mode);
    void (*clipboard)(const char* utf8);
    void (*textInput)(int active);
} NxHostHandler;

/* Lets the host hear about changes the game makes. Optional: without it the state above is only kept. */
NXHOST_API void nxhostSetHandler(const NxHostHandler* handler);
NXHOST_API void nxhostRequestTextInput(int active);

#ifdef __cplusplus
}
#endif
