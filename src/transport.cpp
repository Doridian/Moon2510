// The transports (src/transport.h): their base, those between buildings,
// BuildingTransport, and the one between a player's base and its mission.
#include <windows.h>
#include "transport.h"
#include "command.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "serial.h"
#include "vehicle.h"
#include "level.h"
#include "mapfind.h"
#include "interface.h"
#include "port.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "objectkind.h"

// The null references, in .rdata: each class has its own
static CountedObject *const DAT_00738d78 = 0;
static CountedObject *const DAT_00739338 = 0;
static CountedObject *const DAT_007398ec = 0;

// The sines and cosines, by 256ths of a turn
extern "C" float g_cosines[256];
extern "C" float g_sines[256];

// What the values a thing is drawn with are at first (src/objects.cpp)
extern "C" const Class_0072eaac::Values DAT_0072e9e0;

// By tile, y first: the ground's height, and what is on it (bits 12 to 14 on
// the surface)
extern "C" WORD g_ground_height[256][256];
extern "C" DWORD g_tiles[256][256];

static __forceinline float cosine(BYTE angle) { return g_cosines[angle]; }
static __forceinline float sine(BYTE angle) { return g_sines[angle]; }

// The nearest whole number, by the FPU (the original's code has it inline)
static __forceinline void nearest(float value, int *at)
{
#ifdef PORT
    *at = (int)lrintf(value);
#else
    __asm {
        fld value
        mov eax, at
        fistp dword ptr [eax]
    }
#endif
}

// Whether the program that saved the game was at least this version
// (src/setup.cpp)
extern "C" int __stdcall save_is_at_least(int major, int minor);

// Whether a building of kind 0x1b can stand
extern "C" int __stdcall FUN_0043fc90(int what, int x, int y, int layer,
                                      const Position *position, const RECT *edges, int a, int b);

static __forceinline PuffSource *new_trail()
{
    PuffSource *trail = (PuffSource *)allocate_effect(sizeof(PuffSource));
    return trail ? trail->construct() : 0;
}

// --- 0x7387c8: their base ---------------------------------------------------

Class_007387c8 *Class_007387c8::construct()
{
    CActive::construct();
    field_f4.x = 0;
    field_f4.y = 0;
    field_f4.z = 0;
    field_fa.heading = 0;
    field_fa.field_1 = 0;
    field_fa.field_2 = 0;
    field_105 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_007387c8 *Class_007387c8::FUN_00553f50(unsigned flags)
{
    set_vftable(this, &vftable);
    CActive::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void Class_007387c8::destruct()
{
    set_vftable(this, &vftable);
    CActive::destruct();
}

int Class_007387c8::FUN_00553f90(Stream *stream)
{
    if (!FUN_0040c7b0(stream))
        return 0;
    if (!field_f4.read(stream))
        stream->status = STATUS_MISUSE;
    if (!field_fa.read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, field_100);
    read_value(stream, field_104);
    read_value(stream, field_105);
    return 1;
}

int Class_007387c8::FUN_00554020(Stream *stream)
{
    if (!FUN_0040cba0(stream))
        return 0;
    if (!field_f4.write(stream))
        stream->status = STATUS_MISUSE;
    if (!field_fa.write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, field_100);
    write_value(stream, field_104);
    write_value(stream, field_105);
    return 1;
}

void Class_007387c8::FUN_005540c0()
{
    FUN_0040cf00();
    if (flags & 4) {
        int y = position.tile_y();
        int x = position.tile_x();
        DAT_007e80a0[y][x] |= 0x8000;
    }
}

int Class_007387c8::FUN_00554100(unsigned entry)
{
    if (!FUN_0040c020(entry))
        return 0;
    field_104 = (BYTE)entry_values[0x80 / 4];
    set_flags(0x10);
    return 1;
}

void Class_007387c8::FUN_00554140(int a)
{
    if (flags & 4) {
        int y = position.tile_y();
        int x = position.tile_x();
        DAT_007e80a0[y][x] &= 0x7fff;
    }
    FUN_0040d610(a);
}

void Class_007387c8::FUN_00554180(Class_0072eaac *values)
{
    values->field_4 = DAT_0072e9e0;
}

BYTE Class_007387c8::FUN_005541a0()
{
    return field_105;
}

void Class_007387c8::FUN_005541b0()
{
    FUN_0054a1c0(&position, 0, 0x7fff, 3);
}

void Class_007387c8::FUN_005541d0(const Position *position, const BYTE *angles)
{
    int from_x = this->position.tile_x();
    int to_x = position->tile_x();
    int from_y = this->position.tile_y();
    int to_y = position->tile_y();
    if (from_x != to_x || from_y != to_y) {
        DAT_007e80a0[from_y][from_x] &= 0x7fff;
        DAT_007e80a0[to_y][to_x] |= 0x8000;
    }
    place_at(position, angles, 3);
}

void Class_007387c8::FUN_00554250(const Position *position, const BYTE *angles)
{
    place_at(position, angles, 1);
    int y = position->tile_y();
    int x = position->tile_x();
    DAT_007e80a0[y][x] |= 0x8000;
    FUN_0054c020();
    field_100 = entry_values[0x7c / 4];
}

void Class_007387c8::FUN_005542b0(const Position *position, const BYTE *angles)
{
    field_f4.copy(*position);
    field_fa.heading = angles[0];
    field_fa.field_1 = angles[1];
    field_fa.field_2 = angles[2];
}

int Class_007387c8::FUN_00554300()
{
    fade();
    if (position.z - field_100 <= field_f4.z) {
        move(Position(position.x, position.y, field_f4.z));
        return 0;
    }
    move(Position(position.x, position.y, position.z - field_100));
    return 1;
}

void Class_007387c8::FUN_005543b0()
{
    field_100 = entry_values[0x7c / 4];
    int z = field_f4.z + 0x1000;
    if (z >= 0x1f00) {
        field_f4.z = 0x1f00;
        return;
    }
    field_f4.z = z;
}

int Class_007387c8::FUN_005543f0()
{
    Position position(0, 0, 0);
    fade();
    if (!(field_104 & 2)) {
        if (this->position.z + field_100 >= field_f4.z) {
            position.x = this->position.x;
            position.y = this->position.y;
            position.z = field_f4.z;
            FUN_005541d0(&position, &heading);
            return 0;
        }
        position.x = this->position.x;
        position.y = this->position.y;
        position.z = field_100 + this->position.z;
        FUN_005541d0(&position, &heading);
        return 1;
    }
    RECT edges = player_part()->get_level()->edges;
    int x;
    int y;
    nearest(sine(heading) * (field_100 / 2), &x);
    nearest(cosine(heading) * -(field_100 / 2), &y);
    position.x = x + this->position.x;
    position.y = y + this->position.y;
    position.z = field_100 + this->position.z;
    x = position.tile_x();
    y = position.tile_y();
    if (position.z < field_f4.z && x >= edges.left && x < edges.right
        && y >= edges.top && y < edges.bottom) {
        FUN_005541d0(&position, &heading);
        return 1;
    }
    return 0;
}

// The second animation's frame 8 on the ground and 0x18 in flight; the
// third's one further, up to its half on the way down and all of it up
void Class_007387c8::FUN_005545e0(int way)
{
    if (field_104 & 1) {
        if (way == 0) {
            field_105 += 12;
            set_frame(1, 8);
        } else {
            field_105 += 22;
            set_frame(1, 24);
        }
    } else if (field_104 & 2) {
        if (way > 0) {
            int frame = animation_frames[2];
            if (frame < mesh->frames(2) - 1)
                set_frame(2, frame + 1);
        } else {
            int frame = animation_frames[2];
            if (frame < mesh->frames(2) / 2)
                set_frame(2, frame + 1);
        }
    }
}

// --- 0x73933c: between buildings --------------------------------------------

Class_0073933c *Class_0073933c::construct()
{
    Class_007387c8::construct();
    field_110 = 0;
    field_118 = 0;
    field_108 = 0;
    field_114 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_0073933c *Class_0073933c::FUN_00556340(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_118);
    let_go(field_110);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Class_0073933c::FUN_005563d0(Stream *stream)
{
    if (!FUN_00553f90(stream))
        return 0;
    read_value(stream, field_108);
    read_value(stream, field_10c);
    let_go(field_110);
    field_110 = 0;
    stream->read_object((CountedObject **)&field_110);
    read_value(stream, field_114);
    let_go(field_118);
    field_118 = 0;
    stream->read_object((CountedObject **)&field_118);
    return 1;
}

int Class_0073933c::FUN_005564b0(Stream *stream)
{
    if (!FUN_00554020(stream))
        return 0;
    write_value(stream, field_108);
    write_value(stream, field_10c);
    stream->write_object(field_110);
    write_value(stream, field_114);
    stream->write_object(field_118);
    return 1;
}

void Class_0073933c::FUN_00556540(int a)
{
    if (field_118) {
        field_118->FUN_005461a0();
        clear(field_118, DAT_00739338);
    }
    FUN_00554140(a);
}

void Class_0073933c::FUN_005565b0()
{
    clear(field_110, DAT_00739338);
    clear(field_118, DAT_00739338);
    FUN_0040c3d0();
}

void Class_0073933c::FUN_00556640()
{
    player_part()->FUN_004ce260(this);
    FUN_0040d6e0();
}

void Class_0073933c::FUN_00556660(const Position *position, const BYTE *angles)
{
    if (field_118)
        field_118->FUN_00545fb0(position, 0);
    Class_007387c8::FUN_005541d0(position, angles);
}

int Class_0073933c::FUN_00556690(int a)
{
    if (++animation_frames[0] == mesh->frames(0))
        animation_frames[0] = 0;
    FUN_0040e6e0();
    int entry;
    switch (field_108) {
    case 1:
    case 4:
        FUN_005545e0(-1);
        if (!(field_110->flags & 2)) {
            FUN_005543b0();
            field_108 = field_108 == 1 ? 2 : 5;
            return 1;
        }
        if (FUN_00554300())
            return 1;
        if (field_108 == 1) {
            field_10c = 100;
            field_108 = 6;
            return 1;
        }
        if (entry_values[0x84 / 4] == 1)
            field_10c = 100;
        else if (entry_values[0x84 / 4] == 3)
            field_10c = 40;
        else
            field_10c = 0;
        field_108 = 7;
        return 1;
    case 6:
    case 7:
        FUN_005545e0(0);
        if (field_10c <= 0) {
            int ready;
            if (field_108 == 6)
                ready = field_110->FUN_00423aa0();
            else if (entry_values[0x84 / 4] == 1)
                ready = field_110->FUN_00423aa0();
            else
                ready = field_110->FUN_00423ab0();
            if (ready) {
                if (field_108 == 6) {
                    field_114 = field_110->FUN_00423bc0();
                } else if (entry_values[0x84 / 4] == 1) {
                    field_110->FUN_00423f10(field_114);
                    field_114 = 0;
                } else if (entry_values[0x84 / 4] == 3) {
                    Held<MapObject> object = field_110->FUN_00423e10(&field_114);
                    if (object.object)
                        FUN_00630160_s34(object.object, 0);
                } else {
                    field_114 = field_110->FUN_00423ed0();
                }
                FUN_005543b0();
                if (field_108 == 6) {
                    field_108 = 2;
                    return 1;
                }
                field_108 = entry_values[0x84 / 4] == 4 ? 10 : 5;
                return 1;
            }
            field_10c = 1;
            return 1;
        }
        --field_10c;
        if (!(field_110->flags & 2)) {
            FUN_005543b0();
            field_108 = field_108 == 6 ? 2 : 5;
        }
        return 1;
    case 2:
    case 5:
        FUN_005545e0(1);
        if (FUN_005543f0())
            return 1;
        if (field_108 == 2) {
            int loaded = field_114 > 0;
            player_part()->FUN_004ce240(this, field_110, loaded);
            clear(field_110, DAT_00739338);
            FUN_00476a20(2);
            return 0;
        }
        entry = entry_values[0x84 / 4];
        if (entry == 1) {
            player_part()->FUN_004ce280(this);
            clear(field_110, DAT_00739338);
        } else {
            player_part()->FUN_004ce2a0(this);
            clear(field_110, DAT_00739338);
        }
        FUN_00476a20(0);
        return 0;
    case 3:
        if (field_10c-- > 0)
            return 0;
        break;
    case 9: {
        int frame = animation_frames[2] + 1;
        set_frame(2, frame);
        if (frame >= (int)entry_values[0x88 / 4]) {
            field_10c = 100;
            field_108 = 7;
        }
        return 1;
    }
    case 10:
        if (animation_frames[2] < mesh->frames(2) - 1) {
            set_frame(2, animation_frames[2] + 1);
            return 1;
        }
        set_frame(2, 0);
        player_part()->FUN_004ce2a0(this);
        clear(field_110, DAT_00739338);
        FUN_00476a20(0);
        return 0;
    }
    return 1;
}

void Class_0073933c::FUN_00556bb0(Building *building)
{
    hold(field_110, building);
    Position position(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    int direction;
    if (entry_values[0x84 / 4] == 1)
        building->FUN_00423b40(&position, &direction);
    else
        building->FUN_00423d90(&position, &direction);
    angles[0] = (BYTE)direction;
    FUN_005542b0(&position, angles);
    if (entry_values[0x84 / 4] != 4) {
        int z = position.z + 0x1000;
        position.z = 0x1f00;
        if (z < 0x1f00)
            position.z = z;
    }
    FUN_00554250(&position, angles);
    switch (field_110->building_kind) {
    case BUILDING_RESOURCE_TRANSPORT_BASE:
    case BUILDING_MINE_TRANSPORT_LC:
        field_108 = 1;
        break;
    default:
        if (entry_values[0x84 / 4] == 4) {
            set_frame(2, 1);
            field_108 = 9;
        } else {
            field_108 = 4;
        }
    }
}

void Class_0073933c::FUN_00556d00(int ticks)
{
    field_108 = 3;
    field_10c = ticks;
}

void Class_0073933c::FUN_00556d20(Building *building)
{
    Position position(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    field_114 = building->FUN_00423ed0();
    int direction;
    building->FUN_00423d90(&position, &direction);
    angles[0] = (BYTE)direction;
    FUN_005542b0(&position, angles);
    FUN_00554250(&position, angles);
    FUN_005543b0();
    if (entry_values[0x24 / 4] != -1) {
        PuffSource *trail = new_trail();
        let_go(field_118);
        field_118 = trail;
        field_118->make_from_entry(entry_values[0x24 / 4]);
        field_118->FUN_00546100();
        PuffSource *held = field_118;
        held->set_seen_by(FUN_00477df0());
        field_118->place_at(&this->position, &heading, 1);
        field_118->FUN_005460f0();
        field_118->FUN_00545d80(this);
    }
    field_108 = 8;
}

void Class_0073933c::FUN_00556e60()
{
    field_108 = 5;
}

// --- 0x738d7c: with a building ----------------------------------------------

BuildingTransport *BuildingTransport::construct()
{
    Class_007387c8::construct();
    transported_building = 0;
    field_118 = 0;
    field_11c = 0;
    field_120 = 0;
    building_to_place = 0;
    field_108 = 0;
    field_110 = 0;
    field_128 = 0;
    field_12c = 0;
    set_vftable(this, &vftable);
    return this;
}

BuildingTransport *BuildingTransport::FUN_00554730(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(building_to_place);
    let_go(field_120);
    let_go(field_11c);
    let_go(field_118);
    let_go(transported_building);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// A held object read: the old one let go of first
template <class T>
static __forceinline void read_held(Stream *stream, T *&slot)
{
    let_go(slot);
    slot = 0;
    stream->read_object((CountedObject **)&slot);
}

int BuildingTransport::FUN_00554840(Stream *stream)
{
    if (!FUN_00553f90(stream))
        return 0;
    read_value(stream, field_108);
    read_value(stream, field_10c);
    read_value(stream, field_110);
    read_held(stream, transported_building);
    read_held(stream, field_118);
    read_held(stream, field_11c);
    read_held(stream, field_120);
    read_held(stream, building_to_place);
    read_value(stream, field_128);
    read_value(stream, field_12c);
    read_value(stream, field_130);
    read_value(stream, field_134);
    read_value(stream, field_138);
    read_value(stream, field_13c);
    read_value(stream, field_140);
    read_value(stream, field_144);
    read_value(stream, field_148);
    return 1;
}

int BuildingTransport::FUN_00554a90(Stream *stream)
{
    if (!FUN_00554020(stream))
        return 0;
    write_value(stream, field_108);
    write_value(stream, field_10c);
    write_value(stream, field_110);
    stream->write_object(transported_building);
    stream->write_object(field_118);
    stream->write_object(field_11c);
    stream->write_object(field_120);
    stream->write_object(building_to_place);
    write_value(stream, field_128);
    write_value(stream, field_12c);
    write_value(stream, field_130);
    write_value(stream, field_134);
    write_value(stream, field_138);
    write_value(stream, field_13c);
    write_value(stream, field_140);
    write_value(stream, field_144);
    write_value(stream, field_148);
    return 1;
}

void BuildingTransport::FUN_00554c30()
{
    clear(transported_building, DAT_00738d78);
    clear(field_118, DAT_00738d78);
    clear(field_11c, DAT_00738d78);
    clear(field_120, DAT_00738d78);
    clear(building_to_place, DAT_00738d78);
    FUN_0040c3d0();
}

void BuildingTransport::FUN_00554d60()
{
    if (field_120) {
        field_120->FUN_00417250();
        clear(field_120, DAT_00738d78);
    }
    player_part()->FUN_004ce260(this);
    if (field_110) {
        if (building_to_place) {
            if (building_to_place->entry_values[0x7c / 4] != 0x1b)
                told_ai();
            told(0);
        } else if (transported_building && field_10c == 2)
            told_taken(0);
        if (transported_building && field_10c != 2)
            transported_building->FUN_0041eae0(field_130, field_134);
        if (field_108 == 3 && field_10c == 2 && has_load())
            transported_building->LS_00435370();
        clear(transported_building, DAT_00738d78);
        if (building_to_place && (building_to_place->flags & 2))
            building_to_place->FUN_0041a7a0(field_12c);
        clear(building_to_place, DAT_00738d78);
        if (field_118)
            field_118->drop_light(DAT_00738d78);
        if (field_11c)
            field_11c->drop_light(DAT_00738d78);
        if (field_118)
            field_118->leave(field_11c, field_12c, transported_building, DAT_00738d78);
        else if (field_11c)
            field_11c->leave(0, field_12c, transported_building, DAT_00738d78);
        clear(field_118, DAT_00738d78);
        clear(field_11c, DAT_00738d78);
    }
    FUN_0040d6e0();
}

// Whether an object is off the map
static __forceinline BYTE gone(const CountedObject *object)
{
    return (BYTE)~(object->flags >> 1) & 1;
}

// field_108
enum BuildingTransportState {
    BUILDING_TRANSPORT_LOWERS = 1,      // down to the place, with a new building or for one
    BUILDING_TRANSPORT_THERE = 2,
    BUILDING_TRANSPORT_LEAVES = 3       // up, with the building if it takes it away
};

// field_10c, if a building ordered it
enum BuildingTransportOrder {
    ORDER_REPLACE = 1,                  // brings another in its place
    ORDER_TAKE_AWAY = 2
};

static __forceinline void drop_all_lights(BuildingTransport *transport)
{
    transport->drop_light(DAT_00738d78);
    if (transport->field_118)
        transport->field_118->drop_light(DAT_00738d78);
    if (transport->field_11c)
        transport->field_11c->drop_light(DAT_00738d78);
}

static __forceinline void forget_gone_helpers(BuildingTransport *transport)
{
    if (transport->field_118 && gone(transport->field_118))
        clear(transport->field_118, DAT_00738d78);
    if (transport->field_11c && gone(transport->field_11c))
        clear(transport->field_11c, DAT_00738d78);
}

static __forceinline void level_helpers(BuildingTransport *transport)
{
    transport->level_with(transport->field_118);
    transport->level_with(transport->field_11c);
}

// The building it takes away went on the way up, or one of the helpers did
static __forceinline void give_up_leaving(BuildingTransport *transport)
{
    if (transport->field_10c == ORDER_TAKE_AWAY && transport->has_load())
        transport->transported_building->LS_00435370();
    if (transport->field_10c == ORDER_TAKE_AWAY && transport->transported_building) {
        transport->told_taken(0);
        clear(transport->transported_building, DAT_00738d78);
    }
    forget_gone_helpers(transport);
    if (transport->field_10c == ORDER_TAKE_AWAY)
        drop_all_lights(transport);
}

static __forceinline void rise_further(BuildingTransport *transport)
{
    if (transport->has_load() && transport->field_10c == ORDER_TAKE_AWAY) {
        Building *building = transport->transported_building;
        Position position(building->position.x, building->position.y,
                          building->position.z + transport->field_100);
        BYTE angles[3] = {building->heading, building->field_2b, building->field_2c};
        transport->transported_building->FUN_0041b270(&position, angles);
    }
    forget_gone_helpers(transport);
    level_helpers(transport);
}

// High enough: its player is paid for the building it took away, by what it
// cost and the hit points it has left, and all of them go off the map
static __forceinline void leave_with_building(BuildingTransport *transport)
{
    if (transport->field_10c == ORDER_TAKE_AWAY && transport->has_load()) {
        DWORD amount = transport->transported_building->entry_values[0x10 / 4]
            * transport->transported_building->LS_00415d20();
        if (transport->transported_building->max_hp())
            amount = transport->transported_building->GetHP() * amount / transport->transported_building->max_hp();
        amount /= 100;
        transport->transported_building->player_part()->LS_004c9a60(amount);
        transport->told_taken(1);
        transport->transported_building->LS_004353b0();
        clear(transport->transported_building, DAT_00738d78);
        drop_all_lights(transport);
    }
    int count = 1;
    if (transport->field_118) {
        count++;
        transport->field_118->FUN_00476a20(0);
    }
    if (transport->field_11c) {
        count++;
        transport->field_11c->FUN_00476a20(0);
    }
    transport->player_part()->FUN_004ce310(transport, count, transport->field_100);
    transport->FUN_00476a20(0);
}

static __forceinline void tick_leaving(BuildingTransport *transport)
{
    if ((transport->field_10c == ORDER_TAKE_AWAY && transport->transported_building
         && gone(transport->transported_building))
        || (transport->field_118 && gone(transport->field_118))
        || (transport->field_11c && gone(transport->field_11c)))
        give_up_leaving(transport);
    if (transport->FUN_005543f0())
        rise_further(transport);
    else
        leave_with_building(transport);
}

// The building to take away hangs under it now, in its light and the helpers'
static __forceinline void take_building(BuildingTransport *transport)
{
    if (!transport->has_load())
        return;
    transport->transported_building->LS_00435120();
    transport->light_on(transport->transported_building);
    if (transport->field_118) {
        Building *load = transport->transported_building;
        transport->field_118->light_on(load);
    }
    if (transport->field_11c) {
        Building *load = transport->transported_building;
        transport->field_11c->light_on(load);
    }
}

static __forceinline void put_building_down(BuildingTransport *transport)
{
    transport->building_to_place->FUN_0041ad80(transport->field_130, transport->field_134, transport->field_138);
    if (transport->building_to_place->building_kind == BUILDING_LASER_WALL)
        transport->building_to_place->FUN_0042d920(transport->field_13c, transport->field_140,
                                                   transport->field_144, transport->field_148);
    clear(transport->building_to_place, DAT_00738d78);
    clear(transport->transported_building, DAT_00738d78);
    drop_all_lights(transport);
}

// Down there: whoever ordered it is told, and it leaves again
static __forceinline void do_work(BuildingTransport *transport)
{
    if (transport->building_to_place)
        transport->told(1);
    else if (transport->transported_building && transport->field_10c != ORDER_TAKE_AWAY)
        transport->told_taken(1);
    if (transport->field_10c == ORDER_REPLACE && transport->transported_building) {
        hold(transport->building_to_place->carrier, transport->transported_building);
        transport->transported_building->FUN_0041eae0(transport->field_130, transport->field_134);
    }
    if (transport->field_10c == ORDER_TAKE_AWAY)
        take_building(transport);
    else
        put_building_down(transport);
    transport->FUN_005543b0();
    transport->field_100 = transport->field_10c == ORDER_TAKE_AWAY
        ? transport->entry_values[0x7c / 4] : transport->entry_values[0x7c / 4] * 2;
    transport->field_108 = BUILDING_TRANSPORT_LEAVES;
}

// One of the buildings or the helpers went on the way down: nothing comes of it
static __forceinline void give_up_lowering(BuildingTransport *transport)
{
    if (transport->building_to_place && transport->building_to_place->entry_values[0x7c / 4] != 0x1b)
        transport->told_ai();
    if (transport->building_to_place)
        transport->told(0);
    else if (transport->transported_building && transport->field_10c == ORDER_TAKE_AWAY)
        transport->told_taken(0);
    if (transport->transported_building && transport->field_10c != ORDER_TAKE_AWAY)
        transport->transported_building->FUN_0041eae0(transport->field_130, transport->field_134);
    clear(transport->transported_building, DAT_00738d78);
    if (transport->building_to_place && (transport->building_to_place->flags & 2)) {
        transport->building_to_place->FUN_0041a7a0(transport->field_12c);
        clear(transport->building_to_place, DAT_00738d78);
    }
    forget_gone_helpers(transport);
    drop_all_lights(transport);
    transport->go();
}

// Down with the new building under it, which it tells once that's near the ground
static __forceinline void lower_building(BuildingTransport *transport)
{
    Position position(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    position.copy(transport->building_to_place->position);
    angles[0] = transport->building_to_place->heading;
    angles[1] = transport->building_to_place->field_2b;
    angles[2] = transport->building_to_place->field_2c;
    int goes_down = transport->FUN_00554300();
    if (goes_down)
        position.z = transport->field_100 < position.z ? position.z - transport->field_100 : 0;
    else
        position.z = transport->field_12c > 0 ? transport->field_12c : 0;
    transport->building_to_place->FUN_0041b270(&position, angles);
    level_helpers(transport);
    if (!goes_down)
        transport->field_108 = BUILDING_TRANSPORT_THERE;
    if (!transport->field_128 && position.z - transport->field_12c <= 30) {
        transport->field_128 = 1;
        transport->building_to_place->FUN_0041a7d0(transport->field_130, transport->field_134, 0,
                                                   transport->field_138);
    }
}

static __forceinline void tick_lowering(BuildingTransport *transport)
{
    if ((transport->building_to_place && gone(transport->building_to_place))
        || (transport->transported_building && gone(transport->transported_building))
        || (transport->field_118 && gone(transport->field_118))
        || (transport->field_11c && gone(transport->field_11c))) {
        give_up_lowering(transport);
    } else if (transport->building_to_place) {
        lower_building(transport);
    } else {
        int goes_down = transport->FUN_00554300();
        level_helpers(transport);
        if (!goes_down)
            transport->field_108 = BUILDING_TRANSPORT_THERE;
    }
}

// A tick, by its state; a helper's (state 4) is its leader's to do
int BuildingTransport::FUN_00555100(int a)
{
    if (++animation_frames[0] == mesh->frames(0))
        animation_frames[0] = 0;
    FUN_0040e6e0();
    switch (field_108) {
    case BUILDING_TRANSPORT_LOWERS:
        tick_lowering(this);
        break;
    case BUILDING_TRANSPORT_THERE:
        do_work(this);
        break;
    case BUILDING_TRANSPORT_LEAVES:
        tick_leaving(this);
        break;
    }
    return 1;
}

static __forceinline int entrance_fits(Building *building, const Position &position,
                                       int direction)
{
    return building->FUN_00428600(&position, direction, 0) != 0;
}

static __forceinline int tile_fits(int x, int y, const Position &position,
                                   const RECT *edges)
{
    return FUN_0043fc90(2, x, y, 0, &position, edges, 0, 1) != 0;
}

int BuildingTransport::FUN_00555a50()
{
    if (transported_building)
        return transported_building->FUN_0041e4c0(building_to_place, field_130, field_134, 0, 1, 0) != 0;
    if (building_to_place->building_kind != BUILDING_LASER_WALL)
        return entrance_fits(building_to_place, Position(field_130, field_134, 0), field_138 >> 6);
    return tile_fits(field_130, field_134, Position(0, 0, 0),
                     &player_part()->get_level()->edges)
        && building_to_place->player_part()->LS_004d1090(field_130, field_134, 0);
}

int BuildingTransport::FUN_00555b30(int x, int y, int direction, int entry, Building *from,
                                    int a, int b, int c, int d)
{
    Position below(0, 0, 0);
    Position offset(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    Position position(0, 0, 0);
    if (from) {
        hold(transported_building, from);
        if (entry == -1)
            field_10c = 2;
        else
            field_10c = 1;
    } else {
        if (entry == -1)
            return 0;
        clear(transported_building, DAT_00738d78);
        field_10c = 0;
    }
    field_110 = 1;
    field_13c = a;
    field_140 = b;
    field_144 = c;
    field_148 = d;
    field_130 = x;
    field_134 = y;
    field_138 = direction;
    if (entry != -1) {
        Building *building =
            (Building *)(CActive *)make_map_object(entry, player_part(), 1);
        let_go(building_to_place);
        building_to_place = building;
        if (!FUN_00555a50()) {
            if (from) {
                from->FUN_0041eae0(field_130, field_134);
                player_part()->FUN_004cc8e0(x, y, 0, direction, entry, from);
            } else if (building_to_place->building_kind != BUILDING_LASER_WALL
                && building_to_place->entry_values[0x7c / 4] != 0x1b) {
                player_part()->FUN_004cc8e0(x, y, 0, direction, entry, 0);
            }
            return 0;
        }
    }
    angles[0] = (BYTE)field_138;
    if (building_to_place) {
        field_12c = building_to_place->FUN_0041a4f0(field_130, field_134, field_138);
        building_to_place->FUN_0041a4c0(field_130, field_134, field_138, &below);
        building_to_place->mesh->FUN_005f0030(0x2d, field_138, &offset);
    } else {
        field_12c = transported_building->position.z;
        transported_building->FUN_0041a4c0(field_130, field_134, field_138, &below);
        transported_building->mesh->FUN_005f0030(0x2d, field_138, &offset);
    }
    position.copy(below);
    position.add(offset);
    int z = g_ground_height[field_134][field_130] + 0x1000;
    if (z >= 0x1f00)
        z = 0x1f00;
    position.z = z;
    below.z = z - 0x300;
    if (building_to_place)
        building_to_place->FUN_0041a5c0(&below, angles, field_12c);
    field_108 = 1;
    mesh->FUN_005f0030(0x2d, field_138, &offset);
    position.x -= offset.x;
    position.y -= offset.y;
    if ((building_to_place ? building_to_place : transported_building)->field_54) {
        FUN_005542b0(TEMPORARY(Position(position.x, position.y, field_12c + 0x300)),
                     angles);
        FUN_00554250(&position, angles);
        if (building_to_place)
            light_on(building_to_place);
    } else {
        Position place(0, 0, 0);
        BYTE turned[3] = {(BYTE)field_138, 0, 0};
        place.z = position.z;
        BuildingTransport *other = (BuildingTransport *)(CActive *)make_map_object(entry_id, player_part(), 1);
        let_go(field_118);
        field_118 = other;
        place.x = (WORD)(position.x + cosine(field_138 + 0x40) * 384.0);
        place.y = (WORD)(position.y + sine(field_138 + 0x40) * 384.0);
        field_118->FUN_005561f0(&place, turned, building_to_place, field_10c);
        field_118->FUN_005542b0(TEMPORARY(Position(place.x, place.y, field_12c + 0x300)),
                                turned);
        other = (BuildingTransport *)(CActive *)make_map_object(entry_id, player_part(), 1);
        let_go(field_11c);
        field_11c = other;
        place.x = (WORD)(position.x + cosine(field_138 - 0x6b) * 384.0);
        place.y = (WORD)(position.y + sine(field_138 - 0x6b) * 384.0);
        field_11c->FUN_005561f0(&place, turned, building_to_place, field_10c);
        field_11c->FUN_005542b0(TEMPORARY(Position(place.x, place.y, field_12c + 0x300)),
                                turned);
        position.x = (WORD)(position.x + cosine(field_138 - 0x16) * 384.0);
        position.y = (WORD)(position.y + sine(field_138 - 0x16) * 384.0);
        FUN_005542b0(TEMPORARY(Position(position.x, position.y, field_12c + 0x300)),
                     angles);
        FUN_00554250(&position, angles);
        field_100 = field_10c == 2 ? entry_values[0x7c / 4] * 2 : entry_values[0x7c / 4];
        if (building_to_place)
            light_on(building_to_place);
    }
    return (building_to_place ? building_to_place->field_54 : transported_building->field_54) ? 1 : 3;
}

void BuildingTransport::FUN_005561f0(const Position *position, const BYTE *angles,
                                     Building *building, int how)
{
    hold(building_to_place, building);
    FUN_00554250(position, angles);
    if (building_to_place)
        light_on(building_to_place);
    field_10c = how;
    field_108 = 4;
    field_110 = 0;
    if (how == 2)
        field_100 = entry_values[0x7c / 4] * 2;
    else
        field_100 = entry_values[0x7c / 4];
}

void BuildingTransport::FUN_005562e0(const Position *position, const BYTE *angles)
{
    Class_007387c8::FUN_005541d0(position, angles);
    if (field_120)
        field_120->FUN_004171a0();
}

// --- 0x7398f0: between the base and the mission -----------------------------

Transport *Transport::construct()
{
    Class_007387c8::construct();
    field_124 = 0;
    carried_vehicles.elements = 0;
    carried_vehicles.grow_by = 0;
    carried_vehicles.room = 0;
    carried_vehicles.count = 0;
    set_vftable(&carried_vehicles, &VehicleArray::vftable);
    field_140 = 0;
    field_144.x = 0;
    field_144.y = 0;
    field_144.z = 0;
    set_vftable(this, &vftable);
    field_108 = -1;
    field_10c = -1;
    field_128 = 0;
    transport_state = 3;
    set_changed();
    field_14c = 0;
    field_150 = 0;
    field_120 = 3;
    return this;
}

Transport *Transport::FUN_00556f10(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_140);
    set_vftable(&carried_vehicles, &Class_00733ca0::vftable);
    if (carried_vehicles.elements) {
        CountedObject **element = carried_vehicles.elements;
        for (int count = carried_vehicles.count; count; count--, element++)
            let_go(*element);
        deallocate(carried_vehicles.elements);
        carried_vehicles.elements = 0;
    }
    set_vftable(&carried_vehicles, &ArrayRoot::vftable);
    let_go(field_124);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Transport::FUN_00557020(Stream *stream)
{
    if (!FUN_00553f90(stream))
        return 0;
    read_value(stream, field_108);
    read_value(stream, transport_state);
    read_value(stream, field_114);
    read_value(stream, field_118);
    read_value(stream, field_11c);
    read_value(stream, field_120);
    read_held(stream, field_124);
    stream->read_object((CountedObject **)&field_128);
    if (!carried_vehicles.FUN_004159c0(stream))
        stream->status = STATUS_MISUSE;
    read_held(stream, field_140);
    if (!field_144.read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, field_14c);
    read_value(stream, field_150);
    read_value(stream, field_10c);
    return 1;
}

int Transport::FUN_005571e0(Stream *stream)
{
    if (!FUN_00554020(stream))
        return 0;
    write_value(stream, field_108);
    write_value(stream, transport_state);
    write_value(stream, field_114);
    write_value(stream, field_118);
    write_value(stream, field_11c);
    write_value(stream, field_120);
    stream->write_object(field_124);
    stream->write_object((CountedObject *)field_128);
    if (!carried_vehicles.FUN_00474150(stream))
        stream->status = STATUS_MISUSE;
    stream->write_object(field_140);
    if (!field_144.write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, field_14c);
    write_value(stream, field_150);
    write_value(stream, field_10c);
    return 1;
}

void Transport::FUN_00557350()
{
    FUN_005540c0();
    if (field_14c) {
        int y = position.tile_y();
        int x = position.tile_x();
        g_tiles[y][x] &= ~0x6000;
        g_tiles[y][x] |= 0x1000;
    }
    if (field_108 != -1) {
        for (int bit = 14; bit >= field_108; bit--) {
            int y = position.tile_y();
            int x = position.tile_x();
            DAT_007e80a0[y][x] |= 1 << bit;
        }
    }
    if (field_10c != -1) {
        for (int bit = field_10c; bit >= 0; bit--) {
            int y = position.tile_y();
            int x = position.tile_x();
            DAT_007e80a0[y][x] |= 1 << bit;
        }
    }
}

void Transport::FUN_00557420(int a)
{
    if (field_108 != -1) {
        for (int bit = 14; bit >= field_108; bit--) {
            int y = position.tile_y();
            int x = position.tile_x();
            DAT_007e80a0[y][x] &= ~(1 << bit);
        }
        field_108 = -1;
    }
    if (field_10c != -1) {
        for (int bit = field_10c; bit >= 0; bit--) {
            int y = position.tile_y();
            int x = position.tile_x();
            DAT_007e80a0[y][x] &= ~(1 << bit);
        }
        field_10c = -1;
    }
    field_10c = -1;
    if (field_14c) {
        int y = position.tile_y();
        int x = position.tile_x();
        g_tiles[y][x] &= ~0x7000;
        field_14c = 0;
    }
    FUN_00554140(a);
}

void Transport::FUN_00557520()
{
    clear(field_140, DAT_007398ec);
    clear(field_124, DAT_007398ec);
    FUN_0040c3d0();
}

// What it holds of the level let go of. The original guards each vehicle's
// own slot 15: one that faults is passed over
void Transport::FUN_005575b0(Level *level)
{
    FUN_0040c510(level);
    if (field_140 && field_140->player_part()->get_level() == level)
        clear(field_140, DAT_007398ec);
    if (field_124 && field_124->target_object
        && static_cast<MapObject *>(field_124->target_object)->player_part()
        && static_cast<MapObject *>(field_124->target_object)->player_part()->get_level() == level)
        clear(field_124, DAT_007398ec);
    int count = carried_vehicles.count;
    int i;
    for (i = 0; i < count; i++) {
        __try {
            static_cast<MapObject *>(carried_vehicles.elements[i])->FUN_00547ac0_s15(level);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    i = 0;
    while (i < count) {
        if (static_cast<MapObject *>(carried_vehicles.elements[i])->player_part()->get_level()
            == level) {
            if (player_part()->player->LS_0054c0a0()) {
                player_part();
                int cost = LS_004cc3f0(static_cast<CActive *>(carried_vehicles.elements[i]));
                if (cost > 0) {
                    PlayerPart *part = player_part();
                    part->player->FUN_004734f0(cost);
                }
            }
            List<Inline>::remove_at(&carried_vehicles, i);
            count--;
        } else {
            i++;
        }
    }
}

void Transport::FUN_00557840()
{
    player_part()->FUN_004ce260(this);
    if (player_part()->player->LS_0054c0a0()) {
        int count = carried_vehicles.count;
        for (int i = 0; i < count; i++) {
            player_part();
            CActive *vehicle = static_cast<CActive *>(carried_vehicles.elements[i]);
            int cost = LS_004cc3f0(vehicle);
            if (cost > 0) {
                PlayerPart *part = player_part();
                part->player->FUN_004734f0(cost);
            }
        }
    }
    carried_vehicles.FUN_0056cee0(0, -1, 1);
    if (field_14c) {
        int y = position.tile_y();
        int x = position.tile_x();
        g_tiles[y][x] &= ~0x7000;
        field_14c = 0;
    }
    FUN_0040d6e0();
}

int Transport::FUN_00557920(UnitCommand *command)
{
    switch (command->type) {
    case COMMAND_TRANSPORTER_UNLOAD:
    case COMMAND_TRANSPORTER_MOVE_TO_MISSION:
    case COMMAND_TRANSPORTER_MOVE_TO_MAIN_BASE:
    case COMMAND_TRANSPORTER_MOVE_TO_BASE_1:
    case COMMAND_TRANSPORTER_MOVE_TO_BASE_2:
        if ((transport_state == 3 && (field_120 == 4 || field_120 == 5 || field_120 == 6))
            || (transport_state == 4 && (field_120 == 8 || field_120 == 9 || field_120 == 10)))
            hold(field_124, command);
        else
            FUN_00558cf0(command);
        return 1;
    case 0x14f:
        if (transport_state == 3 || transport_state == 4 || transport_state == 5) {
            if (field_150 < 5000) {
                int money = 5000 - field_150;
                if (player_part()->money >= money)
                    money = 5000 - field_150;
                else
                    money = player_part()->money;
                if (money > 0) {
                    player_part()->FUN_004c91f0(money);
                    field_150 += money;
                }
            }
            set_changed();
        }
        return 1;
    case 0x150:
        if (transport_state == 3 || transport_state == 4 || transport_state == 5) {
            if (field_150 > 0) {
                player_part()->FUN_004c9220(field_150);
                field_150 = 0;
            }
            set_changed();
        }
        return 1;
    }
    return 0;
}

// Whether a vehicle stands on a tile's surface
static __forceinline int has_vehicle(int x, int y)
{
    DWORD what = g_tiles[y][x] & 0x7000;
    return what == 0x2000 || what == 0x3000;
}

// Whether another transport is under one at a tile
static __forceinline int is_under(int y, int x, int bit)
{
    for (; bit >= 0; bit--)
        if (DAT_007e80a0[y][x] & (1 << bit))
            return 1;
    return 0;
}

// transport_state
enum TransportState {
    TRANSPORT_AWAY = 0,                 // between two levels, for some ticks
    TRANSPORT_LANDING = 1,
    TRANSPORT_LEAVING = 2,              // up and away
    TRANSPORT_LOADING = 3,              // hovers, and takes on who waits below
    TRANSPORT_UNLOADING = 4,            // one vehicle after the other
    TRANSPORT_EMPTIED = 5               // for some ticks, before it loads again
};

// field_120: what it's at while it loads or unloads. A vehicle goes on and off
// by the fourth animation; what the third one shows isn't known
enum TransportStep {
    STEP_THIRD_ON = 0,                  // the third animation, before it loads
    STEP_THIRD_BACK = 1,                // and back, before it leaves
    STEP_FULL = 2,
    STEP_LOOK_FOR_VEHICLE = 3,
    STEP_REACH_VEHICLE = 4,
    STEP_TAKE_VEHICLE = 5,
    STEP_DRAW_IN = 6,
    STEP_WAIT_FOR_ROOM = 7,             // for its tile to be free
    STEP_LOWER_VEHICLE = 8,
    STEP_LET_VEHICLE_GO = 9,
    STEP_DRAW_IN_EMPTY = 10
};

// Its entry's values: how many vehicles it holds, and the frames of its fourth
// animation, each with the one it ends at after it
enum TransportValue {
    TRANSPORT_CAPACITY = 0x84 / 4,
    FRAMES_REACH = 0x8c / 4,
    FRAMES_DRAW_IN = 0x94 / 4,
    FRAMES_LOWER = 0x9c / 4,
    FRAMES_DRAW_IN_EMPTY = 0xa4 / 4
};

// What it's at next, once it could take another vehicle
static __forceinline int next_to_load(Transport *transport)
{
    return transport->carried_vehicles.count == (int)transport->entry_values[TRANSPORT_CAPACITY]
        ? STEP_FULL : STEP_LOOK_FOR_VEHICLE;
}

// Its player is told that it's down; where its part's is_base is 2, the first
// player with a main base in that level too
static __forceinline void report_landing(Transport *transport)
{
    transport->player_part()->say_at(0x10, &transport->position, 0);
    if (transport->player_part()->is_base != 2)
        return;
    int level = level_index(transport->player_part()->get_level());
    for (int i = 0; i < 16; i++) {
        if (g_players[i] && g_players[i]->part_in(level)
            && g_players[i]->part_in(level)->is_base == 1) {
            g_players[i]->part_in(level)->say_at(3, &transport->position, 0);
            return;
        }
    }
}

static __forceinline void begin_loading(Transport *transport)
{
    transport->transport_state = TRANSPORT_LOADING;
    if (transport->field_104 & 4) {
        transport->set_frame(2, 0);
        transport->field_120 = STEP_THIRD_ON;
    } else {
        transport->set_changed();
        transport->field_120 = next_to_load(transport);
    }
}

// High enough: off the map, until it's due in the level it goes to
static __forceinline void leave_level(Transport *transport)
{
    transport->player_part()->FUN_004cf5a0(transport);
    transport->FUN_00476a20(2);
    transport->transport_state = TRANSPORT_AWAY;
    transport->set_changed();
    transport->field_114 = transport->player_part()->FUN_004cf5c0(transport->player_part(), transport->field_128);
}

static __forceinline void run_third_on(Transport *transport)
{
    int frame = transport->animation_frames[2] + 1;
    if (frame < transport->mesh->frames(2)) {
        transport->set_frame(2, frame);
    } else {
        transport->set_changed();
        transport->field_120 = next_to_load(transport);
    }
}

static __forceinline void run_third_back(Transport *transport)
{
    if (transport->animation_frames[2] > 0) {
        transport->set_frame(2, transport->animation_frames[2] - 1);
        return;
    }
    transport->set_changed();
    transport->transport_state = TRANSPORT_LEAVING;
    if (transport->field_128 && transport->field_128->FUN_004cf3d0())
        transport->field_128->FUN_004cf3d0()->set_changed();
}

// A vehicle that waits below is held, if no other transport is under this one
static __forceinline void look_for_vehicle(Transport *transport)
{
    if (!has_vehicle(transport->position.tile_x(), transport->position.tile_y()))
        return;
    CActive *vehicle = static_cast<CActive *>(transport->waiting_one());
    if (!vehicle)
        return;
    if (is_under(transport->position.tile_y(), transport->position.tile_x(), transport->field_108 - 1)) {
        transport->FUN_0055a720();
        return;
    }
    transport->take_tile();
    hold(transport->field_140, static_cast<MapObject *>(vehicle));
    CActive *held = static_cast<CActive *>(transport->field_140);
    held->FUN_005463a0_s342(transport->FUN_00558a00() + 2);
    transport->set_timed_flags(1);
    transport->run(FRAMES_REACH);
    transport->field_120 = STEP_REACH_VEHICLE;
}

// The vehicle off the map and among those it carries, if it still waits there
static __forceinline void take_vehicle(Transport *transport)
{
    if (has_vehicle(transport->position.tile_x(), transport->position.tile_y())) {
        CountedObject *found = transport->waiting_one();
        CActive *vehicle = static_cast<CActive *>(transport->field_140);
        if (found && found == vehicle) {
            int index = transport->carried_vehicles.count;
            transport->carried_vehicles.FUN_0056cee0(index + 1, -1, 1);
            hold(transport->carried_vehicles.elements[index], static_cast<CountedObject *>(vehicle));
            if (vehicle->FUN_0040def0())
                vehicle->set_leader(0, 1);
            vehicle->FUN_00476a20(2);
            transport->take_off();
            transport->field_140->heading -= transport->heading;
            transport->FUN_00630160_s34(transport->field_140, transport->field_140->entry_values[0x50 / 4] == 2);
            clear(transport->field_140, DAT_007398ec);
        }
    }
    transport->run(FRAMES_DRAW_IN);
    transport->field_120 = STEP_DRAW_IN;
}

// The command that came while it was busy with a vehicle
static __forceinline void follow_kept_command(Transport *transport)
{
    if (transport->field_124) {
        transport->FUN_00558cf0(transport->field_124);
        clear(transport->field_124, DAT_007398ec);
    }
}

static __forceinline void end_loading_one(Transport *transport)
{
    transport->leave_tile();
    transport->set_frame(3, 0);
    if (transport->FUN_005463a0_s33(0)) {
        static_cast<PlacedObject *>(transport->FUN_005463a0_s33(0))->field_60 = 0;
        transport->FUN_005463a0_s35(0);
    }
    if (transport->FUN_005463a0_s33(1)) {
        static_cast<PlacedObject *>(transport->FUN_005463a0_s33(1))->field_60 = 0;
        transport->FUN_005463a0_s35(1);
    }
    if (transport->carried_vehicles.count == 1)     // the first: now it can unload
        transport->set_changed();
    transport->field_120 = next_to_load(transport);
    follow_kept_command(transport);
}

static __forceinline void tick_loading(Transport *transport)
{
    switch (transport->field_120) {
    case STEP_THIRD_ON:
        run_third_on(transport);
        break;
    case STEP_THIRD_BACK:
        run_third_back(transport);
        break;
    case STEP_LOOK_FOR_VEHICLE:
        look_for_vehicle(transport);
        break;
    case STEP_REACH_VEHICLE:
        if (transport->field_118 > 0)
            transport->step();
        else
            transport->field_120 = STEP_TAKE_VEHICLE;
        break;
    case STEP_TAKE_VEHICLE:
        take_vehicle(transport);
        break;
    case STEP_DRAW_IN:
        if (transport->field_118 > 0)
            transport->step();
        else
            end_loading_one(transport);
        break;
    }
}

// The last vehicle it took hangs under it, once its tile is free
static __forceinline void begin_lowering(Transport *transport)
{
    int y = transport->position.tile_y();
    int x = transport->position.tile_x();
    if (g_tiles[y][x] & 0x7000)
        return;
    if (is_under(y, x, transport->field_108 - 1)) {
        transport->FUN_0055a720();
        return;
    }
    g_tiles[y][x] = g_tiles[y][x] & ~0x6000 | 0x1000;
    transport->field_14c = 1;
    transport->take_tile();
    transport->set_timed_flags(1);
    transport->run(FRAMES_LOWER);
    transport->field_120 = STEP_LOWER_VEHICLE;
    transport->take_off();
    if (transport->carried_vehicles.count > 0) {
        MapObject *vehicle = static_cast<MapObject *>(
            transport->carried_vehicles.elements[transport->carried_vehicles.count - 1]);
        vehicle->heading = transport->mesh->mesh_slots[8].field_6;
        transport->FUN_00630160_s34(vehicle, vehicle->entry_values[0x50 / 4] == 2);
    }
}

static __forceinline void let_vehicle_go(Transport *transport)
{
    int count = transport->carried_vehicles.count;
    if (count > 0) {
        transport->FUN_00558a20((Vehicle *)transport->carried_vehicles.elements[count - 1]);
        List<Inline>::remove_at(&transport->carried_vehicles, transport->carried_vehicles.count - 1);
    }
    transport->take_off();
    transport->run(FRAMES_DRAW_IN_EMPTY);
    transport->field_120 = STEP_DRAW_IN_EMPTY;
}

static __forceinline void end_unloading_one(Transport *transport)
{
    transport->set_frame(3, 0);
    if (transport->carried_vehicles.count == 0) {
        transport->transport_state = TRANSPORT_EMPTIED;
        transport->field_114 = 100;
        transport->set_changed();
    } else {
        transport->field_120 = STEP_WAIT_FOR_ROOM;
    }
    follow_kept_command(transport);
}

static __forceinline void tick_unloading(Transport *transport)
{
    switch (transport->field_120) {
    case STEP_WAIT_FOR_ROOM:
        begin_lowering(transport);
        break;
    case STEP_LOWER_VEHICLE:
        if (transport->field_118 > 0)
            transport->step();
        else
            transport->field_120 = STEP_LET_VEHICLE_GO;
        break;
    case STEP_LET_VEHICLE_GO:
        let_vehicle_go(transport);
        break;
    case STEP_DRAW_IN_EMPTY:
        if (transport->field_118 > 0)
            transport->step();
        else
            end_unloading_one(transport);
        break;
    }
}

// A tick, by its state: 0 while it's away and not due yet
int Transport::FUN_00557ac0(int a)
{
    if (++animation_frames[0] == mesh->frames(0))
        animation_frames[0] = 0;
    FUN_0040e6e0();
    switch (transport_state) {
    case TRANSPORT_LANDING:
        FUN_005545e0(-1);
        if (!FUN_0055a150()) {
            begin_loading(this);
            report_landing(this);
        }
        break;
    case TRANSPORT_LEAVING:
        FUN_005545e0(1);
        if (!FUN_0055a2b0())
            leave_level(this);
        break;
    case TRANSPORT_AWAY:
        if (field_114-- > 0 || (field_128->is_base != 2 && !field_128->FUN_004cf3d0()))
            return 0;
        break;
    case TRANSPORT_LOADING:
        FUN_005545e0(1);
        fade();
        tick_loading(this);
        break;
    case TRANSPORT_UNLOADING:
        FUN_005545e0(1);
        fade();
        tick_unloading(this);
        break;
    case TRANSPORT_EMPTIED:
        FUN_005545e0(1);
        fade();
        if (field_114-- <= 0) {
            transport_state = TRANSPORT_LOADING;
            field_120 = STEP_LOOK_FOR_VEHICLE;
        }
        break;
    }
    return 1;
}

// A text that goes with its scope
struct LocalText : public WideText {
    __forceinline LocalText() { init(); }
    __forceinline ~LocalText() { destroy(); }
};

// LS_0055cd60's statics
extern "C" BYTE LSDAT_007aaf9c;                 // bit 0: the first is made, bit 1: the second
STATIC_TEXT(LSDAT_007aaf98, LS_0055d150)      // "to a base's level", with its name
STATIC_TEXT(LSDAT_007aaf94, LS_0055d120)      // the command's name

// The command that sends it to a level, by what its player has there: the
// mission, its own base or one of the two others; the mission's where it has
// nothing
MenuCommand Transport::LS_0055cd60(int level)
{
    PlayerPart *part = player_part()->player->part_in(level);
    if (part && g_levels[level]) {
        int command;
        const char *key;
        if (part->is_base == 0) {
            command = 0x14b;
            key = "translateCommandMoveToMission";
        } else if (part->is_base == 1) {
            command = 0x14c;
            key = "translateCommandMoveToBase";
        } else if (part->get_level_index() == 1
                   || (part->get_level_index() != 3
                       && part->player->FUN_00472a20()->get_level_index() == 1)) {
            command = 0x14d;
            key = "translateCommandMoveToBase1";
        } else {
            command = 0x14e;
            key = "translateCommandMoveToBase2";
        }
        START_STATIC(LSDAT_007aaf98, LSDAT_007aaf9c, 1, LS_0055d150)
        START_STATIC(LSDAT_007aaf94, LSDAT_007aaf9c, 2, LS_0055d120)
        if (!LSDAT_007aaf98.buffer->length)
            look_up_text(&LSDAT_007aaf98, "translateCommandMoveToBase_sDescription");
        LocalText description;
        LocalText name;
        look_up_text(&name, g_levels[level]->field_18.buffer->text);
        format_wide(&description, LSDAT_007aaf98.buffer->text, name.buffer->text);
        look_up_text(&LSDAT_007aaf94, key);
        return MenuCommand(command, level, DAT_0075e91c[command], LSDAT_007aaf94.buffer->text,
                           0, description.buffer->text, 0, 1);
    }
    return MenuCommand(0x14b, "translateCommandMoveToMission",
                       "translateCommandMoveToMissionDescription",
                       level_index(player_part()->player->FUN_004729f0()->get_level()));
}

// Whether its player has a part in a level that it can go to: one with a
// place for transports, or another's base
#define CAN_GO_TO(level)                                                        \
    (g_levels[level] && player_part()->player->FUN_004729c0(level)              \
     && player_part()->player->part_in(level)                                   \
     && (player_part()->player->part_in(level)->is_base == 2                    \
         || player_part()->player->part_in(level)->FUN_004cf3d0()))

void Transport::FUN_00558ef0(SelectionCommandArray *menu)
{
    int level;
    switch (transport_state) {
    case 1:
    case 2:
        for (level = 0; level < 4; level++) {
            if (CAN_GO_TO(level)
                && (transport_state == 1
                        ? player_part()->player->part_in(level) != player_part()
                        : player_part()->player->part_in(level) != field_128))
                menu->add(LS_0055cd60(level));
        }
        break;
    case 3:
    case 4:
    case 5:
        if (carried_vehicles.count > 0)
            menu->add(MenuCommand(0x14a, "translateCommandUnloadTransporter",
                                  "translateCommandUnloadTransporterDescription", 0));
        for (level = 0; level < 4; level++) {
            if (CAN_GO_TO(level)
                && player_part()->player->part_in(level) != player_part())
                menu->add(LS_0055cd60(level));
        }
        if (field_150 < 5000)
            menu->add(MenuCommand(0x14f, "translateCommandGetMoneyToTransporter",
                                  "translateCommandGetMoneyToTransporterDescription", 0));
        if (field_150 > 0)
            menu->add(MenuCommand(0x150, "translateCommandPutMoneyFromTransporter",
                                  "translateCommandPutMoneyFromTransporterDescription", 0));
        break;
    }
}

void Transport::FUN_005588d0(Position *position, int *heading)
{
    position->copy(this->position);
    *heading = this->heading;
}

// Above it, 0x1000 up but 0x1f00 at most, to come down to its entry's value
// 0x88 over the ground
void Transport::FUN_00558900(Building *building)
{
    Position below(0, 0, 0);
    Position above(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    int direction;
    building->FUN_00434600(&below, &direction);
    above.x = below.x;
    above.y = below.y;
    int z = below.z + 0x1000;
    above.z = 0x1f00;
    if (z < 0x1f00)
        above.z = z;
    below.z += (WORD)entry_values[0x88 / 4];
    angles[0] = (BYTE)direction;
    FUN_005542b0(&below, angles);
    set_seen_by(building->FUN_00477df0());
    FUN_00554250(&above, angles);
    transport_state = 1;
    set_changed();
}

int Transport::FUN_005589d0()
{
    if (carried_vehicles.count < (int)entry_values[0x84 / 4] && (transport_state == 3 || transport_state == 5))
        return 1;
    return 0;
}

int Transport::FUN_00558a00()
{
    int a = entry_values[0x8c / 4];
    int b = entry_values[0x90 / 4];
    if (b > a)
        return b - a;
    return a - b;
}

void Transport::FUN_00558a20(Vehicle *vehicle)
{
    BYTE angles[3] = {heading, field_2b, field_2c};
    int y = position.tile_y();
    int x = position.tile_x();
    g_tiles[y][x] &= ~0x7000;
    field_14c = 0;
    if (field_10c != -1) {
        for (int bit = field_10c; bit >= 0; bit--) {
            int y = position.tile_y();
            int x = position.tile_x();
            DAT_007e80a0[y][x] &= ~(1 << bit);
        }
        field_10c = -1;
    }
    field_10c = -1;
    angles[0] += mesh->mesh_slots[8].field_6;
    angles[0] &= 0xe0;
    vehicle->FUN_004b32c0(&position, angles, player_part());
    vehicle->set_seen_by(FUN_00477df0());
    vehicle->FUN_00414ec0();
    UnitCommand *command = make_command(COMMAND_MOVE);
    command->parameters[0] = (BYTE)field_144.x;
    command->parameters[1] = (BYTE)field_144.y;
    command->parameters[2] = 0;
    vehicle->give_command(command);
    release(command);
}

int Transport::FUN_00558b70()
{
    Position below(0, 0, 0);
    Position above(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    FUN_0055a0a0(field_128);
    Building *building = field_128->FUN_004cf3d0();
    if (!building) {
        if (field_128->is_base == 2)
            building = field_128->FUN_004cf5e0();
        if (!building)
            return 0;
    }
    field_128 = 0;
    int direction;
    building->FUN_00434600(&below, &direction);
    above.x = below.x;
    above.y = below.y;
    int z = below.z + 0x1000;
    above.z = 0x1f00;
    if (z < 0x1f00)
        above.z = z;
    below.z += (WORD)entry_values[0x88 / 4];
    angles[0] = (BYTE)direction;
    FUN_005542b0(&below, angles);
    set_seen_by(building->FUN_00477df0());
    if (!(flags & 4) || position.x != above.x || position.y != above.y) {
        ++references;
        if (flags & 4)
            place_at(&position, &heading, 2);
        FUN_00554250(&above, angles);
        if (--references == 0) {
            if (flags & 1)
                FUN_006ffb80();
            if (this)
                deleting_destructor(1);
        }
    }
    transport_state = 1;
    set_changed();
    return 1;
}

void Transport::FUN_00558cf0(UnitCommand *command)
{
    switch (command->type) {
    case COMMAND_TRANSPORTER_UNLOAD:
        if (transport_state == 3 && carried_vehicles.count > 0) {
            transport_state = 4;
            set_changed();
            field_120 = 7;
            FUN_0055ac10();
        }
        break;
    case COMMAND_TRANSPORTER_MOVE_TO_MISSION:
    case COMMAND_TRANSPORTER_MOVE_TO_MAIN_BASE:
    case COMMAND_TRANSPORTER_MOVE_TO_BASE_1:
    case COMMAND_TRANSPORTER_MOVE_TO_BASE_2: {
        int level = command->parameters[0];
        PlayerPart *own = player_part();
        if (!own->player->FUN_004729c0(level) || !transport_state)
            break;
        Player *player = player_part()->player;
        PlayerPart *part = player->part_in(level);
        if (!part)
            break;
        if (part == player_part()) {
            if (transport_state != 2 || !player_part()->FUN_004cf3d0())
                break;
            Position position(this->position.x, this->position.y, this->position.z);
            position.z = g_ground_height[position.tile_y()][position.tile_x()]
                               + (WORD)entry_values[0x88 / 4];
            FUN_005542b0(&position, &heading);
            transport_state = 1;
            set_changed();
            field_128 = 0;
            break;
        }
        field_128 = part;
        if (transport_state == 2) {
            set_changed();
            break;
        }
        FUN_005543b0();
        if ((field_104 & 4) && animation_frames[2] > 0) {
            transport_state = 3;
            field_120 = 1;
        } else {
            set_changed();
            transport_state = 2;
        }
        if (FUN_005463a0_s33(0))
            FUN_005463a0_s35(0);
        if (FUN_005463a0_s33(1))
            FUN_005463a0_s35(1);
        break;
    }
    }
}

void Transport::FUN_0055a0a0(PlayerPart *part)
{
    take_off();
    set_frame(3, 0);
    animation_frames[2] = 0;
    set_player_part(part);
    field_128 = part;
    for (int i = 0; i < carried_vehicles.count; i++)
        ((MapObject *)carried_vehicles.elements[i])->set_player_part(part);
}

int Transport::FUN_0055a150()
{
    fade();
    if (position.z - field_100 <= field_f4.z) {
        if (!FUN_0055a380(field_f4.z)) {
            FUN_0055a720();
            return 1;
        }
        place_at(TEMPORARY(Position(position.x, position.y, field_f4.z)), &heading, 3);
        return 0;
    }
    if (!FUN_0055a380(position.z - field_100)) {
        FUN_0055a720();
        int over = position.z -
                   (DAT_007c00a0[position.tile_y()][position.tile_x()] & 0xfff) * 2 - field_100;
        if (over / 64 < 15)
            return 1;
        place_at(TEMPORARY(Position(position.x, position.y, position.z - field_100)), &heading, 3);
        return 1;
    }
    place_at(TEMPORARY(Position(position.x, position.y, position.z - field_100)), &heading, 3);
    return 1;
}

int Transport::FUN_0055a2b0()
{
    fade();
    if (position.z + field_100 < field_f4.z) {
        if (FUN_0055a380(position.z + field_100))
            place_at(TEMPORARY(Position(position.x, position.y, position.z + field_100)), &heading, 3);
        return 1;
    }
    if (FUN_0055a380(field_f4.z)) {
        place_at(TEMPORARY(Position(position.x, position.y, field_f4.z)), &heading, 3);
        return 0;
    }
    return 1;
}

int Transport::FUN_0055a380(int height)
{
    int y = position.tile_y();
    int x = position.tile_x();
    int level = (height - (DAT_007c00a0[y][x] & 0xfff) * 2) / 64;
    if (level < 0)
        level = 0;
    else if (level >= 15)
        level = 14;
    if (level == field_108 || level < 2)
        return 1;
    if (field_108 == -1) {
        if (DAT_007e80a0[y][x] & 1 << level)
            return 0;
    } else if (level < field_108) {
        if (DAT_007e80a0[y][x] & 1 << level)
            return 0;
    }
    int bit;
    if (field_108 != -1)
        for (bit = 14; bit >= field_108; bit--)
            DAT_007e80a0[y][x] &= ~(1 << bit);
    field_108 = level;
    for (bit = 14; bit >= field_108; bit--)
        DAT_007e80a0[y][x] |= 1 << bit;
    return 1;
}

// Whether a vehicle is down and still: it doesn't fly, or it has landed and
// folded its wings
static __forceinline int landed(Vehicle *vehicle)
{
    return !vehicle->flies() ||
           (vehicle->is_down() &&
            !((vehicle->entry_values[38] & 7) == 2 && vehicle->field_178 / 6 != 0));
}

int Transport::FUN_0055a4a0(CountedObject **object)
{
    int y = position.tile_y();
    int x = position.tile_x();
    int layer = position.z >> 13;
    CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int i = -1;
    while (List<Inline>::next_live(cell, i)) {
        Vehicle *vehicle = (Vehicle *)cell->elements[i];
        if (IS_A(vehicle, OBJECT_VEHICLE) && vehicle->tile_x() == x &&
            vehicle->tile_y() == y && vehicle->layer() == layer && !vehicle->IsMoving() &&
            same_players(vehicle) && landed(vehicle)) {
            hold(*object, (CountedObject *)vehicle);
            return 1;
        }
    }
    clear(*object, DAT_007398ec);
    return 0;
}

// How far a tile is from another, about: the longer way and half the shorter
static __forceinline int tiles_apart(const Position &to, int x, int y)
{
    int down = to.y - y;
    if (down < 0)
        down = -down;
    int across = to.x - x;
    if (across < 0)
        across = -across;
    return across < down ? across / 2 + down : down / 2 + across;
}

static __forceinline UnitCommand *move_command(const Position &to)
{
    UnitCommand *command = make_command(COMMAND_MOVE);
    command->parameters[0] = (BYTE)to.x;
    command->parameters[1] = (BYTE)to.y;
    command->parameters[2] = 0;
    return command;
}

void Transport::FUN_0055a720()
{
    int y = position.tile_y();
    int x = position.tile_x();
    int layer = position.z >> 13;
    CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int i = -1;
    while (List<Inline>::next_live(cell, i)) {
        Vehicle *vehicle = (Vehicle *)cell->elements[i];
        if (!IS_A(vehicle, OBJECT_VEHICLE) || vehicle->tile_x() != x ||
            vehicle->tile_y() != y || vehicle->layer() != layer ||
            !same_players(vehicle))
            continue;
        if (!vehicle->flies() || vehicle->is_down())
            continue;
        int height = field_108;
        while (--height >= 0)
            if (vehicle->FUN_004b5210(height))
                break;
        if (height < 0)
            continue;
        if (tiles_apart(field_144, x, y) > 10)
            FUN_0055ac10();
        Position to;
        if (tiles_apart(field_144, x, y) > 10) {
            to.x = x + 5;
            to.y = y;
        } else {
            to.x = field_144.x;
            to.y = field_144.y;
        }
        UnitCommand *given = (UnitCommand *)vehicle->field_fc.object;
        if (!(vehicle->command_flags & 3) && commands.count < 10 && given &&
            given->type == COMMAND_ENTER && given->target_object == this) {
            UnitCommand *first = move_command(to);
            vehicle->FUN_0040df70(first);
            UnitCommand *second = make_command(COMMAND_BEGIN_QUICK_RECORD);
            vehicle->FUN_0040df70(second);
            UnitCommand *third = make_command(COMMAND_ENTER);
            hold(third->target_object, (CountedObject *)this);
            vehicle->FUN_0040df70(third);
            UnitCommand *fourth = make_command(COMMAND_END_QUICK_RECORD);
            vehicle->FUN_0040df70(fourth);
            release(fourth);
            release(third);
            release(second);
            release(first);
        } else {
            if (given && given->type == COMMAND_MOVE && given->parameters[0] == (BYTE)field_144.x &&
                given->parameters[1] == (BYTE)field_144.y)
                continue;
            UnitCommand *command = move_command(to);
            vehicle->give_command(command);
            release(command);
        }
    }
}

void Transport::FUN_0055ac10()
{
    Position place(0, 0, 0);
    int direction;
    Building *own = player_part()->FUN_004cf3d0();
    if (own) {
        own->FUN_00434600(&place, &direction);
        if (place.x == position.x && place.y == position.y) {
            own->FUN_004346e0(&field_144);
            return;
        }
    }
    int left = position.tile_x() - 1;
    int top = position.tile_y() - 1;
    int done = 0;
    Building *building;
    start(building, 0);
    for (int y = top; y <= top + 2; y++) {
        if (done)
            break;
        for (int x = left; x <= left + 2; x++) {
            FUN_00549010(x, y, 0, (CountedObject **)&building);
            if (building && building->player_part() && same_part(building)
                && IS_A(building, OBJECT_BUILDING)
                && building->building_kind == BUILDING_TRANSPORT_CENTER) {
                building->FUN_00434600(&place, &direction);
                if (place.x == position.x && place.y == position.y) {
                    building->FUN_004346e0(&field_144);
                    done = 1;
                    break;
                }
            }
        }
    }
    if (!done) {
        const RECT *edges = &player_part()->get_level()->edges;
        FUN_00433cb0(position.tile_x(), position.tile_y(), position.z >> 13, heading, 3, 0,
                     edges, &field_144);
    }
    release(building);
}
