// The objects in a view (src/scene.h): those in sight gathered, and the
// meshes among them drawn, with what's on them and the marks over them.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "building.h"
#include "buildingkind.h"
#include "camera.h"
#include "game.h"
#include "globals.h"
#include "level.h"
#include "part.h"
#include "player.h"
#include "scene.h"
#include "spans.h"
#include "objectkind.h"
#include "../port/render/models.h"

extern "C" Level *g_current_level;          // the current level
extern "C" int g_takes_no_images;       // 1: no image is taken for what's drawn
extern "C" int g_camera_map_x;          // where the camera is, in 1/256: x,
extern "C" int g_camera_map_y;          // y
extern "C" int g_camera_map_z;          // and z

// The console's commands' settings
extern "C" int g_forced_mesh_direction;  // the way every mesh faces, or -1
extern "C" ByteText g_shown_texture_name;  // a texture shown
extern "C" int g_shows_side_colours;    // the meshes in one texture
extern "C" int g_draws_unseen_objects;  // what isn't seen is drawn too

// The marks over the units and buildings (src/screendraw.cpp)
extern "C" Mesh *g_noise_mesh;
extern "C" Mesh *g_scream_mesh;
extern "C" Mesh *g_disabled_mesh;
extern "C" Mesh *g_disabled_building_mesh;
extern "C" Mesh *g_no_power_mesh;

extern "C" const char g_untextured_mesh_caption[];  // what tells of a mesh with no texture
extern "C" const char g_side_colour_texture_name[];  // that texture's file

// --- gathered ----------------------------------------------------------------------------

#define MARGIN 4                        // tiles more than what's in sight, on each side
#define CELL 4                          // tiles across a cell of the grid
#define TILE (1 / 256.0f)               // a position's unit

#define IS(object, kind) (((object)->class_bits() & (kind)) == (kind))

static inline int within(int value, int low, int high)
{
    return value < low ? low : value > high ? high : value;
}

// Whether one of an object's tiles is seen
static inline int footprint_seen(PlacedObject *object, int x, int y)
{
    for (int i = -3; i < 3; i++)
        for (int j = -3; j < 3; j++)
            if (object->stands_on(i, j) && cell_corner_bits(i + x, j + y))
                return 1;
    return 0;
}

// Whether a tile that it stands on is seen: all that the original asks
static inline int stands_in_sight(PlacedObject *object)
{
    int x = (WORD)object->position.x >> 8;
    int y = (WORD)object->position.y >> 8;
    return object->is_one_tile ? cell_corner_bits(x, y) : corners(x, y) || footprint_seen(object, x, y);
}

// Whether a building that stands beyond the view's edge may reach into it, as a tower does at the lower
// one. The box is larger than any building with what's on it
static inline int reaches_into_sight(PlacedObject *object)
{
    const float AROUND = 3.0f, HEIGHT = 4.0f;       // tiles
    const Position &place = object->position;
    return IS(object, OBJECT_BUILDING)
        && is_box_in_sight((WORD)place.x * TILE, (WORD)place.y * TILE, (place.z & 0x1fff) * TILE, AROUND, HEIGHT);
}

// Put in the list it's drawn from, if something of it is seen
static inline void gather(PlacedObject *object)
{
    Mesh *mesh = object->mesh;
    moon_place(object);                 // where the frame shows it, until all's drawn
    mesh->add_spot_lights(object);
    mesh->add_omni_lights(object);
    if (!object->is_one_tile) {
        if (stands_in_sight(object) || reaches_into_sight(object))
            g_seen_objects.add(object);
    } else if (stands_in_sight(object) || reaches_into_sight(object)) {
        if (!mesh->mesh_kind && !IS(object, 0x80401))
            g_seen_objects.add(object);
        else if (mesh->mesh_kind && ((TreeMesh *)mesh)->is_drawn_first())
            g_seen_first_effects.add(object);
        else
            g_seen_effects.add(object);
    } else if (IS(object, 0x1100401)) {
        // Its other end may be
        Position end;
        object->get_far_end(&end);
        if (cell_corner_bits((WORD)end.x >> 8, (WORD)end.y >> 8))
            g_seen_effects.add(object);
    }
}

extern "C" void gather_objects(int all, int layer)
{
    if (g_drawn_left == -1)
        return;
    const RECT &edges = g_current_level->edges;
    int left = within(g_drawn_left - MARGIN, edges.left, edges.right);
    int right = within(g_drawn_right + MARGIN, edges.left, edges.right);
    int top = within(g_drawn_top - MARGIN, edges.top, edges.bottom);
    int bottom = within(g_drawn_bottom + MARGIN, edges.top, edges.bottom);
    unsigned first_x = (unsigned)left / CELL;
    unsigned end_x = (unsigned)(right + CELL - 1) / CELL;
    unsigned first_y = (unsigned)top / CELL;
    unsigned end_y = (unsigned)(bottom + CELL - 1) / CELL;
    array_set_size_step(&g_seen_objects, 0, -1, 0);
    array_set_size_step(&g_seen_effects, 0, -1, 0);
    array_set_size_step(&g_seen_first_effects, 0, -1, 0);
    WORD player = g_interface->get_part()->player->player_bit;
    for (unsigned x = first_x; x < end_x; x++) {
        for (unsigned y = first_y; y < end_y; y++) {
            ListSlot *cell = (ListSlot *)&g_cells[y * GRID_WIDTH + x];
            int index = -1;
            while (cell->next(&index)) {
                PlacedObject *object = ((MapObject *)cell->array->elements[index])->visit_once(0);
                if (object && (WORD)object->position.z >> 13 == layer
                    && (all || object->is_seen_by(player) || g_draws_unseen_objects))
                    gather(object);
            }
        }
    }
}

// Whether a tree is one of the three kinds that are drawn before the others
int TreeMesh::is_drawn_first()
{
    return effect == 4 || effect == 2 || effect == 14;
}

// --- drawn -------------------------------------------------------------------------------

// How far something is from the camera, about: the longest way, half the
// next and a quarter of the shortest
static inline int distance(const MapObject *object)
{
    int z = abs((WORD)object->position.z - g_camera_map_z);
    int y = abs((WORD)object->position.y - g_camera_map_y);
    int x = abs((WORD)object->position.x - g_camera_map_x);
    if (x > z) {
        if (x > y) {
            if (y > z)
                return x + y / 2 + z / 4;
            return x + z / 2 + y / 4;
        }
        return y + x / 2 + z / 4;
    }
    if (z > y) {
        if (y > x)
            return z + x / 4 + y / 2;
        return z + x / 2 + y / 4;
    }
    return y + x / 4 + z / 2;
}

// qsort's: the nearer first
extern "C" int nearer_first(const void *a, const void *b)
{
    int first = distance(*(MapObject *const *)a);
    return distance(*(MapObject *const *)b) - first;
}

#define FAR_AWAY 10000.0f
#define NO_SLOT 0x8000                  // a slot the mesh doesn't have
#define MARK_SLOT 0x2d                  // where the marks go

// A place in the node, on the map
#define ALONG(axis)                                                              \
    (float)added((double)g_node_to_map.rows[0][axis] * x,                        \
                 (double)g_node_to_map.rows[1][axis] * y,                        \
                 (double)g_node_to_map.rows[2][axis] * z, g_node_to_map.rows[3][axis])

// The node at an object's slot for the marks, turned as the object is
static inline void put_mark(const MapObject *object)
{
    Position point(0, 0, 0);
    object->mesh->position_of_slot(MARK_SLOT, 0, &point);
    put_node((WORD)object->position.x * TILE, (WORD)object->position.y * TILE,
             height_of(object) * TILE);
    if ((WORD)point.x != NO_SLOT) {
        float x = -(short)point.y * TILE;
        float y = (short)point.x * TILE;
        float z = (short)point.z * TILE;
        g_node_to_map.rows[3][0] = ALONG(0);
        g_node_to_map.rows[3][1] = ALONG(1);
        g_node_to_map.rows[3][2] = ALONG(2);
    }
    turn_node(object->heading, -object->tilt & 0xff, object->roll);
    g_texture_image_index = 0;
}

// The object under the mouse: the first, or a nearer one at a depth
static inline void found(MapObject **under, MapObject *object)
{
    MapObject *old = *under;
    *under = object;
    object->references++;
    if (old)
        old->give_up();
}

// The depth of the node's origin, as the renderer has it: the origin is turned
// too, which is nothing unless the matrix isn't of numbers
static inline double turned_origin(int axis)
{
    float origin = rounded(0.0);        // or VC6 leaves it all out
    double along = added(g_node_to_map.rows[0][axis], g_node_to_map.rows[1][axis],
                         g_node_to_map.rows[2][axis]);
    return along * origin + g_node_to_map.rows[3][axis];
}

static inline double node_depth()
{
    double x = turned_origin(0) + g_camera_record.offset[0];
    double y = turned_origin(1) + g_camera_record.offset[1];
    double z = turned_origin(2);
    return (g_camera_record.offset[2]
            - ((x * g_camera_record.row_factors[0] + y * g_camera_record.row_factors[1])
                   * g_camera_record.depth_factors[1]
               + z * g_camera_record.depth_factors[0]))
        * g_depth_step;
}

// The object's own, by the camera's matrix
static inline double object_depth(const MapObject *object)
{
    double z = height_of(object) * TILE;
    double x = (WORD)object->position.x * TILE;
    double y = (WORD)object->position.y * TILE;
    return z * g_map_to_camera.rows[2][2] + x * g_map_to_camera.rows[0][2]
        + y * g_map_to_camera.rows[1][2] + g_map_to_camera.rows[3][2];
}

#define UNDER_MOUSE(depth)                                                       \
    if (!*under && g_mouse_in_drawn_view) {                                      \
        *under = object;                                                         \
        object->references++;                                                    \
    } else {                                                                     \
        double how_far = depth;                                                  \
        if (nearest > how_far && g_mouse_in_drawn_view) {                        \
            nearest = (float)how_far;                                            \
            found(under, object);                                                \
        }                                                                        \
    }

// A part of an object drawn, at a place in the node kept last: whether the
// mouse is on it
static inline unsigned draw_part(MapObject *part, const float *place)
{
    Mesh *mesh = part->mesh;
    put_at(place);
    turn_to(part);
    Matrix matrix = last_matrix();
    g_barrel_tilt = part->tilt;
    matrix.multiply(&g_node_to_map);
    g_node_to_map = matrix;
    mesh->animation_places = frames_of(part);
    return mesh->draw(part);
}

// Which images an object's faces take, from its harm and its colour, and how
// hot it is
static inline void set_looks(PlacedObject *object, Texture *texture)
{
    g_view_turn = object->rotor_angle_drawn();
    g_view_turn = moon_rotor(object, g_view_turn);
    unsigned harm = object->max_hp();
    if (harm)
        harm = ((harm - object->GetHP()) << 4) / (harm + 1);
    g_texture_image_index = (object->get_player_number() | harm << 12) << 12;
    if (g_shows_side_colours) {
        g_takes_no_images = 0;
        texture->use(g_texture_image_index, 0x1000);
        g_takes_no_images = 1;
    }
    g_image_over_view = object->cover >> 4;
    unsigned most = (WORD)object->get_max_temperature();
    if (most) {
        unsigned heat = object->GetTemperature();
        unsigned quarter = most >> 2;
        if (most - heat < quarter)
            g_ambient_light.parts[0] =
                (float)((double)(heat - quarter * 3) / quarter + g_ambient_light.parts[0]);
    }
}

// Whether a building shows that it's short of power
static inline int short_of_power(Building *building, WORD player,
                                 PlayerPart *part)
{
    if (!building->is_to_be_on || building->is_on || building->flags & 8)
        return 0;
    int kind = building->building_kind;
    if (kind == BUILDING_POWER_PLANT || kind == BUILDING_SOLAR_POWER_PLANT
        || kind == BUILDING_SOLAR_BATTERY || kind == BUILDING_GENERATOR)
        return 0;
    int needs = building->entry_values[53] > 0;
    return needs && !(building->building_flags & 4) && kind != BUILDING_UNDER_COPULA
        && kind != BUILDING_WALL
        && building->player_part()->player->player_bit == player
        && (unsigned)part->get_level()->mission_ticks > 80;
}

// The kept faces' textures as the arrays make them and let them go
static inline void construct_elements(KeptLook *elements, int count)
{
    memset((void *)elements, 0, count * sizeof(*elements));
    for (; count; count--, elements++)
        ::new ((void *)&elements->texture) HeldMeshTexture;
}

static inline void destruct_elements(KeptLook *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->texture)
            elements->texture->release_reference();
}

// Room for so many more kept faces
#define ROOM 10000

extern "C" void draw_objects(MapObject **under)
{
    render::ObjectsDrawn drawn;
    float nearest = FAR_AWAY;
    PlayerPart *part_of_player = g_interface->get_part();
    WORD player = part_of_player->player->player_bit;
    Texture *texture = find_texture(g_side_colour_texture_name);
    float x, y, z;
    camera_place(&x, &y, &z);
    g_camera_map_x = (int)(x * 256.0f);
    g_camera_map_y = (int)(y * 256.0f);
    g_camera_map_z = (int)(z * 256.0f);
    qsort(g_seen_objects.elements, g_seen_objects.count, sizeof *g_seen_objects.elements,
          nearer_first);
    for (int i = 0; i < g_seen_objects.count; i++) {
        PlacedObject *object = (PlacedObject *)g_seen_objects.elements[i];
        Mesh *mesh = object->mesh;
        mesh->animation_places = frames_of(object);
        put_node((WORD)object->position.x * TILE, (WORD)object->position.y * TILE,
                 height_of(object) * TILE);
        turn_node(g_forced_mesh_direction != -1 ? g_forced_mesh_direction : object->heading,
                  -object->tilt & 0xff, object->roll);
        set_looks(object, texture);
        if (!mesh->mesh_kind && !((GeometryMesh *)mesh)->first_node.texture)
            MessageBoxA(0, g_untextured_mesh_caption, mesh->name.chars(), 0);
        // (what only reaches into the view can't be clicked, as in the original)
        int can_be_clicked = g_looks_under_mouse && object->is_numbered() && stands_in_sight(object);
        if (mesh->draw(object) && can_be_clicked)
            UNDER_MOUSE(object_depth(object));
        for (int slot = 0; slot < 4; slot++) {
            MapObject *part = object->child(slot);
            if (!part)
                continue;
            push_matrix();
            if (draw_part(part, mesh->points_of_slots[slot]) && can_be_clicked)
                UNDER_MOUSE(node_depth());
            MapObject *on_it = part->child(0);
            if (on_it) {
                push_matrix();
                if (draw_part(on_it, part->mesh->points_of_slots[0]) && can_be_clicked)
                    UNDER_MOUSE(node_depth());
                g_matrix_stack_size--;
            }
            pop_matrix();
        }
        g_ambient_light = g_scene_ambient_light;
        g_takes_no_images = 0;

        // The marks over it
        if (object->is_hidden_from_others(player) && object->FUN_004ede90_twin()) {
            put_mark(object);
            g_noise_mesh->draw(0);
        }
        if (IS(object, OBJECT_ACTIVE)) {
            CActive *unit = (CActive *)object;
            if (unit->influences & 0x11) {
                put_mark(unit);
                g_scream_mesh->draw(0);
            }
            if (unit->flags & 8) {
                put_mark(unit);
                if (IS(unit, OBJECT_BUILDING))
                    g_disabled_building_mesh->draw(0);
                else
                    g_disabled_mesh->draw(0);
            }
            if (IS(unit, OBJECT_BUILDING)
                && short_of_power((Building *)unit, player, part_of_player)) {
                put_mark(unit);
                g_no_power_mesh->draw(0);
            }
        }

        if (g_kept_face_count + ROOM > g_kept_looks.count) {
            array_set_size_step(&g_kept_vertices, g_kept_vertices.count + ROOM * 3, -1, 0);
            array_set_size_step(&g_kept_looks, g_kept_looks.count + ROOM, -1, 0);
        }
    }
    g_takes_no_images = 0;
    if (texture)
        texture->release_reference();
}
