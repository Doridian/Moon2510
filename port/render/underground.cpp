// The vehicles in the tunnels, seen from the surface (underground.h).
//
// The original draws either layer and nothing of the other. Here each vehicle in the
// tunnels that the player sees is drawn by the game's own code for meshes, of which models.cpp
// only takes the shape: where the ground or the water is above it, as at its own height it
// would seem to be under another tile.
//
// Nothing is given away: who is shown is asked of the vehicle as for the view in the tunnels
// (gather_objects in src/scenemeshes.cpp). Whoever isn't drawn there isn't here.
//
// Nothing is changed that the game goes by: what drawing a mesh sets is put back, and the
// vehicles aren't marked as visited.
#include "underground.h"
#include <algorithm>
#include <functional>
#include <vector>
#include "models.h"
#include "times.h"
#include "../../src/scene.h"
#include "../../src/game.h"
#include "../../src/gamestate.h"
#include "../../src/level.h"
#include "../../src/lists.h"
#include "../../src/mapview.h"
#include "../../src/objectkind.h"
#include "../../src/player.h"
#include "../../src/port.h"
#include "../../src/state.h"
#include "../../src/globals.h"
#undef min
#undef max

extern "C" Level *g_current_level;
extern "C" DrawnView g_current_view;
extern "C" int g_texture_clock;
extern "C" int put_on_ground(Position *position);
extern "C" int put_on_water(Position *position);

namespace render {
namespace {

bool is_on = true;                      // the player's setting

const float TILE = 1 / 256.0f;

struct Seen {
    PlacedObject *object;
    float depth;                        // how far from the camera
    int height;                         // of the ground or the water over it
};
std::vector<Seen> seen;

// How high the surface is over a place
int surface_over(const Position &position)
{
    Position ground(position.x, position.y, 0), water(position.x, position.y, 0);
    return std::max(put_on_ground(&ground), put_on_water(&water));
}

bool is_shown(PlacedObject *object, WORD player)
{
    return object && object->position.z >> 13 && !object->mesh->mesh_kind && object->is_seen_by(player);
}

void add_seen(PlacedObject *object)
{
    moon_place(object);                 // where the frame shows it, until all's drawn
    int height = surface_over(object->position);
    float depth = object->position.x * TILE * g_map_to_camera.rows[0][2]
        + object->position.y * TILE * g_map_to_camera.rows[1][2] + height * TILE * g_map_to_camera.rows[2][2];
    seen.push_back({object, depth, height});
}

// Those in the cells in sight, the farthest first
void find_seen()
{
    const int CELL = 4, MARGIN = 4;     // tiles, as gather_objects has them
    seen.clear();
    if (g_drawn_left == -1)
        return;
    const RECT &edges = g_current_level->edges;
    int left = std::clamp<int>(g_drawn_left - MARGIN, edges.left, edges.right) / CELL;
    int right = (std::clamp<int>(g_drawn_right + MARGIN, edges.left, edges.right) + CELL - 1) / CELL;
    int top = std::clamp<int>(g_drawn_top - MARGIN, edges.top, edges.bottom) / CELL;
    int bottom = (std::clamp<int>(g_drawn_bottom + MARGIN, edges.top, edges.bottom) + CELL - 1) / CELL;
    WORD player = g_interface->get_part()->player->player_bit;
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++) {
            const CellArray *cell = g_cells[y * GRID_WIDTH + x];
            for (int i = 0; cell && i < cell->count; i++) {
                MapObject *there = (MapObject *)cell->elements[i];
                if (!there || (there->class_bits() & OBJECT_VEHICLE) != OBJECT_VEHICLE)
                    continue;
                PlacedObject *object = (PlacedObject *)there->vehicle();
                if (is_shown(object, player))
                    add_seen(object);
            }
        }
    // (one that stands in several cells is in each)
    std::sort(seen.begin(), seen.end(), [](const Seen &a, const Seen &b) {
        return a.depth != b.depth ? a.depth > b.depth : std::less<PlacedObject *>()(a.object, b.object);
    });
    seen.erase(std::unique(seen.begin(), seen.end(), [](const Seen &a, const Seen &b) { return a.object == b.object; }),
               seen.end());
}

// --- a vehicle drawn, as draw_objects in src/scenemeshes.cpp does it ------------------------------

// A global that has its value back when this goes
template <class Value>
class Kept {
public:
    explicit Kept(Value &global) : global(global), before(global) {}
    ~Kept() { global = before; }
    Kept(const Kept &) = delete;
    Kept &operator=(const Kept &) = delete;

private:
    Value &global;
    const Value before;
};

void draw_mesh(MapObject *object)
{
    Mesh *mesh = object->mesh;
    Kept<DWORD> places(mesh->animation_places);
    mesh->animation_places = frames_of(object);
    mesh->draw(object);
}

// One on another, at a place of its mesh
void draw_part(MapObject *part, const float *place)
{
    put_at(place);
    turn_to(part);
    from_the_last();
    g_barrel_tilt = part->tilt;
    draw_mesh(part);
}

// As it would stand on the ground over it
void draw_vehicle(PlacedObject *object, int height)
{
    place_object(object, height);
    g_view_turn = moon_rotor(object, object->rotor_angle_drawn());
    draw_mesh(object);
    for (int slot = 0; slot < 4; slot++) {
        MapObject *part = object->child(slot);
        if (!part)
            continue;
        push_matrix();
        draw_part(part, object->mesh->points_of_slots[slot]);
        if (MapObject *on_it = part->child(0)) {
            push_matrix();
            draw_part(on_it, part->mesh->points_of_slots[0]);
            g_matrix_stack_size--;
        }
        pop_matrix();
    }
}

struct ShownColour { float parts[3]; };

// A player's colour as the map has its vehicles, and none so dark that it's lost
ShownColour colour_of(PlacedObject *object)
{
    const float LEAST = 0.43f;
    unsigned number = object->player_part() ? (unsigned)object->get_player_number() : 0x10;
    DWORD colour = g_map_mark_colours[number & 31][g_map_colour_by_kind[1]];
    ShownColour made = {{(float)(colour & 0xff) / 255, (float)(colour >> 8 & 0xff) / 255, (float)(colour >> 16 & 0xff) / 255}};
    float light = made.parts[0] * 0.3f + made.parts[1] * 0.59f + made.parts[2] * 0.11f;
    if (light < LEAST)
        for (float &part : made.parts)
            part += (1 - part) * (LEAST - light) / (1 - light);
    return made;
}

}

void (*underground_drawn)(const MapObject *const *shown, int count);

void show_underground(bool on) { is_on = on; }

void draw_underground()
{
    if (!is_on || original_pixels() || g_game_state == GAME_EDITOR)
        return;
    Timed timed(Part::Underground);
    find_seen();
    if (underground_drawn) {
        std::vector<const MapObject *> shown;
        shown.reserve(seen.size());
        for (const Seen &one : seen)
            shown.push_back(one.object);
        underground_drawn(shown.data(), (int)shown.size());
    }
    const RECT &place = g_current_view.screen_place;
    if (seen.empty() || place.left >= place.right || place.top >= place.bottom)
        return;
    Kept<Matrix> node(g_node_to_map);
    Kept<int> size(g_matrix_stack_size), direction(g_node_direction), barrel(g_barrel_tilt), turn(g_view_turn);
    Kept<int> image(g_texture_image_index), over(g_image_over_view), clock(g_texture_clock);
    g_image_over_view = 0;
    ShapesTaken shapes(place.left, place.top, place.right, place.bottom);
    for (const Seen &one : seen) {
        shapes.next(colour_of(one.object).parts);
        draw_vehicle(one.object, one.height);
    }
}

}
