import org.lwjgl.BufferUtils;
import org.lwjgl.glfw.GLFWVidMode;
import org.lwjgl.glfw.GLFWErrorCallback;
import org.lwjgl.opengl.GL;

import java.nio.ByteBuffer;
import java.nio.IntBuffer;
import java.util.concurrent.atomic.AtomicInteger;

import static org.lwjgl.glfw.GLFW.*;
import static org.lwjgl.opengl.GL11.*;
import static org.lwjgl.system.MemoryUtil.NULL;

/**
 * Opens a GLFW window on the platform it runs on, fills it with a colour that changes, and reports what it saw:
 * the GLFW platform, the monitor, the context, the pixel it read back, and the input events that reached it.
 *   Window [seconds]
 */
public class Window {
    public static void main(String[] args) {
        final int seconds = args.length > 0 ? Integer.parseInt(args[0]) : 8;
        GLFWErrorCallback.createPrint(System.out).set();

        if (!glfwInit()) throw new IllegalStateException("glfwInit failed");
        System.out.println("glfw " + glfwGetVersionString() + " platform=0x" + Integer.toHexString(glfwGetPlatform()));

        long monitor = glfwGetPrimaryMonitor();
        GLFWVidMode mode = glfwGetVideoMode(monitor);
        System.out.println("monitor " + glfwGetMonitorName(monitor) + " " + mode.width() + "x" + mode.height() + " at " + mode.refreshRate() + " Hz");

        glfwDefaultWindowHints();
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

        long window = glfwCreateWindow(1280, 720, "Nexira", NULL, NULL);
        if (window == NULL) throw new IllegalStateException("glfwCreateWindow failed");

        final AtomicInteger keys = new AtomicInteger(), buttons = new AtomicInteger(), moves = new AtomicInteger();
        glfwSetKeyCallback(window, (w, key, scancode, action, mods) -> {
            keys.incrementAndGet();
            System.out.println("key " + key + " scancode " + scancode + " action " + action + " mods " + mods);
        });
        glfwSetMouseButtonCallback(window, (w, button, action, mods) -> {
            buttons.incrementAndGet();
            System.out.println("button " + button + " action " + action);
        });
        glfwSetCursorPosCallback(window, (w, x, y) -> moves.incrementAndGet());
        glfwSetFramebufferSizeCallback(window, (w, width, height) -> System.out.println("framebuffer " + width + "x" + height));

        glfwMakeContextCurrent(window);
        glfwSwapInterval(1);
        GL.createCapabilities();
        System.out.println("GL " + glGetString(GL_VERSION) + " | " + glGetString(GL_RENDERER));

        IntBuffer w = BufferUtils.createIntBuffer(1), h = BufferUtils.createIntBuffer(1);
        glfwGetFramebufferSize(window, w, h);
        System.out.println("framebuffer " + w.get(0) + "x" + h.get(0));

        ByteBuffer pixel = BufferUtils.createByteBuffer(4);
        long start = System.nanoTime(), lastReport = start;
        int frames = 0;
        while (!glfwWindowShouldClose(window) && System.nanoTime() - start < seconds * 1_000_000_000L) {
            double t = (System.nanoTime() - start) / 1e9;
            float r = (float) (0.5 + 0.5 * Math.sin(t * 2.0));
            float g = (float) (0.5 + 0.5 * Math.sin(t * 2.0 + 2.1));
            float b = (float) (0.5 + 0.5 * Math.sin(t * 2.0 + 4.2));
            glfwGetFramebufferSize(window, w, h);
            glViewport(0, 0, w.get(0), h.get(0));
            glClearColor(r, g, b, 1f);
            glClear(GL_COLOR_BUFFER_BIT);
            frames++;

            long now = System.nanoTime();
            if (now - lastReport >= 1_000_000_000L) {
                glReadPixels(w.get(0) / 2, h.get(0) / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
                System.out.println(String.format("t=%.1fs frames=%d wanted=(%d,%d,%d) read=(%d,%d,%d) events key=%d button=%d move=%d",
                        t, frames, Math.round(r * 255), Math.round(g * 255), Math.round(b * 255),
                        pixel.get(0) & 0xFF, pixel.get(1) & 0xFF, pixel.get(2) & 0xFF, keys.get(), buttons.get(), moves.get()));
                lastReport = now;
            }

            glfwSwapBuffers(window);
            glfwPollEvents();
        }

        System.out.println("done after " + frames + " frames");
        glfwDestroyWindow(window);
        glfwTerminate();
    }
}
