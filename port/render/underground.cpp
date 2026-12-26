// The vehicles in the tunnels, seen from the surface.
//
// The original draws either layer and nothing of the other. Here each vehicle
// of the tunnels that the player sees is drawn by the game's own mesh code
// with other functions in the renderer's table for that long, so that its
// faces come here and not to the card. They're filled into a picture of a bit a
// pixel, one for each vehicle; and that is drawn as rectangles: a thin shade, a
// bright line round each vehicle, and a dark one round that, for bright ground.
// Neither renderer needs anything new for it.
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

// 64 pixels of a row, the lowest bit the leftmost
typedef uint64_t Pixels;
const int IN_WORD = 64;

// The view on the screen, and which of its pixels are some vehicle's. Each row has
// a word more on either side, for what's looked at beyond the edges
struct View {
    int left, top, width, height;
    int words;                          // a row's, without those two
    std::vector<Pixels> taken;

    Pixels *row(int y) { return &taken[(size_t)y * (size_t)(words + 2) + 1]; }
    // The pixels of a word that are in the view
    Pixels inside(int word) const
    {
        if (word < 0 || word >= words)
            return 0;
        int more = width - word * IN_WORD;
        return more >= IN_WORD ? ~(Pixels)0 : ((Pixels)1 << more) - 1;
    }
};
View view;

// A vehicle's pixels: a part of the view in whole words, with room around for the line
struct Shape {
    int word, words, top, rows;
    size_t at;                          // of the first in shape_pixels

    bool is_empty() const { return rows == 0; }
};
std::vector<Pixels> shape_pixels;
std::vector<Shape> shapes;

Pixels *row_of(const Shape &shape, int row) { return &shape_pixels[shape.at + (size_t)row * (size_t)shape.words]; }

struct Point { float x, y; };

// The whole number at or above, at or below (the library's are calls, which showed)
int up(float value)
{
    int whole = (int)value;
    return whole + ((float)whole < value);
}
int down(float value)
{
    int whole = (int)value;
    return whole - ((float)whole > value);
}

struct Triangle { Point corners[3]; };  // the highest first
std::vector<Triangle> triangles;        // of the vehicle that's being taken

void start(const RECT &place)
{
    view.left = place.left;
    view.top = place.top;
    view.width = std::max<int>(place.right - place.left, 0);
    view.height = std::max<int>(place.bottom - place.top, 0);
    view.words = (view.width + IN_WORD - 1) / IN_WORD;
    view.taken.resize((size_t)(view.words + 2) * (size_t)view.height);  // (what's there is clear)
    shape_pixels.clear();
    shapes.clear();
}

// The pixels of a row from one to another, both in it, set
void set_pixels(Pixels *row, int from, int to)
{
    int first = from / IN_WORD, last = to / IN_WORD;
    Pixels start = ~(Pixels)0 << from % IN_WORD, end = ~(Pixels)0 >> (IN_WORD - 1 - to % IN_WORD);
    if (first == last) {
        row[first] |= start & end;
        return;
    }
    row[first] |= start;
    for (int word = first + 1; word < last; word++)
        row[word] = ~(Pixels)0;
    row[last] |= end;
}

float slope(Point from, Point to) { return to.y > from.y ? (to.x - from.x) / (to.y - from.y) : 0; }

// The pixels whose middles, at whole numbers, are in a triangle
void fill(const Shape &shape, const Triangle &triangle)
{
    Point a = triangle.corners[0], b = triangle.corners[1], c = triangle.corners[2];
    int from = std::max(up(a.y), 0), to = std::min(down(c.y), view.height - 1);
    if (from > to)
        return;
    float long_side = slope(a, c), upper = slope(a, b), lower = slope(b, c);
    for (int y = from; y <= to; y++) {
        float one = a.x + ((float)y - a.y) * long_side;
        float other = (float)y < b.y ? a.x + ((float)y - a.y) * upper : b.x + ((float)y - b.y) * lower;
        int first = std::max(up(std::min(one, other)), 0);
        int last = std::min(down(std::max(one, other)), view.width - 1);
        if (first <= last)
            set_pixels(row_of(shape, y - shape.top) - shape.word, first, last);
    }
}

// The triangles made the next vehicle's shape, without what's behind those before it
void end_shape(int margin)
{
    float left = 1e6f, right = -1e6f, top = 1e6f, bottom = -1e6f;
    for (const Triangle &triangle : triangles) {
        for (const Point &corner : triangle.corners) {
            left = std::min(left, corner.x);
            right = std::max(right, corner.x);
        }
        top = std::min(top, triangle.corners[0].y);
        bottom = std::max(bottom, triangle.corners[2].y);
    }
    int first = std::max(up(left), 0), last = std::min(down(right), view.width - 1);
    int first_row = std::max(up(top), 0), last_row = std::min(down(bottom), view.height - 1);
    Shape shape = {};
    if (!triangles.empty() && first <= last && first_row <= last_row) {
        shape.word = first / IN_WORD - 1;
        shape.words = last / IN_WORD + 2 - shape.word;
        shape.top = first_row - margin;
        shape.rows = last_row + margin + 1 - shape.top;
        shape.at = shape_pixels.size();
        shape_pixels.resize(shape.at + (size_t)shape.words * (size_t)shape.rows);
        for (const Triangle &triangle : triangles)
            fill(shape, triangle);
        for (int y = first_row; y <= last_row; y++) {
            Pixels *own = row_of(shape, y - shape.top), *taken = view.row(y) + shape.word;
            for (int i = 0; i < shape.words; i++) {
                own[i] &= ~taken[i];
                taken[i] |= own[i];
            }
        }
    }
    shapes.push_back(shape);
    triangles.clear();
}

// What was taken of the view made free again
void clear()
{
    for (const Shape &shape : shapes)
        for (int y = std::max(shape.top, 0); y < std::min(shape.top + shape.rows, view.height); y++)
            std::fill_n(view.row(y) + shape.word, shape.words, (Pixels)0);
}

// --- a mesh's faces, taken ------------------------------------------------------------------------

struct Corner : Point { bool is_off; };
std::vector<Corner> corners;            // of the node that's drawn

// What's see-through or shines by itself has no shape: flames, lights' glow
bool has_shape(const Texture *texture) { return !(texture->texture_flags & (TEXTURE_HAS_ALPHA | TEXTURE_IS_UNLIT)); }

// In g_project_vertices' place: where they are on the view, as there, but no light
// on them. 0, so that the pointer isn't on them: a click finds what it did
int __stdcall take_corners(const MeshNode *node)
{
    if (!has_shape(node->texture))
        return 0;
    // (the camera never leans to a side: across doesn't need the height)
    Matrix all;
    for (int i = 0; i < 4; i++)
        for (int axis = 0; axis < 3; axis++) {
            const float *from = g_node_to_map.rows[i];
            all.rows[i][axis] = from[0] * g_map_to_camera.rows[0][axis] + from[1] * g_map_to_camera.rows[1][axis]
                + (axis ? from[2] * g_map_to_camera.rows[2][axis] : 0) + (i == 3 ? g_map_to_camera.rows[3][axis] : 0);
        }
    const float BEYOND = 200;
    float middle_x = g_screen_middle_x - (float)view.left;
    float middle_y = g_screen_height_float - g_screen_middle_y - (float)view.top;
    float right = g_screen_width_float - (float)view.left + BEYOND;
    float bottom = g_screen_height_float - (float)view.top + BEYOND;
    corners.resize(node->vertices);
    for (unsigned i = 0; i < node->vertices; i++) {
        const FourVertices &four = node->elements[i >> 2];
        float x = four.positions[0][i & 3], y = four.positions[1][i & 3], z = four.positions[2][i & 3];
        float depth = x * all.rows[0][2] + y * all.rows[1][2] + z * all.rows[2][2] + all.rows[3][2];
        float scale = g_tile_pixels / depth;
        Corner &corner = corners[i];
        corner.x = middle_x + scale * (x * all.rows[0][0] + y * all.rows[1][0] + z * all.rows[2][0] + all.rows[3][0]);
        corner.y = middle_y - scale * (x * all.rows[0][1] + y * all.rows[1][1] + z * all.rows[2][1] + all.rows[3][1]);
        corner.is_off = !(depth >= 0.001f && depth <= 1 && corner.x >= -(float)view.left - BEYOND && corner.x <= right
                          && corner.y >= -(float)view.top - BEYOND && corner.y <= bottom);
    }
    return 0;
}

// In g_draw_faces' place
void __stdcall take_faces(Texture *texture, const MeshFaceArray *faces, int mask)
{
    if (!has_shape(texture))
        return;
    for (int i = 0; i < faces->count; i++) {
        const MeshFace &face = faces->elements[i];
        if (!(mask & face.face_flags))
            continue;
        const Corner &a = corners[face.vertices[0]], &b = corners[face.vertices[1]], &c = corners[face.vertices[2]];
        // (those turned away aren't drawn either: the renderer's faces_us, with y down)
        if (a.is_off || b.is_off || c.is_off || (b.x - a.x) * (c.y - b.y) > (c.x - b.x) * (b.y - a.y))
            continue;
        Triangle triangle = {{a, b, c}};
        Point *p = triangle.corners;
        if (p[1].y < p[0].y)
            std::swap(p[0], p[1]);
        if (p[2].y < p[1].y)
            std::swap(p[1], p[2]);
        if (p[1].y < p[0].y)
            std::swap(p[0], p[1]);
        triangles.push_back(triangle);
    }
}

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

// Those in the cells in sight, the nearest first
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
        return a.depth != b.depth ? a.depth < b.depth : std::less<PlacedObject *>()(a.object, b.object);
    });
    seen.erase(std::unique(seen.begin(), seen.end(), [](const Seen &a, const Seen &b) { return a.object == b.object; }),
               seen.end());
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

const DWORD SHADE = 0x58, LINE = 0xf0, RIM = 0x90;     // how much of each is seen, of 256

// Rows of pixels drawn in one colour. What goes on just as it is in the next row is one rectangle
class Rows {
public:
    explicit Rows(DWORD colour) : colour(colour) { open().clear(); }

    // The next row's; first: the place of the first word on the view
    void add(const Pixels *row, int words, int first, int y)
    {
        std::vector<Run> &before = open(), &now = next();
        now.clear();
        size_t old = 0;
        for (int i = 0; i < words;) {
            Pixels left = row[i];
            while (left) {
                int from = __builtin_ctzll(left), start = first + i * IN_WORD + from;
                Pixels gaps = ~left & ~(Pixels)0 << from;
                while (!gaps && ++i < words)
                    gaps = ~row[i];
                int to = i < words ? __builtin_ctzll(gaps) : 0;
                int end = first + i * IN_WORD + to;
                for (; old < before.size() && before[old].from < start; old++)
                    draw(before[old], y);
                int top = y;
                if (old < before.size() && before[old].from == start) {
                    if (before[old].to == end)
                        top = before[old].top;
                    else
                        draw(before[old], y);
                    old++;
                }
                now.push_back({start, end, top});
                left = i < words ? row[i] & ~(Pixels)0 << to : 0;
            }
            i++;
        }
        for (; old < before.size(); old++)
            draw(before[old], y);
        before.swap(now);
    }

    void end(int y)
    {
        for (const Run &run : open())
            draw(run, y);
        open().clear();
    }

private:
    struct Run { int from, to, top; };
    DWORD colour;
    std::vector<Run> runs[2];

    std::vector<Run> &open() { return runs[0]; }
    std::vector<Run> &next() { return runs[1]; }

    void draw(const Run &run, int bottom) const
    {
        g_draw_rectangle((float)(view.left + run.from), (float)(view.left + run.to), (float)(view.top + run.top),
                         (float)(view.top + bottom), 0, 0, 0, 0, colour, NEAREST);
    }
};

// A row's pixels whose neighbours so far to the left, or the right, are set
Pixels from_left(const Pixels *row, int i, int by)
{
    return row[i] << by | (i > 0 ? row[i - 1] >> (IN_WORD - by) : 0);
}
Pixels from_right(const Pixels *row, int i, int words, int by)
{
    return row[i] >> by | (i + 1 < words ? row[i + 1] << (IN_WORD - by) : 0);
}

// At a vehicle's edge the line, so many pixels wide; next to it, where no vehicle is, the rim
void draw_shape(const Shape &shape, DWORD colour, int line, int rim)
{
    static std::vector<Pixels> empty, parts[3];
    const int words = shape.words;
    empty.assign((size_t)words, 0);
    for (std::vector<Pixels> &part : parts)
        part.resize((size_t)words);
    Rows shades(colour | SHADE << 24), lines(colour | LINE << 24), rims(RIM << 24);
    auto at = [&](int row) { return row >= 0 && row < shape.rows ? row_of(shape, row) : empty.data(); };
    int from = std::max(-shape.top, 0), to = std::min(shape.rows, view.height - shape.top);
    for (int row = from; row < to; row++) {
        const Pixels *own = at(row), *above = at(row - line), *below = at(row + line);
        const Pixels *rim_above = at(row - rim), *rim_below = at(row + rim);
        Pixels *taken = view.row(shape.top + row) + shape.word;
        for (int i = 0; i < words; i++) {
            Pixels inner = own[i] & above[i] & below[i] & from_left(own, i, line) & from_right(own, i, words, line);
            Pixels near = rim_above[i] | rim_below[i] | from_left(own, i, rim) | from_right(own, i, words, rim);
            parts[0][(size_t)i] = inner;
            parts[1][(size_t)i] = own[i] & ~inner;
            parts[2][(size_t)i] = near & ~taken[i] & view.inside(shape.word + i);
            taken[i] |= parts[2][(size_t)i];
        }
        int first = shape.word * IN_WORD, y = shape.top + row;
        shades.add(parts[0].data(), words, first, y);
        lines.add(parts[1].data(), words, first, y);
        rims.add(parts[2].data(), words, first, y);
    }
    for (Rows *rows : {&shades, &lines, &rims})
        rows->end(shape.top + to);
}

void draw()
{
    find_seen();
    if (seen.empty())
        return;
    // Lines as thick on a large picture as on a small one
    int line = std::clamp((int)std::lround(g_screen_height_float / 600), 1, IN_WORD - 1), rim = std::max(line / 2, 1);
    start(g_current_view.screen_place);
    if (!view.width || !view.height)
        return;
    {
        Kept<decltype(g_project_vertices)> project(g_project_vertices, take_corners);
        Kept<decltype(g_draw_faces)> faces(g_draw_faces, take_faces);
        Kept<Matrix> node(g_node_to_map);
        Kept<int> size(g_matrix_stack_size), direction(g_node_direction), barrel(g_barrel_tilt), turn(g_view_turn);
        Kept<int> image(g_texture_image_index), over(g_image_over_view, 0), clock(g_texture_clock);
        for (const Seen &one : seen) {
            take_shape(one.object, one.height);
            end_shape(line);
        }
    }
    g_set_textured(0);
    g_set_fog(0);
    g_test_depth(0);
    g_write_depth(0);
    g_blend_alpha();
    for (size_t i = 0; i < shapes.size(); i++)
        if (!shapes[i].is_empty())
            draw_shape(shapes[i], colour_of(seen[i].object), line, rim);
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
