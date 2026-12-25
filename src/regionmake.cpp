// A level's regions (src/region.h) made, a sector of 16 by 16 tiles at a
// time, as its ground changes; which are beside each other is regionways.cpp's.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "vehicle.h"
#include "region.h"

extern "C" const signed char g_way_steps_x[8];  // the ways' steps in x,
extern "C" const signed char g_way_steps_y[8];  // and in y

extern "C" const Vftable DAT_0072b394;          // CObject's: a destructor's last

// The grounds of each kind of region, a bit for each: words one after the
// other in the original. The third are more of the first kind's.
enum { GROUNDS = 3 };
static __forceinline WORD grounds_of(int i)
{
    return i == 0 ? (WORD)g_ground_kinds_to_stand : i == 1
        ? (WORD)(g_ground_kinds_to_stand >> 16) : (WORD)g_water_kinds;
}

extern "C" void __stdcall link_sectors(int column, int row, int other_column, int other_row, int layer);
extern "C" void __stdcall link_transports(int column, int row, int layer);

MapRegion *MapRegion::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    for (int i = neighbours.count - 1; i >= 0; i--) {
        MapRegion *other = neighbours.elements[i].region;
        int at = other->find(this);
        if (at >= 0)
            other->unlink(at);
        unlink(i);
    }
    set_vftable(&neighbour_ways, &NumberWordArray::vftable);
    if (neighbour_ways.elements) {
        deallocate(neighbour_ways.elements);
        neighbour_ways.elements = 0;
    }
    set_vftable(&neighbour_ways, &DAT_0072b394);
    set_vftable(&neighbours, &RegionArray::vftable);
    if (neighbours.elements) {
        HeldRegion *element = neighbours.elements;
        for (int count = neighbours.count; count; count--, element++)
            if (element->region)
                element->region->less();
        deallocate(neighbours.elements);
        neighbours.elements = 0;
    }
    set_vftable(&neighbours, &DAT_0072b394);
    destruct();
    if (flags & 1)
        free_map_region(this);
    return this;
}

void MapRegion::set_neighbour_closed(int index, int closed)
{
    if (index < neighbour_ways.count) {
        if (closed)
            neighbour_ways.elements[index] |= LINK_CLOSED;
        else
            neighbour_ways.elements[index] &= ~LINK_CLOSED;
    }
}

int MapRegion::neighbour_index(const MapRegion *region)
{
    for (int i = neighbours.count - 1; i >= 0; i--)
        if (neighbours.elements[i].region == region)
            return i;
    return 0;                           // the first's too
}

// How far a tile is from its sector's middle, nearly
static __forceinline int off_middle(int x, int y)
{
    int down = (y & 15) - 8;
    if (down < 0)
        down = -down;
    int across = (x & 15) - 8;
    if (across < 0)
        across = -across;
    return across < down ? across / 2 + down : down / 2 + across;
}

// A tile's neighbours in its sector that are of the region too, and theirs:
// its number put in each, its edges widened; the tile kept is the nearest to
// the sector's middle
extern "C" void __stdcall number_region_tiles(unsigned x, unsigned y, int layer, int kind, WORD grounds,
                                              BYTE number, int *middle_x, int *middle_y, RECT *edges)
{
    for (int way = 0; way < 8; way++) {
        unsigned next_x = g_way_steps_x[way] + x;
        unsigned next_y = g_way_steps_y[way] + y;
        if (next_x >> 4 != x >> 4 || (next_y ^ y) & ~15)
            continue;
        BYTE &there = g_region_numbers[layer][kind][next_y][next_x];
        if (there)
            continue;
        if (!(1 << ground(g_tiles[next_y][next_x], layer) & grounds))
            continue;
        if (!is_open(x, y, layer, way))
            continue;
        if (off_middle(next_x, next_y) < off_middle(*middle_x, *middle_y)) {
            *middle_x = next_x;
            *middle_y = next_y;
        }
        there = number;
        number_region_tiles(next_x, next_y, layer, kind, grounds, number, middle_x, middle_y, edges);
    }
    if ((int)x < edges->left)
        edges->left = x;
    if ((int)x >= edges->right)
        edges->right = x + 1;
    if ((int)y < edges->top)
        edges->top = y;
    if ((int)y >= edges->bottom)
        edges->bottom = y + 1;
}

// A sector's regions made again, without those beside them
extern "C" int __stdcall make_sector_regions(int column, int row, int layer)
{
    int number = 0;
    RECT edges = {0, 0, 0, 0};
    RegionArray *regions = &g_sector_regions[layer * 16 + row][column];
    int i;
    for (i = regions->count - 1; i >= 0; i--) {
        regions->elements[i].region->ground_kind &= 0x7f;
        MapRegion *region = regions->elements[i].region;
        for (int j = region->neighbours.count - 1; j >= 0; j--) {
            MapRegion *other = region->neighbours.elements[j].region;
            int at = other->find(region);
            if (at >= 0)
                other->unlink(at);
            region->unlink(j);
        }
    }
    regions->set_size(0, -1, 1);
    int y;
    for (int kind = 0; kind < 2; kind++)
        for (y = row * 16; y < (row + 1) * 16; y++)
            memset(&g_region_numbers[layer][kind][y][column * 16], 0, 16);
    for (i = 0; i < GROUNDS; i++) {
        WORD grounds = grounds_of(i);
        if (!grounds)
            continue;
        int kind = i & 1;
        for (y = row * 16; y < (row + 1) * 16; y++)
            for (int x = column * 16; x < (column + 1) * 16; x++) {
                if (g_region_numbers[layer][kind][y][x])
                    continue;
                DWORD cell = g_tiles[y][x];
                if (!(1 << ground(cell, layer) & grounds))
                    continue;
                if ((BYTE)(cell >> (layer * 3 + 12) & 7) == 4) {
                    int way;
                    for (way = 0; way < 8; way++)
                        if (is_open(x, y, layer, way))
                            break;
                    if (way == 8)
                        continue;
                }
                g_region_numbers[layer][kind][y][x] = (BYTE)++number;
                int middle_x = x;
                int middle_y = y;
                edges.left = x;
                edges.top = y;
                edges.right = x + 1;
                edges.bottom = y + 1;
                number_region_tiles(x, y, layer, kind, grounds, (BYTE)number, &middle_x, &middle_y, &edges);
                MapRegion *region = new MapRegion(middle_x, middle_y,
                    (BYTE)((i & 3 | 0xc0) << 1 | layer & 1), edges);
                int size = regions->count;
                regions->set_size(size + 1, -1, 1);
                regions->elements[size].set(region);
                region->less();
            }
    }
    return 1;
}

int Level::remake_regions(const RECT *tiles, int layer)
{
    int column, row;
    for (column = tiles->left / 16; column <= (tiles->right - 1) / 16; column++)
        for (row = tiles->top / 16; row <= (tiles->bottom - 1) / 16; row++)
            if (!make_sector_regions(column, row, layer))
                return 0;
    // Beside those before them too
    for (row = tiles->top / 16 - ((tiles->top & ~15) > edges.top);
         row <= (tiles->bottom - 1) / 16; row++)
        for (column = tiles->left / 16 - ((tiles->left & ~15) > edges.left);
             column <= (tiles->right - 1) / 16; column++) {
            if (column + 1 <= (edges.right - 1) / 16)
                link_sectors(column, row, column + 1, row, layer);
            if (row + 1 <= (edges.bottom - 1) / 16) {
                if (column - 1 >= edges.left / 16)
                    link_sectors(column, row, column - 1, row + 1, layer);
                link_sectors(column, row, column, row + 1, layer);
            }
            if (row + 1 <= (edges.bottom - 1) / 16 && column + 1 <= (edges.right - 1) / 16)
                link_sectors(column, row, column + 1, row + 1, layer);
            link_transports(column, row, layer);
        }
    return 1;
}
