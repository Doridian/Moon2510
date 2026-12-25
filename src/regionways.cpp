// The ways between a level's regions (src/region.h): which are beside each
// other and how far, the regions a route goes through, and the route's
// first steps in them, 3 bits each.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "vehicle.h"
#include "building.h"
#include "region.h"
#include "mapfind.h"

extern "C" Level *g_current_level;              // the current level
extern "C" const signed char g_way_steps_x[8];  // the ways' steps in x,
extern "C" const signed char g_way_steps_y[8];  // and in y
extern "C" const WORD g_ground_distances[16];   // how long a tile takes, by its ground
extern "C" WORD g_region_search_number;         // the regions seen by the present search have this
extern "C" ObjectArray g_transport_buildings;   // where a building's transport leads to

// A search among the regions or the tiles uses one block: the regions still
// to look from, the nearest first, or each tile's distance (0xffff: not seen
// yet, 0xfefe and 0xfffe: not to be gone to)
union SearchRoom {
    WORD distances[256][256];
    MapRegion *regions[256 * 256 * sizeof(WORD) / sizeof(MapRegion *)];
};
extern "C" SearchRoom g_searched_tiles;

// The tiles still to look from: a heap, the nearest first
struct QueuedTile {
    BYTE x;                             // x
    BYTE y;                             // y
    WORD distance;                      // its distance
};
extern "C" QueuedTile g_way_queue[0x1000];

extern "C" MapRegion *__stdcall nearest_searched_region(int x, int y, const RegionArray *regions);
extern "C" void __stdcall move_into_region(int *x, int *y, const MapRegion *region);

const DWORD STOP = 0x40000;             // a tile with a building's transport


static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

// --- the tiles still to look from -----------------------------------------------

static __forceinline void first_tile(int x, int y)
{
    g_way_queue[0].x = (BYTE)x;
    g_way_queue[0].y = (BYTE)y;
    g_way_queue[0].distance = 0;
}

// The first taken out, count being how many are left
static __forceinline void take_first(int count)
{
    WORD last = g_way_queue[count].distance;
    int at = 0;
    if (count > 1) {
        do {
            int below = at * 2 + 1;
            if (at * 2 + 2 < count && g_way_queue[below + 1].distance < g_way_queue[below].distance)
                below = at * 2 + 2;
            if (last <= g_way_queue[below].distance)
                break;
            g_way_queue[at] = g_way_queue[below];
            at = below;
        } while (at * 2 + 1 < count);
    }
    g_way_queue[at] = g_way_queue[count];
}

static __forceinline void add_tile(int at, int x, int y, WORD distance)
{
    while (at > 0) {
        int above = (at - 1) / 2;
        if (distance >= g_way_queue[above].distance)
            break;
        g_way_queue[at] = g_way_queue[above];
        at = above;
    }
    g_way_queue[at].distance = distance;
    g_way_queue[at].x = (BYTE)x;
    g_way_queue[at].y = (BYTE)y;
}

// --- how far it is between two regions ---------------------------------------------

// From a tile to another through no regions but theirs, by the regions'
// numbers in their sectors: 0 if there's no way. The distances are cleared
// before (prepare_region_search).
extern "C" WORD __stdcall distance_within_two_regions(int to_x, int to_y, int x, int y, int layer, int kind,
                                                      int to_number, int number)
{
    first_tile(x, y);
    g_searched_tiles.distances[y][x] = 0;
    int to_column = to_x / 16;
    int to_row = to_y / 16;
    int from_column = x / 16;
    int from_row = y / 16;
    int count = 1;
    do {
        int at_x = g_way_queue[0].x;
        int at_y = g_way_queue[0].y;
        count--;
        WORD distance = g_searched_tiles.distances[at_y][at_x];
        take_first(count);
        for (int way = 0; way < 8; way++) {
            int next_x = g_way_steps_x[way] + at_x;
            int next_y = g_way_steps_y[way] + at_y;
            if (g_searched_tiles.distances[next_y][next_x] == 0xffff
                && (next_x / 16 == to_column && next_y / 16 == to_row
                        && g_region_numbers[layer][kind][next_y][next_x] == to_number
                    || next_x / 16 == from_column && next_y / 16 == from_row
                        && g_region_numbers[layer][kind][next_y][next_x] == number)
                && is_open(at_x, at_y, layer, way)) {
                WORD next = g_ground_distances[ground(g_tiles[next_y][next_x], layer)] + distance;
                add_tile(count++, next_x, next_y, next);
                g_searched_tiles.distances[next_y][next_x] = next;
                if (next_x == to_x && next_y == to_y)
                    return g_searched_tiles.distances[to_y][to_x];
            }
        }
    } while (count > 0);
    return 0;
}

// The rectangles the search may go to
struct Edges {
    int left;
    int right;
    int top;
    int bottom;

    // One tile more than a region on each side, but none the level doesn't have
    __forceinline void around(const MapRegion *region)
    {
        left = region->edges.left - 1;
        if (left < g_current_level->edges.left)
            left = region->edges.left;
        right = region->edges.right;
        if (right >= g_current_level->edges.right)
            right--;
        top = region->edges.top - 1;
        if (top < g_current_level->edges.top)
            top = region->edges.top;
        bottom = region->edges.bottom;
        if (bottom >= g_current_level->edges.bottom)
            bottom--;
    }
    __forceinline void of(const MapRegion *region)
    {
        left = region->edges.left;
        right = region->edges.right;
        top = region->edges.top;
        bottom = region->edges.bottom;
    }
    // Both made to hold the two
    __forceinline void join(Edges &other)
    {
        if (left <= other.left)
            other.left = left;
        else
            left = other.left;
        if (right < other.right)
            right = other.right;
        else
            other.right = right;
        if (other.top < top)
            top = other.top;
        else
            other.top = top;
        if (bottom < other.bottom)
            bottom = other.bottom;
        else
            other.bottom = bottom;
    }

    __forceinline void close() const    // its edge not to be gone to
    {
        memset(&g_searched_tiles.distances[top][left], 0xfe, (right - left) * sizeof(WORD));
        memset(&g_searched_tiles.distances[bottom][left], 0xfe, (right - left) * sizeof(WORD));
        for (int y = top; y <= bottom; y++) {
            g_searched_tiles.distances[y][right] = 0xfefe;
            g_searched_tiles.distances[y][left] = 0xfefe;
        }
    }
    __forceinline void clear() const    // and what's in it not seen yet
    {
        for (int y = top; y < bottom; y++)
            memset(&g_searched_tiles.distances[y][left], 0xff, (right - left) * sizeof(WORD));
    }
};

// The distances cleared for a search through one to three regions: the
// third's number in its sector, and its sector's row and column in bits 12
// and 8, or -1 without one
extern "C" unsigned __stdcall prepare_region_search(const MapRegion *first, const MapRegion *second,
                                                    const MapRegion *third)
{
    Edges one, two;
    one.around(first);
    if (second) {
        two.around(second);
        one.join(two);
    }
    one.close();
    if (third) {
        one.around(third);
        one.join(two);
    }
    if (second)
        two.close();
    if (third)
        one.close();
    one.of(first);
    if (second) {
        two.of(second);
        one.join(two);
    }
    one.clear();
    if (third) {
        one.of(third);
        one.join(two);
    }
    if (second)
        two.clear();
    if (!third)
        return 0xffffffff;
    one.clear();
    int x = third->inner_x;
    int y = third->inner_y;
    return g_region_numbers[third->ground_kind & 1][third->ground_kind >> 1 & 1][y][x]
        | (y / 16 << 4 | x / 16) << 8;
}

// --- arrays of regions --------------------------------------------------------------

// MFC's RemoveAt
static __forceinline void remove_from(RegionArray *regions, int index, int count)
{
    int move = regions->count - (index + count);
    HeldRegion *gone = &regions->elements[index];
    for (int left = count; left; left--, gone++)
        if (gone->region)
            gone->region->less();
    if (move)
        memcpy(&regions->elements[index], &regions->elements[index + count],
               move * sizeof *regions->elements);
    regions->count -= count;
}

// One made in a function let go of
static __forceinline void end_regions(RegionArray &regions)
{
    set_vftable(&regions, &RegionArray::vftable);
    if (regions.elements) {
        destruct_elements(regions.elements, regions.count);
        deallocate(regions.elements);
    }
}

// --- which regions are beside each other ---------------------------------------------

// Those of a sector and of one beside it
extern "C" void __stdcall link_sectors(int column, int row, int other_column, int other_row, int layer)
{
    RegionArray &regions = g_sector_regions[row + layer * 16][column];
    RegionArray &others = g_sector_regions[other_row + layer * 16][other_column];
    for (int i = 0; i < regions.count; i++) {
        for (int j = 0; j < others.count; j++) {
            MapRegion *region = regions.elements[i].region;
            MapRegion *other = others.elements[j].region;
            prepare_region_search(region, other, 0);
            if (!((other->ground_kind ^ region->ground_kind) & 6)) {
                WORD way = distance_within_two_regions(region->inner_x, region->inner_y, other->inner_x,
                                                       other->inner_y, layer, region->ground_kind >> 1 & 1, i
                                                       + 1, j + 1);
                if (way) {
                    region->link(other, way & LINK_LENGTH);
                    other->link(region, way & LINK_LENGTH);
                }
            }
        }
    }
}

// Where a building's transport on a tile leads: the building it's in now, or
// the one numbered from 1 it can go to: its length, or 0xfffe (none now) and
// 0xffff (no more)
extern "C" BYTE g_transport_buildings_statics;  // bit 0: g_transport_buildings is made
extern "C" void destruct_transport_buildings();  // and it's unmade

static __forceinline void forget_found()
{
    if (g_transport_buildings.count > 0) {
        CountedObject **object = (CountedObject **)g_transport_buildings.elements;
        for (int count = g_transport_buildings.count; count; count--, object++)
            if (*object)
                (*object)->give_up();
        g_transport_buildings.count = 0;
    }
}

extern "C" WORD __stdcall transport_destination(int number, int *x, int *y, int *layer)
{
    make_once(g_transport_buildings, g_transport_buildings_statics, 1, destruct_transport_buildings);
    Position position(0, 0, 0);
    int facing;
    forget_found();
    Building *building = (Building *)teleport_or_tunnel_at(*x, *y, *layer);
    if (building) {
        if (!number) {
            Building *other = building->get_linked_building();
            if (other) {
                other->place_and_facing(&position, &facing);
                *x = position.x >> 8;
                *y = position.y >> 8;
                *layer = position.z >> 13;
                forget_found();
                return 0x100;
            }
        } else {
            building->find_linked_exits(&g_transport_buildings);
            if (number - 1 < g_transport_buildings.count) {
                ((ScriptedUnit *)g_transport_buildings.elements[number - 1])->place_and_facing(&position,
                                                                                               &facing);
                *x = position.x >> 8;
                *y = position.y >> 8;
                *layer = position.z >> 13;
                forget_found();
                return 0x100;
            }
        }
    }
    forget_found();
    return 0xffff;
}

// A sector's regions beside those its transports lead to
extern "C" void __stdcall link_transports(int column, int row, int layer)
{
    for (int y = row * 16; y < (row + 1) * 16; y++)
        for (int x = column * 16; x < (column + 1) * 16; x++) {
            if (!(g_tiles[y][x] & STOP))
                continue;
            int to_x = x;
            int to_y = y;
            int to_layer = layer;
            WORD way = transport_destination(0, &to_x, &to_y, &to_layer);
            if (way < 0xfffe) {
                for (int kind = 0; kind < 2; kind++) {
                    MapRegion *region = region_at(x, y, layer, kind);
                    MapRegion *other = region_at(to_x, to_y, to_layer, kind);
                    if (region && other && region != other) {
                        region->link(other, way & LINK_LENGTH | LINK_STOP);
                        other->link(region, (short)(way & LINK_LENGTH | LINK_STOP | LINK_CLOSED));
                    }
                }
            }
            to_x = x;
            to_y = y;
            to_layer = layer;
            int number = 1;
            for (way = transport_destination(number, &to_x, &to_y, &to_layer); way != 0xffff;
                 way = transport_destination(number, &to_x, &to_y, &to_layer)) {
                if (way < 0xfffe) {
                    for (int kind = 0; kind < 2; kind++) {
                        MapRegion *region = region_at(x, y, layer, kind);
                        MapRegion *other = region_at(to_x, to_y, to_layer, kind);
                        if (region && other && region != other) {
                            region->link(other,
                                         (short)(way & LINK_LENGTH | LINK_STOP | LINK_CLOSED));
                            other->link(region, way & LINK_LENGTH | LINK_STOP);
                        }
                    }
                }
                to_x = x;
                to_y = y;
                to_layer = layer;
                number++;
            }
        }
}

// A tile of a region with a transport that leads to another: whether there is one
extern "C" int __stdcall find_transport_to(int *x, int *y, const MapRegion *region,
                                           const MapRegion *other)
{
    int layer = region->ground_kind & 1;
    BYTE (*numbers)[256] = g_region_numbers[layer][region->ground_kind >> 1 & 1];
    BYTE number = numbers[region->inner_y][region->inner_x];
    int first_x = region->inner_x / 16 * 16;
    int first_y = region->inner_y / 16 * 16;
    for (int at_x = first_x; at_x < first_x + 16; at_x++)
        for (int at_y = first_y; at_y < first_y + 16; at_y++) {
            if (numbers[at_y][at_x] != number || !(g_tiles[at_y][at_x] & STOP))
                continue;
            int to_x = at_x;
            int to_y = at_y;
            int to_layer = layer;
            if (transport_destination(0, &to_x, &to_y, &to_layer) >= 0xfffe)
                continue;
            if (region_at(to_x, to_y, to_layer, region->ground_kind >> 1 & 1) == other) {
                *x = at_x;
                *y = at_y;
                return 1;
            }
        }
    return 0;
}

// --- the regions a route goes through ------------------------------------------------

// Where a region of a distance goes among those still to look from
static __forceinline int place_of(WORD distance, int count)
{
    int low = 0;
    int high = count;
    while (low < high) {
        int middle = (low + high) / 2;
        if (g_searched_tiles.regions[middle]->way_distance < distance)
            low = middle + 1;
        else
            high = middle;
    }
    return low;
}

static __forceinline int place_of(const MapRegion *region, int count)
{
    WORD distance = region->way_distance;
    int at = place_of(distance, count);
    if (g_searched_tiles.regions[at] == region)
        return at;
    int i;
    for (i = at - 1; i >= 0 && g_searched_tiles.regions[i]->way_distance == distance; i--)
        if (g_searched_tiles.regions[i] == region)
            break;
    for (i = at + 1; i < count && g_searched_tiles.regions[i]->way_distance == distance; i++)
        if (g_searched_tiles.regions[i] == region)
            return i;
    return -1;
}

// How far it is from a region to another, 0 if there's no way; those seen
// have the search's number and how far they are
extern "C" WORD __stdcall region_distance(MapRegion *from, MapRegion *to)
{
    WORD best = 0xffff;
    if (++g_region_search_number == 0) {
        for (int layer = 0; layer < 2; layer++)
            for (int row = 0; row < 16; row++)
                for (int column = 0; column < 16; column++) {
                    RegionArray &regions = g_sector_regions[layer * 16 + row][column];
                    for (int i = 0; i < regions.count; i++)
                        regions.elements[i].region->last_search = 0;
                }
        g_region_search_number = 1;
    }
    from->way_distance = 0;
    from->last_search = g_region_search_number;
    g_searched_tiles.regions[0] = from;
    int count = 1;
    do {
        MapRegion *region = g_searched_tiles.regions[0];
        count--;
        WORD distance = region->way_distance;
        move_bytes(&g_searched_tiles.regions[0], &g_searched_tiles.regions[1],
                count * sizeof g_searched_tiles.regions[0]);
        if (best < distance)
            break;
        for (int i = 0; i < region->neighbours.count; i++) {
            short way = region->neighbour_ways.elements[i];
            if (way < 0)
                continue;
            WORD next = (way & LINK_LENGTH) + distance;
            MapRegion *other = region->neighbours.elements[i].region;
            if (other->last_search == g_region_search_number) {
                if (other->way_distance <= next)
                    continue;
                int was = place_of(other, count);
                int at = place_of(next, count);
                move_bytes(&g_searched_tiles.regions[at + 1], &g_searched_tiles.regions[at],
                        (was - at) * sizeof g_searched_tiles.regions[0]);
                g_searched_tiles.regions[at] = other;
            } else {
                int at = place_of(next, count);
                move_bytes(&g_searched_tiles.regions[at + 1], &g_searched_tiles.regions[at],
                        (count - at) * sizeof g_searched_tiles.regions[0]);
                count++;
                g_searched_tiles.regions[at] = other;
            }
            other->last_search = g_region_search_number;
            other->way_distance = next;
            if (other == to)
                best = next;
        }
    } while (count > 0);
    if (best == 0xffff)
        return 0;
    return to->way_distance;
}

// MFC's InsertAt
static __forceinline void insert_first(RegionArray *regions, MapRegion *region)
{
    int size = regions->count;
    if (size <= 0)
        array_set_size(regions, 1);
    else {
        regions->set_size(size + 1, -1, 1);
        if (regions->elements[size].region)
            regions->elements[size].region->less();
        move_bytes(&regions->elements[1], &regions->elements[0], size * sizeof *regions->elements);
        construct_elements(&regions->elements[0], 1);
    }
    MapRegion *old = regions->elements[0].region;
    regions->elements[0].region = region;
    if (region)
        region->more();
    if (old)
        old->less();
}

// The regions of the way just found, from its last back to its first, put
// before the others; stops: a bit for each step, the first's the lowest, set
// where it's by a building's transport
extern "C" void __stdcall list_regions_of_way(MapRegion *from, MapRegion *to,
                                              RegionArray *regions, unsigned *stops)
{
    int distance = to->way_distance;
    int before = 0xffff;
    MapRegion *other = 0;
    *stops = 0;
    regions->add(to);
    while (to != from) {
        int i;
        for (i = 0; i < to->neighbours.count; i++) {
            other = to->neighbours.elements[i].region;
            if (other->last_search == g_region_search_number) {
                before = other->way_distance;
                if ((to->neighbour_ways.elements[i] & LINK_LENGTH) + before == distance)
                    break;
            }
        }
        *stops <<= 1;
        if (to->neighbour_ways.elements[i] & LINK_STOP)
            *stops |= 1;
        insert_first(regions, other);
        distance = before;
        to = other;
    }
}

// Of the regions seen that are in the sectors from a tile's to another's, the
// first one: the nearest to the tile in its sector
extern "C" MapRegion *__stdcall nearest_reached_region(int x, int y, int to_x, int to_y, int layer)
{
    int to_column = to_x / 16;
    int to_row = to_y / 16;
    int column = x / 16;
    int row = y / 16;
    int across = to_column - column;
    int down = to_row - row;
    if (across == 0 && down == 0)
        return nearest_searched_region(to_x, to_y, &g_sector_regions[layer * 16 + to_row][to_column]);
    int i;
    if (magnitude(across) <= magnitude(down)) {
        if (to_row <= row) {
            for (i = to_row; i <= row; i++) {
                MapRegion *region = nearest_searched_region(to_x, to_y,
                    &g_sector_regions[0][(i - to_row) * across / down + (layer * 16 + i) * 16 + to_column]);
                if (region)
                    return region;
            }
        } else {
            for (i = to_row; i >= row; i--) {
                MapRegion *region = nearest_searched_region(to_x, to_y,
                    &g_sector_regions[0][(i - to_row) * across / down + (layer * 16 + i) * 16 + to_column]);
                if (region)
                    return region;
            }
        }
    } else if (to_column <= column) {
        for (i = to_column; i <= column; i++) {
            MapRegion *region = nearest_searched_region(to_x, to_y,
                &g_sector_regions[0][((i - to_column) * down / across + layer * 16 + to_row) * 16 + i]);
            if (region)
                return region;
        }
    } else {
        for (i = to_column; i >= column; i--) {
            MapRegion *region = nearest_searched_region(to_x, to_y,
                &g_sector_regions[0][((i - to_column) * down / across + layer * 16 + to_row) * 16 + i]);
            if (region)
                return region;
        }
    }
    return 0;
}

// --- a route ---------------------------------------------------------------------------

// How far it is from a tile to another for a unit, by its speeds on each
// ground and what more it takes by what stands on a tile (0xffff: it can't);
// 0 if there's no way. It's left in the distances, for steps_down_distances.
extern "C" WORD __stdcall find_tile_distances(int to_x, int to_y, int x, int y, int layer,
                                              const RouteSpeeds *speeds, const WORD *limits)
{
    first_tile(x, y);
    g_searched_tiles.distances[y][x] = 0;
    int count = 1;
    do {
        int at_x = g_way_queue[0].x;
        int at_y = g_way_queue[0].y;
        count--;
        int distance = g_searched_tiles.distances[at_y][at_x];
        take_first(count);
        for (int way = 0; way < 8; way++) {
            int next_x = g_way_steps_x[way] + at_x;
            int next_y = g_way_steps_y[way] + at_y;
            if (g_searched_tiles.distances[next_y][next_x] != 0xffff)
                continue;
            DWORD cell = g_tiles[next_y][next_x];
            int stands = cell >> (layer * 3 + 12) & 7;
            if (!is_open(at_x, at_y, layer, way) && stands != 4)
                continue;
            WORD speed = (&speeds->field_0)[ground(cell, layer)];
            WORD more = limits[stands];
            if (speed == 0 || more == 0xffff) {
                g_searched_tiles.distances[next_y][next_x] = 0xfffe;
                continue;
            }
            int next = more + speed + distance;
            if (next >= 0xffff) {
                g_searched_tiles.distances[next_y][next_x] = 0xfffe;
                continue;
            }
            add_tile(count++, next_x, next_y, (WORD)next);
            g_searched_tiles.distances[next_y][next_x] = (WORD)next;
            if (next_x == to_x && next_y == to_y)
                return g_searched_tiles.distances[to_y][to_x];
        }
    } while (count > 0);
    return 0;
}

// The steps from a tile down the distances, up to 19, to the end or into the
// region with the number given: a region entered that isn't the next one is
// put in its place, and the route says so
extern "C" unsigned __int64 __stdcall steps_down_distances(int x, int y, int layer, int kind, unsigned number,
                                                           RegionArray *regions)
{
    int region_kind = regions->elements[0].region->ground_kind >> 1 & 1;
    WORD distance = g_searched_tiles.distances[y][x];
    unsigned __int64 route = 0;
    int entered = 0;
    int steps = 0;
    int shift = 0;
    int next = 1;
    int next_x = x;                         // (the original's aren't set at first)
    int next_y = y;
    do {
        int best = 8;                       // no way is nearer: it stays where it was
        for (int way = 0; way < 8; way++) {
            if (!is_open(x, y, layer, way))
                continue;
            WORD there = g_searched_tiles.distances[g_way_steps_y[way] + y][g_way_steps_x[way] + x];
            if (there < distance) {
                distance = there;
                best = way;
                next_x = g_way_steps_x[way] + x;
                next_y = g_way_steps_y[way] + y;
            }
        }
        x = next_x;
        y = next_y;
        MapRegion *region = region_at(x, y, layer, region_kind);
        if (regions->elements[next - 1].region != region) {
            if (next >= regions->count || regions->elements[next].region != region) {
                if (regions->count != next)
                    remove_from(regions, next, regions->count - next);
                regions->add_inline(region);
                entered = 1;                // not for one that was next already
            }
            next++;
        }
        route |= (unsigned __int64)best << shift;
        if (distance == 0
            || number != 0xffffffff && g_region_numbers[layer][kind][y][x] == (BYTE)number
                && x / 16 == (number >> 8 & 15) && y / 16 == (number >> 12 & 15)) {
            steps++;
            break;
        }
        shift += 3;
        steps++;
    } while (shift < 57);
    if (distance == 0)
        route |= ROUTE_ENDS;
    if (entered)
        route |= ROUTE_REGIONS;
    return route | (unsigned __int64)steps << 59;
}

// Which of a region's neighbours is by a building's transport from it
static __forceinline int has_stop(const MapRegion *region, const MapRegion *next)
{
    int found = 0;
    for (int i = 0; i < region->neighbours.count; i++)
        if (region->neighbours.elements[i].region == next && region->neighbour_ways.elements[i] & LINK_STOP)
            found = 1;
    return found;
}

// Of the regions the search has seen that are at a tile or beside it, the
// nearest to where it began
static __forceinline MapRegion *nearest_seen(int x, int y, int layer, int kind)
{
    WORD least = 0xffff;
    MapRegion *nearest;
    for (int across = -1; across < 2; across++)
        for (int down = -1; down < 2; down++) {
            MapRegion *region = region_at(x + across, y + down, layer, kind);
            if (region && region->last_search == g_region_search_number && region->way_distance < least) {
                least = region->way_distance;
                nearest = region;
            }
        }
    return least != 0xffff ? nearest : 0;
}

extern "C" unsigned __int64 __stdcall find_route(int x, int y, int layer, int to_x, int to_y,
                                                 int to_layer, int kind,
                                                 const RouteSpeeds *speeds, const WORD *limits,
                                                 RegionArray *regions)
{
    if (x == to_x && y == to_y && layer == to_layer) {
        regions->set_size(0, -1, 1);
        return 0;
    }
    MapRegion *from = region_at(x, y, layer, kind);
    if (!from)
        return 0;
    while (regions->count && regions->elements[0].region != from)
        regions->remove_at(0);
    int at_x, at_y;
    int i;
    if (regions->count == 0) {
        MapRegion *to = region_at(to_x, to_y, to_layer, kind);
        unsigned stops;
        if (from == to) {
            regions->add(from);
            stops = 0;
        } else {
            if (!region_distance(from, to)) {
                to = nearest_seen(to_x, to_y, to_layer, kind);
                if (!to) {
                    to = nearest_reached_region(from->inner_x, from->inner_y, to_x, to_y, from->ground_kind
                                                & 1);
                    if (!to)
                        return 0;
                }
            }
            list_regions_of_way(from, to, regions, &stops);
        }
        for (i = 0; i < 2; i++)
            if (stops & 1 << i)
                break;
        if (i < 2) {
            find_transport_to(&at_x, &at_y, regions->elements[i].region, regions->elements[i + 1].region);
            if (x == at_x && y == at_y)
                return ROUTE_ENDS;
        } else if (regions->count > 2) {
            at_x = regions->elements[2].region->inner_x;
            at_y = regions->elements[2].region->inner_y;
        } else {
            MapRegion *last = region_at(to_x, to_y, to_layer, kind);
            i = regions->count - 1;
            at_x = to_x;
            at_y = to_y;
            if (last != regions->elements[i].region) {
                move_into_region(&at_x, &at_y, regions->elements[i].region);
                if (x == at_x && y == at_y) {
                    regions->set_size(0, -1, 1);
                    return 0;
                }
            }
        }
    } else {
        i = regions->count;
        if (i > 1 && has_stop(regions->elements[0].region, regions->elements[1].region))
            i = 0;
        if (i > 2 && has_stop(regions->elements[1].region, regions->elements[2].region))
            i = 1;
        if (i < 2 && i < regions->count) {
            find_transport_to(&at_x, &at_y, regions->elements[i].region, regions->elements[i + 1].region);
            if (x == at_x && y == at_y)
                return ROUTE_ENDS;
        } else if (regions->count > 2) {
            i = 2;
            at_x = regions->elements[2].region->inner_x;
            at_y = regions->elements[2].region->inner_y;
        } else {
            i = regions->count - 1;
            MapRegion *last = region_at(to_x, to_y, to_layer, kind);
            at_x = to_x;
            at_y = to_y;
            if (last != regions->elements[i].region) {
                move_into_region(&at_x, &at_y, regions->elements[i].region);
                if (x == at_x && y == at_y) {
                    regions->set_size(0, -1, 1);
                    return 0;
                }
            }
        }
    }
    unsigned number = prepare_region_search(regions->elements[0].region,
                                            i < 1 ? 0 : regions->elements[1].region,
                                            i < 2 ? 0 : regions->elements[2].region);
    if (!find_tile_distances(x, y, at_x, at_y, layer, speeds, limits))
        return 0;
    return steps_down_distances(x, y, layer, kind, number, regions);
}

// How far it is from a tile to another by the regions, or -1. What's asked
// for by the high bits of kind: 0x80, only right to it; 0x40, only whether,
// 0. Else the nearest the search can reach is put into the tile.
extern "C" int __stdcall distance_by_regions(int x, int y, int layer, int *to_x, int *to_y, int *to_layer,
                                             unsigned kind)
{
    RegionArray regions;
    regions.start();
    if (x == *to_x && y == *to_y && layer == *to_layer)
        return 0;
    MapRegion *from = region_at(x, y, layer, kind);
    if (!from) {
        end_regions(regions);
        return -1;
    }
    MapRegion *to = region_at(*to_x, *to_y, *to_layer, kind);
    if (!to && kind & 0x80) {
        end_regions(regions);
        return -1;
    }
    if (from == to)
        regions.add(from);
    else {
        if (!region_distance(from, to)) {
            if (kind & 0x80) {
                end_regions(regions);
                return -1;
            }
            to = nearest_seen(*to_x, *to_y, *to_layer, kind);
            if (!to) {
                to = nearest_reached_region(from->inner_x, from->inner_y, *to_x, *to_y, from->ground_kind
                                            & 1);
                if (!to) {
                    end_regions(regions);
                    return -1;
                }
            }
            *to_x = to->inner_x;
            *to_y = to->inner_y;
            *to_layer = to->ground_kind & 1;
        }
        unsigned stops;
        list_regions_of_way(from, to, &regions, &stops);
    }
    if (kind & 0x40) {
        end_regions(regions);
        return 0;
    }
    int length = 0;
    for (int i = 0; i < regions.count - 1; i++) {
        MapRegion *region = regions.elements[i].region;
        int j;
        for (j = 0; j < region->neighbours.count; j++)
            if (region->neighbours.elements[j].region == regions.elements[i + 1].region)
                break;
        length += region->neighbour_ways.elements[j] & LINK_LENGTH;
    }
    end_regions(regions);
    return length;
}

// --- in the air -------------------------------------------------------------------------

// The steps in a line from a tile to another, up to 19; it ends before one
// that can't be flown over
extern "C" unsigned __int64 __stdcall route_in_air(int x, int y, int to_x, int to_y,
                                                   int layer)
{
    unsigned __int64 route = 0;
    int steps = 0;
    int across = to_x - x;
    int down = to_y - y;
    int shift = 0;
    int i;
    if (magnitude(across) > magnitude(down)) {
        int before = y;
        if (x < to_x) {
            for (i = x + 1; i <= to_x; i++) {
                int row = (i - x) * down / across + y;
                int way = row == before ? 1 : row >= before ? 6 : 5;
                if ((g_height_halves[row][i] & 0xf000) == 0xf000)
                    break;
                route |= (__int64)way << shift;
                shift += 3;
                steps++;
                before = row;
                if (shift == 57)
                    break;
            }
        } else {
            for (i = x - 1; i >= to_x; i--) {
                int row = (i - x) * down / across + y;
                int way = row == before ? 3 : row >= before ? 7 : 4;
                if ((g_height_halves[row][i] & 0xf000) == 0xf000)
                    break;
                route |= (__int64)way << shift;
                shift += 3;
                steps++;
                before = row;
                if (shift == 57)
                    break;
            }
        }
    } else {
        int before = x;
        if (y < to_y) {
            for (i = y + 1; i <= to_y; i++) {
                int column = (i - y) * across / down + x;
                int way = column == before ? 2 : column < before ? 7 : 6;
                if ((g_height_halves[i][column] & 0xf000) == 0xf000)
                    break;
                route |= (__int64)way << shift;
                shift += 3;
                steps++;
                before = column;
                if (shift == 57)
                    break;
            }
        } else {
            for (i = y - 1; i >= to_y; i--) {
                int column = (i - y) * across / down + x;
                int way = column == before ? 0 : column >= before ? 5 : 4;
                if ((g_height_halves[i][column] & 0xf000) == 0xf000)
                    break;
                route |= (__int64)way << shift;
                shift += 3;
                steps++;
                before = column;
                if (shift == 57)
                    break;
            }
        }
    }
    if (steps != 19)
        route |= ROUTE_ENDS;
    return route | (unsigned __int64)steps << 59;
}

// A route's steps after another's
extern "C" unsigned __int64 __stdcall join_routes(unsigned __int64 first, unsigned __int64 second)
{
    int steps = (int)(first >> 59);
    if (steps == 0)
        return second ? second : first;
    int more = (int)(second >> 59);
    for (int i = 0; steps < (int)(first >> 59) + more && i < more; i++, steps++)
        first |= (second >> i * 3 & 7) << steps * 3;
    if (steps < (int)(first >> 59) + more && second & ROUTE_ENDS)
        first |= ROUTE_ENDS;
    return first & (((unsigned __int64)1 << 59) - 1) | (__int64)steps << 59;
}
