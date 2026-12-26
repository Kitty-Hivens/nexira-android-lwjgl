import org.lwjgl.BufferUtils;
import org.lwjgl.PointerBuffer;
import org.lwjgl.opengl.GL;
import org.lwjgl.sdl.SDL_DisplayMode;
import org.lwjgl.sdl.SDL_Event;
import org.lwjgl.sdl.SDL_KeyboardEvent;
import org.lwjgl.sdl.SDL_LogOutputFunction;
import org.lwjgl.sdl.SDL_MouseButtonEvent;
import org.lwjgl.sdl.SDL_MouseMotionEvent;
import org.lwjgl.sdl.SDL_MouseWheelEvent;
import org.lwjgl.sdl.SDL_TouchFingerEvent;
import org.lwjgl.system.FunctionProvider;
import org.lwjgl.system.SharedLibrary;

import java.nio.ByteBuffer;
import java.nio.IntBuffer;

import static org.lwjgl.opengl.GL33C.*;
import static org.lwjgl.sdl.SDLClipboard.*;
import static org.lwjgl.sdl.SDLError.*;
import static org.lwjgl.sdl.SDLEvents.*;
import static org.lwjgl.sdl.SDLInit.*;
import static org.lwjgl.sdl.SDLKeyboard.*;
import static org.lwjgl.sdl.SDLLog.*;
import static org.lwjgl.sdl.SDLMouse.*;
import static org.lwjgl.sdl.SDLVersion.*;
import static org.lwjgl.sdl.SDLVideo.*;
import static org.lwjgl.sdl.SDLVulkan.*;
import static org.lwjgl.system.MemoryUtil.*;
import static org.lwjgl.util.shaderc.Shaderc.*;
import static org.lwjgl.util.spvc.Spvc.*;

/**
 * Opens a window through SDL the way Minecraft 26.3 does and reports what it saw. The order is the game's: Vulkan is asked
 * for and refused, the GL context is made on a hidden window, a second hidden window comes and goes, and only then the
 * window that is shown is opened, sized and drawn to. The triangle's shaders go from GLSL to SPIR-V through Shaderc and back
 * through SPIRV-Cross, as the game's do for its OpenGL renderer.
 *
 * The first two thirds of the time the pointer is free and text is taken, then the pointer is captured.
 *   Window [seconds]
 */
public class Window {
    private static final int WIDTH = 854, HEIGHT = 480;
    private static final long HIDDEN_WINDOW = SDL_WINDOW_HIDDEN | SDL_WINDOW_UTILITY | SDL_WINDOW_NOT_FOCUSABLE;

    private static final String VERTEX_SHADER =
        "#version 450\n" +
        "const vec2 corners[3] = vec2[](vec2(-0.5, -0.5), vec2(0.5, -0.5), vec2(0.0, 0.5));\n" +
        "void main() { gl_Position = vec4(corners[gl_VertexIndex], 0.0, 1.0); }\n";
    private static final String FRAGMENT_SHADER =
        "#version 450\n" +
        "layout(location = 0) out vec4 color;\n" +
        "void main() { color = vec4(0.2, 0.6, 1.0, 1.0); }\n";

    private static int keys, buttons, moves, texts, fingers;
    private static int width, height;
    private static boolean open = true, minimized;

    public static void main(String[] args) {
        final int seconds = args.length > 0 ? Integer.parseInt(args[0]) : 12;

        SDL_LogOutputFunction log = SDL_LogOutputFunction.create((data, category, priority, message) ->
            System.out.println("SDL log " + category + "/" + priority + ": " + memUTF8(message)));
        SDL_SetLogOutputFunction(log, NULL);

        check(SDL_Init(SDL_INIT_VIDEO), "SDL_Init");
        int version = SDL_GetVersion();
        System.out.println("sdl " + version / 1000000 + "." + version / 1000 % 1000 + "." + version % 1000 + " driver " + SDL_GetCurrentVideoDriver() + " lwjgl " + org.lwjgl.Version.getVersion());

        int display = SDL_GetPrimaryDisplay();
        SDL_DisplayMode mode = SDL_GetDesktopDisplayMode(display);
        System.out.println("display " + SDL_GetDisplayName(display) + " " + mode.w() + "x" + mode.h() + " at " + mode.refresh_rate() + " Hz");

        boolean vulkan = SDL_Vulkan_LoadLibrary((CharSequence) null);
        System.out.println("vulkan " + vulkan + ", extensions " + SDL_Vulkan_GetInstanceExtensions() + ": " + SDL_GetError());

        FunctionProvider gl = GL.getFunctionProvider();
        String path = ((SharedLibrary) gl).getPath();
        check(SDL_GL_LoadLibrary(path), "SDL_GL_LoadLibrary " + path);
        System.out.println("gl library " + path + ", glGetError the same through both: " + (gl.getFunctionAddress("glGetError") == SDL_GL_GetProcAddress("glGetError")));

        long utility = createWindow("Utility", 320, 480, HIDDEN_WINDOW);
        long context = SDL_GL_CreateContext(utility);
        check(context != NULL, "SDL_GL_CreateContext");
        check(SDL_GL_MakeCurrent(utility, context), "SDL_GL_MakeCurrent on the hidden window");
        SDL_DestroyWindow(createWindow("Test", 320, 480, HIDDEN_WINDOW));
        GL.createCapabilities();
        System.out.println("GL " + glGetString(GL_VERSION) + " | " + glGetString(GL_RENDERER));
        int program = createProgram();
        glBindVertexArray(glGenVertexArrays());

        long window = createWindow("Nexira", WIDTH, HEIGHT, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY);
        // The game leaves fullscreen and sizes the window right after opening it, and believes this size until it is told
        SDL_SetWindowFullscreen(window, false);
        SDL_SetWindowSize(window, WIDTH, HEIGHT);
        SDL_SetWindowPosition(window, 100, 100);
        width = WIDTH;
        height = HEIGHT;

        check(SDL_GL_MakeCurrent(window, context), "SDL_GL_MakeCurrent on the shown window");
        check(SDL_GL_SetSwapInterval(1), "SDL_GL_SetSwapInterval");

        SDL_SetClipboardText("clipboard \u043e\u043a");
        System.out.println("clipboard round trip " + "clipboard \u043e\u043a".equals(SDL_GetClipboardText()));
        SDL_StartTextInput(window);

        IntBuffer w = BufferUtils.createIntBuffer(1), h = BufferUtils.createIntBuffer(1);
        ByteBuffer middle = BufferUtils.createByteBuffer(4), corner = BufferUtils.createByteBuffer(4);
        SDL_Event event = SDL_Event.create();
        long start = System.nanoTime(), lastReport = start;
        boolean captured = false;
        int frames = 0;

        while (open && System.nanoTime() - start < seconds * 1_000_000_000L) {
            while (SDL_PollEvent(event)) report(event);
            if (frames == 0) {
                SDL_GetWindowSizeInPixels(window, w, h);
                System.out.println("after the first poll the window is " + w.get(0) + "x" + h.get(0) + ", the events said " + width + "x" + height);
            }

            double t = (System.nanoTime() - start) / 1e9;
            if (!captured && t > seconds * 2 / 3.0) {
                captured = true;
                SDL_StopTextInput(window);
                SDL_WarpMouseInWindow(window, width / 2f, height / 2f);
                System.out.println("pointer captured: " + SDL_SetWindowRelativeMouseMode(window, true));
            }

            float r = (float) (0.5 + 0.5 * Math.sin(t * 2.0));
            glViewport(0, 0, width, height);
            glClearColor(r, 0.2f, 0.1f, 1f);
            glClear(GL_COLOR_BUFFER_BIT);
            glUseProgram(program);
            glDrawArrays(GL_TRIANGLES, 0, 3);
            frames++;

            long now = System.nanoTime();
            if (now - lastReport >= 1_000_000_000L) {
                glReadPixels(width / 2, height / 2, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, middle);
                glReadPixels(1, 1, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, corner);
                System.out.println(String.format("t=%.1fs frames=%d triangle wanted=(51,153,255) read=%s background wanted=(%d,51,26) read=%s gl error %d%s events key=%d text=%d button=%d move=%d finger=%d",
                    t, frames, rgb(middle), Math.round(r * 255), rgb(corner), glGetError(), minimized ? " minimized" : "", keys, texts, buttons, moves, fingers));
                lastReport = now;
            }

            if (!SDL_GL_SwapWindow(window)) System.out.println("swap failed: " + SDL_GetError());
        }

        System.out.println("done after " + frames + " frames");
        // The order the game shuts down in: the context first, then the windows
        SDL_GL_DestroyContext(context);
        SDL_DestroyWindow(utility);
        SDL_DestroyWindow(window);
        SDL_GL_UnloadLibrary();
        SDL_Quit();
        System.out.println("closed");
    }

    private static long createWindow(String title, int width, int height, long flags) {
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
        SDL_GL_SetAttribute(SDL_GL_FRAMEBUFFER_SRGB_CAPABLE, 1);
        long window = SDL_CreateWindow(title, width, height, SDL_WINDOW_OPENGL | flags);
        check(window != NULL, "SDL_CreateWindow " + title);
        return window;
    }

    private static void check(boolean ok, String what) {
        if (!ok) throw new IllegalStateException(what + " failed: " + SDL_GetError());
    }

    private static String rgb(ByteBuffer pixel) {
        return "(" + (pixel.get(0) & 0xFF) + "," + (pixel.get(1) & 0xFF) + "," + (pixel.get(2) & 0xFF) + ")";
    }

    private static void report(SDL_Event event) {
        switch (event.type()) {
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP: {
                SDL_KeyboardEvent key = event.key();
                keys++;
                System.out.println("key " + SDL_GetKeyName(key.key()) + " scancode " + key.scancode() + (key.down() ? key.repeat() ? " repeat" : " down" : " up") + " mod " + key.mod());
                break;
            }
            case SDL_EVENT_TEXT_INPUT:
                texts++;
                System.out.println("text " + event.text().textString());
                break;
            case SDL_EVENT_MOUSE_MOTION: {
                SDL_MouseMotionEvent motion = event.motion();
                // A swipe is a hundred of these, the first few of each hundred say enough
                if (moves++ % 100 < 3) System.out.println("motion at " + motion.x() + "," + motion.y() + " by " + motion.xrel() + "," + motion.yrel());
                break;
            }
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
            case SDL_EVENT_MOUSE_BUTTON_UP: {
                SDL_MouseButtonEvent button = event.button();
                buttons++;
                System.out.println("button " + button.button() + (button.down() ? " down" : " up") + " at " + button.x() + "," + button.y());
                break;
            }
            case SDL_EVENT_MOUSE_WHEEL: {
                SDL_MouseWheelEvent wheel = event.wheel();
                System.out.println("wheel " + wheel.x() + "," + wheel.y());
                break;
            }
            case SDL_EVENT_FINGER_DOWN:
            case SDL_EVENT_FINGER_UP:
            case SDL_EVENT_FINGER_MOTION: {
                SDL_TouchFingerEvent finger = event.tfinger();
                if (fingers++ % 100 < 3) System.out.println("finger " + finger.fingerID() + " at " + finger.x() + "," + finger.y());
                break;
            }
            case SDL_EVENT_WINDOW_RESIZED:
                width = event.window().data1();
                height = event.window().data2();
                System.out.println("resized " + width + "x" + height);
                break;
            case SDL_EVENT_WINDOW_MOVED:
                System.out.println("moved " + event.window().data1() + "," + event.window().data2());
                break;
            case SDL_EVENT_WINDOW_MINIMIZED:
                minimized = true;
                System.out.println("minimized");
                break;
            case SDL_EVENT_WINDOW_RESTORED:
                minimized = false;
                System.out.println("restored");
                break;
            case SDL_EVENT_WINDOW_FOCUS_GAINED:
                System.out.println("focus gained");
                break;
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                System.out.println("focus lost");
                break;
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
            case SDL_EVENT_QUIT:
                System.out.println("asked to close");
                open = false;
                break;
            default:
                System.out.println("event 0x" + Integer.toHexString(event.type()));
        }
    }

    private static int createProgram() {
        int program = glCreateProgram();
        glAttachShader(program, compile(GL_VERTEX_SHADER, throughSpirv(shaderc_glsl_vertex_shader, VERTEX_SHADER)));
        glAttachShader(program, compile(GL_FRAGMENT_SHADER, throughSpirv(shaderc_glsl_fragment_shader, FRAGMENT_SHADER)));
        glLinkProgram(program);
        if (glGetProgrami(program, GL_LINK_STATUS) != GL_TRUE) throw new IllegalStateException("link: " + glGetProgramInfoLog(program));
        System.out.println("shaders compiled through SPIR-V and linked");
        return program;
    }

    private static int compile(int type, String source) {
        int shader = glCreateShader(type);
        glShaderSource(shader, source);
        glCompileShader(shader);
        if (glGetShaderi(shader, GL_COMPILE_STATUS) != GL_TRUE) throw new IllegalStateException("compile: " + glGetShaderInfoLog(shader) + "\n" + source);
        return shader;
    }

    private static String throughSpirv(int kind, String source) {
        long compiler = shaderc_compiler_initialize(), options = shaderc_compile_options_initialize();
        shaderc_compile_options_set_target_env(options, shaderc_target_env_vulkan, shaderc_env_version_vulkan_1_2);
        long result = shaderc_compile_into_spv(compiler, source, kind, "test", "main", options);
        if (shaderc_result_get_compilation_status(result) != shaderc_compilation_status_success) throw new IllegalStateException("shaderc: " + shaderc_result_get_error_message(result));

        PointerBuffer pointer = BufferUtils.createPointerBuffer(1);
        IntBuffer spirv = shaderc_result_get_bytes(result).asIntBuffer();
        spvc(spvc_context_create(pointer), "spvc_context_create");
        long context = pointer.get(0);
        spvc(spvc_context_parse_spirv(context, spirv, spirv.remaining(), pointer), "spvc_context_parse_spirv");
        spvc(spvc_context_create_compiler(context, SPVC_BACKEND_GLSL, pointer.get(0), SPVC_CAPTURE_MODE_TAKE_OWNERSHIP, pointer), "spvc_context_create_compiler");
        long back = pointer.get(0);
        spvc(spvc_compiler_create_compiler_options(back, pointer), "spvc_compiler_create_compiler_options");
        long target = pointer.get(0);
        spvc_compiler_options_set_uint(target, SPVC_COMPILER_OPTION_GLSL_VERSION, 330);
        spvc_compiler_options_set_bool(target, SPVC_COMPILER_OPTION_GLSL_ES, false);
        spvc_compiler_options_set_bool(target, SPVC_COMPILER_OPTION_GLSL_ENABLE_420PACK_EXTENSION, false);
        spvc(spvc_compiler_install_compiler_options(back, target), "spvc_compiler_install_compiler_options");
        spvc(spvc_compiler_compile(back, pointer), "spvc_compiler_compile");
        String glsl = memASCII(pointer.get(0));

        spvc_context_destroy(context);
        shaderc_result_release(result);
        shaderc_compile_options_release(options);
        shaderc_compiler_release(compiler);
        return glsl;
    }

    private static void spvc(int result, String what) {
        if (result != SPVC_SUCCESS) throw new IllegalStateException(what + " returned " + result);
    }
}
