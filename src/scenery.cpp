// What stands on the map without being a unit (Class_00733060, kind 0x201,
// src/effects.h): walls, bridges and the rest, told apart by the bits of
// their entry's value 0x54; the artefacts and the mines derive from it.
// How it's put on its tiles and taken off them, and how walls join.
#include <windows.h>
#include "effects.h"
#include "vehicle.h"
#include "building.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "serial.h"

// Of the entry's value 0x54; the rest of it says what it's shown as
enum {
    WALL = 2,                           // joins those beside it
    LEAVES_PUFFS = 0x80,
    BRIDGE = 0x100,
    BROKEN_BRIDGE = 0x200,
    NOT_THERE = 0x8000                  // its tiles stay free
};

extern "C" Class_0073a940 *DAT_00767abc;        // the current level
extern "C" DWORD DAT_008dc8a0[256][256];        // by tile, y first: what's there
extern "C" WORD DAT_0099c8b8[256][256];         // the ground's height,
extern "C" WORD DAT_0095c8b8[2][256][256];      // by layer that of what's on it,
extern "C" WORD DAT_008180a0[256][256];         // and the water's in the low 13 bits
extern "C" BYTE DAT_00a672fc[256];              // random numbers
extern "C" WORD DAT_0073a894;                   // the kinds of ground with water, by bit

extern "C" int __stdcall FUN_0056a730(unsigned a, unsigned x, unsigned y, unsigned layer);
extern "C" int __stdcall FUN_00561e90(Type_004127b0 *position);
extern "C" void __stdcall FUN_005499b0(int x, int y, int layer, Class_0073d150 **out);
extern "C" void *__stdcall FUN_00460670(unsigned size);

// The cells of a footprint, turned, and the rectangle around them, of a
// place (src/unitroot.cpp)
extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall FUN_0054a320(unsigned __int64 bits, int x, int y, RECT *edges);

// --- made, saved ------------------------------------------------------------

Class_00733060 *Class_00733060::FUN_004bdae0()
{
    FUN_00546520();
    set_vftable(this, &vftable);
    field_70 = 0xff;
    return this;
}

Class_00733060 *Class_00733060::FUN_004bdb00(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_005465c0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_00733060::FUN_004bdb30()
{
    set_vftable(this, &vftable);
    FUN_005465c0();
}

int Class_00733060::FUN_004bdb40(Class_0073d078 *stream)
{
    if (!FUN_005469b0(stream))
        return 0;
    read_value(stream, field_70);
    return 1;
}

int Class_00733060::FUN_004bdb80(Class_0073d078 *stream)
{
    if (!FUN_00546ac0(stream))
        return 0;
    write_value(stream, field_70);
    return 1;
}

void Class_00733060::FUN_004bdbc0()
{
    Class_007372b8::FUN_00546bc0();
    if (field_4 & 4) {
        FUN_00547380(4, -1, -1, -1, -1);
        FUN_005474c0();
    }
}

// Whether its footprint is one tile, by the bit it is; and who sees it: no
// one yet of some kinds
int Class_00733060::FUN_004bdbf0(unsigned entry)
{
    if (!Class_007372b8::FUN_00546620(entry))
        return 0;
    int one;
    switch (field_14->field_1ac[0] & 0xffff) {
    case 1:
    case 2:
    case 4:
    case 8:
    case 0x10:
    case 0x20:
    case 0x40:
    case 0x80:
    case 0x100:
    case 0x200:
    case 0x400:
    case 0x800:
    case 0x1000:
    case 0x2000:
    case 0x4000:
    case 0x8000:
        one = 1;
        break;
    default:
        one = 0;
        break;
    }
    field_5c = one;
    switch (field_10[0x54 / 4] & ~NOT_THERE) {
    case 2:
    case 4:
    case 0x20:
    case 0x80:
    case 0x800:
        field_60 = 0;
        break;
    case 1:
    case 8:
    case 0x10:
    case 0x40:
    case 0x100:
    case 0x200:
    case 0x400:
    case 0x402:
        field_60 = 0xffff;
        break;
    default:
        field_60 = 0xffff;
        break;
    }
    return 1;
}

void Class_00733060::FUN_004bdd90()
{
    Class_007372b8::FUN_00546730();
}

// --- small ones -------------------------------------------------------------

int Class_00733060::FUN_004be020()
{
    return !(field_10[0x54 / 4] & NOT_THERE);
}

static __forceinline int shown_as(const DWORD *values)
{
    switch (values[0x54 / 4] & ~NOT_THERE) {
    case 2:
    case 4:
    case 0x402:
        return 0x80;
    case 8:
        return 0x70;
    case 0x10:
        return 0x60;
    case 1:
    case 0x20:
    case 0x80:
    case 0x100:
    case 0x200:
    case 0x400:
    case 0x800:
        return 0x50;
    default:
        return 0x50;
    }
}

int Class_00733060::FUN_004be030()
{
    return shown_as(field_10);
}

int Class_007372b8::FUN_004be0c0(int a)
{
    return 1;
}

int Class_00733060::FUN_004be4b0(int x, int y, int layer, int facing)
{
    FUN_00547380(0, -1, -1, -1, -1);
    FUN_0049bd80(x, y, layer, facing, 3);
    return 1;
}

void Class_00733060::FUN_004be4f0()
{
    if (!(field_10[0x54 / 4] & BRIDGE)) {
        if (!(field_10[0x54 / 4] & NOT_THERE))
            Class_007372b8::FUN_00547570();
    } else
        FUN_004c0710();
}

// A bridge's part put at a tile, so high
int Class_00733060::FUN_004be510(int x, int y, int facing, WORD height, BYTE kind)
{
    field_70 = kind;
    FUN_005466c0(x, y, 0, facing, 1);
    field_28.field_4 = height;
    FUN_004be560(4, x, y, facing);
    FUN_004c0400();
    return 1;
}

// --- put on the map and taken off -------------------------------------------

// A number from the table for a pair, and for a third
static __forceinline BYTE RANDOM(int a, int b) { return DAT_00a672fc[(a * b + a + b) % 256]; }
static __forceinline BYTE RANDOM_3(int a, int b, int c)
{
    return DAT_00a672fc[(a * b * c + a * b + a * c + b * c + a + b + c) % 255];
}

// At a tile. What differs from one to the next is chosen by the tile, the
// same each time, as its entry's value 0x50 says: 1 tilted as the ground, 4 how
// it's turned, 0x30 lower by up to a part of its height, 0xc0 smaller, 0x300
// off the tile's middle
int Class_00733060::FUN_004be0d0(int x, int y, unsigned layer, int facing, int a)
{
    FUN_005466c0(x, y, layer, facing, a);
    field_28.field_4 = (layer << 13) + (layer == 0 ? DAT_0099c8b8[y][x] : 0x800);
    if (a & 1)
        FUN_00547380(4, -1, -1, -1, -1);
    if (field_10[0x54 / 4] & WALL)
        FUN_004bf850();
    if (field_10[0x50 / 4] & 4)
        field_2e = RANDOM(x, y);
#ifndef LOSTSOULS
    if (field_10[0x50 / 4] & 0xc0) {
        field_34 = RANDOM_3(x, y, field_2e) * (1 / 255.0f);
        switch (field_10[0x50 / 4] & 0xc0) {
        case 0x40:
            field_34 = field_34 * 0.15f + 0.85f;
            break;
        case 0x80:
            field_34 = field_34 * 0.34f + 0.66f;
            break;
        case 0xc0:
            field_34 = (field_34 + 1) * 0.5f;
            break;
        }
    }
#endif
    unsigned bits = field_10[0x50 / 4] & 0x300;
    if (bits) {
        int most;
        switch (bits) {
        case 0x100:
            most = 0x10;
            break;
        case 0x200:
            most = 0x20;
            break;
        case 0x300:
            most = 0x40;
            break;
        }
        field_28.field_0 += RANDOM(x, y) * most * 2 / 255 - most;
        field_28.field_2 += RANDOM_3(x, y, field_28.field_0 & 0xff) * most * 2 / 255 - most;
    }
    FUN_00561e90(&field_28);
    bits = field_10[0x50 / 4] & 0x30;
    if (bits) {
        int most = (WORD)field_14->field_17c[0];
        switch (bits) {
        case 0x10:
            most /= 10;
            break;
        case 0x20:
            most /= 3;
            break;
        case 0x30:
            most /= 2;
            break;
        }
        int height = field_28.field_4 - RANDOM_3(x, y, field_28.field_4 & 0xff) * most / 255;
        if (height >= 0)
            field_28.field_4 = height;
    }
    if (field_10[0x50 / 4] == 1)
        FUN_00547e30(&field_28, &field_2e, 1, 0);
    if ((field_10[0x54 / 4] & LEAVES_PUFFS) && field_10[0x24 / 4] != -1) {
        Type_004127b0 position(field_28.field_0, field_28.field_2, field_28.field_4);
        Type_004127b0 slot(0, 0, 0);
        field_14->FUN_005f0030(0x1c, field_2e, &slot);
        position.add(slot);
        Class_007367d0 *puffs = (Class_007367d0 *)FUN_00460670(sizeof *puffs);
        puffs = puffs ? puffs->FUN_00544f50() : 0;
        puffs->FUN_004768f0(field_10[0x24 / 4]);
        puffs->FUN_0054b6f0(FUN_00477df0());
        puffs->FUN_00477700(&position, &field_2e, 1);
        let_go(puffs);
    }
    return 1;
}

// The kind of ground a vehicle is on: 15 a tunnel, 0 a dug one
static __forceinline int ground_at(int x, int y, unsigned layer)
{
    const DWORD &tile = DAT_008dc8a0[y][x];
    if (layer)
        return tile >> (layer + 0x12) & 1 ? 0 : 15;
    return tile & 0xf;
}

// Taken away: with a bridge goes the vehicle on it, or stepping to it, unless
// it swims
void Class_00733060::FUN_004bdda0(int a)
{
    field_8++;
    int on = 0;
    if (field_4 & 4)
        on = 1;
    Class_007372b8::FUN_005467b0(a);
    if (on)
        FUN_00547380(0, -1, -1, -1, -1);
    if (field_10[0x54 / 4] & BRIDGE) {
        Class_0072b6fc *found = 0;
        unsigned layer = field_28.field_4 >> 13;
        int y = field_28.field_2 >> 8;
        int x = field_28.field_0 >> 8;
        FUN_005499b0(x, y, layer, (Class_0073d150 **)&found);
        if (!found) {
            Class_0072b6fc *other = found;
            for (int row = y - 1; row <= y + 1; row++) {
                if (found)
                    break;
                for (int column = x - 1; column <= x + 1; column++) {
                    FUN_005499b0(column, row, layer, (Class_0073d150 **)&other);
                    if (other && (other->FUN_00404110() & 0xc00101) == 0xc00101
                        && ((Class_00732688 *)other)->FUN_004b2c10(x, y, layer)) {
                        hold(found, other);
                        break;
                    }
                }
            }
            let_go(other);
        }
        if (found) {
            if ((found->FUN_00404110() & 0xc00101) == 0xc00101
                && !((found->field_10[0x98 / 4] & 0x38) == 8
                     && (DAT_0073a894 & 1 << ground_at(x, y, layer))))
                found->FUN_0054a1c0(&field_28, 0, 0x7fff, 3);
            let_go(found);
        }
    }
    give_up();
}

// A tile's height as the bridges have it, the ground's or the water's
static __forceinline int surface(int x, int y)
{
    int water = DAT_008180a0[y][x] & 0x1fff;
    int ground = DAT_0099c8b8[y][x];
    return ground >= water ? ground : water;
}

// The rectangle around a tile, to be shown again
static __forceinline void show_around(int x, int y)
{
    RECT around;
    around.left = x - 1;
    around.top = y - 1;
    around.right = x + 2;
    around.bottom = y + 2;
    DAT_00767abc->FUN_00561180(&around, 0);
}

void Class_00733060::FUN_004be560(int what, int x, int y, int facing)
{
    if (what == 0) {
        WORD water = DAT_008180a0[y][x] & 0x1fff;
        DWORD &tile = DAT_008dc8a0[y][x];
        if (water > DAT_0099c8b8[y][x]) {
            DAT_008dc8a0[y][x] = tile & ~7 | 8;
            if (DAT_009d08c4 == DAT_00767abc)
                FUN_0056a730(1, x, y, 0);
        } else {
            DAT_008dc8a0[y][x] = tile & ~0xf;
            if (DAT_009d08c4 == DAT_00767abc)
                FUN_0056a730(1, x, y, 0);
        }
        DAT_0095c8b8[0][y][x] = DAT_0099c8b8[y][x];
        FUN_0054be60(0, x, y, field_28.field_4 - surface(x, y));
        FUN_00547ad0(shown_as(field_10), x, y, 0, 0);
    } else {
        DAT_008dc8a0[y][x] = DAT_008dc8a0[y][x] & ~0xa | 5;
        if (DAT_009d08c4 == DAT_00767abc)
            FUN_0056a730(1, x, y, 0);
        DAT_0095c8b8[0][y][x] = field_28.field_4;
        FUN_0054be60(1, x, y, field_28.field_4 - surface(x, y));
        FUN_00547ad0(shown_as(field_10), x, y, 0, 1);
    }
    show_around(x, y);
}

void Class_00733060::FUN_004be810(int what, int x, int y, int facing)
{
    Class_007372b8::FUN_00547380(what, x, y, 0, facing);
    if (what == 0) {
        DAT_0095c8b8[0][y][x] = DAT_0099c8b8[y][x];
        FUN_00547ad0(shown_as(field_10), x, y, 0, 0);
    } else {
        DAT_0095c8b8[0][y][x] = field_28.field_4;
        FUN_00547ad0(shown_as(field_10), x, y, 0, 1);
    }
    show_around(x, y);
}

// The height of a cell of a mesh's footprint, turned
static __forceinline WORD cell_height(const Class_0073ae94 *mesh, int turned, int column, int row)
{
    switch (turned) {
    default:
        return mesh->field_17c[15 - row * 4 - column];
    case 2:
        return mesh->field_17c[12 - column * 4 + row];
    case 1:
        return mesh->field_17c[row * 4 + column];
    case 0:
        return mesh->field_17c[column * 4 + 3 - row];
    }
}

void Class_00733060::FUN_004be9c0(int what, int x, int y, int layer, int facing)
{
    if (field_10[0x54 / 4] & BRIDGE) {
        if (layer == -1 || y == -1 || x == -1) {
            x = field_28.field_0 >> 8;
            y = field_28.field_2 >> 8;
        }
        if (facing == -1)
            facing = field_2e;
        FUN_004be560(what, x, y, facing);
        return;
    }
    if (field_10[0x54 / 4] & BROKEN_BRIDGE) {
        if (layer == -1 || y == -1 || x == -1) {
            x = field_28.field_0 >> 8;
            y = field_28.field_2 >> 8;
        }
        if (facing == -1)
            facing = field_2e;
        FUN_004be810(what, x, y, facing);
        return;
    }
    if (layer == -1 || y == -1 || x == -1) {
        x = field_28.field_0 >> 8;
        y = field_28.field_2 >> 8;
        layer = field_28.field_4 >> 13;
    }
    if (facing == -1)
        facing = field_2e;
    DWORD footprint = FUN_00546c20(facing);
    int left = footprint >> 30;
    int top = footprint >> 28 & 3;
    footprint &= 0xffff;
    int shown = shown_as(field_10);
    if (field_5c) {
        if (!(field_10[0x54 / 4] & NOT_THERE))
            FUN_0054bcf0(what, x, y, layer, (WORD)field_14->field_17c[0]);
        FUN_00547ad0(shown, x, y, layer, what != 0);
    } else {
        int cell = 0x8000;
        if (what == 0) {
            for (int row = 0; row < 4; row++)
                for (int column = 0; column < 4; column++) {
                    if (footprint & cell) {
                        if (!(field_10[0x54 / 4] & NOT_THERE))
                            FUN_0054bcf0(0, column - left + x, row - top + y, layer,
                                         cell_height(field_14, facing >> 6, column, row));
                        FUN_00547ad0(shown, column - left + x, row - top + y, layer, 0);
                    }
                    cell >>= 1;
                }
        } else {
            for (int row = 0; row < 4; row++)
                for (int column = 0; column < 4; column++) {
                    if (footprint & cell) {
                        if (!(field_10[0x54 / 4] & NOT_THERE))
                            FUN_0054bcf0(what, column - left + x, row - top + y, layer,
                                         cell_height(field_14, facing >> 6, column, row));
                        FUN_00547ad0(shown, column - left + x, row - top + y, layer, 1);
                    }
                    cell >>= 1;
                }
        }
    }
    if (!(field_10[0x54 / 4] & NOT_THERE)) {
        unsigned __int64 rows;
        RECT edges;
        edges.left = 0;
        edges.top = 0;
        edges.right = 0;
        edges.bottom = 0;
        FUN_0054a2d0(footprint, &rows);
        FUN_0054a320(rows, x - left - 1, y - top - 1, &edges);
        edges.left--;
        edges.top--;
        edges.right++;
        edges.bottom++;
        DAT_00767abc->FUN_00561180(&edges, layer);
    }
}

void Class_00733060::FUN_004bee90(int a)
{
    int x = field_28.field_0 >> 8;
    int y = field_28.field_2 >> 8;
    int layer = field_28.field_4 >> 13;
    int shown = shown_as(field_10);
    if (field_5c) {
        FUN_00547ad0(shown, x, y, layer, a);
        return;
    }
    DWORD footprint = FUN_00546c20(field_2e);
    int left = footprint >> 30;
    int top = footprint >> 28 & 3;
    footprint &= 0xffff;
    unsigned cell = 0x8000;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++) {
            if (cell & footprint)
                FUN_00547ad0(shown, column - left + x, row - top + y, layer, a);
            cell >>= 1;
        }
}

// What its entry says it leaves where it was: a bridge leaves a broken one,
// whatever stands under it is hit as well
Class_00730aec *Class_00733060::FUN_004bf000(int amount, int kinds)
{
    const DWORD *values = field_10;
    if (!(values[0x54 / 4] & (BRIDGE | BROKEN_BRIDGE)))
        return (Class_00730aec *)Class_00730aec::FUN_00477b80(amount, kinds);
    if (values[0x34 / 4] != -1) {
        Class_00730aec *left = FUN_00475550(values[0x34 / 4], FUN_00477690(), 1);
        ((Class_007372b8 *)left)->FUN_0054b6f0(FUN_00477df0());
        if ((left->FUN_00404110() & 0x201) == 0x201) {
            Class_00733060 *broken = (Class_00733060 *)left;
            int height = field_28.field_4;
            int facing = field_2e;
            int y = field_28.field_2 >> 8;
            int x = field_28.field_0 >> 8;
            broken->Class_007372b8::FUN_005466c0(x, y, 0, facing, 1);
            broken->field_28.field_4 = height;
            broken->FUN_004be810(4, x, y, facing);
            if (amount > 0)
                broken->FUN_0054a1c0(&field_28, 0, amount, kinds);
        } else if ((left->FUN_00404110() & 0x40401) == 0x40401)
            ((Class_00730438 *)left)->FUN_00462650(&field_28, (const Type_006ff9e0 *)&field_2e);
        else
            left->FUN_00477700(&field_28, &field_2e, 1);
        let_go(left);
        return left;
    }
    return 0;
}

// --- its mesh's slots -------------------------------------------------------

static __forceinline int size(int value) { return value < 0 ? -value : value; }

// How far, the shorter side counted half
static __forceinline int distance(int across, int down)
{
    return across < down ? across / 2 + down : down / 2 + across;
}

int Class_00733060::FUN_004bf160(const Type_004127b0 *from, Type_004127b0 *out)
{
    Type_004127b0 slot(0, 0, 0);
    int found = 0;
    int nearest = 0x7fffffff;
    for (int i = 0; i < 4; i++) {
        field_14->FUN_005f0030(i + 0x18, field_2e, &slot);
        if (slot.field_0 == 0x8000)
            continue;
        Type_004127b0 position(field_28.field_0, field_28.field_2, field_28.field_4);
        position.add(slot);
        int down = size(from->field_2 - position.field_2);
        int across = size(from->field_0 - position.field_0);
        int far_ = distance(across, down);
        if (far_ < nearest) {
            nearest = far_;
            found = i;
            out->copy(position);
        }
    }
    return found;
}

int Class_00733060::FUN_004bf260(const Type_004127b0 *from, Type_004127b0 *out)
{
    Type_004127b0 slot(0, 0, 0);
    int found = 0;
    int nearest = 0x7fffffff;
    for (int i = 0; i < 4; i++) {
        field_14->FUN_005f0030(i + 0x1c, field_2e, &slot);
        Type_004127b0 position(field_28.field_0, field_28.field_2, field_28.field_4);
        position.add(slot);
        int down = size(from->field_2 - position.field_2);
        int across = size(from->field_0 - position.field_0);
        int far_ = distance(across, down);
        if (far_ < nearest) {
            nearest = far_;
            found = i;
            out->copy(position);
        }
    }
    return found;
}

// --- walls ------------------------------------------------------------------

// The wall's piece and how it's turned, in quarters, by the sides it joins at:
// 1 the one above, 2 on the right, 4 below, 8 on the left
extern "C" const int DAT_00732d60[16];
extern "C" const int DAT_00732da0[16];
// The sides a piece joins at, by how it's turned
extern "C" const BYTE DAT_007464dc[4][6];

// The cells of the grid, 4 tiles wide, a tile and those beside it are in
static __forceinline void cells_around(int tile, int first, int end, int &from, int &to)
{
    if ((tile & 3) == 0) {
        from = (tile >> 2) - 1;
        if (from < first >> 2)
            from++;
        to = tile >> 2;
    } else if ((tile & 3) == 3) {
        from = tile >> 2;
        to = (tile >> 2) + 1;
        if (to >= end >> 2)
            to--;
    } else
        from = to = tile >> 2;
}

// The tile an object is on
struct Tile {
    WORD x, y;

    __forceinline Tile(const Type_004127b0 &position)
    {
        x = position.field_0;
        y = position.field_2;
        x = x >> 8;
        y = y >> 8;
    }
};

// The sides there are walls at beside a tile
extern "C" BYTE __stdcall FUN_004bf360(int x, int y)
{
    Class_00730aec *object = 0;
    BYTE sides = 0;
    int left, right, top, bottom;
    RECT edges = DAT_00767abc->field_8;
    cells_around(x, edges.left, edges.right, left, right);
    cells_around(y, edges.top, edges.bottom, top, bottom);
    for (int row = top; row <= bottom; row++)
        for (int column = left; column <= right; column++) {
            Class_00733c70 *&cell = DAT_009cc8b8[row * GRID_WIDTH + column];
            int i = -1;
            while (List<Inline>::next_live(cell, i)) {
                Class_00730aec *last = object;
                object = (Class_00730aec *)((Class_00730aec *)
                    cell->field_4[i])->FUN_004775a0();
                if (object)
                    object->field_8++;
                let_go(last);
                if ((object->FUN_00404110() & 0x201) == 0x201
                    && (object->field_10[0x54 / 4] & WALL)) {
                    Tile tile(object->field_28);
                    int across = x - tile.x;
                    if (across == 0) {
                        if (y - tile.y == 1)
                            sides |= 1;
                        else if (y - tile.y == -1)
                            sides |= 4;
                    }
                    if (y - tile.y == 0) {
                        if (x - tile.x == 1)
                            sides |= 8;
                        else if (x - tile.x == -1)
                            sides |= 2;
                    }
                }
            }
        }
    let_go(object);
    return sides;
}

// For one about to be built: the piece a wall is at a tile, joining the walls
// beside it and the next one (-1 for none), and how it's turned
extern "C" void __stdcall FUN_004bf670(int entry, int x, int y, int next_x, int next_y,
                                       int *piece, int *facing)
{
    if (!(entry_values(entry)[0x54 / 4].word & WALL)) {
        *piece = 0;
        *facing = 0;
        return;
    }
    BYTE sides = FUN_004bf360(x, y);
    if (next_x != -1 && next_y != -1) {
        if (x - next_x == 0) {
            if (y - next_y == 1)
                sides |= 1;
            else if (y - next_y == -1)
                sides |= 4;
        }
        if (y - next_y == 0) {
            if (x - next_x == 1)
                sides |= 8;
            else if (x - next_x == -1)
                sides |= 2;
        }
    }
    *piece = DAT_00732d60[sides];
    *facing = DAT_00732da0[sides] << 6;
}

void Class_00733060::FUN_004bf750()
{
    int turned = 0;
    int x = field_28.field_0 >> 8;
    int y = field_28.field_2 >> 8;
    BYTE now = DAT_007464dc[field_2e >> 6][field_c & 0xffff];
    BYTE sides = FUN_004bf360(x, y) | now;
    if (sides == now)
        return;
    int piece = DAT_00732d60[sides];
    int facing = DAT_00732da0[sides] << 6;
    if (facing != field_2e) {
        field_2e = facing;
        turned = 1;
    }
    if (piece != (int)(field_c & 0xffff)) {
        int entry = (field_c & 0xffff0000) + piece;
        Type_00550230 *values = entry_values(entry);
        if (!values)
            return;
        field_c = entry;
        field_10 = (DWORD *)values;
        Class_0073ae94 *mesh = FUN_005ef7a0(values[1].text);
        if (!mesh)
            return;
        if (field_14)
            field_14->FUN_005efa20();
        field_14 = mesh;
        FUN_004bf850();
    } else if (turned)
        FUN_004bf850();
}

void Class_00733060::FUN_004bf850()
{
    Class_00730aec *object = 0;
    int x = field_28.field_0 >> 8;
    int y = field_28.field_2 >> 8;
    int left, right, top, bottom;
    RECT edges = DAT_00767abc->field_8;
    cells_around(x, edges.left, edges.right, left, right);
    cells_around(y, edges.top, edges.bottom, top, bottom);
    for (int row = top; row <= bottom; row++)
        for (int column = left; column <= right; column++) {
            Class_00733c70 *&cell = DAT_009cc8b8[row * GRID_WIDTH + column];
            int i = -1;
            while (List<ByDestructor>::next_live(cell, i)) {
                Class_00730aec *last = object;
                object = (Class_00730aec *)((Class_00730aec *)
                    cell->field_4[i])->FUN_004775a0();
                if (object)
                    object->field_8++;
                let_go(last);
                if ((object->FUN_00404110() & 0x201) == 0x201
                    && object != this && (object->field_10[0x54 / 4] & WALL)) {
                    Tile tile(object->field_28);
                    int across = x - tile.x;
                    if ((across == 0 && (y - tile.y == 1 || y - tile.y == -1))
                        || (y - tile.y == 0 && (x - tile.x == 1 || x - tile.x == -1)))
                        ((Class_00733060 *)object)->FUN_004bf750();
                }
            }
        }
    let_go(object);
}

// --- where a vehicle docks --------------------------------------------------

// Whether a place is where one docks: on it, and then how high it is there, or
// beside it, at either end, and which way it's to turn
int Class_00733060::FUN_004bfe60(const Type_004127b0 *place, int on, int *facing, int *height)
{
    if (on) {
        if (!((place->field_0 ^ field_28.field_0) & ~0xff)
            && !((place->field_2 ^ field_28.field_2) & ~0xff)
            && !((place->field_4 ^ field_28.field_4) & ~0x1fff)) {
            *facing = field_2e;
            *height = DAT_0095c8b8[field_28.field_4 >> 13][field_28.field_2 >> 8]
                                  [field_28.field_0 >> 8] + 0x20;
            return 1;
        }
    } else {
        switch (field_2e >> 6) {
        case 0:
        case 2:
            if (!((field_28.field_0 ^ place->field_0) & ~0xff)
                && size((place->field_2 >> 8) - (field_28.field_2 >> 8)) == 1
                && !((place->field_4 ^ field_28.field_4) & ~0x1fff)) {
                *facing = (place->field_2 & ~0xff) < (field_28.field_2 & ~0xff) ? 0 : 0x80;
                return 1;
            }
            break;
        case 1:
        case 3:
            if (size((place->field_0 >> 8) - (field_28.field_0 >> 8)) == 1
                && !((place->field_2 ^ field_28.field_2) & ~0xff)
                && !((place->field_4 ^ field_28.field_4) & ~0x1fff)) {
                *facing = (place->field_0 & ~0xff) < (field_28.field_0 & ~0xff) ? 0xc0 : 0x40;
                return 1;
            }
            break;
        }
    }
    return 0;
}

// The place at a tile, put together
static __forceinline void place_at(Type_004127b0 *place, int x, int y, const WORD &height)
{
    place->field_0 = x << 8;
    place->field_2 = y << 8;
    place->field_4 = height;
}

// Where a vehicle is to go to dock, and which way it's to turn there: on it,
// or beside it, the end in front if it's free and can be stood on, or else the
// one behind, or one there's only a vehicle on; 0 if neither will do
int Class_00733060::FUN_004bfb40(Type_004127b0 *place, int on, int *facing)
{
    if (on) {
        *facing = field_2e;
        place->copy(field_28);
        return 1;
    }
    int x = field_28.field_0 >> 8;
    int y = field_28.field_2 >> 8;
    int layer = field_28.field_4 >> 13;
    int front_x = 0, front_y = 0, back_x = 0, back_y = 0;
    switch (field_2e >> 6) {
    case 0:
        front_x = x;
        front_y = y - 1;
        back_x = x;
        back_y = y + 1;
        break;
    case 2:
        front_x = x;
        front_y = y + 1;
        back_x = x;
        back_y = y - 1;
        break;
    case 1:
        front_x = x + 1;
        front_y = y;
        back_x = x - 1;
        back_y = y;
        break;
    case 3:
        front_x = x - 1;
        front_y = y;
        back_x = x + 1;
        back_y = y;
        break;
    }
    if (occupant(front_x, front_y, layer) == 0
        && ((WORD)DAT_0073a890 & 1 << ground(DAT_008dc8a0[front_y][front_x], layer))) {
        place_at(place, front_x, front_y, field_28.field_4);
        *facing = field_2e & ~0x1f;
        return 1;
    }
    if (occupant(back_x, back_y, layer) == 0
        && ((WORD)DAT_0073a890 & 1 << ground(DAT_008dc8a0[back_y][back_x], layer))) {
        place_at(place, back_x, back_y, field_28.field_4);
        {
        BYTE turned = field_2e + 0x80;
        *facing = turned & ~0x1f;
    }
        return 1;
    }
    if (occupant(front_x, front_y, layer) != 4
        && ((WORD)DAT_0073a890 & 1 << ground(DAT_008dc8a0[front_y][front_x], layer))) {
        place_at(place, front_x, front_y, field_28.field_4);
        *facing = field_2e & ~0x1f;
        return 1;
    }
    if (occupant(back_x, back_y, layer) != 4
        && ((WORD)DAT_0073a890 & 1 << ground(DAT_008dc8a0[back_y][back_x], layer))) {
        place_at(place, back_x, back_y, field_28.field_4);
        {
        BYTE turned = field_2e + 0x80;
        *facing = turned & ~0x1f;
    }
        return 1;
    }
    place_at(place, back_x, back_y, field_28.field_4);
    {
        BYTE turned = field_2e + 0x80;
        *facing = turned & ~0x1f;
    }
    return 0;
}
