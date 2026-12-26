// A geometry mesh drawn (src/mesh.h): its nodes, each moved and turned as its
// frame says, what's on its spots with them, and its spot lights' beams.
#include <windows.h>
#include <math.h>
#include "scene.h"
#include "meshflags.h"

extern "C" int g_texture_clock;         // the frame, which is the clock the textures move by
extern "C" int g_can_colour_corners;    // whether a triangle's corners have a colour each

extern "C" Texture *g_mesh_snow_texture;    // the snow over the meshes
extern "C" Texture *g_white_flare_texture;  // a flare, white,
extern "C" Texture *g_light_flare_texture;  // and in the light's colour
extern "C" Texture *g_beam_texture;         // a beam as it is,
extern "C" Texture *g_mesh_colour_texture;  // and one for a colour

extern "C" float g_graph_mesh_light_distance;  // how much nearer a flare is than its place
extern "C" float g_graph_mesh_spot_mul;  // how bright a beam is,
extern "C" float g_graph_mesh_spot_flare_mul;  // and a flare
extern "C" float g_unlit_brightness;    // how bright textures that aren't lit are

// A place in a node, on the map
#define TO_MAP(axis, x, y, z)                                                   \
    added((double)(z) * g_node_to_map.rows[2][axis], (double)(y) * g_node_to_map.rows[1][axis],     \
          (double)(x) * g_node_to_map.rows[0][axis], g_node_to_map.rows[3][axis])

// The node moved, in its own axes
static __forceinline void move(float x, float y, float z)
{
    g_node_to_map.rows[3][0] = TO_MAP(0, x, y, z);
    g_node_to_map.rows[3][1] = TO_MAP(1, x, y, z);
    g_node_to_map.rows[3][2] = TO_MAP(2, x, y, z);
}

// The same, added up from x: the last bit differs
static __forceinline void move_from_x(const float *by)
{
    float x = by[0], y = by[1], z = by[2];
#define FROM_ITS_X(axis)                                                         \
    (float)added((double)y * g_node_to_map.rows[1][axis], (double)x * g_node_to_map.rows[0][axis],     \
                 (double)z * g_node_to_map.rows[2][axis], g_node_to_map.rows[3][axis])
    g_node_to_map.rows[3][0] = FROM_ITS_X(0);
    g_node_to_map.rows[3][1] = FROM_ITS_X(1);
    g_node_to_map.rows[3][2] = FROM_ITS_X(2);
#undef FROM_ITS_X
}

// An animation's current frame
static __forceinline unsigned frame_of(const Mesh *mesh, int animation)
{
    return mesh->animation_places >> (24 - animation * 8) & 0xff;
}

// Turned by the angle of what is drawn
static __forceinline void turn_part()
{
    float sine = g_sines[g_view_turn];
    float cosine = g_cosines[g_view_turn];
    for (int axis = 0; axis < 3; axis++) {
        double x = g_node_to_map.rows[0][axis];
        double y = g_node_to_map.rows[1][axis];
        g_node_to_map.rows[0][axis] = x * sine - y * cosine;
        g_node_to_map.rows[1][axis] = x * cosine + y * sine;
    }
}

// Drawn again with the snow that lies on it
static __forceinline void draw_snow(MeshNode *node)
{
    g_map_texture_from_above(node, 0.0f, 1.0f, 0.0f, 1.0f);
    int image = g_texture_image_index;
    g_texture_image_index = g_image_over_view;
    g_draw_faces(g_mesh_snow_texture, &node->faces, FACE_LOOKS_UP);
    g_texture_image_index = image;
}

unsigned __stdcall GeometryMesh::draw(MapObject *object)
{
    unsigned under_mouse = 0;
    MeshNode *node = &first_node;
#ifdef PORT
    MoonMotion motion(this);            // (the frames are shown on their way to these)
#define SHOWN(all, animation, frame) motion.between(all, animation, frame)
#else
#define SHOWN(all, animation, frame) all.elements[frame]
#endif
    if (first_node.translations.count) {
        const MeshVector &moved = SHOWN(first_node.translations, 1, ((BYTE *)&animation_places)[3 - 1]);
        g_node_to_map.rows[3][0] += moved.numbers[0];
        g_node_to_map.rows[3][1] += moved.numbers[1];
        g_node_to_map.rows[3][2] += moved.numbers[2];
        g_node_to_map.rows[3][3] += 1.0f;
    }
    g_texture_clock = frame_of(this, first_node.animation);
#ifdef PORT
    motion.clock(first_node.animation, g_texture_clock);
#endif
    do {
        for (int closed = node->node_flags & NODE_LEVELS_CLOSED; closed; closed--)
            pop_matrix();
        if (node->node_flags & NODE_OPENS_LEVEL) {
            push_matrix();
            if (node->node_flags & NODE_FACES_CAMERA) {
                move(node->position[0], node->position[1], node->position[2]);
                face_camera();
            } else {
                if (node->node_flags & NODE_IS_BARREL) {
                    Matrix matrix;
                    int barrel = -g_barrel_tilt & 0xff;
                    float tilt_sine = g_sines[barrel];
                    rotation(matrix, tilt_sine, g_cosines[barrel], g_sines[0x40],
                             g_cosines[0x40], g_sines[0], g_cosines[0],
                             rounded(-((double)tilt_sine * g_cosines[0x40])),
                             rounded((double)tilt_sine * g_sines[0x40]));
                    no_translation(matrix);
                    g_node_to_map.multiply(&matrix);
                }
                if (node->translations.count) {
                    const MeshVector &moved =
                        SHOWN(node->translations, node->animation, frame_of(this, node->animation));
                    move_from_x(moved.numbers);
                } else {
                    move_from_x(node->position);
                }
                if (node->node_flags & NODE_IS_ROTOR)
                    turn_part();
                if (node->rotations.count)
                    g_node_to_map.multiply(
                        &SHOWN(node->rotations, node->animation, frame_of(this, node->animation)));
            }
            if (node->scales.count) {
                const MeshVector &scale =
                    SHOWN(node->scales, node->animation, frame_of(this, node->animation));
                double x = scale.numbers[0], y = scale.numbers[1], z = scale.numbers[2];
                g_node_to_map.rows[0][0] *= x;
                g_node_to_map.rows[0][1] *= x;
                g_node_to_map.rows[0][2] *= x;
                g_node_to_map.rows[1][0] *= y;
                g_node_to_map.rows[1][1] *= y;
                g_node_to_map.rows[1][2] *= y;
                g_node_to_map.rows[2][0] *= z;
                g_node_to_map.rows[2][1] *= z;
                g_node_to_map.rows[2][2] *= z;
            }
            g_texture_clock = frame_of(this, node->animation);
#ifdef PORT
            motion.clock(node->animation, g_texture_clock);
#endif
        }

        if (g_project_vertices(node))
            under_mouse |= g_mouse_on_faces(&node->faces);
        g_draw_faces(node->texture, &node->faces, FACE_DRAWN);
        if (g_graph_mesh_snow && (unsigned)g_image_over_view > 0
            && !(node->texture->texture_flags
                 & (TEXTURE_HAS_ALPHA | TEXTURE_MOVES | TEXTURE_MOVES_BY_QUARTERS))
            && !node->texture->second_mask) {
            draw_snow(node);
        }

        if (node->node_flags & NODE_SPOTS) {
            // What's on the node's spots, each with what's on it, two deep
            int snow = g_image_over_view;
            g_image_over_view = 0;
            if (object) {
                for (int i = 0; i < 4; i++) {
                    short x = mesh_slots[4 + i].point[0];
                    short y = mesh_slots[4 + i].point[1];
                    short z = mesh_slots[4 + i].point[2];
                    if (!(node->node_flags & NODE_FIRST_SPOT << i))
                        continue;
                    MapObject *part = object->mounted_object(i);
                    if (!part)
                        continue;
                    int image = g_texture_image_index;
                    unsigned most = part->max_hp(), harm = 0;
                    if (most)
                        harm = (most - part->GetHP()) * 16 / (most + 1);
                    g_texture_image_index = (part->get_player_number() | harm << 12) << 12;
                    push_matrix();
                    Mesh *mesh = part->mesh;
                    if (object->is_on_flier()) {
                        // Held by a point of its own
                        Position held;
                        held.x = held.y = held.z = 0;
                        mesh->position_of_slot(0x2c, (BYTE)(part->heading + 0x40), &held);
                        x -= held.x;
                        y -= held.y;
                        z -= held.z;
                    }
                    g_node_to_map.rows[3][3] = 1.0f;
                    g_node_to_map.rows[3][0] = x * (1 / 256.0f);
                    g_node_to_map.rows[3][1] = y * (1 / 256.0f);
                    g_node_to_map.rows[3][2] = z * (1 / 256.0f);
                    turn_to(part);
                    g_barrel_tilt = part->tilt;
                    g_view_turn = part->rotor_angle_drawn();
#ifdef PORT
                    g_view_turn = moon_rotor(part, g_view_turn);
#endif
                    from_the_last();
                    mesh->animation_places = frames_of(part);
                    if (mesh->draw(0))
                        under_mouse = 1;
                    for (int j = 0; j < 4; j++) {
                        MapObject *second = part->child(j);
                        if (!second)
                            continue;
                        push_matrix();
                        Mesh *second_mesh = second->mesh;
                        put_at(mesh->points_of_slots[j]);
                        turn_to(second);
                        g_barrel_tilt = second->tilt;
                        from_the_last();
                        second_mesh->animation_places = frames_of(second);
                        if (second_mesh->draw(second))
                            under_mouse = 1;
                        MapObject *third = second->child(0);
                        if (third) {
                            push_matrix();
                            Mesh *third_mesh = third->mesh;
                            put_at(second_mesh->points_of_slots[0]);
                            turn_to(third);
                            g_barrel_tilt = third->tilt;
                            from_the_last();
#ifdef PORT
                            third_mesh->animation_places = frames_of(third);
#else
                            // (the second's mesh again, not the third's)
                            second_mesh->animation_places = frames_of(third);
#endif
                            if (third_mesh->draw(third))
                                under_mouse = 1;
                            g_matrix_stack_size--;
                        }
                        pop_matrix();
                    }
                    g_texture_image_index = image;
                    pop_matrix();
                }
            }
            g_image_over_view = snow;
        }
        node = node->next;
    } while (node);
    for (int closed = closed_levels - 1; closed; closed--)
        pop_matrix();
    return under_mouse;
#undef SHOWN
}

// --- the beams ------------------------------------------------------------------

// A place on the map, on the screen: added up from z down, or from x up
#define PROJECT(point, map_x, map_y, map_z, SUM)                                \
    {                                                                           \
        float up = rounded(SUM(1, map_x, map_y, map_z));                        \
        point.parts[2] = rounded(SUM(2, map_x, map_y, map_z));                  \
        float scale = rounded((double)g_tile_pixels / point.parts[2]);          \
        point.parts[0] = (float)((g_map_to_camera.rows[1][0] * map_y            \
                                  + g_map_to_camera.rows[0][0] * map_x          \
                                  + g_map_to_camera.rows[3][0]) * scale + g_screen_middle_x);\
        point.parts[1] = scale * up + g_screen_middle_y;                        \
    }
#define FROM_Z(axis, x, y, z)                                                   \
    added(g_map_to_camera.rows[2][axis] * z, g_map_to_camera.rows[1][axis] * y, \
          g_map_to_camera.rows[0][axis] * x, g_map_to_camera.rows[3][axis])
#define FROM_X(axis, x, y, z)                                                   \
    added(g_map_to_camera.rows[1][axis] * y, g_map_to_camera.rows[0][axis] * x, \
          g_map_to_camera.rows[2][axis] * z, g_map_to_camera.rows[3][axis])

static __forceinline void to_screen(ScreenPoint &point, double height)
{
    double x = TO_MAP(0, point.parts[0], point.parts[1], height);
    double y = TO_MAP(1, point.parts[0], point.parts[1], height);
    double z = TO_MAP(2, point.parts[0], point.parts[1], height);
    PROJECT(point, x, y, z, FROM_Z);
}

// A corner of a flare, which is flat and faces the camera, a sixteenth of a
// tile from its middle each way. The four add up in orders of their own.
#define ACROSS(axis) (g_node_to_map.rows[1][axis] * (double)(1 / 16.0f))
#define UP(axis) (g_node_to_map.rows[2][axis] * (double)(1 / 16.0f))
#define MIDDLE(axis) g_node_to_map.rows[3][axis]

static __forceinline void put_corners(ScreenPoint *corners)
{
    {
        double x = -ACROSS(0) - UP(0) + MIDDLE(0);
        double y = -ACROSS(1) - UP(1) + MIDDLE(1);
        double z = -ACROSS(2) - UP(2) + MIDDLE(2);
        PROJECT(corners[0], x, y, z, FROM_X);
    }
    {
        double x = UP(0) - ACROSS(0) + MIDDLE(0);
        double y = UP(1) - ACROSS(1) + MIDDLE(1);
        double z = MIDDLE(2) - ACROSS(2) + UP(2);
        PROJECT(corners[1], x, y, z, FROM_X);
    }
    {
        double x = MIDDLE(0) - UP(0) + ACROSS(0);
        double y = MIDDLE(1) - UP(1) + ACROSS(1);
        double z = ACROSS(2) - UP(2) + MIDDLE(2);
        PROJECT(corners[2], x, y, z, FROM_X);
    }
    {
        double x = added(UP(0), MIDDLE(0), ACROSS(0));
        double y = added(UP(1), MIDDLE(1), ACROSS(1));
        double z = added(ACROSS(2), MIDDLE(2), UP(2));
        PROJECT(corners[3], x, y, z, FROM_X);
    }
}

// A light's colour, as much of it
static __forceinline void scale_color(LightColour &color, float by)
{
    color.parts[0] *= by;
    color.parts[1] *= by;
    color.parts[2] *= by;
}

static __forceinline void draw_flare(const ScreenPoint corners[4], const Colour *color,
                                     float u, float v)
{
    g_draw_opaque_fogged_triangle(&corners[0], color, 0.0f, v, &corners[2], color, u, v, &corners[1], color,
                                  0.0f,
                                  0.0f);
    g_draw_opaque_fogged_triangle(&corners[1], color, 0.0f, 0.0f, &corners[2], color, u, v, &corners[3],
                                  color, u,
                                  0.0f);
}

// Each spot that shines: its beam, a triangle, and where it's turned to the
// camera a flare
void GeometryMesh::draw_spot_beams(const MapObject *object)
{
    BYTE on = object->lights_on;
    if (!(on & 0xf))
        return;
    if (first_node.translations.count)
        move(0.0f, 0.0f, first_node.translations.elements[((BYTE *)&animation_places)[3 - 1]].numbers[2]);
    for (int i = 0; i < 4; i++) {
        if (!(on & 1 << i) || mesh_slots[i + 12].point[0] == -0x8000)
            continue;
        const SpotLight &spot = spot_lights[i];
        float reach = spot.reach;
        if (view_layer())
            reach *= 0.25f;
        const ScreenPoint &place = (const ScreenPoint &)spot.point;
        ScreenPoint from = place, left = place, right = place;
        double rise = reach * spot.rise;
        double x = g_cosines[spot.direction] * reach;
        double y = -(g_sines[spot.direction] * reach);
        double wide_x = -(y * spot.half_cone_tangent);
        float wide_y = rounded(x * spot.half_cone_tangent);
        left.parts[0] = (float)(left.parts[0] + wide_x + x);
        left.parts[1] = (float)(left.parts[1] + wide_y + y);
        right.parts[0] = (float)(x - wide_x + right.parts[0]);
        right.parts[1] = (float)(y - wide_y + right.parts[1]);
        left.parts[2] = rounded(left.parts[2] + rise);
        to_screen(from, from.parts[2]);
        to_screen(left, left.parts[2]);
        to_screen(right, right.parts[2] + rise);            // (not rounded)
        LightColour color = spot.colour;
        scale_color(color, g_graph_mesh_spot_mul);
        scale_color(color, g_colour_scale);
        Texture *texture;
        if (!g_can_colour_corners) {
            color.parts[0] = g_colour_scale;
            color.parts[1] = g_colour_scale;
            color.parts[2] = g_colour_scale;
            texture = g_beam_texture;
        } else {
            texture = g_mesh_colour_texture;
        }
        texture->use(0, 0x1000);
        g_blend_adding();
        g_write_depth(0);
        g_set_texture_repeat(0);
        const Colour *corner_color = (const Colour *)&color;
        g_draw_opaque_fogged_triangle(&from, corner_color, g_texture_scale, 0.0f, &left, corner_color,
                                      g_texture_scale * -0.25f, g_texture_scale * 0.25f, &right, corner_color,
                                      g_texture_scale * 0.75f, g_texture_scale * 1.25f);
        g_set_texture_repeat(1);
        g_write_depth(1);
        g_blend_off();

        int away = (int)(g_node_direction - g_camera_direction - spot.direction - 0x80) & 0xff;
        if (away > 0x40 && away < 0xc0)
            continue;
        push_matrix();
        g_unlit_brightness = 1.0f;
        move(spot.point[0], spot.point[1], spot.point[2]);
        face_camera();
        ScreenPoint corners[4];
        put_corners(corners);
        pop_matrix();
        float nearer = -(g_depth_step * g_graph_mesh_light_distance);
        corners[0].parts[2] += nearer;
        corners[1].parts[2] += nearer;
        corners[2].parts[2] += nearer;
        corners[3].parts[2] += nearer;
        g_light_flare_texture->use(0, 0x1000);
        float u = g_texture_scale, v = g_texture_scale;
        color = spot.colour;
        scale_color(color, g_graph_mesh_spot_flare_mul);
        scale_color(color, g_colour_scale);
        g_write_depth(0);
        draw_flare(corners, corner_color, u, v);
        color.parts[0] = g_colour_scale;
        color.parts[1] = g_colour_scale;
        color.parts[2] = g_colour_scale;
        g_white_flare_texture->use(0, 0x1000);
        draw_flare(corners, corner_color, u, v);
        g_write_depth(1);
    }
}
