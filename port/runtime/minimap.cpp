// The minimap, drawn anew in every frame and as sharp as the screen. The
// original keeps a picture of a point a tile (or one for several), and hands
// what changed in it to the renderer every 11th tick (src/mapdraw.cpp's
// update_map). That one is still kept, as a save has what it shows and its walks
// let go of objects that are gone, but isn't shown unless it's asked for
// (moon_minimap_is_live).
//
// The ground is a picture of its own that changes where the tiles did: their
// heights are the finest that the game has, so what's between two of them is
// worked out for each point. Over it come the part that the camera sees, and a mark
// for each object where it is just now. Which objects the player may see is
// asked of the game's own code (PlacedObject::show_on_tile).
//
// All of it is read while a frame is drawn, when the ticks wait, and nothing of
// the game's is written.
#include <algorithm>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <tuple>
#include <vector>
#include "../platform/clock.h"
#include "../platform/error.h"
#include <windows.h>
#include "../../src/levels.h"
#include "../../src/mapview.h"
#include "../../src/objectkind.h"
#include "../../src/port.h"
#include "../../src/renderer.h"
#include "../../src/spans.h"
#include "../../src/terrain.h"
#include "../../src/unit.h"
#include "../../src/view.h"
#include "runtime.h"

#undef min                              // windows.h has them as macros
#undef max

extern "C" BYTE g_terrain_kinds[256][256];

namespace {

const int TILES = 256;                  // the map's tiles across and down
const int CELL = 4;                     // a cell's
const int LIVE = 1;                     // an object's flag
enum {                                  // Level::map_bits, as in src/mapdraw.cpp
    SHOWS_GROUND = 7,
    BY_KIND = 1, BY_HEIGHT = 2, BY_HEIGHT_TOO = 3, BY_TERRAIN = 4, TUNNELS = 5,
    SHOWS_SPOTS = 8,
    SHOWS_SEEN = 0x10,
    SHOWS_SURFACE = 0x20,
    SHOWS_TUNNELS = 0x40
};
const int A_SPOT = 0x71;                // the least of g_resources that is one
const int NOTHING_THERE = 18;           // of the last row of g_map_shades: what isn't shown,
const int OPEN_TUNNEL = 16, ROCK = 17;
const DWORD SOLID = 0xff000000;
const DWORD SHOT_COLOUR = SOLID | 0xffffff;

// Where the level is on the picture
struct Fit {
    int left = 0, top = 0, right = 0, bottom = 0;       // the tiles there are on it
    float scale = 0;                    // how many points a tile has
    float at_x = 0, at_y = 0;           // the first tile's corner

    auto all() const { return std::tie(left, top, right, bottom, scale); }
};

// What the whole ground hangs on
struct Shown {
    const Level *level = nullptr;
    unsigned bits = 0;
    WORD player = 0;
    int base = 0, step = 0, liquid = 0;
    Fit fit;

    bool operator==(const Shown &other) const
    {
        return std::tie(level, bits, player, base, step, liquid) == std::tie(other.level, other.bits, other.player,
                                                                             other.base, other.step, other.liquid)
            && fit.all() == other.fit.all();
    }
};

// What a tile's ground hangs on
struct Tile {
    WORD height, water;
    BYTE kind, spot, is_seen, unused;

    bool operator==(const Tile &other) const { return !memcmp(this, &other, sizeof *this); }
};

struct Mark {
    int rank;                           // the higher is over the lower
    float left, top, right, bottom;     // in tiles; the same: a point, drawn as large as size says
    float size;                         // in tiles
    int least;                          // and in points, at least
    DWORD colour;
};

Texture *texture;                       // 0: none yet
int side;                               // its width and height
Shown shown;
Tile tiles[TILES][TILES];
std::vector<DWORD> ground, picture;
std::vector<Mark> marks;
const PlacedObject *asked;              // the object that's asked where it is, or 0
int64_t took, longest;                  // the time spent on it since it was last told,
int times;                              // and how often it was drawn

// --- the ground ---------------------------------------------------------------------

struct Rgb {
    float parts[3];
};

Rgb rgb(DWORD colour)
{
    return {{(float)(colour & 0xff), (float)(colour >> 8 & 0xff), (float)(colour >> 16 & 0xff)}};
}

float mixed(float a, float b, float share) { return a + (b - a) * share; }

Rgb mixed(const Rgb &a, const Rgb &b, float share)
{
    return {{mixed(a.parts[0], b.parts[0], share), mixed(a.parts[1], b.parts[1], share),
             mixed(a.parts[2], b.parts[2], share)}};
}

DWORD packed(const Rgb &colour)
{
    return (DWORD)(colour.parts[0] + 0.5f) | (DWORD)(colour.parts[1] + 0.5f) << 8
        | (DWORD)(colour.parts[2] + 0.5f) << 16 | SOLID;
}

float within_one(float share) { return std::min(std::max(share, 0.0f), 1.0f); }

// A row of the shades, between two of them
Rgb shade(int row, float place)
{
    place = std::min(place, SHADES - 1.0f);
    int index = std::min((int)place, SHADES - 2);
    return mixed(rgb(g_map_shades[row][index]), rgb(g_map_shades[row][index + 1]), place - index);
}

Rgb shade_of_height(int mode, float height, float water)
{
    const int first = mode == BY_HEIGHT_TOO ? 3 : 0;
    if (height < water)
        return shown.liquid >= 2 ? rgb(g_map_shades[7][SHADE_WATER])
                                 : shade(first + 2, (water - height) / shown.step);
    float steps = (height - shown.base) / shown.step;
    if (steps >= 0)
        return shade(first, steps);
    if (steps > -1)                     // (the lower shades start at 1)
        return mixed(rgb(g_map_shades[first][0]), rgb(g_map_shades[first + 1][1]), -steps);
    return shade(first + 1, -steps);
}

// Four neighbours and how near they are
struct Between {
    int x, y, next_x, next_y;
    float across, down;

    Between(float u, float v)
        : x(std::clamp((int)floorf(u), shown.fit.left, shown.fit.right - 1)),
          y(std::clamp((int)floorf(v), shown.fit.top, shown.fit.bottom - 1)),
          next_x(std::min(x + 1, TILES - 1)), next_y(std::min(y + 1, TILES - 1)),
          across(within_one(u - x)), down(within_one(v - y))
    {
    }

    template <class Of>
    auto of(Of value) const
    {
        return mixed(mixed(value(tiles[y][x]), value(tiles[y][next_x]), across),
                     mixed(value(tiles[next_y][x]), value(tiles[next_y][next_x]), across), down);
    }
};

DWORD ground_at(float u, float v)
{
    const Rgb nothing = rgb(g_map_shades[7][NOTHING_THERE]);
    if (u < shown.fit.left || v < shown.fit.top || u >= shown.fit.right || v >= shown.fit.bottom)
        return packed(nothing);
    const Between corners(u, v), middles(u - 0.5f, v - 0.5f);
    // Nothing shows in a tile that isn't seen: the edge is in the one beside it
    float seen = middles.of([](const Tile &tile) { return (float)tile.is_seen; }) * 2 - 1;
    if (seen <= 0 || !tiles[corners.y][corners.x].is_seen)
        return packed(nothing);
    const int mode = shown.bits & SHOWS_GROUND;
    Rgb colour;
    if (shown.bits & SHOWS_SPOTS && mode
        && corners.of([](const Tile &tile) { return (float)tile.spot; }) >= A_SPOT) {
        colour = rgb(g_map_shades[6][SHADES - 1]);
    } else if (mode == BY_HEIGHT || mode == BY_HEIGHT_TOO) {
        colour = shade_of_height(mode, corners.of([](const Tile &tile) { return (float)tile.height; }),
                                 corners.of([](const Tile &tile) { return (float)tile.water; }));
    } else if (mode) {
        colour = middles.of([](const Tile &tile) { return rgb(g_map_shades[7][tile.kind]); });
    } else {
        const Tile &tile = tiles[corners.y][corners.x];
        colour = rgb(tile.height < tile.water ? g_map_shades[7][tile.kind] : g_map_shades[6][tile.spot >> 1]);
    }
    return packed(mixed(nothing, colour, std::min(seen, 1.0f)));
}

Tile tile_now(int x, int y)
{
    const int mode = shown.bits & SHOWS_GROUND, layer = mode == TUNNELS;
    Tile tile = {g_ground_height[y][x], (WORD)(g_water_height[y][x] & 0x1fff), 0, g_resources[y][x], 0, 0};
    const bool is_wet = tile.height < tile.water;
    if (mode == BY_KIND)
        tile.kind = g_tiles[y][x] & 0xf;
    else if (mode == TUNNELS)
        tile.kind = g_tiles[y][x] & 0x80000 ? OPEN_TUNNEL : ROCK;
    else if (mode == 0 || mode == BY_TERRAIN)
        tile.kind = is_wet ? SHADE_FLAT_WATER + shown.liquid : SHADE_GROUND + (g_terrain_kinds[y][x] & 7);
    const bool is_drawn = shown.bits & (layer ? SHOWS_TUNNELS : SHOWS_SURFACE)
        && mode <= TUNNELS && (mode || shown.bits & SHOWS_SPOTS);
    tile.is_seen = is_drawn && !(shown.bits & SHOWS_SEEN && g_unseen_cells[layer][y / CELL][x / CELL] & shown.player);
    return tile;
}

// The points of a row of the picture that show tiles of a column on, and the other way
int point_of(float at, float first, float tile) { return (int)ceilf((tile - first) * shown.fit.scale + at - 0.5f); }

// What changed since the last frame, drawn again
void draw_ground(bool all)
{
    const Fit &fit = shown.fit;
    int from[TILES], to[TILES];
    bool changed = all;
    for (int y = fit.top; y < std::min(fit.bottom + 1, TILES); y++) {
        from[y] = TILES;
        to[y] = -1;
        for (int x = fit.left; x < std::min(fit.right + 1, TILES); x++) {
            Tile now = tile_now(x, y);
            if (now == tiles[y][x])
                continue;
            tiles[y][x] = now;
            from[y] = std::min(from[y], x);
            to[y] = x;
            changed = true;
        }
    }
    if (!changed)
        return;
    for (int row = 0; row < side; row++) {
        const float v = fit.top + (row + 0.5f - fit.at_y) / fit.scale;
        int first = 0, end = side;
        if (!all) {
            // (a tile is in what's between it and those around it)
            int left = TILES, right = -1;
            const int y = (int)floorf(v);
            for (int near = std::max(y - 1, fit.top); near <= std::min({y + 1, fit.bottom, TILES - 1}); near++) {
                left = std::min(left, from[near]);
                right = std::max(right, to[near]);
            }
            if (right < 0)
                continue;
            first = std::max(point_of(fit.at_x, fit.left, left - 1.5f), 0);
            end = std::min(point_of(fit.at_x, fit.left, right + 2.5f), side);
        }
        for (int column = first; column < end; column++)
            ground[row * side + column] = ground_at(fit.left + (column + 0.5f - fit.at_x) / fit.scale, v);
    }
}

// --- what's over it --------------------------------------------------------------------

// What the camera sees is twice as light. The game marks the tiles' corners in it
void light_view()
{
    if (!current_view() || current_view_level() != shown.level || g_drawn_left < 0)
        return;
    const Fit &fit = shown.fit;
    const int left = std::max(g_drawn_left, fit.left), right = std::min(g_drawn_right, fit.right);
    const int top = std::max(g_drawn_top, fit.top), bottom = std::min(g_drawn_bottom, fit.bottom);
    if (left >= right || top >= bottom)
        return;
    auto is_seen = [&](int x, int y) {
        return x >= g_drawn_left && x <= std::min(g_drawn_right, TILES - 1) && y >= g_drawn_top
                && y <= std::min(g_drawn_bottom, TILES - 1) && g_cell_marks[x][y] & 6 ? 1.0f : 0.0f;
    };
    const int last_column = std::min(point_of(fit.at_x, fit.left, right), side);
    const int last_row = std::min(point_of(fit.at_y, fit.top, bottom), side);
    for (int row = std::max(point_of(fit.at_y, fit.top, top), 0); row < last_row; row++) {
        const float v = fit.top + (row + 0.5f - fit.at_y) / fit.scale;
        const int y = (int)v;
        for (int column = std::max(point_of(fit.at_x, fit.left, left), 0); column < last_column; column++) {
            const float u = fit.left + (column + 0.5f - fit.at_x) / fit.scale;
            const int x = (int)u;
            const float seen = mixed(mixed(is_seen(x, y), is_seen(x + 1, y), u - x),
                                     mixed(is_seen(x, y + 1), is_seen(x + 1, y + 1), u - x), v - y);
            // The edge is where half of it is, and a point wide
            const float light = within_one((seen - 0.5f) * std::max(fit.scale, 1.0f) + 0.5f);
            if (light > 0) {
                DWORD &point = picture[row * side + column];
                Rgb colour = rgb(point);
                for (float &part : colour.parts)
                    part = std::min(part * (1 + light), 255.0f);
                point = packed(colour);
            }
        }
    }
}

enum { ON_GROUND, MOVES, FLIES, A_SHOT };

void look_for_marks()
{
    marks.clear();
    const Fit &fit = shown.fit;
    for (int row = fit.top / CELL; row <= (fit.bottom - 1) / CELL; row++) {
        for (int column = fit.left / CELL; column <= (fit.right - 1) / CELL; column++) {
            const CellArray *cell = g_cells[row * GRID_WIDTH + column];
            for (int i = 0; cell && i < cell->count; i++) {
                // (one that's no longer live is let go of by the game's own walks, not here)
                if (!(cell->elements[i]->flags & LIVE))
                    continue;
                PlacedObject *object = (PlacedObject *)((MapObject *)cell->elements[i])->vehicle();
                if (!object)
                    continue;
                const int layer = object->position.layer();
                if (!(shown.bits & (layer ? SHOWS_TUNNELS : SHOWS_SURFACE)))
                    continue;
                if (IS_A(object, OBJECT_SHOT)) {
                    const float x = object->position.x / 256.0f, y = object->position.y / 256.0f;
                    if (object->is_seen_by(g_sight_shown_bit) && layer < 2
                        && !(g_unseen_cells[layer][(int)y / CELL][(int)x / CELL] & shown.player))
                        marks.push_back({A_SHOT, x, y, x, y, 0.5f, 1, SHOT_COLOUR});
                    continue;
                }
                asked = object;
                object->show_on_tiles(1);
                asked = nullptr;
            }
        }
    }
    std::stable_sort(marks.begin(), marks.end(), [](const Mark &a, const Mark &b) { return a.rank < b.rank; });
}

void draw_marks()
{
    const Fit &fit = shown.fit;
    for (const Mark &mark : marks) {
        int left = point_of(fit.at_x, fit.left, mark.left), top = point_of(fit.at_y, fit.top, mark.top);
        int right, bottom;
        if (mark.size > 0) {
            // As many points whatever is under it, so that it doesn't flicker as it moves
            const int size = std::max((int)lroundf(mark.size * fit.scale), mark.least);
            left = (int)lroundf((mark.left - fit.left) * fit.scale + fit.at_x - size / 2.0f);
            top = (int)lroundf((mark.top - fit.top) * fit.scale + fit.at_y - size / 2.0f);
            right = left + size;
            bottom = top + size;
        } else {
            right = std::max(point_of(fit.at_x, fit.left, mark.right), left + mark.least);
            bottom = std::max(point_of(fit.at_y, fit.top, mark.bottom), top + mark.least);
        }
        for (int row = std::max(top, 0); row < std::min(bottom, side); row++)
            for (int column = std::max(left, 0); column < std::min(right, side); column++)
                picture[row * side + column] = mark.colour;
    }
}

// --- the whole of it -------------------------------------------------------------------

// One way across the picture: the tiles without the border are as large as fits, in
// the middle, and where that leaves room there's as much of the border as goes in
void place(int edge, int far_edge, int border, float scale, int &first, int &end, float &at)
{
    first = edge + border;
    end = far_edge - border;
    at = (side - (end - first) * scale) / 2;
    const int more = (int)ceilf(at / scale);
    const int before = std::min(more, first - std::max(edge, 0));
    first -= before;
    at -= before * scale;
    end = std::min({end + more, far_edge, TILES});
}

Fit fit_of(const Level *level)
{
    const RECT &edges = level->edges;
    const int border = level->border;
    const int across = edges.right - edges.left - 2 * border, down = edges.bottom - edges.top - 2 * border;
    Fit fit;
    if (across <= 0 || down <= 0 || side <= 0)
        return fit;
    fit.scale = (float)side / std::max(across, down);
    place(edges.left, edges.right, border, fit.scale, fit.left, fit.right, fit.at_x);
    place(edges.top, edges.bottom, border, fit.scale, fit.top, fit.bottom, fit.at_y);
    return fit;
}

Shown shown_now()
{
    const Level *level = g_map_level;
    if (!level || !g_shown_player || (int)level->map_bits < 0)
        return Shown();
    return {level, level->map_bits, g_shown_player->player_bit, level->map_base_height,
            std::max(level->map_colour_height, 1), level->header.liquid, fit_of(level)};
}

}

// MOON_ORIGINAL_MINIMAP=1: the original's, in its place and size, for a test that
// clicks on it or compares the windows
bool moon_minimap_is_live()
{
    static const bool asked = getenv("MOON_ORIGINAL_MINIMAP") != nullptr;
    return !asked && !original_pixels();
}

Texture *moon_minimap_texture(int size)
{
    if (texture && side == size)
        return texture;
    moon_forget_minimap();
    side = size;
    texture = make_texture(size, size, 1, 0, 0);
    ground.assign((size_t)size * size, SOLID);
    picture = ground;
    shown = Shown();
    return texture;
}

void moon_forget_minimap()
{
    if (texture)
        texture->release_reference();
    texture = nullptr;
    side = 0;
}

bool moon_take_mark(unsigned kind, unsigned player, int x, int y)
{
    if (!asked)
        return false;
    const DWORD colour = g_map_mark_colours[player][g_map_colour_by_kind[kind >> 4]] | SOLID;
    const bool flies = kind == 0x20;
    if (flies || kind == 0x10) {
        const float at_x = asked->position.x / 256.0f, at_y = asked->position.y / 256.0f;
        marks.push_back({flies ? FLIES : MOVES, at_x, at_y, at_x, at_y, 1.3f, 2, colour});
    } else {
        marks.push_back({ON_GROUND, (float)x, (float)y, x + 1.0f, y + 1.0f, 0, 1, colour});
    }
    return true;
}

void moon_draw_minimap()
{
    if (!texture || !g_map_scroller)
        return;
    const int64_t began = platform::clock_now();
    const Shown now = shown_now();
    const bool all = !(now == shown);
    shown = now;
    if (shown.fit.scale > 0) {
        draw_ground(all);
        picture = ground;
        light_view();
        look_for_marks();
        draw_marks();
    } else if (all) {
        std::fill(ground.begin(), ground.end(), (DWORD)g_map_shades[7][NOTHING_THERE] | SOLID);
        picture = ground;
    }
    TextureImage &image = texture->texture_images.elements[0];
    if (memcmp(image.pixels, picture.data(), picture.size() * sizeof(DWORD)) != 0) {
        memcpy(image.pixels, picture.data(), picture.size() * sizeof(DWORD));
        image.forget_upload();
    }
    const int64_t now_took = platform::clock_now() - began;
    took += now_took;
    longest = std::max(longest, now_took);
    times++;
}

void moon_tell_minimap()
{
    const double A_MILLISECOND = platform::CLOCK_RATE / 1000.0;
    if (times)
        platform::log_line("the minimap: %d times, %.3f ms each, %.3f ms at most", times, took / A_MILLISECOND / times,
                           longest / A_MILLISECOND);
    took = longest = times = 0;
}

Level *moon_minimap_tiles(int *x, int *y, int *last_x, int *last_y)
{
    const Fit fit = g_map_level ? fit_of(g_map_level) : Fit();
    if (fit.scale <= 0)
        return 0;
    const float u = fit.left + (*x + 0.5f - fit.at_x) / fit.scale;
    const float v = fit.top + (*y + 0.5f - fit.at_y) / fit.scale;
    const RECT &edges = g_map_level->edges;
    if (u < edges.left + 1 || v < edges.top + 1 || u >= edges.right - 1 || v >= edges.bottom - 1)
        return 0;                       // (as map_tiles_at_point has it)
    *x = *last_x = (int)u;
    *y = *last_y = (int)v;
    return g_map_level;
}
