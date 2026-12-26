// The vehicles in the tunnels, seen from the surface.
//
// The original draws either layer and nothing of the other. Here each vehicle
// of the tunnels that the player sees is drawn by the game's own mesh code
// with other functions in the renderer's table for that long, so that its
// faces come here and not to the card. They're filled into a picture of
// numbers, whose vehicle each pixel is; and that is drawn as rectangles a pixel
// high: a thin shade, a bright line round each vehicle, and a dark one round
// that, for bright ground. Neither renderer needs anything new for it.
//
// Nothing is given away: who is shown is asked of the vehicle in the same words
// as when the view is in the tunnels (gather_objects in src/scenemeshes.cpp).
// Whoever isn't drawn there isn't here.
//
// Nothing is changed that the game goes by: what drawing a mesh sets is put
// back, and the objects aren't marked as visited.
#include <algorithm>
#include <cmath>
#include <stdint.h>
#include <vector>
#include "underground.h"
#include "../platform/settings.h"
#include "../../src/scene.h"
#include "../../src/game.h"
#include "../../src/gamestate.h"
#include "../../src/level.h"
#include "../../src/lists.h"
#include "../../src/mapview.h"
#include "../../src/meshflags.h"
#include "../../src/objectkind.h"
#include "../../src/player.h"
#include "../../src/port.h"
#include "../../src/globals.h"
#undef min
#undef max

extern "C" Level *g_current_level;
extern "C" DrawnView g_current_view;
extern "C" int g_game_state;
extern "C" int g_texture_clock;
extern "C" const BYTE g_map_colour_by_kind[9];
extern "C" int __stdcall put_on_ground(Position *position);
extern "C" int __stdcall put_on_water(Position *position);

namespace render {
namespace {

using platform::Root;

// --- the setting -------------------------------------------------------------------------------

const char NAME[] = "ShowUnderground";

std::string key()
{
    char root[256];
    LoadStringA(0, 0x1f00, root, sizeof root);
    return std::string(root) + "\\Moon2510";
}

int shown = -1;                         // -1: the file hasn't been asked yet

// --- the shapes ----------------------------------------------------------------------------------

typedef uint16_t Number;                // 0: none, else a vehicle's place in the list, from 1

// The pixels between two corners, both in it
struct Box {
    int left, top, right, bottom;

    void take(int from, int to, int y)
    {
        left = std::min(left, from);
        right = std::max(right, to);
        top = std::min(top, y);
        bottom = std::max(bottom, y);
    }
};

struct Shapes {
    int left, top, width, height;       // the view on the screen
    std::vector<Number> pixels;         // with a border on all sides, wide enough to look beyond an edge
    int border, row;                    // its width, and how many pixels a row has with it
    std::vector<Box> boxes;             // what has been filled of each vehicle, by its number

    Number *at(int x, int y) { return &pixels[(size_t)((y + border) * row + x + border)]; }
};
Shapes shapes;
Number filled;                          // the vehicle whose faces come in

const int MOST = 0xffff;

void start(const RECT &place, int border, size_t vehicles)
{
    shapes.left = place.left;
    shapes.top = place.top;
    shapes.width = place.right - place.left;
    shapes.height = place.bottom - place.top;
    shapes.border = border;
    shapes.row = shapes.width + 2 * border;
    shapes.pixels.resize((size_t)shapes.row * (size_t)(shapes.height + 2 * border));
    shapes.boxes.assign(vehicles + 1, {shapes.width, shapes.height, -1, -1});
}

// What was filled made empty again
void clear()
{
    for (const Box &box : shapes.boxes)
        for (int y = box.top; y <= box.bottom; y++)
            std::fill(shapes.at(box.left, y), shapes.at(box.right, y) + 1, (Number)0);
}

struct Point { float x, y; };

// The pixels whose middles, at whole numbers, are in a triangle
void fill(Point a, Point b, Point c)
{
    float highest = std::min({a.y, b.y, c.y}), lowest = std::max({a.y, b.y, c.y});
    if (!(highest > -1e6f && lowest < 1e6f))
        return;
    int from = std::max((int)std::ceil(highest), 0), to = std::min((int)std::floor(lowest), shapes.height - 1);
    const Point *sides[3][2] = {{&a, &b}, {&b, &c}, {&c, &a}};
    for (int y = from; y <= to; y++) {
        float left = 1e6f, right = -1e6f;
        for (const auto &side : sides) {
            const Point &p = *side[0], &q = *side[1];
            if ((p.y > y && q.y > y) || (p.y < y && q.y < y))
                continue;
            if (p.y == q.y) {
                left = std::min({left, p.x, q.x});
                right = std::max({right, p.x, q.x});
                continue;
            }
            float x = p.x + (q.x - p.x) * ((float)y - p.y) / (q.y - p.y);
            left = std::min(left, x);
            right = std::max(right, x);
        }
        int first = std::max((int)std::ceil(left), 0), last = std::min((int)std::floor(right), shapes.width - 1);
        if (first > last)
            continue;
        std::fill(shapes.at(first, y), shapes.at(last, y) + 1, filled);
        shapes.boxes[filled].take(first, last, y);
    }
}

Point on_picture(const ScreenVertex &vertex)
{
    // (the screen's points go up from the bottom, by either renderer of the port)
    return {vertex.screen_point.parts[0] - (float)shapes.left,
            g_screen_height_float - vertex.screen_point.parts[1] - (float)shapes.top};
}

// (as the renderer has it: a mesh's corners go the other way round)
bool faces_us(const ScreenVertex &a, const ScreenVertex &b, const ScreenVertex &c)
{
    const float *p = a.screen_point.parts, *q = b.screen_point.parts, *r = c.screen_point.parts;
    return (q[0] - p[0]) * (r[1] - q[1]) >= (r[0] - q[0]) * (q[1] - p[1]);
}

// In g_draw_faces' place. What's see-through or shines by itself has no shape:
// flames, lights' glow
void __stdcall take_faces(Texture *texture, const MeshFaceArray *faces, int mask)
{
    if (texture->texture_flags & (TEXTURE_HAS_ALPHA | TEXTURE_IS_UNLIT))
        return;
    const ScreenVertex *all = g_drawn_vertices.elements;
    for (int i = 0; i < faces->count; i++) {
        const MeshFace &face = faces->elements[i];
        if (!(mask & face.face_flags))
            continue;
        const ScreenVertex &a = all[face.vertices[0]], &b = all[face.vertices[1]], &c = all[face.vertices[2]];
        if (faces_us(a, b, c) && !a.is_off_screen && !b.is_off_screen && !c.is_off_screen)
            fill(on_picture(a), on_picture(b), on_picture(c));
    }
}

// In g_mouse_on_faces' place: a click finds what it did
int __stdcall take_no_mouse(const MeshFaceArray *) { return 0; }

// A global that has its value back when this goes
template <class Value>
class Kept {
public:
    explicit Kept(Value &global) : global(global), before(global) {}
    Kept(Value &global, Value now) : Kept(global) { global = now; }
    ~Kept() { global = before; }
    Kept(const Kept &) = delete;
    Kept &operator=(const Kept &) = delete;

private:
    Value &global;
    const Value before;
};

// --- the vehicles --------------------------------------------------------------------------------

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
                if (!there || !IS_A(there, OBJECT_VEHICLE))
                    continue;
                PlacedObject *object = (PlacedObject *)there->vehicle();
                if (!object || object->position.z >> 13 == 0 || !object->is_seen_by(player)
                    || object->mesh->mesh_kind)
                    continue;
                int height = surface_over(object->position);
                float depth = object->position.x * TILE * g_map_to_camera.rows[0][2]
                    + object->position.y * TILE * g_map_to_camera.rows[1][2]
                    + height * TILE * g_map_to_camera.rows[2][2];
                seen.push_back({object, depth, height});
            }
        }
    // (one that stands in several cells is in each)
    std::sort(seen.begin(), seen.end(), [](const Seen &a, const Seen &b) {
        return a.depth != b.depth ? a.depth > b.depth : std::less<PlacedObject *>()(a.object, b.object);
    });
    seen.erase(std::unique(seen.begin(), seen.end(), [](const Seen &a, const Seen &b) { return a.object == b.object; }),
               seen.end());
    if (seen.size() > MOST)
        seen.resize(MOST);
}

void draw_mesh(MapObject *object)
{
    Mesh *mesh = object->mesh;
    Kept<DWORD> places(mesh->animation_places, frames_of(object));
    mesh->draw(object);
}

// One on another, at a place of its mesh (as draw_objects has them)
void draw_part(MapObject *part, const float *place)
{
    put_at(place);
    turn_to(part);
    from_the_last();
    g_barrel_tilt = part->tilt;
    draw_mesh(part);
}

// Its faces taken, as it would stand on the ground over it
void take_shape(PlacedObject *object, int height)
{
    put_node(object->position.x * TILE, object->position.y * TILE, height * TILE);
    turn_node(object->heading, -object->tilt & 0xff, object->roll);
    g_view_turn = object->rotor_angle_drawn();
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

// --- drawn ----------------------------------------------------------------------------------------

// A player's colour as the map has its vehicles, and none so dark that it's lost
DWORD colour_of(PlacedObject *object)
{
    unsigned number = object->player_part() ? (unsigned)object->get_player_number() : 0x10;
    DWORD colour = g_map_mark_colours[number & 31][g_map_colour_by_kind[1]];
    float parts[3] = {(float)(colour & 0xff), (float)(colour >> 8 & 0xff), (float)(colour >> 16 & 0xff)};
    float light = parts[0] * 0.3f + parts[1] * 0.59f + parts[2] * 0.11f;
    const float LEAST = 110;
    float more = light < LEAST ? (LEAST - light) / (255 - light) : 0;
    DWORD result = 0;
    for (int i = 0; i < 3; i++)
        result |= (DWORD)(parts[i] + (255 - parts[i]) * more) << i * 8;
    return result;
}

enum Part : uint8_t { NOTHING, SHADE, LINE, RIM };
const DWORD ALPHAS[] = {0, 0x58, 0xf0, 0x90};

// What a pixel is of vehicle n, by those so many pixels from it: at its edge the
// line, next to it the rim, which is only one vehicle's where two are close
Part part_of(const Number *at, Number n, int line, int rim)
{
    const int down = shapes.row;
    if (*at == n)
        return at[-line * down] != n || at[line * down] != n || at[-line] != n || at[line] != n ? LINE : SHADE;
    if (*at)
        return NOTHING;
    for (Number next : {at[-rim * down], at[rim * down], at[-rim], at[rim]})
        if (next)
            return next == n ? RIM : NOTHING;
    return NOTHING;
}

void draw_shape(Number n, DWORD colour, int line, int rim)
{
    const Box &box = shapes.boxes[n];
    if (box.right < 0)
        return;
    int first = std::max(box.left - rim, 0), end = std::min(box.right + rim, shapes.width - 1) + 1;
    int last_row = std::min(box.bottom + rim, shapes.height - 1);
    for (int y = std::max(box.top - rim, 0); y <= last_row; y++) {
        const Number *row = shapes.at(0, y);
        int from = first;
        Part part = part_of(row + first, n, line, rim);
        for (int x = first + 1; x <= end; x++) {
            Part next = x < end ? part_of(row + x, n, line, rim) : NOTHING;
            if (next == part && x < end)
                continue;
            if (part != NOTHING)
                g_draw_rectangle((float)(shapes.left + from), (float)(shapes.left + x), (float)(shapes.top + y),
                                 (float)(shapes.top + y + 1), 0, 0, 0, 0,
                                 (part == RIM ? 0 : colour) | ALPHAS[part] << 24, NEAREST);
            from = x;
            part = next;
        }
    }
}

void draw_shapes(int line, int rim)
{
    for (size_t i = 0; i < seen.size(); i++)
        draw_shape((Number)(i + 1), colour_of(seen[i].object), line, rim);
}

void draw()
{
    find_seen();
    if (seen.empty())
        return;
    // Lines as thick on a large picture as on a small one
    int line = std::max((int)std::lround(g_screen_height_float / 600), 1), rim = std::max(line / 2, 1);
    start(g_current_view.screen_place, line, seen.size());
    if (shapes.width <= 0 || shapes.height <= 0)
        return;
    {
        Kept<decltype(g_draw_faces)> faces(g_draw_faces, take_faces);
        Kept<decltype(g_mouse_on_faces)> mouse(g_mouse_on_faces, take_no_mouse);
        Kept<Matrix> node(g_node_to_map);
        Kept<int> size(g_matrix_stack_size), direction(g_node_direction), barrel(g_barrel_tilt), turn(g_view_turn);
        Kept<int> image(g_texture_image_index), over(g_image_over_view, 0), clock(g_texture_clock);
        filled = 0;
        for (const Seen &one : seen) {
            filled++;
            take_shape(one.object, one.height);
        }
    }
    g_set_textured(0);
    g_set_fog(0);
    g_test_depth(0);
    g_write_depth(0);
    g_blend_alpha();
    draw_shapes(line, rim);
    g_blend_off();
    g_write_depth(1);
    g_test_depth(1);
    g_set_fog(1);
    clear();
}

}

bool shows_underground()
{
    if (shown < 0) {
        platform::Setting value;
        shown = !platform::read_setting(Root::Player, key().c_str(), NAME, &value) || value.is_text || value.number;
    }
    return shown && !original_pixels();
}

void show_underground(bool on)
{
    shown = on;
    platform::write_number(Root::Player, key().c_str(), NAME, on);
}

}

extern "C" void moon_draw_underground()
{
    if (g_game_state != GAME_EDITOR && render::shows_underground())
        render::draw();
}
