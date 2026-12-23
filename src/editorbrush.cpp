// The map editor's modes and its brush (0x6a6e30, 0x6a7110, 0x6a7970 to
// 0x6a8180): what the mouse does, how large the brush is, and its shape. And
// the console's command that makes the ground from a picture (0x6a7d10).
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "editor.h"
#include "console.h"
#include "string.h"
#include "controls.h"
#include "widgets.h"
#include "marks.h"

extern "C" int DAT_0074119c;
extern "C" int DAT_007411a0;
extern "C" const WCHAR DAT_007536a8[];   // %u
extern "C" const char DAT_00740c9c[];    // %s %d
extern "C" const char DAT_00754470[];    // .bmp
extern "C" const char DAT_00754468[];    // %s.bmp
extern "C" int __stdcall FUN_004692a0(Class_0073a940 *level, int a);
extern "C" void __stdcall FUN_006b99b0(int shown);

// The modes, in the state's bits (DAT_00a66a1c)
enum {
    MODE_RESOURCES = 0x40,
    MODE_TUNNELS = 0x80,
    MODE_KINDS = 0x100,                 // the ground's kinds painted
    MODE_HEIGHTS = 0x200,
    MODE_OBJECTS = 0x400,               // an object put,
    MODE_LAID = 0x800,                  // or laid from one tile to another
    MODE_ALL = 0x3ffc0
};

static __forceinline void set_mode(unsigned mode)
{
    DAT_00a66a1c = DAT_00a66a1c & ~MODE_ALL | mode;
}

// --- the size ---------------------------------------------------------------

void Class_0073cd9c::FUN_006a6e30(int change)
{
    switch (change) {
    case 0:
        if (DAT_00753b80 >= 4)
            return;
        DAT_00753b80++;
        break;
    case 1:
        if (DAT_00753b80 == 0)
            return;
        DAT_00753b80--;
        break;
    }
    if (DAT_00a66a1c & MODE_HEIGHTS) {
        switch (DAT_00753b80) {
        case 0: field_898 = 2; break;
        case 1: field_898 = 4; break;
        case 2: field_898 = 8; break;
        case 3: field_898 = 12; break;
        case 4: field_898 = 24; break;
        }
        field_87c = field_898;
        if (change >= 0 && field_14d4[1]) {
            ((Class_0073b690 *)field_14d4[1]->FUN_0062a140(0x449))->FUN_006307c0(DAT_00753b80);
            field_8a0 = DAT_00753b80;
        }
        FUN_006a8180();
        return;
    }
    if (DAT_00a66a1c & MODE_TUNNELS) {
        switch (DAT_00753b80) {
        case 0: field_87c = 1; break;
        case 1: field_87c = 2; break;
        case 2: field_87c = 3; break;
        case 3:
            field_87c = 3;
            DAT_00753b80 = 2;
            break;
        }
        for (int i = 0; i < 3; i++)
            ((Class_0073b264 *)field_14d4[4]->FUN_0062a140(0x4cd + i))
                ->FUN_0062d470(i == DAT_00753b80 ? 1 : 0);
        FUN_006a8180();
        return;
    }
    if (DAT_00a66a1c & (MODE_KINDS | MODE_RESOURCES | 0x18000)) {
        switch (DAT_00753b80) {
        case 0:
            if (DAT_00a66a1c & MODE_KINDS)
                DAT_00a66a28 = 1;       // a tile's corner alone
            else
                DAT_00753b80++;
            field_8ac = 1;
            break;
        case 1: field_8ac = 1; DAT_00a66a28 = 0; break;
        case 2: field_8ac = 3; DAT_00a66a28 = 0; break;
        case 3: field_8ac = 5; DAT_00a66a28 = 0; break;
        case 4: field_8ac = 7; DAT_00a66a28 = 0; break;
        }
        field_87c = field_8ac;
        if (change >= 0) {
            if (DAT_00a66a1c & MODE_KINDS && field_14d4[0]) {
                ((Class_0073b690 *)field_14d4[0]->FUN_0062a140(0x420))->FUN_006307c0(DAT_00753b80);
                field_8b0 = DAT_00753b80;
                FUN_006a8180();
                return;
            }
            if (field_14d4[3]) {
                ((Class_0073b690 *)field_14d4[3]->FUN_0062a140(0x48e))->FUN_006307c0(DAT_00753b80);
                field_8b4 = DAT_00753b80;
            }
        }
    }
    FUN_006a8180();
}

// --- the mode ---------------------------------------------------------------

// The pointer's picture for the kind of building to put
static __forceinline int building_mark(int kind)
{
    switch (kind) {
    case 0: return 0x3b;
    case 1: return 0x38;
    case 2: return 0x39;
    case 3: return 0x3a;
    }
    return 0;
}

void Class_0073cd9c::FUN_006a7110(unsigned mode)
{
    switch (DAT_00a66a1c & MODE_ALL) {  // the mode before let go of
    case MODE_TUNNELS:
        FUN_006b99b0(0);
        if (field_874)
            field_3c.FUN_0053b500();
        field_874 = 0;
        break;
    case MODE_OBJECTS:
        if (!(DAT_00a66a1c & 13) && field_8b8 > 0 && field_8c4 >= 0 && field_8ec
            && is_kind(field_8ec, 0x10101))
            field_3c.FUN_0053b500();
        break;
    case MODE_LAID:
        if (field_874)
            field_3c.FUN_0053b500();
        field_874 = 0;
        break;
    }
    field_8d8 = 1;
    switch (mode) {
    case 0:
        set_mode(0);
        field_87c = 1;
        break;
    case MODE_RESOURCES: {
        set_mode(MODE_RESOURCES);
        FUN_006a6e30(2);
        LSType_00715ff0 none;
        none.init();
        field_8f4 = 0;
        for (int y = DAT_00767abc->field_8.top; y < DAT_00767abc->field_8.bottom; y++)
            for (int x = DAT_00767abc->field_8.left; x < DAT_00767abc->field_8.right; x++)
                field_8f4 += DAT_009bc8b8[y][x];
        none.release();
        LSType_00715ff0 text;
        text.init();
        LS_00408f00(&text, DAT_007536a8, (unsigned)(field_8f4 * DAT_007411a0) / DAT_0074119c);
        field_14d4[3]->FUN_0062afc0(0x52d, &text);
        FUN_006be6f0();
        DAT_00a30474[0] = 0x37;
        text.release();
        break;
    }
    case MODE_TUNNELS:
        set_mode(MODE_TUNNELS);
        FUN_006b99b0(((Class_0073b264 *)field_14d4[4]->FUN_0062a140(0x4d7))->FUN_0062d460());
        DAT_00753b80 = field_f88;
        FUN_006a6e30(2);
        DAT_00a30474[0] = 12;
        DAT_00a30474[1] = 13;
        DAT_00a30474[2] = 12;
        break;
    case MODE_KINDS:
        set_mode(MODE_KINDS);
        field_878 = field_8a8;
        DAT_00753b80 = field_8b0;
        FUN_006a6e30(-1);
        FUN_006a7890(field_8a8);
        break;
    case MODE_HEIGHTS:
        set_mode(MODE_HEIGHTS);
        field_878 = field_894;
        DAT_00753b80 = field_8a0;
        FUN_006a6e30(-1);
        FUN_006a8180();
        FUN_006a7970(field_894);
        break;
    case MODE_OBJECTS: {
        set_mode(MODE_OBJECTS);
        int mark = building_mark(field_8b8);
        if (DAT_00a66a1c & 5)
            mark = 0x3b;
        DAT_00a30474[0] = mark;
        DAT_00a30474[1] = 0x3c;
        field_8d8 = 0;
        field_870 = 1;
        break;
    }
    case MODE_LAID:
        set_mode(MODE_LAID);
        field_87c = 0;
        if (field_8b4 == 1)
            field_3c.FUN_005393b0(1);
        else
            field_3c.FUN_00539310(1);
        field_8d8 = 0;
        field_874 = 1;
        break;
    case 0x1000:
        set_mode(0x1000);
        DAT_00a30474[0] = building_mark(field_8b8);
        DAT_00a30474[1] = 0x3c;
        field_8d8 = 0;
        field_870 = 1;
        break;
    case 0x2000:
        set_mode(0x2000);
        field_8d8 = 0;
        field_870 = 1;
        field_87c = 1;
        field_8bc = 0x3a000008;
        DAT_00a30474[0] = 0x3b;
        DAT_00a30474[1] = 0x3c;
        break;
    case 0x4000:
        set_mode(0x4000);
        field_87c = 1;
        DAT_00a30474[0] = 0x36;
        break;
    case 0x8000:
        DAT_00a30474[0] = 0x32;
        set_mode(0x8000);
        FUN_006a6e30(2);
        field_e00 = 0;
        break;
    case 0x10000:
        set_mode(0x10000);
        FUN_006a6e30(2);
        field_b7c = 0;
        DAT_00a30474[0] = 0x35;
        break;
    }
}

// The button of one of the ways to change the heights pressed or not
#define PRESS(id, pressed)                                                      \
    ((Class_0073b264 *)field_14d4[1]->FUN_0062a140(id))->FUN_0062d470(pressed)

void Class_0073cd9c::FUN_006a7970(int shape)
{
    if (!(DAT_00a66a1c & MODE_HEIGHTS)) {
        ((Class_0073b520 *)child(DAT_00a3d25c, 0x210d))->FUN_00639e80(1);
        if (DAT_00a469c4)
            DAT_00a469c4->FUN_00629520(0);
        FUN_006a7110(MODE_HEIGHTS);
        DAT_00753b80 = field_8a0;
        FUN_006a6e30(-1);
    }
    switch (field_894) {
    case 0: PRESS(0x430, 0); break;
    case 1: PRESS(0x431, 0); break;
    case 2: PRESS(0x432, 0); break;
    case 3: PRESS(0x433, 0); break;
    case 4: PRESS(0x434, 0); break;
    case 5: PRESS(0x435, 0); break;
    case 6: PRESS(0x436, 0); break;
    case 7: PRESS(0x437, 0); break;
    case 8: PRESS(0x438, 0); break;
    }
    int mark = 0;
    field_878 = shape;
    field_894 = shape;
    switch (shape) {
    case 0: PRESS(0x430, 1); mark = 0x25; break;
    case 1: PRESS(0x431, 1); mark = 0x26; break;
    case 2: PRESS(0x432, 1); mark = 0x27; break;
    case 3: PRESS(0x433, 1); mark = 0x28; break;
    case 4: PRESS(0x434, 1); mark = 0x29; break;
    case 5: PRESS(0x435, 1); mark = 0x2a; break;
    case 6: PRESS(0x436, 1); mark = 0x2b; break;
    case 7: PRESS(0x437, 1); mark = 0x2c; break;
    case 8: PRESS(0x438, 1); mark = 0x2d; break;
    case 10: mark = 0x2f; break;
    }
    FUN_006a8180();
    DAT_00a30474[0] = mark;
}

// --- its shape --------------------------------------------------------------

// The brush's tiles within half its size of its middle set to an expression
// of their distance (distance, half), the others to 0; and 0 one tile beyond
#define ROUND(value)                                                            \
    {                                                                           \
        int x, y;                                                               \
        for (y = 0; y < field_87c; y++) {                                       \
            for (x = 0; x < field_87c; x++) {                                   \
                int half = field_87c / 2;                                       \
                double distance = sqrt((centre - y) * (centre - y)              \
                                       + (centre - x) * (centre - x));          \
                if (distance < half)                                            \
                    field_1148[y][x] = (BYTE)(int)(value);                      \
                else                                                            \
                    field_1148[y][x] = 0;                                       \
            }                                                                   \
            field_1148[y][x] = 0;                                               \
        }                                                                       \
        for (x = 0; x <= field_87c; x++)                                        \
            field_1148[y][x] = 0;                                               \
    }

void Class_0073cd9c::FUN_006a8180()
{
    int force = field_89c;
    if (DAT_00a66a1c & MODE_KINDS)
        return;
    float centre = (field_87c - 1) * 0.5f;
    switch (field_878) {
    case 0: {                           // a hill,
        float step = 3.1415925f / (field_87c + 1);
        ROUND(cos(distance * step) * force)
        break;
    }
    case 1:                             // a cone,
        ROUND((1.0f - distance / half) * force)
        break;
    case 2:
    case 7: {                           // a hill of random heights
        float step = 3.1415925f / (field_87c + 1);
        ROUND((land_random() - 0x3fff) * 6.1038882e-05f * (cos(distance * step) * force) + 100.0f)
        break;
    }
    case 3:
    case 6:                             // or a flat one
        ROUND(force)
        break;
    case 4:
        ROUND(1)
        break;
    case 5:
    case 8:
    case 10:
        ROUND(1)
        break;
    case 9: {                           // three tiles each way
        memset(field_1148, 0, sizeof field_1148);
        int middle = field_87c / 2;
        for (int y = middle - 1; y <= middle + 1; y++)
            for (int x = middle - 1; x <= middle + 1; x++)
                field_1148[y][x] = 1;
        break;
    }
    }
}

// --- the ground from a picture ----------------------------------------------

// A point of the ground at another height, and what stands on it with it
static __forceinline void set_ground(int x, int y, int height)
{
    int old = DAT_0099c8b8[y][x];
    DAT_0099c8b8[y][x] = height;
    tell_map(2, x, y, 0);
    DAT_0095c8b8[0][y][x] += height - old;
}

// The console's command: a picture's name (.bmp, 8 bits a pixel, not packed)
// and how much the ground rises for each step of its grey, 16 without. What
// the picture doesn't cover is as high as its edge
extern "C" int __stdcall FUN_006a7d10(const char *text)
{
    RECT edges = DAT_00767abc->field_8;
    int most = -1000, least = 1000;
    char name[64];
    int scale;
    int count = sscanf(text, DAT_00740c9c, name, &scale);
    if (!count)
        return 0;
    if (count == 1)
        scale = 16;
    if (!strstr(name, DAT_00754470))
        sprintf(name, DAT_00754468, name);
    HANDLE file = CreateFileA(name, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE)
        return 0;
    DWORD size = GetFileSize(file, 0);
    BYTE *picture = (BYTE *)FUN_006f32e0(size);
    if (!picture)
        return 0;
    DWORD read;
    if (!ReadFile(file, picture, size, &read, 0) || read != size) {
        CloseHandle(file);
        return 0;
    }
    CloseHandle(file);
    const BITMAPFILEHEADER *header = (const BITMAPFILEHEADER *)picture;
    const BITMAPINFOHEADER *info = (const BITMAPINFOHEADER *)(picture + sizeof(BITMAPFILEHEADER));
    if (header->bfType != 0x4d42 || info->biBitCount != 8 || info->biCompression != 0) {
        FUN_0071e2bc(picture);
        return 0;
    }
    int x, y, i;
    for (y = edges.top; y < edges.bottom; y++)
        for (x = edges.left; x < edges.right; x++) {
            DAT_0099c8b8[y][x] = 0x800;
            tell_map(2, x, y, 0);
            DAT_0095c8b8[0][y][x] = 0x800;
        }
    const BYTE *pixels = picture + header->bfOffBits;
    int width = info->biWidth, height = info->biHeight;
    int beside = edges.right - width - 1;
    int below = edges.bottom - height - 1;
    int right = edges.left + width;
    if (right >= edges.right)
        right = edges.right;
    int bottom = edges.top + height;
    if (bottom >= edges.bottom)
        bottom = edges.bottom;
    int rest = ((width + 3) & ~3) - right + edges.left;
    const BYTE *pixel = pixels;
    for (y = edges.top; y < bottom; y++) {
        for (x = edges.left + 1; x < right; x++) {
            int grey = *pixel++;
            if (grey > most)
                most = grey;
            if (grey < least)
                least = grey;
        }
        pixel += rest + 1;
    }
    // (the edge's top is counted twice, as the original does)
    pixel = pixels;
    bottom += edges.top;
    for (y = bottom - 1; y >= edges.top; y--) {
        for (x = edges.left + 1; x < right; x++)
            set_ground(x, y, (*pixel++ - least) * scale + DAT_0099c8b8[y][x]);
        pixel += rest + 1;
        for (i = 0; i <= beside; i++)
            set_ground(x + i, y, DAT_0099c8b8[y][x - 1]);
    }
    for (i = 0; i <= below; i++)
        for (x = edges.left + 1; x < edges.right; x++)
            set_ground(x, bottom + i, DAT_0099c8b8[bottom - 1][x]);
    FUN_0071e2bc(picture);
    FUN_004692a0(DAT_00767abc, 0);
    return 1;
}
