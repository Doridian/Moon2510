// The meshes' vertices put on the screen, with their light, by the processor: the
// original's own code for its OpenGL renderer, which the port's (port/render/renderer.cpp)
// takes as it is. With them what's found by them, the mesh under the mouse, and the
// faces kept for the frame's end.
#include <windows.h>
#include <math.h>
#include "array.h"
#include "globals.h"
#include "liquid.h"
#include "meshflags.h"
#include "port.h"
#include "projection.h"
#include "renderer.h"
#include "terrain.h"
#include "view.h"
#include "../port/render/modeldata.h"

extern "C" void set_depth_part(float near_z, float far_z)
{
    g_depth_far = far_z;
    g_depth_near = near_z;
    g_depth_scale = (far_z - near_z) * 1;
    g_depth_offset = near_z;
}

// The faces of a node that face the camera, kept for the frame's end if its texture is
// partly clear: they're drawn over everything else then. 1 if that was all there's to
// do, or if they're left out as the unlit ones are; 0: they're to be drawn now
extern "C" int keep_clear_faces(Texture *texture, const MeshFaceArray *faces, int mask)
{
    int left_out = !g_draws_unlit_faces && (texture->texture_flags & TEXTURE_IS_UNLIT);
    if (!left_out && !(texture->texture_flags & TEXTURE_HAS_ALPHA))
        return 0;
    g_triangles_asked += faces->count;
    if (left_out)
        return 1;
    for (int i = 0; i < faces->count; i++) {
        const MeshFace *face = &faces->elements[i];
        if (!(mask & face->face_flags))
            continue;
        const ScreenVertex *a = &g_drawn_vertices.elements[face->vertices[0]];
        const ScreenVertex *b = &g_drawn_vertices.elements[face->vertices[1]];
        const ScreenVertex *c = &g_drawn_vertices.elements[face->vertices[2]];
        if ((c->screen_point.y() - b->screen_point.y()) * (b->screen_point.x() - a->screen_point.x())
                < (b->screen_point.y() - a->screen_point.y()) * (c->screen_point.x() - b->screen_point.x())
            || a->is_off_screen || b->is_off_screen || c->is_off_screen)
            continue;
        if (g_kept_face_count >= MOST_KEPT_FACES)
            break;
        ScreenVertex *kept = &g_kept_vertices.elements[g_kept_face_count * 3];
        kept[0] = *a;
        kept[1] = *b;
        kept[2] = *c;
        KeptLook *look = &g_kept_looks.elements[g_kept_face_count];
        Texture *old = look->texture;
        look->texture = texture;
        texture->references++;
        if (old)
            old->release_reference();
        look->image_index = g_texture_image_index;
        g_kept_face_count++;
    }
    return 1;
}

extern "C" int is_mouse_on_faces(const MeshFaceArray *faces)
{
    int count = faces->count;
    for (int i = 0; i < count; i++) {
        const MeshFace *face = &faces->elements[i];
        const ScreenVertex *a = &g_drawn_vertices.elements[face->vertices[0]];
        if (a->is_off_screen)
            continue;
        const ScreenVertex *b = &g_drawn_vertices.elements[face->vertices[1]];
        if (b->is_off_screen)
            continue;
        const ScreenVertex *c = &g_drawn_vertices.elements[face->vertices[2]];
        if (c->is_off_screen)
            continue;
        float ax = a->screen_point.x(), ay = a->screen_point.y();
        float bx = b->screen_point.x(), by = b->screen_point.y();
        float cx = c->screen_point.x(), cy = c->screen_point.y();
        float x = g_mouse_screen_x, y = g_mouse_screen_y;
        if ((cy - by) * (bx - ax) - (by - ay) * (cx - bx) > 0
            && (by - ay) * (ax - x) - (ay - y) * (bx - ax) > 0
            && (cy - by) * (bx - x) - (by - y) * (cx - bx) > 0
            && (ay - cy) * (cx - x) - (cy - y) * (ax - cx) > 0)
            return 1;
    }
    return 0;
}

extern "C" void map_texture_from_above(const MeshNode *node, float u, float u_scale, float v,
                                       float v_scale)
{
    float uo = u, uso = u_scale, vo = v, vso = v_scale;
    float su = uso * g_texture_scale;
    float sv = vso * g_texture_scale;
    float ou = uo * g_texture_scale;
    float ov = vo * g_texture_scale;
    for (int i = 0; i < (int)node->vertices; i++) {
        g_drawn_vertices.elements[i].texture_coordinates[0] = node->elements[i >> 2].x(i & 3) * su + ou;
        g_drawn_vertices.elements[i].texture_coordinates[1] = node->elements[i >> 2].y(i & 3) * sv + ov;
    }
}

// --- the transforms ----------------------------------------------------------

extern "C" AxisMatrix g_node_to_map;            // the node's to the map
extern "C" int g_texture_clock;                 // the clock the textures move by
extern float moon_texture_part;                 // and how far it's behind (port/runtime/)
#define TEXTURE_STEPS ((g_texture_clock & 0x3f) + moon_texture_part)

// The sun's colour (its direction is g_sun_vector), and the light where it
// doesn't reach
extern "C" float g_sun_colour[3];
extern "C" float g_ambient_light[3];
extern "C" float g_unlit_brightness;            // 1: how bright textures of TEXTURE_IS_UNLIT are

// The cells near a node: how many a row, and the first one's place
extern "C" CellLookArray *g_near_cell_looks;
extern "C" int g_corners_in_row;
extern "C" int g_shown_corners_left;
extern "C" int g_shown_corners_top;

// A vertex on the screen, and whether it's off it: by 200 pixels, or its
// depth outside near to 1. The camera never leans to a side, so x across
// doesn't need z.
#define PROJECT_UP(v, x, y, z, kept_up, KEEP) \
    kept_up up = g_map_to_camera.rows[0][1] * x + g_map_to_camera.rows[1][1] * y \
        + g_map_to_camera.rows[2][1] * z + g_map_to_camera.rows[3][1]; \
    float depth = g_map_to_camera.rows[0][2] * x + g_map_to_camera.rows[1][2] * y \
        + g_map_to_camera.rows[2][2] * z + g_map_to_camera.rows[3][2]; \
    double scale = KEEP(g_tile_pixels / depth); \
    v->screen_point.parts[0] = (g_map_to_camera.rows[0][0] * x + g_map_to_camera.rows[1][0] * y \
        + g_map_to_camera.rows[3][0]) * scale + g_screen_middle_x; \
    v->screen_point.parts[1] = scale * up + g_screen_middle_y; \
    v->screen_point.parts[2] = depth * g_depth_scale + g_depth_offset

// The vertex i of a node on the map: x, y, z. z is what the node has first,
// then the map's. kept: double where the original keeps x and y in the FPU,
// float where it stores them; the screen's height and scale likewise.
#define TO_MAP(v, x, y, z, kept) \
    v->screen_point.parts[0] = node->elements[i >> 2].x(i & 3); \
    v->screen_point.parts[1] = node->elements[i >> 2].y(i & 3); \
    double z = node->elements[i >> 2].positions[2][i & 3]; \
    kept x = (kept)ON_MAP(v, 0, z); \
    kept y = (kept)ON_MAP(v, 1, z); \
    z = ON_MAP(v, 2, z)

#define ON_MAP(v, axis, height) \
    (g_node_to_map.rows[0][axis] * v->screen_point.parts[0] \
     + g_node_to_map.rows[1][axis] * v->screen_point.parts[1] \
     + g_node_to_map.rows[2][axis] * height + g_node_to_map.rows[3][axis])

// The sun's light on the vertex i of a node: its normal, turned as the node is
#define SUN(v) \
    ScreenPoint normal, turned;   \
    normal.parts[0] = node->elements[i >> 2].normals[0][i & 3];   \
    normal.parts[1] = node->elements[i >> 2].normals[1][i & 3];   \
    normal.parts[2] = node->elements[i >> 2].normals[2][i & 3];   \
    turned.parts[0] = TURNED(normal, 0);   \
    turned.parts[1] = TURNED(normal, 1);   \
    turned.parts[2] = TURNED(normal, 2);   \
    v->sun_light = turned.parts[0] * g_sun_vector.direction[0] + turned.parts[1] * g_sun_vector.direction[1] \
        + turned.parts[2] * g_sun_vector.direction[2]

#define TURNED(normal, axis) \
    (normal.parts[0] * g_node_to_map.rows[0][axis] + normal.parts[1] * g_node_to_map.rows[1][axis]         \
     + normal.parts[2] * g_node_to_map.rows[2][axis])

#define CLIP(v, near_depth) \
    if (v->screen_point.parts[0] < -200.0f || v->screen_point.parts[1] < -200.0f \
        || g_screen_width_float + 200.0f < v->screen_point.parts[0] \
        || g_screen_height_float + 200.0f < v->screen_point.parts[1] || depth > 1.0f || depth < near_depth) \
        v->is_off_screen = 1; \
    else \
        v->is_off_screen = 0

// A texture whose image moves: by a quarter each 8 ticks, and by a 64th
#define MOVE_U \
    KeptFloat quarters = (g_texture_clock >> 3 & 3) * g_texture_scale * 0.25f; \
    KeptFloat steps = TEXTURE_STEPS * g_texture_scale * 0.015625f

#define TEXTURE(v) \
    { \
        KeptFloat u = node->elements[i >> 2].u[i & 3];   \
        v->texture_coordinates[1] = node->elements[i >> 2].texture_v[i & 3]; \
        if (flags & TEXTURE_MOVES_BY_QUARTERS) \
            u += quarters; \
        if (flags & TEXTURE_MOVES) \
            u += steps; \
        v->texture_coordinates[0] = u; \
    }

// The nearest whole number, by the FPU (the original's code has it inline)
inline int nearest(float value)
{
    int whole;
    int *at = &whole;
    *at = moon_fistp(value);
    return whole;
}

// How much fog there is at a place on the map, from the cells it's between, taken
// as the lights' transform takes their brightness
static float map_fog(float x, float y)
{
    int column = nearest(x - 0.5f);
    int row = nearest(y - 0.5f);
    int at = (row - g_shown_corners_top) * g_corners_in_row - g_shown_corners_left + column;
    if (at >= g_near_cell_looks->count)
        at = g_near_cell_looks->count - 1;
    if (at < 0)
        at = 0;
    const CellLook *cells = g_near_cell_looks->elements;
    float across = x - column, down = y - row;
    switch (cells[at].alike_sides) {
    case 1:
        return (1.0f - down) * cells[at].fog + down * cells[at + g_corners_in_row].fog;
    case 2:
        return (1.0f - across) * cells[at].fog + across * cells[at + 1].fog;
    case 3:
        return cells[at].fog;
    }
    return (1.0f - down) * ((1.0f - across) * cells[at].fog + across * cells[at + 1].fog)
        + down
        * ((1.0f - across) * cells[at + g_corners_in_row].fog + across
           * cells[at + g_corners_in_row + 1].fog);
}

extern "C" int project_node_sun_alone(const MeshNode *node)
{
    int count = node->vertices;
    MOVE_U;
    int i;
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        TO_MAP(v, x, y, z, double);
        PROJECT_UP(v, x, y, z, float, rounded);
        CLIP(v, 0.001f);
        SET_FOG(v, NO_FOG);
        SET_ALPHA(v, g_colour_scale);
        v->map_brightness = g_colour_scale;
    }
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        SUN(v);
        if (v->sun_light < 0.0f)
            v->sun_light = 0;
        BYTE flags = (BYTE)node->texture->texture_flags;
        if (flags & TEXTURE_IS_UNLIT) {
            v->colour.parts[0] = v->colour.parts[1] = v->colour.parts[2]
                = g_colour_scale * g_unlit_brightness;
        } else {
            float red = g_sun_colour[0] * v->sun_light + g_ambient_light[0];
            float green = g_sun_colour[1] * v->sun_light + g_ambient_light[1];
            float blue = g_sun_colour[2] * v->sun_light + g_ambient_light[2];
            if (red > 1.0f)
                red = 1.0f;
            if (green > 1.0f)
                green = 1.0f;
            if (blue > 1.0f)
                blue = 1.0f;
            if (red < 0.0f)
                red = 0.0f;
            if (green < 0.0f)
                green = 0.0f;
            if (blue < 0.0f)
                blue = 0.0f;
            v->colour.parts[0] = g_colour_scale * red;
            v->colour.parts[1] = g_colour_scale * green;
            v->colour.parts[2] = blue * g_colour_scale;
        }
        if ((flags & (TEXTURE_HAS_IMAGES | TEXTURE_IS_EMPTY)) == TEXTURE_HAS_IMAGES)
            TEXTURE(v)
    }
    return 1;
}

extern "C" int project_node_one_colour(const MeshNode *node, const Colour *color, float fog)
{
    int count = node->vertices;
    MOVE_U;
    // The node's place, which nothing uses
    int column = nearest(g_node_to_map.rows[3][0]);
    int row = nearest(g_node_to_map.rows[3][1]);
    int i;
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        TO_MAP(v, x, y, z, float);
        PROJECT_UP(v, x, y, z, double, double);
        column = nearest(x - 0.5f);
        row = nearest(y - 0.5f);
        int at = (row - g_shown_corners_top) * g_corners_in_row - g_shown_corners_left + column;
        if (at >= g_near_cell_looks->count)
            at = g_near_cell_looks->count - 1;
        if (at < 0)
            at = 0;
        const CellLook *cells = g_near_cell_looks->elements;
        switch (cells[at].alike_sides) {
        case 1: {
            KeptFloat part = y - row;
            v->map_brightness = (1.0f - part) * cells[at].brightness + part
                * cells[at + g_corners_in_row].brightness;
            break;
        }
        case 2: {
            KeptFloat part = x - column;
            v->map_brightness = (1.0f - part) * cells[at].brightness + part * cells[at + 1].brightness;
            break;
        }
        case 3: {
            CellLook cell = cells[at];
            v->map_brightness = cell.brightness;
            break;
        }
        default: {
            double across = x - column;
            double along = y - row;
            float rest = rounded(1.0f - across);
            double less = 1.0f - along;
            float along_kept = rounded(along), across_kept = rounded(across);
            double bright = multiplied(along_kept, rest, cells[at + g_corners_in_row].brightness);
            bright += multiplied(less, across_kept, cells[at + 1].brightness);
            bright += multiplied(less, rest, cells[at].brightness);
            bright += multiplied(along_kept, across_kept, cells[at + g_corners_in_row + 1].brightness);
            v->map_brightness = bright;
            break;
        }
        }
        SET_FOG(v, fog > 0.0f ? fog : map_fog(x, y));
        CLIP(v, 0.0f);
    }
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        v->colour.parts[0] = color->red();
        v->colour.parts[1] = color->green();
        v->colour.parts[2] = color->blue();
        v->colour.parts[3] = color->alpha();
        BYTE flags = (BYTE)node->texture->texture_flags;
        TEXTURE(v)
    }
    return 1;
}

// Under the water: the sun's colour and the light where it doesn't reach
extern "C" float g_underwater_sun_colour[3];
extern "C" float g_underwater_ambient_colour[3];
extern "C" float g_node_light_share;    // 0.5: how much of the map's lights a node takes

#define DIM(v) \
    v->map_light[0] *= g_node_light_share; \
    v->map_light[1] *= g_node_light_share; \
    v->map_light[2] *= g_node_light_share

#define ACROSS(v, k, near_part, far_part, far_at) \
    v->map_light[k] = cells[far_at].light.parts[k] * far_part + cells[at].light.parts[k] * near_part

// The vertices of a node: their places on its texture, and the sun's light on
// them; and their colours, the water that high above the node: below it
// they're darker. (In the two transforms' own code, as the original has them.)
#define PLACE_AND_SUN \
    if (flags & TEXTURE_MOVES_BY_QUARTERS) { \
        float moved = (g_texture_clock >> 3 & 3) * g_texture_scale * 0.25f; \
        for (i = 0; i < count; i++) { \
            ScreenVertex *v = &g_drawn_vertices.elements[i]; \
            v->texture_coordinates[1] = node->elements[i >> 2].texture_v[i & 3]; \
            v->texture_coordinates[0] = node->elements[i >> 2].u[i & 3] + moved; \
        } \
    } else if (flags & TEXTURE_MOVES) { \
        float moved = TEXTURE_STEPS * g_texture_scale * 0.015625f; \
        for (i = 0; i < count; i++) { \
            ScreenVertex *v = &g_drawn_vertices.elements[i]; \
            v->texture_coordinates[1] = node->elements[i >> 2].texture_v[i & 3]; \
            v->texture_coordinates[0] = node->elements[i >> 2].u[i & 3] + moved; \
        } \
    } else { \
        for (i = 0; i < count; i++) { \
            ScreenVertex *v = &g_drawn_vertices.elements[i]; \
            v->texture_coordinates[1] = node->elements[i >> 2].texture_v[i & 3]; \
            v->texture_coordinates[0] = node->elements[i >> 2].u[i & 3]; \
        } \
    } \
    for (i = 0; i < count; i++) { \
        ScreenVertex *v = &g_drawn_vertices.elements[i]; \
        WORD same = node->elements[i >> 2].same_normal[i & 3]; \
        if (same == 0xffff) { \
            ScreenPoint normal, turned;   \
            normal.parts[0] = node->elements[i >> 2].normals[0][i & 3];   \
            normal.parts[1] = node->elements[i >> 2].normals[1][i & 3];   \
            normal.parts[2] = node->elements[i >> 2].normals[2][i & 3];   \
            turned.parts[0] = rounded(TURNED(normal, 0));   \
            double across = normal.parts[0] * g_node_to_map.rows[0][1]     \
                + normal.parts[1] * g_node_to_map.rows[1][1];     \
            turned.parts[1] = rounded(across + normal.parts[2] * g_node_to_map.rows[2][1]);       \
            double last = TURNED(normal, 2); \
            double sum = last * g_sun_vector.direction[2] + turned.parts[1] * g_sun_vector.direction[1]; \
            v->sun_light = sum + turned.parts[0] * g_sun_vector.direction[0]; \
            if (v->sun_light < 0.0f) \
                v->sun_light = 0; \
        } else \
            v->sun_light = g_drawn_vertices.elements[same].sun_light; \
    }

#define LIGHT \
    if (flags & TEXTURE_IS_UNLIT) { \
        for (i = 0; i < count; i++) { \
            ScreenVertex *v = &g_drawn_vertices.elements[i]; \
            double bright = v->map_brightness; \
            double below = water - node->elements[i >> 2].positions[2][i & 3]; \
            if (below > 0.0f) { \
                below = (1.0f - below) * g_unlit_brightness; \
                if (below < 0.0f) \
                    below = 0.0f; \
                bright *= below; \
            } else \
                bright *= g_unlit_brightness; \
            v->colour.parts[0] = v->colour.parts[1] = v->colour.parts[2] = bright;          \
        } \
    } else { \
        for (i = 0; i < count; i++) { \
            ScreenVertex *v = &g_drawn_vertices.elements[i]; \
            double bright = v->map_brightness; \
            double below = water - node->elements[i >> 2].positions[2][i & 3]; \
            float red, green; \
            double blue, sum; \
            if (below > 0.0f) { \
                sum = ((g_underwater_sun_colour[0] - g_sun_colour[0]) * below + g_sun_colour[0]) * v->sun_light \
                    + (g_underwater_ambient_colour[0] - g_ambient_light[0]) * below; \
                sum += g_ambient_light[0]; \
                red = rounded(sum + v->map_light[0]); \
                sum = ((g_underwater_sun_colour[1] - g_sun_colour[1]) * below + g_sun_colour[1]) * v->sun_light \
                    + (g_underwater_ambient_colour[1] - g_ambient_light[1]) * below; \
                sum += g_ambient_light[1]; \
                green = rounded(sum + v->map_light[1]); \
                blue = ((g_underwater_sun_colour[2] - g_sun_colour[2]) * below + g_sun_colour[2]) * v->sun_light \
                    + (g_underwater_ambient_colour[2] - g_ambient_light[2]) * below; \
                blue += g_ambient_light[2]; \
                blue += v->map_light[2]; \
                clamp(&red, &green, &blue); \
                v->colour.parts[0] = red * bright;    \
                v->colour.parts[1] = green * bright;    \
                v->colour.parts[2] = blue * bright;    \
            } else { \
                sum = g_sun_colour[0] * v->sun_light + g_ambient_light[0];      \
                red = rounded(sum + v->map_light[0]); \
                sum = g_sun_colour[1] * v->sun_light + g_ambient_light[1];      \
                green = rounded(sum + v->map_light[1]); \
                blue = g_sun_colour[2] * v->sun_light + g_ambient_light[2];      \
                blue += v->map_light[2]; \
                clamp(&red, &green, &blue); \
                v->colour.parts[0] = red * bright;    \
                v->colour.parts[1] = green * bright;    \
                v->colour.parts[2] = blue * bright;    \
            } \
        } \
    }

// The transform with the lights near the node: the sun's, the map's, and
// darker where the node goes under the water
extern "C" int project_node_near_lights(const MeshNode *node)
{
    int count = node->vertices;
    int first = g_corners_in_row * g_shown_corners_top + g_shown_corners_left;
    float left = 10000.0f;
    float right = -10000.0f;
    float top = 10000.0f;
    float bottom = -10000.0f;
    int i;
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        WORD same = node->elements[i >> 2].same_position[i & 3];
        if (same != 0xffff) {
            *v = g_drawn_vertices.elements[same];
            continue;
        }
        v->screen_point.parts[0] = node->elements[i >> 2].x(i & 3);
        v->screen_point.parts[1] = node->elements[i >> 2].y(i & 3);
        double z = node->elements[i >> 2].positions[2][i & 3];
        float x = rounded(ON_MAP(v, 0, z));
        double up_map = g_node_to_map.rows[0][1] * v->screen_point.parts[0] + g_node_to_map.rows[2][1] * z;
        up_map += g_node_to_map.rows[1][1] * v->screen_point.parts[1];
        float y = rounded(up_map + g_node_to_map.rows[3][1]);
        double d = g_node_to_map.rows[0][2] * v->screen_point.parts[0] + g_node_to_map.rows[2][2] * z;
        d += g_node_to_map.rows[1][2] * v->screen_point.parts[1];
        z = d + g_node_to_map.rows[3][2];
        PROJECT_UP(v, x, y, z, double, double);
        int column = nearest(x - 0.5f);
        int row = nearest(y - 0.5f);
        int at = g_corners_in_row * row - first + column;
        if (at >= g_near_cell_looks->count)
            at = g_near_cell_looks->count - 1;
        if (at < 0)
            at = 0;
        const CellLook *cells = g_near_cell_looks->elements;
        switch (cells[at].alike_sides) {
        case 1: {
            double part = y - row;
            double rest = 1.0f - part;
            ACROSS(v, 0, rest, part, at + g_corners_in_row);
            ACROSS(v, 1, rest, part, at + g_corners_in_row);
            ACROSS(v, 2, rest, part, at + g_corners_in_row);
            DIM(v);
            v->map_brightness = part * g_near_cell_looks->elements[at + g_corners_in_row].brightness
                + rest * g_near_cell_looks->elements[at].brightness;
            break;
        }
        case 2: {
            double part = x - column;
            double rest = 1.0f - part;
            ACROSS(v, 0, rest, part, at + 1);
            ACROSS(v, 1, rest, part, at + 1);
            ACROSS(v, 2, rest, part, at + 1);
            DIM(v);
            v->map_brightness = part * g_near_cell_looks->elements[at + 1].brightness
                + rest * g_near_cell_looks->elements[at].brightness;
            break;
        }
        case 3: {
            CellLook cell = cells[at];
            v->map_light[0] = cell.light.parts[0];
            v->map_light[1] = cell.light.parts[1];
            v->map_light[2] = cell.light.parts[2];
            DIM(v);
            v->map_brightness = cell.brightness;
            break;
        }
        default: {
            double across = x - column;
            double along = y - row;
            const CellLook *b = &cells[at + 1];
            const CellLook *c = &cells[at + g_corners_in_row];
            const CellLook *d = &cells[at + g_corners_in_row + 1];
            float rest = rounded(1.0f - across);
            double part[4];
            float along_kept = rounded(along), across_kept = rounded(across);
            part[3] = along_kept * (double)across_kept;
            part[1] = across_kept * (1.0f - along);
            part[2] = along_kept * (double)rest;
            part[0] = rest * (1.0f - along);
            double sum = b->light.parts[0] * part[1] + cells[at].light.parts[0] * part[0];
            sum += d->light.parts[0] * part[3];
            v->map_light[0] = sum + c->light.parts[0] * part[2];
            sum = cells[at].light.parts[1] * part[0] + c->light.parts[1] * part[2];
            sum += d->light.parts[1] * part[3];
            v->map_light[1] = sum + b->light.parts[1] * part[1];
            sum = c->light.parts[2] * part[2] + cells[at].light.parts[2] * part[0];
            sum += d->light.parts[2] * part[3];
            v->map_light[2] = sum + b->light.parts[2] * part[1];
            DIM(v);
            cells = g_near_cell_looks->elements;
            sum = part[2] * cells[at + g_corners_in_row].brightness + part[3] * cells[at + g_corners_in_row + 1].brightness;
            sum += part[0] * cells[at].brightness;
            v->map_brightness = sum + part[1] * cells[at + 1].brightness;
            break;
        }
        }
        SET_FOG(v, map_fog(x, y));
        SET_ALPHA(v, g_colour_scale);
        CLIP(v, 0.001f);
        if (left > v->screen_point.parts[0])
            left = v->screen_point.parts[0];
        else if (right < v->screen_point.parts[0])
            right = v->screen_point.parts[0];
        if (top > v->screen_point.parts[1])
            top = v->screen_point.parts[1];
        else if (bottom < v->screen_point.parts[1])
            bottom = v->screen_point.parts[1];
    }
    BYTE flags = (BYTE)node->texture->texture_flags;
    PLACE_AND_SUN
    // How high the water is above the node
    int column = nearest(g_node_to_map.rows[3][0]);
    int row = nearest(g_node_to_map.rows[3][1]);
    float water = STORED((g_water_height[row][column] & 0x1fff) * 0.00390625f - g_node_to_map.rows[3][2]);
    if (g_camera_records.elements[g_drawn_view_list[g_view_index].camera_index].layer)
        water = -100.0f;
    LIGHT
    return left <= g_mouse_screen_x && g_mouse_screen_x <= right && top <= g_mouse_screen_y
        && g_mouse_screen_y <= bottom;
}

// What project_node_near_lights reads, for the card to do the same (port/render/models.cpp):
// what's the same for all nodes of a view
void moon_model_scene(render::ModelScene *scene)
{
    *scene = {};
    scene->tile_pixels = g_tile_pixels;
    scene->middle[0] = g_screen_middle_x;
    scene->middle[1] = g_screen_middle_y;
    scene->light_share = g_node_light_share;
    scene->depth_scale = g_depth_scale;
    scene->depth_offset = g_depth_offset;
    scene->unlit_brightness = g_unlit_brightness;
    for (int i = 0; i < 3; i++) {
        scene->sun[i] = g_sun_colour[i];
        scene->sun_in_water[i] = g_underwater_sun_colour[i];
        scene->ambient_in_water[i] = g_underwater_ambient_colour[i];
    }
    scene->cell_offset = g_corners_in_row * g_shown_corners_top + g_shown_corners_left;
    scene->cells_in_row = g_corners_in_row;
    scene->cell_count = g_near_cell_looks->count;
}

const render::ModelCell *moon_model_cells()
{
    static_assert(sizeof(render::ModelCell) == sizeof(CellLook), "the shaders read CellLook as it is");
    return (const render::ModelCell *)g_near_cell_looks->elements;
}

// And what's this node's own. The way from its axes to the camera's is one step here, whose
// numbers are small and so exact enough for the card's 32 bits
void moon_model_place(const MeshNode *node, render::ModelPlace *place)
{
    const AxisMatrix &map = g_node_to_map, &camera = g_map_to_camera;
    for (int i = 0; i < 4; i++) {
        double x = map.rows[i][0], y = map.rows[i][1], z = map.rows[i][2], one = i == 3;
        place->across[i] = x * camera.rows[0][0] + y * camera.rows[1][0] + one * camera.rows[3][0];
        place->up[i] = x * camera.rows[0][1] + y * camera.rows[1][1] + z * camera.rows[2][1] + one * camera.rows[3][1];
        double away = x * camera.rows[0][2] + y * camera.rows[1][2] + z * camera.rows[2][2] + one * camera.rows[3][2];
        place->away[i] = rounded(away);
        if (i == 3)
            place->away_rest = away - rounded(away);
        place->map_x[i] = x;
        place->map_y[i] = y;
        if (i < 3) {
            place->sun_direction[i] = x * g_sun_vector.direction[0] + y * g_sun_vector.direction[1]
                + z * g_sun_vector.direction[2];
            place->ambient[i] = g_ambient_light[i];
        }
    }
    place->water = g_camera_records.elements[g_drawn_view_list[g_view_index].camera_index].layer ? -100.0f
        : (g_water_height[nearest(map.rows[3][1])][nearest(map.rows[3][0])] & 0x1fff) * 0.00390625f - map.rows[3][2];
    DWORD flags = node->texture->texture_flags;
    place->u_moved = flags & TEXTURE_MOVES_BY_QUARTERS ? (g_texture_clock >> 3 & 3) * g_texture_scale * 0.25f
        : flags & TEXTURE_MOVES ? TEXTURE_STEPS * g_texture_scale * 0.015625f : 0;
    place->is_unlit = (flags & TEXTURE_IS_UNLIT) != 0;
}

// The same for SSE, whatever the backend: two nodes' worths of code, by how
// many vertices there are. Another compiler built it (this file's first is
// above), which keeps what it computes in the FPU's 53 bits and adds in its
// own order: both are said here, as the last bits are seen. Its places for the
// larger nodes are four at a time, in SSE's single precision, by additions,
// multiplications and one division, all of them exact to the last bit on any
// processor. For those the rest isn't quite the same either: the map's lights
// count whole, nothing is brighter than 255, a vertex as near as 0 is still
// drawn, and there's water in the tunnels.

// A vertex's place in its texture, and how much of the sun is on it
static inline void place_and_sun(const MeshNode *node, int count, int flags)
{
    int i;
    double moved = 0;
    if (flags & TEXTURE_MOVES_BY_QUARTERS)
        moved = (double)(g_texture_scale * 0.25f) * (int)(g_texture_clock >> 3 & 3);
    else if (flags & TEXTURE_MOVES)
        moved = (double)(g_texture_scale * 0.015625f) * TEXTURE_STEPS;
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        const FourVertices &four = node->elements[i >> 2];
        v->texture_coordinates[1] = four.texture_v[i & 3];
        if (flags & (TEXTURE_MOVES_BY_QUARTERS | TEXTURE_MOVES))
            v->texture_coordinates[0] = rounded(four.u[i & 3] + moved);
        else
            v->texture_coordinates[0] = four.u[i & 3];
    }
    const AxisMatrix &to = g_node_to_map;
    for (i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        const FourVertices &four = node->elements[i >> 2];
        WORD same = four.same_normal[i & 3];
        if (same != 0xffff) {
            v->sun_light = g_drawn_vertices.elements[same].sun_light;
            continue;
        }
        double x = four.normals[0][i & 3], y = four.normals[1][i & 3], z = four.normals[2][i & 3];
        double first = added(z * to.rows[2][0], y * to.rows[1][0], x * to.rows[0][0]);
        double second = added(z * to.rows[2][1], y * to.rows[1][1], x * to.rows[0][1]);
        double third = added(z * to.rows[2][2], y * to.rows[1][2], x * to.rows[0][2]);
        double sun = added(second * g_sun_vector.direction[1], third * g_sun_vector.direction[2],
                           first * g_sun_vector.direction[0]);
        v->sun_light = sun < 0.0f ? 0.0f : rounded(sun);
    }
}

// One of a vertex's colours, so deep under the water, or above it: with the
// larger nodes' red the last two are added the other way round
static inline float lit(const ScreenVertex *v, int k, double below, int last_first)
{
    double sum;
    if (below > 0.0f) {
        double more = ((double)g_underwater_ambient_colour[k] - g_ambient_light[k]) * below;
        sum = (double)g_underwater_sun_colour[k] - g_sun_colour[k];
        sum *= below;
        sum += g_sun_colour[k];
        sum *= v->sun_light;
        sum += v->map_light[k];
        if (last_first) {
            sum += more;
            sum += g_ambient_light[k];
        } else {
            sum += g_ambient_light[k];
            sum += more;
        }
    } else {
        sum = (double)v->sun_light * g_sun_colour[k];
        sum += v->map_light[k];
        sum += g_ambient_light[k];
    }
    if (sum > 1.0f)
        sum = 1.0f;
    if (sum < 0.0f)
        sum = 0.0f;
    return rounded(sum * v->map_brightness);
}

static inline void light(const MeshNode *node, int count, int flags, double water,
                         int larger)
{
    for (int i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        double below = water - node->elements[i >> 2].positions[2][i & 3];
        if (flags & TEXTURE_IS_UNLIT) {
            double bright = g_unlit_brightness;
            if (below > 0.0f) {
                bright = (1.0f - below) * g_unlit_brightness;
                if (bright < 0.0f)
                    bright = 0.0f;
            }
            v->colour.parts[0] = v->colour.parts[1] = v->colour.parts[2] =
                rounded(bright * v->map_brightness);
        } else {
            v->colour.parts[0] = lit(v, 0, below, larger);
            v->colour.parts[1] = lit(v, 1, below, 0);
            v->colour.parts[2] = lit(v, 2, below, 0);
        }
    }
}

// How high the water is above the node
static inline double water_above()
{
    int column = nearest(g_node_to_map.rows[3][0]);
    int row = nearest(g_node_to_map.rows[3][1]);
    return (double)(int)(g_water_height[row][column] & 0x1fff) * 0.00390625f - g_node_to_map.rows[3][2];
}

// The map's lights and brightness at a vertex, from the cells it's between:
// dim: only so much of the lights
static inline float weighed(double value, int dim)
{
    float light = rounded(value);
    return dim ? rounded((double)light * g_node_light_share) : light;
}

static inline void between(ScreenVertex *v, const CellLook &near_cell,
                           const CellLook &far_cell, double part, int dim)
{
    double rest = 1.0f - part;
    for (int k = 0; k < 3; k++)
        v->map_light[k] = weighed(near_cell.light.parts[k] * rest + far_cell.light.parts[k] * part, dim);
    v->map_brightness = rounded(near_cell.brightness * rest + far_cell.brightness * part);
}

static inline void among(ScreenVertex *v, const CellLook *cells, double over, double down)
{
    double part[4];
    part[0] = (1.0f - over) * (1.0f - down);
    part[1] = over * (1.0f - down);
    part[2] = down * (1.0f - over);
    part[3] = over * down;
    const CellLook &a = cells[0], &b = cells[1], &c = cells[g_corners_in_row],
                        &d = cells[g_corners_in_row + 1];
    for (int k = 0; k < 3; k++) {
        double sum = added(d.light.parts[k] * part[3], c.light.parts[k] * part[2],
                           b.light.parts[k] * part[1]);
        sum += a.light.parts[k] * part[0];
        v->map_light[k] = weighed(sum, 1);
    }
    double sum = added(d.brightness * part[3], c.brightness * part[2], b.brightness * part[1]);
    sum += a.brightness * part[0];
    v->map_brightness = rounded(sum);
}

// For the larger nodes
static inline void among_whole(ScreenVertex *v, const CellLook *cells, double over,
                               double down)
{
    double part[4];
    part[0] = (1.0f - down) * (1.0f - over);
    part[1] = (1.0f - down) * over;
    part[2] = down * (1.0f - over);
    part[3] = down * over;
    const CellLook &a = cells[0], &b = cells[1], &c = cells[g_corners_in_row],
                        &d = cells[g_corners_in_row + 1];
    for (int k = 0; k < 3; k++) {
        double sum = added(a.light.parts[k] * part[0], c.light.parts[k] * part[2],
                           b.light.parts[k] * part[1]);
        sum += d.light.parts[k] * part[3];
        v->map_light[k] = rounded(sum);
    }
    double sum = added(a.brightness * part[0], c.brightness * part[2], b.brightness * part[1]);
    sum += d.brightness * part[3];
    v->map_brightness = rounded(sum);
}

static inline const CellLook *cells_at(int column, int row)
{
    int at = (row - g_shown_corners_top) * g_corners_in_row + (column - g_shown_corners_left);
    if (at >= g_near_cell_looks->count)
        at = g_near_cell_looks->count - 1;
    if (at < 0)
        at = 0;
    return &g_near_cell_looks->elements[at];
}

#define SPREAD(v, x, y, dim, AMONG) \
    int column = nearest(rounded((x) - 0.5f)); \
    int row = nearest(rounded((y) - 0.5f)); \
    const CellLook *cells = cells_at(column, row);      \
    switch (cells->alike_sides) { \
    case 1: \
        between(v, cells[0], cells[g_corners_in_row], (y) - row, dim); \
        break; \
    case 2: \
        between(v, cells[0], cells[1], (x) - column, dim); \
        break; \
    case 3: \
        v->map_light[0] = weighed(cells->light.parts[0], dim);    \
        v->map_light[1] = weighed(cells->light.parts[1], dim);    \
        v->map_light[2] = weighed(cells->light.parts[2], dim);    \
        v->map_brightness = cells->brightness; \
        break; \
    default: \
        AMONG(v, cells, (x) - column, (y) - row); \
        break; \
    }

// What of the screen the node takes, for the mouse
struct Extent {
    inline Extent() : left(10000.0f), right(-10000.0f), top(10000.0f), bottom(-10000.0f)
    {
    }
    inline void add(float x, float y)
    {
        if (left > x)
            left = x;
        else if (right < x)
            right = x;
        if (top > y)
            top = y;
        else if (bottom < y)
            bottom = y;
    }
    inline int mouse() const
    {
        return left <= g_mouse_screen_x && g_mouse_screen_x <= right && top <= g_mouse_screen_y
            && g_mouse_screen_y <= bottom;
    }

    float left, right, top, bottom;
};

extern "C" int project_large_node_sse(int, const MeshNode *node, int, int);

extern "C" int project_node_near_lights_sse(const MeshNode *node)
{
    int count = node->vertices;
    if (count >= 16)
        return project_large_node_sse(0, node, 0, 0);
    const AxisMatrix &to = g_node_to_map;
    const AxisMatrix &camera = g_map_to_camera;
    Extent extent;
    for (int i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        const FourVertices &four = node->elements[i >> 2];
        WORD same = four.same_position[i & 3];
        if (same != 0xffff) {
            *v = g_drawn_vertices.elements[same];
            continue;
        }
        double across = four.positions[0][i & 3], along = four.positions[1][i & 3];
        double height = four.positions[2][i & 3];
        double x = added(along * to.rows[1][0], across * to.rows[0][0], height * to.rows[2][0]);
        x += to.rows[3][0];
        double y = added(along * to.rows[1][1], across * to.rows[0][1], height * to.rows[2][1]);
        y += to.rows[3][1];
        double z = added(across * to.rows[0][2], along * to.rows[1][2], height * to.rows[2][2]);
        z += to.rows[3][2];
        double depth = added(y * camera.rows[1][2], x * camera.rows[0][2], z * camera.rows[2][2]);
        depth += camera.rows[3][2];
        double scale = g_tile_pixels / depth;
        double right = added(y * camera.rows[1][0], x * camera.rows[0][0], camera.rows[3][0]);
        double up = added(y * camera.rows[1][1], x * camera.rows[0][1], z * camera.rows[2][1]);
        up += camera.rows[3][1];
        v->screen_point.parts[0] = rounded(right * scale + g_screen_middle_x);
        v->screen_point.parts[1] = rounded(scale * up + g_screen_middle_y);
        v->screen_point.parts[2] = rounded(depth * g_depth_scale + g_depth_offset);
        SPREAD(v, x, y, 1, among)
        CLIP(v, 0.001f);
        extent.add(v->screen_point.parts[0], v->screen_point.parts[1]);
    }
    int flags = (BYTE)node->texture->texture_flags;
    place_and_sun(node, count, flags);
    double water = water_above();
    if (g_camera_records.elements[g_drawn_view_list[g_view_index].camera_index].layer)
        water = -100.0f;
    light(node, count, flags, water, 0);
    return extent.mouse();
}

// A row of a matrix's column by a place, as SSE adds it up: each step a float
static inline float column_by(const AxisMatrix &matrix, int axis, float x, float y,
                              float z)
{
    float across = rounded(rounded((double)matrix.rows[0][axis] * x)
                           + (double)rounded((double)matrix.rows[1][axis] * y));
    float up = rounded(rounded((double)matrix.rows[2][axis] * z)
                       + (double)matrix.rows[3][axis]);
    return rounded((double)across + up);
}

extern "C" int project_large_node_sse(int, const MeshNode *node, int, int)
{
    int count = node->vertices;
    Extent extent;
    for (int i = 0; i < count; i++) {
        ScreenVertex *v = &g_drawn_vertices.elements[i];
        const FourVertices &four = node->elements[i >> 2];
        float across = four.positions[0][i & 3], along = four.positions[1][i & 3];
        float height = four.positions[2][i & 3];
        float x = column_by(g_node_to_map, 0, across, along, height);
        float y = column_by(g_node_to_map, 1, across, along, height);
        float z = column_by(g_node_to_map, 2, across, along, height);
        float far_away = column_by(g_map_to_camera, 2, x, y, z);
        float scale = rounded((double)g_tile_pixels / far_away);
        float screen_x = rounded(rounded((double)column_by(g_map_to_camera, 0, x, y, z) * scale)
                                 + (double)g_screen_middle_x);
        float screen_y = rounded(rounded((double)column_by(g_map_to_camera, 1, x, y, z) * scale)
                                 + (double)g_screen_middle_y);
        float depth = rounded((double)far_away * g_depth_scale + g_depth_offset);
        v->screen_point.parts[0] = screen_x;
        v->screen_point.parts[1] = screen_y;
        v->screen_point.parts[2] = depth;
        CLIP(v, 0.0f);
        SPREAD(v, (double)x, (double)y, 0, among_whole)
        if (v->map_brightness > 255.0f)
            v->map_brightness = 255.0f;
        extent.add(screen_x, screen_y);
    }
    int flags = (BYTE)node->texture->texture_flags;
    place_and_sun(node, count, flags);
    light(node, count, flags, water_above(), 1);
    return extent.mouse();
}
