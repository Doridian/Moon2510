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
#include "../port/render/models.h"

// The sine and cosine of a direction, 256 a turn (draw's and the
// renderers' too)
inline float cosine(int direction) { return g_cosines[direction]; }
inline float sine(int direction) { return g_sines[direction]; }

// The spot lights' strength on the terrain, and the omni lights'
extern "C" float g_graph_mesh_light_mul;
extern "C" float g_graph_mesh_omni_mul;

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

ARRAY_DESTRUCTOR(FourVerticesArray, destruct)
ARRAY_DESTRUCTOR(MeshFaceArray, destruct)
ARRAY_DESTRUCTOR(MeshVectorArray, destruct)
ARRAY_DELETE(FourVerticesArray, deleting_destructor)
ARRAY_DELETE(MeshFaceArray, deleting_destructor)
ARRAY_DELETE(MeshVectorArray, deleting_destructor)
ARRAY_DELETE(MatrixArray, deleting_destructor)

void MatrixArray::set_size_called(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

void FourVerticesArray::set_size(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

// --- made, let go of, written ------------------------------------------------

CountedVerticesArray *CountedVerticesArray::construct()
{
    array_construct(this);
    vertex_count = 0;
    set_vftable(this, &vftable);
    return this;
}

inline void MeshNode::construct()
{
    array_construct(this);
    vertices = 0;
    next = 0;
    node_flags = 0;
    texture = 0;
    set_vftable(&faces, &MeshFaceArray::vftable);
    array_construct(&faces);
    set_vftable(&scales, &MeshVectorArray::vftable);
    array_construct(&scales);
    set_vftable(&translations, &MeshVectorArray::vftable);
    array_construct(&translations);
    set_vftable(&rotations, &MatrixArray::vftable);
    array_construct(&rotations);
    animation = 0;
    set_vftable(this, &vftable);
}

MeshNode *MeshNode::construct_called()
{
    construct();
    return this;
}

MeshNode *MeshNode::own_deleting_destructor(unsigned flags)
{
    render::forget_node(this);
    set_vftable(this, &vftable);
    if (next)
        next->deleting_destructor(1);
    array_destruct(&rotations);
    array_destruct(&translations);
    array_destruct(&scales);
    array_destruct(&faces);
    if (texture)
        texture->release_reference();
    array_destruct((FourVerticesArray *)this);
    if (flags & 1)
        deallocate(this);
    return this;
}

GeometryMesh *GeometryMesh::construct()
{
    Mesh::construct();
    shadow_from_above = 0;
    int i;
    for (i = 0; i < 4; i++)
        sun_shadow_textures[i] = 0;
    for (i = 0; i < 4; i++)
        sun_shadows[i].sun_place = 0;
    first_node.construct();
    set_vftable(this, &vftable);
    return this;
}

GeometryMesh *GeometryMesh::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    MeshNode *node = &first_node;
    render::forget_node(node);
    set_vftable(node, &MeshNode::vftable);
    if (node->next)
        node->next->deleting_destructor(1);
    array_destruct(&node->rotations);
    array_destruct(&node->translations);
    node->scales.destruct();
    node->faces.destruct();
    if (node->texture)
        node->texture->release_reference();
    node->FourVerticesArray::destruct();
    Texture **shadow = &sun_shadow_textures[4];
    for (int i = 4; i; i--) {
        shadow--;
        if (*shadow)
            (*shadow)->release_reference();
    }
    if (shadow_from_above)
        shadow_from_above->release_reference();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int GeometryMesh::own_write_mesh(Stream *stream)
{
    if (!Mesh::write_mesh(stream))
        return 0;
    if (!stream->write(&closed_levels, 4)->good())
        return 0;
    return first_node.write(stream) != 0;
}

template <class T>
inline bool write_elements(Stream *stream, const T *elements, int count)
{
    const void *data = elements;
    unsigned size = count * sizeof(T);
    return stream->write(data, size)->good();
}

inline bool MeshNode::write_vertices(Stream *stream)
{
    if (!stream->write(&vertices, 4)->good())
        return false;
    int blocks = count;
    if (!stream->write(&blocks, 4)->good())
        return false;
    return write_elements(stream, elements, blocks);
}

// A node and the ones after it written, as they're read
int MeshNode::write(Stream *stream)
{
    if (!write_vertices(stream))
        return 0;
    if (!stream->write(&node_flags, 4)->good())
        return 0;
    const char *name = texture->name();
    int n = strlen(name);
    if (!stream->write(&n, 4)->good())
        return 0;
    if (!stream->write(name, n)->good())
        return 0;
    n = faces.count;
    if (!stream->write(&n, 4)->good())
        return 0;
    if (n && !write_elements(stream, faces.elements, n))
        return 0;
    n = scales.count;
    if (!stream->write(&n, 4)->good())
        return 0;
    if (n && !write_elements(stream, scales.elements, n))
        return 0;
    n = translations.count;
    if (!stream->write(&n, 4)->good())
        return 0;
    if (n && !write_elements(stream, translations.elements, n))
        return 0;
    n = rotations.count;
    if (!stream->write(&n, 4)->good())
        return 0;
    if (n && !write_elements(stream, rotations.elements, n))
        return 0;
    if (!stream->write(&animation, 4)->good())
        return 0;
    if (!stream->write(position, sizeof position)->good())
        return 0;
    if (!stream->write(&barrel_angle, 1)->good())
        return 0;
    if (!stream->write(&next, 4)->good())
        return 0;
    if (next && !next->write(stream))
        return 0;
    return 1;
}

// --- turned ------------------------------------------------------------------

#define NODE_LEVELS 0xff
#define NODE_BARREL 0x200
#define NODE_OPENS 0x800
#define NODE_SPOT(n) (0x1000 << (n))
#define NO_PLACE ((short)0x8000)

inline void move_by_half(float *at)
{
    at[0] -= 0.5f;
    at[1] -= 0.5f;
}

// The top level's vertices and the second's positions moved half a tile up
// and left, and with them the spot lights and the slots; the second level's
// spots stay with their node. Slots 5 to 8 are the spots' own.
void GeometryMesh::centre_origin()
{
    int level = 0;
    for (MeshNode *node = &first_node; node; node = node->next) {
        if (node->node_flags & NODE_OPENS)
            level++;
        level -= node->node_flags & NODE_LEVELS;
        if (level == 0) {
            for (int i = 0; i < (int)node->vertices; i++) {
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
            move_by_half(node->position);
            for (int i = 0; i < node->translations.count; i++)
                move_by_half(node->translations.elements[i].numbers);
        }
    }
    int i;
    for (i = 0; i < 4; i++)
        move_by_half(points_of_slots[i]);
    for (i = 0; i < 4; i++)
        move_by_half(spot_lights[i].point);
    for (i = 0; i < 49; i++) {
        if (i != 4 && i != 5 && i != 6 && i != 7 && mesh_slots[i].point[0] != NO_PLACE) {
            mesh_slots[i].point[0] -= 0x80;
            mesh_slots[i].point[1] -= 0x80;
        }
    }
}

BYTE GeometryMesh::barrel_angle(int)
{
    for (MeshNode *node = &first_node; node; node = node->next)
        if (node->node_flags & NODE_BARREL)
            return node->barrel_angle;
    return 0;
}

void GeometryMesh::spot_light_place(ShortPlace *place, int spot, int direction)
{
    int level = 0;
    for (MeshNode *node = &first_node; node; node = node->next) {
        if (node->node_flags & NODE_LEVELS)
            level -= node->node_flags & NODE_LEVELS;
        if (node->node_flags & NODE_OPENS)
            level++;
        if (node->node_flags & NODE_SPOT(spot)) {
            if (level == 1) {
                place->x = mesh_slots[spot + 4].point[0];
                place->y = mesh_slots[spot + 4].point[1];
                place->z = mesh_slots[spot + 4].point[2];
                ShortPlace turned;
                float x = place->x;
                float z = place->z;
                turned.x = (short)(int)(cosine(direction) * x - sine(direction) * z);
                turned.z = (short)(int)(cosine(direction) * z + sine(direction) * x);
                place->z = (short)(int)(turned.z + node->position[2] * 256.0f);
                place->x = (short)(int)(node->position[0] * 256.0f + turned.x);
                place->y += (short)(int)(node->position[1] * 256.0f);
                short y = place->y;
                place->y = -place->x;
                place->x = y;
                return;
            }
            place->x = mesh_slots[spot + 4].point[1];
            place->y = -mesh_slots[spot + 4].point[0];
            place->z = mesh_slots[spot + 4].point[2];
            return;
        }
    }
    place->x = place->y = place->z = NO_PLACE;
}

// Left, right, top and bottom, each without its sign
void GeometryMesh::find_top_extent()
{
    float left = 10000.0f, right = -10000.0f, top = 10000.0f, bottom = -10000.0f;
    int level = 0;
    for (MeshNode *node = &first_node; node; node = node->next) {
        if (node->node_flags & NODE_LEVELS)
            level -= node->node_flags & NODE_LEVELS;
        if (node->node_flags & NODE_OPENS)
            level++;
        if (level == 0) {
            for (int i = 0; i < (int)node->vertices; i++) {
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
    top_extent[0] = (WORD)fabs(bottom * 256.0f);
    top_extent[1] = (WORD)fabs(top * 256.0f);
    top_extent[2] = (WORD)fabs(right * 256.0f);
    top_extent[3] = (WORD)fabs(left * 256.0f);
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
        float reach = spot_lights[i].reach * 256.0f;
        int tunnels = view_layer();
        if (tunnels)
            reach *= 0.5f;
        int beam = (direction - spot_lights[i].direction - 0x40) & 0xff;
        int at_x = (int)(cosine(beam) * reach)
            + (int)(spot_lights[i].point[1] * g_cosines[direction] * 256.0f)
            + (int)(spot_lights[i].point[0] * g_sines[direction] * 256.0f);
        int at_y = (int)(sine(beam) * reach)
            + (int)(spot_lights[i].point[1] * g_sines[direction] * 256.0f)
            - (int)(spot_lights[i].point[0] * g_cosines[direction] * 256.0f);
        if (tunnels)
            add_tunnel_light(at_x + x, at_y + y, &spot_lights[i].colour, g_graph_mesh_light_mul
                             * spot_lights[i].strength);
        else
            add_ground_light(at_x + x, at_y + y, &spot_lights[i].colour, g_graph_mesh_light_mul
                             * spot_lights[i].strength);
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
        float bright = g_graph_mesh_omni_mul * omni_lights[i].brightness;
        add_ground_light((int)(cosine(direction) * omni_lights[i].point[1] * 256.0f)
                         + (int)(omni_lights[i].point[0] * g_sines[direction] * 256.0f) + x,
                         (int)(omni_lights[i].point[1] * g_sines[direction] * 256.0f)
                         - (int)(cosine(direction) * omni_lights[i].point[0] * 256.0f) + y,
                         &omni_lights[i].colour, bright);
    }
}

// --- the shadows -------------------------------------------------------------

extern "C" float g_shadow_intensity;    // Graph.ShadowIntensity

inline void clear(SunShadow &shadow, int sun)
{
    memset(shadow.picture.lines, 0, sizeof shadow.picture.lines);
    shadow.sun_place = sun;
}

// Its dots in a texture of their size, this colour or nothing. Turned
// left to right; the two at each edge stay empty.
inline void put_dots(Texture *texture, const ShadowPicture &shadow, DWORD color)
{
    texture->writers++;
    DWORD *pixels = image(texture, 0, 0, 0)->pixels;
    for (int y = 2; y < 30; y++) {
        pixels[y * 32 + 31] = 0;
        pixels[y * 32 + 30] = 0;
        pixels[y * 32] = 0;
        pixels[y * 32 + 1] = 0;
        for (int x = 2; x < 30; x++) {
            if (shadow.lines[y] & 1 << x)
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
    if (--texture->writers == 0)
        image(texture, 0, 0, 0)->forget_upload();
}

// A corner of a shadow
struct ShadowCorner {
    float x;                            // x
    float y;                            // y
};

// The mesh's vertices moved along the sun's light to the ground, for each of
// the ways it can face. The sun counts as 0.5 higher than it is, so that a low
// one's shadow stays short; the higher it is, the more the shadow covers.
void GeometryMesh::draw_shadow(int facing, int sun)
{
    SunDirection light = g_sun_vector;
    float across = 0.0f;
    SunShadow &shadow = sun_shadows[facing];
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
    for (node = &first_node; node; node = node->next) {
        level -= node->node_flags & NODE_LEVELS;
        if (node->node_flags & NODE_OPENS)
            level++;
        if (level == 0) {
            for (int i = 0; i < (int)node->vertices; i++) {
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
    for (node = &first_node; node; node = node->next) {
        level -= node->node_flags & NODE_LEVELS;
        if (node->node_flags & NODE_OPENS)
            level++;
        if (level == 0) {
            ShadowCorner *corners =
                (ShadowCorner *)allocate_cleared(node->vertices * sizeof(ShadowCorner));
            int i;
            for (i = 0; i < (int)node->vertices; i++) {
                corners[i].x = node->elements[i >> 2].positions[2][i & 3] * along
                    + node->elements[i >> 2].positions[0][i & 3];
                corners[i].y = node->elements[i >> 2].positions[2][i & 3] * across
                    + node->elements[i >> 2].positions[1][i & 3];
                if (corners[i].x < left)
                    left = corners[i].x;
                if (corners[i].x > right)
                    right = corners[i].x;
                if (corners[i].y < top)
                    top = corners[i].y;
                if (corners[i].y > bottom)
                    bottom = corners[i].y;
            }
            shadow.picture.left = left;
            shadow.picture.right = right;
            shadow.picture.top = top;
            shadow.picture.bottom = bottom;
            for (i = 0; i < node->faces.count; i++) {
                const ShadowCorner &a = corners[node->faces.elements[i].vertices[0]];
                const ShadowCorner &b = corners[node->faces.elements[i].vertices[1]];
                const ShadowCorner &c = corners[node->faces.elements[i].vertices[2]];
                shadow.picture.add_triangle(a.x, a.y, b.x, b.y, c.x,
                                            c.y);
            }
            deallocate(corners);
        }
    }
    DWORD color = (DWORD)((light.direction[2] + 0.5f) * g_shadow_intensity * 4278190080.0f) & 0xff000000;
    Texture *texture = make_texture(32, 32, 1, 0x80, 0);
    put_dots(texture, shadow.picture, color);
    set_texture(sun_shadow_textures[facing], texture);
}

void GeometryMesh::make_shadow_from_above()
{
    SunShadow shadow;
    clear(shadow, 0);
    float left = 10000.0f, right = -10000.0f, top = 10000.0f, bottom = -10000.0f;
    int level = 0;
    const MeshNode *node;
    for (node = &first_node; node; node = node->next) {
        level -= node->node_flags & NODE_LEVELS;
        if (node->node_flags & NODE_OPENS)
            level++;
        if (level == 0) {
            for (int i = 0; i < (int)node->vertices; i++) {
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
    shadow.picture.left = left;
    shadow.picture.right = right;
    shadow.picture.top = top;
    shadow.picture.bottom = bottom;
    level = 0;
    for (node = &first_node; node; node = node->next) {
        level -= node->node_flags & NODE_LEVELS;
        if (node->node_flags & NODE_OPENS)
            level++;
        if (level == 0) {
            for (int i = 0; i < node->faces.count; i++) {
                int a = node->faces.elements[i].vertices[0];
                int b = node->faces.elements[i].vertices[1];
                int c = node->faces.elements[i].vertices[2];
                const FourVertices *blocks = node->elements;
                shadow.picture.add_triangle(
                    blocks[a >> 2].positions[0][a & 3], blocks[a >> 2].positions[1][a & 3],
                    blocks[b >> 2].positions[0][b & 3], blocks[b >> 2].positions[1][b & 3],
                    blocks[c >> 2].positions[0][c & 3], blocks[c >> 2].positions[1][c & 3]);
            }
        }
    }
    set_texture(shadow_from_above, make_texture(32, 32, 1, 0x80, 0));
    put_dots(shadow_from_above, shadow.picture, 0x40000000);
}

// The dots go from 2 to 30: the outer two each way stay clear. A flat mesh has no width
// or no height: 0 / 0, whose lower half as 64 bits is 0, dot 2 (docs/PORT.md, "Numbers")
static const float DOTS = 28.0f;

void ShadowPicture::add_triangle(float x1, float y1, float x2, float y2, float x3, float y3)
{
    KeptFloat tall = bottom - top;
    float wide = right - left;
    add_dots_triangle((int)(__int64)((x1 - left) * DOTS / wide) + 2, (int)(__int64)((y1 - top) * DOTS / tall) + 2,
                      (int)(__int64)((x2 - left) * DOTS / wide) + 2, (int)(__int64)((y2 - top) * DOTS / tall) + 2,
                      (int)(__int64)((x3 - left) * DOTS / wide) + 2, (int)(__int64)((y3 - top) * DOTS / tall) + 2);
}

// A line's dots from one to the other, whichever way round
inline void set_dots(DWORD &line, int from, int to)
{
    if (from <= to) {
        for (int x = from; x <= to; x++)
            line |= 1 << x;
    } else {
        for (int x = from; x >= to; x--)
            line |= 1 << x;
    }
}

inline void swap_points(int &x1, int &y1, int &x2, int &y2)
{
    int t = x1;
    x1 = x2;
    x2 = t;
    t = y1;
    y1 = y2;
    y2 = t;
}

// Sorted from the top down, then row by row: both ends of a row go along the
// edges by whole dots, and what is between them is set
void ShadowPicture::add_dots_triangle(int x1, int y1, int x2, int y2, int x3, int y3)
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
    set_dots(lines[y1], from, to);
    int y;
    for (y = y1 + 1; y <= last; y++) {
        for (error13 += dx13; error13 >= dy13; error13 -= dy13)
            from += step13;
        for (error12 += dx12; error12 >= dy12; error12 -= dy12)
            to += step12;
        set_dots(lines[y], from, to);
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
        set_dots(lines[y], from, to);
    }
}

Texture *GeometryMesh::sun_shadow(int facing, int sun, float *left, float *right,
                                  float *top, float *bottom)
{
    if (!sun_shadow_textures[facing] || sun_shadows[facing].sun_place != sun)
        draw_shadow(facing, sun);
    if (!sun_shadow_textures[facing])
        return 0;
    sun_shadow_textures[facing]->references++;
    *left = sun_shadows[facing].picture.left;
    *right = sun_shadows[facing].picture.right;
    *top = sun_shadows[facing].picture.top;
    *bottom = sun_shadows[facing].picture.bottom;
    return sun_shadow_textures[facing];
}

// --- the footprint -----------------------------------------------------------

// The footprint and its cells' flags turned to each of the four facings, for
// what places the mesh on the map. A flag is a side of the cell's, so they
// turn too. The top byte of field_1ac: two bits each for the corner the
// cells are counted from (0 or 3, across and down) and for the footprint's
// middle.
void GeometryMesh::turn_footprint()
{
    for (int facing = 0; facing < 4; facing++) {
        turned_footprints[facing] = 0;
        turned_cell_flags[facing].cells = 0;
        int i = 0;
        for (int bit = 15; bit > -1; i++, bit--) {
            int cell, side8, side4, side2, side1;
            switch (facing) {
            case 0:
                cell = i / 4 + (3 - i % 4) * 4;
                side1 = cell_flags[i] & 2;
                side2 = cell_flags[i] & 1;
                side4 = cell_flags[i] & 8;
                side8 = cell_flags[i] & 4;
                break;
            case 1:
                cell = i;
                side1 = cell_flags[i] & 1;
                side2 = cell_flags[i] & 8;
                side4 = cell_flags[i] & 4;
                side8 = cell_flags[i] & 2;
                break;
            case 2:
                cell = i % 4 * 4 - i / 4 + 3;
                side1 = cell_flags[i] & 8;
                side2 = cell_flags[i] & 4;
                side4 = cell_flags[i] & 2;
                side8 = cell_flags[i] & 1;
                break;
            case 3:
                cell = 15 - i / 4 * 4 - i % 4;
                side1 = cell_flags[i] & 4;
                side2 = cell_flags[i] & 2;
                side4 = cell_flags[i] & 1;
                side8 = cell_flags[i] & 8;
                break;
            default:
                cell = 0;
                side8 = side4 = side2 = side1 = 0;
                break;
            }
            if (footprint & 1 << bit) {
                turned_footprints[facing] |= 1 << (15 - cell);
                turned_cell_flags[facing].cells |= (unsigned __int64)((side8 ? 8 : 0) + (side4 ? 4 : 0)
                                                                      + (side2 ? 2 : 0) + (side1 ? 1 : 0))
                                             << (15 - cell) * 4;
            } else {
                turned_cell_flags[facing].cells |= (unsigned __int64)15 << (15 - cell) * 4;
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
    find_top_extent();
}
