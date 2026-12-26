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
    shape_pixels.assign(1, 0);          // (a word before the first shape, and one after each)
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

// Where an edge is in a row, and how far it goes to the next: in 2^32ths of a pixel
struct Edge {
    int64_t x, step;

    // Between two corners, from the row that's the first of so many
    Edge(Point from, Point to, int row, int rows)
    {
        const double ONE = 4294967296.0;
        double slope = to.y > from.y ? ((double)to.x - from.x) / ((double)to.y - from.y) : 0;
        x = (int64_t)((from.x + (row - (double)from.y) * slope) * ONE);
        step = rows > 1 ? (int64_t)(slope * ONE) : 0;       // (in a single row it may be any size)
    }
};

// The pixels between two edges, from one row to before another
void fill_between(const Shape &shape, Edge left, Edge right, int from, int to)
{
    Pixels *row = row_of(shape, from - shape.top) - shape.word;
    for (int y = from; y < to; y++, row += shape.words) {
        int first = std::max((int)((left.x + 0xffffffff) >> 32), 0);
        int last = std::min((int)(right.x >> 32), view.width - 1);
        if (first <= last)
            set_pixels(row, first, last);
        left.x += left.step;
        right.x += right.step;
    }
}

// The pixels whose middles, at whole numbers, are in a triangle
void fill(const Shape &shape, const Triangle &triangle)
{
    Point a = triangle.corners[0], b = triangle.corners[1], c = triangle.corners[2];
    int from = std::max(up(a.y), 0), to = std::min(down(c.y) + 1, view.height);
    if (from >= to)
        return;
    bool is_long_left = (b.x - a.x) * (c.y - a.y) > (c.x - a.x) * (b.y - a.y);
    // Above the middle corner, and from there on
    int middle = std::clamp(up(b.y), from, to);
    const Point ends[2][2] = {{a, b}, {b, c}};
    const int rows[3] = {from, middle, to};
    for (int i = 0; i < 2; i++)
        if (int count = rows[i + 1] - rows[i]) {
            Edge whole(a, c, rows[i], count), part(ends[i][0], ends[i][1], rows[i], count);
            fill_between(shape, is_long_left ? whole : part, is_long_left ? part : whole, rows[i], rows[i + 1]);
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
        shape_pixels.resize(shape.at + (size_t)shape.words * (size_t)shape.rows + 1);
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
    void start(DWORD with) { colour = with; }

    // The next row's, whose last word has room; first: the place of the first word on the view
    void add(const Pixels *row, int words, int first, int y)
    {
        now.clear();
        old = 0;
        Pixels carried = 0;
        int from = 0;
        bool is_in = false;
        for (int i = 0; i < words; i++) {
            Pixels changes = row[i] ^ (row[i] << 1 | carried);      // where pixels begin and end
            carried = row[i] >> (IN_WORD - 1);
            for (; changes; changes &= changes - 1) {
                int at = first + i * IN_WORD + __builtin_ctzll(changes);
                if (is_in)
                    go_on(from, at, y);
                from = at;
                is_in = !is_in;
            }
        }
        for (; old < before.size(); old++)
            draw(before[old], y);
        before.swap(now);
    }

    void end(int y)
    {
        for (const Run &run : before)
            draw(run, y);
        before.clear();
    }

private:
    struct Run { int from, to, top; };
    DWORD colour = 0;
    std::vector<Run> before, now;       // the last row's and this one's, from left to right
    size_t old = 0;                     // of the last row's, the first that isn't done with

    void go_on(int from, int to, int y)
    {
        int top = y;
        for (; old < before.size() && before[old].from < to; old++) {
            if (before[old].from == from && before[old].to == to)
                top = before[old].top;
            else
                draw(before[old], y);
        }
        now.push_back({from, to, top});
    }

    void draw(const Run &run, int bottom) const
    {
        g_draw_rectangle((float)(view.left + run.from), (float)(view.left + run.to), (float)(view.top + run.top),
                         (float)(view.top + bottom), 0, 0, 0, 0, colour, NEAREST);
    }
};

// Words of a row and of those about it, by which a pixel's neighbours are found
struct Near {
    const Pixels *own, *above, *below;  // (own: the words before the first and after the last are empty)
    int by;                             // so many pixels away

    Pixels left(int i) const { return own[i] << by | own[i - 1] >> (IN_WORD - by); }
    Pixels right(int i) const { return own[i] >> by | own[i + 1] << (IN_WORD - by); }
    Pixels all(int i) const { return above[i] & below[i] & left(i) & right(i); }
    Pixels any(int i) const { return above[i] | below[i] | left(i) | right(i); }
};

// At a vehicle's edge the line, so many pixels wide; next to it, where no vehicle is, the rim
void draw_shape(const Shape &shape, DWORD colour, int line, int rim)
{
    static std::vector<Pixels> room;
    static Rows shades, lines, rims;
    const int words = shape.words, first = shape.word * IN_WORD;
    room.assign((size_t)words * 5, 0);
    const Pixels *empty = room.data();
    Pixels *inside = &room[(size_t)words], *shade = inside + words, *edge = shade + words, *dark = edge + words;
    for (int i = 0; i < words; i++)
        inside[i] = view.inside(shape.word + i);
    shades.start(colour | SHADE << 24);
    lines.start(colour | LINE << 24);
    rims.start(RIM << 24);
    auto at = [&](int row) { return row >= 0 && row < shape.rows ? row_of(shape, row) : empty; };
    int from = std::max(-shape.top, 0), to = std::min(shape.rows, view.height - shape.top);
    for (int row = from; row < to; row++) {
        const Pixels *own = at(row);
        Near in_line = {own, at(row - line), at(row + line), line}, in_rim = {own, at(row - rim), at(row + rim), rim};
        Pixels *taken = view.row(shape.top + row) + shape.word;
        for (int i = 0; i < words; i++) {
            shade[i] = own[i] & in_line.all(i);
            edge[i] = own[i] & ~shade[i];
            dark[i] = in_rim.any(i) & ~taken[i] & inside[i];
            taken[i] |= dark[i];
        }
        shades.add(shade, words, first, shape.top + row);
        lines.add(edge, words, first, shape.top + row);
        rims.add(dark, words, first, shape.top + row);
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
