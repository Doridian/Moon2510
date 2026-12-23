// The base of what stands on the map (Class_007372b8, src/unit.h): the
// units' base (src/unitbase.cpp), the artefacts and others derive from it.
#include <windows.h>
#include <math.h>
#include "unitbase.h"
#include "angles.h"
#include "player.h"
#include "mesh.h"
#include "stream.h"
#include "serial.h"
#include "effects.h"
#include "shot.h"
#include "lists.h"
#include "mapfind.h"
#include "objectmap.h"

extern "C" DWORD DAT_00a3ea10;          // the game's kind: bit 2 a multiplayer game
// An object put on its tiles and taken off them
extern "C" int __stdcall FUN_00561850(Class_00730aec *object, int x, int y);
extern "C" int __stdcall FUN_00561ad0(Class_00730aec *object, int x, int y);

extern "C" Class_0073a940 *DAT_00767abc;    // the current level

// The pool the puffs' leavers come from (src/pool.cpp)
extern "C" void *__stdcall FUN_00460670(unsigned size);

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

Class_007372b8 *Class_007372b8::FUN_00546520()
{
    FUN_004767c0();
    int i;
    for (i = 0; i < 3; i++)
        field_40[i] = 0;
    set_vftable(this, &vftable);
    for (i = 0; i < 2; i++)
        field_4c[i] = 0;
    field_64 = 0xffffffff;
    field_60 = 0;
    return this;
}

Class_007372b8 *Class_007372b8::FUN_00546550(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go_all(field_40, 3);
    FUN_004768b0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_007372b8::FUN_005465c0()
{
    set_vftable(this, &vftable);
    let_go_all(field_40, 3);
    FUN_004768b0();
}

int Class_007372b8::FUN_00546620(unsigned a)
{
    if (!Class_00730aec::FUN_004768f0(a))
        return 0;
    for (int i = 0; i < 3; i++)
        clear(field_40[i], DAT_007372a4);
    field_54 = 1;
    field_3c = field_3e = (WORD)field_10[0x38 / 4];
    field_5c = 0;
    field_58 = 0xffff;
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
        if (field_40[i]) {
            field_40[i]->field_30 = 0;
            field_40[i]->FUN_0055afe0();
            clear(field_40[i], DAT_007372a4);
        }
    FUN_004769e0();
}

// Taken away: its parts, itself from the objects by their number, and its
// place in the map
void Class_007372b8::FUN_005467b0(int a)
{
    field_8++;
    for (int i = 0; i < 3; i++)
        if (field_40[i]) {
            field_40[i]->field_30 = 0;
            field_40[i]->FUN_0055afe0();
            clear(field_40[i], DAT_007372a4);
        }
    if (!a && (DAT_00a3ea10 & 4) && FUN_00546c50_s297())
        DAT_00789cd0.remove(field_64, (ByDeleting *)0, (ByDeleting *)0);
    if (field_4 & 4)
        FUN_00477700(&field_24, &field_2a, 2);
    Class_00730aec::FUN_00476a20(a);
    give_up();
}

int Class_007372b8::FUN_005469b0(Class_0073d078 *stream)
{
    int result = FUN_00476a50(stream);
    if (!result)
        return result;
    read_value(stream, field_3c);
    read_value(stream, field_3e);
    int i;
    for (i = 0; i < 3; i++)
        read_object(stream, field_40[i]);
    for (i = 0; i < 2; i++)
        read_value(stream, field_4c[i]);
    read_value(stream, field_54);
    read_value(stream, field_58);
    read_value(stream, field_5c);
    read_value(stream, field_60);
    return 1;
}

int Class_007372b8::FUN_00546ac0(Class_0073d078 *stream)
{
    int result = FUN_00476c70(stream);
    if (!result)
        return result;
    write_value(stream, field_3c);
    write_value(stream, field_3e);
    int i;
    for (i = 0; i < 3; i++)
        stream->FUN_006ef0b0(field_40[i]);
    for (i = 0; i < 2; i++)
        write_value(stream, field_4c[i]);
    write_value(stream, field_54);
    write_value(stream, field_58);
    write_value(stream, field_5c);
    write_value(stream, field_60);
    return 1;
}

// Its number, in a multiplayer game
void Class_007372b8::FUN_00546bc0()
{
    FUN_0054c020();
}

// Slots of the base's that say none: 49 to 61, 41 and 324
WORD Class_00730aec::FUN_005463b0()
{
    return 0;
}

BYTE Class_00730aec::FUN_00546c40()
{
    return 0;
}

Class_007372b8 *Class_007372b8::FUN_00546bd0()
{
    return field_4 & 1 ? this : 0;
}

Class_007372b8 *Class_007372b8::FUN_00546be0(int which)
{
    if (!(field_4 & 1))
        return 0;
    if (field_4c[which] == *DAT_00789cc4[which])
        return 0;
    field_4c[which] = *DAT_00789cc4[which];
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
        count_in(field_24.field_0 >> 10, field_24.field_2 >> 10, FUN_00477690()->field_1c);
    else if (FUN_0049bd90_s316())
        count_in(field_24.field_0 >> 10, field_24.field_2 >> 10, 15);
}

// Its place in the map: what's on its tiles, and its count in its cell
static __forceinline void off_map(Class_007372b8 *object)
{
    FUN_00561ad0(object, -1, -1);
    if (object->FUN_00477690())
        count_out(object->field_24.field_0 >> 10, object->field_24.field_2 >> 10,
                  object->FUN_00477690()->field_1c);
    else if (object->FUN_0049bd90_s316())
        count_out(object->field_24.field_0 >> 10, object->field_24.field_2 >> 10, 15);
}

static __forceinline void on_map(Class_007372b8 *object)
{
    FUN_00561850(object, -1, -1);
    if (object->FUN_00477690())
        count_in(object->field_24.field_0 >> 10, object->field_24.field_2 >> 10,
                 object->FUN_00477690()->field_1c);
    else if (object->FUN_0049bd90_s316())
        count_in(object->field_24.field_0 >> 10, object->field_24.field_2 >> 10, 15);
}

// On which side of a cell a tile is, by its place in it, in tiles
static __forceinline BYTE side(int across, int down)
{
    if (across < 0)
        return down < 0 ? 0x80 : down > 3 ? 4 : 0x10;
    if (across > 3)
        return down < 0 ? 0x20 : down > 3 ? 1 : 8;
    return down < 0 ? 0x40 : down > 3 ? 2 : 0x80;
}

// Which of the cells around the one a tile is in a cell is
static __forceinline BYTE side_of(int cell_x, int cell_y, int x, int y)
{
    int down = cell_y * 4 - (y & 3);
    int across = cell_x * 4 - (x & 3);
    return side(across, down);
}

// Put at a place, turned: what's bit 0 of the last argument, on the map
// there; bit 1, first taken off where it was. A footprint gets a part in each
// of the other cells it reaches into; those it has and no longer needs go.
// A bug of the game's: the parts' cells are compared by their number in the
// level less the tile's place in its cell, so away from the level's first
// cells each counts as the one across and down, whichever it is.
int Class_007372b8::FUN_00546c60(const Type_004127b0 *position, const BYTE *directions, int how)
{
    Class_007372b8 *held = 0;
    int off = (field_4 & 4) && (how & 2);
    int on = how & 1;
    if (off)
        start(held, this);
    if (field_54) {
        if (off) {
            if (on && !((field_24.field_0 ^ position->field_0) & ~0x3ff)
                && !((position->field_2 ^ field_24.field_2) & ~0x3ff)) {
                on = 0;
                off = 0;
            } else
                off_map(this);
        }
        if (!Class_00730aec::FUN_00477700(position, directions, how)) {
            let_go(held);
            return 0;
        }
        if (on)
            on_map(this);
    } else {
        int across = 0;
        int down = 0;
        if (off) {
            if (!on)
                for (int i = 0; i < 3; i++)
                    if (field_40[i])
                        FUN_005485f0(i);
            off_map(this);
        }
        if (!Class_00730aec::FUN_00477700(position, directions, how)) {
            let_go(held);
            return 0;
        }
        if (on) {
            on_map(this);
            int x = high_byte(field_24.field_0);
            int y = high_byte(field_24.field_2);
            BYTE sides = FUN_005486d0(field_14->field_1ac[directions[0] >> 6], x, y);
            int i;
            for (i = 0; i < 3; i++)
                if (field_40[i]) {
                    across = field_40[i]->field_24.field_0 >> 10;
                    down = field_40[i]->field_24.field_2 >> 10;
                    if (across == x >> 2 && down == y >> 2) {
                        FUN_005485f0(i);
                        continue;
                    }
                    BYTE at = side_of(across, down, x, y);
                    if (sides & at)
                        sides &= ~at;
                    else
                        FUN_005485f0(i);
                }
            BYTE bit = 1;
            for (i = 0; i < 8; i++, bit <<= 1)
                if (sides & bit) {
                    switch (sides & bit) {
                    case 0x80:
                        across = -1;
                        down = -1;
                        break;
                    case 0x40:
                        across = 0;
                        down = -1;
                        break;
                    case 0x20:
                        across = 1;
                        down = -1;
                        break;
                    case 0x10:
                        across = -1;
                        down = 0;
                        break;
                    case 8:
                        across = 1;
                        down = 0;
                        break;
                    case 4:
                        across = -1;
                        down = 1;
                        break;
                    case 2:
                        across = 0;
                        down = 1;
                        break;
                    case 1:
                        across = 1;
                        down = 1;
                        break;
                    }
                    FUN_005484b0((x & ~3) + across * 4, (y & ~3) + down * 4,
                                 field_24.field_4 >> 13);
                }
        }
    }
    if (off) {
        if (!on)
            field_4 &= ~4;
        else
            field_4 |= 4;
    } else if (on)
        field_4 |= 4;
    let_go(held);
    return 1;
}

void Class_007372b8::FUN_00547a70()
{
    if ((field_10[0x50 / 4] & 3) && !(field_4 & 0x8000000)) {
        if ((FUN_00404110() & 0xc00101) == 0xc00101) {
            int kind = field_10[0x98 / 4] >> 3 & 7;
            if (kind == 3 || kind == 4 || kind == 5)
                return;
        }
        FUN_00547e30(&field_24, &field_2a, 1, 0);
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
        for (i = 0; i < 3 && field_40[i] != part; i++)
            ;
    if (index < 3 && field_40[index] == part) {
        field_40[index]->field_30 = 0;
        field_40[index]->FUN_0055afe0();
        clear(field_40[index], DAT_007372a4);
    }
    return 1;
}

int Class_007372b8::FUN_005485f0(int index)
{
    if (index != -1) {
        field_40[index]->field_30 = 0;
        field_40[index]->FUN_0055afe0();
        clear(field_40[index], DAT_007372a4);
        return 1;
    }
    for (int i = 0; i < 3; i++)
        if (field_40[i]) {
            field_40[i]->field_30 = 0;
            field_40[i]->FUN_0055afe0();
            clear(field_40[i], DAT_007372a4);
        }
    return 1;
}

// The bits of a footprint (0x607220's): its sixteen cells, four a row, from
// bit 15; the tile it stands on, in it: the row at bits 28 and 29, the
// column at bits 30 and 31
int Class_007372b8::FUN_005487b0(int x, int y, unsigned layer)
{
    if ((unsigned)(field_24.field_4 >> 13) != layer)
        return 0;
    DWORD footprint = field_14->field_1ac[field_2a >> 6];
    int column = (footprint >> 30) - (high_byte(field_24.field_0)) + x;
    int row = ((footprint >> 28) & 3) - (high_byte(field_24.field_2)) + y;
    if ((column & ~3) || (row & ~3))
        return 0;
    return (footprint & (1 << (15 - row * 4 - column)) & 0xffff) != 0;
}

int Class_007372b8::FUN_00548850(int x, int y)
{
    DWORD footprint = field_14->field_1ac[field_2a >> 6];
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
    field_3c -= damage;
    if ((short)field_3c <= 0) {
        field_3c = 0;
        FUN_004778d0(0, kinds);
        return 1;
    }
    if (field_3c < field_3e / 2 && field_10[0x24 / 4] != -1
        && DAT_00767a50 > (unsigned)(field_5c + 100)) {
        field_5c = DAT_00767a50;
        FUN_0054a070(position, b);
    }
    return 0;
}

WORD Class_007372b8::FUN_0054b6a0()
{
    return field_3e;
}

int Class_007372b8::FUN_0054b6c0(WORD bits)
{
    return field_58 & bits;
}

// Its height on top: its mesh's first cell's above it
int Class_007372b8::FUN_0054b700()
{
    return (WORD)field_14->field_17c[0] * 2 + field_24.field_4;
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

// What stands on a tile's layer, set
static __forceinline void stand(int what, int x, int y, int layer)
{
    DWORD *tile = &DAT_008dc8a0[y][x];
    int shift = layer * 3 + 12;
    *tile = *tile & ~(7 << shift) | what << shift;
}

void Class_007372b8::FUN_00547380(int what, int x, int y, int layer, int facing)
{
    if (layer == -1 || y == -1 || x == -1) {
        x = high_byte(field_24.field_0);
        y = high_byte(field_24.field_2);
        layer = field_24.field_4 >> 13;
    }
    if (field_54) {
        stand(what, x, y, layer);
        return;
    }
    if (facing == -1)
        facing = field_2a;
    int bit = 0x8000;
    DWORD footprint = field_14->field_1ac[facing >> 6];
    int row_at = (footprint >> 28) & 3;
    int column_at = footprint >> 30;
    footprint &= 0xffff;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++) {
            if (bit & footprint)
                stand(what, column - column_at + x, row - row_at + y, layer);
            bit >>= 1;
        }
}

// By the kind of ground (its bits 0 to 3): vehicles by what they drive on,
// others by the bit 0x800
Type_00547ba0 Class_007372b8::FUN_00547ba0(int kind)
{
    Type_00547ba0 height = FUN_00561e90;
    if ((FUN_00404110() & 0xc00101) == 0xc00101) {
        if ((kind == 8 && (field_10[0x8c / 4] || field_10[0x98 / 4] & 0x1000))
            || ((kind == 9 || kind == 10)
                && (field_10[0x90 / 4] || field_10[0x98 / 4] & 0x1000)))
            height = FUN_00561f70;
        if (kind == 6 && (field_10[0x8c / 4] || field_10[0x98 / 4] & 0x1000))
            return FUN_00548450;
    } else if ((FUN_00404110() & 0x801) == 0x801 && (kind == 8 || kind == 9 || kind == 10))
        return FUN_00561f70;
    return height;
}

extern "C" WORD DAT_0073a894;           // the kinds of ground with water, by bit
extern "C" int DAT_00748ecc;            // how high above the ground the flying ones are

// How high it is at a tile: on a bridge, as high as the bridge; by the kind
// it is (its values' +0x50), higher by the height it flies at, or lower by
// how deep it goes in water
int Class_007372b8::FUN_00547c50(int x, int y, int layer)
{
    Class_0073d150 *bridge = 0;
    int kind = field_10[0x50 / 4];
    int height;
    if (layer)
        height = 0x800;
    else {
        int ground = DAT_008dc8a0[y][x] & 0xf;
        if (ground == 5) {
            FUN_00549510(x, y, 0, &bridge);
            height = ((Class_007372b8 *)bridge)->field_24.field_4;
        } else {
            Type_00547ba0 function = FUN_00547ba0(ground);
            Type_004127b0 position(x * 256 + 0x80, y * 256 + 0x80, 0);
            height = function(&position);
            if (kind == 1 && function == FUN_00561f70)
                height -= DAT_00748ed0;
        }
    }
    if (kind == 2)
        height += DAT_00748ecc;
    let_go(bridge);
    return height;
}

// The function that gives a point's height, by the kind of ground
static __forceinline Type_00547ba0 height_on(int ground)
{
    if ((DAT_0073a894 & 1 << ground) || ground == 14)
        return FUN_00561f70;
    return ground == 6 ? FUN_00548450 : FUN_00561e90;
}

// How high a tile is on the surface: the bridge there, the water on what's
// under it, or the ground
extern "C" int __stdcall FUN_00547d50(int x, int y)
{
    Class_0073d150 *bridge = 0;
    int height;
    int ground = DAT_008dc8a0[y][x] & 0xf;
    if (ground == 5) {
        FUN_00549510(x, y, 0, &bridge);
        height = ((Class_007372b8 *)bridge)->field_24.field_4;
    } else {
        Type_00547ba0 function = height_on(ground);
        Type_004127b0 position(x * 256 + 0x80, y * 256 + 0x80, 0);
        height = function(&position);
    }
    let_go(bridge);
    return height;
}

void Class_007372b8::LS_005477a0(const Type_004127b0 *position)
{
    field_24.field_0 = position->field_0;
    field_24.field_2 = position->field_2;
    field_24.field_4 = position->field_4;
}

// The ways its tiles shut opened again: those between them and their
// neighbours', and those across a corner where neither tile beside it is
// blocked and its mesh has nothing there
#define SHUT(way_x, way_y, shift) DAT_008dc8a0[way_y][way_x] &= ~(1 << (shift));

static __forceinline bool is_blocked(DWORD tile, int layer)
{
    return (tile >> (layer * 3 + 12) & 7) == 4 || (layer == 0 && (tile & 15) == 5);
}

void Class_007372b8::FUN_00547570()
{
    if ((FUN_00404110() & 0xc00101) == 0xc00101)
        return;
    int x = high_byte(field_24.field_0);
    int y = high_byte(field_24.field_2);
    int layer = field_24.field_4 >> 13;
    int facing = field_2a >> 6;
    int bit = 0x8000;
    DWORD footprint = field_14->field_1ac[facing];
    unsigned __int64 corners = field_14->field_1c0[facing].field_0;
    unsigned __int64 corner = (unsigned __int64)0x80000000 << 32;
    int at = 63;
    x -= footprint >> 30;
    y -= (footprint >> 28) & 3;
    footprint &= 0xffff;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++) {
            if (bit & footprint) {
                int tile_x = x + column;
                int tile_y = y + row;
                SHUT(tile_x, tile_y, (layer * 2 + 2) * 2)
                SHUT(tile_x + 1, tile_y, (layer * 2 + 2) * 2 + 1)
                SHUT(tile_x, tile_y + 1, (layer * 2 + 2) * 2)
                SHUT(tile_x, tile_y, (layer * 2 + 2) * 2 + 1)
                SHUT(tile_x, tile_y, (layer * 2 + 3) * 2)
                SHUT(tile_x, tile_y, (layer * 2 + 3) * 2 + 1)
                SHUT(tile_x - 1, tile_y + 1, (layer * 2 + 3) * 2 + 1)
                SHUT(tile_x + 1, tile_y + 1, (layer * 2 + 3) * 2)
                if (!is_blocked(DAT_008dc8a0[tile_y - 1][tile_x], layer)
                    && !is_blocked(DAT_008dc8a0[tile_y][tile_x - 1], layer)
                    && !((corner & corners) >> at))
                    SHUT(tile_x - 1, tile_y, (layer * 2 + 3) * 2 + 1)
                corner >>= 1;
                at--;
                if (!is_blocked(DAT_008dc8a0[tile_y][tile_x + 1], layer)
                    && !is_blocked(DAT_008dc8a0[tile_y - 1][tile_x], layer)
                    && !((corner & corners) >> at))
                    SHUT(tile_x + 1, tile_y, (layer * 2 + 3) * 2)
                corner >>= 1;
                at--;
                if (!is_blocked(DAT_008dc8a0[tile_y + 1][tile_x], layer)
                    && !is_blocked(DAT_008dc8a0[tile_y][tile_x + 1], layer)
                    && !((corner & corners) >> at))
                    SHUT(tile_x, tile_y + 1, (layer * 2 + 3) * 2 + 1)
                corner >>= 1;
                at--;
                if (!is_blocked(DAT_008dc8a0[tile_y][tile_x - 1], layer)
                    && !is_blocked(DAT_008dc8a0[tile_y + 1][tile_x], layer)
                    && !((corner & corners) >> at))
                    SHUT(tile_x, tile_y + 1, (layer * 2 + 3) * 2)
                corner >>= 1;
                at--;
            } else {
                corner >>= 4;
                at -= 4;
            }
            bit >>= 1;
        }
}

extern "C" WORD DAT_0099c8b8[256][256];     // the ground's height, by tile
extern "C" float DAT_00a69900[256];     // the sine and the cosine of an angle
extern "C" float DAT_00a69d00[256];
extern "C" int DAT_00748ed4;            // how far one hovering sways

template <class T>
static __forceinline const T &greater_of(const T &a, const T &b)
{
    return a < b ? b : a;
}

// A slope's angle, in 256ths of a turn
static __forceinline BYTE tilt_of(int rise, int length)
{
    return (BYTE)(int)(atan2(rise, length) * 40.74486710170301);
}

// Put as high as the ground is under it, and turned as the ground slopes: its
// position's height, and its pitch and roll (facing's second and third) unless
// only the height's asked for. What hovers sways; what flies keeps its own roll.
// Without a, places above water, on bridges and under ground are left alone.
// Gives the height
int Class_007372b8::FUN_00547e30(Type_004127b0 *position, BYTE *facing, int a, int only_height)
{
    int x = high_byte(position->field_0);
    int y = high_byte(position->field_2);
    int layer = position->field_4 >> 13;
    int highest = 0;                    // the corner
    int corners[2][2] = { { 0, 1 }, { 2, 3 } };
    Type_004127b0 point(0, 0, 0);
    Class_0073d150 *bridge = 0;
    int most = -1;
    int under = ground(DAT_008dc8a0[y][x], layer);
    int height = 0;
    int kind = field_10[0x50 / 4];
    if (!layer && under != 5) {
        Type_00547ba0 function = FUN_00547ba0(under);
        height = function(position);
        float across = DAT_00a69d00[facing[0]];
        float down = DAT_00a69900[facing[0]];
        const WORD *extent = field_14->field_368;
        int way[4];
        way[0] = (int)(extent[2] * across - extent[0] * down);
        way[1] = (int)(extent[1] * across + extent[2] * down);
        way[2] = (int)(extent[3] * across + extent[1] * down);
        way[3] = (int)(extent[3] * down - extent[0] * across);
        point.field_4 = position->field_4;
        int heights[5];                 // the last isn't set, but read
#ifdef PORT
        heights[4] = 0;
#endif
        for (int i = 0; i < 2; i++) {
            int to_x = way[corners[i][0]];
            int to_y = way[corners[i][1]];
            point.field_0 = position->field_0 + to_x;
            point.field_2 = position->field_2 - to_y;
            heights[i] = function(&point);
            if (heights[i] > most) {
                highest = i;
                most = heights[i];
            }
            point.field_0 = position->field_0 - to_x;
            point.field_2 = position->field_2 + to_y;
            heights[i + 2] = function(&point);
            if (heights[i + 2] > most) {
                most = heights[i + 2];
                highest = i + 2;
            }
        }
        height = greater_of(greater_of(height, (heights[0] + heights[2]) / 2),
                            (heights[3] + heights[1]) / 2);
        if (!only_height) {
            int second = highest & 1 ? (heights[2] <= heights[4] ? 4 : 2)
                : (heights[1] <= heights[3] ? 3 : 1);
            if (highest > second) {
                int other = highest;
                highest = second;
                second = other;
            }
            int pitch;
            int roll;
            if (highest == 0) {
                if (second == 1) {
                    pitch = (heights[0] + heights[1]) / 2 - height;
                    roll = (heights[0] - heights[1]) / 2;
                } else {
                    pitch = (heights[0] - heights[3]) / 2;
                    roll = (heights[0] + heights[3]) / 2 - height;
                }
            } else if (highest == 1) {
                pitch = (heights[1] - heights[2]) / 2;
                roll = height - (heights[2] + heights[1]) / 2;
            } else {
                pitch = height - (heights[2] + heights[3]) / 2;
                roll = (heights[3] - heights[2]) / 2;
            }
            facing[1] = tilt_of(pitch, field_14->field_368[2]);
            if (kind == 1)
                facing[2] = tilt_of(roll, field_14->field_368[0]);
            else if (kind == 3 && !((x * y ^ DAT_00767a50) & 8)) {
                BYTE angle = tilt_of(roll, field_14->field_368[0]);
                signed char now = field_2c;
                if (now - angle > DAT_00748ed4)
                    facing[2] = angle + DAT_00748ed4;
                else if (angle - now > DAT_00748ed4)
                    facing[2] = angle - DAT_00748ed4;
                else
                    facing[2] = now;
                angle += DAT_00748ed4;
                DAT_00757134 = DAT_00757134 * 0x343fd + 0x269ec3;
                int by = (DAT_00757134 >> 16 & 0x7fff) * DAT_00748ed4 * 3 / 0x7fff;
                if (by < (signed char)angle - (signed char)facing[2])
                    facing[2]++;
                else if (by < DAT_00748ed4 * 2)
                    facing[2]--;
            }
        }
        if (kind == 1) {
            if (function == FUN_00561f70)
                height -= DAT_00748ed0;
        } else if (kind == 2)
            height += DAT_00748ecc;
        position->field_4 = (position->field_4 & 0xe000) | height;
    } else if (a) {
        if (layer) {
            height = 0x800;
            position->field_4 = (position->field_4 & 0xe000) | height;
            if (kind == 2)
                height += DAT_00748ecc;
            if (!only_height) {
                facing[2] = 0;
                facing[1] = 0;
            }
        } else if (under == 5) {
            FUN_00549510(x, y, 0, &bridge);
            height = bridge ? ((Class_007372b8 *)bridge)->field_24.field_4 : DAT_0099c8b8[y][x];
            position->field_4 = (position->field_4 & 0xe000) | height;
            if (kind == 2)
                height += DAT_00748ecc;
            if (!only_height) {
                facing[2] = 0;
                facing[1] = 0;
            }
        }
    }
    if (!only_height && kind == 2) {
        const Class_00732688 *vehicle = (const Class_00732688 *)this;
        if (vehicle->field_16c == 0 && vehicle->field_16e == 0)
            facing[2] = 0;
        else
            facing[2] = vehicle->field_175;
    }
    let_go(bridge);
    return height;
}

int Class_007372b8::FUN_005484b0(int a, int b, int c)
{
    for (int i = 0; i < 3; i++)
        if (!field_40[i]) {
            Class_00739ec0 *part = (Class_00739ec0 *)FUN_006f32e0(sizeof(Class_00739ec0));
            if (part)
                part = part->FUN_0055ae50();
            if (!part)
                return 0;
            if (field_40[i])
                field_40[i]->give_up();
            field_40[i] = part;
            if (!field_40[i]->FUN_0055aea0(this))
                return 0;
            field_40[i]->FUN_0049bd80(a, b, c, 0, 1);
            return 1;
        }
    return 0;
}

BYTE Class_007372b8::FUN_005486d0(DWORD footprint, int x, int y)
{
    BYTE sides = 0;
    x = (x & 3) - (footprint >> 30);
    y = (y & 3) - ((footprint >> 28) & 3);
    int bit = 0x8000;
    footprint &= 0xffff;
    for (int row = 0; row < 4; row++)
        for (int i = 0; i < 4; i++) {
            if ((footprint & bit) && (((x + i) & ~3) || ((y + row) & ~3)))
                sides |= side(x + i, y + row);
            bit >>= 1;
        }
    return sides;
}

// Its place, and more
static __forceinline void place_with(const Type_004127b0 &place, const Type_004127b0 &more,
                                     Type_004127b0 *out)
{
    out->copy(place);
    out->add(more);
}

void Class_007372b8::FUN_00549e80(int slot, Type_004127b0 *out)
{
    Type_004127b0 at(0, 0, 0);
    field_14->FUN_005f0030(slot + 24, field_2a, &at);
    place_with(field_24, at, out);
}

void Class_007372b8::FUN_00549ef0(Type_004127b0 *out)
{
    out->field_0 = field_24.field_0;
    out->field_2 = field_24.field_2;
    out->field_4 = field_24.field_4 + field_14->field_17c[0];
}

int Class_007372b8::FUN_00549f20(const Type_004127b0 *from, Type_004127b0 *out)
{
    Type_004127b0 at(0, 0, 0);
    field_14->FUN_005f0030(24, field_2a, &at);
    place_with(field_24, at, out);
    return 0;
}

void Class_007372b8::FUN_00549f90(int slot, Type_004127b0 *out)
{
    Type_004127b0 at(0, 0, 0);
    field_14->FUN_005f0030(slot + 28, field_2a, &at);
    place_with(field_24, at, out);
}

int Class_007372b8::FUN_0054a000(const Type_004127b0 *from, Type_004127b0 *out)
{
    Type_004127b0 at(0, 0, 0);
    field_14->FUN_005f0030(28, field_2a, &at);
    place_with(field_24, at, out);
    return 0;
}

void Class_007372b8::FUN_0054a070(const Type_004127b0 *position, int slot)
{
    Type_004127b0 at(0, 0, 0);
    Class_007367d0 *puffs = (Class_007367d0 *)FUN_00460670(sizeof(Class_007367d0));
    puffs = puffs ? puffs->FUN_00544f50() : 0;
    puffs->FUN_004768f0(field_10[0x24 / 4]);
    puffs->FUN_0054b6f0(FUN_00477df0());
    if (slot == -1)
        FUN_00477800(position, &at);
    else
        FUN_00549f90(slot, &at);
    puffs->FUN_00477700(&at, &field_2a, 1);
    if ((FUN_00404110() & 0xc00101) == 0xc00101 || FUN_0049bd90_s45()) {
        puffs->FUN_00546110();
        puffs->FUN_00545d80(this);
    }
    release(puffs);
}

int Class_007372b8::FUN_0054a160(Class_00732114 *shot, const Type_004127b0 *position, int b,
                                 int amount, int kinds, int *held, int now)
{
    *held = 0;
    if (now && shot->FUN_0049d6b0() == 1)
        field_60 = 0;
    if (shot->FUN_0049d6b0() != 12)
        return Class_007372b8::FUN_0054a1c0(position, b, amount, kinds);
    return 0;
}

int Class_007372b8::FUN_0054a260(int amount)
{
    return Class_007372b8::FUN_0054a1c0(&field_24, 0, amount, 4);
}

// A mask's bits' values in a table joined, from bit 15 down
static __forceinline void join(const unsigned __int64 *table, unsigned bits,
                               unsigned __int64 *joined)
{
    unsigned bit = 0x8000;
    *joined = 0;
    for (int i = 0; i < 16; i++, bit >>= 1)
        if (bits & bit)
            *joined |= table[i];
}

// Four rows of four bits put at the middle of eight of eight
static __forceinline void spread(unsigned bits, unsigned __int64 *rows)
{
    *rows = 0;
    for (int at = 9; at < 41; at += 8) {
        *rows |= (unsigned __int64)(bits & 0xf) << at;
        bits >>= 4;
    }
}

extern "C" const unsigned __int64 DAT_00748ee0[16];
extern "C" void __stdcall FUN_0054a280(unsigned bits, unsigned __int64 *joined)
{
    join(DAT_00748ee0, bits, joined);
}

extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows)
{
    spread(bits, rows);
}

// The edges of the bits set in eight rows of eight, from the top left at a
// point: the last column and row of each outside
extern "C" void __stdcall FUN_0054a320(unsigned __int64 bits, int x, int y, RECT *edges)
{
    int left = 6;
    int right = -1;
    int top = 6;
    int bottom = -1;
    for (int row = 0; row < 6; row++)
        for (int column = 0; column < 6; column++)
            if (((unsigned __int64)1 << (45 - row * 8 - column)) & bits) {
                if (column < left)
                    left = column;
                if (column > right)
                    right = column;
                if (row < top)
                    top = row;
                if (row > bottom)
                    bottom = row;
            }
    edges->left = left + x;
    edges->right = right + x + 1;
    edges->top = top + y;
    edges->bottom = bottom + y + 1;
}

int Class_007372b8::FUN_0054a3e0(int a, int b, int c)
{
    return FUN_0054a420(high_byte(field_24.field_0), high_byte(field_24.field_2), field_24.field_4 >> 13,
                        field_2a, a, b, c);
}

// A tile's bits in eight rows of eight, by a footprint's bit: itself and the
// four beside it
extern "C" const unsigned __int64 DAT_00748f60[16];

// Whether a point is beside its footprint, on one of the four sides
int Class_007372b8::FUN_0054a420(int x, int y, int layer, BYTE facing, int a, int b, int c)
{
    if (field_54) {
        if ((size_of(a - x) == 1 && size_of(b - y) == 0 || size_of(a - x) == 0 && size_of(b - y) == 1)
            && c == layer)
            return 1;
        return 0;
    }
    if (c != layer)
        return 0;
    DWORD footprint = field_14->field_1ac[facing >> 6];
    int left = footprint >> 30;
    int top = (footprint >> 28) & 3;
    footprint &= 0xffff;
    int column = a - x + left + 1;
    int row = b - y + top + 1;
    if (column < 0 || column > 5 || row < 0 || row > 5)
        return 0;
    unsigned __int64 around;
    unsigned __int64 under;
    join(DAT_00748f60, footprint, &around);
    spread(footprint, &under);
    if (((unsigned __int64)1 << (45 - row * 8 - column)) & ~under & around)
        return 1;
    return 0;
}

int Class_007372b8::FUN_0054a5c0(const Type_004127b0 *from, int kind, Type_004127b0 *found)
{
    return FUN_0054a660(high_byte(field_24.field_0), high_byte(field_24.field_2), field_24.field_4 >> 13,
                        field_2a, from, kind, -1, -1, -1, -1, found);
}

int Class_007372b8::FUN_0054a610(const Type_004127b0 *from, int kind, int c, int d, int e, int f,
                                 Type_004127b0 *found)
{
    return FUN_0054a660(high_byte(field_24.field_0), high_byte(field_24.field_2), field_24.field_4 >> 13,
                        field_2a, from, kind, c, d, e, f, found);
}

// Whether something of a kind can stand on a tile's ground: 0 on land, 2 on
// water, 1 on either
static __forceinline bool can_stand(int column, int row, int layer, int kind)
{
    if (kind == 0)
        return ((WORD)DAT_0073a890 & 1 << ground(DAT_008dc8a0[row][column], layer)) != 0;
    if (kind == 2)
        return (DAT_0073a894 & 1 << ground(DAT_008dc8a0[row][column], layer)) != 0;
    if (kind == 1)
        return ((WORD)DAT_0073a890 & 1 << ground(DAT_008dc8a0[row][column], layer))
            || (DAT_0073a894 & 1 << ground(DAT_008dc8a0[row][column], layer));
    return false;
}

// About how far a point is from a tile's middle
static __forceinline int far_from(const Type_004127b0 *from, int column, int row)
{
    int down = size_of(from->field_2 - row * 256 - 0x80);
    int across = size_of(from->field_0 - column * 256 - 0x80);
    return across < down ? across / 2 + down : down / 2 + across;
}

#define FOUND(column, row)                                                     \
    {                                                                          \
        any = 1;                                                               \
        nearest = away;                                                         \
        found->field_0 = (WORD)(column);                                       \
        found->field_2 = (WORD)(row);                                          \
        found->field_4 = (WORD)layer;                                          \
    }

// A tile taken if it's the nearest: a free one, or the point's own; or, while
// there's none of those, one something small or passing stands on
#define TRY_TILE(column, row)                                                  \
    if (!(c != -1 && (column) == c && (row) == d) && !(e != -1 && (column) == e && (row) == f)) {   \
        if (can_stand(column, row, layer, kind)) {                                    \
            int what = DAT_008dc8a0[row][column] >> (layer * 3 + 12) & 7;                           \
            if (!what || ((column) == from->tile_x() && (row) == from->tile_y())) {    \
                any = 1;                                                       \
                int away = far_from(from, column, row);                         \
                if (first || away < nearest) {                                  \
                    first = 0;                                                 \
                    FOUND(column, row)                                         \
                }                                                              \
            } else if (first && (what == 2 || what == 1)) {                    \
                any = 1;                                                       \
                int away = far_from(from, column, row);                         \
                if (away < nearest)                                             \
                    FOUND(column, row)                                         \
            }                                                                  \
        }                                                                      \
    }

// The tile beside its footprint nearest to a point, on the four sides, that
// something of a kind can stand on; c and d, e and f two that won't do, or -1
int Class_007372b8::FUN_0054a660(int x, int y, int layer, BYTE facing, const Type_004127b0 *from,
                                 int kind, int c, int d, int e, int f, Type_004127b0 *found)
{
    int nearest = 0x7fffffff;
    int any = 0;
    int first = 1;
    if (field_54) {
        for (int row = y - 1; row <= y + 1; row++)
            for (int column = x - 1; column <= x + 1; column++)
                if (column == x ? row != y : row == y)
                    TRY_TILE(column, row)
        if (any)
            return 1;
        return 0;
    }
    DWORD footprint = field_14->field_1ac[facing >> 6];
    int left = footprint >> 30;
    int top = (footprint >> 28) & 3;
    footprint &= 0xffff;
    unsigned __int64 around;
    unsigned __int64 under;
    join(DAT_00748f60, footprint, &around);
    spread(footprint, &under);
    around &= ~under;
    for (int down = 0; down < 6; down++)
        for (int across = 0; across < 6; across++)
            if (((unsigned __int64)1 << (45 - down * 8 - across)) & around) {
                int column = across + x - left - 1;
                int row = down + y - top - 1;
                TRY_TILE(column, row)
            }
    return any != 0;
}

#define FOUND_FLATTER(column, row)                                             \
    {                                                                          \
        rough = slope;                                                         \
        FOUND(column, row)                                                     \
    }

// How steep the ground is at a tile's corners, those of the footprint as high
// as it is to stand: nothing below 32, and the most of all by the shore
#define SLOPE_AT                                                               \
    int slope = high - low;                                                    \
    if (layer == 0 && (DAT_008dc8a0[row][column] & 15) == 6)                                        \
        slope = 0x7fffffff;                                                    \
    else if (slope < 0x20)                                                     \
        slope = 0;

// The same for one to be built at a height: the flattest first
int Class_007372b8::FUN_0054ad70(int x, int y, int layer, BYTE facing, const Type_004127b0 *from,
                                 int kind, int height, int c, int d, int e, int f,
                                 Type_004127b0 *found)
{
    int rough = 0x7fffffff;
    int nearest = 0x7fffffff;
    RECT edges = { 0, 0, 0, 0 };
    int any = 0;
    int first = 1;
    DWORD footprint = field_14->field_1ac[facing >> 6];
    int left = footprint >> 30;
    int top = (footprint >> 28) & 3;
    footprint &= 0xffff;
    unsigned __int64 around;
    unsigned __int64 under;
    join(DAT_00748f60, footprint, &around);
    spread(footprint, &under);
    around &= ~under;
    FUN_0054a320(under, x - left - 1, y - top - 1, &edges);
    for (int down = 0; down < 6; down++)
        for (int across = 0; across < 6; across++) {
            if (!(((unsigned __int64)1 << (45 - down * 8 - across)) & around))
                continue;
            int column = across - left + x - 1;
            int row = down - top + y - 1;
            if ((c != -1 && column == c && row == d) || (e != -1 && column == e && row == f))
                continue;
            if (!can_stand(column, row, layer, kind))
                continue;
            int low = 0x7fffffff;
            int high = 0x80000000;
            for (int j = row; j <= row + 1; j++)
                for (int i = column; i <= column + 1; i++) {
                    int here;
                    if (i >= edges.left && i <= edges.right && j >= edges.top && j <= edges.bottom)
                        here = height;
                    else
                        here = layer == 0 ? DAT_0099c8b8[j][i] : 0x800;
                    if (here < low)
                        low = here;
                    if (here > high)
                        high = here;
                }
            int what = DAT_008dc8a0[row][column] >> (layer * 3 + 12) & 7;
            if (!what || (column == from->tile_x() && row == from->tile_y())) {
                any = 1;
                SLOPE_AT
                int away = far_from(from, column, row);
                if (first || slope < rough || (slope == rough && away < nearest)) {
                    first = 0;
                    FOUND_FLATTER(column, row)
                }
            } else if (first && (what == 2 || what == 1)) {
                any = 1;
                SLOPE_AT
                int away = far_from(from, column, row);
                if (slope < rough || (slope == rough && away < nearest))
                    FOUND_FLATTER(column, row)
            }
        }
    return any != 0;
}

BYTE Class_007372b8::FUN_0054b2a0(int a, int b, int c)
{
    return FUN_0054b2e0(high_byte(field_24.field_0), high_byte(field_24.field_2), field_24.field_4 >> 13,
                        field_2a, a, b, c);
}

// The way to a point beside its footprint, on one of the four sides, from
// the tile of it that's beside; and from its own tile to any other
BYTE Class_007372b8::FUN_0054b2e0(int x, int y, int layer, BYTE facing, int a, int b, int c)
{
    if (field_54) {
        if (size_of(x - a) == 0)
            return (y < b) - 1 & 0x80;
        if (size_of(y - b) == 0)
            return ((x >= a) - 1 & 0x80) + 0x40;
        return angle_of(x - a, y - b);
    }
    DWORD footprint = field_14->field_1ac[facing >> 6];
    int left = footprint >> 30;
    int top = (footprint >> 28) & 3;
    footprint &= 0xffff;
    int bit = 0x8000;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++) {
            if (footprint & bit) {
                int across = x - left + column;
                int down = y - top + row;
                if (size_of(across - a) == 0 && size_of(down - b) == 1)
                    return (down < b) - 1 & 0x80;
                if (size_of(down - b) == 0 && size_of(across - a) == 1)
                    return ((across >= a) - 1 & 0x80) + 0x40;
            }
            bit >>= 1;
        }
    return angle_of(x - a, y - b);
}

WORD Class_007372b8::FUN_0054b690()
{
    return field_3c;
}

WORD Class_007372b8::FUN_0054b6e0()
{
    return field_58;
}

// Its own in slot 17: no shot's coming
BYTE Class_007372b8::LS_0054b830(Class_0073d150 *object)
{
    return 0;
}

// Lost Souls' code for it is a player's too (Class_00730a1c::LS_0054c0a0)
int Class_007372b8::LS_0054c0a0()
{
    return field_64;
}

void Class_007372b8::FUN_0054b6b0(WORD hp)
{
    field_3c = hp;
}

void Class_007372b8::FUN_0054b6f0(WORD bits)
{
    field_58 = bits;
}

// Two tiles a byte, the even one in the high four bits: 0, or how many 64s
// a value is over 0x180, rounded up
static __forceinline void set_half(int x, int y, BYTE value)
{
    BYTE *half = &DAT_007e00a0[y][x / 2];
    *half = (*half & (0xf << (x % 2 ? 4 : 0))) | (value << (x % 2 ? 0 : 4));
}

void Class_007372b8::FUN_0054be60(int on, int x, int y, int value)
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


// By tile, y first: the ground's height, and by layer the height of what's on
// it
extern "C" WORD DAT_0099c8b8[256][256];
extern "C" WORD DAT_0095c8b8[2][256][256];

// What stands on a tile set, and so high above it
void Class_007372b8::FUN_0054bcf0(int what, int x, int y, int layer, int height)
{
    int shift = layer * 3 + 12;
    DAT_008dc8a0[y][x] = (DAT_008dc8a0[y][x] & ~(7 << shift)) | what << shift;
    if (what) {
        int ground = layer == 0 ? DAT_0099c8b8[y][x] : 0x800;
        DAT_0095c8b8[layer][y][x] = ground + height;
    } else
        DAT_0095c8b8[layer][y][x] = layer == 0 ? DAT_0099c8b8[y][x] : 0x800;
    if (layer == 0 && height > 0x180) {
        if (what) {
            int over = height - 0x180;
            int level = over / 64;
            if (level * 64 < over)
                level++;
            set_half(x, y, (BYTE)level);
        } else
            set_half(x, y, 0);
    }
}

// An area a tile wider on each side, within the level's edges; the last
// column and row in it
static __forceinline void widen(const RECT *area, RECT *wide)
{
    RECT edges = DAT_00767abc->field_8;
    wide->left = area->left > edges.left ? area->left - 1 : edges.left;
    wide->right = area->right < edges.right - 1 ? area->right + 1 : edges.right - 1;
    wide->top = area->top > edges.top ? area->top - 1 : edges.top;
    wide->bottom = area->bottom < edges.bottom - 1 ? area->bottom + 1 : edges.bottom - 1;
}

// Slot 319 called of what stands in an area, on a layer, and has slot 324;
// 1 if there was any
extern "C" int __stdcall FUN_0054b730(const RECT *area, int layer)
{
    Class_007372b8 *object = 0;
    RECT wide;
    widen(area, &wide);
    int bottom = wide.bottom >> 2;
    int top = wide.top >> 2;
    int left = wide.left >> 2;
    int right = wide.right >> 2;
    int found = 0;
    for (int y = top; y <= bottom; y++) {
        int at = y * GRID_WIDTH + left;
        for (int x = left; x <= right; x++, at++) {
            Class_00733c70 *&cell = DAT_009cc8b8[at];
            int i = -1;
            while (List<ByDestructor>::next_live(cell, i)) {
                Class_007372b8 *old = object;
                start(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
                let_go(old);
                if (!object->FUN_0049bd90_s324())
                    continue;
                Type_004127b0 position(object->field_24.field_0, object->field_24.field_2,
                                       object->field_24.field_4);
                if (object->field_54) {
                    int tile_x = position.tile_x();
                    int tile_y = position.tile_y();
                    if (tile_x >= wide.left && tile_x <= wide.right && tile_y >= wide.top
                        && tile_y <= wide.bottom && position.layer() == layer) {
                        object->FUN_00547570();
                        found = 1;
                    }
                } else if (position.layer() == layer) {
                    object->FUN_00547570();
                    found = 1;
                }
            }
        }
    }
    let_go(object);
    return found;
}

// Slot 320 called of all that stands there
extern "C" int __stdcall FUN_0054ba20(const RECT *area, int layer)
{
    Class_007372b8 *object = 0;
    RECT wide;
    widen(area, &wide);
    int bottom = wide.bottom >> 2;
    int top = wide.top >> 2;
    int left = wide.left >> 2;
    int right = wide.right >> 2;
    int found = 0;
    for (int y = top; y <= bottom; y++) {
        int at = y * GRID_WIDTH + left;
        for (int x = left; x <= right; x++, at++) {
            Class_00733c70 *&cell = DAT_009cc8b8[at];
            int i = -1;
            while (List<ByDestructor>::next_live(cell, i)) {
                Class_007372b8 *old = object;
                start(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
                let_go(old);
                Type_004127b0 position(object->field_24.field_0, object->field_24.field_2,
                                       object->field_24.field_4);
                if (object->field_54) {
                    int tile_x = position.tile_x();
                    int tile_y = position.tile_y();
                    if (!(tile_x >= wide.left && tile_x <= wide.right && tile_y >= wide.top
                          && tile_y <= wide.bottom))
                        continue;
                }
                if (position.layer() == layer) {
                    object->FUN_00547a70();
                    found = 1;
                }
            }
        }
    }
    let_go(object);
    return found;
}
