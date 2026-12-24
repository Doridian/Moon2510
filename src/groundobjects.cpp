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
#include "buildingkind.h"
#include "objectkind.h"

#pragma inline_depth(255)

// The null reference, in .rdata
static CountedObject *const DAT_00732110 = 0;

// The pools (src/pool.cpp)
extern "C" void __stdcall FUN_00461840(void *object);
extern "C" void __stdcall FUN_0045fe30(void *object);

// A part read and written (src/mapobject.cpp)
extern "C" int __stdcall FUN_00477350(Stream *stream, PlayerPart **part);
extern "C" int __stdcall FUN_004773e0(Stream *stream, PlayerPart *part);

// By tile, a bit for each layer that has one of the kind 0x801: 8 and on
extern "C" BYTE DAT_008080a0[256][256];
extern "C" WORD g_ground_height[256][256];  // the ground's height

// --- the kind 0x802 --------------------------------------------------------------

Class_0073118c *Class_0073118c::construct()
{
    Class_0072f50c::construct();
    set_vftable(this, &vftable);
    field_68 = 21;
    return this;
}

Class_0073118c *Class_0073118c::FUN_004978a0(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_0073118c::FUN_004978d0(Stream *stream)
{
    if (!FUN_0045df00(stream))
        return 0;
    read_value(stream, field_68);
    read_value(stream, field_6c);
    read_value(stream, field_70);
    return 1;
}

int Class_0073118c::FUN_00497930(Stream *stream)
{
    if (!FUN_0045e070(stream))
        return 0;
    write_value(stream, field_68);
    write_value(stream, field_6c);
    write_value(stream, field_70);
    return 1;
}

int Class_0073118c::FUN_004979a0(int entry)
{
    if (!FUN_0045dc30(entry))
        return 0;
    field_6c = entry_values[0x4c / 4];
    field_70 = entry_values[0x54 / 4];
    return 1;
}

int Class_0073118c::FUN_004979e0(int a)
{
    if (!FUN_0045e7d0(a))
        return 0;
    heading += (BYTE)field_70;
    if (--field_68 == 0) {
        FUN_00497a30();
        field_68 = 21;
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
    PlayerPart *part = FUN_0045e630();
    unsigned bits = field_6c;
    WORD own, others, told, enemies, shown, hidden, fourth, fifth;
    if (bits & 1)
        own = part->friends;
    else
        own = 0;
    if (bits & 2) {
        told = part->friends;
        others = ~part->player->player_bit;
    } else {
        others = 0;
        told = 0;
    }
    if (bits & 4)
        enemies = part->player->field_48;
    else
        enemies = 0;
    if (bits & 8) {
        shown = part->friends;
        hidden = ~shown;
    } else {
        shown = 0;
        hidden = 0;
    }
    if (bits & 0x10)
        fourth = part->friends;
    else
        fourth = 0;
    if (bits & 0x20)
        fifth = part->friends;
    else
        fifth = 0;
    WORD all = (fifth | fourth | shown | enemies | others | own) & 0x7fff;
    int amount = entry_values[0x58 / 4];
    int fourth_amount = entry_values[0x5c / 4];
    int fifth_amount = entry_values[0x60 / 4];
    int radius = entry_values[0x50 / 4];
    const Position *at = &mounted_on->position;
    Position position(at->x, at->y, at->z);
    int x = position.x >> 10;
    int y = position.y >> 10;
    int layer = position.layer();
    const RECT edges = part->get_level()->edges;
    int left = x - radius < edges.left >> 2 ? edges.left >> 2 : x - radius;
    int right = x + radius < edges.right >> 2 ? x + radius : (edges.right - 1) >> 2;
    int top = y - radius < edges.top >> 2 ? edges.top >> 2 : y - radius;
    int bottom = y + radius < edges.bottom >> 2 ? y + radius : (edges.bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = DAT_0075a158[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            if (DAT_00767f70[layer][row][column] & part->player->player_bit)
                continue;
            int cell = row * GRID_WIDTH + column;
            if (!(DAT_008880a0[cell] & all))
                continue;
            int i = -1;
            while (List<Inline>::next_live(g_cells[cell], i)) {
                CActive *object =
                    ((MapObject *)g_cells[cell]->elements[i])->vehicle();
                if (!object->player_part())
                    continue;
                WORD player = object->player_part()->player->player_bit;
                if (!(player & all))
                    continue;
                Position there(object->position.x, object->position.y,
                               object->position.z);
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

Mine *Mine::construct()
{
    PlacedObject::construct();
    set_vftable(this, &vftable);
    field_68 = 0;
    field_70 = 0;
    field_6c = 6;
    return this;
}

Mine *Mine::FUN_00497ef0(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        FUN_00461840(this);
    return this;
}

int Mine::FUN_00497f20(Stream *stream)
{
    if (!FUN_005469b0(stream))
        return 0;
    if (!FUN_00477350(stream, &field_68))
        return 0;
    read_value(stream, field_6c);
    read_value(stream, field_70);
    return 1;
}

int Mine::FUN_00497f80(Stream *stream)
{
    if (!FUN_00546ac0(stream))
        return 0;
    if (!FUN_004773e0(stream, field_68))
        return 0;
    write_value(stream, field_6c);
    write_value(stream, field_70);
    return 1;
}

void Mine::FUN_00497ff0()
{
    PlacedObject::FUN_00546bc0();
    int x = position.tile_x();
    int y = position.tile_y();
    DAT_008080a0[0][y * 256 + x] |= 8 << position.layer();
}

int Mine::FUN_00498030(int x, int y, int z, BYTE facing, int a)
{
    FUN_005466c0(x, y, z, facing, a);
    if (entry_values[0x50 / 4] == 1)
        settle_on_ground(&position, &heading, 1, 0);
    else
        position.z = z * 0x2000 + (z == 0 ? g_ground_height[0][y * 256 + x] : 0x800);
    DAT_008080a0[0][y * 256 + x] |= 8 << z;
    return 1;
}

void Mine::FUN_004980c0(int a)
{
    int x = position.tile_x();
    int y = position.tile_y();
    DAT_008080a0[0][y * 256 + x] &= ~(8 << position.layer());
    FUN_005467b0(a);
}

int Mine::FUN_00498140(const Position *from, Position *out)
{
    out->copy(position);
    return 0;
}

// An object destroyed by a part, counted against its player: a vehicle, or a
// building but for the kinds left out (as 0x4109a0 counts them)
static __forceinline void count_destroyed(PlayerPart *part, PlacedObject *other)
{
    if ((other->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE) {
        int player = other->player_part()->player_number;
        part->statistics.field_ac[player]++;
    } else if ((other->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
        int kind = other->entry_values[0x7c / 4];
        if (kind != 0x1b
            && !(((Building *)other)->building_kind == BUILDING_TUNNEL_ENTRANCE
                 && (other->position.z & 0xe000) == 0x2000)
            && kind != 0x16 && kind != 0x17 && kind != 0x14 && kind != 0x15) {
            int player = other->player_part()->player_number;
            part->statistics.field_6c[player]++;
        }
    }
}

// Whether an object is at a tile: the one it's on, or one its footprint covers
static __forceinline int is_on(PlacedObject *object, int x, int y, int layer)
{
    if (object->field_54) {
        Position position(&object->position);
        return position.tile_x() == x && position.tile_y() == y && position.layer() == layer;
    }
    return object->FUN_005487b0(x, y, layer);
}

// It goes off: the object that's on it hit, and seen by those who see the one or
// the other
static __forceinline void go_off(Mine *mine, PlacedObject *object)
{
    Position position(0, 0, 0);
    mine->set_seen_by((WORD)object->FUN_00477df0() | mine->FUN_00477df0());
    object->FUN_00477770(0, &position);
    if (object->FUN_0054a1c0(&position, 0, mine->entry_values[0x5c / 4], mine->entry_values[0x58 / 4]))
        count_destroyed(mine->field_68, object);
    mine->FUN_004778d0(0, 0);
}

int Mine::FUN_00498170(int a)
{
    if (!MapObject::FUN_004776d0(a))
        return 0;
    if (field_6c-- <= 0) {
        int y = position.tile_y();
        int x = position.tile_x();
        int layer = position.layer();
        field_6c = 6;
        if (g_tiles[y][x] >> (layer * 3 + 12) & 7) {
            CellArray **cell = &g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
            PlacedObject *object = 0;
            int i = -1;
            while (List<ByDeleting>::next_live(*cell, i)) {
                PlacedObject *old = object;
                start(object, ((MapObject *)(*cell)->elements[i])->vehicle());
                release(old);
                if (object->FUN_00546c50_s302()
                    && (!object->FUN_0049bd90_s45() || object->FUN_0049bd90_s46())
                    && object->player_part() && field_68->is_enemy(object->player_part())
                    && is_on(object, x, y, layer)) {
                    int way = object->entry_values[0x50 / 4];
                    if ((object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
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

void Mine::FUN_004986c0(int a)
{
    if (field_70 & DAT_0078b094 && !(seen_by & DAT_0078b094))
        FUN_00547ac0_s318(0);
    field_70 = seen_by;
    seen_by = field_68->field_22 | field_68->friends;
}

int Mine::FUN_00498700(WORD players)
{
    return (field_70 | seen_by) & players;
}

WORD Mine::FUN_00498720()
{
    return field_70 | seen_by;
}

void Mine::FUN_00498730(WORD players)
{
    if (DAT_0078b094 & players && !(field_70 & players)) {
        seen_by |= players;
        FUN_00547ac0_s318(1);
        return;
    }
    seen_by |= players;
}

// --- the shots -------------------------------------------------------------------

static __forceinline void destruct_elements(ObjectDistance *elements, int count)
{
    for (; count; count--, elements++)
        let_go(elements->field_0);
}

Shot *Shot::FUN_0049bb80(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_130);
    let_go(field_b8);
    let_go(target);
    set_vftable(&field_8c, &Class_00732650::vftable);
    if (field_8c.elements) {
        ObjectDistance *gone = field_8c.elements;
        for (int count = field_8c.count; count; count--, gone++)
            FUN_00497010(&gone->field_0);
        deallocate(field_8c.elements);
        field_8c.elements = 0;
    }
    set_vftable(&field_8c, &ArrayRoot::vftable);
    destruct();
    if (flags & 1)
        FUN_0045fe30(this);
    return this;
}

int Shot::FUN_0049bc90(unsigned entry)
{
    if (!FUN_0045c330(entry))
        return 0;
    target_position.clear();
    clear(target, DAT_00732110);
    shot_kind = values()->field_54;
    field_78 = values()->field_58;
    FUN_0049bda0(shot_kind);
    field_cc = values()->field_6c * 0x2000 & 0xffff0000;
    if (!field_cc)
        field_cc = 0x10000;
    field_d0 = field_cc;
    field_114 = 1;
    field_12c = 1;
    set_flags(0x10);
    if (shot_kind == 15)
        set_timed_flags(1);
    return 1;
}

void Shot::FUN_0049bda0(int kind)
{
    switch (kind) {
    case 2:
        field_70 = &Shot::FUN_0049e540;
        break;
    case 1:
    case 3:
    case 15:
        field_70 = &Shot::FUN_0049e570;
        break;
    case 6:
        if (field_78 == 1)
            field_70 = &Shot::FUN_0049e6c0;
        else
            field_70 = &Shot::FUN_0049f280;
        break;
    case 7:
    case 14:
        field_70 = &Shot::FUN_004a08a0;
        break;
    case 8:
    case 17:
        field_70 = &Shot::FUN_004a1010;
        break;
    case 9:
        field_70 = &Shot::FUN_0049f970;
        break;
    case 18:
        field_70 = &Shot::FUN_004a0090;
        break;
    case 10:
        field_70 = &Shot::FUN_004a0490;
        break;
    case 16:
        field_70 = &Shot::FUN_004a1540;
        break;
    case 12:
    case 13:
        field_70 = &Shot::FUN_004a1710;
        break;
    case 19:
        field_70 = &Shot::spread_blast;
        break;
    default:
        field_70 = &Shot::FUN_004a13e0;
    }
}

void Shot::FUN_0049bea0(int more, int distance, MapObject *unit, BYTE weapon,
                        BYTE number)
{
    field_80 = number;
    hold(field_b8, unit);
    field_c0 = weapon;
    field_10c = values()->field_84 + more;
    field_110 = values()->field_74 + distance;
    if (shot_kind == 6 || shot_kind == 9 || shot_kind == 10)
        field_110 += field_110 / 2;
    if (shot_kind == 1 || shot_kind == 2 || shot_kind == 3 || shot_kind == 15) {
        int ticks = values()->field_70;
        FUN_0045c430(ticks);
        if (ticks > 4)
            field_88 = field_10c / (ticks / 4);
        else
            field_88 = field_10c;
        field_84 = 0;
        field_81 = 0;
    } else if (shot_kind == 7) {
        if (!values()->field_6c)
            FUN_0045c430(1);
        else {
            field_110 += 0x20;
            FUN_0045c430((unsigned)(field_110 << 8) / values()->field_6c);
        }
    } else if (shot_kind == 8 || shot_kind == 17)
        FUN_0045c430(1);
    else if (!values()->field_6c)
        FUN_0045c430(1);
    else
        FUN_0045c430((unsigned)((field_110 << 8) / 3 + (field_110 << 8)) / values()->field_6c);
}

void Shot::FUN_0049c060(int a)
{
    if (field_130) {
        field_130->FUN_005461a0();
        clear(field_130, DAT_00732110);
    }
    FUN_005467b0(a);
}

void Shot::FUN_0049c0d0()
{
    clear(target, DAT_00732110);
    clear(field_b8, DAT_00732110);
    clear(field_130, DAT_00732110);
    if (field_8c.elements) {
        destruct_elements(field_8c.elements, field_8c.count);
        deallocate(field_8c.elements);
        field_8c.elements = 0;
    }
    field_8c.count = field_8c.room = 0;
    MapObject::FUN_004a7da0();
}

void Shot::FUN_0049cfc0()
{
    field_128 = 1;
}

void Shot::FUN_0049cfd0()
{
    field_128 = 0;
}

int Shot::FUN_0049d400(CountedObject *object, const Position *position, BYTE part,
                       int a)
{
    field_b4 = part;
    target_position.copy(*position);
    hold(target, object);
    if (a) {
        field_100 = 2;
        return 1;
    }
    field_100 = 1;
    return 1;
}

void Shot::FUN_0049d4a0(const Position *position, const BYTE *angles)
{
    if (flags & 4)
        place_at(position, angles, 3);
}

int Shot::FUN_0049d6b0()
{
    return shot_kind;
}

int Shot::FUN_0049e210(int a)
{
    (this->*field_70)();
    return 1;
}

void Shot::FUN_0049e540()
{
    if (--ticks_left <= 0)
        FUN_0049d6c0(target, &target_position);
}

void Shot::FUN_0049e690(Position *out)
{
    out->copy(target_position);
}

void Shot::FUN_004a1010()
{
    const Position *position = &this->position;
    if (values()->field_78 == 0)
        FUN_0049d8b0(position);
    else
        hit_in_reach(position);
}

// --- the root's own, which do nothing or little ----------------------------------

int MapObject::FUN_0049bd80(int a, int b, int c, int d, int e)
{
    return 0;
}

int MapObject::FUN_0049bd90()
{
    return 0;
}

void MapObject::FUN_004a4790(const Position *position, const BYTE *directions)
{
    this->position.copy(*position);
    heading = directions[0];
    field_2b = directions[1];
    field_2c = directions[2];
}
