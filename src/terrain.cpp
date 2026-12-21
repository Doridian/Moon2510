// The terrain as it's drawn (src/terrain.h): its start and end, its
// settings, the lights put on the cells in sight.
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "player.h"
#include "stream.h"
#include "terrain.h"

// --- the cells' arrays -------------------------------------------------------

#define ARRAY_DELETE(type, deleting) \
    type *type::deleting(unsigned flags) \
    { \
        array_destruct(this); \
        if (flags & 1) \
            FUN_0071e2bc(this); \
        return this; \
    }

ARRAY_DELETE(Class_0073b060, FUN_00618d20)
ARRAY_DELETE(Class_0073b070, FUN_00618d60)
ARRAY_DELETE(Class_0073b080, FUN_00618da0)
ARRAY_DELETE(Class_0073b0a0, FUN_00618de0)
ARRAY_DELETE(Class_0073b090, FUN_00618e20)

void Class_0073b080::FUN_00618b90(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

// --- the lights --------------------------------------------------------------

#define LARGER(a, b) ((a) < (b) ? (b) : (a))
#define SMALLER(a, b) ((a) < (b) ? (a) : (b))

__forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

// Roughly how far a cell is, in 1/256 of a tile; within one tile the same
// 256 is added as at its edge
__forceinline int far_from(int dx, int dy)
{
    if (dx > 0x100) {
        if (dx > dy)
            return dy > 0x100 ? dy / 2 + dx + 0x40 : dy / 4 + dx + 0x80;
        return dx / 2 + dy + 0x40;
    }
    if (dy < 0x100)
        return dy > dx ? dy / 2 + dx / 4 + 0x100 : dy / 4 + dx / 2 + 0x100;
    return dx / 4 + dy + 0x80;
}

__forceinline void light_ground(int x, int y, const Type_00617880 *color, float bright, int before,
                                int after)
{
    int tile_x = x >> 8;
    int tile_y = y >> 8;
    int left = LARGER(tile_x - before, DAT_007518f8);
    int top = LARGER(tile_y - before, DAT_00751900);
    tile_x += after;
    int right = SMALLER(tile_x, DAT_007518fc);
    tile_y += after;
    int bottom = SMALLER(tile_y, DAT_00751904);
    for (int column = left; column < right; column++) {
        for (int row = top; row < bottom; row++) {
            int cell = (row - DAT_00751900) * DAT_00a2041c - DAT_007518f8 + column;
            int dx = magnitude(x - (column << 8));
            int dy = magnitude(y - (row << 8));
            float distance = far_from(dx, dy) * (1 / 256.0f);
            float light = bright / (distance * distance + 1.0f);
            if (light < 0.05f)
                light = 0.0f;
            float blue = color->blue() * light;
            float green = color->green() * light;
            float red = color->red() * light;
            Type_00617880 *at = &DAT_00a20408.field_4[cell].field_0;
            at->field_0[0] = red > at->field_0[0] ? red : at->field_0[0];
            at->field_0[1] = LARGER(at->field_0[1], green);
            at->field_0[2] = LARGER(at->field_0[2], blue);
        }
    }
}

extern "C" void __stdcall FUN_00617880(int x, int y, const Type_00617880 *color, float bright)
{
    light_ground(x, y, color, bright, 5, 7);
}

extern "C" void __stdcall FUN_00617aa0(int x, int y, const Type_00617880 *color, float bright)
{
    light_ground(x, y, color, bright, 2, 3);
}

// The largest of the three distances, half the next and a quarter of the
// least
__forceinline int far_from(int dx, int dy, int dz)
{
    if (dx > dz) {
        if (dx > dy)
            return dy > dz ? dz / 4 + dx + dy / 2 : dz / 2 + dx + dy / 4;
        return dz / 4 + dy + dx / 2;
    }
    if (dz > dy)
        return dy > dx ? dy / 2 + dz + dx / 4 : dy / 4 + dz + dx / 2;
    return dz / 2 + dy + dx / 4;
}

extern "C" void __stdcall FUN_00617610(int x, int y, int z, float red, float green, float blue)
{
    int tile_x = x >> 8;
    int tile_y = y >> 8;
    int left = LARGER(tile_x - 5, DAT_007518f8);
    int top = LARGER(tile_y - 5, DAT_00751900);
    tile_x += 7;
    int right = SMALLER(tile_x, DAT_007518fc);
    tile_y += 7;
    int bottom = SMALLER(tile_y, DAT_00751904);
    for (int column = left; column < right; column++) {
        for (int row = top; row < bottom; row++) {
            int cell = (row - DAT_00751900) * DAT_00a2041c - DAT_007518f8 + column;
            int dx = magnitude(x - (column << 8));
            int dy = magnitude(y - (row << 8));
            int water = DAT_008180a0[row][column] & 0x1fff;
            int ground = DAT_0099c8b8[row][column];
            int dz = magnitude(z - LARGER(ground, water));
            float distance = far_from(dx, dy, dz) * (1 / 256.0f);
            float light = 1.0f / (distance * distance + 1.0f);
            if (light < 0.05f)
                light = 0.0f;
            float b = light * blue;
            float g = light * green;
            float r = light * red;
            Type_00617880 *at = &DAT_00a20408.field_4[cell].field_0;
            at->field_0[0] = r > at->field_0[0] ? r : at->field_0[0];
            at->field_0[1] = LARGER(at->field_0[1], g);
            at->field_0[2] = LARGER(at->field_0[2], b);
        }
    }
}

__forceinline void add_light(Type_00617880 *at, float part, float red, float green, float blue)
{
    at->field_0[0] += part * red;
    at->field_0[1] += part * green;
    at->field_0[2] += part * blue;
}

// A cell at a time along the longer way, the light shared between the two
// the line passes between
extern "C" void __stdcall FUN_00617320(int x1, int y1, int x2, int y2, float red, float green,
                                       float blue)
{
    int dy = y2 - y1;
    int dx = x2 - x1;
    if (dy < 0)
        dy = -dy;
    if (dx < 0)
        dx = -dx;
    if (dy > dx) {
        if (y1 > y2) {
            int t = x1;
            x1 = x2;
            x2 = t;
            t = y1;
            y1 = y2;
            y2 = t;
        }
        float slope = (float)(x2 - x1) / (y2 - y1) * (1 / 256.0f);
        int last = SMALLER(y2 >> 8, DAT_00751904);
        float start = x1 * (1 / 256.0f);
        int first = LARGER(y1 >> 8, DAT_00751900);
        for (int row = first; row <= last; row++) {
            float x = ((row << 8) - y1) * slope + start;
            int column = (int)x;
            if (column >= DAT_007518f8 && column <= DAT_007518fc) {
                int cell = (row - DAT_00751900) * DAT_00a2041c - DAT_007518f8 + column;
                float part = x - column;
                add_light(&DAT_00a20408.field_4[cell].field_0, 1.0f - part, red, green, blue);
                if (column < DAT_007518fc)
                    add_light(&DAT_00a20408.field_4[cell + 1].field_0, part, red, green, blue);
            }
        }
    } else if (x1 != x2) {
        if (x1 > x2) {
            int t = y1;
            y1 = y2;
            y2 = t;
            t = x1;
            x1 = x2;
            x2 = t;
        }
        float slope = (float)(y2 - y1) / (x2 - x1) * (1 / 256.0f);
        int last = SMALLER(x2 >> 8, DAT_007518fc);
        float start = y1 * (1 / 256.0f);
        int first = LARGER(x1 >> 8, DAT_007518f8);
        for (int column = first; column <= last; column++) {
            float y = ((column << 8) - x1) * slope + start;
            int row = (int)y;
            if (row >= DAT_00751900 && row <= DAT_00751904) {
                int cell = (row - DAT_00751900) * DAT_00a2041c - DAT_007518f8 + column;
                float part = y - row;
                add_light(&DAT_00a20408.field_4[cell].field_0, 1.0f - part, red, green, blue);
                if (row < DAT_00751904)
                    add_light(&DAT_00a20408.field_4[cell + DAT_00a2041c].field_0, part, red, green, blue);
            }
        }
    }
}

extern "C" void __stdcall FUN_006186d0(int x, int y, Type_00617880 *color)
{
    if (x > DAT_007518fc)
        x = DAT_007518fc;
    if (y > DAT_00751904)
        y = DAT_00751904;
    if (x < DAT_007518f8)
        x = DAT_007518f8;
    if (y < DAT_00751900)
        y = DAT_00751900;
    int cell = (y - DAT_00751900) * DAT_00a2041c - DAT_007518f8 + x;
    WORD water = DAT_008180a0[y][x] & 0x1fff;
    if (DAT_0099c8b8[y][x] < water)
        *color = DAT_00a203b0.field_4[cell].field_0;
    else
        *color = DAT_00a203c8.field_4[cell];
    color->add(DAT_00a20408.field_4[cell].field_0);
}

// --- the start and the end ---------------------------------------------------

extern "C" float DAT_00a203ec;          // the same
extern "C" Type_00617880 DAT_00a30570[3];   // red, green, blue at first
extern "C" float DAT_00a20468[3];       // nothing else has it
extern "C" Type_0073b070 DAT_00a20450;  // two colours 0x5cff70 sets and 0x60c280 reads
extern "C" Type_0073b070 DAT_00a20440;

inline float color_largest() { return DAT_009dd0bc; }

__forceinline void set_color(Type_00617880 *color, float red, float green, float blue)
{
    color->field_0[0] = red;
    color->field_0[1] = green;
    color->field_0[2] = blue;
}

extern "C" int FUN_00617070()
{
    DAT_00a203ec = color_largest();
    DAT_00751904 = DAT_00751900 = DAT_007518fc = DAT_007518f8 = -1;
    set_color(&DAT_00a30570[0], 1.0f, 0.0f, 0.0f);
    set_color(&DAT_00a30570[1], 0.0f, 1.0f, 0.0f);
    set_color(&DAT_00a30570[2], 0.0f, 0.0f, 1.0f);
    DAT_00a20468[0] = 0.025f;
    DAT_00a20468[1] = 0.025f;
    DAT_00a20468[2] = -0.3f;
    set_color(&DAT_00a203e0, 1.0f, 1.0f, 1.0f);
    set_color(&DAT_00a30868, 0.3f, 0.3f, 0.3f);
    DAT_00a20460 = 4.0f;
    set_color(&DAT_00a20450.field_0, 0.5f, 0.5f, 0.5f);
    DAT_00a20450.field_c = 1.0f;
    set_color(&DAT_00a20440.field_0, 0.0f, 0.0f, 0.0f);
    DAT_00a20440.field_c = 0.0f;
    return 1;
}

extern "C" int FUN_006171b0()
{
    DAT_00751904 = DAT_00751900 = DAT_007518fc = DAT_007518f8 = -1;
    set_texture(DAT_00a20398, DAT_0073b05c);
    set_texture(DAT_00a20394, DAT_0073b05c);
    set_texture(DAT_00a20384, DAT_0073b05c);
    set_texture(DAT_00a20390, DAT_0073b05c);
    set_texture(DAT_00a2037c, DAT_0073b05c);
    set_texture(DAT_00a20378, DAT_0073b05c);
    set_texture(DAT_00a20374, DAT_0073b05c);
    set_texture(DAT_00a20370, DAT_0073b05c);
    set_texture(DAT_00a2036c, DAT_0073b05c);
    set_texture(DAT_00a20368, DAT_0073b05c);
    set_texture(DAT_00a2038c, DAT_0073b05c);
    set_texture(DAT_00a20388, DAT_0073b05c);
    return 1;
}

extern "C" void FUN_0060a5f0()
{
    DAT_00a308b8 = 1000.0f;
    DAT_009dcd94 = DAT_009dcd90 = DAT_009dcd8c = -1;
    DAT_00a308a8 = 1;
}

extern "C" void FUN_0060a620()
{
    DAT_00a308a8 = 0;
}

// --- the settings ------------------------------------------------------------

__forceinline void unload_textures()
{
    for (int i = 0; i < DAT_009dc3a0.field_8; i++)
        DAT_009dc3a0.field_4[i]->FUN_005ed3a0();
}

extern "C" void __stdcall FUN_00618870(int setting)
{
    switch (setting) {
    case GRAPH_RAIN:
        DAT_007518d0 = 1;
        break;
    case GRAPH_SNOW:
        DAT_007518d4 = 1;
        DAT_00750e44 = 1;
        break;
    case GRAPH_TERRAIN:
        DAT_007518d8 = 1;
        break;
    case GRAPH_TUNNELS:
        DAT_007518dc = 1;
        break;
    case GRAPH_CEILING:
        DAT_00a30894 = 1;
        break;
    case GRAPH_WALL:
        DAT_007518e4 = 1;
        break;
    case GRAPH_WALL_TRANSPARENT:
        DAT_007518e8 = 1;
        break;
    case GRAPH_FOG:
        DAT_007518f4 = 1;
        break;
    case GRAPH_SHADOWS:
        DAT_00a30888 = 1;
        break;
    case GRAPH_WEB:
        DAT_00a3088c = 1;
        break;
    case GRAPH_RESOURCES:
        DAT_007518e0 = 1;
        break;
    case GRAPH_MIPMAP_LEVEL:
        if (DAT_00a30880 != 1)
            unload_textures();
        DAT_00a30880 = 1;
        break;
    }
}

extern "C" int __stdcall FUN_006189a0(int setting)
{
    switch (setting) {
    case GRAPH_RAIN:
        return DAT_007518d0;
    case GRAPH_SNOW:
        return DAT_007518d4;
    case GRAPH_TERRAIN:
        return DAT_007518d8;
    case GRAPH_TUNNELS:
        return DAT_007518dc;
    case GRAPH_CEILING:
        return DAT_00a30894;
    case GRAPH_WALL:
        return DAT_007518e4;
    case GRAPH_WALL_TRANSPARENT:
        return DAT_007518e8;
    case GRAPH_FOG:
        return DAT_007518f4;
    case GRAPH_SHADOWS:
        return DAT_00a30888;
    case GRAPH_WEB:
        return DAT_00a3088c;
    case GRAPH_RESOURCES:
        return DAT_007518e0;
    case GRAPH_MIPMAP_LEVEL:
        return DAT_00a30880;
    }
    return 0;
}

extern "C" void __stdcall FUN_00618a60(int setting)
{
    switch (setting) {
    case GRAPH_RAIN:
        DAT_007518d0 = 0;
        break;
    case GRAPH_SNOW:
        DAT_007518d4 = 0;
        DAT_00750e44 = 0;
        break;
    case GRAPH_TERRAIN:
        DAT_007518d8 = 0;
        break;
    case GRAPH_TUNNELS:
        DAT_007518dc = 0;
        break;
    case GRAPH_CEILING:
        DAT_00a30894 = 0;
        break;
    case GRAPH_WALL:
        DAT_007518e4 = 0;
        break;
    case GRAPH_WALL_TRANSPARENT:
        DAT_007518e8 = 0;
        break;
    case GRAPH_FOG:
        DAT_007518f4 = 0;
        break;
    case GRAPH_SHADOWS:
        DAT_00a30888 = 0;
        break;
    case GRAPH_WEB:
        DAT_00a3088c = 0;
        break;
    case GRAPH_RESOURCES:
        DAT_007518e0 = 0;
        break;
    case GRAPH_MIPMAP_LEVEL:
        if (DAT_00a30880)
            unload_textures();
        DAT_00a30880 = 0;
        break;
    }
}

__forceinline int fog_of_war()
{
    return DAT_007518cc == 2 && DAT_00a308a0 ? 1 : DAT_007518cc;
}

extern "C" int FUN_006187d0()
{
    if (fog_of_war() == 2 && view_layer())
        return 1;
    return fog_of_war();
}

// Graph.Tunnels.Test: every fourth column of the tunnels' map, from the
// third to the 127th, the rows from 2 to 127, made 0x41
extern "C" BYTE DAT_007b00a0[256][256];
extern "C" int FUN_006187a0()
{
    for (int x = 3; x < 128; x += 4)
        for (int y = 2; y < 128; y++)
            DAT_007b00a0[y][x] = 0x41;
    return 1;
}

// --- the ground --------------------------------------------------------------

// The ground's normals after a change to its heights in a rectangle (its
// edges, and one more each way), as 1 over their length; the level's own
// edges are left dark (0). With skip, nothing. Always 1.
int Class_0073a940::FUN_00618500(const RECT *edges, int skip)
{
    if (skip)
        return 1;
    int left = edges->left + 1, right = edges->right - 1;
    int top = edges->top + 1, bottom = edges->bottom - 1;
    if (left < field_8.left + 1)
        left = field_8.left + 1;
    if (right >= field_8.right - 1)
        right = field_8.right - 1;
    if (top < field_8.top + 1)
        top = field_8.top + 1;
    if (bottom >= field_8.bottom - 1)
        bottom = field_8.bottom - 1;
    int x, y;
    if (field_8.left + 1 == left) {
        for (y = top; y <= bottom; y++)
            DAT_008380a0[y][left] = 0.0f;
        left++;
    }
    if (field_8.right - 1 == right) {
        for (y = top; y <= bottom; y++)
            DAT_008380a0[y][right] = 0.0f;
        right--;
    }
    if (field_8.top + 1 == top) {
        for (x = left; x <= right; x++)
            DAT_008380a0[top][x] = 0.0f;
        top++;
    }
    if (field_8.bottom - 1 == bottom) {
        for (x = left; x <= right; x++)
            DAT_008380a0[bottom][x] = 0.0f;
        bottom--;
    }
    for (x = left; x < right; x++) {
        for (y = top; y < bottom; y++) {
            float east = DAT_0099c8b8[y][x + 1], west = DAT_0099c8b8[y][x - 1];
            float south = DAT_0099c8b8[y + 1][x], north = DAT_0099c8b8[y - 1][x];
            float across = east - west;
            float down = south - north;
            DAT_008380a0[y][x] = 1.0f / (float)sqrt(across * across + down * down + 65536.0f);
        }
    }
    return 1;
}

__forceinline float turn(const Type_00610ff0 &a, const Type_00610ff0 &b)
{
    return a.field_0[1] * b.field_0[0] - b.field_0[1] * a.field_0[0];
}

extern "C" int __stdcall FUN_00610ff0(const Type_00610ff0 *a, const Type_00610ff0 *b,
                                      const Type_00610ff0 *c, const Type_00610ff0 *point, int front)
{
    Type_00610ff0 ab = *b;
    ab.take(*a);
    Type_00610ff0 bc = *c;
    bc.take(*b);
    Type_00610ff0 ca = *a;
    ca.take(*c);
    float way = turn(bc, ab);
    if (!front) {
        if (way > 0.0f) {
            Type_00610ff0 from = *a;
            from.take(*point);
            if (turn(ab, from) < 0.0f)
                return 0;
            from = *b;
            from.take(*point);
            if (turn(bc, from) < 0.0f)
                return 0;
            from = *c;
            from.take(*point);
            if (turn(ca, from) < 0.0f)
                return 0;
            return 1;
        }
    } else if (way < 0.0f) {
        Type_00610ff0 from = *a;
        from.take(*point);
        if (turn(ab, from) > 0.0f)
            return 0;
        from = *b;
        from.take(*point);
        if (turn(bc, from) > 0.0f)
            return 0;
        from = *c;
        from.take(*point);
        if (turn(ca, from) > 0.0f)
            return 0;
        return 1;
    }
    return 0;
}

// --- the tunnels -------------------------------------------------------------

extern "C" const char *DAT_009e01a0;    // the line read last, from its first character
extern "C" char DAT_009e01a4[0x104];    // and all of it

// The next line that isn't a comment, its blanks before and controls after
// left out. Always 1.
extern "C" int __stdcall FUN_0060d2f0(Class_0073d078 *stream)
{
    do {
        memset(DAT_009e01a4, 0, sizeof DAT_009e01a4);
        stream->FUN_006f4200(DAT_009e01a4, sizeof DAT_009e01a4, '\n');
        for (DAT_009e01a0 = DAT_009e01a4; *DAT_009e01a0 == ' ' || *DAT_009e01a0 == '\t'; DAT_009e01a0++)
            ;
        for (int i = strlen(DAT_009e01a4); i && DAT_009e01a4[i - 1] < ' ' && DAT_009e01a4[i - 1] > 0; i--)
            DAT_009e01a4[i - 1] = 0;
    } while (DAT_009e01a0[0] == '/' && DAT_009e01a0[1] == '/');
    return 1;
}

// The kinds of tunnel cells: each a Tunnel with its number and, in braces,
// its Points and up to two lights. A point it doesn't give is the one
// before it, the first 0, 0, 0; a kind the file doesn't have, the one before that. 0 if the
// file can't be read.
extern "C" int LoadTunnelsAtd()
{
    Class_0073d0b4 file;
    file.FUN_006f54f0();
    file.FUN_006f59d0("Terrains\\Tunnels.atd", 1);
    if (!FUN_0060d2f0(&file) || _stricmp(DAT_009e01a0, "Tunnels"))
        goto failed;
    if (!FUN_0060d2f0(&file) || _stricmp(DAT_009e01a0, "{"))
        goto failed;
    {
        unsigned __int64 given = 0;
        while (FUN_0060d2f0(&file)) {
            if (!_stricmp(DAT_009e01a0, "}")) {
                for (int i = 0; i < 64; i++)
                    if (!(((unsigned __int64)1 << i) & given) && i)
                        DAT_009dd1a0[i] = DAT_009dd1a0[i - 1];
                file.FUN_006f5910();
                return 1;
            }
            if (_strnicmp(DAT_009e01a0, "Tunnel", 6))
                continue;
            int kind = atoi(DAT_009e01a0 + 6);
            given |= (unsigned __int64)1 << kind;
            if (!FUN_0060d2f0(&file) || _stricmp(DAT_009e01a0, "{"))
                goto failed;
            int points = 0;
            DAT_009dd1a0[kind].field_90[0].field_0 = 0;
            DAT_009dd1a0[kind].field_90[1].field_0 = 0;
            for (;;) {
                if (!FUN_0060d2f0(&file))
                    goto failed;
                if (!_strnicmp(DAT_009e01a0, "Point", 5)) {
                    int i;
                    float x, y, z, c, bright;
                    sscanf(DAT_009e01a0 + 5, "%d,%f,%f,%f,%f,%f", &i, &x, &y, &z, &c, &bright);
                    DAT_009dd1a0[kind].field_0[i].field_0[0] = x;
                    DAT_009dd1a0[kind].field_0[i].field_0[1] = y;
                    DAT_009dd1a0[kind].field_0[i].field_0[2] = z;
                    DAT_009dd1a0[kind].field_0[i].field_c = c;
                    DAT_009dd1a0[kind].field_0[i].field_14 = bright * DAT_009dd0bc;
                    points |= 1 << i;
                } else if (!_strnicmp(DAT_009e01a0, "Light1", 6)) {
                    float x, y, red, green, blue;
                    sscanf(DAT_009e01a0 + 7, "%f,%f,%f,%f,%f", &x, &y, &red, &green,
                           &blue);
                    DAT_009dd1a0[kind].field_90[0].field_0 = 1;
                    DAT_009dd1a0[kind].field_90[0].field_4[0] = x;
                    DAT_009dd1a0[kind].field_90[0].field_4[1] = y;
                    set_color(&DAT_009dd1a0[kind].field_90[0].field_c, red, green, blue);
                } else if (!_strnicmp(DAT_009e01a0, "Light2", 6)) {
                    float x, y, red, green, blue;
                    sscanf(DAT_009e01a0 + 7, "%f,%f,%f,%f,%f", &x, &y, &red, &green,
                           &blue);
                    DAT_009dd1a0[kind].field_90[1].field_0 = 1;
                    DAT_009dd1a0[kind].field_90[1].field_4[0] = x;
                    DAT_009dd1a0[kind].field_90[1].field_4[1] = y;
                    set_color(&DAT_009dd1a0[kind].field_90[1].field_c, red, green, blue);
                } else if (!_stricmp(DAT_009e01a0, "}")) {
                    break;
                }
            }
            for (int i = 0; i < 6; i++) {
                if (points & 1 << i)
                    continue;
                if (i == 0) {
                    DAT_009dd1a0[kind].field_0[0].field_0[0] = 0.0f;
                    DAT_009dd1a0[kind].field_0[0].field_0[1] = 0.0f;
                    DAT_009dd1a0[kind].field_0[0].field_0[2] = 0.0f;
                    DAT_009dd1a0[kind].field_0[0].field_c = 1.0f;
                    DAT_009dd1a0[kind].field_0[0].field_14 = DAT_009dd0bc * 0.5f;
                } else {
                    DAT_009dd1a0[kind].field_0[i] = DAT_009dd1a0[kind].field_0[i - 1];
                }
            }
        }
    }
failed:
    file.FUN_006f5910();
    return 0;
}

// --- the cells in sight ------------------------------------------------------

extern "C" float DAT_009dcd18;          // the screen's height over its width
extern "C" WORD DAT_009e02a8[];         // the cells to look at: y << 8 | x
extern "C" WORD DAT_00a002a8[];

// Whether the camera sees a point on the map, a little beyond the screen's
// top and bottom too; the farthest depth is kept
__forceinline int in_sight(float x, float y, float z, float &farthest)
{
    float across = DAT_009dc840.field_5c[0] * x + DAT_009dc840.field_5c[1] * y;
    y = DAT_009dc840.field_64[0] * x + DAT_009dc840.field_64[1] * y;    // how far ahead
    float nearer = DAT_009dc840.field_6c[0] * z + DAT_009dc840.field_6c[1] * y;
    float up = DAT_009dc840.field_74[0] * z + DAT_009dc840.field_74[1] * y;
    float depth = DAT_009dc840.field_0[2] - nearer;
    float scale = DAT_009dc840.field_58 / depth;
    float screen_x = across * scale;
    float screen_y = up * scale;
    if (depth > farthest)
        farthest = depth;
    return screen_x <= 1.0f && screen_x >= -1.0f && DAT_009dcd18 + 0.05f >= screen_y
        && -DAT_009dcd18 - 0.05f <= screen_y;
}

__forceinline void widen(int x, int y)
{
    if (x > DAT_00a203a4)
        DAT_00a203a4 = x;
    if (x < DAT_00a203a8)
        DAT_00a203a8 = x;
    if (y > DAT_00a2039c)
        DAT_00a2039c = y;
    if (y < DAT_00a203a0)
        DAT_00a203a0 = y;
}

// The cells beside one that haven't been looked at. The original marks the
// cell itself each time, not the one beside it, so one can be put down
// twice; the second time it's looked at already.
__forceinline WORD *beside(WORD *next, int x, int y)
{
    if (x > DAT_00a20364 && !(DAT_00a20474[x - 1][y] & 1)) {
        *next++ = y << 8 | (x - 1);
        DAT_00a20474[x][y] = 1;
        if (y > DAT_00a2035c && !(DAT_00a20474[x - 1][y - 1] & 1)) {
            *next++ = (y - 1) << 8 | (x - 1);
            DAT_00a20474[x][y] = 1;
        }
        if (y < DAT_00a20358 && !(DAT_00a20474[x - 1][y + 1] & 1)) {
            *next++ = (y + 1) << 8 | (x - 1);
            DAT_00a20474[x][y] = 1;
        }
    }
    if (x < DAT_00a20360 && !(DAT_00a20474[x + 1][y] & 1)) {
        *next++ = y << 8 | (x + 1);
        DAT_00a20474[x][y] = 1;
        if (y < DAT_00a20358 && !(DAT_00a20474[x + 1][y + 1] & 1)) {
            *next++ = (y + 1) << 8 | (x + 1);
            DAT_00a20474[x][y] = 1;
        }
        if (y > DAT_00a2035c && !(DAT_00a20474[x + 1][y - 1] & 1)) {
            *next++ = (y - 1) << 8 | (x + 1);
            DAT_00a20474[x][y] = 1;
        }
    }
    if (y > DAT_00a2035c && !(DAT_00a20474[x][y - 1] & 1)) {
        DAT_00a20474[x][y] = 1;
        *next++ = (y - 1) << 8 | x;
    }
    if (y < DAT_00a20358 && !(DAT_00a20474[x][y + 1] & 1)) {
        DAT_00a20474[x][y] = 1;
        *next++ = (y + 1) << 8 | x;
    }
    return next;
}

extern "C" int __stdcall FUN_00609d70(WORD x0, BYTE y0)
{
    float count = DAT_00a308b0, sum = DAT_00a308ac, farthest = DAT_00a20354;
    int seen = 0;
    WORD *next = DAT_00a002a8;
    *next++ = y0 << 8 | x0;
    do {
        next--;
        int x = *next & 0xff;
        int y = *next >> 8;
        if (DAT_00a20474[x][y] & 1)
            continue;
        WORD ground = DAT_0099c8b8[y][x];
        float height = ground * (1 / 256.0f);
        count += 1.0f;
        sum += height;
        float map_x = x + DAT_009dc840.field_0[0];
        float map_y = y + DAT_009dc840.field_0[1];
        int visible = in_sight(map_x, map_y, height, farthest);
        WORD water = DAT_008180a0[y][x] & 0x1fff;
        height = water * (1 / 256.0f);
        if (height > 0.0f) {
            count += 1.0f;
            sum += height;
            if (in_sight(map_x, map_y, height, farthest))
                visible = 1;
        }
        float far_y = DAT_009dc840.field_14[1] - y;
        if (far_y < 0.0f)
            far_y = -far_y;
        float far_x = DAT_009dc840.field_14[0] - x;
        if (far_x < 0.0f)
            far_x = -far_x;
        float distance = far_x < far_y ? far_x * 0.5f + far_y : far_y * 0.5f + far_x;
        if (distance > DAT_007518bc + 3.0f || !visible)
            continue;
        widen(x, y);
        next = beside(next, x, y);
        if (ground < water)
            DAT_00a20474[x][y] = ground + 0x100 >= water ? 1 | 2 | 4 : 1 | 2 | 4 | 8;
        else
            DAT_00a20474[x][y] = 1 | 2;
        seen = 1;
    } while (next != DAT_00a002a8);
    DAT_00a20354 = farthest;
    DAT_00a308ac = sum;
    DAT_00a308b0 = count;
    return seen;
}

extern "C" int __stdcall FUN_0060a2b0(WORD x0, BYTE y0)
{
    int seen = 0;
    WORD *next = DAT_009e02a8;
    *next++ = y0 << 8 | x0;
    do {
        next--;
        int x = *next & 0xff;
        int y = *next >> 8;
        if (DAT_00a20474[x][y] & 1)
            continue;
        DAT_00a308b0 += 1.0f;
        DAT_00a308ac += 8.0f;
        float map_x = x + DAT_009dc840.field_0[0];
        float map_y = y + DAT_009dc840.field_0[1];
        if (!in_sight(map_x, map_y, 8.0f, DAT_00a20354))
            continue;
        widen(x, y);
        next = beside(next, x, y);
        DAT_00a20474[x][y] = 1 | 2;
        seen = 1;
    } while (next != DAT_009e02a8);
    return seen;
}
