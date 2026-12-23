// The terrain as it's drawn (src/terrain.h): its start and end, its
// settings, the lights put on the cells in sight.
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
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

// Whether a point the camera's put on the screen is there, or a little beyond
// its top and bottom
__forceinline int on_screen(float x, float y)
{
    return x <= 1.0f && x >= -1.0f && (double)DAT_009dcd18 + 0.05f >= y && -(double)DAT_009dcd18 - 0.05f <= y;
}

// Whether the camera sees a point on the map; the farthest depth is kept
__forceinline int in_sight(double x, double y, float z, float &farthest)
{
    float across = rounded(DAT_009dc840.field_5c[0] * x + DAT_009dc840.field_5c[1] * y);
    y = DAT_009dc840.field_64[0] * x + DAT_009dc840.field_64[1] * y;    // how far ahead
    float nearer = rounded((double)DAT_009dc840.field_6c[0] * z + DAT_009dc840.field_6c[1] * y);
    double up = (double)DAT_009dc840.field_74[0] * z + DAT_009dc840.field_74[1] * y;
    float depth = rounded((double)DAT_009dc840.field_0[2] - nearer);
    double scale = (double)DAT_009dc840.field_58 / depth;
    float screen_x = rounded(across * scale);
    float screen_y = rounded(up * scale);
    if (depth > farthest)
        farthest = depth;
    return on_screen(screen_x, screen_y);
}

// The same for a cell: only the depth stays unrounded, not how far up it is
__forceinline int cell_in_sight(double x, double y, float z, float &farthest)
{
    float across = rounded(DAT_009dc840.field_5c[0] * x + DAT_009dc840.field_5c[1] * y);
    y = DAT_009dc840.field_64[0] * x + DAT_009dc840.field_64[1] * y;
    double nearer = (double)DAT_009dc840.field_6c[0] * z + DAT_009dc840.field_6c[1] * y;
    float up = rounded((double)DAT_009dc840.field_74[0] * z + DAT_009dc840.field_74[1] * y);
    double depth = DAT_009dc840.field_0[2] - nearer;
    double scale = DAT_009dc840.field_58 / depth;
    float screen_x = rounded(across * scale);
    float screen_y = rounded(up * scale);
    if (depth > farthest)
        farthest = (float)depth;
    return on_screen(screen_x, screen_y);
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
        double map_x = (double)x + DAT_009dc840.field_0[0];
        double map_y = (double)y + DAT_009dc840.field_0[1];
        int visible = in_sight(map_x, map_y, height, farthest);
        WORD water = DAT_008180a0[y][x] & 0x1fff;
        height = water * (1 / 256.0f);
        if (height > 0.0f) {
            count += 1.0f;
            sum += height;
            if (in_sight(rounded(map_x), rounded(map_y), height, farthest))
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
        double map_x = (double)x + DAT_009dc840.field_0[0];
        double map_y = (double)y + DAT_009dc840.field_0[1];
        if (!cell_in_sight(map_x, map_y, 8.0f, DAT_00a20354))
            continue;
        widen(x, y);
        next = beside(next, x, y);
        DAT_00a20474[x][y] = 1 | 2;
        seen = 1;
    } while (next != DAT_009e02a8);
    return seen;
}

extern "C" int DAT_00a308a4;            // there's a terrain
extern "C" float DAT_007518c0;          // how far DAT_007518bc can go,
extern "C" float DAT_007518c4;          // and what its least comes from (0x404db0)
extern "C" int DAT_007518c8;            // Graph.Fog.Smooth
extern "C" int DAT_007518b8;            // Graph.Cloud.Shadows
extern "C" BYTE DAT_0078b09c[GRID_WIDTH][GRID_WIDTH];   // the clouds' shadows, 255 half the sun
extern "C" Class_0073a940 *DAT_00767abc;    // the current level
extern "C" float DAT_009dc854;          // the point the camera looks at
extern "C" float DAT_009dc858;
extern "C" void __stdcall FUN_005fc0a0(float *x, float *y, float *z);   // where the camera is
extern "C" void FUN_005fa4d0();         // the camera's matrix made again

// The lights of the hour, beside the direction to the sun: its colour, the
// ambient light; and, for a ground under water, the colours it goes to
extern "C" Type_00617880 DAT_009dd028;
extern "C" Type_00617880 DAT_009dcff8;
extern "C" Type_00617880 DAT_009dd018;
extern "C" Type_00617880 DAT_009dd008;

// The cells near a node, for the renderer
extern "C" Class_0073b080 *DAT_009dcf80;
extern "C" int DAT_009dcf7c;            // how many in a row
extern "C" int DAT_009dcf90;            // left
extern "C" int DAT_009dcf88;            // top
extern "C" int DAT_009dcf8c;            // right
extern "C" int DAT_009dcf84;            // bottom

// The fog of war's mode in the current view: 1 for 2 in the tunnels too
__forceinline int view_fog_of_war()
{
    return DAT_007518cc == 2 && (DAT_00a308a0 || view_layer()) ? 1 : DAT_007518cc;
}

__forceinline int cell_index(unsigned x, unsigned y)
{
    return (y - DAT_00751900) * DAT_00a2041c - DAT_007518f8 + x;
}

// How much of the fog of war a cell has for the player, 0 to 8: 4 for each
// of x and y. The fog's squares are 4 cells wide; near a side, a cell is
// darkened by the square beside too, and what's off the level is fogged.
__forceinline int fogged(unsigned x, unsigned y, int layer, const Class_00733b90 *part)
{
    WORD player = part->field_8->field_30;
#define FOGGED(x, y) ((DAT_00767f70[layer][(y) / 4][(x) / 4] & player) != 0)
    int west = x < (unsigned)DAT_00a20364 + 3 ? 1 : FOGGED(x - 4, y);
    int east = x > (unsigned)DAT_00a20360 - 4 ? 1 : FOGGED(x + 4, y);
    int north = y < (unsigned)DAT_00a2035c + 3 ? 1 : FOGGED(x, y - 4);
    int south = y > (unsigned)DAT_00a20358 - 4 ? 1 : FOGGED(x, y + 4);
    int here = FOGGED(x, y);
#undef FOGGED
    int dark = 0;
    switch (x & 3) {
    case 0:
        dark = here + west * 3;
        break;
    case 1:
    case 2:
        dark = here * 4;
        break;
    case 3:
        dark = here + east * 3;
        break;
    }
    switch (y & 3) {
    case 0:
        dark += here + north * 3;
        break;
    case 1:
    case 2:
        dark += here * 4;
        break;
    case 3:
        dark += here + south * 3;
        break;
    }
    return dark;
}

__forceinline float &brightness(int cell)
{
    return DAT_00a20408.field_4[cell].field_c;
}

// A cell in shadow, and half of it on the ones beside it
__forceinline void shade(unsigned x, unsigned y, int cell)
{
    DAT_00a202c0.field_4[cell].field_c = 0.0f;
    if (x > (unsigned)DAT_007518f8)
        DAT_00a202c0.field_4[cell - 1].field_c -= 0.5f;
    if (x < (unsigned)DAT_007518fc)
        DAT_00a202c0.field_4[cell + 1].field_c -= 0.5f;
    if (y > (unsigned)DAT_00751900)
        DAT_00a202c0.field_4[cell - DAT_00a2041c].field_c -= 0.5f;
    if (y < (unsigned)DAT_00751904)
        DAT_00a202c0.field_4[cell + DAT_00a2041c].field_c -= 0.5f;
}

__forceinline int inside_level(int x, int y)
{
    return x >= DAT_00a20364 && x <= DAT_00a20360 && y >= DAT_00a2035c && y <= DAT_00a20358;
}

__forceinline void darken(int cell)
{
    DAT_00a203c8.field_4[cell].field_0[0] = 0.0f;
    DAT_00a203c8.field_4[cell].field_0[1] = 0.0f;
    DAT_00a203c8.field_4[cell].field_0[2] = 0.0f;
    DAT_00a20408.field_4[cell].field_c = 0.0f;
    DAT_00a20408.field_4[cell].field_0.field_0[0] = 0.0f;
    DAT_00a20408.field_4[cell].field_0.field_0[1] = 0.0f;
    DAT_00a20408.field_4[cell].field_0.field_0[2] = 0.0f;
}

__forceinline float clamp(const float &value, const float &least, const float &most)
{
    if (value < least)
        return least;
    if (value > most)
        return most;
    return value;
}

extern "C" int FUN_0060a630()
{
    if (!DAT_00a308a4)
        return 0;
    float least = DAT_007518c4 * DAT_007518c4 * DAT_007518c4 * (1 / 65536.0f) + 5.0f;
    DAT_007518bc = clamp(DAT_007518bc, least, DAT_007518c0);
    DAT_00a20364 = DAT_00767abc->field_8.left + 1;
    DAT_00a20360 = DAT_00767abc->field_8.right - 1;
    DAT_00a2035c = DAT_00767abc->field_8.top + 1;
    DAT_00a20358 = DAT_00767abc->field_8.bottom - 1;
    FUN_005fa4d0();
    DAT_00a203a0 = DAT_00a203a8 = 256;
    memset(DAT_00a20474, 0, sizeof DAT_00a20474);
    DAT_00a2039c = DAT_00a203a4 = 0;
    DAT_00a20354 = 0.0f;
    DAT_00a308b0 = DAT_00a308ac = 0.0f;
    int at_x = (int)DAT_009dc854;
    int at_y = (int)DAT_009dc858;
    int found;
    if (view_layer())
        found = FUN_0060a2b0(at_x, at_y) || FUN_0060a2b0(at_x + 1, at_y) || FUN_0060a2b0(at_x, at_y + 1)
            || FUN_0060a2b0(at_x + 1, at_y + 1);
    else
        found = FUN_00609d70(at_x, at_y) || FUN_00609d70(at_x + 1, at_y) || FUN_00609d70(at_x, at_y + 1)
            || FUN_00609d70(at_x + 1, at_y + 1);
    if (found) {
        int left = DAT_00a20364 < DAT_00a203a8 - 1 ? DAT_00a203a8 - 1 : DAT_00a20364;
        int right = DAT_00a203a4 + 1 < DAT_00a20360 ? DAT_00a203a4 + 1 : DAT_00a20360;
        int top = DAT_00a2035c < DAT_00a203a0 - 1 ? DAT_00a203a0 - 1 : DAT_00a2035c;
        int bottom = DAT_00a2039c + 1 < DAT_00a20358 ? DAT_00a2039c + 1 : DAT_00a20358;
        if (left != DAT_007518f8 || right != DAT_007518fc || top != DAT_00751900
            || bottom != DAT_00751904) {
            DAT_007518f8 = left;
            DAT_007518fc = right;
            DAT_00751900 = top;
            DAT_00751904 = bottom;
            DAT_00a2041c = right - left + 1;
            DAT_00a203f4 = (unsigned)left <= (unsigned)right && (unsigned)top <= (unsigned)bottom
                ? (bottom - top + 1) * DAT_00a2041c : 0;
            DAT_00a203c8.FUN_004bd970(DAT_00a203f4, -1, 1);
            DAT_00a203b0.FUN_004741c0(DAT_00a203f4, -1, 1);
            DAT_00a20408.FUN_00618b90(DAT_00a203f4, -1, 1);
            DAT_00a202c0.FUN_004741c0(DAT_00a203f4, -1, 1);
            DAT_009dc840.field_7c = 1.0f / (DAT_00a20354 * 1.2f);
            DAT_00a308ac /= DAT_00a308b0;
        }
    }
    FUN_005fa4d0();
    if (DAT_00a203f4 == 0 || (unsigned)DAT_007518f8 >= (unsigned)DAT_007518fc
        || (unsigned)DAT_00751900 >= (unsigned)DAT_00751904)
        return 0;

    unsigned x, y;
    int i;
    for (i = 0; i < DAT_00a202c0.field_8; i++)
        DAT_00a202c0.field_4[i].field_c = 1.0f;
    if (DAT_00a30888) {
        // From each cell towards the sun, a cell at a time along the longer
        // way, until the ground is higher than the ray
        Type_005cff70 sun = DAT_009dd048;
        float scale = 32.0f / sun.field_0[2];
        int far_x = (int)(sun.field_0[0] * scale);
        int far_y = (int)(sun.field_0[1] * scale);
        int rise_x = (int)(sun.field_0[2] / sun.field_0[0] * 256.0f);
        int rise_y = (int)(sun.field_0[2] / sun.field_0[1] * 256.0f);
        int step_x = 1, step_y = 1;
        if (far_x < 0) {
            step_x = -1;
            far_x = -far_x;
            rise_x = -rise_x;
        }
        if (far_y < 0) {
            far_y = -far_y;
            rise_y = -rise_y;
            step_y = -1;
        }
        if (far_x > far_y) {
            for (y = DAT_00751900; y <= (unsigned)DAT_00751904; y++) {
                for (x = DAT_007518f8; x <= (unsigned)DAT_007518fc; x++) {
                    int height = DAT_0099c8b8[y][x];
                    int cell = cell_index(x, y);
                    int ray_x = x, ray_y = y, error = 0, left = far_x;
                    while (left--) {
                        ray_x += step_x;
                        error += far_y;
                        if (error >= far_x) {
                            error -= far_x;
                            ray_y += step_y;
                        }
                        height += rise_x;
                        if (!inside_level(ray_x, ray_y))
                            break;
                        if (DAT_0099c8b8[ray_y][ray_x] > height) {
                            shade(x, y, cell);
                            break;
                        }
                    }
                }
            }
        } else {
            for (y = DAT_00751900; y <= (unsigned)DAT_00751904; y++) {
                for (x = DAT_007518f8; x <= (unsigned)DAT_007518fc; x++) {
                    int height = DAT_0099c8b8[y][x];
                    int cell = cell_index(x, y);
                    int ray_x = x, ray_y = y, error = 0, left = far_y;
                    while (left--) {
                        ray_y += step_y;
                        error += far_x;
                        if (error >= far_y) {
                            error -= far_y;
                            ray_x += step_x;
                        }
                        height += rise_y;
                        if (!inside_level(ray_x, ray_y))
                            break;
                        if (DAT_0099c8b8[ray_y][ray_x] > height) {
                            shade(x, y, cell);
                            break;
                        }
                    }
                }
            }
        }
        for (i = 0; i < DAT_00a202c0.field_8; i++)
            if (DAT_00a202c0.field_4[i].field_c < 0.0f)
                DAT_00a202c0.field_4[i].field_c = 0.0f;
    }

    float largest = DAT_009dd0bc;
    Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
    unsigned left = DAT_007518f8, right = DAT_007518fc, top = DAT_00751900, bottom = DAT_00751904;
    int cell;
    if (fog_of_war() == 1 || fog_of_war() == 0 || view_layer()) {
        // The level's edge is black
        if (left == (unsigned)DAT_00a20364) {
            cell = cell_index(left, top);
            for (y = top; y <= bottom; y++, cell += DAT_00a2041c)
                darken(cell);
            left++;
        }
        if (right == (unsigned)DAT_00a20360) {
            cell = cell_index(right, top);
            for (y = top; y <= bottom; y++, cell += DAT_00a2041c)
                darken(cell);
            right--;
        }
        if (top == (unsigned)DAT_00a2035c) {
            cell = cell_index(left, top);
            for (x = left; x <= right; x++, cell++)
                darken(cell);
            top++;
        }
        if (bottom == (unsigned)DAT_00a20358) {
            cell = cell_index(left, bottom);
            for (x = left; x <= right; x++, cell++)
                darken(cell);
            bottom--;
        }
    }

    Type_00617880 deep_ambient = DAT_009dd008, deep_sun = DAT_009dd018;
    deep_ambient.field_0[0] -= DAT_009dcff8.field_0[0];
    double green = (double)deep_ambient.field_0[1] - DAT_009dcff8.field_0[1];
    deep_ambient.field_0[2] -= DAT_009dcff8.field_0[2];
    deep_ambient.field_0[0] -= DAT_009dd028.field_0[0];
    deep_ambient.field_0[1] = (float)(green - DAT_009dd028.field_0[1]);
    deep_ambient.field_0[2] -= DAT_009dd028.field_0[2];
    int layer = view_layer() != 0;
    for (y = top; y <= bottom; y++) {
        cell = cell_index(left, y);
        for (x = left; x <= right; x++, cell++) {
            if (view_fog_of_war() == 1) {
                int dark = fogged(x, y, layer, part);
                float far_y = DAT_009dc858 - y;
                if (far_y < 0.0f)
                    far_y = -far_y;
                float far_x = DAT_009dc854 - x;
                if (far_x < 0.0f)
                    far_x = -far_x;
                float distance = far_x < far_y ? far_x * 0.5f + far_y : far_y * 0.5f + far_x;
                if (distance > DAT_007518bc)
                    dark = 8;
                DAT_00a20408.field_4[cell].field_c = (8 - dark) * largest * 0.125f;
            } else {
                DAT_00a20408.field_4[cell].field_c = largest;
            }
            if (DAT_007518b8)
                DAT_00a202c0.field_4[cell].field_c = (510.0f - DAT_0078b09c[(int)y >> 2][(int)x >> 2])
                    * DAT_00a202c0.field_4[cell].field_c * (1 / 510.0f);
            DAT_00a20408.field_4[cell].field_0.field_0[0] = 0.0f;
            DAT_00a20408.field_4[cell].field_0.field_0[1] = 0.0f;
            DAT_00a20408.field_4[cell].field_0.field_0[2] = 0.0f;
            float west = DAT_0099c8b8[y][x - 1], north = DAT_0099c8b8[y - 1][x];
            float south = y < (unsigned)DAT_00a20358 ? DAT_0099c8b8[y + 1][x] : north;
            float east = x < (unsigned)DAT_00a20360 ? DAT_0099c8b8[y][x + 1] : west;
            if (layer) {
                DAT_00a203c8.field_4[cell] = DAT_009dcff8;
                continue;
            }
            float light = (DAT_009dd048.field_0[2] * 256.0f - ((east - west) * DAT_009dd048.field_0[0]
                           + (south - north) * DAT_009dd048.field_0[1]))
                * DAT_00a202c0.field_4[cell].field_c * DAT_008380a0[y][x];
            if (light > 1.0f)
                light = 1.0f;
            else if (light < 0.0f)
                light = 0.0f;
            WORD water = DAT_008180a0[y][x] & 0x1fff;
            WORD ground = DAT_0099c8b8[y][x];
            Type_00617880 *color = &DAT_00a203c8.field_4[cell];
            if (ground < water) {
                float depth = (water - ground) * (1 / 256.0f);
                if (DAT_00767abc->field_48.field_14 == 2)
                    depth = 0.0f;
                color->field_0[0] = (deep_sun.field_0[0] * depth + DAT_009dd028.red()) * light
                    + deep_ambient.field_0[0] * depth + DAT_009dcff8.red();
                color->field_0[1] = (deep_sun.field_0[1] * depth + DAT_009dd028.green()) * light
                    + deep_ambient.field_0[1] * depth + DAT_009dcff8.green();
                color->field_0[2] = (deep_sun.field_0[2] * depth + DAT_009dd028.blue()) * light
                    + deep_ambient.field_0[2] * depth + DAT_009dcff8.blue();
                if (DAT_00767abc->field_48.field_14 == 2) {
                    // Lava glows, on the cells beside it as well
                    int row = cell - x;
                    Type_00617880 *&colors = DAT_00a203c8.field_4;
                    colors[cell].field_0[0] += 0.3f;
                    if (y > (unsigned)DAT_00751900)
                        colors[row - DAT_00a2041c + x].field_0[0] += 0.1f;
                    if (y < (unsigned)DAT_00751904)
                        colors[row + DAT_00a2041c + x].field_0[0] += 0.1f;
                    if (x > (unsigned)DAT_007518f8) {
                        colors[cell - 1].field_0[0] += 0.1f;
                        if (y > (unsigned)DAT_00751900)
                            colors[row - DAT_00a2041c + x - 1].field_0[0] += 0.1f;
                        if (y < (unsigned)DAT_00751904)
                            colors[row + DAT_00a2041c + x - 1].field_0[0] += 0.1f;
                    }
                    if (x < (unsigned)DAT_007518fc) {
                        colors[cell + 1].field_0[0] += 0.1f;
                        if (y > (unsigned)DAT_00751900)
                            colors[row - DAT_00a2041c + x + 1].field_0[0] += 0.1f;
                        if (y < (unsigned)DAT_00751904)
                            colors[row + DAT_00a2041c + x + 1].field_0[0] += 0.1f;
                    }
                }
            } else {
                color->field_0[0] = DAT_009dd028.red() * light + DAT_009dcff8.red();
                color->field_0[1] = DAT_009dd028.green() * light + DAT_009dcff8.green();
                color->field_0[2] = DAT_009dd028.blue() * light + DAT_009dcff8.blue();
            }
        }
    }

    if (view_fog_of_war() == 1 || view_fog_of_war() == 2) {
        // The fog of war's edges smoothed: a lit cell takes the average of the
        // nine around it
        for (int times = DAT_007518c8; times; times--) {
            for (y = top + 1; y < bottom; y++) {
                cell = cell_index(left + 1, y);
                for (x = left + 1; x < right; x++, cell++) {
                    if (brightness(cell) > 0.0f) {
                        float average = brightness(cell + DAT_00a2041c + 1);
                        average += brightness(cell + DAT_00a2041c - 1);
                        average += brightness(cell + DAT_00a2041c);
                        average += brightness(cell - DAT_00a2041c + 1);
                        average += brightness(cell - DAT_00a2041c - 1);
                        average += brightness(cell - DAT_00a2041c);
                        average += brightness(cell + 1);
                        average += brightness(cell - 1);
                        average += brightness(cell);
                        average *= 1 / 9.0f;
                        if (average >= largest)
                            average = largest;
                        brightness(cell) = average;
                    }
                }
            }
        }
    }
    DAT_009dcf8c = DAT_007518fc;
    DAT_009dcf7c = DAT_007518fc - DAT_007518f8 + 1;
    DAT_009dcf88 = DAT_00751900;
    DAT_009dcf90 = DAT_007518f8;
    DAT_009dcf84 = DAT_00751904;
    DAT_009dcf80 = &DAT_00a20408;
    return 1;
}

// --- the ground drawn ---------------------------------------------------------

extern "C" BYTE DAT_00a3d520;           // what the editor shows, a bit each
extern "C" int DAT_00a30884;            // 0: the ground isn't lit
extern "C" int DAT_00a30890;            // the kinds of terrain shown
extern "C" int FUN_00483c70();          // the keys that show the arrows are down
extern "C" Type_00608380 DAT_009dc800;  // from the map to the camera
extern "C" float DAT_009dcd88;          // pixels to a tile at a depth of 1
extern "C" float DAT_009dcd1c;          // the middle of the screen
extern "C" float DAT_009dcd20;

__forceinline void set_fog_of_war(int mode)
{
    DAT_007518cc = DAT_009dd06c() || mode != 2 ? mode : 1;
}

extern "C" void __stdcall FUN_00618840(int mode)
{
    set_fog_of_war(mode);
}

extern "C" int __stdcall FUN_00609c10(const char *tiles)
{
    set_texture(DAT_00a20398, FUN_005ece90(tiles));
    memset(DAT_00a30474, 0, sizeof DAT_00a30474);
    DAT_00a308a4 = 1;
    set_texture(DAT_00a20394, FUN_005ece90("Terrains\\Water.tex"));
    set_texture(DAT_00a20390, FUN_005ece90("Terrains\\Lava.tex"));
    set_texture(DAT_00a2037c, FUN_005ece90("Textures\\TunnelWall.tex"));
    set_texture(DAT_00a20374, FUN_005ece90("Textures\\TunnelFloor.tex"));
    set_texture(DAT_00a20370, FUN_005ece90("Textures\\TunnelForbidden.tex"));
    set_texture(DAT_00a2036c, FUN_005ece90("Textures\\TunnelAllowed.tex"));
    set_texture(DAT_00a20368, FUN_005ece90("Textures\\Symbolic.tex"));
    set_fog_of_war(DAT_007518cc);
    return 1;
}

__forceinline int lit_alike(const Type_00612c80 *a, const Type_00612c80 *b)
{
    if (a->field_0.field_0[0] == b->field_0.field_0[0]
        && a->field_0.field_0[1] == b->field_0.field_0[1]
        && a->field_0.field_0[2] == b->field_0.field_0[2] && a->field_c == b->field_c)
        return 1;
    return 0;
}

extern "C" int __stdcall FUN_005be4d0(const Type_00612c80 *a, const Type_00612c80 *b)
{
    return lit_alike(a, b);
}

extern "C" void __stdcall FUN_00612be0(Type_005f12e0 *point, float x, float y, float z)
{
    double up = (double)DAT_009dc800.field_0[0][1] * x + (double)DAT_009dc800.field_0[1][1] * y
        + (double)DAT_009dc800.field_0[2][1] * z + DAT_009dc800.field_0[3][1];
    z = rounded((double)DAT_009dc800.field_0[0][2] * x + (double)DAT_009dc800.field_0[1][2] * y
                + (double)DAT_009dc800.field_0[2][2] * z + DAT_009dc800.field_0[3][2]);     // the depth
    double scale = (double)DAT_009dcd88 / z;
    // The scale is rounded for x, not for y
    up = scale * up + DAT_009dcd20;
    point->field_0[0] = (float)(((double)DAT_009dc800.field_0[0][0] * x
                                 + (double)DAT_009dc800.field_0[1][0] * y
                                 + DAT_009dc800.field_0[3][0]) * rounded(scale) + DAT_009dcd1c);
    point->field_0[1] = (float)up;
    point->field_0[2] = z;
}

// Which cells look like their neighbours
__forceinline void find_alike()
{
    int i;
    for (i = 0; i < DAT_00a203f4 - DAT_00a2041c - 1; i++) {
        Type_00612c80 *cells = DAT_00a20408.field_4;
        int below = DAT_00a2041c + i;
        cells[i].field_10 = 0;
        if (lit_alike(&cells[i], &cells[i + 1])) {
            if (FUN_005be4d0(&cells[below], &cells[below + 1]))
                cells[i].field_10 = FUN_005be4d0(&cells[i + 1], &cells[below]) ? 3 : 1;
        } else if (FUN_005be4d0(&cells[i], &cells[below])
                   && FUN_005be4d0(&cells[i + 1], &cells[below + 1])) {
            cells[i].field_10 = 2;
        }
    }
    for (i = DAT_00a203f4 - DAT_00a2041c; i < DAT_00a203f4; i++)
        DAT_00a20408.field_4[i].field_10 = 2;
    for (i = DAT_00a2041c - 1; i < DAT_00a203f4; i += DAT_00a2041c)
        DAT_00a20408.field_4[i].field_10 = 1;
    DAT_00a20408.field_4[DAT_00a203f4 - 1].field_10 = 3;
}

extern "C" void FUN_00612c80()
{
    if (!DAT_00a308a4)
        return;
    if (!DAT_007518d8) {
        // The water, drawn next, goes by them
        find_alike();
        return;
    }
    if (DAT_00751900 == -1)
        return;
    int lit = !(DAT_00a3d520 & 8);
    int arrows = FUN_00483c70() || DAT_00a3088c;
    int kinds = (DAT_00a3d520 & 0x20) || DAT_00a30890;
    if (!DAT_00a30884) {
        lit = 1;
        kinds = 0;
    }
    int resources = DAT_007518e0;
    if (arrows && !DAT_00a2038c)
        set_texture(DAT_00a2038c, FUN_005ece90("Textures\\Arrows.tex"));
    if (kinds && !DAT_00a20388)
        set_texture(DAT_00a20388, FUN_005ece90("Textures\\Terrains.tex"));
    if (resources && !DAT_00a20384)
        set_texture(DAT_00a20384, FUN_005ece90("Textures\\resource.tex"));
    DAT_009dd054(lit, arrows, kinds, resources);
}

// --- the fog -------------------------------------------------------------------

extern "C" float DAT_00a30874;          // a cell's fog: this, times its distance to the power of
extern "C" float DAT_00a30878;          // this, plus
extern "C" float DAT_00a3087c;          // this (0x5cff70)

__forceinline float without_sign(float a)
{
    return a < 0.0f ? -a : a;
}

// How far a cell is from where the camera looks, along the ground: the
// longer way and half the other
__forceinline float far_along(float dx, float dy)
{
    dy = without_sign(dy);
    dx = without_sign(dx);
    return dx < dy ? dx * 0.5f + dy : dy * 0.5f + dx;
}

// Each cell's fog in field_14, 255 for none and 0 for nothing but fog, and
// its distance from the camera in field_18. Where the fog of war's mode is 2
// it goes into this fog too, and is smoothed. What's drawn is brought closer
// if no cell is as far.
extern "C" void FUN_00617cc0()
{
    float camera_x, camera_y, camera_z;
    FUN_005fc0a0(&camera_x, &camera_y, &camera_z);
    float at_x = DAT_009dc854, at_y = DAT_009dc858;
    int fog = DAT_007518f4;
    if (view_fog_of_war() == 1)
        fog = 0;
    float farthest = 0.0f;
    unsigned x, y;
    int cell = 0;
    for (y = DAT_00751900; y <= (unsigned)DAT_00751904; y++) {
        for (x = DAT_007518f8; x <= (unsigned)DAT_007518fc; x++, cell++) {
            int height = DAT_0099c8b8[y][x], water = DAT_008180a0[y][x] & 0x1fff;
            if (water > height)
                height = water;
            // The longest of the three ways, half the next and a quarter of
            // the last
            float dz = without_sign(camera_z - height * (1 / 256.0f));
            float dy = without_sign(camera_y - (float)y);
            float dx = without_sign(camera_x - (float)x);
            float distance;
            if (dx > dz) {
                if (dx > dy) {
                    if (dy > dz)
                        distance = dz * 0.25f + dy * 0.5f + dx;
                    else
                        distance = dz * 0.5f + dy * 0.25f + dx;
                } else {
                    distance = dz * 0.25f + dx * 0.5f + dy;
                }
            } else if (dz > dy) {
                if (dy > dx)
                    distance = dy * 0.5f + dx * 0.25f + dz;
                else
                    distance = dy * 0.25f + dx * 0.5f + dz;
            } else {
                distance = dz * 0.5f + dx * 0.25f + dy;
            }
            float along = far_along(at_x - (float)x, at_y - (float)y);
            DAT_00a20408.field_4[cell].field_18 = distance;
            if (along > farthest)
                farthest = along;
            if (!fog) {
                DAT_00a20408.field_4[cell].field_14 = 255.0f;
            } else {
                if (distance < 0.0f)
                    distance = 0.0f;
                double thick = pow(distance, DAT_00a30878) * DAT_00a30874 + DAT_00a3087c;
                if (thick > 255.0f)
                    thick = 255.0f;
                else if (thick < 0.0f)
                    thick = 0.0f;
                DAT_00a20408.field_4[cell].field_14 = (float)(255.0f - thick);
                if (along > DAT_007518bc)
                    DAT_00a20408.field_4[cell].field_14 = 0.0f;
            }
        }
    }
    if (view_fog_of_war() == 2) {
        Class_00733b90 *part = DAT_00767a68->FUN_0047e0a0();
        for (y = DAT_00751900; y <= (unsigned)DAT_00751904; y++) {
            cell = (y - DAT_00751900) * DAT_00a2041c;
            for (x = DAT_007518f8; x <= (unsigned)DAT_007518fc; x++, cell++) {
                float seen = (8 - fogged(x, y, 0, part)) * 32.0f;
                float &here = DAT_00a20408.field_4[cell].field_14;
                here = here > seen ? seen : here;
            }
        }
        cell = 0;
        for (y = DAT_00751900; y <= (unsigned)DAT_00751904; y++)
            for (x = DAT_007518f8; x <= (unsigned)DAT_007518fc; x++, cell++)
                if (far_along(at_x - (float)x, at_y - (float)y) > DAT_007518bc)
                    DAT_00a20408.field_4[cell].field_14 = 0.0f;
        // Smoothed as the brightness is in 0x60a630
#define FOG(cell) DAT_00a20408.field_4[cell].field_14
        for (int times = DAT_007518c8; times; times--) {
            for (y = DAT_00751900 + 1; y < (unsigned)DAT_00751904; y++) {
                cell = (y - DAT_00751900) * DAT_00a2041c + 1;
                for (x = DAT_007518f8 + 1; x < (unsigned)DAT_007518fc; x++, cell++) {
                    if (FOG(cell) > 0.0f) {
                        float average = FOG(cell + 1);
                        average += FOG(cell - 1);
                        average += FOG(cell + DAT_00a2041c + 1);
                        average += FOG(cell + DAT_00a2041c);
                        average += FOG(cell + DAT_00a2041c - 1);
                        average += FOG(cell - DAT_00a2041c + 1);
                        average += FOG(cell - DAT_00a2041c);
                        average += FOG(cell - DAT_00a2041c - 1);
                        average += FOG(cell);
                        average *= 1 / 9.0f;
                        FOG(cell) = average;
                    }
                }
            }
        }
#undef FOG
    }
    if (farthest + 3.0f < DAT_007518bc)
        DAT_007518bc = farthest + 3.0f;
}

// --- the heights to stand on ---------------------------------------------------

extern "C" int DAT_00a30898;            // they're shown (0x4027d0 turns them off)
extern "C" WORD DAT_0095c8b8[2][256][256];  // by layer: where they aren't the ground's, something
                                            // stands there
extern "C" float DAT_009dc7f8;          // the mouse, on the screen
extern "C" float DAT_009dc7f4;

__forceinline float least(float a, float b)
{
    return a < b ? a : b;
}

__forceinline float most(float a, float b)
{
    return a < b ? b : a;
}

// As 0x612be0, but the terms are added from z to x: a statement each, or VC6
// adds them in its own order, and the last bit differs. The height on the
// screen, the depth and the scale are rounded too, or only the first (exact).
__forceinline void project(Type_005f12e0 &point, float x, float y, float z, int exact = 0)
{
    double sum = (double)DAT_009dc800.field_0[2][1] * z;
    sum += (double)DAT_009dc800.field_0[1][1] * y;
    sum += (double)DAT_009dc800.field_0[0][1] * x;
    sum += DAT_009dc800.field_0[3][1];
    float up = rounded(sum);
    sum = (double)DAT_009dc800.field_0[2][2] * z;
    sum += (double)DAT_009dc800.field_0[1][2] * y;
    sum += (double)DAT_009dc800.field_0[0][2] * x;
    sum += DAT_009dc800.field_0[3][2];
    double depth = exact ? sum : rounded(sum);
    double scale = exact ? DAT_009dcd88 / depth : rounded(DAT_009dcd88 / depth);
    sum = (double)DAT_009dc800.field_0[1][0] * y;
    sum += (double)DAT_009dc800.field_0[0][0] * x;
    sum += DAT_009dc800.field_0[3][0];
    point.field_0[0] = (float)(sum * scale + DAT_009dcd1c);
    point.field_0[1] = (float)(scale * up + DAT_009dcd20);
    point.field_0[2] = (float)depth;
}

// Where the water is above the ground, its point there goes where this one is
__forceinline void put_water(int cell, unsigned x, unsigned y, const Type_005f12e0 &point)
{
    if (DAT_0099c8b8[y][x] < (DAT_008180a0[y][x] & 0x1fff)) {
        DAT_00a202c0.field_4[cell].field_0 = point;
    }
}

// The cell under the mouse, if it's the nearest so far
__forceinline void look(const Type_005f12e0 &a, const Type_005f12e0 &b, const Type_005f12e0 &c,
                        const Type_005f12e0 &d, unsigned x, unsigned y, int layer = 0)
{
    if (!DAT_00a308a8)
        return;
    const Type_00610ff0 mouse = { { DAT_009dc7f8, DAT_009dc7f4 } };
    const Type_00610ff0 left_top = { { a.field_0[0], a.field_0[1] } };
    const Type_00610ff0 left_bottom = { { b.field_0[0], b.field_0[1] } };
    const Type_00610ff0 right_top = { { c.field_0[0], c.field_0[1] } };
    const Type_00610ff0 right_bottom = { { d.field_0[0], d.field_0[1] } };
    float depth;
    if (FUN_00610ff0(&left_top, &left_bottom, &right_bottom, &mouse, DAT_009dd0c4)) {
        depth = a.field_0[2];
        depth += b.field_0[2];
        depth += d.field_0[2];
    } else if (FUN_00610ff0(&left_top, &right_bottom, &right_top, &mouse, DAT_009dd0c4)) {
        depth = a.field_0[2];
        depth += c.field_0[2];
        depth += d.field_0[2];
    } else {
        return;
    }
    if (DAT_00a308b8 < 0.0f || DAT_00a308b8 > depth) {
        DAT_00a308b8 = depth;
        DAT_009dcd94 = layer;
        DAT_009dcd8c = x;
        DAT_009dcd90 = y;
    }
}

// The cells whose height to stand on isn't the ground's, each a flat square
// that high, half see-through: blue, or red two tiles above the ground where
// it's lower
extern "C" void FUN_00615020()
{
    if (!DAT_00a308a4 || !DAT_00a30898 || DAT_00751900 == -1)
        return;
    DAT_009dd130(0);
    DAT_009dd108();
    int layer = view_layer() != 0;
#define GROUND(x, y) (layer ? 0x800 : DAT_0099c8b8[y][x])
    for (unsigned y = DAT_00751900; y < (unsigned)DAT_00751904; y++) {
        for (unsigned x = DAT_007518f8; x < (unsigned)DAT_007518fc; x++) {
            if (!((DAT_00a20474[x + 1][y + 1] | DAT_00a20474[x][y + 1] | DAT_00a20474[x + 1][y]
                   | DAT_00a20474[x][y]) & 6))
                continue;
            int height = DAT_0095c8b8[layer][y][x];
            if (height == GROUND(x, y))
                continue;
            Type_005f0a20 color = { { 0.0f, 0.0f, DAT_009dd0bc, 128.0f } };
            if (height < GROUND(x, y)) {
                color.set(DAT_009dd0bc, 0.0f, 0.0f);
                height = GROUND(x, y) + 0x200;
            }
            float z = height * (1 / 256.0f);
            int at = cell_index(x, y);
            int below = cell_index(x, y + 1);
            Type_005f12e0 a, b, c, d;
            project(a, (float)x, (float)y, z);
            put_water(at, x, y, a);
            project(b, (float)x, (float)(y + 1), z, 1);
            put_water(below, x, y + 1, b);
            project(c, (float)(x + 1), (float)y, z);
            put_water(at + 1, x + 1, y, c);
            project(d, (float)(x + 1), (float)(y + 1), z);
            put_water(below + 1, x + 1, y + 1, d);
            float right = most(most(a.field_0[0], b.field_0[0]), most(c.field_0[0], d.field_0[0]));
            float left = least(least(a.field_0[0], b.field_0[0]), least(c.field_0[0], d.field_0[0]));
            float bottom = most(most(a.field_0[1], b.field_0[1]), most(c.field_0[1], d.field_0[1]));
            float top = least(least(a.field_0[1], b.field_0[1]), least(c.field_0[1], d.field_0[1]));
            if (left < DAT_009dc7f8 && DAT_009dc7f8 < right && top < DAT_009dc7f4
                && DAT_009dc7f4 < bottom)
                look(a, b, c, d, x, y);
            const Type_00612c80 *cells = DAT_00a20408.field_4;
            DAT_009dd170(&b, &color, 0.0f, 0.0f, cells[below].field_14, &d, &color, 0.0f, 0.0f,
                         cells[below + 1].field_14, &c, &color, 0.0f, 0.0f, cells[at + 1].field_14);
            cells = DAT_00a20408.field_4;
            DAT_009dd170(&b, &color, 0.0f, 0.0f, cells[below].field_14, &c, &color, 0.0f, 0.0f,
                         cells[at + 1].field_14, &a, &color, 0.0f, 0.0f, cells[at].field_14);
        }
    }
#undef GROUND
    DAT_009dd104();
}

// --- the water and the lava -----------------------------------------------------------------

extern "C" Class_0073b060 DAT_00a202a8;     // the lava's colour at each cell
extern "C" BYTE DAT_00a672fc[256];          // random numbers
extern "C" unsigned DAT_00767a50;           // the tick
extern "C" DWORD DAT_008dc8a0[256][256];    // what each cell is, a tunnel's ways among it
extern "C" int DAT_00a30474[63];            // the editor's pictures

// Whether a unit gets from a cell one of the ways, by the bits the cells
// keep: up, right, down, left, then up left, up right, down right, down
// left. A way back is the other cell's. In the tunnels, four bits on.
__forceinline int way_open(int x, int y, int way, int layer)
{
    int at_x = x;
    if (way == 1 || way == 6)
        at_x++;
    if (way == 7)
        at_x--;
    if (way == 7 || way == 2 || way == 6)
        y++;
    return (DAT_008dc8a0[y][at_x] & 1 << (way % 2 + 4 + layer * 4 + way / 4 * 2)) != 0;
}

// Where in a square texture a corner is, as the texture's turned eighths of
// a turn on: a few dots from its edge
struct Type_00615a90 {
    __forceinline Type_00615a90(float low, float high)
    {
#define PUT(at, a, b, c, d, e, f, g, h)                                         \
    at[0] = a, at[1] = b, at[2] = c, at[3] = d, at[4] = e, at[5] = f, at[6] = g, at[7] = h
        PUT(left_top_u, low, low, high, high, low, high, high, low);
        PUT(left_bottom_u, low, high, high, low, low, low, high, high);
        PUT(left_bottom_v, high, high, low, low, low, high, high, low);
        PUT(right_top_u, high, low, low, high, high, high, low, low);
        PUT(right_top_v, low, low, high, high, high, low, low, high);
        PUT(right_bottom_u, high, high, low, low, high, low, low, high);
        PUT(right_bottom_v, high, low, low, high, low, low, high, high);
        PUT(left_top_v, low, high, high, low, high, high, low, low);
#undef PUT
    }

    float left_top_u[8];
    float right_bottom_u[8];
    float left_top_v[8];
    float right_bottom_v[8];
    float left_bottom_u[8];
    float right_top_u[8];
    float right_top_v[8];
    float left_bottom_v[8];
};

// A cell's brightness as a colour
__forceinline void take_bright(Type_00617880 &color, float bright)
{
    color.field_0[0] = bright;
    color.field_0[1] = bright;
    color.field_0[2] = bright;
}

#define AS_COLOR(color) ((const Type_005f0a20 *)&(color))
#define CELL(at) DAT_00a20408.field_4[at]

// What's shown over a cell: the ways off it if they are to be seen, and the
// editor's picture. across: whether its triangles meet from its lower left to
// its upper right. The corners at the sides have each other's colour.
// fog_at, fog_below: the cells whose fog they take, its own and the one below.
__forceinline void draw_marks(int arrows, int x, int y, const Type_005f12e0 *left_top,
                              const Type_005f12e0 *left_bottom, const Type_005f12e0 *right_top,
                              const Type_005f12e0 *right_bottom, int across, int fog_at,
                              int fog_below, int layer = 0)
{
    int at = cell_index(x, y);
    int below = cell_index(x, y + 1);
    Type_00617880 left_top_color, left_bottom_color, right_top_color, right_bottom_color;
    if (arrows) {
        // Four in a picture, and then the four between
        float right_bottom_fog = CELL(fog_below + 1).field_14;
        float right_top_fog = CELL(fog_at + 1).field_14;
        float left_bottom_fog = CELL(fog_below).field_14;
        float left_top_fog = CELL(fog_at).field_14;
        Type_00615a90 turned(DAT_009dd0c0 * 0.03125f, DAT_009dd0c0 * 0.96875f);
        take_bright(left_top_color, CELL(at).field_c);
        take_bright(left_bottom_color, CELL(at + 1).field_c);
        take_bright(right_top_color, CELL(below).field_c);
        take_bright(right_bottom_color, CELL(below + 1).field_c);
        for (int i = 0; i < 2; i++) {
            int ways = 0;
            if (way_open(x, y, i * 2, layer))
                ways = 1;
            if (way_open(x, y, 3 - i * 2, layer))
                ways |= 2;
            if (way_open(x, y, 4 + i * 2, layer))
                ways |= 4;
            if (way_open(x, y, 5 + i * 2, layer))
                ways |= 8;
            if (!ways)
                continue;
            DAT_00a2038c->FUN_005ed240(ways, 0x1000 - DAT_00a30880);
            int turn = i * 2;
#define LEFT_TOP                                                                \
    left_top, AS_COLOR(left_top_color), turned.left_top_u[turn], turned.left_top_v[turn], left_top_fog
#define LEFT_BOTTOM                                                             \
    left_bottom, AS_COLOR(left_bottom_color), turned.left_bottom_u[turn],       \
        turned.left_bottom_v[turn], left_bottom_fog
#define RIGHT_TOP                                                               \
    right_top, AS_COLOR(right_top_color), turned.right_top_u[turn], turned.right_top_v[turn], \
        right_top_fog
#define RIGHT_BOTTOM                                                            \
    right_bottom, AS_COLOR(right_bottom_color), turned.right_bottom_u[turn],    \
        turned.right_bottom_v[turn], right_bottom_fog
            if (!across) {
                DAT_009dd160(LEFT_BOTTOM, RIGHT_BOTTOM, LEFT_TOP);
                DAT_009dd160(LEFT_TOP, RIGHT_BOTTOM, RIGHT_TOP);
            } else {
                DAT_009dd160(LEFT_BOTTOM, RIGHT_BOTTOM, RIGHT_TOP);
                DAT_009dd160(LEFT_BOTTOM, RIGHT_TOP, LEFT_TOP);
            }
#undef LEFT_TOP
#undef LEFT_BOTTOM
#undef RIGHT_TOP
#undef RIGHT_BOTTOM
        }
    }

    float right_bottom_fog = CELL(fog_below + 1).field_14;
    float right_top_fog = CELL(fog_at + 1).field_14;
    float left_bottom_fog = CELL(fog_below).field_14;
    float left_top_fog = CELL(fog_at).field_14;
    unsigned picture = layer ? DAT_008dc8a0[y][x] >> 27 : DAT_008dc8a0[y][x] >> 22 & 31;
    if (!picture)
        return;
    float far_edge = DAT_009dd0c0 * 0.96875f, near_edge = DAT_009dd0c0 * 0.03125f;
    take_bright(left_top_color, CELL(at).field_c);
    take_bright(left_bottom_color, CELL(at + 1).field_c);
    take_bright(right_top_color, CELL(below).field_c);
    take_bright(right_bottom_color, CELL(below + 1).field_c);
    DAT_00a20368->FUN_005ed240(DAT_00a30474[picture - 1], 0x1000 - DAT_00a30880);
#define LEFT_TOP left_top, AS_COLOR(left_top_color), near_edge, near_edge, left_top_fog
#define LEFT_BOTTOM left_bottom, AS_COLOR(left_bottom_color), near_edge, far_edge, left_bottom_fog
#define RIGHT_TOP right_top, AS_COLOR(right_top_color), far_edge, near_edge, right_top_fog
#define RIGHT_BOTTOM right_bottom, AS_COLOR(right_bottom_color), far_edge, far_edge, right_bottom_fog
    if (!across) {
        DAT_009dd160(LEFT_BOTTOM, RIGHT_BOTTOM, LEFT_TOP);
        DAT_009dd160(LEFT_TOP, RIGHT_BOTTOM, RIGHT_TOP);
    } else {
        DAT_009dd160(LEFT_BOTTOM, RIGHT_BOTTOM, RIGHT_TOP);
        DAT_009dd160(LEFT_BOTTOM, RIGHT_TOP, LEFT_TOP);
    }
#undef LEFT_TOP
#undef LEFT_BOTTOM
#undef RIGHT_TOP
#undef RIGHT_BOTTOM
}

// The light on level ground, from 0 to 1; its blue as it is before it's rounded
__forceinline double light_level_ground(Type_00617880 &color)
{
    double sun = (DAT_009dd048.field_0[1] + DAT_009dd048.field_0[0]) * 0.0f + DAT_009dd048.field_0[2];
    if (sun < 0.0f)
        sun = 0.0f;
    color.field_0[0] = (float)(sun * DAT_009dd028.field_0[0] + DAT_009dcff8.field_0[0]);
    color.field_0[1] = (float)(sun * DAT_009dd028.field_0[1] + DAT_009dcff8.field_0[1]);
    double blue = sun * DAT_009dd028.field_0[2] + DAT_009dcff8.field_0[2];
    if (color.field_0[0] > 1.0f)
        color.field_0[0] = 1.0f;
    if (color.field_0[1] > 1.0f)
        color.field_0[1] = 1.0f;
    if (blue > 1.0f)
        blue = 1.0f;
    if (color.field_0[0] < 0.0f)
        color.field_0[0] = 0.0f;
    if (color.field_0[1] < 0.0f)
        color.field_0[1] = 0.0f;
    if (blue < 0.0f)
        blue = 0.0f;
    color.field_0[2] = (float)blue;
    return blue;
}

extern "C" void FUN_00615a90()
{
    if (!DAT_00a308a4 || DAT_00767abc->field_48.field_14 != 2 || DAT_00751900 == -1)
        return;
    srand(DAT_00751904 * DAT_007518fc * DAT_007518f8 * DAT_00751900);
    int arrows = FUN_00483c70() || DAT_00a3088c;
    float high = DAT_009dd0c0 * (63 / 64.0f);
    float low = DAT_009dd0c0 * (1 / 64.0f);
    DAT_009dd130(0);
    int tick = DAT_00767a50;

    Type_00617880 color;
    light_level_ground(color);
    array_set_size(&DAT_00a202a8, DAT_00a203f4);
    int cell = 0;
    unsigned x, y;
    for (y = DAT_00751900; y <= (unsigned)DAT_00751904; y++)
        for (x = DAT_007518f8; x <= (unsigned)DAT_007518fc; x++, cell++) {
            DAT_00a202a8.field_4[cell] = color;
            if (DAT_0099c8b8[y][x] < (DAT_008180a0[y][x] & 0x1fff)) {
                // It glows red
                DAT_00a20408.field_4[cell].field_0.field_0[0] += 1.0f;
                DAT_00a202a8.field_4[cell].add(DAT_00a20408.field_4[cell].field_0);
            }
            // Up to 1, and then from 1: all are 1
            Type_00617880 *own = &DAT_00a202a8.field_4[cell];
            if (own->field_0[0] > 1.0f)
                own->field_0[0] = 1.0f;
            if (own->field_0[1] > 1.0f)
                own->field_0[1] = 1.0f;
            if (own->field_0[2] > 1.0f)
                own->field_0[2] = 1.0f;
            own = &DAT_00a202a8.field_4[cell];
            if (own->field_0[0] < 1.0f)
                own->field_0[0] = 1.0f;
            if (own->field_0[1] < 1.0f)
                own->field_0[1] = 1.0f;
            if (own->field_0[2] < 1.0f)
                own->field_0[2] = 1.0f;
            float bright = DAT_00a20408.field_4[cell].field_c;
            own = &DAT_00a202a8.field_4[cell];
            own->field_0[0] *= bright;
            own->field_0[1] *= bright;
            own->field_0[2] *= bright;
        }

    for (y = DAT_00751900; y < (unsigned)DAT_00751904; y++) {
        int first = 1;
        Type_005f12e0 left_top, left_bottom, right_top, right_bottom;
        for (x = DAT_007518f8; x < (unsigned)DAT_007518fc; x++) {
            if (!((DAT_00a20474[x + 1][y + 1] | DAT_00a20474[x][y + 1] | DAT_00a20474[x + 1][y]
                   | DAT_00a20474[x][y]) & 4)) {
                first = 1;
                continue;
            }
#define HEIGHT(x, y) ((DAT_008180a0[y][x] & 0x1fff) * (1 / 256.0f))
            if (first) {
                project(left_top, (float)x, (float)y, HEIGHT(x, y));
                project(left_bottom, (float)x, (float)(y + 1), HEIGHT(x, y + 1));
            } else {
                left_top = right_top;
                left_bottom = right_bottom;
            }
            project(right_top, (float)(x + 1), (float)y, HEIGHT(x + 1, y));
            project(right_bottom, (float)(x + 1), (float)(y + 1), HEIGHT(x + 1, y + 1));
#undef HEIGHT
            first = 0;
            int at = cell_index(x, y);
            int below = cell_index(x, y + 1);
            float right = most(most(left_top.field_0[0], left_bottom.field_0[0]),
                               most(right_top.field_0[0], right_bottom.field_0[0]));
            float left = least(least(left_top.field_0[0], left_bottom.field_0[0]),
                               least(right_top.field_0[0], right_bottom.field_0[0]));
            float bottom = most(most(left_top.field_0[1], left_bottom.field_0[1]),
                                most(right_top.field_0[1], right_bottom.field_0[1]));
            float top = least(least(left_top.field_0[1], left_bottom.field_0[1]),
                              least(right_top.field_0[1], right_bottom.field_0[1]));
            if (left < DAT_009dc7f8 && DAT_009dc7f8 < right && top < DAT_009dc7f4
                && DAT_009dc7f4 < bottom)
                look(left_top, left_bottom, right_top, right_bottom, x, y);

            // Its picture: one of the texture's four rows, and in it the
            // frame, not the same as its neighbours'
            int random = DAT_00a672fc[(int)((y + 1) * x + y) % 256];
            DAT_00a20390->FUN_005ed240((tick / 8 + random) % 4 + random % 4 * 4,
                                       0x1000 - DAT_00a30880);
#define LAVA(at) AS_COLOR(DAT_00a202a8.field_4[at])
            DAT_009dd160(&left_bottom, LAVA(below), low, high, CELL(below).field_14, &right_bottom,
                         LAVA(below + 1), high, high, CELL(below + 1).field_14, &left_top, LAVA(at),
                         low, low, CELL(at).field_14);
            DAT_009dd160(&left_top, LAVA(at), low, low, CELL(at).field_14, &right_bottom,
                         LAVA(below + 1), high, high, CELL(below + 1).field_14, &right_top,
                         LAVA(at + 1), high, low, CELL(at + 1).field_14);

            draw_marks(arrows, x, y, &left_top, &left_bottom, &right_top, &right_bottom, 1, at, below);
#undef LAVA
        }
    }
}

// --- the tunnels' walls ---------------------------------------------------------

const DWORD TUNNEL = 0x80000;       // of DAT_008dc8a0

extern "C" float DAT_00751908;      // Graph.MipMap.Factor

// A point as the camera sees it, with the last of the sums' terms chosen: the
// inlined copies of 0x612be0 differ in it, and so in the last bit
#define LAST_X(axis, x, y, z)                                                   \
    ((double)DAT_009dc800.field_0[2][axis] * z + (double)DAT_009dc800.field_0[1][axis] * y \
     + (double)DAT_009dc800.field_0[0][axis] * x)
#define LAST_Z(axis, x, y, z)                                                   \
    ((double)DAT_009dc800.field_0[0][axis] * x + (double)DAT_009dc800.field_0[1][axis] * y \
     + (double)DAT_009dc800.field_0[2][axis] * z)
#define PUT_POINT(point, x, y, z, UP, DEPTH)                                    \
    {                                                                           \
        float up = rounded(UP(1, x, y, z) + DAT_009dc800.field_0[3][1]);        \
        float depth = rounded(DEPTH(2, x, y, z) + DAT_009dc800.field_0[3][2]);  \
        float scale = rounded((double)DAT_009dcd88 / depth);                    \
        point.field_0[0] = (float)(((double)DAT_009dc800.field_0[1][0] * y      \
                                    + (double)DAT_009dc800.field_0[0][0] * x    \
                                    + DAT_009dc800.field_0[3][0]) * scale + DAT_009dcd1c); \
        point.field_0[1] = (float)((double)scale * up + DAT_009dcd20);          \
        point.field_0[2] = depth;                                               \
    }

// A side of a tunnel's cell, from its edge at the floor up: six points at
// each end, what a corner's profile has, halfway between the cell's own and
// that of the cell around the corner
struct Type_006111e0 {
    Type_005f12e0 a[6];
    Type_005f12e0 b[6];
    float a_v[6];
    float b_v[6];
    Type_005f0a20 a_color[6];
    Type_005f0a20 b_color[6];
};

// A corner's colour: the ground's light there, as bright and as solid as the
// two profiles say
__forceinline void take_wall(Type_005f0a20 &color, int cell, const Type_0060d380 &one,
                             const Type_0060d380 &other, int i)
{
    const Type_00617880 &light = DAT_00a203c8.field_4[cell];
    color.field_0[0] = light.field_0[0];
    color.field_0[1] = light.field_0[1];
    color.field_0[2] = light.field_0[2];
    double bright = ((double)one.field_0[i].field_c + other.field_0[i].field_c) * 0.5f;
    color.field_0[0] = (float)(bright * color.field_0[0]);
    color.field_0[1] = (float)(bright * color.field_0[1]);
    color.field_0[2] = (float)(bright * color.field_0[2]);
    color.field_0[3] = (float)(((double)one.field_0[i].field_14 + other.field_0[i].field_14) * 0.5f);
}

__forceinline void draw_wall(const Type_006111e0 &wall, int kind, float low, float high)
{
    DAT_00a2037c->FUN_005ed240(kind, 0x1000 - DAT_00a30880);
    DAT_009dd108();
    for (int i = 0; i < 5; i++) {
        DAT_009dd174(&wall.b[i + 1], &wall.b_color[i + 1], high, wall.b_v[i + 1], 255.0f,
                     &wall.b[i], &wall.b_color[i], high, wall.b_v[i], 255.0f, &wall.a[i],
                     &wall.a_color[i], low, wall.a_v[i], 255.0f);
        DAT_009dd174(&wall.b[i + 1], &wall.b_color[i + 1], high, wall.b_v[i + 1], 255.0f,
                     &wall.a[i], &wall.a_color[i], low, wall.a_v[i], 255.0f, &wall.a[i + 1],
                     &wall.a_color[i + 1], low, wall.a_v[i + 1], 255.0f);
    }
}

// The tunnels' walls seen from above, see-through: a cell's sides where the
// next one isn't a tunnel's
extern "C" void FUN_006111e0()
{
    if (!DAT_00a308a4)
        return;
    if (!DAT_007518dc) {
        find_alike();
        return;
    }
    if (DAT_00751900 == -1 || !DAT_00a30894 && !DAT_007518e8)
        return;
    find_alike();
    for (int y = DAT_00751900; (unsigned)y < (unsigned)DAT_00751904; y++) {
        for (int x = DAT_007518f8; (unsigned)x < (unsigned)DAT_007518fc; x++) {
            if (!((DAT_00a20474[x + 1][y + 1] | DAT_00a20474[x][y + 1] | DAT_00a20474[x + 1][y]
                   | DAT_00a20474[x][y]) & 2))
                continue;
            if (!(DAT_008dc8a0[y][x] & TUNNEL))
                continue;
            int away = (int)(DAT_00a20408.field_4[cell_index(x, y)].field_18 / DAT_00751908
                             * (1 / 256.0f));
            DAT_00a20398->FUN_005ed240(DAT_007b00a0[y][x], 0x1000 - away - DAT_00a30880);
            DAT_009dd108();
            if (!DAT_007518e8)
                continue;
            int kind = DAT_007b00a0[y][x];
            const Type_0060d380 *own = &DAT_009dd1a0[kind];
            Type_006111e0 wall;
            int a_way, b_way, a_kind, b_kind, i;
#define IS_TUNNEL(across, down) (DAT_008dc8a0[y + (down)][x + (across)] & TUNNEL)
#define KIND(across, down) DAT_007b00a0[y + (down)][x + (across)]
            // Around a corner: outwards along the next cell's side, straight on
            // beside this one's, or inwards along its own
#define CORNER(way, around, outer, next, outwards, inwards)                     \
    if (IS_TUNNEL outer) {                                                      \
        way = outwards;                                                         \
        around = KIND outer;                                                    \
    } else if (IS_TUNNEL next) {                                                \
        way = 0;                                                                \
        around = KIND next;                                                     \
    } else {                                                                    \
        way = inwards;                                                          \
        around = kind;                                                          \
    }
#define HALF(profile, part)                                                     \
    (((double)(profile).field_0[i].part + own->field_0[i].part) * 0.5f)
#define SUM(profile) ((double)(profile).field_0[i].field_0[0] + own->field_0[i].field_0[0])
#define HEIGHT(profile) (HALF(profile, field_0[1]) + 8.0f)
#define ENDS(a_x, a_y, b_x, b_y)                                                \
    {                                                                           \
        const Type_0060d380 &a = DAT_009dd1a0[a_kind], &b = DAT_009dd1a0[b_kind]; \
        wall.a_v[i] = (float)(both - ((double)a.field_0[i].field_0[2] + own->field_0[i].field_0[2]) \
                              * DAT_009dd0c0 * 0.5f);                           \
        wall.b_v[i] = (float)(both - ((double)b.field_0[i].field_0[2] + own->field_0[i].field_0[2]) \
                              * DAT_009dd0c0 * 0.5f);                           \
        take_wall(wall.a_color[i], cell_index(a_x, a_y), a, *own, i);           \
        take_wall(wall.b_color[i], cell_index(b_x, b_y), b, *own, i);           \
    }
            if (!IS_TUNNEL(1, 0)) {
                CORNER(a_way, a_kind, (1, -1), (0, -1), 1, -1);
                CORNER(b_way, b_kind, (1, 1), (0, 1), -1, 1);
                float high = DAT_009dd0c0 * (63 / 64.0f), low = DAT_009dd0c0 * (1 / 64.0f);
                float both = low + high;
                for (i = 0; i < 6; i++) {
                    const Type_0060d380 &a = DAT_009dd1a0[a_kind], &b = DAT_009dd1a0[b_kind];
                    FUN_00612be0(&wall.a[i], (float)(SUM(a) * 0.5f + (float)(x + 1)),
                                 (float)((float)a_way * SUM(a) * 0.5f + (float)y), (float)HEIGHT(a));
                    FUN_00612be0(&wall.b[i], (float)(SUM(b) * 0.5f + (float)(x + 1)),
                                 (float)((float)b_way * SUM(b) * 0.5f + (float)(y + 1)),
                                 (float)HEIGHT(b));
                    ENDS(x + 1, y, x + 1, y + 1);
                }
                draw_wall(wall, kind, low, high);
            }
            if (!IS_TUNNEL(-1, 0)) {
                CORNER(b_way, b_kind, (-1, -1), (0, -1), 1, -1);
                CORNER(a_way, a_kind, (-1, 1), (0, 1), -1, 1);
                float high = DAT_009dd0c0 * (63 / 64.0f), low = DAT_009dd0c0 * (1 / 64.0f);
                float both = low + high;
                for (i = 0; i < 6; i++) {
                    const Type_0060d380 &a = DAT_009dd1a0[a_kind], &b = DAT_009dd1a0[b_kind];
                    float at_y = rounded((float)a_way * SUM(a) * 0.5f + (float)(y + 1));
                    double at_x = (float)x - SUM(a) * 0.5f, height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_X, LAST_Z);
                    at_y = rounded((float)b_way * SUM(b) * 0.5f + (float)y);
                    at_x = (float)x - SUM(b) * 0.5f;
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    ENDS(x, y + 1, x, y);
                }
                draw_wall(wall, kind, low, high);
            }
            if (!IS_TUNNEL(0, 1)) {
                CORNER(b_way, b_kind, (-1, 1), (-1, 0), 1, -1);
                CORNER(a_way, a_kind, (1, 1), (1, 0), -1, 1);
                float high = DAT_009dd0c0 * (63 / 64.0f), low = DAT_009dd0c0 * (1 / 64.0f);
                float both = low + high;
                for (i = 0; i < 6; i++) {
                    const Type_0060d380 &a = DAT_009dd1a0[a_kind], &b = DAT_009dd1a0[b_kind];
                    float at_y = rounded(SUM(a) * 0.5f + (float)(y + 1));
                    double at_x = (float)a_way * SUM(a) * 0.5f + (float)(x + 1), height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    at_y = rounded(SUM(b) * 0.5f + (float)(y + 1));
                    at_x = (float)b_way * SUM(b) * 0.5f + (float)x;
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_Z, LAST_X);
                    ENDS(x + 1, y + 1, x, y + 1);
                }
                draw_wall(wall, kind, low, high);
            }
            if (!IS_TUNNEL(0, -1)) {
                CORNER(a_way, a_kind, (-1, -1), (-1, 0), 1, -1);
                CORNER(b_way, b_kind, (1, -1), (1, 0), -1, 1);
                float high = DAT_009dd0c0 * (63 / 64.0f), low = DAT_009dd0c0 * (1 / 64.0f);
                float both = low + high;
                for (i = 0; i < 6; i++) {
                    const Type_0060d380 &a = DAT_009dd1a0[a_kind], &b = DAT_009dd1a0[b_kind];
                    float at_y = rounded((float)y - SUM(a) * 0.5f);
                    double at_x = (float)a_way * SUM(a) * 0.5f + (float)x, height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_Z, LAST_X);
                    at_y = rounded((float)y - SUM(b) * 0.5f);
                    at_x = (float)b_way * SUM(b) * 0.5f + (float)(x + 1);
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_Z, LAST_X);
                    ENDS(x, y, x + 1, y);
                }
                draw_wall(wall, kind, low, high);
            }
#undef ENDS
#undef HEIGHT
#undef SUM
#undef HALF
#undef CORNER
#undef KIND
#undef IS_TUNNEL
        }
    }
}

// The brighter of each colour
__forceinline void take_brighter(Type_00617880 &color, const Type_00617880 &light)
{
    color.field_0[0] = most(light.field_0[0], color.field_0[0]);
    color.field_0[1] = most(light.field_0[1], color.field_0[1]);
    color.field_0[2] = most(light.field_0[2], color.field_0[2]);
}

// A cell's corner as the camera sees it, 8 up: the tunnels' floor. EXACT: the
// scale and how far up it is stay as they are (double), or are rounded
#define PUT_CORNER(point, at, x, y, EXACT)                                      \
    {                                                                           \
        double up = EXACT(LAST_Z(1, x, y, 8.0f) + DAT_009dc800.field_0[3][1]); \
        float depth = rounded(LAST_Z(2, x, y, 8.0f) + DAT_009dc800.field_0[3][2]); \
        double scale = EXACT((double)DAT_009dcd88 / depth);                     \
        point.field_0[0] = (float)(((double)DAT_009dc800.field_0[1][0] * y      \
                                    + (double)DAT_009dc800.field_0[0][0] * x    \
                                    + DAT_009dc800.field_0[3][0]) * scale + DAT_009dcd1c); \
        point.field_0[1] = (float)(scale * up + DAT_009dcd20);                  \
        point.field_0[2] = depth;                                               \
        DAT_00a202c0.field_4[at].field_0 = point;                               \
    }

// A side of a tunnel's cell, from the floor's corners (the first point of
// each end) up
struct Type_0060d7a0 {
    Type_005f12e0 a[6];
    Type_005f12e0 b[6];
    float a_v[6];
    float b_v[6];
    Type_00617880 a_color[6];
    Type_00617880 b_color[6];
};

__forceinline void take_wall(Type_00617880 &color, const Type_00617880 &light, const Type_0060d380 &one,
                             const Type_0060d380 &other, int i)
{
    color = light;
    double bright = ((double)one.field_0[i].field_c + other.field_0[i].field_c) * 0.5f;
    color.field_0[0] = (float)(bright * color.field_0[0]);
    color.field_0[1] = (float)(bright * color.field_0[1]);
    color.field_0[2] = (float)(bright * color.field_0[2]);
}

__forceinline void draw_wall(const Type_0060d7a0 &wall, int kind, float low, float high)
{
    DAT_00a2037c->FUN_005ed240(kind, 0x1000 - DAT_00a30880);
    for (int i = 0; i < 5; i++) {
        DAT_009dd168(&wall.b[i], AS_COLOR(wall.b_color[i]), high, wall.b_v[i], 255.0f, &wall.b[i + 1],
                     AS_COLOR(wall.b_color[i + 1]), high, wall.b_v[i + 1], 255.0f, &wall.a[i],
                     AS_COLOR(wall.a_color[i]), low, wall.a_v[i], 255.0f);
        DAT_009dd168(&wall.a[i], AS_COLOR(wall.a_color[i]), low, wall.a_v[i], 255.0f, &wall.b[i + 1],
                     AS_COLOR(wall.b_color[i + 1]), high, wall.b_v[i + 1], 255.0f, &wall.a[i + 1],
                     AS_COLOR(wall.a_color[i + 1]), low, wall.a_v[i + 1], 255.0f);
    }
}

extern "C" int DAT_00a3089c;            // the tunnels' shapes have been read
extern "C" int DAT_007518ec;            // Graph.Tunnels.Forbidden
extern "C" unsigned __stdcall FUN_0056c310(int x, int y, int layer);

const int ROCK = 'A';                   // of DAT_007b00a0: no tunnel can be dug

// The tunnels seen from inside: their light, floors and walls
extern "C" void FUN_0060d7a0()
{
    DAT_00a308b8 = 10000.0f;
    if (!DAT_00a3089c) {
        DAT_00a3089c = 1;
        LoadTunnelsAtd();
    }
    if (!DAT_00a308a4)
        return;
    if (!DAT_007518dc) {
        find_alike();
        return;
    }
    if (DAT_00751900 == -1)
        return;
    int cell;
    unsigned x, y;
    for (cell = 0; cell < DAT_00a203f4; cell++)
        DAT_00a203c8.field_4[cell] = DAT_00a30868;
#define IS_TUNNEL(across, down) (DAT_008dc8a0[y + (down)][x + (across)] & TUNNEL)
#define KIND(across, down) DAT_007b00a0[y + (down)][x + (across)]
#define LIGHT(i, at)                                                            \
    if (DAT_009dd1a0[KIND(0, 0)].field_90[i].field_0)                           \
        take_brighter(DAT_00a20408.field_4[at].field_0, DAT_009dd1a0[KIND(0, 0)].field_90[i].field_c)
    cell = 0;
    for (y = DAT_00751900; y <= (unsigned)DAT_00751904; y++)
        for (x = DAT_007518f8; x <= (unsigned)DAT_007518fc; x++) {
            DAT_00a203c8.field_4[cell] = DAT_00a30868;
            if (IS_TUNNEL(0, 0)) {
                // The lamps along its walls, at two corners each
                if (!IS_TUNNEL(0, -1)) {
                    LIGHT(0, cell);
                    if (x < (unsigned)DAT_007518fc)
                        LIGHT(1, cell + 1);
                }
                if (!IS_TUNNEL(-1, 0)) {
                    if (y < (unsigned)DAT_00751904)
                        LIGHT(0, cell + DAT_00a2041c);
                    LIGHT(1, cell);
                }
                if (y < (unsigned)DAT_00751904 && !IS_TUNNEL(0, 1)) {
                    if (x < (unsigned)DAT_007518fc)
                        LIGHT(0, cell + DAT_00a2041c + 1);
                    LIGHT(1, cell + DAT_00a2041c);
                }
                if (x < (unsigned)DAT_007518fc && !IS_TUNNEL(1, 0)) {
                    LIGHT(0, cell + 1);
                    if (y < (unsigned)DAT_00751904)
                        LIGHT(1, cell + DAT_00a2041c + 1);
                }
            }
            DAT_00a203c8.field_4[cell].add(DAT_00a20408.field_4[cell].field_0);
            Type_00617880 *own = &DAT_00a203c8.field_4[cell];
            if (own->field_0[0] > 1.0f)
                own->field_0[0] = 1.0f;
            if (own->field_0[1] > 1.0f)
                own->field_0[1] = 1.0f;
            if (own->field_0[2] > 1.0f)
                own->field_0[2] = 1.0f;
            own = &DAT_00a203c8.field_4[cell];
            if (own->field_0[0] < 0.0f)
                own->field_0[0] = 0.0f;
            if (own->field_0[1] < 0.0f)
                own->field_0[1] = 0.0f;
            if (own->field_0[2] < 0.0f)
                own->field_0[2] = 0.0f;
            float bright = DAT_00a20408.field_4[cell].field_c;
            own = &DAT_00a203c8.field_4[cell];
            own->field_0[0] *= bright;
            own->field_0[1] *= bright;
            own->field_0[2] *= bright;
            cell++;
        }
#undef LIGHT
    find_alike();

    int width = DAT_007518fc - DAT_007518f8 + 1;
    int lit = !(DAT_00a3d520 & 8);
    int arrows = FUN_00483c70() || DAT_00a3088c;
    int kinds = (DAT_00a3d520 & 0x20) || DAT_00a30890;
    if (!DAT_00a30884) {
        lit = 1;
        kinds = 0;
    }
    if (arrows && !DAT_00a2038c)
        set_texture(DAT_00a2038c, FUN_005ece90("Textures\\Arrows.tex"));
    if (kinds && !DAT_00a20388)
        set_texture(DAT_00a20388, FUN_005ece90("Textures\\Terrains.tex"));
    float far_edge = DAT_009dd0c0 * (63 / 64.0f), near_edge = DAT_009dd0c0 * (1 / 64.0f);
    float full = DAT_009dd0bc;

    for (y = DAT_00751900; y < (unsigned)DAT_00751904; y++) {
        for (x = DAT_007518f8; x < (unsigned)DAT_007518fc; x++) {
            if (!((DAT_00a20474[x + 1][y + 1] | DAT_00a20474[x][y + 1] | DAT_00a20474[x + 1][y]
                   | DAT_00a20474[x][y]) & 2))
                continue;
            int at = (y - DAT_00751900) * width - DAT_007518f8 + x;
            int below = at + width;
            Type_005f12e0 left_top, left_bottom, right_top, right_bottom;
            {
                float left = (float)x, top = (float)y, right = (float)(x + 1), bottom = (float)(y + 1);
                PUT_CORNER(left_top, at, left, top, double);
                PUT_CORNER(left_bottom, below, left, bottom, rounded);
                PUT_CORNER(right_top, at + 1, right, top, double);
                PUT_CORNER(right_bottom, below + 1, right, bottom, rounded);
            }
            int kind = KIND(0, 0);
            if (least(least(left_top.field_0[0], left_bottom.field_0[0]),
                      least(right_top.field_0[0], right_bottom.field_0[0])) < DAT_009dc7f8
                && most(most(left_top.field_0[0], left_bottom.field_0[0]),
                        most(right_top.field_0[0], right_bottom.field_0[0])) > DAT_009dc7f8
                && least(least(left_top.field_0[1], left_bottom.field_0[1]),
                         least(right_top.field_0[1], right_bottom.field_0[1])) < DAT_009dc7f4
                && most(most(left_top.field_0[1], left_bottom.field_0[1]),
                        most(right_top.field_0[1], right_bottom.field_0[1])) > DAT_009dc7f4)
                look(left_top, left_bottom, right_top, right_bottom, x, y, 1);
            int tunnel = IS_TUNNEL(0, 0) != 0;
            if (!tunnel && !(DAT_008dc8a0[y][x] & 0xf8000000) && !arrows
                && !(DAT_007518ec && KIND(0, 0) == ROCK))
                continue;
            int away = 0x1000 - (int)((double)(1 / 256.0f) / DAT_00751908 * DAT_00a20408.field_4[at].field_18);
            if (kinds)
                DAT_00a20388->FUN_005ed240(FUN_0056c310(x, y, 1), away - DAT_00a30880);
            else if (tunnel)
                DAT_00a20374->FUN_005ed240(kind, away - DAT_00a30880);
            else if (KIND(0, 0) == ROCK)
                DAT_00a20370->FUN_005ed240(0, away - DAT_00a30880);
            else
                DAT_00a2036c->FUN_005ed240(0, away - DAT_00a30880);
            if (!lit) {
                // Without light: a triangle in blue and one in green
                Type_00617880 color;
                set_color(&color, 0.0f, 0.0f, full);
                DAT_009dd15c(&left_bottom, AS_COLOR(color), near_edge, far_edge, &right_bottom,
                             AS_COLOR(color), far_edge, far_edge, &left_top, AS_COLOR(color), near_edge,
                             near_edge);
                set_color(&color, 0.0f, full, 0.0f);
                DAT_009dd15c(&left_top, AS_COLOR(color), near_edge, near_edge, &right_bottom,
                             AS_COLOR(color), far_edge, far_edge, &right_top, AS_COLOR(color), far_edge,
                             near_edge);
            } else {
#define LEFT_TOP &left_top, AS_COLOR(DAT_00a203c8.field_4[at]), near_edge, near_edge, CELL(at).field_14
#define LEFT_BOTTOM                                                             \
    &left_bottom, AS_COLOR(DAT_00a203c8.field_4[below]), near_edge, far_edge, CELL(below).field_14
#define RIGHT_TOP                                                               \
    &right_top, AS_COLOR(DAT_00a203c8.field_4[at + 1]), far_edge, near_edge, CELL(at + 1).field_14
#define RIGHT_BOTTOM                                                            \
    &right_bottom, AS_COLOR(DAT_00a203c8.field_4[below + 1]), far_edge, far_edge, \
        CELL(below + 1).field_14
                DAT_009dd160(LEFT_BOTTOM, RIGHT_BOTTOM, LEFT_TOP);
                DAT_009dd160(LEFT_TOP, RIGHT_BOTTOM, RIGHT_TOP);
#undef LEFT_TOP
#undef LEFT_BOTTOM
#undef RIGHT_TOP
#undef RIGHT_BOTTOM
            }
            draw_marks(arrows, x, y, &left_top, &left_bottom, &right_top, &right_bottom, 0, at, below, 1);
            if (!IS_TUNNEL(0, 0) || !DAT_007518e4)
                continue;

            kind = KIND(0, 0);
            const Type_0060d380 *own = &DAT_009dd1a0[kind];
            Type_0060d7a0 wall;
            int a_way, b_way, a_kind, b_kind, i;
            // Around a corner: outwards along the next cell's side, straight on
            // beside this one's, or inwards along its own
#define CORNER(way, around, outer, next, outwards, inwards)                     \
    if (IS_TUNNEL outer) {                                                      \
        way = outwards;                                                         \
        around = KIND outer;                                                    \
    } else if (IS_TUNNEL next) {                                                \
        way = 0;                                                                \
        around = KIND next;                                                     \
    } else {                                                                    \
        way = inwards;                                                          \
        around = kind;                                                          \
    }
#define HALF(profile, part)                                                     \
    (((double)(profile).field_0[i].part + own->field_0[i].part) * 0.5f)
#define SUM(profile) ((double)(profile).field_0[i].field_0[0] + own->field_0[i].field_0[0])
#define HEIGHT(profile) (HALF(profile, field_0[1]) + 8.0f)
#define ENDS                                                                    \
    {                                                                           \
        const Type_0060d380 &a = DAT_009dd1a0[a_kind], &b = DAT_009dd1a0[b_kind]; \
        wall.a_v[i] = (float)(both - ((double)a.field_0[i].field_0[2] + own->field_0[i].field_0[2]) \
                              * DAT_009dd0c0 * 0.5f);                           \
        wall.b_v[i] = (float)(both - ((double)b.field_0[i].field_0[2] + own->field_0[i].field_0[2]) \
                              * DAT_009dd0c0 * 0.5f);                           \
        take_wall(wall.a_color[i], a_light, a, *own, i);                        \
        take_wall(wall.b_color[i], b_light, b, *own, i);                        \
    }
#define WALL(a_corner, a_x, a_y, b_corner, b_x, b_y)                            \
    float high = DAT_009dd0c0 * (63 / 64.0f), low = DAT_009dd0c0 * (1 / 64.0f); \
    double both = low + high;                                                   \
    const Type_00617880 &a_light = DAT_00a203c8.field_4[cell_index(a_x, a_y)];  \
    const Type_00617880 &b_light = DAT_00a203c8.field_4[cell_index(b_x, b_y)];  \
    wall.a[0] = a_corner;                                                       \
    wall.b[0] = b_corner;                                                       \
    i = 0;                                                                      \
    ENDS;                                                                       \
    for (i = 1; i < 6; i++) {                                                   \
        const Type_0060d380 &a = DAT_009dd1a0[a_kind], &b = DAT_009dd1a0[b_kind];
            if (!IS_TUNNEL(1, 0)) {
                CORNER(a_way, a_kind, (1, -1), (0, -1), 1, -1);
                CORNER(b_way, b_kind, (1, 1), (0, 1), -1, 1);
                WALL(right_top, x + 1, y, right_bottom, x + 1, y + 1)
                    float at_y = rounded((float)a_way * SUM(a) * 0.5f + (float)(int)y);
                    double at_x = SUM(a) * 0.5f + (float)(int)(x + 1), height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    at_y = rounded((float)b_way * SUM(b) * 0.5f + (float)(int)(y + 1));
                    at_x = SUM(b) * 0.5f + (float)(int)(x + 1);
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_X, LAST_X);
                    ENDS;
                }
                draw_wall(wall, kind, low, high);
            }
            if (!IS_TUNNEL(-1, 0)) {
                CORNER(b_way, b_kind, (-1, -1), (0, -1), 1, -1);
                CORNER(a_way, a_kind, (-1, 1), (0, 1), -1, 1);
                WALL(left_bottom, x, y + 1, left_top, x, y)
                    float at_y = rounded((float)a_way * SUM(a) * 0.5f + (float)(int)(y + 1));
                    double at_x = (float)(int)x - SUM(a) * 0.5f, height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    at_y = rounded((float)b_way * SUM(b) * 0.5f + (float)(int)y);
                    at_x = (float)(int)x - SUM(b) * 0.5f;
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    ENDS;
                }
                draw_wall(wall, kind, low, high);
            }
            if (!IS_TUNNEL(0, 1)) {
                CORNER(b_way, b_kind, (-1, 1), (-1, 0), 1, -1);
                CORNER(a_way, a_kind, (1, 1), (1, 0), -1, 1);
                WALL(right_bottom, x + 1, y + 1, left_bottom, x, y + 1)
                    float at_y = rounded(SUM(a) * 0.5f + (float)(int)(y + 1));
                    double at_x = (float)a_way * SUM(a) * 0.5f + (float)(int)(x + 1), height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    at_y = rounded(SUM(b) * 0.5f + (float)(int)(y + 1));
                    at_x = (float)b_way * SUM(b) * 0.5f + (float)(int)x;
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_Z, LAST_Z);
                    ENDS;
                }
                draw_wall(wall, kind, low, high);
            }
            if (!IS_TUNNEL(0, -1)) {
                CORNER(a_way, a_kind, (-1, -1), (-1, 0), 1, -1);
                CORNER(b_way, b_kind, (1, -1), (1, 0), -1, 1);
                WALL(left_top, x, y, right_top, x + 1, y)
                    float at_y = rounded((float)(int)y - SUM(a) * 0.5f);
                    double at_x = (float)a_way * SUM(a) * 0.5f + (float)(int)x, height = HEIGHT(a);
                    PUT_POINT(wall.a[i], at_x, at_y, height, LAST_X, LAST_X);
                    at_y = rounded((float)(int)y - SUM(b) * 0.5f);
                    at_x = (float)b_way * SUM(b) * 0.5f + (float)(int)(x + 1);
                    height = HEIGHT(b);
                    PUT_POINT(wall.b[i], at_x, at_y, height, LAST_X, LAST_X);
                    ENDS;
                }
                draw_wall(wall, kind, low, high);
            }
#undef WALL
#undef ENDS
#undef HEIGHT
#undef SUM
#undef HALF
#undef CORNER
#undef KIND
#undef IS_TUNNEL
        }
    }
}

// --- the water -----------------------------------------------------------------

extern "C" int DAT_00759f2c;                // the tick
extern "C" Type_0073b070 DAT_00a203f8;      // the water's colour, lit
extern "C" DWORD DAT_0091c8b8[256][256];    // bit 15: a cell's triangles meet the other way

// Whether a cell has water
#define WET(x, y) (DAT_0099c8b8[y][x] < (DAT_008180a0[y][x] & 0x1fff))

// The water, or ice, drawn: the cells with a corner under it. Pictures of the
// texture's rows, four frames each: 0 all water, then the shores, by which of
// the corners are wet, turned as the shore goes.
extern "C" void FUN_00612f30()
{
    if (!DAT_00a308a4
        || DAT_00767abc->field_48.field_14 != 1 && DAT_00767abc->field_48.field_14 != 0
        || DAT_00751900 == -1)
        return;
    srand(DAT_00751904 * DAT_007518fc * DAT_007518f8 * DAT_00751900);
    int arrows = FUN_00483c70() || DAT_00a3088c;
    Type_00615a90 turned(DAT_009dd0c0 * (1 / 64.0f), DAT_009dd0c0 * (63 / 64.0f));
    DAT_009dd130(0);
    int tick = DAT_00759f2c;
    Type_0073b070 color;
    color.field_c = DAT_00a203ec;
    double blue = light_level_ground(color.field_0);
    color.field_0.field_0[0] *= DAT_00a203e0.field_0[0];
    color.field_0.field_0[1] *= DAT_00a203e0.field_0[1];
    color.field_0.field_0[2] = (float)(blue * DAT_00a203e0.field_0[2]);
    DAT_00a203f8.field_0.field_0[0] = color.field_0.field_0[0] * DAT_009dd0bc;
    DAT_00a203f8.field_0.field_0[1] = color.field_0.field_0[1] * DAT_009dd0bc;
    DAT_00a203f8.field_0.field_0[2] = color.field_0.field_0[2] * DAT_009dd0bc;
    DAT_00a203f8.field_c = DAT_00a203ec;

    array_set_size(&DAT_00a203b0, DAT_00a203f4);
    int cell = 0;
    unsigned x, y;
    for (y = DAT_00751900; y <= (unsigned)DAT_00751904; y++)
        for (x = DAT_007518f8; x <= (unsigned)DAT_007518fc; x++, cell++) {
            DAT_00a203b0.field_4[cell] = color;
            if (WET(x, y))
                DAT_00a203b0.field_4[cell].field_0.add(DAT_00a20408.field_4[cell].field_0);
            Type_00617880 *own = &DAT_00a203b0.field_4[cell].field_0;
            if (own->field_0[0] < 0.0f)
                own->field_0[0] = 0.0f;
            if (own->field_0[1] < 0.0f)
                own->field_0[1] = 0.0f;
            if (own->field_0[2] < 0.0f)
                own->field_0[2] = 0.0f;
            own = &DAT_00a203b0.field_4[cell].field_0;
            if (own->field_0[0] > 1.0f)
                own->field_0[0] = 1.0f;
            if (own->field_0[1] > 1.0f)
                own->field_0[1] = 1.0f;
            if (own->field_0[2] > 1.0f)
                own->field_0[2] = 1.0f;
            float bright = DAT_00a20408.field_4[cell].field_c;
            own = &DAT_00a203b0.field_4[cell].field_0;
            own->field_0[0] *= bright;
            own->field_0[1] *= bright;
            own->field_0[2] *= bright;
            DAT_00a203b0.field_4[cell].field_c = DAT_009dd0bc;
        }

    for (y = DAT_00751900; y < (unsigned)DAT_00751904; y++) {
        int first = 1;
        Type_005f12e0 left_top, left_bottom, right_top, right_bottom;
        for (x = DAT_007518f8; x < (unsigned)DAT_007518fc; x++) {
            if (!((DAT_00a20474[x + 1][y + 1] | DAT_00a20474[x][y + 1] | DAT_00a20474[x + 1][y]
                   | DAT_00a20474[x][y]) & 4)) {
                first = 1;
                continue;
            }
            int at = cell_index(x, y);
            int below = cell_index(x, y + 1);
#define HEIGHT(x, y) ((DAT_008180a0[y][x] & 0x1fff) * (1 / 256.0f))
            if (first) {
                project(left_top, (float)x, (float)y, HEIGHT(x, y));
                put_water(at, x, y, left_top);
                project(left_bottom, (float)x, (float)(y + 1), HEIGHT(x, y + 1));
                put_water(below, x, y + 1, left_bottom);
            } else {
                left_top = right_top;
                left_bottom = right_bottom;
            }
            project(right_top, (float)(x + 1), (float)y, HEIGHT(x + 1, y));
            put_water(at + 1, x + 1, y, right_top);
            project(right_bottom, (float)(x + 1), (float)(y + 1), HEIGHT(x + 1, y + 1));
            put_water(below + 1, x + 1, y + 1, right_bottom);
#undef HEIGHT
            first = 0;
            float right = most(most(left_top.field_0[0], left_bottom.field_0[0]),
                               most(right_top.field_0[0], right_bottom.field_0[0]));
            float left = least(least(left_top.field_0[0], left_bottom.field_0[0]),
                               least(right_top.field_0[0], right_bottom.field_0[0]));
            float bottom = most(most(left_top.field_0[1], left_bottom.field_0[1]),
                                most(right_top.field_0[1], right_bottom.field_0[1]));
            float top = least(least(left_top.field_0[1], left_bottom.field_0[1]),
                              least(right_top.field_0[1], right_bottom.field_0[1]));
            if (left < DAT_009dc7f8 && DAT_009dc7f8 < right && top < DAT_009dc7f4
                && DAT_009dc7f4 < bottom)
                look(left_top, left_bottom, right_top, right_bottom, x, y);

            int wet = WET(x, y);
            if (WET(x + 1, y))
                wet |= 2;
            if (WET(x, y + 1))
                wet |= 4;
            if (WET(x + 1, y + 1))
                wet |= 8;
            int across = DAT_0091c8b8[y][x] & 0x8000;
            int turn = 0, picture = 0;
            switch (wet) {
            case 1:
                turn = 1;
                picture = 12;
                break;
            case 2:
                turn = 2;
                picture = 12;
                break;
            case 3:
                turn = 0;
                picture = 4;
                break;
            case 4:
                turn = 0;
                picture = 12;
                break;
            case 5:
                turn = 3;
                picture = 4;
                break;
            case 6:
                if (across) {
                    turn = 1;
                    picture = 20;
                } else {
                    turn = 0;
                    picture = 16;
                }
                break;
            case 7:
                turn = 3;
                picture = 8;
                break;
            case 8:
                turn = 3;
                picture = 12;
                break;
            case 9:
                if (!across) {
                    turn = 0;
                    picture = 20;
                } else {
                    turn = 1;
                    picture = 16;
                }
                break;
            case 10:
                turn = 1;
                picture = 4;
                break;
            case 11:
                turn = 0;
                picture = 8;
                break;
            case 12:
                turn = 2;
                picture = 4;
                break;
            case 13:
                turn = 2;
                picture = 8;
                break;
            case 14:
                turn = 1;
                picture = 8;
                break;
            }
            if (picture)
                picture += tick / 4 % 4;
            else
                picture = (DAT_00a672fc[(int)((y + 1) * x + y) % 256] + tick / 4) % 4;
            DAT_00a20394->FUN_005ed240(picture, 0x1000 - DAT_00a30880);
#define WATER(at) AS_COLOR(DAT_00a203b0.field_4[at])
#define LEFT_TOP                                                                \
    &left_top, WATER(at), turned.left_top_u[turn], turned.left_top_v[turn], CELL(at).field_14
#define LEFT_BOTTOM                                                             \
    &left_bottom, WATER(below), turned.left_bottom_u[turn], turned.left_bottom_v[turn], \
        CELL(below).field_14
#define RIGHT_TOP                                                               \
    &right_top, WATER(at + 1), turned.right_top_u[turn], turned.right_top_v[turn], \
        CELL(at + 1).field_14
#define RIGHT_BOTTOM                                                            \
    &right_bottom, WATER(below + 1), turned.right_bottom_u[turn], turned.right_bottom_v[turn], \
        CELL(below + 1).field_14
            if (!across) {
                if (WET(x, y + 1) || WET(x + 1, y + 1) || WET(x, y))
                    DAT_009dd170(LEFT_BOTTOM, RIGHT_BOTTOM, LEFT_TOP);
                if (WET(x, y) || WET(x + 1, y + 1) || WET(x + 1, y))
                    DAT_009dd170(LEFT_TOP, RIGHT_BOTTOM, RIGHT_TOP);
            } else {
                if (WET(x, y + 1) || WET(x + 1, y + 1) || WET(x + 1, y))
                    DAT_009dd170(LEFT_BOTTOM, RIGHT_BOTTOM, RIGHT_TOP);
                if (WET(x, y + 1) || WET(x + 1, y) || WET(x, y))
                    DAT_009dd170(LEFT_BOTTOM, RIGHT_TOP, LEFT_TOP);
            }
#undef LEFT_TOP
#undef LEFT_BOTTOM
#undef RIGHT_TOP
#undef RIGHT_BOTTOM
#undef WATER
            // On whichever is above, the ground or the water
            draw_marks(arrows, x, y, &DAT_00a202c0.field_4[at].field_0,
                       &DAT_00a202c0.field_4[below].field_0, &DAT_00a202c0.field_4[at + 1].field_0,
                       &DAT_00a202c0.field_4[below + 1].field_0, across, at, below);
        }
    }
    DAT_009dd104();
}
