// What a vehicle lays on the ground (the kind 0x801), a part that turns by
// itself (0x802, both src/objects.h) and the shots in flight (src/shot.h):
// how they're made, put on the map, saved and let go of.
#include <windows.h>
#include "shot.h"
#include "building.h"
#include "weapon.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "serial.h"

#pragma inline_depth(255)

// The null reference, in .rdata
extern "C" Class_0073d150 *const DAT_00732110;

// The pools (src/pool.cpp)
extern "C" void __stdcall FUN_00461840(void *object);
extern "C" void __stdcall FUN_0045fe30(void *object);

// A part read and written (src/mapobject.cpp)
extern "C" int __stdcall FUN_00477350(Class_0073d078 *stream, Class_00733b90 **part);
extern "C" int __stdcall FUN_004773e0(Class_0073d078 *stream, Class_00733b90 *part);

// By tile, a bit for each layer that has one of the kind 0x801: 8 and on
extern "C" BYTE DAT_008080a0[256][256];
extern "C" WORD DAT_0099c8b8[256][256];     // the ground's height

// --- the kind 0x802 --------------------------------------------------------------

Class_0073118c *Class_0073118c::FUN_00497880()
{
    FUN_0045dac0();
    set_vftable(this, &vftable);
    field_70 = 21;
    return this;
}

Class_0073118c *Class_0073118c::FUN_004978a0(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0045dba0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073118c::FUN_004978d0(Class_0073d078 *stream)
{
    if (!FUN_0045df00(stream))
        return 0;
    read_value(stream, field_70);
    read_value(stream, field_74);
    read_value(stream, field_78);
    return 1;
}

int Class_0073118c::FUN_00497930(Class_0073d078 *stream)
{
    if (!FUN_0045e070(stream))
        return 0;
    write_value(stream, field_70);
    write_value(stream, field_74);
    write_value(stream, field_78);
    return 1;
}

int Class_0073118c::FUN_004979a0(int entry)
{
    if (!FUN_0045dc30(entry))
        return 0;
    field_74 = field_10[0x4c / 4];
    field_78 = field_10[0x54 / 4];
    return 1;
}

int Class_0073118c::FUN_004979e0(int a)
{
    if (!FUN_0045e7d0(a))
        return 0;
    field_2e += (BYTE)field_78;
    if (--field_70 == 0) {
        FUN_00497a30();
        field_70 = 21;
    }
    return 1;
}

extern "C" WORD DAT_008880a0[GRID_WIDTH * GRID_WIDTH];  // by cell, the players' bits with
                                        // something in it
extern "C" int DAT_0075a158[][64][2];   // a circle's rows, as in src/unitbase.cpp

// What it does to the vehicles and the buildings around it, by its bits: its
// own part's or enemies' told one of six things
void Class_0073118c::FUN_00497a30()
{
    Class_00733b90 *part = FUN_0045e630();
    unsigned bits = field_74;
    WORD own, others, told, enemies, shown, hidden, fourth, fifth;
    if (bits & 1)
        own = part->field_20;
    else
        own = 0;
    if (bits & 2) {
        told = part->field_20;
        others = ~part->field_8->field_30;
    } else {
        others = 0;
        told = 0;
    }
    if (bits & 4)
        enemies = part->field_8->field_48;
    else
        enemies = 0;
    if (bits & 8) {
        shown = part->field_20;
        hidden = ~shown;
    } else {
        shown = 0;
        hidden = 0;
    }
    if (bits & 0x10)
        fourth = part->field_20;
    else
        fourth = 0;
    if (bits & 0x20)
        fifth = part->field_20;
    else
        fifth = 0;
    WORD all = (fifth | fourth | shown | enemies | others | own) & 0x7fff;
    int amount = field_10[0x58 / 4];
    int fourth_amount = field_10[0x5c / 4];
    int fifth_amount = field_10[0x60 / 4];
    int radius = field_10[0x50 / 4];
    const Type_004127b0 *at = &field_58->field_28;
    Type_004127b0 position(at->field_0, at->field_2, at->field_4);
    int x = position.field_0 >> 10;
    int y = position.field_2 >> 10;
    int layer = position.layer();
    const RECT edges = part->FUN_004c82b0()->field_8;
    int left = x - radius < edges.left >> 2 ? edges.left >> 2 : x - radius;
    int right = x + radius < edges.right >> 2 ? x + radius : (edges.right - 1) >> 2;
    int top = y - radius < edges.top >> 2 ? edges.top >> 2 : y - radius;
    int bottom = y + radius < edges.bottom >> 2 ? y + radius : (edges.bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = DAT_0075a158[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            if (DAT_00767f70[layer][row][column] & part->field_8->field_30)
                continue;
            int cell = row * GRID_WIDTH + column;
            if (!(DAT_008880a0[cell] & all))
                continue;
            int i = -1;
            while (List<Inline>::next_live(DAT_009cc8b8[cell], i)) {
                Class_0072b6fc *object =
                    ((Class_00730aec *)DAT_009cc8b8[cell]->field_4[i])->FUN_004775a0();
                if (!object->FUN_00477690())
                    continue;
                WORD player = object->FUN_00477690()->field_8->field_30;
                if (!(player & all))
                    continue;
                Type_004127b0 there(object->field_28.field_0, object->field_28.field_2,
                                    object->field_28.field_4);
                if (there.layer() != layer)
                    continue;
                if (player & own)
                    object->FUN_00547ac0_s313(amount);
                if (player & others)
                    object->FUN_00547ac0_s310(told);
                if (player & enemies)
                    object->FUN_004a7da0_s312();
                if (player & shown)
                    object->FUN_00547ac0_s311(hidden);
                if (player & fourth)
                    object->FUN_00547ac0_s314(fourth_amount);
                if (player & fifth)
                    object->FUN_00547ac0_s315(fifth_amount);
            }
        }
    }
}

// --- the kind 0x801 --------------------------------------------------------------

Class_00731624 *Class_00731624::FUN_00497ec0()
{
    FUN_00546520();
    set_vftable(this, &vftable);
    field_70 = 0;
    field_78 = 0;
    field_74 = 6;
    return this;
}

Class_00731624 *Class_00731624::FUN_00497ef0(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_005465c0();
    if (flags & 1)
        FUN_00461840(this);
    return this;
}

int Class_00731624::FUN_00497f20(Class_0073d078 *stream)
{
    if (!FUN_005469b0(stream))
        return 0;
    if (!FUN_00477350(stream, &field_70))
        return 0;
    read_value(stream, field_74);
    read_value(stream, field_78);
    return 1;
}

int Class_00731624::FUN_00497f80(Class_0073d078 *stream)
{
    if (!FUN_00546ac0(stream))
        return 0;
    if (!FUN_004773e0(stream, field_70))
        return 0;
    write_value(stream, field_74);
    write_value(stream, field_78);
    return 1;
}

void Class_00731624::FUN_00497ff0()
{
    Class_007372b8::FUN_00546bc0();
    int x = field_28.tile_x();
    int y = field_28.tile_y();
    DAT_008080a0[0][y * 256 + x] |= 8 << field_28.layer();
}

int Class_00731624::FUN_00498030(int x, int y, int z, BYTE facing, int a)
{
    FUN_005466c0(x, y, z, facing, a);
    if (field_10[0x50 / 4] == 1)
        FUN_00547e30(&field_28, &field_2e, 1, 0);
    else
        field_28.field_4 = z * 0x2000 + (z == 0 ? DAT_0099c8b8[0][y * 256 + x] : 0x800);
    DAT_008080a0[0][y * 256 + x] |= 8 << z;
    return 1;
}

void Class_00731624::FUN_004980c0(int a)
{
    int x = field_28.tile_x();
    int y = field_28.tile_y();
    DAT_008080a0[0][y * 256 + x] &= ~(8 << field_28.layer());
    FUN_005467b0(a);
}

int Class_00731624::FUN_00498140(const Type_004127b0 *from, Type_004127b0 *out)
{
    out->copy(field_28);
    return 0;
}

// An object destroyed by a part, counted against its player: a vehicle, or a
// building but for the kinds left out (as 0x4109a0 counts them)
static __forceinline void count_destroyed(Class_00733b90 *part, Class_007372b8 *other)
{
    if ((other->FUN_00404110() & 0xc00101) == 0xc00101) {
        int player = other->FUN_00477690()->field_1c;
        part->field_134.field_ac[player]++;
    } else if ((other->FUN_00404110() & 0x10101) == 0x10101) {
        int kind = other->field_10[0x7c / 4];
        if (kind != 0x1b
            && !(((Class_0072c744 *)other)->field_fc == 0x19
                 && (other->field_28.field_4 & ~0x1fff) == 0x2000)
            && kind != 0x16 && kind != 0x17 && kind != 0x14 && kind != 0x15) {
            int player = other->FUN_00477690()->field_1c;
            part->field_134.field_6c[player]++;
        }
    }
}

// Whether an object is at a tile: the one it's on, or one its footprint covers
static __forceinline int is_on(Class_007372b8 *object, int x, int y, int layer)
{
    if (object->field_5c) {
        Type_004127b0 position(&object->field_28);
        return position.tile_x() == x && position.tile_y() == y && position.layer() == layer;
    }
    return object->FUN_005487b0(x, y, layer);
}

// It goes off: the object that's on it hit, and seen by those who see the one or
// the other
static __forceinline void go_off(Class_00731624 *mine, Class_007372b8 *object)
{
    Type_004127b0 position(0, 0, 0);
    mine->FUN_0054b6f0((WORD)object->FUN_00477df0() | mine->FUN_00477df0());
    object->FUN_00477770(0, &position);
    if (object->FUN_0054a1c0(&position, 0, mine->field_10[0x5c / 4], mine->field_10[0x58 / 4]))
        count_destroyed(mine->field_70, object);
    mine->FUN_004778d0(0, 0);
}

int Class_00731624::FUN_00498170(int a)
{
    if (!Class_00730aec::FUN_004776d0(a))
        return 0;
    if (field_74-- <= 0) {
        int y = field_28.tile_y();
        int x = field_28.tile_x();
        int layer = field_28.layer();
        field_74 = 6;
        if (DAT_008dc8a0[y][x] >> (layer * 3 + 12) & 7) {
            Class_00733c70 **cell = &DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
            Class_007372b8 *object = 0;
            int i = -1;
            while (List<ByDeleting>::next_live(*cell, i)) {
                Class_007372b8 *old = object;
                start(object, ((Class_00730aec *)(*cell)->field_4[i])->FUN_004775a0());
                release(old);
                if (object->FUN_00546c50_s302()
                    && (!object->FUN_0049bd90_s45() || object->FUN_0049bd90_s46())
                    && object->FUN_00477690() && field_70->is_enemy(object->FUN_00477690())
                    && is_on(object, x, y, layer)) {
                    int way = object->field_10[0x50 / 4];
                    if ((object->FUN_00404110() & 0x10101) == 0x10101) {
                        go_off(this, object);
                        release(object);
                        return 0;
                    }
                    if (way == 0 || way == 2)
                        break;
                    go_off(this, object);
                    release(object);
                    return 0;
                }
            }
            release(object);
        }
    }
    return 1;
}

void Class_00731624::FUN_004986c0(int a)
{
    if (field_78 & DAT_0078b094 && !(field_60 & DAT_0078b094))
        FUN_00547ac0_s318(0);
    field_78 = field_60;
    field_60 = field_70->field_20;
}

int Class_00731624::FUN_00498700(WORD players)
{
    return (field_78 | field_60) & players;
}

WORD Class_00731624::FUN_00498720()
{
    return field_78 | field_60;
}

void Class_00731624::FUN_00498730(WORD players)
{
    if (DAT_0078b094 & players && !(field_78 & players)) {
        field_60 |= players;
        FUN_00547ac0_s318(1);
        return;
    }
    field_60 |= players;
}

// --- the shots -------------------------------------------------------------------

static __forceinline void destruct_elements(Type_004a5120 *elements, int count)
{
    for (; count--; elements++)
        let_go(elements->field_0);
}

Class_00732114 *Class_00732114::FUN_0049bb80(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_138);
    let_go(field_c0);
    let_go(field_b8);
    set_vftable(&field_94, &Class_00732650::vftable);
    if (field_94.field_4) {
        Type_004a5120 *gone = field_94.field_4;
        for (int count = field_94.field_8; count--; gone++)
            FUN_00497010(&gone->field_0);
        FUN_0071e2bc(field_94.field_4);
        field_94.field_4 = 0;
    }
    set_vftable(&field_94, &Class_0072b394::vftable);
    FUN_0045c320();
    if (flags & 1)
        FUN_0045fe30(this);
    return this;
}

int Class_00732114::FUN_0049bc90(unsigned entry)
{
    if (!FUN_0045c330(entry))
        return 0;
    field_b0.clear();
    clear(field_b8, DAT_00732110);
    field_7c = values()->field_54;
    field_80 = values()->field_58;
    FUN_0049bda0(field_7c);
    field_d4 = values()->field_6c * 0x2000 & 0xffff0000;
    if (!field_d4)
        field_d4 = 0x10000;
    field_d8 = field_d4;
    field_11c = 1;
    field_134 = 1;
    FUN_00477830(0x10);
    if (field_7c == 15)
        FUN_004778a0(1);
    return 1;
}

void Class_00732114::FUN_0049bda0(int kind)
{
    switch (kind) {
    case 2:
        field_78 = &Class_00732114::FUN_0049e540;
        break;
    case 1:
    case 3:
    case 15:
        field_78 = &Class_00732114::FUN_0049e570;
        break;
    case 6:
        if (field_80 == 1)
            field_78 = &Class_00732114::FUN_0049e6c0;
        else
            field_78 = &Class_00732114::FUN_0049f280;
        break;
    case 7:
    case 14:
        field_78 = &Class_00732114::FUN_004a08a0;
        break;
    case 8:
        field_78 = &Class_00732114::FUN_004a1010;
        break;
    case 9:
        field_78 = &Class_00732114::FUN_0049f970;
        break;
    case 17:
        field_78 = &Class_00732114::FUN_004a0090;
        break;
    case 10:
        field_78 = &Class_00732114::FUN_004a0490;
        break;
    case 16:
        field_78 = &Class_00732114::FUN_004a1540;
        break;
    case 12:
    case 13:
        field_78 = &Class_00732114::FUN_004a1710;
        break;
    case 18:
        field_78 = &Class_00732114::FUN_0049e220;
        break;
    default:
        field_78 = &Class_00732114::FUN_004a13e0;
    }
}

void Class_00732114::FUN_0049bea0(int more, int distance, Class_00730aec *unit, BYTE weapon,
                                  BYTE number)
{
    field_88 = number;
    hold(field_c0, unit);
    field_c8 = weapon;
    field_114 = values()->field_84 + more;
    field_118 = values()->field_74 + distance;
    if (field_7c == 6 || field_7c == 9 || field_7c == 10)
        field_118 += field_118 / 2;
    if (field_7c == 1 || field_7c == 2 || field_7c == 3 || field_7c == 15) {
        int ticks = values()->field_70;
        FUN_0045c430(ticks);
        if (ticks > 4)
            field_90 = field_114 / (ticks / 4);
        else
            field_90 = field_114;
        field_8c = 0;
        field_89 = 0;
    } else if (field_7c == 7) {
        if (!values()->field_6c)
            FUN_0045c430(1);
        else {
            field_118 += 0x20;
            FUN_0045c430((unsigned)(field_118 << 8) / values()->field_6c);
        }
    } else if (field_7c == 8)
        FUN_0045c430(1);
    else if (!values()->field_6c)
        FUN_0045c430(1);
    else
        FUN_0045c430((unsigned)((field_118 << 8) / 3 + (field_118 << 8)) / values()->field_6c);
}

void Class_00732114::FUN_0049c060(int a)
{
    if (field_138) {
        field_138->FUN_005461a0();
        clear(field_138, DAT_00732110);
    }
    FUN_005467b0(a);
}

void Class_00732114::FUN_0049c0d0()
{
    clear(field_b8, DAT_00732110);
    clear(field_c0, DAT_00732110);
    clear(field_138, DAT_00732110);
    if (field_94.field_4) {
        destruct_elements(field_94.field_4, field_94.field_8);
        FUN_0071e2bc(field_94.field_4);
        field_94.field_4 = 0;
    }
    field_94.field_8 = field_94.field_c = 0;
    Class_00730aec::FUN_004a7da0();
}

void Class_00732114::FUN_0049cfc0()
{
    field_130 = 1;
}

void Class_00732114::FUN_0049cfd0()
{
    field_130 = 0;
}

int Class_00732114::FUN_0049d400(Class_0073d150 *object, const Type_004127b0 *position, BYTE part,
                                 int a)
{
    field_bc = part;
    field_b0.copy(*position);
    hold(field_b8, object);
    if (a) {
        field_108 = 2;
        return 1;
    }
    field_108 = 1;
    return 1;
}

void Class_00732114::FUN_0049d4a0(const Type_004127b0 *position, const BYTE *angles)
{
    if (field_4 & 4)
        FUN_00477700(position, angles, 3);
}

int Class_00732114::FUN_0049d6b0()
{
    return field_7c;
}

int Class_00732114::FUN_0049e210(int a)
{
    (this->*field_78)();
    return 1;
}

void Class_00732114::FUN_0049e540()
{
    if (--field_70 <= 0)
        FUN_0049d6c0(field_b8, &field_b0);
}

void Class_00732114::FUN_0049e690(Type_004127b0 *out)
{
    out->copy(field_b0);
}

void Class_00732114::FUN_004a1010()
{
    const Type_004127b0 *position = &field_28;
    if (values()->field_78 == 0)
        FUN_0049d8b0(position);
    else
        FUN_0049da90(position);
}

// --- the root's own, which do nothing or little ----------------------------------

int Class_00730aec::FUN_0049bd80(int a, int b, int c, int d, int e)
{
    return 0;
}

int Class_00730aec::FUN_0049bd90()
{
    return 0;
}

void Class_00730aec::FUN_004a4790(const Type_004127b0 *position, const BYTE *directions)
{
    field_28.copy(*position);
    field_2e = directions[0];
    field_2f = directions[1];
    field_30 = directions[2];
}
