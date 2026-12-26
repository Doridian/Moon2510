// Pictures of chosen frames, as the game itself reads its screen.
//
// MOON_PICTURES=N[,N...]: the world ticks whose frames to keep, each the first
// drawn after it. MOON_PICTURES_DIR: where to, TICK.bmp, for tools/frames.py. Beside them
// pointed.txt: what the game found under the pointer in each, by its place on the map.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include "../platform/system.h"
#include "windows_more.h"
#include "../../src/objects.h"
#include "../../src/renderer.h"
#include "play/trace.h"

extern "C" DWORD g_world_tick;
extern "C" MapObject *g_object_under_mouse;

static std::vector<DWORD> g_wanted;     // the ticks still to come
static long g_tick = -1;                // the one the frame that's being drawn is of
static int (*g_real_begin)(const Colour *, int);
static int (*g_real_end)(int);

static void put(std::vector<uint8_t> *to, uint32_t value, int bytes)
{
    for (int i = 0; i < bytes; i++)
        to->push_back((uint8_t)(value >> i * 8));
}

// 24 bits a pixel, blue first, the bottom row first
static bool write_picture(const char *path, const DWORD *pixels, unsigned width, unsigned height)
{
    unsigned row = (width * 3 + 3) / 4 * 4;
    std::vector<uint8_t> file;
    file.reserve(54 + row * height);
    put(&file, 0x4d42, 2);
    put(&file, 54 + row * height, 4);
    put(&file, 0, 4);
    put(&file, 54, 4);
    put(&file, 40, 4);
    put(&file, width, 4);
    put(&file, height, 4);
    put(&file, 1, 2);
    put(&file, 24, 2);
    put(&file, 0, 4);
    put(&file, row * height, 4);
    for (int i = 0; i < 4; i++)
        put(&file, 0, 4);
    for (unsigned y = height; y-- > 0;) {
        for (unsigned x = 0; x < width; x++) {
            DWORD pixel = pixels[y * width + x];
            put(&file, pixel >> 16 & 0xff, 1);
            put(&file, pixel >> 8 & 0xff, 1);
            put(&file, pixel & 0xff, 1);
        }
        put(&file, 0, (int)(row - width * 3));
    }
    FILE *out = platform::os::open_stream(path, "wb");
    if (!out)
        return false;
    bool good = fwrite(file.data(), 1, file.size(), out) == file.size();
    return fclose(out) == 0 && good;
}

static int begin_frame(const Colour *colour, int clear)
{
    for (size_t i = 0; i < g_wanted.size(); i++)
        if (g_wanted[i] == g_world_tick) {
            g_tick = (long)g_wanted[i];
            g_wanted.erase(g_wanted.begin() + (long)i);
            break;
        }
    return g_real_begin(colour, clear);
}

static void note_pointed(const std::string &directory)
{
    FILE *out = fopen((directory + "/pointed.txt").c_str(), "a");
    if (!out)
        return say("pictures: can't write what's pointed at\n");
    if (const MapObject *object = g_object_under_mouse)
        fprintf(out, "%ld: %d, %d, %d\n", g_tick, (int)object->position.x, (int)object->position.y, (int)object->position.z);
    else
        fprintf(out, "%ld: nothing\n", g_tick);
    fclose(out);
}

static int end_frame(int show)
{
    if (g_tick >= 0 && show) {
        std::vector<DWORD> pixels(g_device_width * g_device_height);
        g_read_screen(0, 0, (int)g_device_width - 1, (int)g_device_height - 1, pixels.data());
        std::string path = std::string(platform::os::environment("MOON_PICTURES_DIR")) + "/" + std::to_string(g_tick) + ".bmp";
        if (!write_picture(path.c_str(), pixels.data(), g_device_width, g_device_height))
            say("pictures: can't write one\n");
        note_pointed(getenv("MOON_PICTURES_DIR"));
        g_tick = -1;
    }
    return g_real_end(show);
}

// Before each frame: the renderer's two functions are ours, if there are pictures to make
void pictures_before_frame()
{
    static bool asked;
    if (!asked) {
        asked = true;
        const char *ticks = getenv("MOON_PICTURES");
        for (const char *at = getenv("MOON_PICTURES_DIR") ? ticks : 0; at && *at; at = strchr(at, ','), at += at != 0)
            g_wanted.push_back((DWORD)atoi(at));
    }
    if (g_wanted.empty() || !g_begin_frame || g_begin_frame == begin_frame)
        return;
    g_real_begin = g_begin_frame;
    g_real_end = g_end_frame;
    g_begin_frame = begin_frame;
    g_end_frame = end_frame;
}
