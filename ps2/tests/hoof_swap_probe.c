/* Linux / Qt OpenGL stock Play! scanout observer. Sample the gameplay image
 * immediately before the emulator presents it. The shipping ISO is untouched. */
#define _GNU_SOURCE
#include <GL/gl.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

void _ZN14QOpenGLContext11swapBuffersEP8QSurface(void *context, void *surface)
{
    static void (*swap)(void *, void *);
    static FILE *trace;
    static uint8_t *pixels;
    static size_t capacity;
    GLint viewport[4];
    if (!swap) {
        swap = dlsym(RTLD_NEXT, "_ZN14QOpenGLContext11swapBuffersEP8QSurface");
        trace = fopen(getenv("HOOF_REFRESH_TRACE"), "w");
        if (!swap || !trace) abort();
        fputs("time,field_hash\n", trace);
    }
    glGetIntegerv(GL_VIEWPORT, viewport);
    int width = viewport[2] * 9 / 10, height = viewport[3] / 2;
    if (width > 0 && height > 0) {
        size_t size = (size_t)width * height * 4;
        if (size > capacity) {
            pixels = realloc(pixels, size);
            if (!pixels) abort();
            capacity = size;
        }
        glReadPixels(viewport[0] + viewport[2] / 20, viewport[1] + viewport[3] / 4,
                     width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
        uint32_t hash = 2166136261u;
        for (int y = 0; y < height; y += 3) {
            for (int x = 0; x < width; x += 3) {
                const uint8_t *rgb = pixels + 4 * ((size_t)y * width + x);
                for (int c = 0; c < 3; c++) hash = (hash ^ rgb[c]) * 16777619u;
            }
        }
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        fprintf(trace, "%ld.%09ld,%08x\n", (long)now.tv_sec, now.tv_nsec, hash);
        fflush(trace);
    }
    swap(context, surface);
}
