// The map's angles and lengths, as the game's code has them inline: 256ths
// of a turn from a table of slopes, and lengths without a square root.
#ifndef E2150_ANGLES_H
#define E2150_ANGLES_H

#include <windows.h>
#include <math.h>

// The angle of a slope, in 256ths of a turn: by 256 times the slope, -256 to
// 256
extern "C" const int g_arc_tangents[257];

// The nearest whole number, by the FPU
static __forceinline void nearest(float value, int *at)
{
#ifdef PORT
    *at = moon_fistp(value);
#else
    __asm {
        fld value
        mov eax, at
        fistp dword ptr [eax]
    }
#endif
}

// A part of a distance, by a direction's sine or cosine, the nearest whole
static __forceinline void part_of(float part, int distance, int *at)
{
    nearest(part * distance, at);
}

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

// About how long a way is: the longer of its two and half the other
static __forceinline int length_of(int x, int y)
{
    if (x < y)
        return x / 2 + y;
    return y / 2 + x;
}

// And of three: the longest, half the next and a quarter of the last
static __forceinline int length_of(int x, int y, int z)
{
    if (x > z) {
        if (x > y) {
            if (y > z)
                return x + y / 2 + z / 4;
            return x + y / 4 + z / 2;
        }
        return y + x / 2 + z / 4;
    }
    if (z > y) {
        if (y > x)
            return z + x / 4 + y / 2;
        return z + x / 2 + y / 4;
    }
    return y + x / 4 + z / 2;
}

// The angle of a way: 0 up, 0x40 right
static __forceinline int angle_of(int x, int y)
{
    if (!y)
        return x < 0 ? 0xc0 : 0x40;
    if (!x)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return g_arc_tangents[y * 256 / x] + 0x40;
            return 0x80 - g_arc_tangents[x * 256 / y];
        }
        if (x > -y)
            return 0x40 - g_arc_tangents[-(y * 256 / x)] & 0xff;
        return g_arc_tangents[-(x * 256 / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - g_arc_tangents[-(y * 256 / x)];
        return g_arc_tangents[-(x * 256 / y)] + 0x80;
    }
    if (x < y)
        return g_arc_tangents[y * 256 / x] + 0xc0;
    return 0x100 - g_arc_tangents[x * 256 / y];
}

// The same from a point to another. Not by the one above: the compiler would keep
// its values in other registers than the original does
static inline int angle_to(int from_x, int from_y, int to_x, int to_y)
{
    int x = to_x - from_x;
    int y = to_y - from_y;
    if (!y)
        return x < 0 ? 0xc0 : 0x40;
    if (!x)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return g_arc_tangents[y * 256 / x] + 0x40;
            return 0x80 - g_arc_tangents[x * 256 / y];
        }
        if (x > -y)
            return 0x40 - g_arc_tangents[-(y * 256 / x)] & 0xff;
        return g_arc_tangents[-(x * 256 / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - g_arc_tangents[-(y * 256 / x)];
        return g_arc_tangents[-(x * 256 / y)] + 0x80;
    }
    if (x < y)
        return g_arc_tangents[y * 256 / x] + 0xc0;
    return 0x100 - g_arc_tangents[x * 256 / y];
}

// The angle up a slope: how much higher, and how far
static __forceinline int slope_of(int up, int far_off)
{
    if (!up)
        return 0;
    if (!far_off)
        return up < 0 ? -0x40 : 0x40;
    if (up > 0) {
        if (up < far_off)
            return g_arc_tangents[up * 256 / far_off];
        return 0x40 - g_arc_tangents[far_off * 256 / up];
    }
    if (-up < far_off)
        return -g_arc_tangents[-(up * 256 / far_off)];
    return g_arc_tangents[-(far_off * 256 / up)] - 0x40;
}

#endif
