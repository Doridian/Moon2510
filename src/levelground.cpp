// A level's ground (Level): its land's grids read, and what a saved
// game has changed in them; and what's worked out from them, all of it or
// what is among some tiles.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "vehicle.h"
#include "names.h"
#include "landfile.h"
#include "serial.h"
#include "resize.h"
#include "levels.h"
#include "lists.h"
#include "region.h"
#include "port.h"
#include "objectkind.h"

extern "C" BYTE g_tunnel_tile_looks[256][256];  // by tile, below 0x40 where a tunnel is dug
extern "C" WORD g_heights_reached[2][256][256];  // the heights of what stands, by layer
extern "C" WORD g_tunnel_heights[256][256];     // the tunnels', 0x200 more where there's none
extern "C" BYTE g_terrain_kinds[256][256];      // the terrain's kinds, bits 0 to 2
extern "C" BYTE g_tiles_with_mines[256][256];
extern "C" WORD g_player_stakes[GRID_WIDTH * GRID_WIDTH];
extern "C" DWORD g_cell_tiles[256][256];
extern "C" BYTE g_cell_darkness[GRID_WIDTH][GRID_WIDTH];

// The loading window's bar moved on by a step (src/playersave.cpp)
extern "C" void __stdcall show_loading_step(int step);
extern "C" int __stdcall ground_changed_in(Level *level, RECT tiles, int layer);
extern "C" void __stdcall redraw_map_area(int left, int top, int right, int bottom, int layer, int now);
extern "C" int __stdcall ground_height_at(int x, int y);  // the ground's height

enum { NAME_LND = 0x1301 };

// --- a land's file --------------------------------------------------------------------

// A land's file opened by its name, up to its grids; its tile set is the
// level's already
static __forceinline bool open_land(ObjectStream &land, const char *name, const GUID *id,
                                    unsigned &magic)
{
    IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    land.construct_on(file ? file->construct_opened(
        resource_name(TEMPORARY(Name_maps()), NAME_LND, g_empty_text, name)->chars(), MODE_READ | 0x6000) : 0);
    magic = value_of(id);
    return read_magic(land, magic, MAGIC_LND_4, MAGIC_LND_3);
}

// The grids of the level's land read from its file
int Level::read_land_grids(const char *file)
{
    ByteText name;
    name.init();
    ObjectStream land;
    unsigned magic;
    if (!open_land(land, file, &header.land_id, magic)) {
        land.destruct_called();
        name.release();
        return 0;
    }
    int left = edges.left, top = edges.top;
    int width = edges.right - edges.left, height = edges.bottom - edges.top;
    skip_land_header(land, magic, name);
    int y;
    for (y = top; y < height + top; y++)
        land.read(&g_ground_height[y][left], width * sizeof(WORD));
    for (y = top; y < height + top; y++)
        land.read(&g_tunnel_tile_looks[y][left], width);
    for (y = top; y < height + top; y++)
        land.read(&g_terrain_kinds[y][left], width);
    for (y = top; y < height + top; y++)
        land.read(&g_resources[y][left], width);
    int skipped;
    land.read(&skipped, sizeof skipped);
    for (y = top; y < height + top; y++)
        for (int x = left; x < width + left; x++)
            land.read(&g_water_height[y][x], sizeof(WORD));
    if (!land.good()) {
        land.destruct_called();
        name.release();
        return 0;
    }
    land.destruct_called();
    name.release();
    return 1;
}

// The grids read: the land's, and how much each number has changed since
int Level::read_changed_grids(Stream *stream, const char *name)
{
    int left = edges.left, top = edges.top;
    int width = edges.right - edges.left, height = edges.bottom - edges.top;
    if (!read_land_grids(name))
        return 0;
    show_loading_step(2);
    int x, y;
    WORD more;
    BYTE more_byte;
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            stream->read(&more, sizeof more);
            g_ground_height[y][x] += more;
            g_heights_reached[0][y][x] = g_ground_height[y][x];
        }
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            stream->read(&more_byte, sizeof more_byte);
            g_tunnel_heights[y][x] = 0xa00;
            g_tunnel_tile_looks[y][x] += more_byte;
        }
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            stream->read(&more_byte, sizeof more_byte);
            g_terrain_kinds[y][x] += more_byte;
        }
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            stream->read(&more, sizeof more);
            g_water_height[y][x] += more;
        }
    for (y = top; y < height + top; y++)
        stream->read(&g_resources[y][left], width);
    show_loading_step(3);
    return 1;
}

// The grids written: how much each number has changed since the land's file
int Level::write_grid_changes(Stream *stream, const char *file)
{
    int left = edges.left, top = edges.top;
    int width = edges.right - edges.left, height = edges.bottom - edges.top;
    ObjectStream land;
    unsigned magic;
    if (!open_land(land, file, &header.land_id, magic)) {
        land.destruct_called();
        return 0;
    }
    ByteText name;
    name.init();
    skip_land_header(land, magic, name);
    int x, y;
    WORD was;
    BYTE was_byte;
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            land.read(&was, sizeof was);
            was = g_ground_height[y][x] - was;
            stream->write(&was, sizeof was);
        }
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            land.read(&was_byte, sizeof was_byte);
            was_byte = g_tunnel_tile_looks[y][x] - was_byte;
            stream->write(&was_byte, sizeof was_byte);
        }
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            land.read(&was_byte, sizeof was_byte);
            was_byte = g_terrain_kinds[y][x] - was_byte;
            stream->write(&was_byte, sizeof was_byte);
        }
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++)
            land.read(&was_byte, sizeof was_byte);
    int skipped;
    land.read(&skipped, sizeof skipped);
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++) {
            land.read(&was, sizeof was);
            was = g_water_height[y][x] - was;
            stream->write(&was, sizeof was);
        }
    for (y = top; y < height + top; y++)
        stream->write(&g_resources[y][left], width);
    name.release();
    name.buffer = 0;
    land.destruct_called();
    return 1;
}

// --- what's worked out from the grids --------------------------------------------------

// The objects told that the game goes on once it's read: those that aren't
// vehicles first
void Level::finish_loading()
{
    int left = edges.left, top = edges.top;
    int width = edges.right - edges.left, height = edges.bottom - edges.top;
    work_out_tiles(0x80000003);
    show_loading_step(7);
    weather.make_cells_again();
    int x, y;
    for (y = top >> 2; y < (height + top) >> 2; y++)
        for (x = left >> 2; x < (width + left) >> 2; x++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            int i = -1;
            while (List<Inline>::next_live(*cell, i)) {
                PlacedObject *object = (PlacedObject *)(*cell)->elements[i];
                if (!object->parent && !IS_A(object, OBJECT_VEHICLE))
                    object->put_from_save();
            }
            show_loading_step(6);
        }
    for (y = top >> 2; y < (height + top) >> 2; y++)
        for (x = left >> 2; x < (width + left) >> 2; x++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            int i = -1;
            while (List<Inline>::next_live(*cell, i)) {
                PlacedObject *object = (PlacedObject *)(*cell)->elements[i];
                if (!object->parent && IS_A(object, OBJECT_VEHICLE))
                    object->put_from_save();
            }
            show_loading_step(6);
        }
    work_out_tiles(0);
}

// A tile nobody can go to
static __forceinline void wall_off(int x, int y)
{
    g_heights_reached[0][y][x] = 0x1fff;
    g_tiles[y][x] = 0xff;
}

// All that's by tile, by cell and by sector: bit 0, cleared first, and the
// land's border walled off; bit 1, not worked out again; bit 31, nothing is
// from now on, until it's called without
int Level::work_out_tiles(int bits)
{
    map_bits &= 0x7fffffff;
    int x, y;
    if (bits & 1) {
        for (y = edges.top; y < edges.bottom; y++)
            for (x = edges.left; x < edges.right; x++) {
                if (g_tunnel_tile_looks[y][x] < 0x40) {
                    g_tiles[y][x] = 0x80000;
                    g_tunnel_heights[y][x] = 0x800;
                } else
                    g_tiles[y][x] = 0;
            }
        for (x = edges.left; x < edges.right; x++) {
            for (y = edges.top; y < border + edges.top; y++)
                wall_off(x, y);
            for (y = edges.bottom - 1; y > edges.bottom - border - 1; y--)
                wall_off(x, y);
        }
        for (y = edges.top; y < edges.bottom; y++) {
            for (x = edges.left; x < border + edges.left; x++)
                wall_off(x, y);
            for (x = edges.right - 1; x > edges.right - border - 1; x--)
                wall_off(x, y);
        }
        for (y = edges.top; y < edges.bottom; y++)
            memset(&g_height_halves[y][edges.left], 0,
                   (edges.right - edges.left) * sizeof(WORD));
        for (y = edges.top; y < edges.bottom; y++)
            memset(&g_heights_taken[y][edges.left], 0,
                   (edges.right - edges.left) * sizeof(WORD));
        // 128 bytes a row, but as many cleared as a row has tiles: the last
        // rows of a wide level go past its end, in the original into the
        // grid that's just been cleared
        for (y = edges.top; y < edges.bottom; y++) {
#ifdef PORT
            if (y * 128 + edges.right > (int)sizeof g_tile_nibbles)
                break;
#endif
            memset(&g_tile_nibbles[y][edges.left], 0, edges.right - edges.left);
        }
        for (y = edges.top; y < edges.bottom; y++)
            memset(&g_tiles_with_mines[y][edges.left], 0, edges.right - edges.left);
        int column = edges.left >> 2;
        int columns = ((edges.right - 1) >> 2) - column + 1;
        int first = edges.top >> 2;
        int last = (edges.bottom - 1) >> 2;
        for (y = first; y <= last; y++)
            memset(&g_object_counts_by_cell[y * GRID_WIDTH + column], 0, columns
                   * sizeof g_object_counts_by_cell[0]);
        for (y = first; y <= last; y++)
            memset(&g_player_stakes[y * GRID_WIDTH + column], 0, columns * sizeof(WORD));
        for (y = first; y <= last; y++)
            memset(&g_cell_darkness[y][column], 0, columns);
        for (int layer = 0; layer < 2; layer++)
            for (int kind = 0; kind < 2; kind++)
                for (y = edges.top; y < edges.bottom; y++)
                    memset(&g_region_numbers[layer][kind][y][edges.left], 0,
                           edges.right - edges.left);
        for (y = edges.top; y < edges.bottom; y++)
            memset(&g_cell_tiles[y][edges.left], 0,
                   (edges.right - edges.left) * sizeof(DWORD));
    }
    if (!(bits & 2)) {
        if (!ground_changed(&edges, 0))
            return 0;
        if (!ground_changed(&edges, 1))
            return 0;
    }
    if (bits < 0)
        map_bits |= 0x80000000;
    return 1;
}

// What's worked out from the ground of some tiles made again: what they are,
// their regions, the map view, and how high it's flown over them
int Level::ground_changed(const RECT *tiles, int layer)
{
    if ((int)map_bits < 0)
        return 1;
    if (ground_changed_in(this, *tiles, layer)) {
        show_loading_step(8);
        remake_regions(tiles, layer);
    } else
        show_loading_step(8);
    show_loading_step(9);
    if (g_map_level == this)
        redraw_map_area(tiles->left, tiles->top, tiles->right, tiles->bottom, layer, 1);
    if (layer == 0) {
        for (int y = tiles->top - 2; y < tiles->bottom + 2; y++)
            for (int x = tiles->left - 2; x < tiles->right + 2; x++) {
                int mean = 0;
                if (y <= edges.top || y >= edges.bottom - 1 || x <= edges.left
                    || x >= edges.right - 1)
                    continue;
                // The mean of the 25 around, the tile's own where there's none
                for (int down = -2; down <= 2; down++)
                    for (int across = -2; across <= 2; across++) {
                        if (down + y > edges.top && down + y < edges.bottom - 1
                            && across + x > edges.left && across + x < edges.right - 1)
                            mean += ground_height_at(across + x, down + y);
                        else
                            mean += ground_height_at(x, y);
                    }
                mean /= 25;
                if (mean < ground_height_at(x, y) - 0x60)
                    mean = ground_height_at(x, y) - 0x60;
                if (y < edges.top + border || y >= edges.bottom - border
                    || x < edges.left + border || x >= edges.right - border)
                    g_height_halves[y][x] = (WORD)((mean + 0x180) >> 1) | 0xf000;
                else {
                    WORD kind;
                    if ((ground_height_at(x, y) - map_base_height) / 64 < 0)
                        kind = 1;
                    else
                        kind = (mean < ground_height_at(x, y))
                               + (ground_height_at(x, y) - map_base_height) / 64 ? 3 : 1;
                    g_height_halves[y][x] = (WORD)((mean + 0x180) >> 1) | kind << 12;
                }
            }
        show_loading_step(10);
    }
    int shown = find_ground_normal_scales(tiles, layer);
    if (layer == 0)
        show_loading_step(11);
    return shown;
}
