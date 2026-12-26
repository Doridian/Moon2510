// The map view drawn: its colours read, its surfaces made, the level's tiles
// and the marks of what stands on them put on the surfaces, and what the
// camera shows of it lit
#include <windows.h>
#include <string.h>
#include "mapview.h"
#include "renderer.h"
#include "names.h"
#include "lists.h"
#include "spans.h"
#include "terrain.h"
#include "levels.h"
extern "C" ScreenState g_panels_shown;
#include "view.h"

extern "C" HINSTANCE g_instance;
extern "C" PixelPointerArray g_map_surface_points;  // the surfaces' pixels
extern "C" NumberArray g_map_surfaces_changed;  // and whether they've changed

// The tiles to draw again, by cell, in order (WordArray's shape)
class SortedTileArray : public NumberArray {
public:
    int (__stdcall *is_before)(const unsigned *a, unsigned b);  // whether a comes first
};
extern "C" SortedTileArray g_map_tiles_to_draw;

extern "C" BYTE g_terrain_kinds[256][256];

enum {
    SURFACE = 32,                       // a surface's width and height
    PIXELS = SURFACE * SURFACE,
    // A pixel of the marks': whether one's there, or more, and a player's
    // colour; and whether the camera shows the ground's
    MARK_ONE = 0x1000000,
    MARK_MORE = 0x2000000,
    MARKS = 0x7000000,
    LIT = 0x8000000,
    // How a level's shown (its field_28)
    SHOWS_GROUND = 7,                   // 1 to 5, or neither
    SHOWS_SPOTS = 8,                    // g_resources
    SHOWS_SEEN = 0x10,                  // but for the cells the player's bit is set in
    SHOWS_SURFACE = 0x20,
    SHOWS_TUNNELS = 0x40,
    SHOWS_ALL_PLAYERS = 0x1000
};

static __forceinline DWORD *surface(int index)
{
    return g_map_surface_points.elements[index];
}

static __forceinline int surfaces()
{
    return g_map_surfaces_across * g_map_surfaces_across;
}

static __forceinline DWORD lighter(DWORD colour)
{
    return (colour | 0x800000) * 2;
}

static __forceinline DWORD darker(DWORD colour)
{
    return colour >> 1 & 0xff7fffff | 0x80000000;
}

// --- the colours -------------------------------------------------------------

static __forceinline void load(ByteText *out, unsigned id, char *text)
{
    unsigned length = LoadStringA(g_instance, id, text, 255);
    out->make_buffer(length);
    ByteText::Buffer *buffer = out->buffer;
    memcpy(buffer->text, text, length);
    buffer->length = length;
    buffer->text[length] = 0;
}

static __forceinline Texture *load_texture(unsigned id, char *directory, char *name)
{
    ByteText path;
    {
        ByteText format;
        load(&format, id & 0xffffff00, directory);
        ByteText file;
        load(&file, id, name);
        join_path_called(&path, format.buffer->text, file.buffer->text);
        file.release();
        file.buffer = 0;
        format.release();
        format.buffer = 0;
    }
    Texture *texture = find_texture(path.buffer->text);
    path.release();
    path.buffer = 0;
    return texture;
}

// The colours of the map, and the players': two textures, by the numbers of
// their names' resources
extern "C" int __stdcall load_map_colours(unsigned colours, unsigned players)
{
    char first[256];
    char second[256];
    Texture *texture = load_texture(colours, second, first);
    if (!texture)
        return 0;
    texture->writers++;
    memcpy(g_map_shades, texture->texture_images.elements[texture->image(0u)].pixels, sizeof g_map_shades);
    if (--texture->writers == 0)
        texture->texture_images.elements[texture->image(0u)].forget_upload();
    texture->release_reference();

    texture = load_texture(players, first, second);
    if (!texture)
        return 0;
    int size = texture->texture_images.elements[0].width
        * texture->texture_images.elements[texture->image(0u)].height;
    texture->writers++;
    memcpy(g_map_mark_colours, texture->texture_images.elements[texture->image(0u)].pixels, size
           * sizeof(DWORD));
    if (--texture->writers == 0)
        texture->texture_images.elements[texture->image(0u)].forget_upload();
    texture->release_reference();

    for (int row = 0; row < 8; row++) {
        for (int i = 0; i < SHADES; i++)
            g_map_shades[row][i] = (DWORD)g_map_shades[row][i] >> 1 & 0x7f7f7f | 0xff000000;
    }
    for (int n = 0; n < sizeof g_map_mark_colours / sizeof(DWORD); n++)
        g_map_mark_colours[0][n] = g_map_mark_colours[0][n] & 0xf0f0f0 | 0xf0000000;
    return 1;
}

// --- the surfaces ------------------------------------------------------------

static __forceinline void let_go()
{
    if (g_map_view_texture) {
        for (int i = 0; i < surfaces() * 2; i++)
            g_map_view_texture->release_image(i);
        set_texture(g_map_view_texture, 0);
    }
}

extern "C" int close_map()
{
    let_go();
#ifdef PORT
    moon_forget_minimap();
#endif
    g_map_scroller = 0;
    return 1;
}

// The surfaces made for a place to draw on, as many as cover it; those there
// were are let go of by the new number of them, as in the original
extern "C" int __stdcall make_map_surfaces(MapScroller *map)
{
    int across = (map->screen_place.right - map->screen_place.left + SURFACE - 1) / SURFACE;
    g_map_surfaces_across = (map->screen_place.bottom - map->screen_place.top + SURFACE - 1) / SURFACE;
    if (g_map_surfaces_across <= across)
        g_map_surfaces_across = across;
    let_go();
    g_map_scroller = map;
    Texture *texture = make_texture(SURFACE, SURFACE, surfaces() * 2, 0, 0);
    set_texture(g_map_view_texture, texture);
    texture->texture_flags |= 0x80;
    for (int n = 0; n < texture->texture_images.count; n++) {
        TextureImage *image = &texture->texture_images.elements[n];
        image->image_flags = image->image_flags & ~0x50 | 0x20;
    }
    array_set_size(&g_map_surface_points, surfaces() * 2);
    g_map_surfaces_changed.set_size_called(surfaces() * 2, -1, 1);
    int i;
    for (i = 0; i < surfaces() * 2; i++) {
        Texture *made = g_map_view_texture;
        int image = made->image_index(i);
        made->writers++;
        g_map_surface_points.elements[i] = made->texture_images.elements[image].pixels;
    }
    if (g_map_scroller && g_map_level)
        refresh();
    for (i = 0; i < surfaces() * 2; i++) {
        memset(surface(i), 0, PIXELS * sizeof(DWORD));
        g_map_surfaces_changed.elements[i] = 1;
    }
    g_shown_tiles.left = g_shown_tiles.top = g_shown_tiles.right = g_shown_tiles.bottom = 0;
    if (g_map_scroller && g_map_level && g_shown_player)
        redraw_map();
    return 1;
}

// --- where it's scrolled and how large it is ---------------------------------

// The map at a scale, about the same middle: so many points a tile, or below
// 0 so many tiles a point; 0 for all of the level
extern "C" int __stdcall set_map_scale(int scale)
{
    if (!g_map_level || !g_map_scroller)
        return 0;
    RECT tiles = g_map_level->edges;
    RECT room = g_map_scroller->inner_place();
    int edge = g_map_level->border;
    tiles.left += edge;
    tiles.top += edge;
    tiles.right -= edge;
    tiles.bottom -= edge;
#ifdef PORT
    // All of it is always shown, whatever a save from another screen says
    if (moon_minimap_is_live())
        scale = 0;
#endif
    if (scale == 0)
        scale = whole_map_scale();
    if (scale == -1)
        scale = 1;
    int old = g_map_level->map_scale;
    if (old == scale && scale != 0)
        return 1;
    int x, y;
    if (old > 0) {
        x = ((room.right - room.left) / 2 + g_shown_area.left) / old;
        y = ((room.bottom - room.top) / 2 + g_shown_area.top) / old;
    } else if (old < 0) {
        x = -(old / 2) - (room.right - room.left) / 2 * old + g_shown_area.left;
        y = -(old / 2) - (room.bottom - room.top) / 2 * old + g_shown_area.top;
    } else {
        x = (tiles.right + tiles.left) / 2;
        y = (tiles.bottom + tiles.top) / 2;
    }
    if (scale > 0) {
        room = g_map_scroller->screen_place;
        int width = (tiles.right - tiles.left) * scale;
        g_map_scroller->set_range_across(0, room.right - room.left < width
            ? tiles.right - (room.right - room.left) / scale - tiles.left : 0);
        int height = (tiles.bottom - tiles.top) * scale;
        g_map_scroller->set_range_upright(0, room.bottom - room.top < height
            ? tiles.bottom - (room.bottom - room.top) / scale - tiles.top : 0);
        // Again, with the room the bars leave
        room = g_map_scroller->inner_place();
        g_map_scroller->set_range_across(0, room.right - room.left < width
            ? tiles.right - (room.right - room.left) / scale - tiles.left : 0);
        g_map_scroller->set_range_upright(0, room.bottom - room.top < height
            ? tiles.bottom - (room.bottom - room.top) / scale - tiles.top : 0);
        room = g_map_scroller->inner_place();
        int right = tiles.right * scale;
        int bottom = tiles.bottom * scale;
        x -= (room.right - room.left) / scale / 2;
        int down = room.bottom - room.top;
        y -= down / scale / 2;
        if (x * scale - room.left + room.right > right)
            x = (right - room.right + room.left) / scale;
        if (y * scale - room.top + room.bottom > bottom)
            y = (bottom - room.bottom + room.top) / scale;
        if (x < tiles.left)
            x = tiles.left;
        if (y < tiles.top)
            y = tiles.top;
        int at = x * scale;
        if (at - room.left + room.right < right) {
            g_shown_area.left = at;
            g_shown_area.right = at + down;         // the height, in the original
        } else {
            g_shown_area.left = at - (room.right - width - room.left) / 2;
            g_shown_area.right = width + g_shown_area.left;
        }
        at = y * scale;
        if (at - room.top + room.bottom < bottom) {
            g_shown_area.top = at;
            g_shown_area.bottom = down + at;
        } else {
            g_shown_area.top = at - (room.bottom - height - room.top) / 2;
            g_shown_area.bottom = height + g_shown_area.top;
        }
        if (g_map_scroller->bar_across)
            g_map_scroller->bar_across->set_value(x - tiles.left, 1);
        if (g_map_scroller->bar_upright)
            g_map_scroller->bar_upright->set_value(y - tiles.top, 1);
    } else {
        g_map_scroller->set_range_across(0, 0);
        g_map_scroller->set_range_upright(0, 0);
        room = g_map_scroller->inner_place();
        int width = (room.right - room.left) * scale;       // below 0
        int height = (room.bottom - room.top) * scale;
        x += width / 2;
        y += height / 2;
        if (x - width > tiles.right)
            x = width + tiles.right;
        if (y - height > tiles.bottom)
            y = height + tiles.bottom;
        if (x < tiles.left)
            x = tiles.left;
        if (y < tiles.top)
            y = tiles.top;
        if (x - width >= tiles.right)
            x += (room.right - (tiles.left - tiles.right + scale + 1) / scale - room.left) * scale / 2;
        g_shown_area.left = x;
        g_shown_area.right = room.right - room.left + x;
        if (y - height >= tiles.bottom)
            y += (room.bottom - (tiles.top - tiles.bottom + scale + 1) / scale - room.top) * scale / 2;
        g_shown_area.top = y;
        g_shown_area.bottom = room.bottom - room.top + y;
    }
    g_map_level->map_scale = scale;
    redraw_map_area(-1, -1, -1, -1, -1, 1);
    g_map_scroller->set_texture(g_map_view_texture, g_map_surfaces_across);
    g_map_scroller->update();
    return 1;
}

// --- what's on it ------------------------------------------------------------

// Where a place is in the order of the tiles to draw again
static __forceinline int find_tile(unsigned value)
{
    int low = 0;
    int high = g_map_tiles_to_draw.count;
    while (low < high) {
        int middle = (low + high) / 2;
        if (g_map_tiles_to_draw.is_before((const unsigned *)&g_map_tiles_to_draw.elements[middle], value))
            low = middle + 1;
        else
            high = middle;
    }
    return low;
}

static __forceinline void insert_tile(int index, unsigned value)
{
    int size = g_map_tiles_to_draw.count;
    if (index < size) {
        g_map_tiles_to_draw.set_size_called(size + 1, -1, 1);
        move_bytes(&g_map_tiles_to_draw.elements[index + 1], &g_map_tiles_to_draw.elements[index],
                   (size - index) * sizeof(int));
        g_map_tiles_to_draw.elements[index] = 0;
    } else {
        g_map_tiles_to_draw.set_size_called(index + 1, -1, 1);
    }
    g_map_tiles_to_draw.elements[index] = value;
}

// An object's mark put on a tile, or taken away; where there are more, the
// tile is drawn again later (update_map)
extern "C" int __stdcall mark_on_map(BYTE kind, WORD players, BYTE player, int x, int y, int layer,
                                     int shown)
{
    if (!g_map_level || !g_map_scroller || !g_shown_player
        || !players && !(g_map_level->map_bits & SHOWS_ALL_PLAYERS))
        return 0;
    if (!(layer == 0 ? g_map_level->map_bits & SHOWS_SURFACE : g_map_level->map_bits & SHOWS_TUNNELS))
        return 0;
#ifdef PORT
    if (moon_take_mark(kind, player, x, y))
        return 1;
#endif
    int left = x;
    int top = y;
    int right, bottom;
    int at = map_surface_of_tile(&left, &top, &right, &bottom, 1);
    if (at < 0)
        return 0;
    at += surfaces();
    DWORD colour = surface(at)[top * SURFACE + left];
    if (!shown) {
        if (!(colour & MARKS))
            return 1;
        if ((colour & MARKS) != MARK_ONE) {
            unsigned value = (((y & 0xfc) << 6 | x & 0xfc) << 6 | y) << 8 | x;
            insert_tile(find_tile(value), value);
            return 1;
        }
        colour &= LIT;
    } else if (colour == 0 || !(colour & MARKS)) {
        colour = g_map_mark_colours[player][g_map_colour_by_kind[kind >> 4]] | (player & 0xf) << 16 | MARK_ONE
            | colour & LIT;
    } else {
        colour = g_map_mark_colours[player][g_map_colour_by_kind[kind >> 4]] | (player & 0xf) << 16
            | MARK_MORE
            | colour & LIT;
    }
    for (int row = top; row <= bottom; row++) {
        for (int column = left; column <= right; column++) {
            DWORD &pixel = surface(at)[row * SURFACE + column];
            if (pixel != colour) {
                pixel = colour;
                g_map_surfaces_changed.elements[at] = 1;
            }
        }
    }
    return 1;
}

// A sum of colours
struct Colours {
    int blue;
    int green;
    int red;
    int count;
    __forceinline void add(DWORD colour)
    {
        blue += colour & 0xff;
        green += colour >> 8 & 0xff;
        red += colour >> 16 & 0xff;
        count++;
    }
};

static __forceinline int under_water(int x, int y, unsigned layer)
{
    return (layer == 0 ? g_ground_height[y][x] : 0x800) < (g_water_height[y][x] & 0x1fff);
}

// A tile drawn again after a change of what's asked for (1 what it has, 2 its
// height, 4 a spot on it, 8 its ground), if the map shows that
extern "C" int __stdcall redraw_map_tile(unsigned what, unsigned x, unsigned y, unsigned layer)
{
    if (!g_map_level || (int)g_map_level->map_bits < 0 || !g_map_scroller)
        return 0;
    int scale = g_map_level->map_scale;
    if (scale == 0 || !g_shown_player)
        return 0;
    if (g_map_level->map_bits & SHOWS_SEEN
        && g_shown_player->player_bit & g_unseen_cells[layer][(int)y >> 2][(int)x >> 2])
        return 0;
    unsigned spots = g_map_level->map_bits & SHOWS_SPOTS;
    int mode = g_map_level->map_bits & SHOWS_GROUND;
    if (layer == 0) {
        if (!spots && (mode <= 0 || mode >= 5))
            return 0;
    } else if (mode != 5) {
        return 0;
    }
    if (!(what & 1 && (mode == 1 || mode == 5) || what & 2 && (mode == 2 || mode == 3)
          || what & 4 && spots || !(what & 8) || mode != 4))
        return 0;
    int left = x;
    int top = y;
    int right, bottom;
    int at = map_surface_of_tile(&left, &top, &right, &bottom, 1);
    if (at < 0)
        return 0;
    int last_x = x;
    int last_y = y;
    if (scale <= 0) {
        x &= ~(-scale - 1);
        y &= ~(-scale - 1);
        last_x = x - scale - 1;
        last_y = y - scale - 1;
    }
    Colours sum;
    sum.count = 0;
    sum.blue = 0;
    sum.green = 0;
    sum.red = 0;
    for (int row = y; row <= last_y; row++) {
        for (int column = x; column <= last_x; column++) {
            int spot = spots && g_resources[row][column] >= 0x71;
            if (mode == 1) {
                if (!spot)
                    sum.add(g_map_shades[7][g_tiles[row][column] & 0xf]);
            } else if ((mode == 2 || mode == 3) && !spot) {
                int shade = mode == 3 ? 3 : 0;
                DWORD colour;
                if (under_water(column, row, layer)) {
                    colour = g_map_shades[7][SHADE_WATER];
                    if (g_map_level->header.liquid < 2) {
                        int depth = ((g_water_height[row][column] & 0x1fff)
                                     - (layer == 0 ? g_ground_height[row][column] : 0x800))
                            / g_map_level->map_colour_height;
                        if (depth > SHADES - 1)
                            depth = SHADES - 1;
                        colour = g_map_shades[shade + 2][depth];
                    }
                } else {
                    int height = ((layer == 0 ? g_ground_height[row][column] : 0x800)
                                  - g_map_level->map_base_height) / g_map_level->map_colour_height;
                    if (height < 0) {
                        int below = height <= -(SHADES - 1) ? SHADES - 1 : -height;
                        colour = g_map_shades[shade + 1][below];
                    } else {
                        if (height > SHADES - 1)
                            height = SHADES - 1;
                        colour = g_map_shades[shade][height];
                    }
                }
                sum.add(colour);
            } else if (mode == 5) {
                if (!spot)
                    sum.add(g_map_shades[7][g_tiles[row][column] & 0x80000 ? 16 : 17]);
            } else if (mode == 4 && !spot) {
                sum.add(under_water(column, row, layer)
                        ? g_map_shades[7][SHADE_FLAT_WATER + g_map_level->header.liquid]
                        : g_map_shades[7][SHADE_GROUND + (g_terrain_kinds[row][column] & 7)]);
            }
            if (spots && mode == 0)
                sum.add(under_water(column, row, layer)
                        ? g_map_shades[7][SHADE_FLAT_WATER + g_map_level->header.liquid]
                        : g_map_shades[6][g_resources[row][column] >> 1]);
            if (spot && mode != 0)
                sum.add(g_map_shades[6][SHADES - 1]);
        }
    }
    int half = sum.count / 2;
    DWORD colour = ((((half + sum.red) / sum.count | 0xffffff00) << 8
                     | (half + sum.green) / sum.count) << 8) | (sum.blue + half) / sum.count;
    if (surface(surfaces() + at)[top * SURFACE + left] & LIT)
        colour = lighter(colour);
    for (int line = top; line <= bottom; line++) {
        for (int point = left; point <= right; point++) {
            DWORD &pixel = surface(at)[line * SURFACE + point];
            if (pixel != colour) {
                pixel = colour;
                g_map_surfaces_changed.elements[at] = 1;
            }
        }
    }
    return 1;
}

// --- what the camera shows ---------------------------------------------------

static __forceinline void light(int at, int row, int column)
{
    DWORD &mark = surface(surfaces() + at)[row * SURFACE + column];
    if (!(mark & LIT)) {
        mark |= LIT;
        DWORD &pixel = surface(at)[row * SURFACE + column];
        pixel = lighter(pixel);
        g_map_surfaces_changed.elements[at] = 1;
    }
}

static __forceinline void unlight(int at, int row, int column)
{
    DWORD &mark = surface(surfaces() + at)[row * SURFACE + column];
    if (mark & LIT) {
        mark &= ~LIT;
        DWORD &pixel = surface(at)[row * SURFACE + column];
        pixel = darker(pixel);
        g_map_surfaces_changed.elements[at] = 1;
    }
}

// The tiles the camera shows lit, those it no longer does not
extern "C" int light_camera_tiles()
{
    if (!g_map_scroller)
        return 0;
    RECT room = g_map_scroller->inner_place();
    int left = g_drawn_left;
    int right = g_drawn_right;
    int top = g_drawn_top;
    int bottom = g_drawn_bottom;
    int x = 0;
    int y = 0;
    int last_x, last_y;
    map_tiles_at_point(&x, &y, &last_x, &last_y);
    if (left < x)
        left = x;
    if (top < y)
        top = y;
    x = room.right - room.left;
    y = room.bottom - room.top;
    map_tiles_at_point(&x, &y, &last_x, &last_y);
    if (last_x < right)
        right = last_x;
    if (last_y < bottom)
        bottom = last_y;
    for (y = top; y < bottom; y++) {
        for (x = left; x < right; x++) {
            int column = x;
            int row = y;
            int last_column, last_row;
            int at = map_surface_of_tile(&column, &row, &last_column, &last_row, 1);
            if (at < 0)
                continue;
            for (; row <= last_row; row++) {
                for (int point = column; point <= last_column; point++) {
                    if (corners(x, y))
                        light(at, row, point);
                    if (!corners(x, y))
                        unlight(at, row, point);
                }
            }
        }
    }
    if (left >= g_shown_tiles.right || right <= g_shown_tiles.left || bottom <= g_shown_tiles.top
        || top >= g_shown_tiles.bottom) {
        unlight_map_tiles(g_shown_tiles.left, g_shown_tiles.top, g_shown_tiles.right, g_shown_tiles.bottom);
    } else {
        if (left > g_shown_tiles.left)
            unlight_map_tiles(g_shown_tiles.left, g_shown_tiles.top, left, g_shown_tiles.bottom);
        if (right < g_shown_tiles.right)
            unlight_map_tiles(right, g_shown_tiles.top, g_shown_tiles.right, g_shown_tiles.bottom);
        if (top > g_shown_tiles.top)
            unlight_map_tiles(max(g_shown_tiles.left, left), g_shown_tiles.top,
                              min(g_shown_tiles.right, right),
                              top);
        if (bottom < g_shown_tiles.bottom)
            unlight_map_tiles(max(g_shown_tiles.left, left), bottom, min(g_shown_tiles.right, right),
                              g_shown_tiles.bottom);
    }
    g_shown_tiles.left = left;
    g_shown_tiles.top = top;
    g_shown_tiles.right = right;
    g_shown_tiles.bottom = bottom;
    return 1;
}

extern "C" int __stdcall unlight_map_tiles(int left, int top, int right, int bottom)
{
    for (int y = top; y < bottom; y++) {
        for (int x = left; x < right; x++) {
            int column = x;
            int row = y;
            int last_column, last_row;
            int at = map_surface_of_tile(&column, &row, &last_column, &last_row, 1);
            if (at < 0)
                continue;
            for (; row <= last_row; row++) {
                for (int point = column; point <= last_column; point++)
                    unlight(at, row, point);
            }
        }
    }
    return 1;
}

// --- all of it ---------------------------------------------------------------

static __forceinline void fill(DWORD *to, DWORD colour, unsigned count)
{
    for (; count; count--)
        *to++ = colour;
}

static __forceinline void take_marks(DWORD *pixels, unsigned count)
{
    for (unsigned i = 0; i < count; i++)
        pixels[i] &= LIT;
}

// Each object of a layer in the cells of an area of tiles puts its marks
static __forceinline void put_marks(int left, int top, int right, int bottom, int tunnels)
{
    int last_row = (bottom + 3) >> 2;
    int last_column = (right + 3) >> 2;
    for (int row = top >> 2; row < last_row; row++) {
        for (int column = left >> 2; column < last_column; column++) {
            CellArray *&cell = g_cells[row * 64 + column];
            int i = -1;
            while (tunnels ? List<Inline>::next_live(cell, i) : List<ByDestructor>::next_live(cell, i)) {
                PlacedObject *object
                    = (PlacedObject *)((MapObject *)cell->elements[i])->vehicle();
                if (tunnels ? object->position.z >> 13 != 0 : object->position.z >> 13 == 0)
                    object->show_on_tiles(1);
            }
        }
    }
}

// An area of tiles drawn again, or all that's shown without one: now the
// ground too, or only the marks
extern "C" int __stdcall redraw_map_area(int left, int top, int right, int bottom, int layer, int now)
{
    if (!g_map_scroller || !g_shown_player || !g_map_level)
        return 0;
    RECT room = g_map_scroller->inner_place();
    g_current_level = g_map_level;
    if (left < 0) {
        int marks = surfaces();
        for (int i = 0; i < surfaces(); i++, marks++) {
            if (now) {
                fill(surface(i), g_map_shades[7][18], PIXELS);
                fill(surface(marks), 0, PIXELS);
                g_map_surfaces_changed.elements[i] = 1;
            } else {
                fill(surface(marks), LIT, PIXELS);
            }
            g_map_surfaces_changed.elements[marks] = 1;
        }
        g_shown_tiles.left = g_shown_tiles.top = g_shown_tiles.right = g_shown_tiles.bottom = 0;
        left = room.right - room.left - 1;
        top = room.bottom - room.top - 1;
        map_tiles_at_point(&left, &top, &right, &bottom);
        top = 0;
        left = 0;
        int last_x, last_y;
        map_tiles_at_point(&left, &top, &last_x, &last_y);
    } else {
        left &= ~3;
        top &= ~3;
        right = ((right - 1) & ~3) + 4;
        bottom = ((bottom - 1) & ~3) + 4;
        int x = right - 1;
        int y = bottom - 1;
        int last_x, last_y, first_x, first_y;
        map_surface_of_tile(&x, &y, &last_x, &last_y, 0);
        y = top;
        x = left;
        map_surface_of_tile(&x, &y, &first_x, &first_y, 0);
        if (x < 0)
            x = 0;
        if (y < 0)
            y = 0;
        last_x++;
        if (last_x >= g_map_surfaces_across * SURFACE)
            last_x = g_map_surfaces_across * SURFACE;
        last_y++;
        if (last_y >= g_map_surfaces_across * SURFACE)
            last_y = g_map_surfaces_across * SURFACE;
        if (x >= last_x || y >= last_y)
            return 1;
        for (int row = y / SURFACE; row <= (last_y - 1) / SURFACE; row++) {
            int from = y - row * SURFACE;
            if (from < 0)
                from = 0;
            int rows = last_y - row * SURFACE;
            if (rows > SURFACE - 1)
                rows = SURFACE;
            rows -= from;
            for (int column = x / SURFACE; column <= (last_x - 1) / SURFACE; column++) {
                int start = x - column * SURFACE;
                if (start < 0)
                    start = 0;
                int end = last_x - column * SURFACE;
                if (end > SURFACE - 1)
                    end = SURFACE;
                unsigned count = end - start;
                DWORD colour = g_map_shades[7][18];
                int ground = g_map_surfaces_across * row + column;
                int marks = surfaces() + ground;
                if (start == 0 && count == SURFACE) {
                    if (now) {
                        fill(surface(ground) + from * SURFACE, colour, rows * SURFACE);
                        fill(surface(marks) + from * SURFACE, 0, rows * SURFACE);
                    } else {
                        take_marks(surface(marks) + from * SURFACE, rows * SURFACE);
                    }
                } else {
                    int offset = from * SURFACE + start;
                    for (int n = 0; n < rows; n++, offset += SURFACE) {
                        if (now) {
                            fill(surface(ground) + offset, g_map_shades[7][18], count);
                            fill(surface(marks) + offset, 0, count);
                        } else {
                            take_marks(surface(marks) + offset, count);
                        }
                    }
                }
                if (now)
                    g_map_surfaces_changed.elements[ground] = 1;
                g_map_surfaces_changed.elements[marks] = 1;
            }
        }
        // The tiles of those points
        left = last_x - 1;
        top = last_y - 1;
        map_tiles_at_point(&left, &top, &right, &bottom);
        left = x;
        top = y;
        map_tiles_at_point(&left, &top, &first_x, &first_y);
    }
    if (left < g_map_level->edges.left)
        left = g_map_level->edges.left;
    if (top < g_map_level->edges.top)
        top = g_map_level->edges.top;
    right++;
    if (right >= g_map_level->edges.right)
        right = g_map_level->edges.right;
    bottom++;
    if (bottom >= g_map_level->edges.bottom)
        bottom = g_map_level->edges.bottom;
    int x, y;
    if (g_map_level->map_bits & SHOWS_SURFACE) {
        put_marks(left, top, right, bottom, 0);
        if (now) {
            for (y = top; y < bottom; y++)
                for (x = left; x < right; x++)
                    redraw_map_tile(0xf, x, y, 0);
        }
    }
    if (g_map_level->map_bits & SHOWS_TUNNELS) {
        put_marks(left, top, right, bottom, 1);
        if (now) {
            for (y = top; y < bottom; y++)
                for (x = left; x < right; x++)
                    redraw_map_tile(3, x, y, 1);
        }
    }
    return 1;
}

// --- the control's -----------------------------------------------------------

// Scrolled to a tile, from its edge
extern "C" int __stdcall scroll_map_to(int x, int y)
{
    if (!g_map_level || !g_map_scroller)
        return 0;
    int scale = g_map_level->map_scale;
    RECT room = g_map_scroller->inner_place();
    RECT tiles = g_map_level->edges;
    int edge = g_map_level->border;
    g_shown_area.left = (tiles.left + edge + x) * scale;
    g_shown_area.right = g_shown_area.left - room.left + room.right;
    g_shown_area.top = (y + tiles.top + edge) * scale;
    g_shown_area.bottom = g_shown_area.top - room.top + room.bottom;
    redraw_map_area(-1, -1, -1, -1, -1, 1);
    return 1;
}

// Which surface a tile is on, or -1 if it isn't shown; the tile made the
// points it has there, from the surface's corner or the map's
extern "C" int __stdcall map_surface_of_tile(int *x, int *y, int *last_x, int *last_y, int in_surface)
{
    RECT room = g_map_scroller->inner_place();
    int scale = g_map_level->map_scale;
    if (scale > 0) {
        *last_x = *x = *x * scale - g_shown_area.left;
        *last_y = *y = *y * scale - g_shown_area.top;
        *last_x = *x - 1 + scale;
        *last_y = *y - 1 + scale;
        int width = room.right - room.left;
        int height = room.bottom - room.top;
        if (*x >= width || *last_x < 0 || *y >= height || *last_y < 0)
            return -1;
        if (*x < 0)
            *x = 0;
        if (*y < 0)
            *y = 0;
        if (*last_x >= width)
            *last_x = width - 1;
        if (*last_y >= height)
            *last_y = height - 1;
    } else if (scale < 0) {
        *last_x = *x = (g_shown_area.left - *x) / scale;
        *last_y = *y = (g_shown_area.top - *y) / scale;
        if (*x >= room.right - room.left || *last_x < 0 || *y >= room.bottom - room.top || *last_y < 0)
            return -1;
    } else
        return -1;
    int at = (*y >> 5) * g_map_surfaces_across + (*x >> 5);
    if (in_surface) {
        *x &= SURFACE - 1;
        *y &= SURFACE - 1;
        *last_x &= SURFACE - 1;
        *last_y &= SURFACE - 1;
    }
    return at;
}

// The camera of the view shown now
static __forceinline Camera *shown_camera()
{
    return view_by_index(g_view_index)->cameras[view_by_index(g_view_index)->camera_index];
}

// The right button released on it: the camera goes there
extern "C" int __stdcall bring_camera_to_map_point(int x, int y, int)
{
    int last_x, last_y;
    if (TILES_AT_POINT(&x, &y, &last_x, &last_y) && !(g_panels_shown.bits & 0x1000000)) {
        shown_camera()->look_at_level_middle(g_map_level);
        shown_camera()->look_at((last_x + x) / 2, (last_y + y) / 2, 1);
    }
    return 1;
}

// Every frame: the tiles with a mark less drawn again, those of a cell
// together, what the camera shows lit, and the surfaces that changed let go
// of by the renderer
extern "C" int __stdcall update_map(int)
{
    if (!g_map_view_texture)
        return 0;
    if (g_map_tiles_to_draw.count) {
        unsigned first = g_map_tiles_to_draw.elements[0];
        unsigned left = first & 0xff;
        unsigned right = left;
        unsigned top = first >> 8 & 0xff;
        unsigned bottom = top;
        for (int i = 1; i < g_map_tiles_to_draw.count; i++) {
            unsigned value = g_map_tiles_to_draw.elements[i];
            unsigned differs = value ^ first;
            if (!(differs & 0xfff0000)) {
                if (differs & 0xff) {
                    unsigned x = value & 0xff;
                    if (x < left)
                        left = x;
                    if (right < x)
                        right = x;
                }
                if (differs >> 8 & 0xff) {
                    unsigned y = value >> 8 & 0xff;
                    if (y < top)
                        top = y;
                    if (bottom < y)
                        bottom = y;
                }
            } else {
                redraw_map_area(left, top, right + 1, bottom + 1, -1, 0);
                first = g_map_tiles_to_draw.elements[i];
                right = left = first & 0xff;
                bottom = top = first >> 8 & 0xff;
            }
        }
        redraw_map_area(left, top, right + 1, bottom + 1, -1, 0);
        g_map_tiles_to_draw.set_size_called(0, -1, 1);
    }
    if (current_view() && g_map_level == current_view_level())
        light_camera_tiles();
    for (int i = 0; i < g_map_surfaces_changed.count; i++) {
        if (g_map_surfaces_changed.elements[i]) {
            g_map_view_texture->texture_images.elements[g_map_view_texture->image((unsigned)i)].forget_upload();
            g_map_surfaces_changed.elements[i] = 0;
        }
    }
    return 0;
}
