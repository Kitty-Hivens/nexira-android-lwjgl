/*
 * Renders sky.frag headless on a device through a GL library that provides EGL (MobileGL), at a few moments
 * in time, and writes each frame as a PPM. Prints the time a frame takes, so the shader doubles as a load.
 *   skytest <libMobileGL.so> <sky.vert> <sky.frag> <width> <height> <cloud> <outdir> <t> [t...]
 */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>

typedef unsigned GLenum; typedef unsigned GLuint; typedef int GLint; typedef int GLsizei; typedef char GLchar;
typedef GLuint (*fCreateShader)(GLenum); typedef void (*fShaderSource)(GLuint, GLsizei, const GLchar *const *, const GLint *);
typedef void (*fCompileShader)(GLuint); typedef void (*fGetShaderiv)(GLuint, GLenum, GLint *);
typedef void (*fGetShaderInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *); typedef GLuint (*fCreateProgram)(void);
typedef void (*fAttachShader)(GLuint, GLuint); typedef void (*fLinkProgram)(GLuint); typedef void (*fGetProgramiv)(GLuint, GLenum, GLint *);
typedef void (*fGetProgramInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *); typedef void (*fUseProgram)(GLuint);
typedef GLint (*fGetUniformLocation)(GLuint, const GLchar *); typedef void (*fUniform1f)(GLint, float); typedef void (*fUniform2f)(GLint, float, float);
typedef void (*fGenVertexArrays)(GLsizei, GLuint *); typedef void (*fBindVertexArray)(GLuint); typedef void (*fDrawArrays)(GLenum, GLint, GLsizei);
typedef void (*fViewport)(GLint, GLint, GLsizei, GLsizei); typedef void (*fFinish)(void);
typedef void (*fReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *); typedef GLenum (*fGetError)(void);
typedef const unsigned char *(*fGetString)(GLenum);

static void *gp;
#define GL(T, n) f##T n = (f##T)((void *(*)(const char *))gp)("gl" #n); if (!n) { printf("missing gl" #n "\n"); return 2; }

static char *slurp(const char *path) {
    FILE *f = fopen(path, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *s = malloc(n + 1); fread(s, 1, n, f); s[n] = 0; fclose(f); return s;
}
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }

int main(int argc, char **argv) {
    if (argc < 9) { printf("usage: skytest lib vert frag w h cloud outdir t...\n"); return 1; }
    int W = atoi(argv[4]), H = atoi(argv[5]); float cloud = (float)atof(argv[6]); const char *outdir = argv[7];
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

    GL(CreateShader, CreateShader) GL(ShaderSource, ShaderSource) GL(CompileShader, CompileShader) GL(GetShaderiv, GetShaderiv)
    GL(GetShaderInfoLog, GetShaderInfoLog) GL(CreateProgram, CreateProgram) GL(AttachShader, AttachShader) GL(LinkProgram, LinkProgram)
    GL(GetProgramiv, GetProgramiv) GL(GetProgramInfoLog, GetProgramInfoLog) GL(UseProgram, UseProgram) GL(GetUniformLocation, GetUniformLocation)
    GL(Uniform1f, Uniform1f) GL(Uniform2f, Uniform2f) GL(GenVertexArrays, GenVertexArrays) GL(BindVertexArray, BindVertexArray)
    GL(DrawArrays, DrawArrays) GL(Viewport, Viewport) GL(Finish, Finish) GL(ReadPixels, ReadPixels) GL(GetError, GetError) GL(GetString, GetString)
    printf("%s | %s\n", GetString(0x1F01), GetString(0x1F02));

    GLuint prog = CreateProgram();
    for (int i = 0; i < 2; i++) {
        char *src = slurp(argv[2 + i]); if (!src) { printf("cannot read %s\n", argv[2 + i]); return 4; }
        GLuint sh = CreateShader(i == 0 ? 0x8B31 : 0x8B30);
        ShaderSource(sh, 1, (const GLchar *const *)&src, NULL); CompileShader(sh);
        GLint ok = 0; GetShaderiv(sh, 0x8B81, &ok);
        char log[8192]; GLsizei len = 0; GetShaderInfoLog(sh, sizeof log, &len, log);
        if (len > 0) printf("%s shader log:\n%s\n", i == 0 ? "vertex" : "fragment", log);
        if (!ok) { printf("compile failed\n"); return 5; }
        AttachShader(prog, sh);
    }
    LinkProgram(prog); GLint ok = 0; GetProgramiv(prog, 0x8B82, &ok);
    if (!ok) { char log[8192]; GLsizei len; GetProgramInfoLog(prog, sizeof log, &len, log); printf("link failed:\n%s\n", log); return 6; }
    UseProgram(prog);
    GLint uRes = GetUniformLocation(prog, "uRes"), uTime = GetUniformLocation(prog, "uTime"), uCloud = GetUniformLocation(prog, "uCloud");
    GLuint vao; GenVertexArrays(1, &vao); BindVertexArray(vao); Viewport(0, 0, W, H);
    Uniform2f(uRes, (float)W, (float)H); Uniform1f(uCloud, cloud);
    unsigned char *px = malloc((size_t)W * H * 4);
    for (int i = 8; i < argc; i++) {
        float t = (float)atof(argv[i]); Uniform1f(uTime, t);
        /* one frame at a time: a batch of heavy draws is what makes a mobile GPU give up on the submission */
        double t0 = now(); for (int k = 0; k < 5; k++) { DrawArrays(0x0004, 0, 3); Finish(); }
        double ms = (now() - t0) / 5;
        ReadPixels(0, 0, W, H, 0x1908, 0x1401, px);
        char path[512]; snprintf(path, sizeof path, "%s/sky_%s.ppm", outdir, argv[i]);
        FILE *f = fopen(path, "wb"); fprintf(f, "P6\n%d %d\n255\n", W, H);
        for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(px + ((size_t)y * W + x) * 4, 1, 3, f);
        fclose(f);
        printf("t=%s  %.1f ms/frame  glError=0x%x  -> %s\n", argv[i], ms, GetError(), path);
    }
    return 0;
}
