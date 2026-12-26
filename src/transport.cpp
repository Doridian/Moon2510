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
#include "objectflags.h"
#include "unitvalues.h"
#include "unitactions.h"

// The null references, in .rdata: each class has its own
static CountedObject *const g_null_object_transport = 0;
static CountedObject *const g_null_object_money_transport = 0;
static CountedObject *const g_null_object_unit_transport = 0;

// The sines and cosines, by 256ths of a turn
extern "C" float g_cosines[256];
extern "C" float g_sines[256];

// What the values a thing is drawn with are at first (src/objects.cpp)
extern "C" const CursorTable::Values g_no_cursors;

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
    *at = moon_fistp(value);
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
extern "C" int __stdcall can_do_work_at(int what, int x, int y, int layer,
                                        const Position *position, const RECT *edges, int a, int b);

static __forceinline PuffSource *new_trail()
{
    PuffSource *trail = (PuffSource *)allocate_puff_source(sizeof(PuffSource));
    return trail ? trail->construct() : 0;
}

// --- their base ------------------------------------------------------------

FlyingTransport *FlyingTransport::construct()
{
    CActive::construct();
    target_position.x = 0;
    target_position.y = 0;
    target_position.z = 0;
    target_angles.heading = 0;
    target_angles.tilt = 0;
    target_angles.roll = 0;
    engine_angle = 0;
    set_vftable(this, &vftable);
    return this;
}

FlyingTransport *FlyingTransport::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    CActive::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void FlyingTransport::destruct()
{
    set_vftable(this, &vftable);
    CActive::destruct();
}

int FlyingTransport::own_read(Stream *stream)
{
    if (!CActive::own_read(stream))
        return 0;
    if (!target_position.read(stream))
        stream->status = STATUS_MISUSE;
    if (!target_angles.read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, speed);
    read_value(stream, engine_flags);
    read_value(stream, engine_angle);
    return 1;
}

int FlyingTransport::own_write(Stream *stream)
{
    if (!CActive::own_write(stream))
        return 0;
    if (!target_position.write(stream))
        stream->status = STATUS_MISUSE;
    if (!target_angles.write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, speed);
    write_value(stream, engine_flags);
    write_value(stream, engine_angle);
    return 1;
}

void FlyingTransport::own_put_from_save()
{
    CActive::own_put_from_save();
    if (flags & FLAG_ON_MAP) {
        int y = position.tile_y();
        int x = position.tile_x();
        g_heights_taken[y][x] |= 0x8000;
    }
}

int FlyingTransport::own_make_from_entry(unsigned entry)
{
    if (!CActive::own_make_from_entry(entry))
        return 0;
    engine_flags = (BYTE)entry_values[0x80 / 4];
    begin_sounds(SOUND_RUNS);
    return 1;
}

void FlyingTransport::own_leave_map(int how)
{
    if (flags & FLAG_ON_MAP) {
        int y = position.tile_y();
        int x = position.tile_x();
        g_heights_taken[y][x] &= 0x7fff;
    }
    CActive::own_leave_map(how);
}

void FlyingTransport::own_set_cursors(CursorTable *values)
{
    values->cursors = g_no_cursors;
}

BYTE FlyingTransport::own_rotor_angle()
{
    return engine_angle;
}

void FlyingTransport::own_disable()
{
    take_hit(&position, 0, 0x7fff, 3);
}

void FlyingTransport::move_to(const Position *position, const BYTE *angles)
{
    int from_x = this->position.tile_x();
    int to_x = position->tile_x();
    int from_y = this->position.tile_y();
    int to_y = position->tile_y();
    if (from_x != to_x || from_y != to_y) {
        g_heights_taken[from_y][from_x] &= 0x7fff;
        g_heights_taken[to_y][to_x] |= 0x8000;
    }
    place_at(position, angles, 3);
}

void FlyingTransport::put_at(const Position *position, const BYTE *angles)
{
    place_at(position, angles, 1);
    int y = position->tile_y();
    int x = position->tile_x();
    g_heights_taken[y][x] |= 0x8000;
    join_numbered_objects();
    speed = entry_values[0x7c / 4];
}

void FlyingTransport::fly_to(const Position *position, const BYTE *angles)
{
    target_position.copy(*position);
    target_angles.heading = angles[0];
    target_angles.tilt = angles[1];
    target_angles.roll = angles[2];
}

int FlyingTransport::tick_down()
{
    fade();
    if (position.z - speed <= target_position.z) {
        move(Position(position.x, position.y, target_position.z));
        return 0;
    }
    move(Position(position.x, position.y, position.z - speed));
    return 1;
}

void FlyingTransport::rise()
{
    speed = entry_values[0x7c / 4];
    int z = target_position.z + 0x1000;
    if (z >= 0x1f00) {
        target_position.z = 0x1f00;
        return;
    }
    target_position.z = z;
}

int FlyingTransport::tick_rise()
{
    Position position(0, 0, 0);
    fade();
    if (!(engine_flags & 2)) {
        if (this->position.z + speed >= target_position.z) {
            position.x = this->position.x;
            position.y = this->position.y;
            position.z = target_position.z;
            move_to(&position, &heading);
            return 0;
        }
        position.x = this->position.x;
        position.y = this->position.y;
        position.z = speed + this->position.z;
        move_to(&position, &heading);
        return 1;
    }
    RECT edges = player_part()->get_level()->edges;
    int x;
    int y;
    nearest(sine(heading) * (speed / 2), &x);
    nearest(cosine(heading) * -(speed / 2), &y);
    position.x = x + this->position.x;
    position.y = y + this->position.y;
    position.z = speed + this->position.z;
    x = position.tile_x();
    y = position.tile_y();
    if (position.z < target_position.z && x >= edges.left && x < edges.right
        && y >= edges.top && y < edges.bottom) {
        move_to(&position, &heading);
        return 1;
    }
    return 0;
}

// The second animation's frame 8 on the ground and 0x18 in flight; the
// third's one further, up to its half on the way down and all of it up
void FlyingTransport::animate_landing(int way)
{
    if (engine_flags & 1) {
        if (way == 0) {
            engine_angle += 12;
            set_frame(1, 8);
        } else {
            engine_angle += 22;
            set_frame(1, 24);
        }
    } else if (engine_flags & 2) {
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

// --- between buildings -----------------------------------------------------

MoneyTransport *MoneyTransport::construct()
{
    FlyingTransport::construct();
    destination_building = 0;
    puffs = 0;
    state = 0;
    money = 0;
    set_vftable(this, &vftable);
    return this;
}

MoneyTransport *MoneyTransport::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(puffs);
    let_go(destination_building);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int MoneyTransport::own_read(Stream *stream)
{
    if (!FlyingTransport::own_read(stream))
        return 0;
    read_value(stream, state);
    read_value(stream, state_ticks);
    let_go(destination_building);
    destination_building = 0;
    stream->read_object((CountedObject **)&destination_building);
    read_value(stream, money);
    let_go(puffs);
    puffs = 0;
    stream->read_object((CountedObject **)&puffs);
    return 1;
}

int MoneyTransport::own_write(Stream *stream)
{
    if (!FlyingTransport::own_write(stream))
        return 0;
    write_value(stream, state);
    write_value(stream, state_ticks);
    stream->write_object(destination_building);
    write_value(stream, money);
    stream->write_object(puffs);
    return 1;
}

void MoneyTransport::own_leave_map(int how)
{
    if (puffs) {
        puffs->end_with_last_puff();
        clear(puffs, g_null_object_money_transport);
    }
    FlyingTransport::own_leave_map(how);
}

void MoneyTransport::own_release_all()
{
    clear(destination_building, g_null_object_money_transport);
    clear(puffs, g_null_object_money_transport);
    CActive::own_release_all();
}

void MoneyTransport::own_be_destroyed()
{
    player_part()->vehicle_destroyed(this);
    CActive::own_be_destroyed();
}

void MoneyTransport::own_move_to(const Position *position, const BYTE *angles)
{
    if (puffs)
        puffs->move_to(position, 0);
    FlyingTransport::move_to(position, angles);
}

int MoneyTransport::own_tick(int bits)
{
    if (++animation_frames[0] == mesh->frames(0))
        animation_frames[0] = 0;
    switch_lights_by_time();
    int entry;
    switch (state) {
    case 1:
    case 4:
        animate_landing(-1);
        if (!(destination_building->flags & FLAG_EXISTS)) {
            rise();
            state = state == 1 ? 2 : 5;
            return 1;
        }
        if (tick_down())
            return 1;
        if (state == 1) {
            state_ticks = 100;
            state = 6;
            return 1;
        }
        if (entry_values[0x84 / 4] == 1)
            state_ticks = 100;
        else if (entry_values[0x84 / 4] == 3)
            state_ticks = 40;
        else
            state_ticks = 0;
        state = 7;
        return 1;
    case 6:
    case 7:
        animate_landing(0);
        if (state_ticks <= 0) {
            int ready;
            if (state == 6)
                ready = destination_building->get_is_on();
            else if (entry_values[0x84 / 4] == 1)
                ready = destination_building->get_is_on();
            else
                ready = destination_building->is_ready_for_transport();
            if (ready) {
                if (state == 6) {
                    money = destination_building->take_money_to_send();
                } else if (entry_values[0x84 / 4] == 1) {
                    destination_building->receive_money(money);
                    money = 0;
                } else if (entry_values[0x84 / 4] == 3) {
                    Held<MapObject> object = destination_building->take_money_and_load(&money);
                    if (object.object)
                        mount_object(object.object, 0);
                } else {
                    money = destination_building->take_money_to_go();
                }
                rise();
                if (state == 6) {
                    state = 2;
                    return 1;
                }
                state = entry_values[0x84 / 4] == 4 ? 10 : 5;
                return 1;
            }
            state_ticks = 1;
            return 1;
        }
        --state_ticks;
        if (!(destination_building->flags & FLAG_EXISTS)) {
            rise();
            state = state == 6 ? 2 : 5;
        }
        return 1;
    case 2:
    case 5:
        animate_landing(1);
        if (tick_rise())
            return 1;
        if (state == 2) {
            int loaded = money > 0;
            player_part()->money_transport_back(this, destination_building, loaded);
            clear(destination_building, g_null_object_money_transport);
            leave_map(2);
            return 0;
        }
        entry = entry_values[0x84 / 4];
        if (entry == 1) {
            player_part()->money_transport_ended(this);
            clear(destination_building, g_null_object_money_transport);
        } else {
            player_part()->money_brought_to_orbit(this);
            clear(destination_building, g_null_object_money_transport);
        }
        leave_map(0);
        return 0;
    case 3:
        if (state_ticks-- > 0)
            return 0;
        break;
    case 9: {
        int frame = animation_frames[2] + 1;
        set_frame(2, frame);
        if (frame >= (int)entry_values[0x88 / 4]) {
            state_ticks = 100;
            state = 7;
        }
        return 1;
    }
    case 10:
        if (animation_frames[2] < mesh->frames(2) - 1) {
            set_frame(2, animation_frames[2] + 1);
            return 1;
        }
        set_frame(2, 0);
        player_part()->money_brought_to_orbit(this);
        clear(destination_building, g_null_object_money_transport);
        leave_map(0);
        return 0;
    }
    return 1;
}

void MoneyTransport::send_to_building(Building *building)
{
    hold(destination_building, building);
    Position position(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    int direction;
    if (entry_values[0x84 / 4] == 1)
        building->get_money_landing_place(&position, &direction);
    else
        building->get_money_loading_place(&position, &direction);
    angles[0] = (BYTE)direction;
    fly_to(&position, angles);
    if (entry_values[0x84 / 4] != 4) {
        int z = position.z + 0x1000;
        position.z = 0x1f00;
        if (z < 0x1f00)
            position.z = z;
    }
    put_at(&position, angles);
    switch (destination_building->building_kind) {
    case BUILDING_RESOURCE_TRANSPORT_BASE:
    case BUILDING_MINE_TRANSPORT_LC:
        state = 1;
        break;
    default:
        if (entry_values[0x84 / 4] == 4) {
            set_frame(2, 1);
            state = 9;
        } else {
            state = 4;
        }
    }
}

void MoneyTransport::wait_ticks(int ticks)
{
    state = 3;
    state_ticks = ticks;
}

void MoneyTransport::begin_at(Building *building)
{
    Position position(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    money = building->take_money_to_go();
    int direction;
    building->get_money_loading_place(&position, &direction);
    angles[0] = (BYTE)direction;
    fly_to(&position, angles);
    put_at(&position, angles);
    rise();
    if (entry_values[0x24 / 4] != -1) {
        PuffSource *trail = new_trail();
        let_go(puffs);
        puffs = trail;
        puffs->make_from_entry(entry_values[0x24 / 4]);
        puffs->show_to_seers_of_followed();
        PuffSource *held = puffs;
        held->set_seen_by(players_seeing());
        puffs->place_at(&this->position, &heading, 1);
        puffs->keep_puffs_in_place();
        puffs->follow(this);
    }
    state = 8;
}

void MoneyTransport::fly_off()
{
    state = 5;
}

// --- with a building -------------------------------------------------------

BuildingTransport *BuildingTransport::construct()
{
    FlyingTransport::construct();
    transported_building = 0;
    first_helper = 0;
    second_helper = 0;
    beam = 0;
    building_to_place = 0;
    state = 0;
    has_order = 0;
    is_near_ground = 0;
    height = 0;
    set_vftable(this, &vftable);
    return this;
}

BuildingTransport *BuildingTransport::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(building_to_place);
    let_go(beam);
    let_go(second_helper);
    let_go(first_helper);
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

int BuildingTransport::own_read(Stream *stream)
{
    if (!FlyingTransport::own_read(stream))
        return 0;
    read_value(stream, state);
    read_value(stream, order_kind);
    read_value(stream, has_order);
    read_held(stream, transported_building);
    read_held(stream, first_helper);
    read_held(stream, second_helper);
    read_held(stream, beam);
    read_held(stream, building_to_place);
    read_value(stream, is_near_ground);
    read_value(stream, height);
    read_value(stream, building_x);
    read_value(stream, building_y);
    read_value(stream, building_heading);
    read_value(stream, joined_wall_x);
    read_value(stream, joined_wall_y);
    read_value(stream, other_wall_x);
    read_value(stream, other_wall_y);
    return 1;
}

int BuildingTransport::own_write(Stream *stream)
{
    if (!FlyingTransport::own_write(stream))
        return 0;
    write_value(stream, state);
    write_value(stream, order_kind);
    write_value(stream, has_order);
    stream->write_object(transported_building);
    stream->write_object(first_helper);
    stream->write_object(second_helper);
    stream->write_object(beam);
    stream->write_object(building_to_place);
    write_value(stream, is_near_ground);
    write_value(stream, height);
    write_value(stream, building_x);
    write_value(stream, building_y);
    write_value(stream, building_heading);
    write_value(stream, joined_wall_x);
    write_value(stream, joined_wall_y);
    write_value(stream, other_wall_x);
    write_value(stream, other_wall_y);
    return 1;
}

void BuildingTransport::own_release_all()
{
    clear(transported_building, g_null_object_transport);
    clear(first_helper, g_null_object_transport);
    clear(second_helper, g_null_object_transport);
    clear(beam, g_null_object_transport);
    clear(building_to_place, g_null_object_transport);
    CActive::own_release_all();
}

void BuildingTransport::own_be_destroyed()
{
    if (beam) {
        beam->end_beam();
        clear(beam, g_null_object_transport);
    }
    player_part()->vehicle_destroyed(this);
    if (has_order) {
        if (building_to_place) {
            if (building_to_place->entry_values[VALUE_BUILDING_KIND] != BUILDING_LASER_WALL)
                told_ai();
            told(0);
        } else if (transported_building && order_kind == 2)
            told_taken(0);
        if (transported_building && order_kind != 2)
            transported_building->forget_building_to_carry(building_x, building_y);
        if (state == 3 && order_kind == 2 && has_load())
            transported_building->let_fall();
        clear(transported_building, g_null_object_transport);
        if (building_to_place && (building_to_place->flags & FLAG_EXISTS))
            building_to_place->fall_to(height);
        clear(building_to_place, g_null_object_transport);
        if (first_helper)
            first_helper->drop_light(g_null_object_transport);
        if (second_helper)
            second_helper->drop_light(g_null_object_transport);
        if (first_helper)
            first_helper->leave(second_helper, height, transported_building, g_null_object_transport);
        else if (second_helper)
            second_helper->leave(0, height, transported_building, g_null_object_transport);
        clear(first_helper, g_null_object_transport);
        clear(second_helper, g_null_object_transport);
    }
    CActive::own_be_destroyed();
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
    transport->drop_light(g_null_object_transport);
    if (transport->first_helper)
        transport->first_helper->drop_light(g_null_object_transport);
    if (transport->second_helper)
        transport->second_helper->drop_light(g_null_object_transport);
}

static __forceinline void forget_gone_helpers(BuildingTransport *transport)
{
    if (transport->first_helper && gone(transport->first_helper))
        clear(transport->first_helper, g_null_object_transport);
    if (transport->second_helper && gone(transport->second_helper))
        clear(transport->second_helper, g_null_object_transport);
}

static __forceinline void level_helpers(BuildingTransport *transport)
{
    transport->level_with(transport->first_helper);
    transport->level_with(transport->second_helper);
}

// The building it takes away went on the way up, or one of the helpers did
static __forceinline void give_up_leaving(BuildingTransport *transport)
{
    if (transport->order_kind == ORDER_TAKE_AWAY && transport->has_load())
        transport->transported_building->let_fall();
    if (transport->order_kind == ORDER_TAKE_AWAY && transport->transported_building) {
        transport->told_taken(0);
        clear(transport->transported_building, g_null_object_transport);
    }
    forget_gone_helpers(transport);
    if (transport->order_kind == ORDER_TAKE_AWAY)
        drop_all_lights(transport);
}

static __forceinline void rise_further(BuildingTransport *transport)
{
    if (transport->has_load() && transport->order_kind == ORDER_TAKE_AWAY) {
        Building *building = transport->transported_building;
        Position position(building->position.x, building->position.y,
                          building->position.z + transport->speed);
        BYTE angles[3] = {building->heading, building->tilt, building->roll};
        transport->transported_building->move_hanging(&position, angles);
    }
    forget_gone_helpers(transport);
    level_helpers(transport);
}

// High enough: its player is paid for the building it took away, by what it
// cost and the hit points it has left, and all of them go off the map
static __forceinline void leave_with_building(BuildingTransport *transport)
{
    if (transport->order_kind == ORDER_TAKE_AWAY && transport->has_load()) {
        DWORD amount = transport->transported_building->entry_values[0x10 / 4]
            * transport->transported_building->get_recycle_percent();
        if (transport->transported_building->max_hp())
            amount = transport->transported_building->GetHP() * amount / transport->transported_building->max_hp();
        amount /= 100;
        transport->transported_building->player_part()->find_money(amount);
        transport->told_taken(1);
        transport->transported_building->be_taken_away();
        clear(transport->transported_building, g_null_object_transport);
        drop_all_lights(transport);
    }
    int count = 1;
    if (transport->first_helper) {
        count++;
        transport->first_helper->leave_map(0);
    }
    if (transport->second_helper) {
        count++;
        transport->second_helper->leave_map(0);
    }
    transport->player_part()->free_room_when_up(transport, count, transport->speed);
    transport->leave_map(0);
}

static __forceinline void tick_leaving(BuildingTransport *transport)
{
    if ((transport->order_kind == ORDER_TAKE_AWAY && transport->transported_building
         && gone(transport->transported_building))
        || (transport->first_helper && gone(transport->first_helper))
        || (transport->second_helper && gone(transport->second_helper)))
        give_up_leaving(transport);
    if (transport->tick_rise())
        rise_further(transport);
    else
        leave_with_building(transport);
}

// The building to take away hangs under it now, in its light and the helpers'
static __forceinline void take_building(BuildingTransport *transport)
{
    if (!transport->has_load())
        return;
    transport->transported_building->hang_to_be_taken_away();
    transport->light_on(transport->transported_building);
    if (transport->first_helper) {
        Building *load = transport->transported_building;
        transport->first_helper->light_on(load);
    }
    if (transport->second_helper) {
        Building *load = transport->transported_building;
        transport->second_helper->light_on(load);
    }
}

static __forceinline void put_building_down(BuildingTransport *transport)
{
    transport->building_to_place->set_down_at(transport->building_x, transport->building_y, transport->building_heading);
    if (transport->building_to_place->building_kind == BUILDING_LASER_WALL)
        transport->building_to_place->join_walls_at(transport->joined_wall_x, transport->joined_wall_y,
                                                    transport->other_wall_x, transport->other_wall_y);
    clear(transport->building_to_place, g_null_object_transport);
    clear(transport->transported_building, g_null_object_transport);
    drop_all_lights(transport);
}

// Down there: whoever ordered it is told, and it leaves again
static __forceinline void do_work(BuildingTransport *transport)
{
    if (transport->building_to_place)
        transport->told(1);
    else if (transport->transported_building && transport->order_kind != ORDER_TAKE_AWAY)
        transport->told_taken(1);
    if (transport->order_kind == ORDER_REPLACE && transport->transported_building) {
        hold(transport->building_to_place->carrier, transport->transported_building);
        transport->transported_building->forget_building_to_carry(transport->building_x,
                                                                  transport->building_y);
    }
    if (transport->order_kind == ORDER_TAKE_AWAY)
        take_building(transport);
    else
        put_building_down(transport);
    transport->rise();
    transport->speed = transport->order_kind == ORDER_TAKE_AWAY
        ? transport->entry_values[0x7c / 4] : transport->entry_values[0x7c / 4] * 2;
    transport->state = BUILDING_TRANSPORT_LEAVES;
}

// One of the buildings or the helpers went on the way down: nothing comes of it
static __forceinline void give_up_lowering(BuildingTransport *transport)
{
    if (transport->building_to_place && transport->building_to_place->entry_values[VALUE_BUILDING_KIND] != BUILDING_LASER_WALL)
        transport->told_ai();
    if (transport->building_to_place)
        transport->told(0);
    else if (transport->transported_building && transport->order_kind == ORDER_TAKE_AWAY)
        transport->told_taken(0);
    if (transport->transported_building && transport->order_kind != ORDER_TAKE_AWAY)
        transport->transported_building->forget_building_to_carry(transport->building_x,
                                                                  transport->building_y);
    clear(transport->transported_building, g_null_object_transport);
    if (transport->building_to_place && (transport->building_to_place->flags & FLAG_EXISTS)) {
        transport->building_to_place->fall_to(transport->height);
        clear(transport->building_to_place, g_null_object_transport);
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
    angles[1] = transport->building_to_place->tilt;
    angles[2] = transport->building_to_place->roll;
    int goes_down = transport->tick_down();
    if (goes_down)
        position.z = transport->speed < position.z ? position.z - transport->speed : 0;
    else
        position.z = transport->height > 0 ? transport->height : 0;
    transport->building_to_place->move_hanging(&position, angles);
    level_helpers(transport);
    if (!goes_down)
        transport->state = BUILDING_TRANSPORT_THERE;
    if (!transport->is_near_ground && position.z - transport->height <= 30) {
        transport->is_near_ground = 1;
        transport->building_to_place->make_side_panels(transport->building_x, transport->building_y, 0,
                                                       transport->building_heading);
    }
}

static __forceinline void tick_lowering(BuildingTransport *transport)
{
    if ((transport->building_to_place && gone(transport->building_to_place))
        || (transport->transported_building && gone(transport->transported_building))
        || (transport->first_helper && gone(transport->first_helper))
        || (transport->second_helper && gone(transport->second_helper))) {
        give_up_lowering(transport);
    } else if (transport->building_to_place) {
        lower_building(transport);
    } else {
        int goes_down = transport->tick_down();
        level_helpers(transport);
        if (!goes_down)
            transport->state = BUILDING_TRANSPORT_THERE;
    }
}

// A tick, by its state; a helper's (state 4) is its leader's to do
int BuildingTransport::own_tick(int bits)
{
    if (++animation_frames[0] == mesh->frames(0))
        animation_frames[0] = 0;
    switch_lights_by_time();
    switch (state) {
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
    return building->can_stand_at(&position, direction, 0) != 0;
}

static __forceinline int tile_fits(int x, int y, const Position &position,
                                   const RECT *edges)
{
    return can_do_work_at(2, x, y, 0, &position, edges, 0, 1) != 0;
}

int BuildingTransport::can_put_down()
{
    if (transported_building)
        return transported_building->can_carry_at(building_to_place, building_x, building_y, 0, 1, 0) != 0;
    if (building_to_place->building_kind != BUILDING_LASER_WALL)
        return entrance_fits(building_to_place, Position(building_x, building_y, 0), building_heading >> 6);
    return tile_fits(building_x, building_y, Position(0, 0, 0),
                     &player_part()->get_level()->edges)
        && building_to_place->player_part()->is_near_starting_place(building_x, building_y, 0);
}

int BuildingTransport::give_order(int x, int y, int direction, int entry, Building *from,
                                  int joined_x, int joined_y, int other_x, int other_y)
{
    Position below(0, 0, 0);
    Position offset(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    Position position(0, 0, 0);
    if (from) {
        hold(transported_building, from);
        if (entry == -1)
            order_kind = 2;
        else
            order_kind = 1;
    } else {
        if (entry == -1)
            return 0;
        clear(transported_building, g_null_object_transport);
        order_kind = 0;
    }
    has_order = 1;
    joined_wall_x = joined_x;
    joined_wall_y = joined_y;
    other_wall_x = other_x;
    other_wall_y = other_y;
    building_x = x;
    building_y = y;
    building_heading = direction;
    if (entry != -1) {
        Building *building =
            (Building *)(CActive *)make_map_object(entry, player_part(), 1);
        let_go(building_to_place);
        building_to_place = building;
        if (!can_put_down()) {
            if (from) {
                from->forget_building_to_carry(building_x, building_y);
                player_part()->event_for_ai(x, y, 0, direction, entry, from);
            } else if (building_to_place->building_kind != BUILDING_LASER_WALL
                && building_to_place->entry_values[VALUE_BUILDING_KIND] != BUILDING_LASER_WALL) {
                player_part()->event_for_ai(x, y, 0, direction, entry, 0);
            }
            return 0;
        }
    }
    angles[0] = (BYTE)building_heading;
    if (building_to_place) {
        height = building_to_place->levelled_height_at(building_x, building_y, building_heading);
        building_to_place->middle_of_tile(building_x, building_y, building_heading, &below);
        building_to_place->mesh->position_of_slot(0x2d, building_heading, &offset);
    } else {
        height = transported_building->position.z;
        transported_building->middle_of_tile(building_x, building_y, building_heading, &below);
        transported_building->mesh->position_of_slot(0x2d, building_heading, &offset);
    }
    position.copy(below);
    position.add(offset);
    int z = g_ground_height[building_y][building_x] + 0x1000;
    if (z >= 0x1f00)
        z = 0x1f00;
    position.z = z;
    below.z = z - 0x300;
    if (building_to_place)
        building_to_place->hang_from_transport(&below, angles, height);
    state = 1;
    mesh->position_of_slot(0x2d, building_heading, &offset);
    position.x -= offset.x;
    position.y -= offset.y;
    if ((building_to_place ? building_to_place : transported_building)->is_one_tile) {
        fly_to(TEMPORARY(Position(position.x, position.y, height + 0x300)),
               angles);
        put_at(&position, angles);
        if (building_to_place)
            light_on(building_to_place);
    } else {
        Position place(0, 0, 0);
        BYTE turned[3] = {(BYTE)building_heading, 0, 0};
        place.z = position.z;
        BuildingTransport *other = (BuildingTransport *)(CActive *)make_map_object(entry_id, player_part(), 1);
        let_go(first_helper);
        first_helper = other;
        place.x = (WORD)(position.x + cosine(building_heading + 0x40) * 384.0);
        place.y = (WORD)(position.y + sine(building_heading + 0x40) * 384.0);
        first_helper->begin_with_building(&place, turned, building_to_place, order_kind);
        first_helper->fly_to(TEMPORARY(Position(place.x, place.y, height + 0x300)),
                             turned);
        other = (BuildingTransport *)(CActive *)make_map_object(entry_id, player_part(), 1);
        let_go(second_helper);
        second_helper = other;
        place.x = (WORD)(position.x + cosine(building_heading - 0x6b) * 384.0);
        place.y = (WORD)(position.y + sine(building_heading - 0x6b) * 384.0);
        second_helper->begin_with_building(&place, turned, building_to_place, order_kind);
        second_helper->fly_to(TEMPORARY(Position(place.x, place.y, height + 0x300)),
                              turned);
        position.x = (WORD)(position.x + cosine(building_heading - 0x16) * 384.0);
        position.y = (WORD)(position.y + sine(building_heading - 0x16) * 384.0);
        fly_to(TEMPORARY(Position(position.x, position.y, height + 0x300)),
               angles);
        put_at(&position, angles);
        speed = order_kind == 2 ? entry_values[0x7c / 4] * 2 : entry_values[0x7c / 4];
        if (building_to_place)
            light_on(building_to_place);
    }
    return (building_to_place ? building_to_place->is_one_tile : transported_building->is_one_tile) ? 1 : 3;
}

void BuildingTransport::begin_with_building(const Position *position, const BYTE *angles,
                                            Building *building, int how)
{
    hold(building_to_place, building);
    put_at(position, angles);
    if (building_to_place)
        light_on(building_to_place);
    order_kind = how;
    state = 4;
    has_order = 0;
    if (how == 2)
        speed = entry_values[0x7c / 4] * 2;
    else
        speed = entry_values[0x7c / 4];
}

void BuildingTransport::own_move_to(const Position *position, const BYTE *angles)
{
    FlyingTransport::move_to(position, angles);
    if (beam)
        beam->follow_objects();
}

// --- between the base and the mission --------------------------------------

Transport *Transport::construct()
{
    FlyingTransport::construct();
    following_command = 0;
    carried_vehicles.elements = 0;
    carried_vehicles.grow_by = 0;
    carried_vehicles.room = 0;
    carried_vehicles.count = 0;
    set_vftable(&carried_vehicles, &VehicleArray::vftable);
    carried_object = 0;
    unloading_place.x = 0;
    unloading_place.y = 0;
    unloading_place.z = 0;
    set_vftable(this, &vftable);
    lowest_height_bit = -1;
    highest_height_bit = -1;
    destination_part = 0;
    transport_state = 3;
    set_changed();
    is_landed = 0;
    money = 0;
    loading_step = 3;
    return this;
}

Transport *Transport::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(carried_object);
    set_vftable(&carried_vehicles, &VehicleArrayBase::vftable);
    if (carried_vehicles.elements) {
        CountedObject **element = carried_vehicles.elements;
        for (int count = carried_vehicles.count; count; count--, element++)
            let_go(*element);
        deallocate(carried_vehicles.elements);
        carried_vehicles.elements = 0;
    }
    set_vftable(&carried_vehicles, &ArrayRoot::vftable);
    let_go(following_command);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Transport::own_read(Stream *stream)
{
    if (!FlyingTransport::own_read(stream))
        return 0;
    read_value(stream, lowest_height_bit);
    read_value(stream, transport_state);
    read_value(stream, state_ticks);
    read_value(stream, animation_frames_left);
    read_value(stream, animation_step);
    read_value(stream, loading_step);
    read_held(stream, following_command);
    stream->read_object((CountedObject **)&destination_part);
    if (!carried_vehicles.read(stream))
        stream->status = STATUS_MISUSE;
    read_held(stream, carried_object);
    if (!unloading_place.read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, is_landed);
    read_value(stream, money);
    read_value(stream, highest_height_bit);
    return 1;
}

int Transport::own_write(Stream *stream)
{
    if (!FlyingTransport::own_write(stream))
        return 0;
    write_value(stream, lowest_height_bit);
    write_value(stream, transport_state);
    write_value(stream, state_ticks);
    write_value(stream, animation_frames_left);
    write_value(stream, animation_step);
    write_value(stream, loading_step);
    stream->write_object(following_command);
    stream->write_object((CountedObject *)destination_part);
    if (!carried_vehicles.write(stream))
        stream->status = STATUS_MISUSE;
    stream->write_object(carried_object);
    if (!unloading_place.write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, is_landed);
    write_value(stream, money);
    write_value(stream, highest_height_bit);
    return 1;
}

void Transport::own_put_from_save()
{
    FlyingTransport::own_put_from_save();
    if (is_landed) {
        int y = position.tile_y();
        int x = position.tile_x();
        g_tiles[y][x] &= ~0x6000;
        g_tiles[y][x] |= 0x1000;
    }
    if (lowest_height_bit != -1) {
        for (int bit = 14; bit >= lowest_height_bit; bit--) {
            int y = position.tile_y();
            int x = position.tile_x();
            g_heights_taken[y][x] |= 1 << bit;
        }
    }
    if (highest_height_bit != -1) {
        for (int bit = highest_height_bit; bit >= 0; bit--) {
            int y = position.tile_y();
            int x = position.tile_x();
            g_heights_taken[y][x] |= 1 << bit;
        }
    }
}

void Transport::own_leave_map(int how)
{
    if (lowest_height_bit != -1) {
        for (int bit = 14; bit >= lowest_height_bit; bit--) {
            int y = position.tile_y();
            int x = position.tile_x();
            g_heights_taken[y][x] &= ~(1 << bit);
        }
        lowest_height_bit = -1;
    }
    if (highest_height_bit != -1) {
        for (int bit = highest_height_bit; bit >= 0; bit--) {
            int y = position.tile_y();
            int x = position.tile_x();
            g_heights_taken[y][x] &= ~(1 << bit);
        }
        highest_height_bit = -1;
    }
    highest_height_bit = -1;
    if (is_landed) {
        int y = position.tile_y();
        int x = position.tile_x();
        g_tiles[y][x] &= ~0x7000;
        is_landed = 0;
    }
    FlyingTransport::own_leave_map(how);
}

void Transport::own_release_all()
{
    clear(carried_object, g_null_object_unit_transport);
    clear(following_command, g_null_object_unit_transport);
    CActive::own_release_all();
}

// What it holds of the level let go of. The original guards each vehicle's
// leave_level: one that faults is passed over
void Transport::own_leave_level(Level *level)
{
    CActive::own_leave_level(level);
    if (carried_object && carried_object->player_part()->get_level() == level)
        clear(carried_object, g_null_object_unit_transport);
    if (following_command && following_command->target_object
        && static_cast<MapObject *>(following_command->target_object)->player_part()
        && static_cast<MapObject *>(following_command->target_object)->player_part()->get_level() == level)
        clear(following_command, g_null_object_unit_transport);
    int count = carried_vehicles.count;
    int i;
    for (i = 0; i < count; i++) {
        __try {
            static_cast<MapObject *>(carried_vehicles.elements[i])->leave_level(level);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    i = 0;
    while (i < count) {
        if (static_cast<MapObject *>(carried_vehicles.elements[i])->player_part()->get_level()
            == level) {
            if (player_part()->player->has_units_limit()) {
                player_part();
                int cost = counted_unit_cost(static_cast<CActive *>(carried_vehicles.elements[i]));
                if (cost > 0) {
                    PlayerPart *part = player_part();
                    part->player->give_back_units_limit(cost);
                }
            }
            List<Inline>::remove_at(&carried_vehicles, i);
            count--;
        } else {
            i++;
        }
    }
}

void Transport::own_be_destroyed()
{
    player_part()->vehicle_destroyed(this);
    if (player_part()->player->has_units_limit()) {
        int count = carried_vehicles.count;
        for (int i = 0; i < count; i++) {
            player_part();
            CActive *vehicle = static_cast<CActive *>(carried_vehicles.elements[i]);
            int cost = counted_unit_cost(vehicle);
            if (cost > 0) {
                PlayerPart *part = player_part();
                part->player->give_back_units_limit(cost);
            }
        }
    }
    carried_vehicles.set_size(0, -1, 1);
    if (is_landed) {
        int y = position.tile_y();
        int x = position.tile_x();
        g_tiles[y][x] &= ~0x7000;
        is_landed = 0;
    }
    CActive::own_be_destroyed();
}

int Transport::own_give_command(UnitCommand *command)
{
    switch (command->type) {
    case COMMAND_TRANSPORTER_UNLOAD:
    case COMMAND_TRANSPORTER_MOVE_TO_MISSION:
    case COMMAND_TRANSPORTER_MOVE_TO_MAIN_BASE:
    case COMMAND_TRANSPORTER_MOVE_TO_BASE_1:
    case COMMAND_TRANSPORTER_MOVE_TO_BASE_2:
        if ((transport_state == 3 && (loading_step == 4 || loading_step == 5 || loading_step == 6))
            || (transport_state == 4 && (loading_step == 8 || loading_step == 9 || loading_step == 10)))
            hold(following_command, command);
        else
            carry_out_command(command);
        return 1;
    case 0x14f:
        if (transport_state == 3 || transport_state == 4 || transport_state == 5) {
            if (money < 5000) {
                int money = 5000 - this->money;
                if (player_part()->money >= money)
                    money = 5000 - this->money;
                else
                    money = player_part()->money;
                if (money > 0) {
                    player_part()->take_back_added_money(money);
                    this->money += money;
                }
            }
            set_changed();
        }
        return 1;
    case 0x150:
        if (transport_state == 3 || transport_state == 4 || transport_state == 5) {
            if (money > 0) {
                player_part()->add_money(money);
                money = 0;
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
        if (g_heights_taken[y][x] & (1 << bit))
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
    if (transport->engine_flags & 4) {
        transport->set_frame(2, 0);
        transport->loading_step = STEP_THIRD_ON;
    } else {
        transport->set_changed();
        transport->loading_step = next_to_load(transport);
    }
}

// High enough: off the map, until it's due in the level it goes to
static __forceinline void leave_level(Transport *transport)
{
    transport->player_part()->add_transport_from_orbit(transport);
    transport->leave_map(2);
    transport->transport_state = TRANSPORT_AWAY;
    transport->set_changed();
    transport->state_ticks = transport->player_part()->time_between_parts(transport->player_part(), transport->destination_part);
}

static __forceinline void run_third_on(Transport *transport)
{
    int frame = transport->animation_frames[2] + 1;
    if (frame < transport->mesh->frames(2)) {
        transport->set_frame(2, frame);
    } else {
        transport->set_changed();
        transport->loading_step = next_to_load(transport);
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
    if (transport->destination_part && transport->destination_part->get_transport_centre())
        transport->destination_part->get_transport_centre()->set_changed();
}

// A vehicle that waits below is held, if no other transport is under this one
static __forceinline void look_for_vehicle(Transport *transport)
{
    if (!has_vehicle(transport->position.tile_x(), transport->position.tile_y()))
        return;
    CActive *vehicle = static_cast<CActive *>(transport->waiting_one());
    if (!vehicle)
        return;
    if (is_under(transport->position.tile_y(), transport->position.tile_x(), transport->lowest_height_bit
                 - 1)) {
        transport->move_aside();
        return;
    }
    transport->take_tile();
    hold(transport->carried_object, static_cast<MapObject *>(vehicle));
    CActive *held = static_cast<CActive *>(transport->carried_object);
    held->tell_served(transport->loading_frames() + 2);
    transport->make_sounds_once(1);
    transport->run(FRAMES_REACH);
    transport->loading_step = STEP_REACH_VEHICLE;
}

// The vehicle off the map and among those it carries, if it still waits there
static __forceinline void take_vehicle(Transport *transport)
{
    if (has_vehicle(transport->position.tile_x(), transport->position.tile_y())) {
        CountedObject *found = transport->waiting_one();
        CActive *vehicle = static_cast<CActive *>(transport->carried_object);
        if (found && found == vehicle) {
            int index = transport->carried_vehicles.count;
            transport->carried_vehicles.set_size(index + 1, -1, 1);
            hold(transport->carried_vehicles.elements[index], static_cast<CountedObject *>(vehicle));
            if (vehicle->get_leader())
                vehicle->set_leader(0, 1);
            vehicle->leave_map(2);
            transport->take_off();
            transport->carried_object->heading -= transport->heading;
            transport->mount_object(transport->carried_object,
                transport->carried_object->entry_values[VALUE_STANDS] == STANDS_FLYING);
            clear(transport->carried_object, g_null_object_unit_transport);
        }
    }
    transport->run(FRAMES_DRAW_IN);
    transport->loading_step = STEP_DRAW_IN;
}

// The command that came while it was busy with a vehicle
static __forceinline void follow_kept_command(Transport *transport)
{
    if (transport->following_command) {
        transport->carry_out_command(transport->following_command);
        clear(transport->following_command, g_null_object_unit_transport);
    }
}

static __forceinline void end_loading_one(Transport *transport)
{
    transport->leave_tile();
    transport->set_frame(3, 0);
    if (transport->mounted_object(0)) {
        static_cast<PlacedObject *>(transport->mounted_object(0))->cover = 0;
        transport->unmount_object(0);
    }
    if (transport->mounted_object(1)) {
        static_cast<PlacedObject *>(transport->mounted_object(1))->cover = 0;
        transport->unmount_object(1);
    }
    if (transport->carried_vehicles.count == 1)     // the first: now it can unload
        transport->set_changed();
    transport->loading_step = next_to_load(transport);
    follow_kept_command(transport);
}

static __forceinline void tick_loading(Transport *transport)
{
    switch (transport->loading_step) {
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
        if (transport->animation_frames_left > 0)
            transport->step();
        else
            transport->loading_step = STEP_TAKE_VEHICLE;
        break;
    case STEP_TAKE_VEHICLE:
        take_vehicle(transport);
        break;
    case STEP_DRAW_IN:
        if (transport->animation_frames_left > 0)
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
    if (is_under(y, x, transport->lowest_height_bit - 1)) {
        transport->move_aside();
        return;
    }
    g_tiles[y][x] = g_tiles[y][x] & ~0x6000 | 0x1000;
    transport->is_landed = 1;
    transport->take_tile();
    transport->make_sounds_once(1);
    transport->run(FRAMES_LOWER);
    transport->loading_step = STEP_LOWER_VEHICLE;
    transport->take_off();
    if (transport->carried_vehicles.count > 0) {
        MapObject *vehicle = static_cast<MapObject *>(
            transport->carried_vehicles.elements[transport->carried_vehicles.count - 1]);
        vehicle->heading = transport->mesh->mesh_slots[8].direction;
        transport->mount_object(vehicle, vehicle->entry_values[VALUE_STANDS] == STANDS_FLYING);
    }
}

static __forceinline void let_vehicle_go(Transport *transport)
{
    int count = transport->carried_vehicles.count;
    if (count > 0) {
        transport->put_vehicle_down((Vehicle *)transport->carried_vehicles.elements[count - 1]);
        List<Inline>::remove_at(&transport->carried_vehicles, transport->carried_vehicles.count - 1);
    }
    transport->take_off();
    transport->run(FRAMES_DRAW_IN_EMPTY);
    transport->loading_step = STEP_DRAW_IN_EMPTY;
}

static __forceinline void end_unloading_one(Transport *transport)
{
    transport->set_frame(3, 0);
    if (transport->carried_vehicles.count == 0) {
        transport->transport_state = TRANSPORT_EMPTIED;
        transport->state_ticks = 100;
        transport->set_changed();
    } else {
        transport->loading_step = STEP_WAIT_FOR_ROOM;
    }
    follow_kept_command(transport);
}

static __forceinline void tick_unloading(Transport *transport)
{
    switch (transport->loading_step) {
    case STEP_WAIT_FOR_ROOM:
        begin_lowering(transport);
        break;
    case STEP_LOWER_VEHICLE:
        if (transport->animation_frames_left > 0)
            transport->step();
        else
            transport->loading_step = STEP_LET_VEHICLE_GO;
        break;
    case STEP_LET_VEHICLE_GO:
        let_vehicle_go(transport);
        break;
    case STEP_DRAW_IN_EMPTY:
        if (transport->animation_frames_left > 0)
            transport->step();
        else
            end_unloading_one(transport);
        break;
    }
}

// A tick, by its state: 0 while it's away and not due yet
int Transport::own_tick(int bits)
{
    if (++animation_frames[0] == mesh->frames(0))
        animation_frames[0] = 0;
    switch_lights_by_time();
    switch (transport_state) {
    case TRANSPORT_LANDING:
        animate_landing(-1);
        if (!tick_down()) {
            begin_loading(this);
            report_landing(this);
        }
        break;
    case TRANSPORT_LEAVING:
        animate_landing(1);
        if (!tick_up())
            ::leave_level(this);
        break;
    case TRANSPORT_AWAY:
        if (state_ticks-- > 0
            || (destination_part->is_base != 2 && !destination_part->get_transport_centre()))
            return 0;
        break;
    case TRANSPORT_LOADING:
        animate_landing(1);
        fade();
        tick_loading(this);
        break;
    case TRANSPORT_UNLOADING:
        animate_landing(1);
        fade();
        tick_unloading(this);
        break;
    case TRANSPORT_EMPTIED:
        animate_landing(1);
        fade();
        if (state_ticks-- <= 0) {
            transport_state = TRANSPORT_LOADING;
            loading_step = STEP_LOOK_FOR_VEHICLE;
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

// command_to_level's statics
extern "C" BYTE LSDAT_007aaf9c;                 // bit 0: the first is made, bit 1: the second
STATIC_TEXT(g_command_move_to_base_s_description_text, destruct_command_move_to_base_s_description_text)  // "to a base's level", with its name
STATIC_TEXT(LSDAT_007aaf94, destruct_command_name)  // the command's name

// The command that sends it to a level, by what its player has there: the
// mission, its own base or one of the two others; the mission's where it has
// nothing
MenuCommand Transport::command_to_level(int level)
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
                       && part->player->get_base_part()->get_level_index() == 1)) {
            command = 0x14d;
            key = "translateCommandMoveToBase1";
        } else {
            command = 0x14e;
            key = "translateCommandMoveToBase2";
        }
        START_STATIC(g_command_move_to_base_s_description_text, LSDAT_007aaf9c, 1,
                     destruct_command_move_to_base_s_description_text)
        START_STATIC(LSDAT_007aaf94, LSDAT_007aaf9c, 2, destruct_command_name)
        if (!g_command_move_to_base_s_description_text.buffer->length)
            look_up_text(&g_command_move_to_base_s_description_text,
                         "translateCommandMoveToBase_sDescription");
        LocalText description;
        LocalText name;
        look_up_text(&name, g_levels[level]->name_key.buffer->text);
        format_wide(&description, g_command_move_to_base_s_description_text.buffer->text, name.buffer->text);
        look_up_text(&LSDAT_007aaf94, key);
        return MenuCommand(command, level, g_characters_by_key[command], LSDAT_007aaf94.buffer->text,
                           0, description.buffer->text, 0, 1);
    }
    return MenuCommand(0x14b, "translateCommandMoveToMission",
                       "translateCommandMoveToMissionDescription",
                       level_index(player_part()->player->get_mission_part()->get_level()));
}

// Whether its player has a part in a level that it can go to: one with a
// place for transports, or another's base
#define CAN_GO_TO(level)                                                        \
    (g_levels[level] && player_part()->player->has_part_at(level)               \
     && player_part()->player->part_in(level)                                   \
     && (player_part()->player->part_in(level)->is_base == 2                    \
         || player_part()->player->part_in(level)->get_transport_centre()))

void Transport::own_add_script_commands(SelectionCommandArray *menu)
{
    int level;
    switch (transport_state) {
    case 1:
    case 2:
        for (level = 0; level < 4; level++) {
            if (CAN_GO_TO(level)
                && (transport_state == 1
                        ? player_part()->player->part_in(level) != player_part()
                        : player_part()->player->part_in(level) != destination_part))
                menu->add(command_to_level(level));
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
                menu->add(command_to_level(level));
        }
        if (money < 5000)
            menu->add(MenuCommand(0x14f, "translateCommandGetMoneyToTransporter",
                                  "translateCommandGetMoneyToTransporterDescription", 0));
        if (money > 0)
            menu->add(MenuCommand(0x150, "translateCommandPutMoneyFromTransporter",
                                  "translateCommandPutMoneyFromTransporterDescription", 0));
        break;
    }
}

void Transport::own_place_and_facing(Position *position, int *heading)
{
    position->copy(this->position);
    *heading = this->heading;
}

// Above it, 0x1000 up but 0x1f00 at most, to come down to its entry's value
// 0x88 over the ground
void Transport::come_down_to(Building *building)
{
    Position below(0, 0, 0);
    Position above(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    int direction;
    building->transport_waiting_place(&below, &direction);
    above.x = below.x;
    above.y = below.y;
    int z = below.z + 0x1000;
    above.z = 0x1f00;
    if (z < 0x1f00)
        above.z = z;
    below.z += (WORD)entry_values[0x88 / 4];
    angles[0] = (BYTE)direction;
    fly_to(&below, angles);
    set_seen_by(building->players_seeing());
    put_at(&above, angles);
    transport_state = 1;
    set_changed();
}

int Transport::can_take_vehicle()
{
    if (carried_vehicles.count < (int)entry_values[0x84 / 4] && (transport_state == 3 || transport_state == 5))
        return 1;
    return 0;
}

int Transport::loading_frames()
{
    int a = entry_values[0x8c / 4];
    int b = entry_values[0x90 / 4];
    if (b > a)
        return b - a;
    return a - b;
}

void Transport::put_vehicle_down(Vehicle *vehicle)
{
    BYTE angles[3] = {heading, tilt, roll};
    int y = position.tile_y();
    int x = position.tile_x();
    g_tiles[y][x] &= ~0x7000;
    is_landed = 0;
    if (highest_height_bit != -1) {
        for (int bit = highest_height_bit; bit >= 0; bit--) {
            int y = position.tile_y();
            int x = position.tile_x();
            g_heights_taken[y][x] &= ~(1 << bit);
        }
        highest_height_bit = -1;
    }
    highest_height_bit = -1;
    angles[0] += mesh->mesh_slots[8].direction;
    angles[0] &= 0xe0;
    vehicle->put_down_at(&position, angles, player_part());
    vehicle->set_seen_by(players_seeing());
    vehicle->look_around_called();
    UnitCommand *command = make_command(COMMAND_MOVE);
    command->parameters[0] = (BYTE)unloading_place.x;
    command->parameters[1] = (BYTE)unloading_place.y;
    command->parameters[2] = 0;
    vehicle->give_command(command);
    release(command);
}

int Transport::come_to_destination()
{
    Position below(0, 0, 0);
    Position above(0, 0, 0);
    BYTE angles[3] = {0, 0, 0};
    give_to_part(destination_part);
    Building *building = destination_part->get_transport_centre();
    if (!building) {
        if (destination_part->is_base == 2)
            building = destination_part->get_or_make_transport_centre();
        if (!building)
            return 0;
    }
    destination_part = 0;
    int direction;
    building->transport_waiting_place(&below, &direction);
    above.x = below.x;
    above.y = below.y;
    int z = below.z + 0x1000;
    above.z = 0x1f00;
    if (z < 0x1f00)
        above.z = z;
    below.z += (WORD)entry_values[0x88 / 4];
    angles[0] = (BYTE)direction;
    fly_to(&below, angles);
    set_seen_by(building->players_seeing());
    if (!(flags & FLAG_ON_MAP) || position.x != above.x || position.y != above.y) {
        ++references;
        if (flags & FLAG_ON_MAP)
            place_at(&position, &heading, 2);
        put_at(&above, angles);
        if (--references == 0) {
            if (flags & FLAG_LIVE)
                release_held();
            if (this)
                deleting_destructor(1);
        }
    }
    transport_state = 1;
    set_changed();
    return 1;
}

void Transport::carry_out_command(UnitCommand *command)
{
    switch (command->type) {
    case COMMAND_TRANSPORTER_UNLOAD:
        if (transport_state == 3 && carried_vehicles.count > 0) {
            transport_state = 4;
            set_changed();
            loading_step = 7;
            find_unloading_place();
        }
        break;
    case COMMAND_TRANSPORTER_MOVE_TO_MISSION:
    case COMMAND_TRANSPORTER_MOVE_TO_MAIN_BASE:
    case COMMAND_TRANSPORTER_MOVE_TO_BASE_1:
    case COMMAND_TRANSPORTER_MOVE_TO_BASE_2: {
        int level = command->parameters[0];
        PlayerPart *own = player_part();
        if (!own->player->has_part_at(level) || !transport_state)
            break;
        Player *player = player_part()->player;
        PlayerPart *part = player->part_in(level);
        if (!part)
            break;
        if (part == player_part()) {
            if (transport_state != 2 || !player_part()->get_transport_centre())
                break;
            Position position(this->position.x, this->position.y, this->position.z);
            position.z = g_ground_height[position.tile_y()][position.tile_x()]
                               + (WORD)entry_values[0x88 / 4];
            fly_to(&position, &heading);
            transport_state = 1;
            set_changed();
            destination_part = 0;
            break;
        }
        destination_part = part;
        if (transport_state == 2) {
            set_changed();
            break;
        }
        rise();
        if ((engine_flags & 4) && animation_frames[2] > 0) {
            transport_state = 3;
            loading_step = 1;
        } else {
            set_changed();
            transport_state = 2;
        }
        if (mounted_object(0))
            unmount_object(0);
        if (mounted_object(1))
            unmount_object(1);
        break;
    }
    }
}

void Transport::give_to_part(PlayerPart *part)
{
    take_off();
    set_frame(3, 0);
    animation_frames[2] = 0;
    set_player_part(part);
    destination_part = part;
    for (int i = 0; i < carried_vehicles.count; i++)
        ((MapObject *)carried_vehicles.elements[i])->set_player_part(part);
}

int Transport::tick_down()
{
    fade();
    if (position.z - speed <= target_position.z) {
        if (!take_heights(target_position.z)) {
            move_aside();
            return 1;
        }
        place_at(TEMPORARY(Position(position.x, position.y, target_position.z)), &heading, 3);
        return 0;
    }
    if (!take_heights(position.z - speed)) {
        move_aside();
        int over = position.z -
                   (g_height_halves[position.tile_y()][position.tile_x()] & 0xfff) * 2 - speed;
        if (over / 64 < 15)
            return 1;
        place_at(TEMPORARY(Position(position.x, position.y, position.z - speed)), &heading, 3);
        return 1;
    }
    place_at(TEMPORARY(Position(position.x, position.y, position.z - speed)), &heading, 3);
    return 1;
}

int Transport::tick_up()
{
    fade();
    if (position.z + speed < target_position.z) {
        if (take_heights(position.z + speed))
            place_at(TEMPORARY(Position(position.x, position.y, position.z + speed)), &heading, 3);
        return 1;
    }
    if (take_heights(target_position.z)) {
        place_at(TEMPORARY(Position(position.x, position.y, target_position.z)), &heading, 3);
        return 0;
    }
    return 1;
}

int Transport::take_heights(int height)
{
    int y = position.tile_y();
    int x = position.tile_x();
    int level = (height - (g_height_halves[y][x] & 0xfff) * 2) / 64;
    if (level < 0)
        level = 0;
    else if (level >= 15)
        level = 14;
    if (level == lowest_height_bit || level < 2)
        return 1;
    if (lowest_height_bit == -1) {
        if (g_heights_taken[y][x] & 1 << level)
            return 0;
    } else if (level < lowest_height_bit) {
        if (g_heights_taken[y][x] & 1 << level)
            return 0;
    }
    int bit;
    if (lowest_height_bit != -1)
        for (bit = 14; bit >= lowest_height_bit; bit--)
            g_heights_taken[y][x] &= ~(1 << bit);
    lowest_height_bit = level;
    for (bit = 14; bit >= lowest_height_bit; bit--)
        g_heights_taken[y][x] |= 1 << bit;
    return 1;
}

// Whether a vehicle is down and still: it doesn't fly, or it has landed and
// folded its wings
static __forceinline int landed(Vehicle *vehicle)
{
    return !vehicle->flies() ||
           (vehicle->is_down() &&
            !((vehicle->entry_values[VALUE_MOVES] & MOVES_MASK) == MOVES_WITH_ROTOR
                && vehicle->rotor_speed / 6 != 0));
}

int Transport::find_waiting_vehicle(CountedObject **object)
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
    clear(*object, g_null_object_unit_transport);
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

void Transport::move_aside()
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
        int height = lowest_height_bit;
        while (--height >= 0)
            if (vehicle->takes_height(height))
                break;
        if (height < 0)
            continue;
        if (tiles_apart(unloading_place, x, y) > 10)
            find_unloading_place();
        Position to;
        if (tiles_apart(unloading_place, x, y) > 10) {
            to.x = x + 5;
            to.y = y;
        } else {
            to.x = unloading_place.x;
            to.y = unloading_place.y;
        }
        UnitCommand *given = (UnitCommand *)vehicle->command_in_hand.object;
        if (!(vehicle->command_flags & 3) && commands.count < 10 && given &&
            given->type == COMMAND_ENTER && given->target_object == this) {
            UnitCommand *first = move_command(to);
            vehicle->take_command(first);
            UnitCommand *second = make_command(COMMAND_BEGIN_QUICK_RECORD);
            vehicle->take_command(second);
            UnitCommand *third = make_command(COMMAND_ENTER);
            hold(third->target_object, (CountedObject *)this);
            vehicle->take_command(third);
            UnitCommand *fourth = make_command(COMMAND_END_QUICK_RECORD);
            vehicle->take_command(fourth);
            release(fourth);
            release(third);
            release(second);
            release(first);
        } else {
            if (given && given->type == COMMAND_MOVE && given->parameters[0] == (BYTE)unloading_place.x &&
                given->parameters[1] == (BYTE)unloading_place.y)
                continue;
            UnitCommand *command = move_command(to);
            vehicle->give_command(command);
            release(command);
        }
    }
}

void Transport::find_unloading_place()
{
    Position place(0, 0, 0);
    int direction;
    Building *own = player_part()->get_transport_centre();
    if (own) {
        own->transport_waiting_place(&place, &direction);
        if (place.x == position.x && place.y == position.y) {
            own->get_exit_target(&unloading_place);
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
            first_object_on(x, y, 0, (CountedObject **)&building);
            if (building && building->player_part() && same_part(building)
                && IS_A(building, OBJECT_BUILDING)
                && building->building_kind == BUILDING_TRANSPORT_CENTER) {
                building->transport_waiting_place(&place, &direction);
                if (place.x == position.x && place.y == position.y) {
                    building->get_exit_target(&unloading_place);
                    done = 1;
                    break;
                }
            }
        }
    }
    if (!done) {
        const RECT *edges = &player_part()->get_level()->edges;
        find_free_tile_ahead(position.tile_x(), position.tile_y(), position.z >> 13, heading, 3, 0,
                             edges, &unloading_place);
    }
    release(building);
}
