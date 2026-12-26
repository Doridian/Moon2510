// The terrain's tiles by the kinds of their corners, what a unit sees of
// the grid, and the regions its way is found through.
#include <windows.h>
#include "player.h"
#include "vehicle.h"
#include "resize.h"
#include "index.h"
#include "region.h"
#include "objectkind.h"

extern "C" TileTable g_tile_table;          // the terrain's tiles
extern "C" GUID g_terrain_file_id;          // the id of the file they're from
extern "C" const Vftable DAT_00746de4;      // held objects' arrays'
extern "C" ObjectArray g_transport_buildings;  // the vehicles nearest_reached_region looks through

extern "C" short g_region_search_number;    // the regions seen by the present search have this
extern "C" WORD g_room_search_number;       // and the vehicles the last search among them

extern "C" void forget_terrain_file()
{
    g_terrain_file_id = g_no_guid;
}

// The kinds of a tile's four corners (3 bits each, below bit 12) turned and
// mirrored to the lowest number they make: how many times it was turned,
// and bit 2 if it was mirrored
extern "C" int __stdcall turn_corners_lowest(WORD *corners)
{
    int lowest = 0xffff;
    WORD all = *corners;
    int found = -1;
    int kinds = all & 0xfff;
    kinds |= kinds << 12;
    int i;
    for (i = 0; i < 4; i++) {
        int turned = kinds >> (i * 3) & 0xfff;
        if (turned < lowest) {
            found = i;
            lowest = turned;
        }
    }
    kinds = (all >> 6 & 0x38 | all & 0x1c0) >> 3 | ((all & 7) << 6 | all & 0x38) << 3;
    kinds |= kinds << 12;
    for (i = 0; i < 4; i++) {
        int turned = kinds >> (i * 3) & 0xfff;
        if (turned < lowest) {
            found = i | 4;
            lowest = turned;
        }
    }
    *corners = all & 0xf000 | lowest;
    return found;
}

// The tiles for four corners' kinds, turned as they're to be drawn (bits 9
// and 10, and 11 mirrored); direction is for corners all alike. How many
// there are.
extern "C" int __stdcall tiles_for_corners(const int *corners, int second, WORD *tiles, int direction)
{
    int first = *corners;
    int alike = 1;
    WORD key = 0;
    for (int shift = 9; shift > -3; shift -= 3) {
        if (first != *corners)
            alike = 0;
        key |= (WORD)*corners++ << shift;
    }
    key |= second ? 0x1000 : 0;
    int turned = turn_corners_lowest(&key);
    int mirrored = turned & 4;
    turned &= 3;
    ShortArray *found;
    if (!g_tile_table.lookup(key, found))
        return 0;
    int i;
    for (i = 0; i < found->count; i++) {
        WORD tile = found->elements[i];
        int mirror = tile >> 9 & 4;
        int turn = ((tile >> 9 & 3) - turned + 4) % 4;
        if (mirror)
            turn = (4 - turn) % 4;
        if (mirrored)
            mirror = !mirror;
        tiles[i] = (mirror ? 0x800 : 0) | tile & 0x1ff | turn << 9;
    }
    if (alike)
        for (i = 0; i < found->count; i++)
            tiles[i] = tiles[i] & 0x1ff | direction << 9;
    return found->count;
}

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

static __forceinline int distance(int x, int y, int other_x, int other_y)
{
    int dy = magnitude(y - other_y);
    int dx = magnitude(x - other_x);
    return dx < dy ? dx / 2 + dy : dy / 2 + dx;
}

// Of the regions the present search has seen, the one nearest to a tile
extern "C" MapRegion *__stdcall nearest_searched_region(int x, int y, const RegionArray *regions)
{
    MapRegion *nearest = 0;
    int least = 0x7fffffff;
    for (int i = 0; i < regions->count; i++) {
        MapRegion *region = regions->elements[i].region;
        if (region->last_search == (WORD)g_region_search_number) {
            int away = distance(x, y, region->inner_x, region->inner_y);
            if (away < least) {
                nearest = region;
                least = away;
            }
        }
    }
    return nearest;
}

// A tile moved to the nearest one in a region
extern "C" void __stdcall move_into_region(int *x, int *y, const MapRegion *region)
{
    int nearest_x, nearest_y;
    int least = 0x7fffffff;
    RECT edges = region->edges;
    int kind = region->ground_kind >> 1 & 1;
    int layer = region->ground_kind & 1;
    int number = g_region_numbers[layer][kind][region->inner_y][region->inner_x];
    for (int column = edges.left; column < edges.right; column++)
        for (int row = edges.top; row < edges.bottom; row++)
            if (g_region_numbers[layer][kind][row][column] == number) {
                int away = distance(*x, *y, column, row);
                if (away < least) {
                    nearest_x = column;
                    nearest_y = row;
                    least = away;
                }
            }
    *x = nearest_x;
    *y = nearest_y;
}

extern "C" void destruct_transport_buildings()
{
    set_vftable(&g_transport_buildings, &DAT_00746de4);
    if (g_transport_buildings.elements) {
        CountedObject **object = (CountedObject **)g_transport_buildings.elements;
        int count = g_transport_buildings.count;
        for (int i = 0; i != count; i++, object++)
            if (*object)
                (*object)->give_up();
        deallocate(g_transport_buildings.elements);
        g_transport_buildings.elements = 0;
    }
    set_vftable(&g_transport_buildings, &ArrayRoot::vftable);
}

// The next search among the vehicles: its number, each vehicle's cleared
// before they're all used
extern "C" WORD next_room_search_number()
{
    WORD number = g_room_search_number;
    if (number < 0xfffe) {
        number += 2;
        g_room_search_number = number;
        return number;
    }
    for (int row = 0; row < GRID_WIDTH; row++)
        for (int column = 0; column < GRID_WIDTH; column++) {
            int index = -1;
            while (List<Inline>::next_live(g_cells[row * GRID_WIDTH + column], index)) {
                MapObject *unit =
                    (MapObject *)g_cells[row * GRID_WIDTH + column]->elements[index];
                if (!unit->parent && IS_A(unit, OBJECT_VEHICLE))
                    ((Vehicle *)unit)->room_search_number = 0;
            }
        }
    number = 1;
    g_room_search_number = number;
    return number;
}
