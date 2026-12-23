// Pictures of chosen ticks' frames, with hook/frames.cpp's settings: as the
// hook DLL has E2150_FRAMES, E2150_FRAMES_DIR and E2150_CAMERA, with both of
// its pins (the game's clock by the tick, and a frame for every tick). Only the
// .bmp of each: the calls aren't recorded here. E2150_FRAMES_PIN: the clock
// pinned without pictures.
#include "windows_more.h"
#include <string.h>
#include "../../hook/frames.h"
#include "../../hook/trace.h"

extern "C" {
extern DWORD DAT_00767a50;              // the world tick counter
extern int DAT_00740f20;                // ticks a second
extern int DAT_00a66d74;                // the clock's rate, in kHz
extern __int64 DAT_00759ef8;            // when the main thread's frame started
extern __int64 DAT_00759ee8;            // the longest without a frame; 0: one for every tick
extern int DAT_00759f2c;                // the frames drawn
extern float DAT_007518bc;              // how far is drawn
void FUN_005725c0(int x, int y, int z, int a, int b, int c, int level);

unsigned __int64 __real_FUN_006f3060();
void glGetIntegerv(unsigned what, int *values);
void glReadPixels(int x, int y, int width, int height, unsigned format, unsigned type, void *pixels);
void __real_glXSwapBuffers(void *display, unsigned long window);
}

static const DWORD FRAME_COUNTER = 0x100000;    // hook/frames.cpp's
static const char *g_frames = getenv("E2150_FRAMES");
static const bool g_pinned = g_frames || getenv("E2150_FRAMES_PIN");  // the clock (the pictures: both)
static DWORD g_ticks;
static volatile bool g_clockPinned;
static volatile unsigned __int64 g_clock;
static DWORD g_done;                    // the last tick with a picture

extern "C" unsigned __int64 __wrap_FUN_006f3060()
{
    return g_clockPinned ? g_clock : __real_FUN_006f3060();
}

void clock_step()
{
    if (!g_pinned)
        return;
    bool first = !g_clockPinned;
    if (first)
        g_clock = (unsigned __int64)0x10000 << 32;
    g_clock += (DWORD)(DAT_00a66d74 * 1000) / DAT_00740f20;
    g_clockPinned = true;
    if (first)
        DAT_00759ef8 = g_clock;
}

void frames_before_tick()
{
    if (g_frames) {
        DAT_00759ee8 = 0;
        DAT_00759f2c = FRAME_COUNTER + g_ticks;
        if (!g_ticks)
            DAT_007518bc = 1000.0f;
    }
    clock_step();
}

void frames_after_tick()
{
    const char *camera = getenv("E2150_CAMERA");
    int at[5];
    if (!g_ticks++ && camera
        && sscanf(camera, "%d,%d,%d,%d,%d", &at[0], &at[1], &at[2], &at[3], &at[4]) == 5)
        FUN_005725c0(at[0], at[1], at[2], at[3], at[4], 0, 0);
}

static bool wanted(DWORD tick)
{
    char text[16];
    sprintf(text, "%lu", (unsigned long)tick);
    size_t length = strlen(text);
    for (const char *p = g_frames; p && *p; p = strchr(p, ',') ? strchr(p, ',') + 1 : 0)
        if (!strncmp(p, text, length) && (!p[length] || p[length] == ','))
            return true;
    return false;
}

static void put(FILE *file, unsigned value, int bytes)
{
    for (; bytes; bytes--, value >>= 8)
        fputc(value & 0xff, file);
}

// The back buffer as it's about to be shown
extern "C" void __wrap_glXSwapBuffers(void *display, unsigned long window)
{
    const char *directory = getenv("E2150_FRAMES_DIR");
    DWORD tick = DAT_00767a50;
    if (g_ticks && directory && tick != g_done && wanted(tick)) {
        g_done = tick;
        int viewport[4];
        glGetIntegerv(0xba2, viewport);
        unsigned size = (viewport[2] * 3 + 3) / 4 * 4 * viewport[3];
        void *pixels = malloc(size);
        glReadPixels(0, 0, viewport[2], viewport[3], 0x80e0, 0x1401, pixels);
        char path[512];
        snprintf(path, sizeof path, "%s/%lu.bmp", directory, (unsigned long)tick);
        if (FILE *file = fopen(path, "wb")) {
            fputs("BM", file);
            put(file, 54 + size, 4), put(file, 0, 4), put(file, 54, 4), put(file, 40, 4);
            put(file, viewport[2], 4), put(file, viewport[3], 4), put(file, 1, 2), put(file, 24, 2);
            put(file, 0, 4), put(file, size, 4);
            for (int i = 0; i < 4; i++)
                put(file, 0, 4);
            fwrite(pixels, 1, size, file);
            fclose(file);
        }
        free(pixels);
    }
    __real_glXSwapBuffers(display, window);
}
