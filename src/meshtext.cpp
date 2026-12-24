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
#include "port.h"

extern "C" HINSTANCE g_instance;       // the strings' module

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
            deallocate(this);   \
        return this; \
    }

ARRAY_DESTRUCTOR(Class_0073afe8, destruct)
ARRAY_DESTRUCTOR(Class_0073b010, destruct)
ARRAY_DESTRUCTOR(Class_0073b000, destruct)
ARRAY_DELETE(Class_0073afe8, deleting_destructor)
ARRAY_DELETE(Class_0073b010, deleting_destructor)
ARRAY_DELETE(Class_0073b000, deleting_destructor)
ARRAY_DELETE(Class_0073b030, deleting_destructor)

extern "C" int __cdecl FUN_006012a0(const Type_0073b000 *a, const Type_0073b000 *b)
{
    return a->field_24 - b->field_24;
}

__forceinline int add(Class_0073afe8 *vertices, const Type_0073afe8 &element)
{
    int index = vertices->count;
    array_set_size(vertices, index + 1);
    vertices->elements[index] = element;
    return index;
}

// The node's vertex made of these, unless it has it: its number. The
// original goes round v here, so that it's down from the top. A vertex is
// also given the first that has its position and the first with its normal.
extern "C" int __stdcall FUN_006012c0(MeshNode *node, Class_0073afe8 *vertices,
                                      const Class_0073afb4 *positions,
                                      const Class_0073b010 *coordinates,
                                      const Class_0073afb4 *normals, int position, int coordinate,
                                      int normal)
{
    int i;
    for (i = 0; i < vertices->count; i++)
        if (vertices->elements[i].field_0 == position
            && (vertices->elements[i].field_4 == coordinate || coordinate == -1)
            && vertices->elements[i].field_8 == normal)
            return i;
    int vertex = node->field_14++;
    node->FUN_00608100((node->field_14 + 3) >> 2, -1, 1);
    if (coordinate == -1) {
        node->elements[vertex >> 2].u[vertex & 3] = 0.0f;
        node->elements[vertex >> 2].field_70[vertex & 3] = 0.0f;
    } else {
        const Type_0073b010 *place = &coordinates->elements[coordinate];
        float v = place->v(), u = place->u();
        node->elements[vertex >> 2].u[vertex & 3] = u;
        node->elements[vertex >> 2].field_70[vertex & 3] = 1.0f - v;
    }
    node->elements[vertex >> 2].field_80[vertex & 3] = 0.0f;
    const Type_0073afb4 *along = &normals->elements[normal];
    node->elements[(unsigned)vertex >> 2].normals[0][vertex & 3] = along->x();
    node->elements[(unsigned)vertex >> 2].normals[1][vertex & 3] = along->y();
    node->elements[(unsigned)vertex >> 2].normals[2][vertex & 3] = along->z();
    const Type_0073afb4 *at = &positions->elements[position];
    node->elements[(unsigned)vertex >> 2].positions[0][vertex & 3] = at->x();
    node->elements[(unsigned)vertex >> 2].positions[1][vertex & 3] = at->y();
    node->elements[(unsigned)vertex >> 2].positions[2][vertex & 3] = at->z();
    node->elements[vertex >> 2].field_98[vertex & 3] = 0xffff;
    for (i = 0; i < vertex; i++)
        if (vertices->elements[i].field_0 == position) {
            node->elements[vertex >> 2].field_98[vertex & 3] = i;
            break;
        }
    node->elements[vertex >> 2].field_90[vertex & 3] = 0xffff;
    for (i = 0; i < vertex; i++)
        if (vertices->elements[i].field_8 == normal) {
            node->elements[vertex >> 2].field_90[vertex & 3] = i;
            break;
        }
    Type_0073afe8 made;
    made.set(position, coordinate, normal, vertices->count);
    int last = add(vertices, made);
    return last;
}

extern "C" int __stdcall FUN_006015f0(Stream *stream, Class_0073afb4 *positions)
{
    int count = atoi(g_mesh_line + 11);
    read_mesh_line(stream);
    if (_stricmp(g_mesh_line, "{"))
        return 0;
    positions->set_size(count);
    for (int i = 0; i < count; i++) {
        read_mesh_line(stream);
        if (_strnicmp(g_mesh_line, "Vertex", 6))
            return 0;
        float x, y, z;
        sscanf(g_mesh_line + 7, "%f,%f,%f", &x, &y, &z);
        positions->elements[i].set(x, -y, z);
    }
    read_mesh_line(stream);
    return !_stricmp(g_mesh_line, "}");
}

extern "C" int __stdcall FUN_00601830(Stream *stream, Class_0073b010 *coordinates)
{
    int count = atoi(g_mesh_line + 13);
    read_mesh_line(stream);
    if (_stricmp(g_mesh_line, "{"))
        return 0;
    coordinates->set_size(count);
    for (int i = 0; i < count; i++) {
        read_mesh_line(stream);
        if (_strnicmp(g_mesh_line, "UVVertex", 8))
            return 0;
        float u, v;
        sscanf(g_mesh_line + 9, "%f,%f", &u, &v);
        coordinates->elements[i].set(u, v);
    }
    read_mesh_line(stream);
    return !_stricmp(g_mesh_line, "}");
}

extern "C" int __stdcall FUN_00601a50(Stream *stream, Class_0073afb4 *normals)
{
    int count = atoi(g_mesh_line + 11);
    read_mesh_line(stream);
    if (_stricmp(g_mesh_line, "{"))
        return 0;
    normals->set_size(count);
    for (int i = 0; i < count; i++) {
        read_mesh_line(stream);
        if (_strnicmp(g_mesh_line, "Normal", 6))
            return 0;
        float x, y, z;
        sscanf(g_mesh_line + 7, "%f,%f,%f", &x, &y, &z);
        normals->elements[i].set(x, -y, z);
    }
    read_mesh_line(stream);
    return !_stricmp(g_mesh_line, "}");
}

// A face of a mesh without texture coordinates has 7 numbers, not 10
extern "C" int __stdcall FUN_00601c90(Stream *stream, Class_0073b000 *faces)
{
    int count = atoi(g_mesh_line + 9);
    read_mesh_line(stream);
    if (_stricmp(g_mesh_line, "{"))
        return 0;
    faces->set_size(count);
    for (int i = 0; i < count; i++) {
        read_mesh_line(stream);
        if (_strnicmp(g_mesh_line, "Face", 4))
            return 0;
        Type_0073b000 *face = &faces->elements[i];
        if (sscanf(g_mesh_line + 5, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", &face->field_0[0],
                   &face->field_0[1], &face->field_0[2], &face->field_c[0], &face->field_c[1],
                   &face->field_c[2], &face->field_18[0], &face->field_18[1], &face->field_18[2],
                   &face->field_24) == 7) {
            face = &faces->elements[i];
            sscanf(g_mesh_line + 5, "%d,%d,%d,%d,%d,%d,%d", &face->field_0[0], &face->field_0[1],
                   &face->field_0[2], &face->field_18[0], &face->field_18[1], &face->field_18[2],
                   &face->field_24);
            faces->elements[i].field_c[0] = faces->elements[i].field_c[1]
                = faces->elements[i].field_c[2] = -1;
        }
    }
    read_mesh_line(stream);
    return !_stricmp(g_mesh_line, "}");
}

// A Box: the cell's column and row, its height, and its four flags
int GeometryMesh::FUN_00601f30(Stream *stream)
{
    int count = atoi(g_mesh_line + 6);
    read_mesh_line(stream);
    if (_stricmp(g_mesh_line, "{"))
        return 0;
    for (int i = 0; i < count; i++) {
        read_mesh_line(stream);
        if (_strnicmp(g_mesh_line, "Box", 3))
            return 0;
        float x, y, height;
        int side1, side2, side4, side8;
        sscanf(g_mesh_line + 4, "%f,%f,%f,%d,%d,%d,%d", &x, &y, &height, &side1, &side2, &side4,
               &side8);
        int bit = (int)y * 4 - (int)x + 15;
        field_10 |= 1 << bit;
        footprint_heights[15 - bit] = (short)(height * 256.0f);
        field_19c[15 - bit] = (side1 ? 1 : 0) + (side2 ? 2 : 0) + (side4 ? 4 : 0) + (side8 ? 8 : 0);
    }
    read_mesh_line(stream);
    return !_stricmp(g_mesh_line, "}");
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
int GeometryMesh::FUN_00602090(Stream *stream, MeshNode *node)
{
    int count = atoi(g_mesh_line + 6);
    read_mesh_line(stream);
    if (_stricmp(g_mesh_line, "{"))
        return 0;
    for (int i = 0; i < count; i++) {
        read_mesh_line(stream);
        if (_strnicmp(g_mesh_line, "Slot", 4))
            return 0;
        char kind[2] = { 0, 0 };
        int number;
        float x, y, z, to_x, to_y, to_z, last;
        int value;
        if (sscanf(g_mesh_line + 5, "%c%c,%d,%f,%f,%f,%f,%f,%f,%f", &kind[0], &kind[1], &number, &x,
                   &y, &z, &to_x, &to_y, &to_z, &last) == 10) {
            value = (int)(last * 40.7436637878418f);
        } else {
            sscanf(g_mesh_line + 5, "%c%c,%d,%f,%f,%f,%f,%f,%f", &kind[0], &kind[1], &number, &x, &y,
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
            slot(DAT_00751538[j].field_8 + number).point[0] = (short)(x * 256.0f);
            slot(DAT_00751538[j].field_8 + number).point[1] = (short)(y * -256.0f);
            slot(DAT_00751538[j].field_8 + number).point[2] = (short)(z * 256.0f);
            slot(DAT_00751538[j].field_8 + number).field_6 = direction;
            slot(DAT_00751538[j].field_8 + number).field_7 = value;
            if (DAT_00751538[j].field_10)
                node->node_flags |= 0x1000 << (number - 1);
            found = 1;
            if (DAT_00751538[j].field_c)
                set_place(field_1c[number - 1], x, -y, z);
        }
        if (!found)
            return 0;
        if (!_stricmp(g_mesh_line, "}"))
            break;
    }
    read_mesh_line(stream);
    return !_stricmp(g_mesh_line, "}");
}

// The nodes are one after the other, each saying how many levels end before
// it and whether it starts one: the heights of the levels it's in are kept
double GeometryMesh::FUN_006041c0()
{
    float top = 0.0f;
    Class_0073b030 heights;
    set_vftable(&heights, &Class_0073b030::vftable);
    array_construct(&heights);
    heights.FUN_006c5cd0(1, -1, 1);
    heights.elements[0] = 0.0f;
    int level = 0;                      // nothing uses it
    const MeshNode *above = 0;
    for (const MeshNode *node = &field_5d8; node; above = node, node = node->field_24) {
        if (node->node_flags & 0xff) {
            level -= node->node_flags & 0xff;
            for (int ends = node->node_flags & 0xff; ends; ends--)
                array_set_size(&heights, heights.count - 1);
        }
        if (node->node_flags & 0x800) {
            level++;
            if (above) {
                float height = heights.elements[heights.count - 1] + above->field_84[2];
                int last = heights.count;
                heights.FUN_006c5cd0(last + 1, -1, 1);
                heights.elements[last] = height;
            }
        }
        for (int i = 0; i < (int)node->field_14; i++) {
            float height = node->elements[i >> 2].positions[2][i & 3]
                           + heights.elements[heights.count - 1];
            if (height >= top)
                top = height;
        }
    }
    array_destruct(&heights);
    return top;
}

// How far, nearly: the longest side, half the next and a quarter of the last
__forceinline KeptFloat rough_distance(float x1, float y1, float z1, float x2, float y2, float z2)
{
    KeptFloat x = x2 - x1;
    if (x < 0.0f)
        x = -x;
    KeptFloat y = y2 - y1;
    if (y < 0.0f)
        y = -y;
    KeptFloat z = z2 - z1;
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

__forceinline KeptFloat rough_distance(float x1, float y1, float x2, float y2)
{
    KeptFloat x = x2 - x1;
    if (x < 0.0f)
        x = -x;
    KeptFloat y = y2 - y1;
    if (y < 0.0f)
        y = -y;
    if (y < x)
        return y * 0.5f + x;
    return x * 0.5f + y;
}

// The lights: a Light is a spot, its point, the point it shines at, its cone
// in radians, two values and its colour; an Omni its point, how bright it is
// and its colour. Each one's point is a slot's too (13 to 16, 17 to 20).
int GeometryMesh::FUN_00602340(Stream *stream)
{
    int count = atoi(g_mesh_line + 7);
    read_mesh_line(stream);
    if (_stricmp(g_mesh_line, "{"))
        return 0;
    for (int i = 0; i < count; i++) {
        read_mesh_line(stream);
        if (!_strnicmp(g_mesh_line, "Light", 5)) {
            int number;
            float x, y, z, to_x, to_y, to_z, cone, width, last, red, green, blue;
            if (sscanf(g_mesh_line + 6, "%d,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f,%f", &number, &x, &y, &z,
                       &to_x, &to_y, &to_z, &cone, &width, &last, &red, &green, &blue) == 13) {
                slot(12 + number).point[0] = (short)(x * 256.0f);
                slot(12 + number).point[1] = (short)(y * -256.0f);
                slot(12 + number).point[2] = (short)(z * 256.0f);
                set_place(field_4c[number - 1].field_0, x, -y, z);
                field_4c[number - 1].field_1c = (int)((float)atan2(to_y - y, to_x - x) * 40.74369812011719f) & 0xff;
                field_4c[number - 1].field_18 = rough_distance(x, y, z, to_x, to_y, to_z);
                field_4c[number - 1].field_20 = (float)(sin(cone * 0.5f) / cos(cone * 0.5f));
                field_4c[number - 1].field_24 = width * field_4c[number - 1].field_18 * 0.5f;
                set_place(field_4c[number - 1].field_c.parts, red, green, blue);
                field_4c[number - 1].field_28 = (to_z - z) / rough_distance(x, y, to_x, to_y);
                field_4c[number - 1].field_2c = last;
            }
        } else if (!_strnicmp(g_mesh_line, "Omni", 4)) {
            int number;
            float x, y, z, bright, red, green, blue;
            if (sscanf(g_mesh_line + 5, "%d,%f,%f,%f,%f,%f,%f,%f", &number, &x, &y, &z, &bright, &red,
                       &green, &blue) == 8) {
                slot(16 + number).point[0] = (short)(x * 256.0f);
                slot(16 + number).point[1] = (short)(y * -256.0f);
                slot(16 + number).point[2] = (short)(z * 256.0f);
                set_place(field_10c[number - 1].field_0, x, -y, z);
                set_place(field_10c[number - 1].field_c.parts, red, green, blue);
                field_10c[number - 1].field_18 = bright;
            }
        } else {
            return 0;
        }
        if (!_stricmp(g_mesh_line, "}"))
            break;
    }
    read_mesh_line(stream);
    return !_stricmp(g_mesh_line, "}");
}

// A byte for each frame of an animation, zeroed; nothing reads them
struct FrameMarks {
    FrameMarks(int count) : field_0(0)
    {
        if (count) {
            field_0 = (BYTE *)allocate_cleared(count);
            memset(field_0, 0, count);
        }
    }
    ~FrameMarks()
    {
        if (field_0)
            deallocate(field_0);
    }

    BYTE *field_0;
};

// A rotation as the text has it, with y the other way round: turned over
// before and after
__forceinline void turn_over(Matrix *result, const Matrix *rotation)
{
    result->identity();
    result->rows[1][0] = 0.0f;
    result->rows[1][1] = -1.0f;
    result->rows[1][2] = 0.0f;
    result->multiply(rotation);
    result->rows[1][0] = -result->rows[1][0];
    result->rows[1][1] = -result->rows[1][1];
    result->rows[1][2] = -result->rows[1][2];
}

__forceinline bool off_zero(float value)
{
    return (value < 0.0f ? -value : value) > 1e-6;
}

int GeometryMesh::FUN_006027a0(Stream *stream, MeshNode *node)
{
    int animation, count;
    sscanf(g_mesh_line + 10, "%d,%d", &animation, &count);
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
    Matrix rotation;
    rotation.identity();
    Type_0073afb4 place, scale;
    place.set(0.0f, 0.0f, 0.0f);
    scale.set(1.0f, 1.0f, 1.0f);
    read_mesh_line(stream);
    if (_stricmp(g_mesh_line, "{"))
        return 0;
    for (;;) {
        read_mesh_line(stream);
        if (!_strnicmp(g_mesh_line, "TcbRotation", 11)) {
            // An axis and an angle to turn about it since the last one
            int frame;
            float x, y, z, angle;
            sscanf(g_mesh_line + 12, "%d,%f,%f,%f,%f", &frame, &x, &y, &z, &angle);
            node->field_6c.set_size(count);
            if (frame == 0) {
                Matrix same, result;
                same.identity();
                rotation.multiply(&same);
                turn_over(&result, &rotation);
                node->field_6c.elements[frame] = result;
            } else {
                int steps = frame - turned;
                for (int i = 1; i <= steps; i++) {
                    float each = 1.0f / (float)steps;
                    float step = each * angle;
                    float yaw = 0.0f;
                    if (off_zero(y) || off_zero(x))
                        yaw = (float)atan2(y, x);
                    float pitch = (float)atan2(-z, sqrt(x * x + y * y));
                    Matrix turn, result;
                    turn.identity();
                    turn.FUN_005edfc0(yaw);
                    turn.FUN_005edf20(pitch);
                    turn.FUN_005ede80(-step);
                    turn.FUN_005edf20(-pitch);
                    turn.FUN_005edfc0(-yaw);
                    turn.multiply(&rotation);
                    rotation = turn;
                    turn_over(&result, &rotation);
                    node->field_6c.elements[turned + i] = result;
                }
            }
            turned = frame;
        } else if (!_strnicmp(g_mesh_line, "Translation", 10)) {
            int frame;
            float x, y, z;
            sscanf(g_mesh_line + 11, "%d,%f,%f,%f", &frame, &x, &y, &z);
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
        } else if (!_strnicmp(g_mesh_line, "TcbScale", 8)) {
            int frame;
            float x, y, z;
            sscanf(g_mesh_line + 9, "%d,%f,%f,%f", &frame, &x, &y, &z);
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
        } else if (!_stricmp(g_mesh_line, "}")) {
            break;
        } else {
            return 0;
        }
    }
    return !_stricmp(g_mesh_line, "}");
}

// One of the readers' arrays, a function's own: empty, and its destructor
// called at the end
__forceinline void destroy(Class_0073afb4 *array) { array->destruct(); }
__forceinline void destroy(Class_0073b010 *array) { array->destruct(); }
__forceinline void destroy(Class_0073b000 *array) { array->destruct(); }
__forceinline void destroy(Class_0073afe8 *array) { array->destruct(); }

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
__forceinline MeshNode *last_node(MeshNode *node)
{
    while (node->field_24)
        node = node->field_24;
    return node;
}

__forceinline Type_0073afb4 vertex_place(const MeshNode *node, int vertex)
{
    Type_0073afb4 place;
    place.set(node->elements[vertex >> 2].positions[0][vertex & 3],
              node->elements[vertex >> 2].positions[1][vertex & 3],
              node->elements[vertex >> 2].positions[2][vertex & 3]);
    return place;
}

int GeometryMesh::FUN_00603300(Stream *stream, MeshNode *node,
                               Class_0073ae40 *textures, DWORD *closed)
{
    Local<Class_0073afb4> positions;
    Local<Class_0073b010> coordinates;
    Local<Class_0073afb4> normals;
    Local<Class_0073b000> faces;
    if (!_strnicmp(g_mesh_line, "Object", 6)) {
        if (node == &field_5d8)
            name.assign(g_mesh_line + 7);
        read_mesh_line(stream);
        if (_stricmp(g_mesh_line, "{"))
            return 0;
        for (;;) {
            read_mesh_line(stream);
            if (!_strnicmp(g_mesh_line, "Position", 8)) {
                float x, y, z;
                sscanf(g_mesh_line + 9, "%f,%f,%f", &x, &y, &z);
                node->field_84[0] = x;
                node->field_84[1] = -y;
                node->field_84[2] = z;
            } else if (!_strnicmp(g_mesh_line, "Barrel", 6)) {
                int barrel = (int)(atof(g_mesh_line + 7) * (128 / 3.14159));
                if (barrel) {
                    node->field_90 = barrel;
                    node->node_flags |= 0x200;
                }
            } else if (!_strnicmp(g_mesh_line, "ViewerFaced", 11)) {
                if (atoi(g_mesh_line + 12))
                    node->node_flags |= 0x100;
            } else if (!_strnicmp(g_mesh_line, "Rotor", 5)) {
                if (atoi(g_mesh_line + 6))
                    node->node_flags |= 0x400;
            } else if (!_strnicmp(g_mesh_line, "VertexList", 10)) {
                if (!FUN_006015f0(stream, &positions.field_0))
                    return 0;
            } else if (!_strnicmp(g_mesh_line, "Lights", 6)) {
                if (!FUN_00602340(stream))
                    return 0;
            } else if (!_strnicmp(g_mesh_line, "UVVertexList", 12)) {
                if (!FUN_00601830(stream, &coordinates.field_0))
                    return 0;
            } else if (!_strnicmp(g_mesh_line, "NormalList", 10)) {
                if (!FUN_00601a50(stream, &normals.field_0))
                    return 0;
            } else if (!_strnicmp(g_mesh_line, "FaceList", 8)) {
                if (!FUN_00601c90(stream, &faces.field_0))
                    return 0;
            } else if (!_strnicmp(g_mesh_line, "Boxes", 5)) {
                if (!FUN_00601f30(stream))
                    return 0;
            } else if (!_strnicmp(g_mesh_line, "Slots", 5)) {
                if (!FUN_00602090(stream, node))
                    return 0;
            } else if (!_strnicmp(g_mesh_line, "Object", 6)) {
                MeshNode *inner = (MeshNode *)allocate_cleared(sizeof(MeshNode));
                if (inner)
                    inner->FUN_00603f90();
                last_node(node)->field_24 = inner;
                inner->node_flags |= 0x800;
                inner->node_flags |= *closed;
                *closed = 0;
                if (!FUN_00603300(stream, inner, textures, closed))
                    return 0;
            } else if (!_stricmp(g_mesh_line, "}")) {
                break;
            } else if (!_strnicmp(g_mesh_line, "Animation", 9)) {
                if (!FUN_006027a0(stream, node))
                    return 0;
            } else {
                return 0;
            }
        }
        if (_stricmp(g_mesh_line, "}"))
            return 0;
    }
    qsort(faces.field_0.elements, faces.field_0.count, sizeof(Type_0073b000),
          (int(__cdecl *)(const void *, const void *))FUN_006012a0);
    Local<Class_0073afe8> vertices;
    MeshNode *made = 0;
    for (int texture = 0; texture < textures->count; texture++) {
        vertices.field_0.FUN_004741c0(0, -1, 1);
        int count = 0;
        int i;
        for (i = 0; i < faces.field_0.count; i++)
            if (faces.field_0.elements[i].field_24 == texture)
                count++;
        if (count == 0)
            continue;
        if (!made) {
            made = node;
        } else {
            MeshNode *next = (MeshNode *)allocate_cleared(sizeof(MeshNode));
            if (next)
                next->FUN_00603f90();
            last_node(made)->field_24 = next;
            next->node_flags |= *closed;
            *closed = 0;
            made = next;
        }
        made->field_30.FUN_0046ae60(count, -1, 1);
        Texture *old = made->field_2c;
        made->field_2c = textures->elements[texture];
        if (made->field_2c)
            made->field_2c->references++;
        if (old)
            old->release_reference();
        int face = 0;
        for (i = 0; i < faces.field_0.count; i++) {
            if (faces.field_0.elements[i].field_24 != texture)
                continue;
            for (int corner = 0; corner < 3; corner++)
                made->field_30.elements[face].field_0[corner]
                    = FUN_006012c0(made, &vertices.field_0, &positions.field_0, &coordinates.field_0,
                                   &normals.field_0, faces.field_0.elements[i].field_0[corner],
                                   faces.field_0.elements[i].field_c[corner],
                                   faces.field_0.elements[i].field_18[corner]);
            made->field_30.elements[face].field_6 = 1;
            // 2: it faces up, within 60 degrees
            Type_00603300 *made_face = &made->field_30.elements[face];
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
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
        set_vftable(this, &Class_0073ae40::vftable);
    }
    __forceinline ~LocalTextures()
    {
        set_vftable(this, &Class_0073ae40::vftable);
        if (elements) {
            destruct_elements((Type_005ca120 *)elements, count);
            deallocate(elements);
        }
    }
};

int GeometryMesh::FUN_00600c60(Stream *stream)
{
    LocalTextures textures;
    if (!_stricmp(g_mesh_line, "Globals") || !_stricmp(g_mesh_line, "Static")) {
        if (!read_mesh_line(stream))
            return 0;
        if (_stricmp(g_mesh_line, "{"))
            return 0;
        do
            read_mesh_line(stream);
        while (_stricmp(g_mesh_line, "}"));
        read_mesh_line(stream);
    }
    if (_strnicmp(g_mesh_line, "Materials", 9))
        return 0;
    if (!FUN_00600f10(stream, &textures))
        return 0;
    read_mesh_line(stream);
    field_5d4 = 0;
    if (!FUN_00603300(stream, &field_5d8, &textures, &field_5d4))
        return 0;
    for (MeshNode *node = &field_5d8; node; node = node->field_24)
        for (int i = 0; (unsigned)i < node->field_14; i++) {
            int lane = i & 3, block = i >> 2;
            float w = node->elements[block].field_80[lane];
            float v = node->elements[block].field_70[lane];
            float u = node->elements[block].u[lane];
            v *= g_texture_scale;
            u *= g_texture_scale;
            node->elements[block].u[lane] = u;
            node->elements[block].field_70[lane] = v;
            node->elements[block].field_80[lane] = w;
        }
    return 1;
}

int GeometryMesh::FUN_00600f10(Stream *stream, Class_0073ae40 *textures)
{
    if (_strnicmp(g_mesh_line, "Materials", 9))
        return 1;
    int count = atol(g_mesh_line + 10);
    resize(textures, (Type_005ca120 *&)textures->elements, count, -1, 1);
    read_mesh_line(stream);
    if (_stricmp(g_mesh_line, "{"))
        return 0;
    for (int i = 0; i < count; i++) {
        read_mesh_line(stream);
        if (_strnicmp(g_mesh_line, "Texture", 7))
            return 0;
        char text[256];
        unsigned length = LoadStringA(g_instance, 0x1000, text, 255);
        ByteText directory;
        directory.make(text, length);
        char name[MAX_PATH];
        sprintf(name, "%s\\%s", directory.chars(), g_mesh_line + 8);
        directory.destroy();
        Texture *texture = FUN_005ece90(name);
        Texture *&slot = textures->elements[i];
        Texture *old = slot;
        slot = texture;
        if (texture)
            texture->references++;
        if (old)
            old->release_reference();
        if (texture)
            texture->release_reference();
    }
    read_mesh_line(stream);
    return !_stricmp(g_mesh_line, "}");
}
