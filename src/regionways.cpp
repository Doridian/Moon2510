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

extern "C" Class_0073a940 *DAT_00767abc;        // the current level
extern "C" const signed char DAT_0073a878[8];   // the ways' steps in x,
extern "C" const signed char DAT_0073a880[8];   // and in y
extern "C" const WORD DAT_0073a898[16];         // how long a tile takes, by its ground
extern "C" WORD DAT_009d08bc;                   // the regions seen by the present search have this
extern "C" Class_0072bcd4 DAT_00789db8;         // where a building's transport leads to

// A search among the regions or the tiles uses one block: the regions still
// to look from, the nearest first, or each tile's distance (0xffff: not seen
// yet, 0xfefe and 0xfffe: not to be gone to)
union Type_0078c0a0 {
    WORD distances[256][256];
    Class_0073a9c8 *regions[256 * 256 * sizeof(WORD) / sizeof(Class_0073a9c8 *)];
};
extern "C" Type_0078c0a0 DAT_0078c0a0;

// The tiles still to look from: a heap, the nearest first
struct Type_007ac0a0 {
    BYTE field_0;                       // x
    BYTE field_1;                       // y
    WORD field_2;                       // its distance
};
extern "C" Type_007ac0a0 DAT_007ac0a0[0x1000];

extern "C" Class_0073a9c8 *__stdcall FUN_00566600(int x, int y, const Class_00732c54 *regions);
extern "C" void __stdcall FUN_00566690(int *x, int *y, const Class_0073a9c8 *region);

const DWORD STOP = 0x40000;             // a tile with a building's transport

// A route's flags, below its number of steps (the top 5 bits)
const unsigned __int64 ROUTE_ENDS = (unsigned __int64)0x2000000 << 32;      // that's all of it
const unsigned __int64 ROUTE_REGIONS = (unsigned __int64)0x4000000 << 32;   // into another region

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

// --- the tiles still to look from -----------------------------------------------

static __forceinline void first_tile(int x, int y)
{
    DAT_007ac0a0[0].field_0 = (BYTE)x;
    DAT_007ac0a0[0].field_1 = (BYTE)y;
    DAT_007ac0a0[0].field_2 = 0;
}

// The first taken out, count being how many are left
static __forceinline void take_first(int count)
{
    WORD last = DAT_007ac0a0[count].field_2;
    int at = 0;
    if (count > 1) {
        do {
            int below = at * 2 + 1;
            if (at * 2 + 2 < count && DAT_007ac0a0[below + 1].field_2 < DAT_007ac0a0[below].field_2)
                below = at * 2 + 2;
            if (last <= DAT_007ac0a0[below].field_2)
                break;
            DAT_007ac0a0[at] = DAT_007ac0a0[below];
            at = below;
        } while (at * 2 + 1 < count);
    }
    DAT_007ac0a0[at] = DAT_007ac0a0[count];
}

static __forceinline void add_tile(int at, int x, int y, WORD distance)
{
    while (at > 0) {
        int above = (at - 1) / 2;
        if (distance >= DAT_007ac0a0[above].field_2)
            break;
        DAT_007ac0a0[at] = DAT_007ac0a0[above];
        at = above;
    }
    DAT_007ac0a0[at].field_2 = distance;
    DAT_007ac0a0[at].field_0 = (BYTE)x;
    DAT_007ac0a0[at].field_1 = (BYTE)y;
}

// --- how far it is between two regions ---------------------------------------------

// From a tile to another through no regions but theirs, by the regions'
// numbers in their sectors: 0 if there's no way. The distances are cleared
// before (0x5667b0).
extern "C" WORD __stdcall FUN_00564540(int to_x, int to_y, int x, int y, int layer, int kind,
                                       int to_number, int number)
{
    first_tile(x, y);
    DAT_0078c0a0.distances[y][x] = 0;
    int to_column = to_x / 16;
    int to_row = to_y / 16;
    int from_column = x / 16;
    int from_row = y / 16;
    int count = 1;
    do {
        int at_x = DAT_007ac0a0[0].field_0;
        int at_y = DAT_007ac0a0[0].field_1;
        count--;
        WORD distance = DAT_0078c0a0.distances[at_y][at_x];
        take_first(count);
        for (int way = 0; way < 8; way++) {
            int next_x = DAT_0073a878[way] + at_x;
            int next_y = DAT_0073a880[way] + at_y;
            if (DAT_0078c0a0.distances[next_y][next_x] == 0xffff
                && (next_x / 16 == to_column && next_y / 16 == to_row
                        && DAT_0089c8a0[layer][kind][next_y][next_x] == to_number
                    || next_x / 16 == from_column && next_y / 16 == from_row
                        && DAT_0089c8a0[layer][kind][next_y][next_x] == number)
                && is_open(at_x, at_y, layer, way)) {
                WORD next = DAT_0073a898[ground(DAT_008dc8a0[next_y][next_x], layer)] + distance;
                add_tile(count++, next_x, next_y, next);
                DAT_0078c0a0.distances[next_y][next_x] = next;
                if (next_x == to_x && next_y == to_y)
                    return DAT_0078c0a0.distances[to_y][to_x];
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
    __forceinline void around(const Class_0073a9c8 *region)
    {
        left = region->field_18.left - 1;
        if (left < DAT_00767abc->field_8.left)
            left = region->field_18.left;
        right = region->field_18.right;
        if (right >= DAT_00767abc->field_8.right)
            right--;
        top = region->field_18.top - 1;
        if (top < DAT_00767abc->field_8.top)
            top = region->field_18.top;
        bottom = region->field_18.bottom;
        if (bottom >= DAT_00767abc->field_8.bottom)
            bottom--;
    }
    __forceinline void of(const Class_0073a9c8 *region)
    {
        left = region->field_18.left;
        right = region->field_18.right;
        top = region->field_18.top;
        bottom = region->field_18.bottom;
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
        memset(&DAT_0078c0a0.distances[top][left], 0xfe, (right - left) * sizeof(WORD));
        memset(&DAT_0078c0a0.distances[bottom][left], 0xfe, (right - left) * sizeof(WORD));
        for (int y = top; y <= bottom; y++) {
            DAT_0078c0a0.distances[y][right] = 0xfefe;
            DAT_0078c0a0.distances[y][left] = 0xfefe;
        }
    }
    __forceinline void clear() const    // and what's in it not seen yet
    {
        for (int y = top; y < bottom; y++)
            memset(&DAT_0078c0a0.distances[y][left], 0xff, (right - left) * sizeof(WORD));
    }
};

// The distances cleared for a search through one to three regions: the
// third's number in its sector, and its sector's row and column in bits 12
// and 8, or -1 without one
extern "C" unsigned __stdcall FUN_005667b0(const Class_0073a9c8 *first, const Class_0073a9c8 *second,
                                           const Class_0073a9c8 *third)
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
    int x = third->field_8;
    int y = third->field_c;
    return DAT_0089c8a0[third->field_10 & 1][third->field_10 >> 1 & 1][y][x]
        | (y / 16 << 4 | x / 16) << 8;
}

// --- arrays of regions --------------------------------------------------------------

// MFC's RemoveAt
static __forceinline void remove_from(Class_00732c54 *regions, int index, int count)
{
    int move = regions->field_8 - (index + count);
    Type_0063b4f0 *gone = &regions->field_4[index];
    for (int left = count; left; left--, gone++)
        if (gone->field_0)
            gone->field_0->less();
    if (move)
        memcpy(&regions->field_4[index], &regions->field_4[index + count],
               move * sizeof *regions->field_4);
    regions->field_8 -= count;
}

// One made in a function let go of
static __forceinline void end_regions(Class_00732c54 &regions)
{
    set_vftable(&regions, &Class_00732c54::vftable);
    if (regions.field_4) {
        destruct_elements(regions.field_4, regions.field_8);
        FUN_0071e2bc(regions.field_4);
    }
}

// --- which regions are beside each other ---------------------------------------------

// Those of a sector and of one beside it
extern "C" void __stdcall FUN_005636f0(int column, int row, int other_column, int other_row, int layer)
{
    Class_00732c54 &regions = DAT_0089a0a0[row + layer * 16][column];
    Class_00732c54 &others = DAT_0089a0a0[other_row + layer * 16][other_column];
    for (int i = 0; i < regions.field_8; i++) {
        for (int j = 0; j < others.field_8; j++) {
            Class_0073a9c8 *region = regions.field_4[i].field_0;
            Class_0073a9c8 *other = others.field_4[j].field_0;
            FUN_005667b0(region, other, 0);
            if (!((other->field_10 ^ region->field_10) & 6)) {
                WORD way = FUN_00564540(region->field_8, region->field_c, other->field_8,
                                        other->field_c, layer, region->field_10 >> 1 & 1, i + 1, j + 1);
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
extern "C" BYTE LSDAT_007aafb4;           // bit 0: DAT_00789db8 is made
extern "C" void FUN_005677a0();         // and it's unmade

static __forceinline void forget_found()
{
    if (DAT_00789db8.field_8 > 0) {
        Class_0073d150 **object = (Class_0073d150 **)DAT_00789db8.field_4;
        for (int count = DAT_00789db8.field_8; count; count--, object++)
            if (*object)
                (*object)->give_up();
        DAT_00789db8.field_8 = 0;
    }
}

extern "C" WORD __stdcall FUN_00567510(int number, int *x, int *y, int *layer)
{
    make_once(DAT_00789db8, LSDAT_007aafb4, 1, FUN_005677a0);
    Type_004127b0 position(0, 0, 0);
    int facing;
    forget_found();
    Class_0072c744 *building = (Class_0072c744 *)FUN_005492d0(*x, *y, *layer);
    if (building) {
        if (!number) {
            Class_0072c744 *other = building->FUN_00430d00();
            if (other) {
                other->FUN_00410c40(&position, &facing);
                *x = position.field_0 >> 8;
                *y = position.field_2 >> 8;
                *layer = position.field_4 >> 13;
                forget_found();
                return 0x100;
            }
        } else {
            building->FUN_00430d10(&DAT_00789db8);
            if (number - 1 < DAT_00789db8.field_8) {
                ((Class_0073619c *)DAT_00789db8.field_4[number - 1])->FUN_00410c40(&position, &facing);
                *x = position.field_0 >> 8;
                *y = position.field_2 >> 8;
                *layer = position.field_4 >> 13;
                forget_found();
                return 0x100;
            }
        }
    }
    forget_found();
    return 0xffff;
}

// A sector's regions beside those its transports lead to
extern "C" void __stdcall FUN_00563a60(int column, int row, int layer)
{
    for (int y = row * 16; y < (row + 1) * 16; y++)
        for (int x = column * 16; x < (column + 1) * 16; x++) {
            if (!(DAT_008dc8a0[y][x] & STOP))
                continue;
            int to_x = x;
            int to_y = y;
            int to_layer = layer;
            WORD way = FUN_00567510(0, &to_x, &to_y, &to_layer);
            if (way < 0xfffe) {
                for (int kind = 0; kind < 2; kind++) {
                    Class_0073a9c8 *region = region_at(x, y, layer, kind);
                    Class_0073a9c8 *other = region_at(to_x, to_y, to_layer, kind);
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
            for (way = FUN_00567510(number, &to_x, &to_y, &to_layer); way != 0xffff;
                 way = FUN_00567510(number, &to_x, &to_y, &to_layer)) {
                if (way < 0xfffe) {
                    for (int kind = 0; kind < 2; kind++) {
                        Class_0073a9c8 *region = region_at(x, y, layer, kind);
                        Class_0073a9c8 *other = region_at(to_x, to_y, to_layer, kind);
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
extern "C" int __stdcall FUN_00565f40(int *x, int *y, const Class_0073a9c8 *region,
                                      const Class_0073a9c8 *other)
{
    int layer = region->field_10 & 1;
    BYTE (*numbers)[256] = DAT_0089c8a0[layer][region->field_10 >> 1 & 1];
    BYTE number = numbers[region->field_c][region->field_8];
    int first_x = region->field_8 / 16 * 16;
    int first_y = region->field_c / 16 * 16;
    for (int at_x = first_x; at_x < first_x + 16; at_x++)
        for (int at_y = first_y; at_y < first_y + 16; at_y++) {
            if (numbers[at_y][at_x] != number || !(DAT_008dc8a0[at_y][at_x] & STOP))
                continue;
            int to_x = at_x;
            int to_y = at_y;
            int to_layer = layer;
            if (FUN_00567510(0, &to_x, &to_y, &to_layer) >= 0xfffe)
                continue;
            if (region_at(to_x, to_y, to_layer, region->field_10 >> 1 & 1) == other) {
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
        if (DAT_0078c0a0.regions[middle]->field_12 < distance)
            low = middle + 1;
        else
            high = middle;
    }
    return low;
}

static __forceinline int place_of(const Class_0073a9c8 *region, int count)
{
    WORD distance = region->field_12;
    int at = place_of(distance, count);
    if (DAT_0078c0a0.regions[at] == region)
        return at;
    int i;
    for (i = at - 1; i >= 0 && DAT_0078c0a0.regions[i]->field_12 == distance; i--)
        if (DAT_0078c0a0.regions[i] == region)
            break;
    for (i = at + 1; i < count && DAT_0078c0a0.regions[i]->field_12 == distance; i++)
        if (DAT_0078c0a0.regions[i] == region)
            return i;
    return -1;
}

// How far it is from a region to another, 0 if there's no way; those seen
// have the search's number and how far they are
extern "C" WORD __stdcall FUN_00564840(Class_0073a9c8 *from, Class_0073a9c8 *to)
{
    WORD best = 0xffff;
    if (++DAT_009d08bc == 0) {
        for (int layer = 0; layer < 2; layer++)
            for (int row = 0; row < 16; row++)
                for (int column = 0; column < 16; column++) {
                    Class_00732c54 &regions = DAT_0089a0a0[layer * 16 + row][column];
                    for (int i = 0; i < regions.field_8; i++)
                        regions.field_4[i].field_0->field_14 = 0;
                }
        DAT_009d08bc = 1;
    }
    from->field_12 = 0;
    from->field_14 = DAT_009d08bc;
    DAT_0078c0a0.regions[0] = from;
    int count = 1;
    do {
        Class_0073a9c8 *region = DAT_0078c0a0.regions[0];
        count--;
        WORD distance = region->field_12;
        FUN_0071eb10(&DAT_0078c0a0.regions[0], &DAT_0078c0a0.regions[1],
                count * sizeof DAT_0078c0a0.regions[0]);
        if (best < distance)
            break;
        for (int i = 0; i < region->field_28.field_8; i++) {
            short way = region->field_3c.field_4[i];
            if (way < 0)
                continue;
            WORD next = (way & LINK_LENGTH) + distance;
            Class_0073a9c8 *other = region->field_28.field_4[i].field_0;
            if (other->field_14 == DAT_009d08bc) {
                if (other->field_12 <= next)
                    continue;
                int was = place_of(other, count);
                int at = place_of(next, count);
                FUN_0071eb10(&DAT_0078c0a0.regions[at + 1], &DAT_0078c0a0.regions[at],
                        (was - at) * sizeof DAT_0078c0a0.regions[0]);
                DAT_0078c0a0.regions[at] = other;
            } else {
                int at = place_of(next, count);
                FUN_0071eb10(&DAT_0078c0a0.regions[at + 1], &DAT_0078c0a0.regions[at],
                        (count - at) * sizeof DAT_0078c0a0.regions[0]);
                count++;
                DAT_0078c0a0.regions[at] = other;
            }
            other->field_14 = DAT_009d08bc;
            other->field_12 = next;
            if (other == to)
                best = next;
        }
    } while (count > 0);
    if (best == 0xffff)
        return 0;
    return to->field_12;
}

// MFC's InsertAt
static __forceinline void insert_first(Class_00732c54 *regions, Class_0073a9c8 *region)
{
    int size = regions->field_8;
    if (size <= 0)
        array_set_size(regions, 1);
    else {
        regions->FUN_0063b4f0(size + 1, -1, 1);
        if (regions->field_4[size].field_0)
            regions->field_4[size].field_0->less();
        FUN_0071eb10(&regions->field_4[1], &regions->field_4[0], size * sizeof *regions->field_4);
        construct_elements(&regions->field_4[0], 1);
    }
    Class_0073a9c8 *old = regions->field_4[0].field_0;
    regions->field_4[0].field_0 = region;
    if (region)
        region->more();
    if (old)
        old->less();
}

// The regions of the way just found, from its last back to its first, put
// before the others; stops: a bit for each step, the first's the lowest, set
// where it's by a building's transport
extern "C" void __stdcall FUN_00564af0(Class_0073a9c8 *from, Class_0073a9c8 *to,
                                       Class_00732c54 *regions, unsigned *stops)
{
    int distance = to->field_12;
    int before = 0xffff;
    Class_0073a9c8 *other = 0;
    *stops = 0;
    regions->add(to);
    while (to != from) {
        int i;
        for (i = 0; i < to->field_28.field_8; i++) {
            other = to->field_28.field_4[i].field_0;
            if (other->field_14 == DAT_009d08bc) {
                before = other->field_12;
                if ((to->field_3c.field_4[i] & LINK_LENGTH) + before == distance)
                    break;
            }
        }
        *stops <<= 1;
        if (to->field_3c.field_4[i] & LINK_STOP)
            *stops |= 1;
        insert_first(regions, other);
        distance = before;
        to = other;
    }
}

// Of the regions seen that are in the sectors from a tile's to another's, the
// first one: the nearest to the tile in its sector
extern "C" Class_0073a9c8 *__stdcall FUN_00566150(int x, int y, int to_x, int to_y, int layer)
{
    int to_column = to_x / 16;
    int to_row = to_y / 16;
    int column = x / 16;
    int row = y / 16;
    int across = to_column - column;
    int down = to_row - row;
    if (across == 0 && down == 0)
        return FUN_00566600(to_x, to_y, &DAT_0089a0a0[layer * 16 + to_row][to_column]);
    int i;
    if (magnitude(across) <= magnitude(down)) {
        if (to_row <= row) {
            for (i = to_row; i <= row; i++) {
                Class_0073a9c8 *region = FUN_00566600(to_x, to_y,
                    &DAT_0089a0a0[0][(i - to_row) * across / down + (layer * 16 + i) * 16 + to_column]);
                if (region)
                    return region;
            }
        } else {
            for (i = to_row; i >= row; i--) {
                Class_0073a9c8 *region = FUN_00566600(to_x, to_y,
                    &DAT_0089a0a0[0][(i - to_row) * across / down + (layer * 16 + i) * 16 + to_column]);
                if (region)
                    return region;
            }
        }
    } else if (to_column <= column) {
        for (i = to_column; i <= column; i++) {
            Class_0073a9c8 *region = FUN_00566600(to_x, to_y,
                &DAT_0089a0a0[0][((i - to_column) * down / across + layer * 16 + to_row) * 16 + i]);
            if (region)
                return region;
        }
    } else {
        for (i = to_column; i >= column; i--) {
            Class_0073a9c8 *region = FUN_00566600(to_x, to_y,
                &DAT_0089a0a0[0][((i - to_column) * down / across + layer * 16 + to_row) * 16 + i]);
            if (region)
                return region;
        }
    }
    return 0;
}

// --- a route ---------------------------------------------------------------------------

// How far it is from a tile to another for a unit, by its speeds on each
// ground and what more it takes by what stands on a tile (0xffff: it can't);
// 0 if there's no way. It's left in the distances, for 0x566ff0.
extern "C" WORD __stdcall FUN_00566d40(int to_x, int to_y, int x, int y, int layer,
                                       const Type_00564e10 *speeds, const WORD *limits)
{
    first_tile(x, y);
    DAT_0078c0a0.distances[y][x] = 0;
    int count = 1;
    do {
        int at_x = DAT_007ac0a0[0].field_0;
        int at_y = DAT_007ac0a0[0].field_1;
        count--;
        int distance = DAT_0078c0a0.distances[at_y][at_x];
        take_first(count);
        for (int way = 0; way < 8; way++) {
            int next_x = DAT_0073a878[way] + at_x;
            int next_y = DAT_0073a880[way] + at_y;
            if (DAT_0078c0a0.distances[next_y][next_x] != 0xffff)
                continue;
            DWORD cell = DAT_008dc8a0[next_y][next_x];
            int stands = cell >> (layer * 3 + 12) & 7;
            if (!is_open(at_x, at_y, layer, way) && stands != 4)
                continue;
            WORD speed = (&speeds->field_0)[ground(cell, layer)];
            WORD more = limits[stands];
            if (speed == 0 || more == 0xffff) {
                DAT_0078c0a0.distances[next_y][next_x] = 0xfffe;
                continue;
            }
            int next = more + speed + distance;
            if (next >= 0xffff) {
                DAT_0078c0a0.distances[next_y][next_x] = 0xfffe;
                continue;
            }
            add_tile(count++, next_x, next_y, (WORD)next);
            DAT_0078c0a0.distances[next_y][next_x] = (WORD)next;
            if (next_x == to_x && next_y == to_y)
                return DAT_0078c0a0.distances[to_y][to_x];
        }
    } while (count > 0);
    return 0;
}

// The steps from a tile down the distances, up to 19, to the end or into the
// region with the number given: a region entered that isn't the next one is
// put in its place
extern "C" unsigned __int64 __stdcall FUN_00566ff0(int x, int y, int layer, int kind, unsigned number,
                                                   Class_00732c54 *regions)
{
    int region_kind = regions->field_4[0].field_0->field_10 >> 1 & 1;
    WORD distance = DAT_0078c0a0.distances[y][x];
    unsigned __int64 route = 0;
    int entered = 0;
    int steps = 0;
    int shift = 0;
    int next = 1;
    do {
        int best = 0;
        int next_x, next_y;
        for (int way = 0; way < 8; way++) {
            if (!is_open(x, y, layer, way))
                continue;
            WORD there = DAT_0078c0a0.distances[DAT_0073a880[way] + y][DAT_0073a878[way] + x];
            if (there < distance) {
                distance = there;
                best = way;
                next_x = DAT_0073a878[way] + x;
                next_y = DAT_0073a880[way] + y;
            }
        }
        x = next_x;
        y = next_y;
        Class_0073a9c8 *region = region_at(x, y, layer, region_kind);
        if (regions->field_4[next - 1].field_0 != region) {
            if (next >= regions->field_8 || regions->field_4[next].field_0 != region) {
                if (regions->field_8 != next)
                    remove_from(regions, next, regions->field_8 - next);
                regions->add_inline(region);
            }
            entered = 1;
            next++;
        }
        route |= (unsigned __int64)best << shift;
        if (distance == 0
            || number != 0xffffffff && DAT_0089c8a0[layer][kind][y][x] == (BYTE)number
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
static __forceinline int has_stop(const Class_0073a9c8 *region, const Class_0073a9c8 *next)
{
    int found = 0;
    for (int i = 0; i < region->field_28.field_8; i++)
        if (region->field_28.field_4[i].field_0 == next && region->field_3c.field_4[i] & LINK_STOP)
            found = 1;
    return found;
}

// Of the regions the search has seen that are at a tile or beside it, the
// nearest to where it began
static __forceinline Class_0073a9c8 *nearest_seen(int x, int y, int layer, int kind)
{
    WORD least = 0xffff;
    Class_0073a9c8 *nearest;
    for (int across = -1; across < 2; across++)
        for (int down = -1; down < 2; down++) {
            Class_0073a9c8 *region = region_at(x + across, y + down, layer, kind);
            if (region && region->field_14 == DAT_009d08bc && region->field_12 < least) {
                least = region->field_12;
                nearest = region;
            }
        }
    return least != 0xffff ? nearest : 0;
}

extern "C" unsigned __int64 __stdcall FUN_00564e10(int x, int y, int layer, int to_x, int to_y,
                                                   int to_layer, int kind,
                                                   const Type_00564e10 *speeds, const WORD *limits,
                                                   Class_00732c54 *regions)
{
    if (x == to_x && y == to_y && layer == to_layer) {
        regions->FUN_0063b4f0(0, -1, 1);
        return 0;
    }
    Class_0073a9c8 *from = region_at(x, y, layer, kind);
    if (!from)
        return 0;
    while (regions->field_8 && regions->field_4[0].field_0 != from)
        regions->remove_at(0);
    int at_x, at_y;
    int i;
    if (regions->field_8 == 0) {
        Class_0073a9c8 *to = region_at(to_x, to_y, to_layer, kind);
        unsigned stops;
        if (from == to) {
            regions->add(from);
            stops = 0;
        } else {
            if (!FUN_00564840(from, to)) {
                to = nearest_seen(to_x, to_y, to_layer, kind);
                if (!to) {
                    to = FUN_00566150(from->field_8, from->field_c, to_x, to_y, from->field_10 & 1);
                    if (!to)
                        return 0;
                }
            }
            FUN_00564af0(from, to, regions, &stops);
        }
        for (i = 0; i < 2; i++)
            if (stops & 1 << i)
                break;
        if (i < 2) {
            FUN_00565f40(&at_x, &at_y, regions->field_4[i].field_0, regions->field_4[i + 1].field_0);
            if (x == at_x && y == at_y)
                return ROUTE_ENDS;
        } else if (regions->field_8 > 2) {
            at_x = regions->field_4[2].field_0->field_8;
            at_y = regions->field_4[2].field_0->field_c;
        } else {
            Class_0073a9c8 *last = region_at(to_x, to_y, to_layer, kind);
            i = regions->field_8 - 1;
            at_x = to_x;
            at_y = to_y;
            if (last != regions->field_4[i].field_0) {
                FUN_00566690(&at_x, &at_y, regions->field_4[i].field_0);
                if (x == at_x && y == at_y) {
                    regions->FUN_0063b4f0(0, -1, 1);
                    return 0;
                }
            }
        }
    } else {
        i = regions->field_8;
        if (i > 1 && has_stop(regions->field_4[0].field_0, regions->field_4[1].field_0))
            i = 0;
        if (i > 2 && has_stop(regions->field_4[1].field_0, regions->field_4[2].field_0))
            i = 1;
        if (i < 2 && i < regions->field_8) {
            FUN_00565f40(&at_x, &at_y, regions->field_4[i].field_0, regions->field_4[i + 1].field_0);
            if (x == at_x && y == at_y)
                return ROUTE_ENDS;
        } else if (regions->field_8 > 2) {
            i = 2;
            at_x = regions->field_4[2].field_0->field_8;
            at_y = regions->field_4[2].field_0->field_c;
        } else {
            i = regions->field_8 - 1;
            Class_0073a9c8 *last = region_at(to_x, to_y, to_layer, kind);
            at_x = to_x;
            at_y = to_y;
            if (last != regions->field_4[i].field_0) {
                FUN_00566690(&at_x, &at_y, regions->field_4[i].field_0);
                if (x == at_x && y == at_y) {
                    regions->FUN_0063b4f0(0, -1, 1);
                    return 0;
                }
            }
        }
    }
    unsigned number = FUN_005667b0(regions->field_4[0].field_0,
                                   i < 1 ? 0 : regions->field_4[1].field_0,
                                   i < 2 ? 0 : regions->field_4[2].field_0);
    if (!FUN_00566d40(x, y, at_x, at_y, layer, speeds, limits))
        return 0;
    return FUN_00566ff0(x, y, layer, kind, number, regions);
}

// How far it is from a tile to another by the regions, or -1. What's asked
// for by the high bits of kind: 0x80, only right to it; 0x40, only whether,
// 0. Else the nearest the search can reach is put into the tile.
extern "C" int __stdcall FUN_00565a50(int x, int y, int layer, int *to_x, int *to_y, int *to_layer,
                                      unsigned kind)
{
    Class_00732c54 regions;
    regions.start();
    if (x == *to_x && y == *to_y && layer == *to_layer)
        return 0;
    Class_0073a9c8 *from = region_at(x, y, layer, kind);
    if (!from) {
        end_regions(regions);
        return -1;
    }
    Class_0073a9c8 *to = region_at(*to_x, *to_y, *to_layer, kind);
    if (!to && kind & 0x80) {
        end_regions(regions);
        return -1;
    }
    if (from == to)
        regions.add(from);
    else {
        if (!FUN_00564840(from, to)) {
            if (kind & 0x80) {
                end_regions(regions);
                return -1;
            }
            to = nearest_seen(*to_x, *to_y, *to_layer, kind);
            if (!to) {
                to = FUN_00566150(from->field_8, from->field_c, *to_x, *to_y, from->field_10 & 1);
                if (!to) {
                    end_regions(regions);
                    return -1;
                }
            }
            *to_x = to->field_8;
            *to_y = to->field_c;
            *to_layer = to->field_10 & 1;
        }
        unsigned stops;
        FUN_00564af0(from, to, &regions, &stops);
    }
    if (kind & 0x40) {
        end_regions(regions);
        return 0;
    }
    int length = 0;
    for (int i = 0; i < regions.field_8 - 1; i++) {
        Class_0073a9c8 *region = regions.field_4[i].field_0;
        int j;
        for (j = 0; j < region->field_28.field_8; j++)
            if (region->field_28.field_4[j].field_0 == regions.field_4[i + 1].field_0)
                break;
        length += region->field_3c.field_4[j] & LINK_LENGTH;
    }
    end_regions(regions);
    return length;
}

// --- in the air -------------------------------------------------------------------------

// The steps in a line from a tile to another, up to 19; it ends before one
// that can't be flown over
extern "C" unsigned __int64 __stdcall FUN_005655c0(int x, int y, int to_x, int to_y,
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
                if ((DAT_007c00a0[row][i] & 0xf000) == 0xf000)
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
                if ((DAT_007c00a0[row][i] & 0xf000) == 0xf000)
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
                if ((DAT_007c00a0[i][column] & 0xf000) == 0xf000)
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
                if ((DAT_007c00a0[i][column] & 0xf000) == 0xf000)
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
extern "C" unsigned __int64 __stdcall FUN_00565950(unsigned __int64 first, unsigned __int64 second)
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
