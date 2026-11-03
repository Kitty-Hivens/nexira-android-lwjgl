#include "internal.h"
#include "../include/nxglfw.h"

#include <pthread.h>
#include <string.h>
#include <time.h>
#include <errno.h>

#define QUEUE_SIZE 4096

// Everything the host hands over lives here and not in _glfw, which glfwInit wipes
//
static struct
{
    pthread_mutex_t     lock;
    pthread_cond_t      changed;
    _GLFWhostState      state;
    _GLFWhostEvent      queue[QUEUE_SIZE];
    int                 head;
    int                 count;
} host = { PTHREAD_MUTEX_INITIALIZER, PTHREAD_COND_INITIALIZER };

static void push(const _GLFWhostEvent* event)
{
    pthread_mutex_lock(&host.lock);

    if (host.count < QUEUE_SIZE)
    {
        host.queue[(host.head + host.count) % QUEUE_SIZE] = *event;
        host.count++;
    }

    pthread_cond_broadcast(&host.changed);
    pthread_mutex_unlock(&host.lock);
}

static void pushSimple(_GLFWhostEventType type, int i0, int i1, int meta, double d0, double d1)
{
    const _GLFWhostEvent event = { type, i0, i1, meta, d0, d1 };
    push(&event);
}

//////////////////////////////////////////////////////////////////////////
//////                       GLFW internal API                      //////
//////////////////////////////////////////////////////////////////////////

void _glfwHostGetState(_GLFWhostState* state)
{
    pthread_mutex_lock(&host.lock);
    *state = host.state;
    // The caller owns a reference of its own, the host may drop its reference at any time
    if (state->surface)
        ANativeWindow_acquire(state->surface);
    pthread_mutex_unlock(&host.lock);
}

int _glfwHostDrainEvents(_GLFWhostEvent* events, int max)
{
    int n;

    pthread_mutex_lock(&host.lock);

    n = host.count < max ? host.count : max;
    for (int i = 0;  i < n;  i++)
        events[i] = host.queue[(host.head + i) % QUEUE_SIZE];
    host.head = (host.head + n) % QUEUE_SIZE;
    host.count -= n;

    pthread_mutex_unlock(&host.lock);
    return n;
}

GLFWbool _glfwHostWaitSurface(int timeoutMs)
{
    struct timespec deadline;
    GLFWbool present;

    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += timeoutMs / 1000;
    deadline.tv_nsec += (long) (timeoutMs % 1000) * 1000000L;
    if (deadline.tv_nsec >= 1000000000L)
    {
        deadline.tv_sec++;
        deadline.tv_nsec -= 1000000000L;
    }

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

// Blocks until the host posts something or the surface changes, a negative timeout waits for good
//
void _glfwHostWait(double timeout)
{
    struct timespec deadline;

    pthread_mutex_lock(&host.lock);

    if (host.count == 0)
    {
        if (timeout < 0.0)
            pthread_cond_wait(&host.changed, &host.lock);
        else
        {
            clock_gettime(CLOCK_REALTIME, &deadline);
            deadline.tv_sec += (time_t) timeout;
            deadline.tv_nsec += (long) ((timeout - (double) (time_t) timeout) * 1e9);
            if (deadline.tv_nsec >= 1000000000L)
            {
                deadline.tv_sec++;
                deadline.tv_nsec -= 1000000000L;
            }
            pthread_cond_timedwait(&host.changed, &host.lock, &deadline);
        }
    }

    pthread_mutex_unlock(&host.lock);
}

void _glfwHostWake(void)
{
    pushSimple(_GLFW_HOST_EVENT_WAKE, 0, 0, 0, 0.0, 0.0);
}

//////////////////////////////////////////////////////////////////////////
//////                        GLFW host API                         //////
//////////////////////////////////////////////////////////////////////////

void nxglfwSetDisplay(int widthPx, int heightPx, float refreshHz, float densityDpi)
{
    pthread_mutex_lock(&host.lock);
    host.state.displayWidth = widthPx;
    host.state.displayHeight = heightPx;
    host.state.refreshRate = refreshHz;
    host.state.densityDpi = densityDpi;
    pthread_cond_broadcast(&host.changed);
    pthread_mutex_unlock(&host.lock);
}

void nxglfwAttachSurface(struct ANativeWindow* window)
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

void nxglfwPostKey(int androidKeyCode, int action, int metaState)
{
    pushSimple(_GLFW_HOST_EVENT_KEY, androidKeyCode, action, metaState, 0.0, 0.0);
}

void nxglfwPostChar(unsigned int codepoint)
{
    pushSimple(_GLFW_HOST_EVENT_CHAR, (int) codepoint, 0, 0, 0.0, 0.0);
}

void nxglfwPostCursor(double x, double y)
{
    pushSimple(_GLFW_HOST_EVENT_CURSOR, 0, 0, 0, x, y);
}

void nxglfwPostMouseButton(int button, int action, int metaState)
{
    pushSimple(_GLFW_HOST_EVENT_BUTTON, button, action, metaState, 0.0, 0.0);
}

void nxglfwPostScroll(double dx, double dy)
{
    pushSimple(_GLFW_HOST_EVENT_SCROLL, 0, 0, 0, dx, dy);
}

void nxglfwPostRelativeMotion(double dx, double dy)
{
    pushSimple(_GLFW_HOST_EVENT_RELATIVE, 0, 0, 0, dx, dy);
}

void nxglfwPostFocus(int focused)
{
    pushSimple(_GLFW_HOST_EVENT_FOCUS, focused ? 1 : 0, 0, 0, 0.0, 0.0);
}

void nxglfwPostCloseRequest(void)
{
    pushSimple(_GLFW_HOST_EVENT_CLOSE, 0, 0, 0, 0.0, 0.0);
}
