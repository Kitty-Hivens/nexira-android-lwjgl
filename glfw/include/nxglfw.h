/*
 * The entry points the Android host calls into libglfw.so. They are plain C, take no JNI types and may be
 * called from any thread, before or after glfwInit. The GLFW side picks everything up on the thread that polls.
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#define NXGLFW_API __attribute__((visibility("default")))

struct ANativeWindow;

/* The size of the screen in pixels, its refresh rate and its density in dots per inch. */
NXGLFW_API void nxglfwSetDisplay(int widthPx, int heightPx, float refreshHz, float densityDpi);

/* The window the game draws into. A reference is taken, NULL says the surface is gone. Call it again when the
 * surface changes size: the window follows the surface. */
NXGLFW_API void nxglfwAttachSurface(struct ANativeWindow* window);

/* Android key codes and meta state, action is 0 for up and 1 for down (a repeat is another down). */
NXGLFW_API void nxglfwPostKey(int androidKeyCode, int action, int metaState);
NXGLFW_API void nxglfwPostChar(unsigned int codepoint);

/* The pointer in window pixels, GLFW mouse buttons (0 left, 1 right, 2 middle) and wheel steps. */
NXGLFW_API void nxglfwPostCursor(double x, double y);
NXGLFW_API void nxglfwPostMouseButton(int button, int action, int metaState);
NXGLFW_API void nxglfwPostScroll(double dx, double dy);

/* Movement that counts only while the game has the cursor disabled (looking around). */
NXGLFW_API void nxglfwPostRelativeMotion(double dx, double dy);

NXGLFW_API void nxglfwPostFocus(int focused);
NXGLFW_API void nxglfwPostCloseRequest(void);

#ifdef __cplusplus
}
#endif
