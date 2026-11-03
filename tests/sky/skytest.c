/*
 * Renders the sky headless on a device through a GL library that provides EGL (MobileGL): a cloud pass into a
 * texture, split into horizontal strips so that no single draw runs long enough for the driver to give up on it,
 * then the sky pass that lays the clouds over the stars. Writes each frame as a PPM and prints what it took.
 *   skytest <libMobileGL.so> <sky.vert> <sky.frag> <cloud.frag> <width> <height> <cloud> <strips> <outdir> <t> [t...]
 */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>

typedef unsigned GLenum; typedef unsigned GLuint; typedef int GLint; typedef int GLsizei; typedef char GLchar;
static void *gp;
#define FN(ret, name, args) typedef ret (*t_##name) args; static t_##name name;
FN(GLuint, glCreateShader, (GLenum)) FN(void, glShaderSource, (GLuint, GLsizei, const GLchar *const *, const GLint *))
FN(void, glCompileShader, (GLuint)) FN(void, glGetShaderiv, (GLuint, GLenum, GLint *))
FN(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) FN(GLuint, glCreateProgram, (void))
FN(void, glAttachShader, (GLuint, GLuint)) FN(void, glLinkProgram, (GLuint)) FN(void, glGetProgramiv, (GLuint, GLenum, GLint *))
FN(void, glGetProgramInfoLog, (GLuint, GLsizei, GLsizei *, GLchar *)) FN(void, glUseProgram, (GLuint))
FN(GLint, glGetUniformLocation, (GLuint, const GLchar *)) FN(void, glUniform1f, (GLint, float)) FN(void, glUniform2f, (GLint, float, float))
FN(void, glUniform1i, (GLint, GLint)) FN(void, glGenVertexArrays, (GLsizei, GLuint *)) FN(void, glBindVertexArray, (GLuint))
FN(void, glDrawArrays, (GLenum, GLint, GLsizei)) FN(void, glViewport, (GLint, GLint, GLsizei, GLsizei)) FN(void, glFinish, (void))
FN(void, glReadPixels, (GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *)) FN(GLenum, glGetError, (void))
FN(const unsigned char *, glGetString, (GLenum)) FN(void, glGenFramebuffers, (GLsizei, GLuint *)) FN(void, glBindFramebuffer, (GLenum, GLuint))
FN(void, glGenTextures, (GLsizei, GLuint *)) FN(void, glBindTexture, (GLenum, GLuint))
FN(void, glTexImage2D, (GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *))
FN(void, glTexParameteri, (GLenum, GLenum, GLint)) FN(void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint))
FN(GLenum, glCheckFramebufferStatus, (GLenum)) FN(void, glScissor, (GLint, GLint, GLsizei, GLsizei)) FN(void, glEnable, (GLenum))
FN(void, glDisable, (GLenum)) FN(void, glActiveTexture, (GLenum)) FN(void, glClearColor, (float, float, float, float)) FN(void, glClear, (GLenum))
#define LOAD(n) n = (t_##n)((void *(*)(const char *))gp)(#n); if (!n) { printf("missing " #n "\n"); return 2; }

static char *slurp(const char *path) {
    FILE *f = fopen(path, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *s = malloc(n + 1); fread(s, 1, n, f); s[n] = 0; fclose(f); return s;
}
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }

static GLuint program(const char *vertPath, const char *fragPath) {
    GLuint prog = glCreateProgram();
    const char *paths[2] = { vertPath, fragPath };
    for (int i = 0; i < 2; i++) {
        char *src = slurp(paths[i]); if (!src) { printf("cannot read %s\n", paths[i]); exit(4); }
        GLuint sh = glCreateShader(i == 0 ? 0x8B31 : 0x8B30);
        glShaderSource(sh, 1, (const GLchar *const *)&src, NULL); glCompileShader(sh);
        GLint ok = 0; glGetShaderiv(sh, 0x8B81, &ok);
        char log[8192]; GLsizei len = 0; glGetShaderInfoLog(sh, sizeof log, &len, log);
        if (!ok) { printf("%s failed:\n%s\n", paths[i], log); exit(5); }
        glAttachShader(prog, sh);
    }
    glLinkProgram(prog); GLint ok = 0; glGetProgramiv(prog, 0x8B82, &ok);
    if (!ok) { char log[8192]; GLsizei len; glGetProgramInfoLog(prog, sizeof log, &len, log); printf("link failed:\n%s\n", log); exit(6); }
    return prog;
}

int main(int argc, char **argv) {
    if (argc < 11) { printf("usage: skytest lib vert frag cloudfrag w h cloud strips outdir t...\n"); return 1; }
    int W = atoi(argv[5]), H = atoi(argv[6]); float cloud = (float)atof(argv[7]); int strips = atoi(argv[8]); const char *outdir = argv[9];
    void *h = dlopen(argv[1], RTLD_NOW | RTLD_GLOBAL); if (!h) { printf("dlopen: %s\n", dlerror()); return 1; }
    EGLDisplay (*eglGetDisplay_)(EGLNativeDisplayType) = dlsym(h, "eglGetDisplay");
    EGLBoolean (*eglInitialize_)(EGLDisplay, EGLint *, EGLint *) = dlsym(h, "eglInitialize");
    EGLBoolean (*eglBindAPI_)(EGLenum) = dlsym(h, "eglBindAPI");
    EGLBoolean (*eglChooseConfig_)(EGLDisplay, const EGLint *, EGLConfig *, EGLint, EGLint *) = dlsym(h, "eglChooseConfig");
    EGLSurface (*eglCreatePbufferSurface_)(EGLDisplay, EGLConfig, const EGLint *) = dlsym(h, "eglCreatePbufferSurface");
    EGLContext (*eglCreateContext_)(EGLDisplay, EGLConfig, EGLContext, const EGLint *) = dlsym(h, "eglCreateContext");
    EGLBoolean (*eglMakeCurrent_)(EGLDisplay, EGLSurface, EGLSurface, EGLContext) = dlsym(h, "eglMakeCurrent");
    gp = dlsym(h, "eglGetProcAddress");
    EGLDisplay d = eglGetDisplay_(EGL_DEFAULT_DISPLAY); EGLint a, b; eglInitialize_(d, &a, &b); eglBindAPI_(EGL_OPENGL_API);
    const EGLint ca[] = { EGL_SURFACE_TYPE, EGL_PBUFFER_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8,
                          EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_DEPTH_SIZE, 24, EGL_NONE };
    EGLConfig cfg; EGLint n; eglChooseConfig_(d, ca, &cfg, 1, &n);
    const EGLint pb[] = { EGL_WIDTH, W, EGL_HEIGHT, H, EGL_NONE };
    EGLSurface s = eglCreatePbufferSurface_(d, cfg, pb);
    const EGLint cx[] = { EGL_CONTEXT_MAJOR_VERSION, 4, EGL_CONTEXT_MINOR_VERSION, 6, EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE };
    EGLContext c = eglCreateContext_(d, cfg, EGL_NO_CONTEXT, cx);
    if (!eglMakeCurrent_(d, s, s, c)) { printf("no context\n"); return 3; }

    LOAD(glCreateShader) LOAD(glShaderSource) LOAD(glCompileShader) LOAD(glGetShaderiv) LOAD(glGetShaderInfoLog) LOAD(glCreateProgram)
    LOAD(glAttachShader) LOAD(glLinkProgram) LOAD(glGetProgramiv) LOAD(glGetProgramInfoLog) LOAD(glUseProgram) LOAD(glGetUniformLocation)
    LOAD(glUniform1f) LOAD(glUniform2f) LOAD(glUniform1i) LOAD(glGenVertexArrays) LOAD(glBindVertexArray) LOAD(glDrawArrays) LOAD(glViewport)
    LOAD(glFinish) LOAD(glReadPixels) LOAD(glGetError) LOAD(glGetString) LOAD(glGenFramebuffers) LOAD(glBindFramebuffer) LOAD(glGenTextures)
    LOAD(glBindTexture) LOAD(glTexImage2D) LOAD(glTexParameteri) LOAD(glFramebufferTexture2D) LOAD(glCheckFramebufferStatus) LOAD(glScissor)
    LOAD(glEnable) LOAD(glDisable) LOAD(glActiveTexture) LOAD(glClearColor) LOAD(glClear)
    printf("%s | %s\n", glGetString(0x1F01), glGetString(0x1F02));

    GLuint skyProg = program(argv[2], argv[3]), cloudProg = program(argv[2], argv[4]);
    GLuint vao; glGenVertexArrays(1, &vao); glBindVertexArray(vao);

    int CW = W / 2, CH = H / 2;                                  // the clouds are smooth, half the size is enough
    GLuint tex, fbo; glGenTextures(1, &tex); glBindTexture(0x0DE1, tex);
    glTexImage2D(0x0DE1, 0, 0x881A /* RGBA16F */, CW, CH, 0, 0x1908, 0x140B /* HALF_FLOAT */, NULL);
    glTexParameteri(0x0DE1, 0x2801, 0x2601); glTexParameteri(0x0DE1, 0x2800, 0x2601);
    glTexParameteri(0x0DE1, 0x2802, 0x812F); glTexParameteri(0x0DE1, 0x2803, 0x812F);
    glGenFramebuffers(1, &fbo); glBindFramebuffer(0x8D40, fbo);
    glFramebufferTexture2D(0x8D40, 0x8CE0, 0x0DE1, tex, 0);
    GLenum st = glCheckFramebufferStatus(0x8D40);
    printf("cloud target %dx%d RGBA16F, framebuffer status 0x%x (0x8cd5 is complete)\n", CW, CH, st);
    glBindFramebuffer(0x8D40, 0);

    unsigned char *px = malloc((size_t)W * H * 4);
    for (int i = 10; i < argc; i++) {
        float t = (float)atof(argv[i]);
        double t0 = now();
        // pass 1: the clouds, a strip at a time
        glBindFramebuffer(0x8D40, fbo); glViewport(0, 0, CW, CH); glUseProgram(cloudProg);
        glUniform2f(glGetUniformLocation(cloudProg, "uRes"), (float)CW, (float)CH);
        glUniform1f(glGetUniformLocation(cloudProg, "uTime"), t); glUniform1f(glGetUniformLocation(cloudProg, "uCloud"), cloud);
        glEnable(0x0C11 /* SCISSOR_TEST */);
        for (int k = 0; k < strips; k++) {
            int y0 = CH * k / strips, y1 = CH * (k + 1) / strips;
            glScissor(0, y0, CW, y1 - y0); glDrawArrays(0x0004, 0, 3); glFinish();
        }
        glDisable(0x0C11);
        double t1 = now();
        // pass 2: the sky over the default framebuffer
        glBindFramebuffer(0x8D40, 0); glViewport(0, 0, W, H); glUseProgram(skyProg);
        glUniform2f(glGetUniformLocation(skyProg, "uRes"), (float)W, (float)H);
        glUniform1f(glGetUniformLocation(skyProg, "uTime"), t); glUniform1f(glGetUniformLocation(skyProg, "uCloud"), cloud);
        glActiveTexture(0x84C0); glBindTexture(0x0DE1, tex); glUniform1i(glGetUniformLocation(skyProg, "uClouds"), 0);
        glDrawArrays(0x0004, 0, 3); glFinish();
        double t2 = now();
        glReadPixels(0, 0, W, H, 0x1908, 0x1401, px);
        char path[512]; snprintf(path, sizeof path, "%s/sky_%s.ppm", outdir, argv[i]);
        FILE *f = fopen(path, "wb"); fprintf(f, "P6\n%d %d\n255\n", W, H);
        for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(px + ((size_t)y * W + x) * 4, 1, 3, f);
        fclose(f);
        printf("t=%s  clouds %.0f ms (%d strips)  sky %.0f ms  glError=0x%x\n", argv[i], t1 - t0, strips, t2 - t1, glGetError());
    }
    return 0;
}
