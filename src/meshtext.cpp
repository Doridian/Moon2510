// The readers of a mesh's text source, a block each, and their arrays
#include <windows.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "array.h"
#include "meshtext.h"
#include "stream.h"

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
