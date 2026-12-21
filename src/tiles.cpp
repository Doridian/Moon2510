// The terrain's tiles by the kinds of their corners, what a unit sees of
// the grid, and the regions its way is found through.
#include <windows.h>
#include "player.h"
#include "vehicle.h"
#include "resize.h"
#include "index.h"

extern "C" Class_0073a910 DAT_0078a070;     // the terrain's tiles
extern "C" GUID DAT_0091c8a8;               // the id of the file they're from
extern "C" const Vftable DAT_0072bce4;      // held objects' arrays'
extern "C" Class_0072bcd4 DAT_00789db8;     // the vehicles 0x566150 looks through

// By tile, the region it's in: on the ground for each of two kinds of
// movement, then in the tunnels
extern "C" BYTE DAT_0089c8a0[4][256][256];

extern "C" short DAT_009d08bc;              // the regions seen by the present search have this
extern "C" WORD DAT_009d08be;               // and the vehicles in 0x5671d0's, plus 0 or 1

// A region tiles are in, as a way is found from one to the next
struct Type_00566600 {
    BYTE unknown_0[8];
    int field_8;                        // a tile of it: x,
    int field_c;                        // and y
    BYTE field_10;                      // bit 0: in the tunnels; bit 1: the second kind
                                        // of movement
    BYTE unknown_11[3];
    WORD field_14;                      // the search that saw it last
    RECT field_18;                      // its edges
};

// Some of them, an array
struct Type_00566600_list {
    BYTE unknown_0[4];
    Type_00566600 **field_4;
    int field_8;
};

extern "C" void FUN_005625f0()
{
    DAT_0091c8a8 = DAT_0073ded8;
}

// The kinds of a tile's four corners (3 bits each, below bit 12) turned and
// mirrored to the lowest number they make: how many times it was turned,
// and bit 2 if it was mirrored
extern "C" int __stdcall FUN_00562790(WORD *corners)
{
    int lowest = 0xffff;
    WORD all = *corners;
    int found = -1;
    int kinds = all & 0xfff;
    kinds |= kinds << 12;
    for (int i = 0; i < 4; i++) {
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
extern "C" int __stdcall FUN_00562620(const int *corners, int second, WORD *tiles, int direction)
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
    int turned = FUN_00562790(&key);
    int mirrored = turned & 4;
    turned &= 3;
    Class_0073a9b8 *found;
    if (!DAT_0078a070.lookup(key, found))
        return 0;
    for (int i = 0; i < found->field_8; i++) {
        WORD tile = found->field_4[i];
        int mirror = tile >> 9 & 4;
        int turn = ((tile >> 9 & 3) - turned + 4) % 4;
        if (mirror)
            turn = (4 - turn) % 4;
        if (mirrored)
            mirror = !mirror;
        tiles[i] = (mirror ? 0x800 : 0) | tile & 0x1ff | turn << 9;
    }
    if (alike)
        for (i = 0; i < found->field_8; i++)
            tiles[i] = tiles[i] & 0x1ff | direction << 9;
    return found->field_8;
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
extern "C" Type_00566600 *__stdcall FUN_00566600(int x, int y, const Type_00566600_list *regions)
{
    Type_00566600 *nearest = 0;
    int least = 0x7fffffff;
    for (int i = 0; i < regions->field_8; i++) {
        Type_00566600 *region = regions->field_4[i];
        if (region->field_14 == (WORD)DAT_009d08bc) {
            int away = distance(x, y, region->field_8, region->field_c);
            if (away < least) {
                nearest = region;
                least = away;
            }
        }
    }
    return nearest;
}

// A tile moved to the nearest one in a region
extern "C" void __stdcall FUN_00566690(int *x, int *y, const Type_00566600 *region)
{
    int nearest_x, nearest_y;
    int least = 0x7fffffff;
    RECT edges = region->field_18;
    int kind = (region->field_10 >> 1 & 1) + (region->field_10 & 1) * 2;
    int number = DAT_0089c8a0[kind][region->field_c][region->field_8];
    for (int column = edges.left; column < edges.right; column++)
        for (int row = edges.top; row < edges.bottom; row++)
            if (DAT_0089c8a0[kind][row][column] == number) {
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

extern "C" void FUN_005677a0()
{
    set_vftable(&DAT_00789db8, &DAT_0072bce4);
    if (DAT_00789db8.field_4) {
        Class_0073d150 **object = (Class_0073d150 **)DAT_00789db8.field_4;
        int count = DAT_00789db8.field_8;
        for (int i = 0; i != count; i++, object++)
            if (*object)
                (*object)->give_up();
        FUN_0071e2bc(DAT_00789db8.field_4);
        DAT_00789db8.field_4 = 0;
    }
    set_vftable(&DAT_00789db8, &Class_0072b394::vftable);
}

// The next search among the vehicles: its number, each vehicle's cleared
// before they're all used
extern "C" void FUN_00567820()
{
    WORD number = DAT_009d08be;
    if (number < 0xfffe) {
        DAT_009d08be = number + 2;
        return;
    }
    for (int row = 0; row < GRID_WIDTH; row++)
        for (int column = 0; column < GRID_WIDTH; column++) {
            int index = -1;
            while (List<Inline>::next_live(DAT_009cc8b8[row * GRID_WIDTH + column], index)) {
                Class_00730aec *unit =
                    (Class_00730aec *)DAT_009cc8b8[row * GRID_WIDTH + column]->field_4[index];
                if (!unit->field_38 && (unit->FUN_00404110() & 0xc00101) == 0xc00101)
                    ((Class_00732688 *)unit)->field_156 = 0;
            }
        }
    number = 1;
    DAT_009d08be = number;
}
