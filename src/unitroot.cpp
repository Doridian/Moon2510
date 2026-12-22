// The base of what stands on the map (Class_007372b8, src/unit.h): the
// units' base (src/unitbase.cpp), the artefacts and others derive from it.
#include <windows.h>
#include "unitbase.h"
#include "player.h"
#include "mesh.h"

// The two counters 0x546be0 compares with, by its argument (0x546500 sets
// which they are)
extern "C" int *DAT_00789cc4[2];
extern "C" int DAT_009dd0c8;
extern "C" int DAT_00a3e154;

// Shows something at a tile (0x547ad0's), for a player: its bits and a byte
// of its own
extern "C" int __stdcall FUN_0056a4b0(BYTE a, WORD player, BYTE b, int x, int y, int layer, int c);

extern "C" int FUN_00546500()
{
    DAT_00789cc4[0] = &DAT_009dd0c8;
    DAT_00789cc4[1] = &DAT_00a3e154;
    return 1;
}

int Class_007372b8::FUN_00546620(unsigned a)
{
    if (!Class_00730aec::FUN_004768f0(a))
        return 0;
    for (int i = 0; i < 3; i++)
        clear(field_48[i], DAT_007372a4);
    field_5c = 1;
    field_44 = field_46 = (WORD)field_10[0x38 / 4];
    field_64 = 0;
    field_60 = 0xffff;
    return 1;
}

int Class_007372b8::FUN_005466c0(WORD x, WORD y, WORD z, BYTE facing, int a)
{
    BYTE turned[3];
    turned[2] = turned[1] = 0;
    Type_004127b0 position((WORD)((x << 8) + 0x80), (WORD)((y << 8) + 0x80), (WORD)(z << 13));
    turned[0] = facing;
    int result = FUN_00477700(&position, turned, a);
    FUN_0054c020();
    return result;
}

// As it's destroyed: its parts taken off the map and let go of
void Class_007372b8::FUN_00546730()
{
    for (int i = 0; i < 3; i++)
        if (field_48[i]) {
            field_48[i]->field_38 = 0;
            field_48[i]->FUN_0055afe0();
            clear(field_48[i], DAT_007372a4);
        }
    FUN_004769e0();
}

Class_007372b8 *Class_007372b8::FUN_00546bd0()
{
    return field_4 & 1 ? this : 0;
}

Class_007372b8 *Class_007372b8::FUN_00546be0(int which)
{
    if (!(field_4 & 1))
        return 0;
    if (field_54[which] == *DAT_00789cc4[which])
        return 0;
    field_54[which] = *DAT_00789cc4[which];
    return this;
}

int Class_007372b8::FUN_00546c20(int facing)
{
    return field_14->field_1ac[facing >> 6];
}

void Class_007372b8::FUN_00547360(int a, int b, int c)
{
    Class_00730aec::FUN_00477740(a, b, c);
}

// Counted in its cell, for its player; an object of none, in the last
// player's place, only with slot 316
void Class_007372b8::FUN_005474c0()
{
    if (FUN_00477690())
        count_in(field_28.field_0 >> 10, field_28.field_2 >> 10, FUN_00477690()->field_1c);
    else if (FUN_0049bd90_s316())
        count_in(field_28.field_0 >> 10, field_28.field_2 >> 10, 15);
}

void Class_007372b8::FUN_00547a70()
{
    if (field_10[0x50 / 4] & 3) {
        if ((FUN_00404110() & 0xc00101) == 0xc00101) {
            int kind = field_10[0x98 / 4] & 0x38;
            if (kind == 0x18 || kind == 0x20 || kind == 0x28)
                return;
        }
        FUN_00547e30(&field_28, &field_2e, 1, 0);
    }
}

// Shown at a tile, if the player whose view it is sees it and the tile's in
// the level shown
void Class_007372b8::FUN_00547ad0(BYTE a, int x, int y, int layer, int b)
{
    WORD bits;
    BYTE held;
    Class_00733b90 *part = FUN_00477690();
    if (part) {
        bits = part->field_8->field_30;
        held = (BYTE)FUN_0049bd90_s81();
    } else {
        bits = 0;
        held = 0x10;
    }
    if (FUN_0054b6c0(DAT_0078b094)
        && !(DAT_00767f70[layer][y >> 2][x >> 2] & DAT_009d08c8->field_30)
        && ((DAT_0078b096 & bits) || !bits)) {
        POINT point;
        point.x = x;
        point.y = y;
        const RECT *edges = &DAT_009d08c4->field_8;
        if (PtInRect(edges, point))
            FUN_0056a4b0(a, bits, held, x, y, layer, b);
    }
}

int Class_007372b8::FUN_00548560(Class_00739ec0 *part, int index)
{
    // The index found is dropped, as in 0x40d180
    int i;
    if (index == -1)
        for (i = 0; i < 3 && field_48[i] != part; i++)
            ;
    if (index < 3 && field_48[index] == part) {
        field_48[index]->field_38 = 0;
        field_48[index]->FUN_0055afe0();
        clear(field_48[index], DAT_007372a4);
    }
    return 1;
}

int Class_007372b8::FUN_005485f0(int index)
{
    if (index != -1) {
        field_48[index]->field_38 = 0;
        field_48[index]->FUN_0055afe0();
        clear(field_48[index], DAT_007372a4);
        return 1;
    }
    for (int i = 0; i < 3; i++)
        if (field_48[i]) {
            field_48[i]->field_38 = 0;
            field_48[i]->FUN_0055afe0();
            clear(field_48[i], DAT_007372a4);
        }
    return 1;
}

// The bits of a footprint (0x607220's): its sixteen cells, four a row, from
// bit 15; the tile it stands on, in it: the row at bits 28 and 29, the
// column at bits 30 and 31
int Class_007372b8::FUN_005487b0(int x, int y, unsigned layer)
{
    if ((unsigned)(field_28.field_4 >> 13) != layer)
        return 0;
    DWORD footprint = field_14->field_1ac[field_2e >> 6];
    int column = (footprint >> 30) - (field_28.field_0 >> 8) + x;
    int row = ((footprint >> 28) & 3) - (field_28.field_2 >> 8) + y;
    if ((column & ~3) || (row & ~3))
        return 0;
    return (footprint & (1 << (15 - row * 4 - column)) & 0xffff) != 0;
}

int Class_007372b8::FUN_00548850(int x, int y)
{
    DWORD footprint = field_14->field_1ac[field_2e >> 6];
    int column = (footprint >> 30) + x;
    int row = ((footprint >> 28) & 3) + y;
    if ((column & ~3) || (row & ~3))
        return 0;
    return (footprint & (1 << (15 - row * 4 - column)) & 0xffff) != 0;
}

// Hit: the damage less its armour (its values' +0x40, in hundredths),
// unless the kinds have bit 0. It calls slot 299 at most once in 100 ticks,
// once below half its hit points
int Class_007372b8::FUN_0054a1c0(const Type_004127b0 *position, int b, int amount, int kinds)
{
    int damage;
    if (!(kinds & 1))
        damage = (int)(100 - field_10[0x40 / 4]) * amount / 100;
    else
        damage = amount;
    field_44 -= damage;
    if ((short)field_44 <= 0) {
        field_44 = 0;
        FUN_004778d0(0, kinds);
        return 1;
    }
    if (field_44 < field_46 / 2 && field_10[0x24 / 4] != -1
        && DAT_00767a50 > (unsigned)(field_64 + 100)) {
        field_64 = DAT_00767a50;
        FUN_0054a070(position, b);
    }
    return 0;
}

WORD Class_007372b8::FUN_0054b6a0()
{
    return field_46;
}

int Class_007372b8::FUN_0054b6c0(WORD bits)
{
    return field_60 & bits;
}

// Its height on top: its mesh's first cell's above it
int Class_007372b8::FUN_0054b700()
{
    return (WORD)field_14->field_17c[0] * 2 + field_28.field_4;
}

int Class_007372b8::FUN_0054bcc0(int a, int b, int c, int d)
{
    FUN_0049bd80(a, b, c, d, 3);
    return 1;
}

// The ground's height at a point, and the water's; how deep a vehicle may
// go in it. 0x548450 the higher of the two, given to the point
extern "C" int __stdcall FUN_00561e90(Type_004127b0 *position);
extern "C" int __stdcall FUN_00561f70(Type_004127b0 *position);
extern "C" int DAT_00748ed0;

extern "C" int __stdcall FUN_00548450(Type_004127b0 *position)
{
    int ground = FUN_00561e90(position);
    int water = FUN_00561f70(position);
    if (water - DAT_00748ed0 < ground)
        position->field_4 = (position->field_4 & 0xe000) | ground;
    else
        position->field_4 = (position->field_4 & 0xe000) | (water - DAT_00748ed0);
    return position->field_4;
}

void Class_007372b8::FUN_00547380(int what, int x, int y, int layer, int facing)
{
    if (layer == -1 || y == -1 || x == -1) {
        x = field_28.field_0 >> 8;
        y = field_28.field_2 >> 8;
        layer = field_28.field_4 >> 13;
    }
    if (field_5c) {
        DAT_008dc8a0[y][x] = DAT_008dc8a0[y][x] & ~(7 << (layer * 3 + 12))
            | what << (layer * 3 + 12);
        return;
    }
    if (facing == -1)
        facing = field_2e;
    int bit = 0x8000;
    DWORD footprint = field_14->field_1ac[facing >> 6];
    int row_at = (footprint >> 28) & 3;
    int column_at = footprint >> 30;
    footprint &= 0xffff;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++) {
            if (bit & footprint) {
                DWORD *tile = &DAT_008dc8a0[row - row_at + y][column - column_at + x];
                *tile = *tile & ~(7 << (layer * 3 + 12)) | what << (layer * 3 + 12);
            }
            bit >>= 1;
        }
}

// By the kind of ground (its bits 0 to 3): vehicles by what they drive on,
// others by the bit 0x800
Type_00547ba0 Class_007372b8::FUN_00547ba0(int kind)
{
    Type_00547ba0 height = FUN_00561e90;
    if ((FUN_00404110() & 0xc00101) == 0xc00101) {
        if ((kind == 8 && field_10[0x8c / 4])
            || ((kind == 9 || kind == 10) && field_10[0x90 / 4]))
            height = FUN_00561f70;
        if (kind == 6 && field_10[0x8c / 4])
            return FUN_00548450;
    } else if ((FUN_00404110() & 0x801) == 0x801 && (kind == 8 || kind == 9 || kind == 10))
        return FUN_00561f70;
    return height;
}

int Class_007372b8::FUN_005484b0(int a, int b, int c)
{
    for (int i = 0; i < 3; i++)
        if (!field_48[i]) {
            Class_00739ec0 *part = (Class_00739ec0 *)FUN_006f32e0(sizeof(Class_00739ec0));
            if (part)
                part = part->FUN_0055ae50();
            if (!part)
                return 0;
            if (field_48[i])
                field_48[i]->give_up();
            field_48[i] = part;
            if (!field_48[i]->FUN_0055aea0(this))
                return 0;
            field_48[i]->FUN_0049bd80(a, b, c, 0, 1);
            return 1;
        }
    return 0;
}

BYTE __stdcall Class_007372b8::FUN_005486d0(DWORD footprint, int x, int y)
{
    x = (x & 3) - (footprint >> 30);
    y = (y & 3) - ((footprint >> 28) & 3);
    footprint &= 0xffff;
    int bit = 0x8000;
    BYTE sides = 0;
    for (int row = 0; row < 4; row++, y++) {
        int column = x;
        for (int i = 0; i < 4; i++, column++) {
            if ((footprint & bit) && ((column & ~3) || (y & ~3))) {
                BYTE side;
                if (column < 0)
                    side = y < 0 ? 0x80 : y > 3 ? 4 : 0x10;
                else if (column > 3)
                    side = y < 0 ? 0x20 : y > 3 ? 1 : 8;
                else
                    side = y < 0 ? 0x40 : y > 3 ? 2 : 0x80;
                sides |= side;
            }
            bit >>= 1;
        }
    }
    return sides;
}

int Class_007372b8::FUN_0054a000(int a, Type_004127b0 *position)
{
    Type_004127b0 slot(0, 0, 0);
    field_14->FUN_005f0030(28, field_2e, &slot);
    position->copy(field_28);
    position->field_0 += slot.field_0;
    position->field_2 += slot.field_2;
    position->field_4 += slot.field_4;
    return 0;
}

int Class_007372b8::FUN_0054a260(int amount)
{
    return Class_007372b8::FUN_0054a1c0(&field_28, 0, amount, 4);
}

// A mask's bits' values in the table (0x748ee0) joined, from bit 15 down
extern "C" unsigned __int64 DAT_00748ee0[16];
extern "C" void __stdcall FUN_0054a280(unsigned bits, unsigned __int64 *joined)
{
    unsigned bit = 0x8000;
    *joined = 0;
    for (int i = 0; i < 16; i++, bit >>= 1)
        if (bits & bit)
            *joined |= DAT_00748ee0[i];
}

// Four rows of four bits put at the middle of eight of eight
extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *spread)
{
    *spread = 0;
    for (int at = 9; at < 41; at += 8) {
        *spread |= (unsigned __int64)(bits & 0xf) << at;
        bits >>= 4;
    }
}

int Class_007372b8::FUN_0054a3e0(int a, int b, int c)
{
    return FUN_0054a420(field_28.field_0 >> 8, field_28.field_2 >> 8, field_28.field_4 >> 13,
                        field_2e, a, b, c);
}

int Class_007372b8::FUN_0054a5c0(const Type_004127b0 *from, int kind, Type_004127b0 *found)
{
    return FUN_0054a660(field_28.field_0 >> 8, field_28.field_2 >> 8, field_28.field_4 >> 13,
                        field_2e, from, kind, -1, -1, -1, -1, found);
}

int Class_007372b8::FUN_0054a610(const Type_004127b0 *from, int kind, int c, int d, int e, int f,
                                 Type_004127b0 *found)
{
    return FUN_0054a660(field_28.field_0 >> 8, field_28.field_2 >> 8, field_28.field_4 >> 13,
                        field_2e, from, kind, c, d, e, f, found);
}

int Class_007372b8::FUN_0054b2a0(int a, int b, int c)
{
    return FUN_0054b2e0(field_28.field_0 >> 8, field_28.field_2 >> 8, field_28.field_4 >> 13,
                        field_2e, a, b, c);
}

void Class_007372b8::FUN_0054b6b0(WORD hp)
{
    field_44 = hp;
}

void Class_007372b8::FUN_0054b6f0(WORD bits)
{
    field_60 = bits;
}

// Two tiles a byte, the even one in the high four bits: 0, or how many 64s
// a value is over 0x180, rounded up
extern "C" BYTE DAT_007e00a0[256][128];
static __forceinline void set_half(int x, int y, BYTE value)
{
    BYTE *half = &DAT_007e00a0[y][x / 2];
    *half = (*half & (0xf << (x % 2 ? 4 : 0))) | (value << (x % 2 ? 0 : 4));
}

extern "C" void __stdcall FUN_0054be60(int on, int x, int y, int value)
{
    if (on) {
        if (value > 0x180) {
            int over = value - 0x180;
            int level = over / 64;
            if (level * 64 < over)
                level++;
            set_half(x, y, (BYTE)level);
        }
    } else
        set_half(x, y, 0);
}

// The number the next object without one gets (its +0x6c, 0x54c020)
extern "C" int DAT_00748ed8;
extern "C" void FUN_0054bf40()
{
    DAT_00748ed8 = 1;
}
