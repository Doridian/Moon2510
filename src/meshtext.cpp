// The readers of a mesh's text source, a block each, and their arrays
#include <windows.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "array.h"
#include "meshtext.h"
#include "stream.h"
#include "terrain.h"
#include "globals.h"
#include "widgets.h"
#include "resize.h"

extern "C" HINSTANCE DAT_00a6a104;     // the strings' module

#define ARRAY_DESTRUCTOR(type, destructor) \
    void type::destructor() \
    { \
        array_destruct(this); \
    }
#define ARRAY_DELETE(type, deleting) \
    type *type::deleting(unsigned flags) \
    { \
        array_destruct(this); \
        if (flags & 1) \
            FUN_0071e2bc(this); \
        return this; \
    }

ARRAY_DESTRUCTOR(Class_0073afe8, FUN_006084e0)
ARRAY_DESTRUCTOR(Class_0073b010, FUN_00608510)
ARRAY_DESTRUCTOR(Class_0073b000, FUN_00608540)
ARRAY_DELETE(Class_0073afe8, FUN_00608670)
ARRAY_DELETE(Class_0073b010, FUN_006086b0)
ARRAY_DELETE(Class_0073b000, FUN_006086f0)
ARRAY_DELETE(Class_0073b030, FUN_00608730)

extern "C" int __cdecl FUN_006012a0(const Type_0073b000 *a, const Type_0073b000 *b)
{
    return a->field_24 - b->field_24;
}

__forceinline int add(Class_0073afe8 *vertices, const Type_0073afe8 &element)
{
    int index = vertices->field_8;
    array_set_size(vertices, index + 1);
    vertices->field_4[index] = element;
    return index;
}

// The node's vertex made of these, unless it has it: its number. The
// original goes round v here, so that it's down from the top. A vertex is
// also given the first that has its position and the first with its normal.
extern "C" int __stdcall FUN_006012c0(Class_0073af84 *node, Class_0073afe8 *vertices,
                                      const Class_0073afb4 *positions,
                                      const Class_0073b010 *coordinates,
                                      const Class_0073afb4 *normals, int position, int coordinate,
                                      int normal)
{
    int i;
    for (i = 0; i < vertices->field_8; i++)
        if (vertices->field_4[i].field_0 == position
            && (vertices->field_4[i].field_4 == coordinate || coordinate == -1)
            && vertices->field_4[i].field_8 == normal)
            return i;
    int vertex = node->field_14++;
    node->FUN_00608100((node->field_14 + 3) >> 2, -1, 1);
    if (coordinate == -1) {
        node->field_4[vertex >> 2].field_60[vertex & 3] = 0.0f;
        node->field_4[vertex >> 2].field_70[vertex & 3] = 0.0f;
    } else {
        const Type_0073b010 *place = &coordinates->field_4[coordinate];
        float v = place->v(), u = place->u();
        node->field_4[vertex >> 2].field_60[vertex & 3] = u;
        node->field_4[vertex >> 2].field_70[vertex & 3] = 1.0f - v;
    }
    node->field_4[vertex >> 2].field_80[vertex & 3] = 0.0f;
    const Type_0073afb4 *along = &normals->field_4[normal];
    node->field_4[(unsigned)vertex >> 2].field_30[0][vertex & 3] = along->x();
    node->field_4[(unsigned)vertex >> 2].field_30[1][vertex & 3] = along->y();
    node->field_4[(unsigned)vertex >> 2].field_30[2][vertex & 3] = along->z();
    const Type_0073afb4 *at = &positions->field_4[position];
    node->field_4[(unsigned)vertex >> 2].field_0[0][vertex & 3] = at->x();
    node->field_4[(unsigned)vertex >> 2].field_0[1][vertex & 3] = at->y();
    node->field_4[(unsigned)vertex >> 2].field_0[2][vertex & 3] = at->z();
    node->field_4[vertex >> 2].field_98[vertex & 3] = 0xffff;
    for (i = 0; i < vertex; i++)
        if (vertices->field_4[i].field_0 == position) {
            node->field_4[vertex >> 2].field_98[vertex & 3] = i;
            break;
        }
    node->field_4[vertex >> 2].field_90[vertex & 3] = 0xffff;
    for (i = 0; i < vertex; i++)
        if (vertices->field_4[i].field_8 == normal) {
            node->field_4[vertex >> 2].field_90[vertex & 3] = i;
            break;
        }
    Type_0073afe8 made;
    made.set(position, coordinate, normal, vertices->field_8);
    int last = add(vertices, made);
    return last;
}

extern "C" int __stdcall FUN_006015f0(Class_0073d078 *stream, Class_0073afb4 *positions)
{
    int count = atoi(DAT_009dc4d8 + 11);
    FUN_005ef9a0(stream);
    if (_stricmp(DAT_009dc4d8, "{"))
        return 0;
    positions->set_size(count);
    for (int i = 0; i < count; i++) {
        FUN_005ef9a0(stream);
        if (_strnicmp(DAT_009dc4d8, "Vertex", 6))
            return 0;
        float x, y, z;
        sscanf(DAT_009dc4d8 + 7, "%f,%f,%f", &x, &y, &z);
        positions->field_4[i].set(x, -y, z);
    }
    FUN_005ef9a0(stream);
    return !_stricmp(DAT_009dc4d8, "}");
}

extern "C" int __stdcall FUN_00601830(Class_0073d078 *stream, Class_0073b010 *coordinates)
{
    int count = atoi(DAT_009dc4d8 + 13);
    FUN_005ef9a0(stream);
    if (_stricmp(DAT_009dc4d8, "{"))
        return 0;
    coordinates->set_size(count);
    for (int i = 0; i < count; i++) {
        FUN_005ef9a0(stream);
        if (_strnicmp(DAT_009dc4d8, "UVVertex", 8))
            return 0;
        float u, v;
        sscanf(DAT_009dc4d8 + 9, "%f,%f", &u, &v);
        coordinates->field_4[i].set(u, v);
    }
    FUN_005ef9a0(stream);
    return !_stricmp(DAT_009dc4d8, "}");
}

extern "C" int __stdcall FUN_00601a50(Class_0073d078 *stream, Class_0073afb4 *normals)
{
    int count = atoi(DAT_009dc4d8 + 11);
    FUN_005ef9a0(stream);
    if (_stricmp(DAT_009dc4d8, "{"))
        return 0;
    normals->set_size(count);
    for (int i = 0; i < count; i++) {
        FUN_005ef9a0(stream);
        if (_strnicmp(DAT_009dc4d8, "Normal", 6))
            return 0;
        float x, y, z;
        sscanf(DAT_009dc4d8 + 7, "%f,%f,%f", &x, &y, &z);
        normals->field_4[i].set(x, -y, z);
    }
    FUN_005ef9a0(stream);
    return !_stricmp(DAT_009dc4d8, "}");
}

// A face of a mesh without texture coordinates has 7 numbers, not 10
extern "C" int __stdcall FUN_00601c90(Class_0073d078 *stream, Class_0073b000 *faces)
{
    int count = atoi(DAT_009dc4d8 + 9);
    FUN_005ef9a0(stream);
    if (_stricmp(DAT_009dc4d8, "{"))
        return 0;
    faces->set_size(count);
    for (int i = 0; i < count; i++) {
        FUN_005ef9a0(stream);
        if (_strnicmp(DAT_009dc4d8, "Face", 4))
            return 0;
        Type_0073b000 *face = &faces->field_4[i];
        if (sscanf(DAT_009dc4d8 + 5, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", &face->field_0[0],
                   &face->field_0[1], &face->field_0[2], &face->field_c[0], &face->field_c[1],
                   &face->field_c[2], &face->field_18[0], &face->field_18[1], &face->field_18[2],
                   &face->field_24) == 7) {
            face = &faces->field_4[i];
            sscanf(DAT_009dc4d8 + 5, "%d,%d,%d,%d,%d,%d,%d", &face->field_0[0], &face->field_0[1],
                   &face->field_0[2], &face->field_18[0], &face->field_18[1], &face->field_18[2],
                   &face->field_24);
            faces->field_4[i].field_c[0] = faces->field_4[i].field_c[1]
                = faces->field_4[i].field_c[2] = -1;
        }
    }
    FUN_005ef9a0(stream);
    return !_stricmp(DAT_009dc4d8, "}");
}

// A Box: the cell's column and row, its height, and its four flags
int Class_0073af5c::FUN_00601f30(Class_0073d078 *stream)
{
    int count = atoi(DAT_009dc4d8 + 6);
    FUN_005ef9a0(stream);
    if (_stricmp(DAT_009dc4d8, "{"))
        return 0;
    for (int i = 0; i < count; i++) {
        FUN_005ef9a0(stream);
        if (_strnicmp(DAT_009dc4d8, "Box", 3))
            return 0;
        float x, y, height;
        int side1, side2, side4, side8;
        sscanf(DAT_009dc4d8 + 4, "%f,%f,%f,%d,%d,%d,%d", &x, &y, &height, &side1, &side2, &side4,
               &side8);
        int bit = (int)y * 4 - (int)x + 15;
        field_10 |= 1 << bit;
        field_17c[15 - bit] = (short)(height * 256.0f);
        field_19c[15 - bit] = (side1 ? 1 : 0) + (side2 ? 2 : 0) + (side4 ? 4 : 0) + (side8 ? 8 : 0);
    }
    FUN_005ef9a0(stream);
    return !_stricmp(DAT_009dc4d8, "}");
}

__forceinline void set_place(float (&place)[3], float x, float y, float z)
{
    place[0] = x;
    place[1] = y;
    place[2] = z;
}

// A Line: two letters for the slot's kind and its number among them, the
// slot's place, another point (the direction from one to the other is the
// slot's, 256 a turn), and sometimes an angle in radians, half a turn if it
// isn't there
int Class_0073af5c::FUN_00602090(Class_0073d078 *stream, Class_0073af84 *node)
{
    int count = atoi(DAT_009dc4d8 + 6);
    FUN_005ef9a0(stream);
    if (_stricmp(DAT_009dc4d8, "{"))
        return 0;
    for (int i = 0; i < count; i++) {
        FUN_005ef9a0(stream);
        if (_strnicmp(DAT_009dc4d8, "Slot", 4))
            return 0;
        char kind[2] = { 0, 0 };
        int number;
        float x, y, z, to_x, to_y, to_z, last;
        int value;
        if (sscanf(DAT_009dc4d8 + 5, "%c%c,%d,%f,%f,%f,%f,%f,%f,%f", &kind[0], &kind[1], &number, &x,
                   &y, &z, &to_x, &to_y, &to_z, &last) == 10) {
            value = (int)(last * 40.7436637878418f);
        } else {
            sscanf(DAT_009dc4d8 + 5, "%c%c,%d,%f,%f,%f,%f,%f,%f", &kind[0], &kind[1], &number, &x, &y,
                   &z, &to_x, &to_y, &to_z);
            value = 128;
        }
        BYTE direction = (BYTE)(int)((float)atan2(to_y - y, to_x - x) * -40.74369812011719f);
        int found = 0;
        for (unsigned j = 0; j < 17; j++) {
            if (kind[0] != DAT_00751538[j].field_0[0] || kind[1] != DAT_00751538[j].field_0[1])
                continue;
            if (number > DAT_00751538[j].field_4 || number <= 0) {
                if (number != 0 || DAT_00751538[j].field_4 != 1)
                    continue;
                number = 1;
            }
            slot(DAT_00751538[j].field_8 + number).field_0[0] = (short)(x * 256.0f);
            slot(DAT_00751538[j].field_8 + number).field_0[1] = (short)(y * -256.0f);
            slot(DAT_00751538[j].field_8 + number).field_0[2] = (short)(z * 256.0f);
            slot(DAT_00751538[j].field_8 + number).field_6 = direction;
            slot(DAT_00751538[j].field_8 + number).field_7 = value;
            if (DAT_00751538[j].field_10)
                node->field_28 |= 0x1000 << (number - 1);
            found = 1;
            if (DAT_00751538[j].field_c)
                set_place(field_1c[number - 1], x, -y, z);
        }
        if (!found)
            return 0;
        if (!_stricmp(DAT_009dc4d8, "}"))
            break;
    }
    FUN_005ef9a0(stream);
    return !_stricmp(DAT_009dc4d8, "}");
}

// The nodes are one after the other, each saying how many levels end before
// it and whether it starts one: the heights of the levels it's in are kept
double Class_0073af5c::FUN_006041c0()
{
    float top = 0.0f;
    Class_0073b030 heights;
    set_vftable(&heights, &Class_0073b030::vftable);
    array_construct(&heights);
    heights.FUN_006c5cd0(1, -1, 1);
    heights.field_4[0] = 0.0f;
    int level = 0;                      // nothing uses it
    const Class_0073af84 *above = 0;
    for (const Class_0073af84 *node = &field_5d8; node; above = node, node = node->field_24) {
        if (node->field_28 & 0xff) {
            level -= node->field_28 & 0xff;
            for (int ends = node->field_28 & 0xff; ends; ends--)
                array_set_size(&heights, heights.field_8 - 1);
        }
        if (node->field_28 & 0x800) {
            level++;
            if (above) {
                float height = heights.field_4[heights.field_8 - 1] + above->field_84[2];
                int last = heights.field_8;
                heights.FUN_006c5cd0(last + 1, -1, 1);
                heights.field_4[last] = height;
            }
        }
        for (int i = 0; i < (int)node->field_14; i++) {
            float height = node->field_4[i >> 2].field_0[2][i & 3]
                           + heights.field_4[heights.field_8 - 1];
            if (height >= top)
                top = height;
        }
    }
    array_destruct(&heights);
    return top;
}

// How far, nearly: the longest side, half the next and a quarter of the last
__forceinline float rough_distance(float x1, float y1, float z1, float x2, float y2, float z2)
{
    float x = x2 - x1;
    if (x < 0.0f)
        x = -x;
    float y = y2 - y1;
    if (y < 0.0f)
        y = -y;
    float z = z2 - z1;
    if (z < 0.0f)
        z = -z;
    if (z > x) {
        if (z > y) {
            if (y > x)
                return y * 0.5f + x * 0.25f + z;
            return y * 0.25f + x * 0.5f + z;
        }
        return z * 0.5f + x * 0.25f + y;
    }
    if (x > y) {
        if (y > z)
            return z * 0.25f + y * 0.5f + x;
        return z * 0.5f + y * 0.25f + x;
    }
    return z * 0.25f + x * 0.5f + y;
}

__forceinline float rough_distance(float x1, float y1, float x2, float y2)
{
    float x = x2 - x1;
    if (x < 0.0f)
        x = -x;
    float y = y2 - y1;
    if (y < 0.0f)
        y = -y;
    if (y < x)
        return y * 0.5f + x;
    return x * 0.5f + y;
}

// The lights: a Light is a spot, its point, the point it shines at, its cone
// in radians, two values and its colour; an Omni its point, how bright it is
// and its colour. Each one's point is a slot's too (13 to 16, 17 to 20).
int Class_0073af5c::FUN_00602340(Class_0073d078 *stream)
{
    int count = atoi(DAT_009dc4d8 + 7);
    FUN_005ef9a0(stream);
    if (_stricmp(DAT_009dc4d8, "{"))
        return 0;
    for (int i = 0; i < count; i++) {
        FUN_005ef9a0(stream);
        if (!_strnicmp(DAT_009dc4d8, "Light", 5)) {
            int number;
            float x, y, z, to_x, to_y, to_z, cone, width, last, red, green, blue;
            if (sscanf(DAT_009dc4d8 + 6, "%d,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f", &number, &x, &y, &z,
                       &to_x, &to_y, &to_z, &cone, &width, &last, &red, &green, &blue) == 13) {
                slot(12 + number).field_0[0] = (short)(x * 256.0f);
                slot(12 + number).field_0[1] = (short)(y * -256.0f);
                slot(12 + number).field_0[2] = (short)(z * 256.0f);
                set_place(field_4c[number - 1].field_0, x, -y, z);
                field_4c[number - 1].field_1c = (int)((float)atan2(to_y - y, to_x - x) * 40.74369812011719f) & 0xff;
                field_4c[number - 1].field_18 = rough_distance(x, y, z, to_x, to_y, to_z);
                field_4c[number - 1].field_20 = (float)(sin(cone * 0.5f) / cos(cone * 0.5f));
                field_4c[number - 1].field_24 = width * field_4c[number - 1].field_18 * 0.5f;
                set_place(field_4c[number - 1].field_c.field_0, red, green, blue);
                field_4c[number - 1].field_28 = (to_z - z) / rough_distance(x, y, to_x, to_y);
                field_4c[number - 1].field_2c = last;
            }
        } else if (!_strnicmp(DAT_009dc4d8, "Omni", 4)) {
            int number;
            float x, y, z, bright, red, green, blue;
            if (sscanf(DAT_009dc4d8 + 5, "%d,%f,%f,%f,%f,%f,%f,%f", &number, &x, &y, &z, &bright, &red,
                       &green, &blue) == 8) {
                slot(16 + number).field_0[0] = (short)(x * 256.0f);
                slot(16 + number).field_0[1] = (short)(y * -256.0f);
                slot(16 + number).field_0[2] = (short)(z * 256.0f);
                set_place(field_10c[number - 1].field_0, x, -y, z);
                set_place(field_10c[number - 1].field_c.field_0, red, green, blue);
                field_10c[number - 1].field_18 = bright;
            }
        } else {
            return 0;
        }
        if (!_stricmp(DAT_009dc4d8, "}"))
            break;
    }
    FUN_005ef9a0(stream);
    return !_stricmp(DAT_009dc4d8, "}");
}

// A byte for each frame of an animation, zeroed; nothing reads them
struct FrameMarks {
    FrameMarks(int count) : field_0(0)
    {
        if (count) {
            field_0 = (BYTE *)FUN_006f32e0(count);
            memset(field_0, 0, count);
        }
    }
    ~FrameMarks()
    {
        if (field_0)
            FUN_0071e2bc(field_0);
    }

    BYTE *field_0;
};

// A rotation as the text has it, with y the other way round: turned over
// before and after
__forceinline void turn_over(Type_00608380 *result, const Type_00608380 *rotation)
{
    result->identity();
    result->field_0[1][0] = 0.0f;
    result->field_0[1][1] = -1.0f;
    result->field_0[1][2] = 0.0f;
    result->FUN_005ee050(rotation);
    result->field_0[1][0] = -result->field_0[1][0];
    result->field_0[1][1] = -result->field_0[1][1];
    result->field_0[1][2] = -result->field_0[1][2];
}

__forceinline bool off_zero(float value)
{
    return (value < 0.0f ? -value : value) > 1e-6;
}

int Class_0073af5c::FUN_006027a0(Class_0073d078 *stream, Class_0073af84 *node)
{
    int animation, count;
    sscanf(DAT_009dc4d8 + 10, "%d,%d", &animation, &count);
    node->field_80 = animation;
    DWORD mask, frames;
    switch (animation) {
    case 0:
        mask = 0xff000000;
        frames = count << 24;
        break;
    case 1:
        mask = 0xff0000;
        frames = count << 16;
        break;
    case 2:
        mask = 0xff00;
        frames = count << 8;
        break;
    case 3:
        mask = 0xff;
        frames = count;
        break;
    default:
        return 0;
    }
    field_14 = ~mask & field_14 | frames;
    FrameMarks marks(count);
    memset(marks.field_0, 0, count);
    int turned = 0, moved = 0, scaled = 0;  // the last frame of each
    Type_00608380 rotation;
    rotation.identity();
    Type_0073afb4 place, scale;
    place.set(0.0f, 0.0f, 0.0f);
    scale.set(1.0f, 1.0f, 1.0f);
    FUN_005ef9a0(stream);
    if (_stricmp(DAT_009dc4d8, "{"))
        return 0;
    for (;;) {
        FUN_005ef9a0(stream);
        if (!_strnicmp(DAT_009dc4d8, "TcbRotation", 11)) {
            // An axis and an angle to turn about it since the last one
            int frame;
            float x, y, z, angle;
            sscanf(DAT_009dc4d8 + 12, "%d,%f,%f,%f,%f", &frame, &x, &y, &z, &angle);
            node->field_6c.set_size(count);
            if (frame == 0) {
                Type_00608380 same, result;
                same.identity();
                rotation.FUN_005ee050(&same);
                turn_over(&result, &rotation);
                node->field_6c.field_4[frame] = result;
            } else {
                int steps = frame - turned;
                for (int i = 1; i <= steps; i++) {
                    float each = 1.0f / (float)steps;
                    float step = each * angle;
                    float yaw = 0.0f;
                    if (off_zero(y) || off_zero(x))
                        yaw = (float)atan2(y, x);
                    float pitch = (float)atan2(-z, sqrt(x * x + y * y));
                    Type_00608380 turn, result;
                    turn.identity();
                    turn.FUN_005edfc0(yaw);
                    turn.FUN_005edf20(pitch);
                    turn.FUN_005ede80(-step);
                    turn.FUN_005edf20(-pitch);
                    turn.FUN_005edfc0(-yaw);
                    turn.FUN_005ee050(&rotation);
                    rotation = turn;
                    turn_over(&result, &rotation);
                    node->field_6c.field_4[turned + i] = result;
                }
            }
            turned = frame;
        } else if (!_strnicmp(DAT_009dc4d8, "Translation", 10)) {
            int frame;
            float x, y, z;
            sscanf(DAT_009dc4d8 + 11, "%d,%f,%f,%f", &frame, &x, &y, &z);
            if (frame == 0) {
                Type_0073afb4 first;
                first.set(x, -y, z);
                node->field_58.add(first);
                moved = 0;
                place = first;
            } else {
                int steps = frame - moved;
                for (moved = 1; moved <= steps; moved++) {
                    Type_0073afb4 between;
                    between.set((x - place.field_0[0]) * moved / steps + place.field_0[0],
                                (-y - place.field_0[1]) * moved / steps + place.field_0[1],
                                (z - place.field_0[2]) * moved / steps + place.field_0[2]);
                    node->field_58.add(between);
                }
                place.set(x, -y, z);
                moved = frame;
            }
        } else if (!_strnicmp(DAT_009dc4d8, "TcbScale", 8)) {
            int frame;
            float x, y, z;
            sscanf(DAT_009dc4d8 + 9, "%d,%f,%f,%f", &frame, &x, &y, &z);
            if (frame == 0) {
                Type_0073afb4 first;
                first.set(x, y, z);
                node->field_44.add(first);
                scaled = 0;
                scale = first;
            } else {
                int steps = frame - scaled;
                float by_x = 1.0f / scale.field_0[0], by_y = 1.0f / scale.field_0[1],
                      by_z = 1.0f / scale.field_0[2];
                for (scaled = 1; scaled <= steps; scaled++) {
                    float part = (float)scaled / steps;
                    Type_0073afb4 between;
                    between.set((float)pow(by_x * x, part) * scale.field_0[0],
                                (float)pow(by_y * y, part) * scale.field_0[1],
                                (float)pow(by_z * z, part) * scale.field_0[2]);
                    node->field_44.add(between);
                }
                scale.set(x, y, z);
                scaled = frame;
            }
        } else if (!_stricmp(DAT_009dc4d8, "}")) {
            break;
        } else {
            return 0;
        }
    }
    return !_stricmp(DAT_009dc4d8, "}");
}

// One of the readers' arrays, a function's own: empty, and its destructor
// called at the end
__forceinline void destroy(Class_0073afb4 *array) { array->FUN_00608350(); }
__forceinline void destroy(Class_0073b010 *array) { array->FUN_00608510(); }
__forceinline void destroy(Class_0073b000 *array) { array->FUN_00608540(); }
__forceinline void destroy(Class_0073afe8 *array) { array->FUN_006084e0(); }

template <class A>
struct Local {
    __forceinline Local()
    {
        set_vftable(&field_0, &A::vftable);
        array_construct(&field_0);
    }
    ~Local() { destroy(&field_0); }

    A field_0;
};

// The node after which none comes
__forceinline Class_0073af84 *last_node(Class_0073af84 *node)
{
    while (node->field_24)
        node = node->field_24;
    return node;
}

__forceinline Type_0073afb4 vertex_place(const Class_0073af84 *node, int vertex)
{
    Type_0073afb4 place;
    place.set(node->field_4[vertex >> 2].field_0[0][vertex & 3],
              node->field_4[vertex >> 2].field_0[1][vertex & 3],
              node->field_4[vertex >> 2].field_0[2][vertex & 3]);
    return place;
}

int Class_0073af5c::FUN_00603300(Class_0073d078 *stream, Class_0073af84 *node,
                                 Class_0073ae40 *textures, DWORD *closed)
{
    Local<Class_0073afb4> positions;
    Local<Class_0073b010> coordinates;
    Local<Class_0073afb4> normals;
    Local<Class_0073b000> faces;
    if (!_strnicmp(DAT_009dc4d8, "Object", 6)) {
        if (node == &field_5d8)
            field_8.assign(DAT_009dc4d8 + 7);
        FUN_005ef9a0(stream);
        if (_stricmp(DAT_009dc4d8, "{"))
            return 0;
        for (;;) {
            FUN_005ef9a0(stream);
            if (!_strnicmp(DAT_009dc4d8, "Position", 8)) {
                float x, y, z;
                sscanf(DAT_009dc4d8 + 9, "%f,%f,%f", &x, &y, &z);
                node->field_84[0] = x;
                node->field_84[1] = -y;
                node->field_84[2] = z;
            } else if (!_strnicmp(DAT_009dc4d8, "Barrel", 6)) {
                int barrel = (int)(atof(DAT_009dc4d8 + 7) * (128 / 3.14159));
                if (barrel) {
                    node->field_90 = barrel;
                    node->field_28 |= 0x200;
                }
            } else if (!_strnicmp(DAT_009dc4d8, "ViewerFaced", 11)) {
                if (atoi(DAT_009dc4d8 + 12))
                    node->field_28 |= 0x100;
            } else if (!_strnicmp(DAT_009dc4d8, "Rotor", 5)) {
                if (atoi(DAT_009dc4d8 + 6))
                    node->field_28 |= 0x400;
            } else if (!_strnicmp(DAT_009dc4d8, "VertexList", 10)) {
                if (!FUN_006015f0(stream, &positions.field_0))
                    return 0;
            } else if (!_strnicmp(DAT_009dc4d8, "Lights", 6)) {
                if (!FUN_00602340(stream))
                    return 0;
            } else if (!_strnicmp(DAT_009dc4d8, "UVVertexList", 12)) {
                if (!FUN_00601830(stream, &coordinates.field_0))
                    return 0;
            } else if (!_strnicmp(DAT_009dc4d8, "NormalList", 10)) {
                if (!FUN_00601a50(stream, &normals.field_0))
                    return 0;
            } else if (!_strnicmp(DAT_009dc4d8, "FaceList", 8)) {
                if (!FUN_00601c90(stream, &faces.field_0))
                    return 0;
            } else if (!_strnicmp(DAT_009dc4d8, "Boxes", 5)) {
                if (!FUN_00601f30(stream))
                    return 0;
            } else if (!_strnicmp(DAT_009dc4d8, "Slots", 5)) {
                if (!FUN_00602090(stream, node))
                    return 0;
            } else if (!_strnicmp(DAT_009dc4d8, "Object", 6)) {
                Class_0073af84 *inner = (Class_0073af84 *)FUN_006f32e0(sizeof(Class_0073af84));
                if (inner)
                    inner->FUN_00603f90();
                last_node(node)->field_24 = inner;
                inner->field_28 |= 0x800;
                inner->field_28 |= *closed;
                *closed = 0;
                if (!FUN_00603300(stream, inner, textures, closed))
                    return 0;
            } else if (!_stricmp(DAT_009dc4d8, "}")) {
                break;
            } else if (!_strnicmp(DAT_009dc4d8, "Animation", 9)) {
                if (!FUN_006027a0(stream, node))
                    return 0;
            } else {
                return 0;
            }
        }
        if (_stricmp(DAT_009dc4d8, "}"))
            return 0;
    }
    qsort(faces.field_0.field_4, faces.field_0.field_8, sizeof(Type_0073b000),
          (int(__cdecl *)(const void *, const void *))FUN_006012a0);
    Local<Class_0073afe8> vertices;
    Class_0073af84 *made = 0;
    for (int texture = 0; texture < textures->field_8; texture++) {
        vertices.field_0.FUN_004741c0(0, -1, 1);
        int count = 0;
        int i;
        for (i = 0; i < faces.field_0.field_8; i++)
            if (faces.field_0.field_4[i].field_24 == texture)
                count++;
        if (count == 0)
            continue;
        if (!made) {
            made = node;
        } else {
            Class_0073af84 *next = (Class_0073af84 *)FUN_006f32e0(sizeof(Class_0073af84));
            if (next)
                next->FUN_00603f90();
            last_node(made)->field_24 = next;
            next->field_28 |= *closed;
            *closed = 0;
            made = next;
        }
        made->field_30.FUN_0046ae60(count, -1, 1);
        Class_0073ae70 *old = made->field_2c;
        made->field_2c = textures->field_4[texture];
        if (made->field_2c)
            made->field_2c->field_4++;
        if (old)
            old->FUN_005ed2c0();
        int face = 0;
        for (i = 0; i < faces.field_0.field_8; i++) {
            if (faces.field_0.field_4[i].field_24 != texture)
                continue;
            for (int corner = 0; corner < 3; corner++)
                made->field_30.field_4[face].field_0[corner]
                    = FUN_006012c0(made, &vertices.field_0, &positions.field_0, &coordinates.field_0,
                                   &normals.field_0, faces.field_0.field_4[i].field_0[corner],
                                   faces.field_0.field_4[i].field_c[corner],
                                   faces.field_0.field_4[i].field_18[corner]);
            made->field_30.field_4[face].field_6 = 1;
            // 2: it faces up, within 60 degrees
            Type_00603300 *made_face = &made->field_30.field_4[face];
            Type_0073afb4 a = vertex_place(made, made_face->field_0[0]);
            Type_0073afb4 b = vertex_place(made, made_face->field_0[1]);
            Type_0073afb4 c = vertex_place(made, made_face->field_0[2]);
            float x1 = rounded(b.x() - a.x()), x2 = rounded(c.x() - b.x()), y2 = rounded(c.y() - b.y());
            double y1 = b.y() - a.y(), z1 = b.z() - a.z(), z2 = c.z() - b.z();
            float x = rounded(z1 * y2 - y1 * z2);
            double y = z2 * x1 - z1 * x2, exact = y1 * x2 - y2 * x1;
            float z = rounded(exact);
            float scale = rounded(1.0 / sqrt(added(exact * z, y * y, x * x)));
            if (z * scale > 0.5f)
                made_face->field_6 |= 2;
            face++;
        }
        field_18 = 0;
    }
    ++*closed;
    return 1;
}

// --- the whole source -----------------------------------------------------------------------

static __forceinline void destruct_elements(Type_005ca120 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_005ca120(0);
}

// A function's own textures, let go of at its end
struct LocalTextures : public Class_0073ae40 {
    __forceinline LocalTextures()
    {
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
        set_vftable(this, &Class_0073ae40::vftable);
    }
    __forceinline ~LocalTextures()
    {
        set_vftable(this, &Class_0073ae40::vftable);
        if (field_4) {
            destruct_elements((Type_005ca120 *)field_4, field_8);
            FUN_0071e2bc(field_4);
        }
    }
};

int Class_0073af5c::FUN_00600c60(Class_0073d078 *stream)
{
    LocalTextures textures;
    if (!_stricmp(DAT_009dc4d8, "Globals") || !_stricmp(DAT_009dc4d8, "Static")) {
        if (!FUN_005ef9a0(stream))
            return 0;
        if (_stricmp(DAT_009dc4d8, "{"))
            return 0;
        do
            FUN_005ef9a0(stream);
        while (_stricmp(DAT_009dc4d8, "}"));
        FUN_005ef9a0(stream);
    }
    if (_strnicmp(DAT_009dc4d8, "Materials", 9))
        return 0;
    if (!FUN_00600f10(stream, &textures))
        return 0;
    FUN_005ef9a0(stream);
    field_5d4 = 0;
    if (!FUN_00603300(stream, &field_5d8, &textures, &field_5d4))
        return 0;
    for (Class_0073af84 *node = &field_5d8; node; node = node->field_24)
        for (int i = 0; (unsigned)i < node->field_14; i++) {
            int lane = i & 3, block = i >> 2;
            float w = node->field_4[block].field_80[lane];
            float v = node->field_4[block].field_70[lane];
            float u = node->field_4[block].field_60[lane];
            v *= DAT_009dd0c0;
            u *= DAT_009dd0c0;
            node->field_4[block].field_60[lane] = u;
            node->field_4[block].field_70[lane] = v;
            node->field_4[block].field_80[lane] = w;
        }
    return 1;
}

int Class_0073af5c::FUN_00600f10(Class_0073d078 *stream, Class_0073ae40 *textures)
{
    if (_strnicmp(DAT_009dc4d8, "Materials", 9))
        return 1;
    int count = atol(DAT_009dc4d8 + 10);
    resize(textures, (Type_005ca120 *&)textures->field_4, count, -1, 1);
    FUN_005ef9a0(stream);
    if (_stricmp(DAT_009dc4d8, "{"))
        return 0;
    for (int i = 0; i < count; i++) {
        FUN_005ef9a0(stream);
        if (_strnicmp(DAT_009dc4d8, "Texture", 7))
            return 0;
        char text[256];
        unsigned length = LoadStringA(DAT_00a6a104, 0x1000, text, 255);
        Type_006fe590 directory;
        directory.make(text, length);
        char name[MAX_PATH];
        sprintf(name, "%s\\%s", directory.chars(), DAT_009dc4d8 + 8);
        directory.destroy();
        Class_0073ae70 *texture = FUN_005ece90(name);
        Class_0073ae70 *&slot = textures->field_4[i];
        Class_0073ae70 *old = slot;
        slot = texture;
        if (texture)
            texture->field_4++;
        if (old)
            old->FUN_005ed2c0();
        if (texture)
            texture->FUN_005ed2c0();
    }
    FUN_005ef9a0(stream);
    return !_stricmp(DAT_009dc4d8, "}");
}
