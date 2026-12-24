// The geometry meshes (src/mesh.h): made, written, turned to face each way,
// their lights put into the terrain's and their shadows drawn. The reader is
// in src/mesh.cpp.
#include <windows.h>
#include <math.h>
#include "mesh.h"
#include "terrain.h"
#include "unit.h"
#include "view.h"
#include "port.h"

// The sine and cosine of a direction, 256 a turn (0x604410's and the
// renderers' too)
inline float cosine(int direction) { return g_cosines[direction]; }
inline float sine(int direction) { return g_sines[direction]; }

// The spot lights' strength on the terrain, and the omni lights'
extern "C" float DAT_00750e4c;
extern "C" float DAT_00750e54;

// --- the arrays --------------------------------------------------------------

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

ARRAY_DESTRUCTOR(Class_0073afc4, destruct)
ARRAY_DESTRUCTOR(Class_0073afa4, destruct)
ARRAY_DESTRUCTOR(Class_0073afb4, destruct)
ARRAY_DELETE(Class_0073afc4, deleting_destructor)
ARRAY_DELETE(Class_0073afa4, deleting_destructor)
ARRAY_DELETE(Class_0073afb4, deleting_destructor)
ARRAY_DELETE(Class_0073af94, deleting_destructor)

void Class_0073af94::FUN_00608380(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

void Class_0073afc4::FUN_00608100(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

// --- made, let go of, written ------------------------------------------------

Class_0073b020 *Class_0073b020::construct()
{
    array_construct(this);
    field_14 = 0;
    set_vftable(this, &vftable);
    return this;
}

__forceinline void MeshNode::construct()
{
    array_construct(this);
    field_14 = 0;
    field_24 = 0;
    node_flags = 0;
    field_2c = 0;
    set_vftable(&field_30, &Class_0073afa4::vftable);
    array_construct(&field_30);
    set_vftable(&field_44, &Class_0073afb4::vftable);
    array_construct(&field_44);
    set_vftable(&field_58, &Class_0073afb4::vftable);
    array_construct(&field_58);
    set_vftable(&field_6c, &Class_0073af94::vftable);
    array_construct(&field_6c);
    field_80 = 0;
    set_vftable(this, &vftable);
}

MeshNode *MeshNode::FUN_00603f90()
{
    construct();
    return this;
}

MeshNode *MeshNode::FUN_00600a90(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_24)
        field_24->deleting_destructor(1);
    array_destruct(&field_6c);
    array_destruct(&field_58);
    array_destruct(&field_44);
    array_destruct(&field_30);
    if (field_2c)
        field_2c->release_reference();
    array_destruct((Class_0073afc4 *)this);
    if (flags & 1)
        deallocate(this);
    return this;
}

GeometryMesh *GeometryMesh::construct()
{
    Mesh::construct();
    field_370 = 0;
    int i;
    for (i = 0; i < 4; i++)
        field_374[i] = 0;
    for (i = 0; i < 4; i++)
        field_384[i].field_90 = 0;
    field_5d8.construct();
    set_vftable(this, &vftable);
    return this;
}

GeometryMesh *GeometryMesh::FUN_00600b80(unsigned flags)
{
    set_vftable(this, &vftable);
    MeshNode *node = &field_5d8;
    set_vftable(node, &MeshNode::vftable);
    if (node->field_24)
        node->field_24->deleting_destructor(1);
    array_destruct(&node->field_6c);
    array_destruct(&node->field_58);
    node->field_44.destruct();
    node->field_30.destruct();
    if (node->field_2c)
        node->field_2c->release_reference();
    node->Class_0073afc4::destruct();
    Texture **shadow = &field_374[4];
    for (int i = 4; i; i--) {
        shadow--;
        if (*shadow)
            (*shadow)->release_reference();
    }
    if (field_370)
        field_370->release_reference();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int GeometryMesh::FUN_006078b0(Stream *stream)
{
    if (!Mesh::FUN_005efdc0(stream))
        return 0;
    if (!stream->write(&field_5d4, 4)->good())
        return 0;
    return field_5d8.FUN_00607590(stream) != 0;
}

template <class T>
__forceinline bool write_elements(Stream *stream, const T *elements, int count)
{
    const void *data = elements;
    unsigned size = count * sizeof(T);
    return stream->write(data, size)->good();
}

__forceinline bool MeshNode::write_vertices(Stream *stream)
{
    if (!stream->write(&field_14, 4)->good())
        return false;
    int blocks = count;
    if (!stream->write(&blocks, 4)->good())
        return false;
    return write_elements(stream, elements, blocks);
}

// A node and the ones after it, as 0x607910 reads them
int MeshNode::FUN_00607590(Stream *stream)
{
    if (!write_vertices(stream))
        return 0;
    if (!stream->write(&node_flags, 4)->good())
        return 0;
    const char *name = field_2c->name();
    int n = strlen(name);
    if (!stream->write(&n, 4)->good())
        return 0;
    if (!stream->write(name, n)->good())
        return 0;
    n = field_30.count;
    if (!stream->write(&n, 4)->good())
        return 0;
    if (n && !write_elements(stream, field_30.elements, n))
        return 0;
    n = field_44.count;
    if (!stream->write(&n, 4)->good())
        return 0;
    if (n && !write_elements(stream, field_44.elements, n))
        return 0;
    n = field_58.count;
    if (!stream->write(&n, 4)->good())
        return 0;
    if (n && !write_elements(stream, field_58.elements, n))
        return 0;
    n = field_6c.count;
    if (!stream->write(&n, 4)->good())
        return 0;
    if (n && !write_elements(stream, field_6c.elements, n))
        return 0;
    if (!stream->write(&field_80, 4)->good())
        return 0;
    if (!stream->write(field_84, sizeof field_84)->good())
        return 0;
    if (!stream->write(&field_90, 1)->good())
        return 0;
    if (!stream->write(&field_24, 4)->good())
        return 0;
    if (field_24 && !field_24->FUN_00607590(stream))
        return 0;
    return 1;
}

// --- turned ------------------------------------------------------------------

#define NODE_LEVELS 0xff
#define NODE_BARREL 0x200
#define NODE_OPENS 0x800
#define NODE_SPOT(n) (0x1000 << (n))
#define NO_PLACE ((short)0x8000)

__forceinline void move_by_half(float *at)
{
    at[0] -= 0.5f;
    at[1] -= 0.5f;
}

// The top level's vertices and the second's positions moved half a tile up
// and left, and with them the spot lights and the slots; the second level's
// spots stay with their node. Slots 5 to 8 are the spots' own.
void GeometryMesh::FUN_00604010()
{
    int level = 0;
    for (MeshNode *node = &field_5d8; node; node = node->field_24) {
        if (node->node_flags & NODE_OPENS)
            level++;
        level -= node->node_flags & NODE_LEVELS;
        if (level == 0) {
            for (int i = 0; i < (int)node->field_14; i++) {
                node->elements[i >> 2].positions[0][i & 3] -= 0.5f;
                node->elements[i >> 2].positions[1][i & 3] -= 0.5f;
            }
            for (int spot = 0; spot < 4; spot++) {
                if ((node->node_flags & NODE_SPOT(spot))
                    && mesh_slots[spot + 4].point[0] != NO_PLACE) {
                    mesh_slots[spot + 4].point[0] -= 0x80;
                    mesh_slots[spot + 4].point[1] -= 0x80;
                }
            }
        } else if (level == 1) {
            move_by_half(node->field_84);
            for (int i = 0; i < node->field_58.count; i++)
                move_by_half(node->field_58.elements[i].field_0);
        }
    }
    int i;
    for (i = 0; i < 4; i++)
        move_by_half(field_1c[i]);
    for (i = 0; i < 4; i++)
        move_by_half(field_4c[i].field_0);
    for (i = 0; i < 49; i++) {
        if (i != 4 && i != 5 && i != 6 && i != 7 && mesh_slots[i].point[0] != NO_PLACE) {
            mesh_slots[i].point[0] -= 0x80;
            mesh_slots[i].point[1] -= 0x80;
        }
    }
}

BYTE GeometryMesh::FUN_00605f20(int)
{
    for (MeshNode *node = &field_5d8; node; node = node->field_24)
        if (node->node_flags & NODE_BARREL)
            return node->field_90;
    return 0;
}

void GeometryMesh::FUN_00605f50(Type_00605f50 *place, int spot, int direction)
{
    int level = 0;
    for (MeshNode *node = &field_5d8; node; node = node->field_24) {
        if (node->node_flags & NODE_LEVELS)
            level -= node->node_flags & NODE_LEVELS;
        if (node->node_flags & NODE_OPENS)
            level++;
        if (node->node_flags & NODE_SPOT(spot)) {
            if (level == 1) {
                place->field_0 = mesh_slots[spot + 4].point[0];
                place->field_2 = mesh_slots[spot + 4].point[1];
                place->field_4 = mesh_slots[spot + 4].point[2];
                Type_00605f50 turned;
                float x = place->field_0;
                float z = place->field_4;
                turned.field_0 = (short)(int)(cosine(direction) * x - sine(direction) * z);
                turned.field_4 = (short)(int)(cosine(direction) * z + sine(direction) * x);
                place->field_4 = (short)(int)(turned.field_4 + node->field_84[2] * 256.0f);
                place->field_0 = (short)(int)(node->field_84[0] * 256.0f + turned.field_0);
                place->field_2 += (short)(int)(node->field_84[1] * 256.0f);
                short y = place->field_2;
                place->field_2 = -place->field_0;
                place->field_0 = y;
                return;
            }
            place->field_0 = mesh_slots[spot + 4].point[1];
            place->field_2 = -mesh_slots[spot + 4].point[0];
            place->field_4 = mesh_slots[spot + 4].point[2];
            return;
        }
    }
    place->field_0 = place->field_2 = place->field_4 = NO_PLACE;
}

// Left, right, top and bottom, each without its sign
void GeometryMesh::FUN_006070e0()
{
    float left = 10000.0f, right = -10000.0f, top = 10000.0f, bottom = -10000.0f;
    int level = 0;
    for (MeshNode *node = &field_5d8; node; node = node->field_24) {
        if (node->node_flags & NODE_LEVELS)
            level -= node->node_flags & NODE_LEVELS;
        if (node->node_flags & NODE_OPENS)
            level++;
        if (level == 0) {
            for (int i = 0; i < (int)node->field_14; i++) {
                float x = node->elements[i >> 2].positions[0][i & 3];
                float y = node->elements[i >> 2].positions[1][i & 3];
                if (x < left)
                    left = x;
                if (x >= right)
                    right = x;
                if (y < top)
                    top = y;
                if (y >= bottom)
                    bottom = y;
            }
        }
    }
    field_368[0] = (WORD)fabs(bottom * 256.0f);
    field_368[1] = (WORD)fabs(top * 256.0f);
    field_368[2] = (WORD)fabs(right * 256.0f);
    field_368[3] = (WORD)fabs(left * 256.0f);
}

// --- the lights --------------------------------------------------------------

// The spots that shine (the low four bits), each where its beam meets the
// ground: its reach ahead, half of it in the tunnels
void GeometryMesh::add_spot_lights(const MapObject *object)
{
    BYTE on = object->lights_on;
    if (!(on & 0xf))
        return;
    int direction = object->heading;
    int x = object->position.x;
    int y = object->position.y;
    for (int i = 0; i < 4; i++) {
        if (!(on & 1 << i) || mesh_slots[i + 12].point[0] == NO_PLACE)
            continue;
        float reach = field_4c[i].field_18 * 256.0f;
        int tunnels = view_layer();
        if (tunnels)
            reach *= 0.5f;
        int beam = (direction - field_4c[i].field_1c - 0x40) & 0xff;
        int at_x = (int)(cosine(beam) * reach)
            + (int)(field_4c[i].field_0[1] * g_cosines[direction] * 256.0f)
            + (int)(field_4c[i].field_0[0] * g_sines[direction] * 256.0f);
        int at_y = (int)(sine(beam) * reach)
            + (int)(field_4c[i].field_0[1] * g_sines[direction] * 256.0f)
            - (int)(field_4c[i].field_0[0] * g_cosines[direction] * 256.0f);
        if (tunnels)
            add_tunnel_light(at_x + x, at_y + y, &field_4c[i].field_c, DAT_00750e4c * field_4c[i].field_2c);
        else
            add_ground_light(at_x + x, at_y + y, &field_4c[i].field_c, DAT_00750e4c * field_4c[i].field_2c);
    }
}

// The omnis (the high four)
void GeometryMesh::add_omni_lights(const MapObject *object)
{
    BYTE on = object->lights_on;
    if (!(on & 0xf0))
        return;
    int x = object->position.x;
    int direction = object->heading;
    int y = object->position.y;
    for (int i = 0; i < 4; i++) {
        if (!(on & 0x10 << i) || mesh_slots[i + 16].point[0] == NO_PLACE)
            continue;
        float bright = DAT_00750e54 * field_10c[i].field_18;
        add_ground_light((int)(cosine(direction) * field_10c[i].field_0[1] * 256.0f)
                         + (int)(field_10c[i].field_0[0] * g_sines[direction] * 256.0f) + x,
                         (int)(field_10c[i].field_0[1] * g_sines[direction] * 256.0f)
                         - (int)(cosine(direction) * field_10c[i].field_0[0] * 256.0f) + y,
                         &field_10c[i].field_c, bright);
    }
}

// --- the shadows -------------------------------------------------------------

extern "C" float DAT_0075168c;          // Graph.ShadowIntensity

__forceinline void clear(Type_006055d0 &shadow, int sun)
{
    memset(shadow.field_0.field_0, 0, sizeof shadow.field_0.field_0);
    shadow.field_90 = sun;
}

// Its dots in a texture of their size, this colour or nothing. Turned
// left to right; the two at each edge stay empty.
__forceinline void put_dots(Texture *texture, const Type_00605270 &shadow, DWORD color)
{
    texture->field_8++;
    DWORD *pixels = image(texture, 0, 0, 0)->field_2c;
    for (int y = 2; y < 30; y++) {
        pixels[y * 32 + 31] = 0;
        pixels[y * 32 + 30] = 0;
        pixels[y * 32] = 0;
        pixels[y * 32 + 1] = 0;
        for (int x = 2; x < 30; x++) {
            if (shadow.field_0[y] & 1 << x)
                pixels[y * 32 + 31 - x] = color;
            else
                pixels[y * 32 + 31 - x] = 0;
        }
    }
    for (int x = 0; x < 32; x++) {
        pixels[31 - x] = 0;
        pixels[32 + 31 - x] = 0;
        pixels[31 * 32 + 31 - x] = 0;
        pixels[30 * 32 + 31 - x] = 0;
    }
    if (--texture->field_8 == 0)
        image(texture, 0, 0, 0)->FUN_0061aaf0();
}

// A corner of a shadow
struct Type_00605700 {
    float field_0;                      // x
    float field_4;                      // y
};

// The mesh's vertices moved along the sun's light to the ground, for each of
// the ways it can face. The sun counts as 0.5 higher than it is, so that a low
// one's shadow stays short; the higher it is, the more the shadow covers.
void GeometryMesh::draw_shadow(int facing, int sun)
{
    SunDirection light = g_sun_vector;
    float across = 0.0f;
    Type_006055d0 &shadow = field_384[facing];
    clear(shadow, sun);
    float along = 0.0f;
    // divided once and multiplied: the last bit of each is the original's
    float part;
    switch (facing) {
    case 0:
        along = light.direction[1] / (light.direction[2] + 0.5f);
        across = -1.0f / (light.direction[2] + 0.5f) * light.direction[0];
        break;
    case 1:
        part = -1.0f / (light.direction[2] + 0.5f);
        along = light.direction[0] * part;
        across = light.direction[1] * part;
        break;
    case 2:
        along = -1.0f / (light.direction[2] + 0.5f) * light.direction[1];
        across = light.direction[0] / (light.direction[2] + 0.5f);
        break;
    case 3:
        part = 1.0f / (light.direction[2] + 0.5f);
        along = light.direction[0] * part;
        across = light.direction[1] * part;
        break;
    }

    float left = 10000.0f, right = -10000.0f, top = 10000.0f, bottom = -10000.0f;
    int level = 0;
    const MeshNode *node;
    for (node = &field_5d8; node; node = node->field_24) {
        level -= node->node_flags & NODE_LEVELS;
        if (node->node_flags & NODE_OPENS)
            level++;
        if (level == 0) {
            for (int i = 0; i < (int)node->field_14; i++) {
                float x = node->elements[i >> 2].positions[2][i & 3] * along
                    + node->elements[i >> 2].positions[0][i & 3];
                float y = node->elements[i >> 2].positions[2][i & 3] * across
                    + node->elements[i >> 2].positions[1][i & 3];
                if (x < left)
                    left = x;
                if (x > right)
                    right = x;
                if (y < top)
                    top = y;
                if (y > bottom)
                    bottom = y;
            }
        }
    }
    level = 0;
    for (node = &field_5d8; node; node = node->field_24) {
        level -= node->node_flags & NODE_LEVELS;
        if (node->node_flags & NODE_OPENS)
            level++;
        if (level == 0) {
            Type_00605700 *corners =
                (Type_00605700 *)allocate_cleared(node->field_14 * sizeof(Type_00605700));
            int i;
            for (i = 0; i < (int)node->field_14; i++) {
                corners[i].field_0 = node->elements[i >> 2].positions[2][i & 3] * along
                    + node->elements[i >> 2].positions[0][i & 3];
                corners[i].field_4 = node->elements[i >> 2].positions[2][i & 3] * across
                    + node->elements[i >> 2].positions[1][i & 3];
                if (corners[i].field_0 < left)
                    left = corners[i].field_0;
                if (corners[i].field_0 > right)
                    right = corners[i].field_0;
                if (corners[i].field_4 < top)
                    top = corners[i].field_4;
                if (corners[i].field_4 > bottom)
                    bottom = corners[i].field_4;
            }
            shadow.field_0.field_80 = left;
            shadow.field_0.field_84 = right;
            shadow.field_0.field_88 = top;
            shadow.field_0.field_8c = bottom;
            for (i = 0; i < node->field_30.count; i++) {
                const Type_00605700 &a = corners[node->field_30.elements[i].field_0[0]];
                const Type_00605700 &b = corners[node->field_30.elements[i].field_0[1]];
                const Type_00605700 &c = corners[node->field_30.elements[i].field_0[2]];
                shadow.field_0.FUN_00605270(a.field_0, a.field_4, b.field_0, b.field_4, c.field_0,
                                            c.field_4);
            }
            deallocate(corners);
        }
    }
    DWORD color = (DWORD)((light.direction[2] + 0.5f) * DAT_0075168c * 4278190080.0f) & 0xff000000;
    Texture *texture = FUN_005ecb00(32, 32, 1, 0x80, 0);
    put_dots(texture, shadow.field_0, color);
    set_texture(field_374[facing], texture);
}

void GeometryMesh::FUN_00605bd0()
{
    Type_006055d0 shadow;
    clear(shadow, 0);
    float left = 10000.0f, right = -10000.0f, top = 10000.0f, bottom = -10000.0f;
    int level = 0;
    const MeshNode *node;
    for (node = &field_5d8; node; node = node->field_24) {
        level -= node->node_flags & NODE_LEVELS;
        if (node->node_flags & NODE_OPENS)
            level++;
        if (level == 0) {
            for (int i = 0; i < (int)node->field_14; i++) {
                if (node->elements[i >> 2].positions[0][i & 3] < left)
                    left = node->elements[i >> 2].positions[0][i & 3];
                if (node->elements[i >> 2].positions[0][i & 3] > right)
                    right = node->elements[i >> 2].positions[0][i & 3];
                if (node->elements[i >> 2].positions[1][i & 3] < top)
                    top = node->elements[i >> 2].positions[1][i & 3];
                if (node->elements[i >> 2].positions[1][i & 3] > bottom)
                    bottom = node->elements[i >> 2].positions[1][i & 3];
            }
        }
    }
    shadow.field_0.field_80 = left;
    shadow.field_0.field_84 = right;
    shadow.field_0.field_88 = top;
    shadow.field_0.field_8c = bottom;
    level = 0;
    for (node = &field_5d8; node; node = node->field_24) {
        level -= node->node_flags & NODE_LEVELS;
        if (node->node_flags & NODE_OPENS)
            level++;
        if (level == 0) {
            for (int i = 0; i < node->field_30.count; i++) {
                int a = node->field_30.elements[i].field_0[0];
                int b = node->field_30.elements[i].field_0[1];
                int c = node->field_30.elements[i].field_0[2];
                const FourVertices *blocks = node->elements;
                shadow.field_0.FUN_00605270(
                    blocks[a >> 2].positions[0][a & 3], blocks[a >> 2].positions[1][a & 3],
                    blocks[b >> 2].positions[0][b & 3], blocks[b >> 2].positions[1][b & 3],
                    blocks[c >> 2].positions[0][c & 3], blocks[c >> 2].positions[1][c & 3]);
            }
        }
    }
    set_texture(field_370, FUN_005ecb00(32, 32, 1, 0x80, 0));
    put_dots(field_370, shadow.field_0, 0x40000000);
}

// The dots go from 2 to 30: the outer two each way stay clear. A flat mesh has no width
// or no height: 0 / 0, whose lower half as 64 bits is 0, dot 2 (docs/PORT.md, "Numbers")
static const float DOTS = 28.0f;

void Type_00605270::FUN_00605270(float x1, float y1, float x2, float y2, float x3, float y3)
{
    KeptFloat tall = field_8c - field_88;
    float wide = field_84 - field_80;
    FUN_00605350((int)(__int64)((x1 - field_80) * DOTS / wide) + 2, (int)(__int64)((y1 - field_88) * DOTS / tall) + 2,
                 (int)(__int64)((x2 - field_80) * DOTS / wide) + 2, (int)(__int64)((y2 - field_88) * DOTS / tall) + 2,
                 (int)(__int64)((x3 - field_80) * DOTS / wide) + 2, (int)(__int64)((y3 - field_88) * DOTS / tall) + 2);
}

// A line's dots from one to the other, whichever way round
__forceinline void set_dots(DWORD &line, int from, int to)
{
    if (from <= to) {
        for (int x = from; x <= to; x++)
            line |= 1 << x;
    } else {
        for (int x = from; x >= to; x--)
            line |= 1 << x;
    }
}

__forceinline void swap_points(int &x1, int &y1, int &x2, int &y2)
{
    int t = x1;
    x1 = x2;
    x2 = t;
    t = y1;
    y1 = y2;
    y2 = t;
}

void Type_00605270::FUN_00605350(int x1, int y1, int x2, int y2, int x3, int y3)
{
    if (y2 < y1)
        swap_points(x1, y1, x2, y2);
    if (y3 < y1)
        swap_points(x1, y1, x3, y3);
    if (y3 < y2)
        swap_points(x2, y2, x3, y3);
    if (y1 == y2 && x2 < x1)
        swap_points(x1, y1, x2, y2);

    int dx12 = x2 - x1;
    int dx13 = x3 - x1;
    int step13 = 1, step12 = 1;
    if (dx13 < 0) {
        dx13 = -dx13;
        step13 = -1;
    }
    if (dx12 < 0) {
        dx12 = -dx12;
        step12 = -1;
    }
    int error13 = 0, error12 = 0;
    int from = x1, to = x1;
    int dy13 = abs(y3 - y1);
    int dy12 = abs(y2 - y1);
    int last = y2 < y3 ? y2 : y3;
    if (y1 == last)
        to = y2 < y3 ? x2 : x3;
    set_dots(field_0[y1], from, to);
    int y;
    for (y = y1 + 1; y <= last; y++) {
        for (error13 += dx13; error13 >= dy13; error13 -= dy13)
            from += step13;
        for (error12 += dx12; error12 >= dy12; error12 -= dy12)
            to += step12;
        set_dots(field_0[y], from, to);
    }

    int error23 = 0;
    int dx23 = x3 - x2;
    int step23 = 1;
    if (dx23 < 0) {
        dx23 = -dx23;
        step23 = -1;
    }
    int dy23 = abs(y2 - y3);
    last = y2 < y3 ? y3 : y2;
    for (; y <= last; y++) {
        for (error13 += dx13; error13 >= dy13; error13 -= dy13)
            from += step13;
        for (error23 += dx23; error23 >= dy23; error23 -= dy23)
            to += step23;
        set_dots(field_0[y], from, to);
    }
}

Texture *GeometryMesh::FUN_006055d0(int facing, int sun, float *left, float *right,
                                    float *top, float *bottom)
{
    if (!field_374[facing] || field_384[facing].field_90 != sun)
        draw_shadow(facing, sun);
    if (!field_374[facing])
        return 0;
    field_374[facing]->references++;
    *left = field_384[facing].field_0.field_80;
    *right = field_384[facing].field_0.field_84;
    *top = field_384[facing].field_0.field_88;
    *bottom = field_384[facing].field_0.field_8c;
    return field_374[facing];
}

// --- the footprint -----------------------------------------------------------

// The footprint and its cells' flags turned to each of the four facings, for
// what places the mesh on the map. A flag is a side of the cell's, so they
// turn too. The top byte of field_1ac: two bits each for the corner the
// cells are counted from (0 or 3, across and down) and for the footprint's
// middle.
void GeometryMesh::FUN_00607220()
{
    for (int facing = 0; facing < 4; facing++) {
        turned_footprints[facing] = 0;
        field_1c0[facing].field_0 = 0;
        int i = 0;
        for (int bit = 15; bit > -1; i++, bit--) {
            int cell, side8, side4, side2, side1;
            switch (facing) {
            case 0:
                cell = i / 4 + (3 - i % 4) * 4;
                side1 = field_19c[i] & 2;
                side2 = field_19c[i] & 1;
                side4 = field_19c[i] & 8;
                side8 = field_19c[i] & 4;
                break;
            case 1:
                cell = i;
                side1 = field_19c[i] & 1;
                side2 = field_19c[i] & 8;
                side4 = field_19c[i] & 4;
                side8 = field_19c[i] & 2;
                break;
            case 2:
                cell = i % 4 * 4 - i / 4 + 3;
                side1 = field_19c[i] & 8;
                side2 = field_19c[i] & 4;
                side4 = field_19c[i] & 2;
                side8 = field_19c[i] & 1;
                break;
            case 3:
                cell = 15 - i / 4 * 4 - i % 4;
                side1 = field_19c[i] & 4;
                side2 = field_19c[i] & 2;
                side4 = field_19c[i] & 1;
                side8 = field_19c[i] & 8;
                break;
            default:
                cell = 0;
                side8 = side4 = side2 = side1 = 0;
                break;
            }
            if (field_10 & 1 << bit) {
                turned_footprints[facing] |= 1 << (15 - cell);
                field_1c0[facing].field_0 |= (unsigned __int64)((side8 ? 8 : 0) + (side4 ? 4 : 0)
                                                                + (side2 ? 2 : 0) + (side1 ? 1 : 0))
                                             << (15 - cell) * 4;
            } else {
                field_1c0[facing].field_0 |= (unsigned __int64)15 << (15 - cell) * 4;
            }
        }
        int across = 0, down = 0;
        switch (facing) {
        case 0:
            down = 3;
            break;
        case 2:
            across = 3;
            break;
        case 3:
            across = 3;
            down = 3;
            break;
        }
        DWORD cells = turned_footprints[facing];
        int height = 0, width = 0;
        if (cells & 0x1111)
            height = 4;
        else if (cells & 0x2222)
            height = 3;
        else if (cells & 0x4444)
            height = 2;
        else if (cells & 0x8888)
            height = 1;
        if (cells & 0xf)
            width = 4;
        else if (cells & 0xf0)
            width = 3;
        else if (cells & 0xf00)
            width = 2;
        else if (cells & 0xf000)
            width = 1;
        DWORD mask;
        for (mask = 0xf000; !(mask & cells); mask >>= 4)
            height--;
        for (mask = 0x8888; !(mask & cells); mask >>= 1)
            width--;
        height /= 2;
        width /= 2;
        for (mask = 0xf000; !(mask & turned_footprints[facing]); mask >>= 4)
            height++;
        for (mask = 0x8888; !(mask & turned_footprints[facing]); mask >>= 1)
            width++;
        turned_footprints[facing] = (((across << 2 | down) << 2 | height) << 2 | width) << 24
                            | turned_footprints[facing] & 0xffff;
    }
    FUN_006070e0();
}
