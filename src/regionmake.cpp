// A level's regions (src/region.h) made, a sector of 16 by 16 tiles at a
// time, as its ground changes; which are beside each other is regionways.cpp's.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "vehicle.h"
#include "region.h"

extern "C" const signed char DAT_0073a878[8];   // the ways' steps in x,
extern "C" const signed char DAT_0073a880[8];   // and in y

extern "C" const Vftable DAT_0072b394;          // CObject's: a destructor's last

// The grounds of each kind of region, a bit for each: words one after the
// other in the original. The third are more of the first kind's.
enum { GROUNDS = 3 };
static __forceinline WORD grounds_of(int i)
{
    return i == 0 ? (WORD)DAT_0073a890 : i == 1 ? (WORD)(DAT_0073a890 >> 16) : (WORD)DAT_0073a894;
}

extern "C" void __stdcall FUN_005636f0(int column, int row, int other_column, int other_row, int layer);
extern "C" void __stdcall FUN_00563a60(int column, int row, int layer);

Class_0073a9c8 *Class_0073a9c8::FUN_00562b30(unsigned flags)
{
    set_vftable(this, &vftable);
    for (int i = field_28.field_8 - 1; i >= 0; i--) {
        Class_0073a9c8 *other = field_28.field_4[i].field_0;
        int at = other->find(this);
        if (at >= 0)
            other->unlink(at);
        unlink(i);
    }
    set_vftable(&field_3c, &Class_00733d80::vftable);
    if (field_3c.field_4) {
        FUN_0071e2bc(field_3c.field_4);
        field_3c.field_4 = 0;
    }
    set_vftable(&field_3c, &DAT_0072b394);
    set_vftable(&field_28, &Class_00732c54::vftable);
    if (field_28.field_4) {
        Type_0063b4f0 *element = field_28.field_4;
        for (int count = field_28.field_8; count; count--, element++)
            if (element->field_0)
                element->field_0->less();
        FUN_0071e2bc(field_28.field_4);
        field_28.field_4 = 0;
    }
    set_vftable(&field_28, &DAT_0072b394);
    FUN_006ffcd0();
    if (flags & 1)
        FUN_00461aa0(this);
    return this;
}

short *Class_0073a9c8::FUN_00562d50(int index, int closed)
{
    if (index < field_3c.field_8) {
        if (closed) {
            field_3c.field_4[index] |= LINK_CLOSED;
            return &field_3c.field_4[index];
        }
        field_3c.field_4[index] &= ~LINK_CLOSED;
        return &field_3c.field_4[index];
    }
    return 0;                           // no caller asks for one that isn't there
}

int Class_0073a9c8::FUN_00562d90(const Class_0073a9c8 *region)
{
    for (int i = field_28.field_8 - 1; i >= 0; i--)
        if (field_28.field_4[i].field_0 == region)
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
extern "C" void __stdcall FUN_005634d0(unsigned x, unsigned y, int layer, int kind, WORD grounds,
                                       BYTE number, int *middle_x, int *middle_y, RECT *edges)
{
    for (int way = 0; way < 8; way++) {
        unsigned next_x = DAT_0073a878[way] + x;
        unsigned next_y = DAT_0073a880[way] + y;
        if (next_x >> 4 != x >> 4 || (next_y ^ y) & ~15)
            continue;
        BYTE &there = DAT_0089c8a0[layer][kind][next_y][next_x];
        if (there)
            continue;
        if (!(1 << ground(DAT_008dc8a0[next_y][next_x], layer) & grounds))
            continue;
        if (!is_open(x, y, layer, way))
            continue;
        if (off_middle(next_x, next_y) < off_middle(*middle_x, *middle_y)) {
            *middle_x = next_x;
            *middle_y = next_y;
        }
        there = number;
        FUN_005634d0(next_x, next_y, layer, kind, grounds, number, middle_x, middle_y, edges);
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
extern "C" int __stdcall FUN_00562fb0(int column, int row, int layer)
{
    int number = 0;
    RECT edges = {0, 0, 0, 0};
    Class_00732c54 *regions = &DAT_0089a0a0[layer * 16 + row][column];
    int i;
    for (i = regions->field_8 - 1; i >= 0; i--) {
        regions->field_4[i].field_0->field_10 &= 0x7f;
        Class_0073a9c8 *region = regions->field_4[i].field_0;
        for (int j = region->field_28.field_8 - 1; j >= 0; j--) {
            Class_0073a9c8 *other = region->field_28.field_4[j].field_0;
            int at = other->find(region);
            if (at >= 0)
                other->unlink(at);
            region->unlink(j);
        }
    }
    regions->FUN_0063b4f0(0, -1, 1);
    int y;
    for (int kind = 0; kind < 2; kind++)
        for (y = row * 16; y < (row + 1) * 16; y++)
            memset(&DAT_0089c8a0[layer][kind][y][column * 16], 0, 16);
    for (i = 0; i < GROUNDS; i++) {
        WORD grounds = grounds_of(i);
        if (!grounds)
            continue;
        int kind = i & 1;
        for (y = row * 16; y < (row + 1) * 16; y++)
            for (int x = column * 16; x < (column + 1) * 16; x++) {
                if (DAT_0089c8a0[layer][kind][y][x])
                    continue;
                DWORD cell = DAT_008dc8a0[y][x];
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
                DAT_0089c8a0[layer][kind][y][x] = (BYTE)++number;
                int middle_x = x;
                int middle_y = y;
                edges.left = x;
                edges.top = y;
                edges.right = x + 1;
                edges.bottom = y + 1;
                FUN_005634d0(x, y, layer, kind, grounds, (BYTE)number, &middle_x, &middle_y, &edges);
                Class_0073a9c8 *region = new Class_0073a9c8(middle_x, middle_y,
                    (BYTE)((i & 3 | 0xc0) << 1 | layer & 1), edges);
                int size = regions->field_8;
                regions->FUN_0063b4f0(size + 1, -1, 1);
                regions->field_4[size].set(region);
                region->less();
            }
    }
    return 1;
}

int Class_0073a940::FUN_00562dc0(const RECT *tiles, int layer)
{
    int column, row;
    for (column = tiles->left / 16; column <= (tiles->right - 1) / 16; column++)
        for (row = tiles->top / 16; row <= (tiles->bottom - 1) / 16; row++)
            if (!FUN_00562fb0(column, row, layer))
                return 0;
    // Beside those before them too
    for (row = tiles->top / 16 - ((tiles->top & ~15) > field_8.top);
         row <= (tiles->bottom - 1) / 16; row++)
        for (column = tiles->left / 16 - ((tiles->left & ~15) > field_8.left);
             column <= (tiles->right - 1) / 16; column++) {
            if (column + 1 <= (field_8.right - 1) / 16)
                FUN_005636f0(column, row, column + 1, row, layer);
            if (row + 1 <= (field_8.bottom - 1) / 16) {
                if (column - 1 >= field_8.left / 16)
                    FUN_005636f0(column, row, column - 1, row + 1, layer);
                FUN_005636f0(column, row, column, row + 1, layer);
            }
            if (row + 1 <= (field_8.bottom - 1) / 16 && column + 1 <= (field_8.right - 1) / 16)
                FUN_005636f0(column, row, column + 1, row + 1, layer);
            FUN_00563a60(column, row, layer);
        }
    return 1;
}
