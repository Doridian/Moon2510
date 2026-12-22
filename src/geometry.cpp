// The geometry meshes (src/mesh.h): made, written, turned to face each way,
// their lights put into the terrain's and their shadows drawn. The reader is
// in src/mesh.cpp.
#include <windows.h>
#include <math.h>
#include "mesh.h"
#include "terrain.h"
#include "unit.h"
#include "view.h"

// The sine and cosine of a direction, 256 a turn (0x604410's and the
// renderers' too)
inline float sine(int direction) { return DAT_00a69900[direction]; }
inline float cosine(int direction) { return DAT_00a69d00[direction]; }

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
            FUN_0071e2bc(this); \
        return this; \
    }

ARRAY_DESTRUCTOR(Class_0073afc4, FUN_006082f0)
ARRAY_DESTRUCTOR(Class_0073afa4, FUN_00608320)
ARRAY_DESTRUCTOR(Class_0073afb4, FUN_00608350)
ARRAY_DELETE(Class_0073afc4, FUN_00608570)
ARRAY_DELETE(Class_0073afa4, FUN_006085b0)
ARRAY_DELETE(Class_0073afb4, FUN_006085f0)
ARRAY_DELETE(Class_0073af94, FUN_00608630)

void Class_0073af94::FUN_00608380(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

void Class_0073afc4::FUN_00608100(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

// --- made, let go of, written ------------------------------------------------

Class_0073b020 *Class_0073b020::FUN_00603f70()
{
    array_construct(this);
    field_14 = 0;
    set_vftable(this, &vftable);
    return this;
}

__forceinline void Class_0073af84::construct()
{
    array_construct(this);
    field_14 = 0;
    field_24 = 0;
    field_28 = 0;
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

Class_0073af84 *Class_0073af84::FUN_00603f90()
{
    construct();
    return this;
}

Class_0073af84 *Class_0073af84::FUN_00600a90(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_24)
        field_24->FUN_00608570(1);
    array_destruct(&field_6c);
    array_destruct(&field_58);
    array_destruct(&field_44);
    array_destruct(&field_30);
    if (field_2c)
        field_2c->FUN_005ed2c0();
    array_destruct((Class_0073afc4 *)this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073af5c *Class_0073af5c::FUN_00600980()
{
    FUN_005ee8b0();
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

Class_0073af5c *Class_0073af5c::FUN_00600b80(unsigned flags)
{
    set_vftable(this, &vftable);
    Class_0073af84 *node = &field_5d8;
    set_vftable(node, &Class_0073af84::vftable);
    if (node->field_24)
        node->field_24->FUN_00608570(1);
    array_destruct(&node->field_6c);
    array_destruct(&node->field_58);
    node->field_44.FUN_00608350();
    node->field_30.FUN_00608320();
    if (node->field_2c)
        node->field_2c->FUN_005ed2c0();
    node->FUN_006082f0();
    Class_0073ae70 **shadow = &field_374[4];
    for (int i = 4; i; i--) {
        shadow--;
        if (*shadow)
            (*shadow)->FUN_005ed2c0();
    }
    if (field_370)
        field_370->FUN_005ed2c0();
    FUN_005ee9f0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073af5c::FUN_006078b0(Class_0073d078 *stream)
{
    if (!Class_0073ae94::FUN_005efdc0(stream))
        return 0;
    if (!stream->FUN_006f4990(&field_5d4, 4)->good())
        return 0;
    return field_5d8.FUN_00607590(stream) != 0;
}

template <class T>
__forceinline bool write_elements(Class_0073d078 *stream, const T *elements, int count)
{
    const void *data = elements;
    unsigned size = count * sizeof(T);
    return stream->FUN_006f4990(data, size)->good();
}

__forceinline bool Class_0073af84::write_vertices(Class_0073d078 *stream)
{
    if (!stream->FUN_006f4990(&field_14, 4)->good())
        return false;
    int blocks = field_8;
    if (!stream->FUN_006f4990(&blocks, 4)->good())
        return false;
    return write_elements(stream, field_4, blocks);
}

// A node and the ones after it, as 0x607910 reads them
int Class_0073af84::FUN_00607590(Class_0073d078 *stream)
{
    if (!write_vertices(stream))
        return 0;
    if (!stream->FUN_006f4990(&field_28, 4)->good())
        return 0;
    const char *name = field_2c->name();
    int n = strlen(name);
    if (!stream->FUN_006f4990(&n, 4)->good())
        return 0;
    if (!stream->FUN_006f4990(name, n)->good())
        return 0;
    n = field_30.field_8;
    if (!stream->FUN_006f4990(&n, 4)->good())
        return 0;
    if (n && !write_elements(stream, field_30.field_4, n))
        return 0;
    n = field_44.field_8;
    if (!stream->FUN_006f4990(&n, 4)->good())
        return 0;
    if (n && !write_elements(stream, field_44.field_4, n))
        return 0;
    n = field_58.field_8;
    if (!stream->FUN_006f4990(&n, 4)->good())
        return 0;
    if (n && !write_elements(stream, field_58.field_4, n))
        return 0;
    n = field_6c.field_8;
    if (!stream->FUN_006f4990(&n, 4)->good())
        return 0;
    if (n && !write_elements(stream, field_6c.field_4, n))
        return 0;
    if (!stream->FUN_006f4990(&field_80, 4)->good())
        return 0;
    if (!stream->FUN_006f4990(field_84, sizeof field_84)->good())
        return 0;
    if (!stream->FUN_006f4990(&field_90, 1)->good())
        return 0;
    if (!stream->FUN_006f4990(&field_24, 4)->good())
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
void Class_0073af5c::FUN_00604010()
{
    int level = 0;
    for (Class_0073af84 *node = &field_5d8; node; node = node->field_24) {
        if (node->field_28 & NODE_OPENS)
            level++;
        level -= node->field_28 & NODE_LEVELS;
        if (level == 0) {
            for (int i = 0; i < (int)node->field_14; i++) {
                node->field_4[i >> 2].field_0[0][i & 3] -= 0.5f;
                node->field_4[i >> 2].field_0[1][i & 3] -= 0.5f;
            }
            for (int spot = 0; spot < 4; spot++) {
                if ((node->field_28 & NODE_SPOT(spot))
                    && field_1e0[spot + 4].field_0[0] != NO_PLACE) {
                    field_1e0[spot + 4].field_0[0] -= 0x80;
                    field_1e0[spot + 4].field_0[1] -= 0x80;
                }
            }
        } else if (level == 1) {
            move_by_half(node->field_84);
            for (int i = 0; i < node->field_58.field_8; i++)
                move_by_half(node->field_58.field_4[i].field_0);
        }
    }
    int i;
    for (i = 0; i < 4; i++)
        move_by_half(field_1c[i]);
    for (i = 0; i < 4; i++)
        move_by_half(field_4c[i].field_0);
    for (i = 0; i < 49; i++) {
        if (i != 4 && i != 5 && i != 6 && i != 7 && field_1e0[i].field_0[0] != NO_PLACE) {
            field_1e0[i].field_0[0] -= 0x80;
            field_1e0[i].field_0[1] -= 0x80;
        }
    }
}

BYTE Class_0073af5c::FUN_00605f20(int)
{
    for (Class_0073af84 *node = &field_5d8; node; node = node->field_24)
        if (node->field_28 & NODE_BARREL)
            return node->field_90;
    return 0;
}

void Class_0073af5c::FUN_00605f50(Type_00605f50 *place, int spot, int direction)
{
    int level = 0;
    for (Class_0073af84 *node = &field_5d8; node; node = node->field_24) {
        if (node->field_28 & NODE_LEVELS)
            level -= node->field_28 & NODE_LEVELS;
        if (node->field_28 & NODE_OPENS)
            level++;
        if (node->field_28 & NODE_SPOT(spot)) {
            if (level == 1) {
                place->field_0 = field_1e0[spot + 4].field_0[0];
                place->field_2 = field_1e0[spot + 4].field_0[1];
                place->field_4 = field_1e0[spot + 4].field_0[2];
                Type_00605f50 turned;
                float x = place->field_0;
                float z = place->field_4;
                turned.field_0 = (short)(int)(sine(direction) * x - cosine(direction) * z);
                turned.field_4 = (short)(int)(sine(direction) * z + cosine(direction) * x);
                place->field_4 = (short)(int)(turned.field_4 + node->field_84[2] * 256.0f);
                place->field_0 = (short)(int)(node->field_84[0] * 256.0f + turned.field_0);
                place->field_2 += (short)(int)(node->field_84[1] * 256.0f);
                short y = place->field_2;
                place->field_2 = -place->field_0;
                place->field_0 = y;
                return;
            }
            place->field_0 = field_1e0[spot + 4].field_0[1];
            place->field_2 = -field_1e0[spot + 4].field_0[0];
            place->field_4 = field_1e0[spot + 4].field_0[2];
            return;
        }
    }
    place->field_0 = place->field_2 = place->field_4 = NO_PLACE;
}

// Left, right, top and bottom, each without its sign
void Class_0073af5c::FUN_006070e0()
{
    float left = 10000.0f, right = -10000.0f, top = 10000.0f, bottom = -10000.0f;
    int level = 0;
    for (Class_0073af84 *node = &field_5d8; node; node = node->field_24) {
        if (node->field_28 & NODE_LEVELS)
            level -= node->field_28 & NODE_LEVELS;
        if (node->field_28 & NODE_OPENS)
            level++;
        if (level == 0) {
            for (int i = 0; i < (int)node->field_14; i++) {
                float x = node->field_4[i >> 2].field_0[0][i & 3];
                float y = node->field_4[i >> 2].field_0[1][i & 3];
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
void Class_0073af5c::FUN_006060e0(const Class_00730aec *object)
{
    BYTE on = object->field_38;
    if (!(on & 0xf))
        return;
    int direction = object->field_2a;
    int x = object->field_24.field_0;
    int y = object->field_24.field_2;
    for (int i = 0; i < 4; i++) {
        if (!(on & 1 << i) || field_1e0[i + 12].field_0[0] == NO_PLACE)
            continue;
        float reach = field_4c[i].field_18 * 256.0f;
        int tunnels = view_layer();
        if (tunnels)
            reach *= 0.5f;
        int beam = (direction - field_4c[i].field_1c - 0x40) & 0xff;
        int at_x = (int)(sine(beam) * reach)
            + (int)(field_4c[i].field_0[1] * DAT_00a69900[direction] * 256.0f)
            + (int)(field_4c[i].field_0[0] * DAT_00a69d00[direction] * 256.0f);
        int at_y = (int)(cosine(beam) * reach)
            + (int)(field_4c[i].field_0[1] * DAT_00a69d00[direction] * 256.0f)
            - (int)(field_4c[i].field_0[0] * DAT_00a69900[direction] * 256.0f);
        if (tunnels)
            FUN_00617aa0(at_x + x, at_y + y, &field_4c[i].field_c, DAT_00750e4c * field_4c[i].field_2c);
        else
            FUN_00617880(at_x + x, at_y + y, &field_4c[i].field_c, DAT_00750e4c * field_4c[i].field_2c);
    }
}

// The omnis (the high four)
void Class_0073af5c::FUN_00606fc0(const Class_00730aec *object)
{
    BYTE on = object->field_38;
    if (!(on & 0xf0))
        return;
    int x = object->field_24.field_0;
    int direction = object->field_2a;
    int y = object->field_24.field_2;
    for (int i = 0; i < 4; i++) {
        if (!(on & 0x10 << i) || field_1e0[i + 16].field_0[0] == NO_PLACE)
            continue;
        float bright = DAT_00750e54 * field_10c[i].field_18;
        FUN_00617880((int)(sine(direction) * field_10c[i].field_0[1] * 256.0f)
                         + (int)(field_10c[i].field_0[0] * DAT_00a69d00[direction] * 256.0f) + x,
                     (int)(field_10c[i].field_0[1] * DAT_00a69d00[direction] * 256.0f)
                         - (int)(sine(direction) * field_10c[i].field_0[0] * 256.0f) + y,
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
__forceinline void put_dots(Class_0073ae70 *texture, const Type_00605270 &shadow, DWORD color)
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
void Class_0073af5c::FUN_00605700(int facing, int sun)
{
    Type_005cff70 light = DAT_009dd048;
    float across = 0.0f;
    Type_006055d0 &shadow = field_384[facing];
    clear(shadow, sun);
    float along = 0.0f;
    // divided once and multiplied: the last bit of each is the original's
    float part;
    switch (facing) {
    case 0:
        along = light.field_0[1] / (light.field_0[2] + 0.5f);
        across = -1.0f / (light.field_0[2] + 0.5f) * light.field_0[0];
        break;
    case 1:
        part = -1.0f / (light.field_0[2] + 0.5f);
        along = light.field_0[0] * part;
        across = light.field_0[1] * part;
        break;
    case 2:
        along = -1.0f / (light.field_0[2] + 0.5f) * light.field_0[1];
        across = light.field_0[0] / (light.field_0[2] + 0.5f);
        break;
    case 3:
        part = 1.0f / (light.field_0[2] + 0.5f);
        along = light.field_0[0] * part;
        across = light.field_0[1] * part;
        break;
    }

    float left = 10000.0f, right = -10000.0f, top = 10000.0f, bottom = -10000.0f;
    int level = 0;
    const Class_0073af84 *node;
    for (node = &field_5d8; node; node = node->field_24) {
        level -= node->field_28 & NODE_LEVELS;
        if (node->field_28 & NODE_OPENS)
            level++;
        if (level == 0) {
            for (int i = 0; i < (int)node->field_14; i++) {
                float x = node->field_4[i >> 2].field_0[2][i & 3] * along
                    + node->field_4[i >> 2].field_0[0][i & 3];
                float y = node->field_4[i >> 2].field_0[2][i & 3] * across
                    + node->field_4[i >> 2].field_0[1][i & 3];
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
        level -= node->field_28 & NODE_LEVELS;
        if (node->field_28 & NODE_OPENS)
            level++;
        if (level == 0) {
            Type_00605700 *corners =
                (Type_00605700 *)FUN_006f32e0(node->field_14 * sizeof(Type_00605700));
            int i;
            for (i = 0; i < (int)node->field_14; i++) {
                corners[i].field_0 = node->field_4[i >> 2].field_0[2][i & 3] * along
                    + node->field_4[i >> 2].field_0[0][i & 3];
                corners[i].field_4 = node->field_4[i >> 2].field_0[2][i & 3] * across
                    + node->field_4[i >> 2].field_0[1][i & 3];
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
            for (i = 0; i < node->field_30.field_8; i++) {
                const Type_00605700 &a = corners[node->field_30.field_4[i].field_0[0]];
                const Type_00605700 &b = corners[node->field_30.field_4[i].field_0[1]];
                const Type_00605700 &c = corners[node->field_30.field_4[i].field_0[2]];
                shadow.field_0.FUN_00605270(a.field_0, a.field_4, b.field_0, b.field_4, c.field_0,
                                            c.field_4);
            }
            FUN_0071e2bc(corners);
        }
    }
    DWORD color = (DWORD)((light.field_0[2] + 0.5f) * DAT_0075168c * 4278190080.0f) & 0xff000000;
    Class_0073ae70 *texture = FUN_005ecb00(32, 32, 1, 0x80, 0);
    put_dots(texture, shadow.field_0, color);
    set_texture(field_374[facing], texture);
}

void Class_0073af5c::FUN_00605bd0()
{
    Type_006055d0 shadow;
    clear(shadow, 0);
    float left = 10000.0f, right = -10000.0f, top = 10000.0f, bottom = -10000.0f;
    int level = 0;
    const Class_0073af84 *node;
    for (node = &field_5d8; node; node = node->field_24) {
        level -= node->field_28 & NODE_LEVELS;
        if (node->field_28 & NODE_OPENS)
            level++;
        if (level == 0) {
            for (int i = 0; i < (int)node->field_14; i++) {
                if (node->field_4[i >> 2].field_0[0][i & 3] < left)
                    left = node->field_4[i >> 2].field_0[0][i & 3];
                if (node->field_4[i >> 2].field_0[0][i & 3] > right)
                    right = node->field_4[i >> 2].field_0[0][i & 3];
                if (node->field_4[i >> 2].field_0[1][i & 3] < top)
                    top = node->field_4[i >> 2].field_0[1][i & 3];
                if (node->field_4[i >> 2].field_0[1][i & 3] > bottom)
                    bottom = node->field_4[i >> 2].field_0[1][i & 3];
            }
        }
    }
    shadow.field_0.field_80 = left;
    shadow.field_0.field_84 = right;
    shadow.field_0.field_88 = top;
    shadow.field_0.field_8c = bottom;
    level = 0;
    for (node = &field_5d8; node; node = node->field_24) {
        level -= node->field_28 & NODE_LEVELS;
        if (node->field_28 & NODE_OPENS)
            level++;
        if (level == 0) {
            for (int i = 0; i < node->field_30.field_8; i++) {
                int a = node->field_30.field_4[i].field_0[0];
                int b = node->field_30.field_4[i].field_0[1];
                int c = node->field_30.field_4[i].field_0[2];
                const Type_00608100 *blocks = node->field_4;
                shadow.field_0.FUN_00605270(
                    blocks[a >> 2].field_0[0][a & 3], blocks[a >> 2].field_0[1][a & 3],
                    blocks[b >> 2].field_0[0][b & 3], blocks[b >> 2].field_0[1][b & 3],
                    blocks[c >> 2].field_0[0][c & 3], blocks[c >> 2].field_0[1][c & 3]);
            }
        }
    }
    set_texture(field_370, FUN_005ecb00(32, 32, 1, 0x80, 0));
    put_dots(field_370, shadow.field_0, 0x40000000);
}

// The dots go from 2 to 30: the outer two each way stay clear
static const float DOTS = 28.0f;

void Type_00605270::FUN_00605270(float x1, float y1, float x2, float y2, float x3, float y3)
{
    float tall = field_8c - field_88;
    float wide = field_84 - field_80;
    FUN_00605350((int)((x1 - field_80) * DOTS / wide) + 2, (int)((y1 - field_88) * DOTS / tall) + 2,
                 (int)((x2 - field_80) * DOTS / wide) + 2, (int)((y2 - field_88) * DOTS / tall) + 2,
                 (int)((x3 - field_80) * DOTS / wide) + 2, (int)((y3 - field_88) * DOTS / tall) + 2);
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

Class_0073ae70 *Class_0073af5c::FUN_006055d0(int facing, int sun, float *left, float *right,
                                             float *top, float *bottom)
{
    if (!field_374[facing] || field_384[facing].field_90 != sun)
        FUN_00605700(facing, sun);
    if (!field_374[facing])
        return 0;
    field_374[facing]->field_4++;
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
void Class_0073af5c::FUN_00607220()
{
    for (int facing = 0; facing < 4; facing++) {
        field_1ac[facing] = 0;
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
                field_1ac[facing] |= 1 << (15 - cell);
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
        DWORD cells = field_1ac[facing];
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
        for (mask = 0xf000; !(mask & field_1ac[facing]); mask >>= 4)
            height++;
        for (mask = 0x8888; !(mask & field_1ac[facing]); mask >>= 1)
            width++;
        field_1ac[facing] = (((across << 2 | down) << 2 | height) << 2 | width) << 24
                            | field_1ac[facing] & 0xffff;
    }
    FUN_006070e0();
}
