// The vehicles (Vehicle, src/vehicle.h): what the script natives ask
// of them (where to go, what to fire at, where to be
// supplied), the actions taken up, the
// destination, and the tile a vehicle is in or steps to. The steps
// themselves are in src/vehiclemove.cpp.
#include <windows.h>
#include "address.h"
#include "vehicle.h"
#include "angles.h"
#include "building.h"
#include "mesh.h"
#include "player.h"
#include "unitbase.h"
#include "weapon.h"
#include "resize.h"
#include "serial.h"
#include "buildingkind.h"
#include "objectkind.h"
#include "equipment.h"
#include "objectflags.h"
#include "unitvalues.h"
#include "unitactions.h"
#include "vehiclebits.h"

// The null object the vehicles store in a slot they clear: 0, in .rdata
static CountedObject *const g_null_object_vehicle = 0;

// The angle of a slope, in 256ths of a turn: by 256 times the slope, -256 to
// 256
extern "C" const int g_arc_tangents[257];

// What own_next_tile_x found: the angle, the layer, y and x. The three after it
// return the rest
extern "C" int g_next_tile_angle;
extern "C" int g_next_tile_layer;
extern "C" int g_next_tile_y;
extern "C" int g_next_tile_x;

// And what own_find_supply_place and own_supply_exit_x did: the layer, y and x
extern "C" int g_supply_place_layer;
extern "C" int g_supply_place_y;
extern "C" int g_supply_place_x;
extern "C" int g_supply_exit_layer;
extern "C" int g_supply_exit_y;
extern "C" int g_supply_exit_x;

// A weapon among the mounts
static inline int is_weapon(MapObject *object)
{
    return IS_A(object, OBJECT_WEAPON);
}

static inline int is_mount_802(MapObject *object)
{
    return (object->class_bits() & 0x802) == 0x802;
}

static inline int is_building(CountedObject *object)
{
    return IS_A(object, OBJECT_BUILDING);
}

// How high an object's mesh is, in its first cell
static inline short height(MapObject *object)
{
    return object->mesh->footprint_heights[0];
}

// The way out of a tile that has an angle
static inline int way_of(BYTE angle)
{
    int way = 0;
    while (1) {
        if (g_tile_ways[way].angle == angle)
            break;
        ++way;
    }
    return way;
}

// The angle from a point to another: 0 up, 0x40 right
static inline int angle_to(int from_x, int from_y, int to_x, int to_y)
{
    int x = to_x - from_x;
    int y = to_y - from_y;
    if (!y)
        return x < 0 ? 0xc0 : 0x40;
    if (!x)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return g_arc_tangents[y * 256 / x] + 0x40;
            return 0x80 - g_arc_tangents[x * 256 / y];
        }
        if (x > -y)
            return 0x40 - g_arc_tangents[-(y * 256 / x)] & 0xff;
        return g_arc_tangents[-(x * 256 / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - g_arc_tangents[-(y * 256 / x)];
        return g_arc_tangents[-(x * 256 / y)] + 0x80;
    }
    if (x < y)
        return g_arc_tangents[y * 256 / x] + 0xc0;
    return 0x100 - g_arc_tangents[x * 256 / y];
}

// An angle by its high three bits, up from the last of the low ones
static inline int eighth(int angle)
{
    if ((angle & 0x1f) < 15)
        return angle & 0xe0;
    return (BYTE)((angle & 0xe0) + 0x20);
}

// Made, let go of

int Vehicle::own_make_from_entry(int entry)
{
    if (!CActive::own_make_from_entry(entry))
        return 0;
    leader = 0;
    top_height = mesh->footprint_heights[0];
    return 1;
}

void Vehicle::own_release_held()
{
    ScriptedUnit::own_release_held();
}

void Vehicle::own_release_all()
{
    replace_effects(moving_effects, -1, NO_PLACE, NO_PLACE, 1, 1);
    replace_effects(ground_effects, -1, NO_PLACE, NO_PLACE, 1, 1);
    clear(followed_object, g_null_object_vehicle);
    ScriptedUnit::own_release_all();
}

void Vehicle::own_leave_level(Level *level)
{
    ScriptedUnit::own_leave_level(level);
    if (followed_object && followed_object->player_part() && followed_object->player_part()->get_level()
        == level) {
        clear(followed_object, g_null_object_vehicle);
    }
}

int Vehicle::own_move_to_tile(int x, int y, int z, int facing)
{
    ++references;
    leave_map(0);
    put_at_tile(x, y, z, facing, 1);
    this->give_up();
    return 1;
}

// Disabled: one that flies falls to its end

void Vehicle::own_disable()
{
    if (flies() && !is_down())
        take_hit(&position, 0, 0x7fff, 3);
    else
        CActive::disable();
}

void Vehicle::own_change_player(PlayerPart *part, int given)
{
    PlayerPart *old = player_part();
    if (!old->is_friend(part)) {
        switch (action_state) {
        case VEHICLE_MOVES:
        case VEHICLE_TURNS: {
            int x, y, z;
            BYTE angle;
            end_way_at_next_tile(&x, &y, &z, &angle);
            set_state(VEHICLE_MOVES);
            break;
        }
        case 4:
        case 5:
            set_state(VEHICLE_LEAVES_SUPPLY);
            break;
        case 6:
            set_state(VEHICLE_ENDS_WAITING);
            break;
        }
    }
    player_part()->remove_vehicle(this, given ? 2 : 1);
    ScriptedUnit::own_change_player(part, given);
    player_part()->add_vehicle(this, given ? 3 : 2, 0);
}

// The action asked for taken up; without one, the vehicle stops

void Vehicle::own_take_up_action()
{
    int asked = asked_action.action;
    if (asked >= ACTION_MOVE && asked <= ACTION_ENTER_SUPPLY) {
        if (action_state == VEHICLE_IDLE || action_state > VEHICLE_WAITS
            && action_state <= VEHICLE_ENDS_WAITING) {
            take_up_movement();
            return;
        }
    } else if (action_state >= VEHICLE_MOVES && action_state <= VEHICLE_ENDS_WAITING) {
        switch (action_state) {
        case VEHICLE_MOVES:
        case VEHICLE_TURNS: {
            int x, y, z;
            BYTE angle;
            end_way_at_next_tile(&x, &y, &z, &angle);
            set_state(VEHICLE_MOVES);
            break;
        }
        case 4:
        case 5:
            set_state(VEHICLE_LEAVES_SUPPLY);
            break;
        case 6:
            set_state(VEHICLE_ENDS_WAITING);
            break;
        }
        return;
    }
    ScriptedUnit::take_up_action();
}

void Vehicle::own_stop_action()
{
    ScriptedUnit::stop_action();
    switch (action_state) {
    case VEHICLE_MOVES:
    case VEHICLE_TURNS: {
        int x, y, z;
        BYTE angle;
        end_way_at_next_tile(&x, &y, &z, &angle);
        set_state(VEHICLE_MOVES);
        break;
    }
    case 4:
    case 5:
        set_state(VEHICLE_LEAVES_SUPPLY);
        break;
    case 6:
        set_state(VEHICLE_ENDS_WAITING);
        break;
    }
}

// Turned to an angle

static inline void turn(Vehicle *vehicle, BYTE angle)            // start_turn_to's
{
    vehicle->set_destination(-1, -1, -1, angle, 0xff, -1);
    if (!(vehicle->flags & FLAG_MOVING)) {
        if (vehicle->flies())
            vehicle->begin_next_step_in_air();
        else
            vehicle->begin_next_step();
    }
}

static inline void turn_at(Vehicle *vehicle, BYTE angle, WORD height)            // turn_in_place's
{
    if (vehicle->flies()) {
        vehicle->set_destination(-1, -1, 1, angle, 0xff, -1);
        vehicle->destination_height = height;
        vehicle->flags |= FLAG_KEEPS_HEIGHT;
        vehicle->begin_next_step_in_air();
        return;
    }
    turn(vehicle, angle);
}

void Vehicle::take_up_movement()
{
    UnitAction action;
    action.action_object.object = 0;
    action.copy(asked_action);
    asked_action.action = 0;
    clear(asked_action.action_object.object, g_null_object_vehicle);
    switch (action.action) {
    case ACTION_MOVE:
        set_destination(action.x, action.y, action.z, 0xff, 0xff, -1);
        set_gives_way(1);
        set_state(VEHICLE_MOVES);
        break;
    case ACTION_MOVE_EXACTLY:
        set_destination(action.x, action.y, action.z, 0xff, 0xf1, -1);
        set_gives_way(1);
        set_state(VEHICLE_MOVES);
        break;
    case ACTION_LAND_AT:
        if (flies())
            set_destination(action.x, action.y, 1, (BYTE)action.value, 0xff, -1);
        else
            set_destination(action.x, action.y, action.z, (BYTE)action.value, 0xff, -1);
        set_gives_way(1);
        set_state(VEHICLE_MOVES);
        break;
    case ACTION_LAND_EXACTLY_AT:
        if (flies())
            set_destination(action.x, action.y, 1, (BYTE)action.value, 0xf1, -1);
        else
            set_destination(action.x, action.y, action.z, (BYTE)action.value, 0xf1, -1);
        set_gives_way(1);
        set_state(VEHICLE_MOVES);
        break;
    case ACTION_FLY_TO:
        if (flies())
            set_destination(action.x, action.y, 2, 0xff, 0xff, -1);
        else
            set_destination(action.x, action.y, action.z, 0xff, 0xff, -1);
        set_gives_way(1);
        set_state(VEHICLE_MOVES);
        break;
    case ACTION_FLY_EXACTLY_TO:
        if (flies())
            set_destination(action.x, action.y, 2, 0xff, 0xf1, -1);
        else
            set_destination(action.x, action.y, action.z, 0xff, 0xf1, -1);
        set_gives_way(1);
        set_state(VEHICLE_MOVES);
        break;
    case ACTION_MOVE_STEPS:
        if (flies())
            set_destination(action.x, action.y, 2, 0xff, 0xff, action.value);
        else
            set_destination(action.x, action.y, action.z, 0xff, 0xff, action.value);
        set_gives_way(1);
        set_state(VEHICLE_MOVES);
        break;
    case ACTION_TURN:
        set_destination(-1, -1, -1, (BYTE)action.value, 0xff, -1);
        set_state(VEHICLE_TURNS);
        break;
    case ACTION_STOP: {
        int x, y, z;
        BYTE angle;
        end_way_at_next_tile(&x, &y, &z, &angle);
        set_gives_way(1);
        set_state(VEHICLE_MOVES);
        break;
    }
    case 11:
        if (flies()) {
            set_gives_way(1);
            set_destination(-1, -1, 1, 0xff, 0xff, -1);
            set_state(VEHICLE_MOVES);
        }
        break;
    case 12:
        if (flies()) {
            CountedObject *object = 0;
            first_object_on(tile_x(), tile_y(), layer(), &object);
            if (object) {
                if (is_building(object)
                    && ((Building *)object)->building_kind == BUILDING_SUPPLY_CENTER) {
                    Position position(0, 0, 0);
                    int angle;
                    ((Building *)object)->get_landing_tile(&position, &angle);
                    if (!((this->position.x ^ position.x) & ~0xff)
                        && !((this->position.y ^ position.y) & ~0xff)
                        && !((position.z ^ this->position.z) & 0xe000)) {
                        turn_at(this, angle, position.z);
                        set_state(VEHICLE_ENTERS_SUPPLY);
                    }
                }
                let_go(object);
            }
        }
        break;
    }
    let_go(action.action_object.object);
}

int Vehicle::tick_move()
{
    if (!flies()) {
        if (move_on_ground())
            return 1;
        begin_next_step();
    } else if ((entry_values[VALUE_MOVES] >> GOES_SHIFT & 7) == GOES_IN_AIR
        || (entry_values[VALUE_MOVES] >> GOES_SHIFT & 7) == GOES_IN_AIR_4) {
        if (move_on_in_air())
            return 1;
        begin_next_step_in_air();
    } else if (move_on_as_kind_5()) {
        return 1;
    }
    return flags >> 12 & 1;
}

void Vehicle::forget_height_to_keep()
{
    flags &= ~FLAG_KEEPS_HEIGHT;
}

// By the kind of thing a click is on, what it would do: 8 and 9 with
// weapons, 16 without one

void Vehicle::own_set_cursors(CursorTable *cursors)
{
    if (entry_values[VALUE_SPEED_1] > 0 && !entry_values[VALUE_SPEED_IN_AIR]) {
        cursors->cursors.cursor_by_target[0] = 8;
        cursors->cursors.cursor_by_target[2] = 8;
        cursors->cursors.cursor_by_target[5] = 8;
        cursors->cursors.cursor_by_target[28] = 9;
        cursors->cursors.cursor_by_target[30] = 9;
        cursors->cursors.cursor_by_target[32] = 9;
        cursors->cursors.cursor_by_target[62] = 8;
        cursors->cursors.cursor_by_target[33] = 9;
        cursors->cursors.cursor_by_target[34] = 9;
        cursors->cursors.cursor_by_target[35] = 10;
        cursors->cursors.cursor_by_target[36] = 10;
        cursors->cursors.cursor_by_target[55] = 9;
    }
    if (entry_values[VALUE_SPEED_ON_WATER] > 0)
        cursors->cursors.cursor_by_target[3] = 8;
    if (entry_values[VALUE_SPEED_ON_WATER_2] > 0)
        cursors->cursors.cursor_by_target[4] = 8;
    if (entry_values[VALUE_SPEED_IN_AIR] > 0) {
        cursors->cursors.cursor_by_target[0] = 8;
        cursors->cursors.cursor_by_target[1] = 8;
        cursors->cursors.cursor_by_target[2] = 8;
        cursors->cursors.cursor_by_target[3] = 8;
        cursors->cursors.cursor_by_target[4] = 8;
        cursors->cursors.cursor_by_target[5] = 8;
        cursors->cursors.cursor_by_target[62] = 8;
        cursors->cursors.cursor_by_target[35] = 10;
        cursors->cursors.cursor_by_target[36] = 10;
        cursors->cursors.cursor_by_target[55] = 9;
    }
    if (weapon_flags & 1) {
        cursors->cursors.cursor_by_target[16] = 16;
        cursors->cursors.cursor_by_target[17] = 16;
        cursors->cursors.cursor_by_target[18] = 16;
        cursors->cursors.cursor_by_target[19] = 16;
        cursors->cursors.cursor_by_target[20] = 16;
        cursors->cursors.cursor_by_target[21] = 16;
        cursors->cursors.cursor_by_target[26] = 16;
        cursors->cursors.cursor_by_target[27] = 16;
        cursors->cursors.cursor_by_target[59] = 16;
    }
}

void Vehicle::own_show_on_tiles(int shown)
{
    int x = tile_x();
    int y = tile_y();
    int z = layer();
    show_on_tile(flies() ? 0x20 : 0x10, x, y, z, shown);
}

int Vehicle::FUN_004a92a0()
{
    return flies();
}

int Vehicle::own_is_flier_down()
{
    return flies() && is_down();
}

// The destination

void Vehicle::set_destination(int x, int y, int z, BYTE angle, BYTE flags, int steps)
{
    if (x < 0) {
        x = tile_x();
        y = tile_y();
        if (!flies())
            z = layer();
    }
    if (flies() && z < 0)
        z = 0;
    destination_x = x;
    destination_y = y;
    destination_flags = destination_flags & ~0xf0 | (BYTE)(angle & 0xf0);
    if (!flies())
        destination_flags = destination_flags & ~DESTINATION_LAYER | (z ? 2 : 0);
    else
        destination_flags = destination_flags & ~3 | z;
    if (flags & 4)
        destination_flags |= DESTINATION_NEAR_ENOUGH;
    else
        destination_flags &= ~DESTINATION_NEAR_ENOUGH;
    if (flags & 8)
        destination_flags |= DESTINATION_CAN_CHANGE;
    else
        destination_flags &= ~DESTINATION_CAN_CHANGE;
    if (flags & 2)
        destination_flags |= DESTINATION_GIVES_WAY;
    else
        destination_flags &= ~DESTINATION_GIVES_WAY;
    if (flags & 1)
        destination_flags |= 0x200;
    else
        destination_flags &= ~0x200;
    if (steps < 0)
        destination_flags |= DESTINATION_ANY_STEPS;
    else
        destination_flags = destination_flags & 0x7ff | steps << 12;
    if (!step_x && !step_y && !step_turn && !step_frames && !step_z)
        step_ticks_left = 1;
}

void Vehicle::end_way_at_next_tile(int *x, int *y, int *z, BYTE *angle)
{
    if (find_next_tile(x, y, z, angle)) {
        int way = (int)this->way & 7;
        int next_y = *y;
        int next_x = *x;
        step(next_x, next_y, way);
        set_footprint_tiles(0, next_x, next_y, *z, 0);
        flags &= ~FLAG_NEXT_TILE_TAKEN;
    }
    destination_x = *x;
    destination_y = *y;
    destination_flags = destination_flags & ~0xf0 | (BYTE)(*angle & 0xf0);
    if (!flies())
        destination_flags = destination_flags & ~DESTINATION_LAYER | (*z ? 2 : 0);
}

// The tile it's in, or the one it steps to (bit 0x2000 of +4). 1: it hasn't
// left the first yet, and could stay

int Vehicle::find_next_tile(int *x, int *y, int *z, BYTE *angle)
{
    *x = position.x;
    *y = position.y;
    *z = position.z;
    *x >>= 8;
    *y >>= 8;
    *z >>= 13;
    *angle = step_end_heading;
    if (!flies()) {
        if (flags & FLAG_NEXT_TILE_TAKEN) {
            step(*x, *y, (int)way & 7);
            if (step_turn && step_curve == -1 && !(flags & (FLAG_WAITS_FOR_ROOM | FLAG_MAKES_ROOM))) {
                *x = position.x;
                *y = position.y;
                *z = position.z;
                *x >>= 8;
                *y >>= 8;
                *z >>= 13;
                return 1;
            }
            *angle = g_tile_ways[(int)way & 7].angle;
        }
    } else if (flags & FLAG_NEXT_TILE_TAKEN) {
        step(*x, *y, (int)way & 7);
    }
    return 0;
}

int Vehicle::steps_to(int x, int y, int z)
{
    if (flags & FLAG_NEXT_TILE_TAKEN && layer() == z) {
        int next_x = tile_x();
        int next_y = tile_y();
        step(next_x, next_y, (int)way & 7);
        if (next_x == x && next_y == y)
            return 1;
    }
    return 0;
}

void Vehicle::own_next_position(Position *position, BYTE *facing)
{
    int x, y, z;
    find_next_tile(&x, &y, &z, facing);
    position->x = x * 256 + 0x80;
    position->y = y * 256 + 0x80;
    if (!IsMoving())
        position->z = this->position.z;
    else
        position->z = height_on_tile(x, y, z) + (this->position.z & 0xe000);
}

// Whether it's in the tile of a point, or steps to it

int Vehicle::is_in_or_enters_tile_of(const Position *position)
{
    if ((this->position.z ^ position->z) & 0xe000)
        return 0;
    if (!((this->position.x ^ position->x) & ~0xff)
        && !((this->position.y ^ position->y) & ~0xff))
        return 1;
    if (flags & FLAG_NEXT_TILE_TAKEN) {
        // The game never sets the two before it steps them, so this part
        // is by whatever was in their place (the argument)
        int x;
        int y;
        step(x, y, (int)way & 7);
        if (high_byte(position->x) == x && high_byte(position->y) == y)
            return 1;
    }
    return 0;
}

// Put at a point, its state cleared

void Vehicle::own_put_at_door(Position *position, BYTE *facing, int down)
{
    top_height = height(this);
    if (child(0))
        top_height += height(child(0));
    place_at(position, facing, 1);
    step_roll = 0;
    settle_on_ground(&this->position, &heading, 1, 0);
    way = way_of(heading);
    step_end_x = this->position.x;
    step_end_y = this->position.y;
    step_end_z = this->position.z & 0x1fff;
    step_end_heading = heading;
    route = 0;
    kept_way = 0;
    step_ticks_left = 0;
    step_ticks = 0;
    step_end_frame = 0;
    curve_end_point = 0;
    step_curve = -1;
    room_search_number = 0;
    step_z = 0;
    room_search_ticks = 0;
    waited_way = 0;
    way_wait_ticks = 0;
    set_gives_way(1);
    if (down) {
        int x = high_byte(position->x);
        int y = high_byte(position->y);
        int z = position->z >> 13;
        destination_y = y;
        destination_x = x;
        destination_flags = heading | 0xff0f;
        if (!flies())
            destination_flags = destination_flags & ~3 | (z ? 3 : 0);
        if (flies())
            flags |= FLAG_ON_GROUND;
        join_numbered_objects();
    }
    flags |= FLAG_THROUGH_BUILDING;
    set_gives_way(1);
    set_action_state(VEHICLE_MOVES);
}

void Vehicle::own_has_left_building(CountedObject *building, int in)
{
    if (in)
        player_part()->add_vehicle(this, 1, building);
}

// Put at a point as a player's, and its script told

void Vehicle::put_down_at(Position *position, BYTE *facing, PlayerPart *part)
{
    if (part)
        set_player_part(part);
    place_at(position, facing, 1);
    int x = tile_x();
    int y = tile_y();
    int z = layer();
    set_footprint_tiles(((flags & FLAGS_STAYS) != 0) + 2, x, y, z, 1);
    show_on_tile(flies() ? 0x20 : 0x10, x, y, z, 1);
    step_roll = 0;
    settle_on_ground(&this->position, &heading, 1, 0);
    way = way_of(heading);
    step_end_x = this->position.x;
    step_end_y = this->position.y;
    step_end_z = this->position.z & 0x1fff;
    step_end_heading = heading;
    route = 0;
    kept_way = 0;
    step_ticks_left = 0;
    step_ticks = 0;
    step_end_frame = 0;
    curve_end_point = 0;
    step_curve = -1;
    destination_x = x;
    destination_y = y;
    destination_flags = 0xfffd | (z ? 2 : 0);
    room_search_number = 0;
    step_z = 0;
    room_search_ticks = 0;
    waited_way = 0;
    way_wait_ticks = 0;
    set_gives_way(1);
    route_regions.set_size(0, -1, 1);
    if (flies())
        flags |= FLAG_ON_GROUND;
    if (part) {
        player_part()->add_vehicle(this, 4, 0);
        call_script_event(6);
    }
}

BYTE Vehicle::own_rotor_angle()
{
    return rotor_angle;
}

// Whether a place in its route is one of those it has: the first ones, and
// from 16 on a ring of them

int Vehicle::takes_height(int index)
{
    if (flies() && route) {
        if (route <= 15) {
            if (index < route)
                return 1;
        } else {
            int first = ((int)route & 15) - 1;
            int last = ((int)(route >> 4) & 15) - 1;
            if (first < last) {
                if (index >= first - 1 && index <= last + 1)
                    return 1;
            } else {
                if (index >= last - 1 && index <= first + 1)
                    return 1;
            }
        }
    }
    return 0;
}

// Whether it goes aside for others where it stands, and its tile says so: not
// for what it's doing now. (own_set_makes_room is the same by its player's order)

void Vehicle::own_set_gives_way(int on)
{
    int x = tile_x();
    int y = tile_y();
    int z = layer();
    if (on) {
        flags &= ~FLAG_STAYS_FOR_ACTION;
        if (flags & FLAG_ON_MAP && (!flies() || flags & FLAGS_DOWN) && !IsMoving() && !(flags & FLAG_STAYS_BY_ORDER)
            && occupant(x, y, z) == OCCUPANT_STAYS)
            set_occupant(x, y, z, OCCUPANT_GIVES_WAY);
    } else {
        flags |= FLAG_STAYS_FOR_ACTION;
        if (flags & FLAG_ON_MAP && (!flies() || flags & FLAGS_DOWN) && !IsMoving()
            && occupant(x, y, z) == OCCUPANT_GIVES_WAY)
            set_occupant(x, y, z, OCCUPANT_STAYS);
    }
}

// Its weapons, by number: each mount, then the one on it

Weapon *Vehicle::weapon(int index)
{
    for (int i = 0; i < 4; ++i) {
        MapObject *mount = child(i);
        if (!mount)
            continue;
        if (is_weapon(mount)) {
            if (!index)
                return (Weapon *)mount;
            --index;
        }
        mount = mount->child(0);
        if (mount && is_weapon(mount)) {
            if (!index)
                return (Weapon *)mount;
            --index;
        }
    }
    return 0;
}

int Vehicle::number_for_script(CountedObject *weapon)
{
    int index = 0;
    for (int i = 0; i < 4; ++i) {
        MapObject *mount = child(i);
        if (!mount)
            continue;
        if (is_weapon(mount)) {
            if (mount == weapon)
                return index;
            ++index;
        }
        mount = mount->child(0);
        if (mount && is_weapon(mount)) {
            if (mount == weapon)
                return index;
            ++index;
        }
    }
    return 0;
}

void Vehicle::own_fill_weapon(MapObject *weapon)
{
    if (!flies())
        player_part()->send_to_supply_building(this, 0);
}

void Vehicle::own_get_target_point(Position *out)
{
    out->x = position.x;
    out->y = position.y;
    out->z = position.z + top_height;
}

int Vehicle::own_height_of_top()
{
    return position.z + (WORD)top_height * 2;
}

CountedObject *Vehicle::get_followed_object()
{
    return followed_object;
}

// Sent to a point

void Vehicle::own_move_to_point(int x, int y, int z)
{
    if (is_in_level(x, y, z)) {
        flags &= ~FLAG_TO_BE_RECYCLED;
        start_action_at_point(ACTION_MOVE, x, y, z);
    }
}

void Vehicle::own_move_to_exact_point(int x, int y, int z)
{
    if (is_in_level(x, y, z)) {
        flags &= ~FLAG_TO_BE_RECYCLED;
        start_action_at_point(ACTION_MOVE_EXACTLY, x, y, z);
    }
}

void Vehicle::own_land_at_point(int x, int y, int z)
{
    if (is_in_level(x, y, z)) {
        flags &= ~FLAG_TO_BE_RECYCLED;
        start_action_at_point_with(ACTION_LAND_AT, x, y, z, 0xff);
    }
}

void Vehicle::own_land_at_exact_point(int x, int y, int z)
{
    if (is_in_level(x, y, z)) {
        flags &= ~FLAG_TO_BE_RECYCLED;
        start_action_at_point_with(ACTION_LAND_EXACTLY_AT, x, y, z, 0xff);
    }
}

void Vehicle::own_fly_to_point(int x, int y, int z)
{
    if (is_in_level(x, y, z)) {
        flags &= ~FLAG_TO_BE_RECYCLED;
        start_action_at_point(ACTION_FLY_TO, x, y, z);
    }
}

void Vehicle::own_fly_to_exact_point(int x, int y, int z)
{
    if (is_in_level(x, y, z)) {
        flags &= ~FLAG_TO_BE_RECYCLED;
        start_action_at_point(ACTION_FLY_EXACTLY_TO, x, y, z);
    }
}

void Vehicle::own_move_one_step_towards(int x, int y, int z)
{
    if (is_in_level(x, y, z)) {
        flags &= ~FLAG_TO_BE_RECYCLED;
        start_action_at_point_with(ACTION_MOVE_STEPS, x, y, z, 1);
    }
}

void Vehicle::own_move_steps_towards(int x, int y, int z, int steps)
{
    if (is_in_level(x, y, z)) {
        flags &= ~FLAG_TO_BE_RECYCLED;
        start_action_at_point_with(ACTION_MOVE_STEPS, x, y, z, steps);
    }
}

// Sent to an object: a building of the kinds 0x10 and 0x19 at the point it
// gives, and one that flies up to another vehicle

void Vehicle::go_to_object(CActive *object)
{
    flags &= ~FLAG_TO_BE_RECYCLED;
    if (is_building(object) && (object->entry_values[VALUE_BUILDING_KIND] == BUILDING_TELEPORT
        || object->entry_values[VALUE_BUILDING_KIND] == BUILDING_TUNNEL_ENTRANCE
                                || object->entry_values[VALUE_BUILDING_KIND] ==
                                    BUILDING_RECYCLE_CENTER)) {
        if (flies() && object->entry_values[VALUE_BUILDING_KIND] == BUILDING_RECYCLE_CENTER) {
            // over the one place and turned from the other
            flags |= FLAG_TO_BE_RECYCLED;
            Position from(0, 0, 0);
            Position to(0, 0, 0);
            int direction;
            int other;
            object->place_and_facing(&from, &direction);
            object->place_outside_door(&to, &other);
            int angle = angle_of(from.tile_x() - to.tile_x(), from.tile_y() - to.tile_y());
            start_action_at_point_with(ACTION_LAND_EXACTLY_AT, to.x >> 8, to.y >> 8, to.z >> 13,
                angle & 0xffe0);
            return;
        }
        Position position(0, 0, 0);
        int direction;
        object->place_and_facing(&position, &direction);
        start_action_at_point(ACTION_MOVE_EXACTLY, position.x >> 8, position.y >> 8,
            position.z >> 13);
        return;
    }
    if (IS_A(object, OBJECT_TRANSPORT)) {
        if (flies()) {
            Position position(Position::unset);
            position.copy(object->position);
            start_action_at_point_with(ACTION_LAND_EXACTLY_AT, position.x >> 8, position.y >> 8,
                position.z >> 13,
                                       0xff);
        } else {
            Position position(Position::unset);
            position.copy(object->position);
            start_action_at_point(ACTION_MOVE_EXACTLY, position.x >> 8, position.y >> 8,
                position.z >> 13);
        }
        return;
    }
    Position position(Position::unset);
    position.copy(object->position);
    start_action_at_point(ACTION_MOVE, position.x >> 8, position.y >> 8, position.z >> 13);
}

void Vehicle::own_stop_moving()
{
    flags &= ~FLAG_TO_BE_RECYCLED;
    start_action(ACTION_STOP);
}

void Vehicle::own_land()
{
    flags &= ~FLAG_TO_BE_RECYCLED;
    start_action(ACTION_LAND);
}

void Vehicle::own_turn_to_angle(int angle)
{
    flags &= ~FLAG_TO_BE_RECYCLED;
    start_action_with(ACTION_TURN, angle);
}

void Vehicle::own_enter_supply_building()
{
    start_action(ACTION_ENTER_SUPPLY);
}

int Vehicle::own_is_moving()
{
    return flags & FLAG_MOVING;
}

int Vehicle::own_is_entering_building()
{
    return action_state == VEHICLE_ENTERS_SUPPLY || action_state == VEHICLE_WAITS_FOR_SUPPLY;
}

// Where it is, or steps to

int Vehicle::own_next_tile_x()
{
    find_next_tile(&g_next_tile_x, &g_next_tile_y, &g_next_tile_layer, (BYTE *)&g_next_tile_angle);
    return g_next_tile_x;
}

int Vehicle::own_next_tile_y()
{
    return g_next_tile_y;
}

int Vehicle::own_next_tile_layer()
{
    return g_next_tile_layer;
}

int Vehicle::own_next_tile_angle()
{
    return g_next_tile_angle & 0xff;
}

void Vehicle::own_change_light_mode(int mode)
{
    if (mode >= 0 && mode < 3)
        set_light_mode(mode);
}

int Vehicle::own_can_stand_on_tile(int x, int y, int z)
{
    DWORD cell = g_tiles[y][x];
    if (cell >> (z * 3 + 12) & 7)
        return 0;
    if (!(entry_values[VALUE_MOVES] >> GOES_SHIFT & 7) || flies())
        return 1 << ground(cell, z) & (WORD)g_ground_kinds_to_stand;
    if ((entry_values[VALUE_MOVES] >> GOES_SHIFT & 7) == GOES_ON_WATER)
        return 1 << ground(cell, z) & g_water_kinds;
    return (WORD)g_ground_kinds_to_stand & 1 << ground(cell, z) || g_water_kinds & 1 << ground(cell, z);
}

void Vehicle::own_ask_for_supply()
{
    if (can_be_supplied() && !flies())
        player_part()->send_to_supply_building(this, 1);
}

// What's asked of its weapons

int Vehicle::own_weapon_count()
{
    int count = 0;
    for (int i = 0; i < 4; ++i) {
        MapObject *mount = child(i);
        if (!mount)
            continue;
        if (is_weapon(mount))
            ++count;
        mount = mount->child(0);
        if (mount && is_weapon(mount))
            ++count;
    }
    return count;
}

int Vehicle::own_firing_kind_of_weapon(int weapon)
{
    Weapon *object = this->weapon(weapon);
    if (object)
        return object->firing_kind();
    return 0;
}

int Vehicle::own_range_of_weapon(int weapon)
{
    Weapon *object = this->weapon(weapon);
    if (object)
        return object->weapon_range() >> 8;
    return 0;
}

int Vehicle::own_range_with_rank_of_weapon(int weapon)
{
    Weapon *object = this->weapon(weapon);
    if (object)
        return object->range_with_rank() << 2;
    return 0;
}

void Vehicle::own_fire_weapon_at_object(int weapon, CountedObject *object, int shots)
{
    if (weapon < 0) {
        for (int i = 0; i < 4; ++i) {
            MapObject *mount = child(i);
            if (!mount)
                continue;
            if (is_weapon(mount))
                ((Weapon *)mount)->fire_at_object(object, shots, weapon);
            mount = mount->child(0);
            if (mount && is_weapon(mount))
                ((Weapon *)mount)->fire_at_object(object, shots, weapon);
        }
    } else {
        Weapon *mount = this->weapon(weapon);
        if (mount && object)
            mount->fire_at_object(object, shots, weapon);
    }
}

void Vehicle::own_fire_weapon_at_tile(int weapon, int x, int y, int z, int shots)
{
    if (!is_in_level(x, y, z))
        return;
    if (weapon < 0) {
        for (int i = 0; i < 4; ++i) {
            MapObject *mount = child(i);
            if (!mount)
                continue;
            if (is_weapon(mount))
                ((Weapon *)mount)->fire_at_tile(x, y, z, shots, weapon);
            mount = mount->child(0);
            if (mount && is_weapon(mount))
                ((Weapon *)mount)->fire_at_tile(x, y, z, shots, weapon);
        }
    } else {
        Weapon *mount = this->weapon(weapon);
        if (mount)
            mount->fire_at_tile(x, y, z, shots, weapon);
    }
}

int Vehicle::own_check_shot_at_object(int weapon, CountedObject *object)
{
    Weapon *mount = this->weapon(weapon);
    if (mount && object)
        return mount->find_path_to_object(object);
    return 0;
}

int Vehicle::own_check_shot_at_tile(int weapon, int x, int y, int z)
{
    if (is_in_level(x, y, z)) {
        Weapon *mount = this->weapon(weapon);
        if (mount)
            return mount->find_path_to_tile(x, y, z);
    }
    return 0;
}

void Vehicle::own_set_weapon_seeks_targets(int weapon, int on)
{
    if (on != 0 && on != 1)
        return;
    if (weapon < 0) {
        for (int i = 0; i < 4; ++i) {
            MapObject *mount = child(i);
            if (!mount)
                continue;
            if (is_weapon(mount))
                ((Weapon *)mount)->set_seeks_targets(on);
            mount = mount->child(0);
            if (mount && is_weapon(mount))
                ((Weapon *)mount)->set_seeks_targets(on);
        }
    } else {
        Weapon *mount = this->weapon(weapon);
        if (mount)
            mount->set_seeks_targets(on);
    }
}

void Vehicle::own_clear_weapon_target(int weapon)
{
    if (weapon < 0) {
        for (int i = 0; i < 4; ++i) {
            MapObject *mount = child(i);
            if (!mount)
                continue;
            if (is_weapon(mount))
                ((Weapon *)mount)->clear_target_and_turn_back();
            mount = mount->child(0);
            if (mount && is_weapon(mount))
                ((Weapon *)mount)->clear_target_and_turn_back();
        }
    } else {
        Weapon *mount = this->weapon(weapon);
        if (mount)
            mount->clear_target_and_turn_back();
    }
}

int Vehicle::own_weapon_waits_for_ammunition(int weapon)
{
    if (weapon < 0) {
        for (int i = 0; i < 4; ++i) {
            MapObject *mount = child(i);
            if (!mount)
                continue;
            if (is_weapon(mount) && ((Weapon *)mount)->weapon_flags & 1)
                return 1;
            mount = mount->child(0);
            if (mount && is_weapon(mount) && ((Weapon *)mount)->weapon_flags & 1)
                return 1;
        }
    } else {
        Weapon *mount = this->weapon(weapon);
        if (mount)
            return mount->weapon_flags & 1;
    }
    return 0;
}

int Vehicle::own_weapon_flag_1(int weapon)
{
    if (weapon < 0) {
        for (int i = 0; i < 4; ++i) {
            MapObject *mount = child(i);
            if (!mount)
                continue;
            if (is_weapon(mount) && ((Weapon *)mount)->weapon_flags & 2)
                return 1;
            mount = mount->child(0);
            if (mount && is_weapon(mount) && ((Weapon *)mount)->weapon_flags & 2)
                return 1;
        }
    } else {
        Weapon *mount = this->weapon(weapon);
        if (mount)
            return mount->weapon_flags & 2;
    }
    return 0;
}

// Whether one of its mounts of the kind 0x802 has a bit

int Vehicle::own_raises_ranks()
{
    for (int i = 0; i < 4; ++i) {
        MapObject *mount = child(i);
        if (!mount)
            continue;
        if (is_mount_802(mount) && ((EquipmentMount *)mount)->equipment_kinds
            & EQUIPMENT_RAISES_RANK)
            return 1;
        mount = mount->child(0);
        if (mount && is_mount_802(mount) && ((EquipmentMount *)mount)->equipment_kinds
            & EQUIPMENT_RAISES_RANK)
            return 1;
    }
    return 0;
}

int Vehicle::own_has_radar()
{
    for (int i = 0; i < 4; ++i) {
        MapObject *mount = child(i);
        if (!mount)
            continue;
        if (is_mount_802(mount) && ((EquipmentMount *)mount)->equipment_kinds & EQUIPMENT_RADAR)
            return 1;
        mount = mount->child(0);
        if (mount && is_mount_802(mount) && ((EquipmentMount *)mount)->equipment_kinds
            & EQUIPMENT_RADAR)
            return 1;
    }
    return 0;
}

int Vehicle::own_jams_enemies()
{
    for (int i = 0; i < 4; ++i) {
        MapObject *mount = child(i);
        if (!mount)
            continue;
        if (is_mount_802(mount) && ((EquipmentMount *)mount)->equipment_kinds & EQUIPMENT_JAMS)
            return 1;
        mount = mount->child(0);
        if (mount && is_mount_802(mount) && ((EquipmentMount *)mount)->equipment_kinds
            & EQUIPMENT_JAMS)
            return 1;
    }
    return 0;
}

int Vehicle::own_hides_friends()
{
    for (int i = 0; i < 4; ++i) {
        MapObject *mount = child(i);
        if (!mount)
            continue;
        if (is_mount_802(mount) && ((EquipmentMount *)mount)->equipment_kinds & EQUIPMENT_HIDES)
            return 1;
        mount = mount->child(0);
        if (mount && is_mount_802(mount) && ((EquipmentMount *)mount)->equipment_kinds
            & EQUIPMENT_HIDES)
            return 1;
    }
    return 0;
}

void Vehicle::own_forget_last_shooter()
{
    clear(last_shooter, g_null_object_vehicle);
}

void Vehicle::own_set_followed(CountedObject *object)
{
    CountedObject *old = followed_object;
    followed_object = (MapObject *)object;
    if (object)
        ++object->references;
    release(old);
}

void Vehicle::own_say_by_number(int number)
{
    if (number >= 0 && number < 7)
        say_voice(number);
}

// The angles

int Vehicle::own_direction_to_object(MapObject *object)
{
    if (object) {
        Position to(Position::unset);
        to.copy(object->position);
        int angle = angle_to(position.x, position.y, to.x, to.y);
        angle &= 0xe0;
        return eighth(angle);
    }
    return 0;
}

int Vehicle::own_direction_to_tile(int x, int y, int z)
{
    if (!is_in_level(x, y, z))
        return 0;
    int angle = angle_to(position.x, position.y, x << 8, y << 8);
    angle &= 0xe0;
    return eighth(angle);
}

int Vehicle::own_weapon_direction_to_object(int weapon, CountedObject *object)
{
    if (object) {
        Weapon *mount = this->weapon(weapon);
        if (mount)
            return mount->way_to_object(object);
    }
    return 0;
}

int Vehicle::own_weapon_direction_to_tile(int weapon, int x, int y, int z)
{
    if (is_in_level(x, y, z)) {
        Weapon *mount = this->weapon(weapon);
        if (mount) {
            Position position((BYTE)x << 8, (BYTE)y << 8, 0);
            return mount->way_to_point(position);
        }
    }
    return 0;
}

int Vehicle::own_weapon_turns_all_round(int weapon)
{
    Weapon *object = this->weapon(weapon);
    if (object)
        return object->turns_all_round;
    return 0;
}

void Vehicle::own_set_makes_room(int on)
{
    int x = tile_x();
    int y = tile_y();
    int z = layer();
    if (on) {
        flags &= ~FLAG_STAYS_BY_ORDER;
        if (flags & FLAG_ON_MAP && !IsMoving() && (!flies() || flags & FLAGS_DOWN) && !(flags & FLAG_STAYS_FOR_ACTION)
            && occupant(x, y, z) == OCCUPANT_STAYS)
            set_occupant(x, y, z, OCCUPANT_GIVES_WAY);
    } else {
        flags |= FLAG_STAYS_BY_ORDER;
        if (flags & FLAG_ON_MAP && !IsMoving() && (!flies() || flags & FLAGS_DOWN)
            && occupant(x, y, z) == OCCUPANT_GIVES_WAY)
            set_occupant(x, y, z, OCCUPANT_STAYS);
    }
}

int Vehicle::own_makes_room()
{
    return !(flags & FLAGS_STAYS);
}

// The building of kind 8 it finds, and the one it stands in

int Vehicle::own_find_supply_place()
{
    Building *building = next_building_of_kind(8);
    if (building) {
        Position position(0, 0, 0);
        int direction;
        building->get_landing_tile(&position, &direction);
        g_supply_place_x = position.x >> 8;
        g_supply_place_y = position.y >> 8;
        g_supply_place_layer = position.z >> 13;
        return 1;
    }
    g_supply_place_x = tile_x();
    g_supply_place_y = tile_y();
    g_supply_place_layer = layer();
    return 0;
}

int Vehicle::own_supply_place_x()
{
    return g_supply_place_x;
}

int Vehicle::own_supply_place_y()
{
    return g_supply_place_y;
}

int Vehicle::own_supply_place_layer()
{
    return g_supply_place_layer;
}

int Vehicle::own_supply_exit_x()
{
    CountedObject *object = 0;
    first_object_on(tile_x(), tile_y(), layer(), &object);
    if (object && is_building(object)
        && ((Building *)object)->building_kind == BUILDING_SUPPLY_CENTER) {
        // Its words as they are, not in tiles
        Position position(0, 0, 0);
        ((Building *)object)->get_exit_target(&position);
        g_supply_exit_x = position.x;
        g_supply_exit_y = position.y;
        g_supply_exit_layer = position.z;
    } else {
        g_supply_exit_x = tile_x();
        g_supply_exit_y = tile_y();
        g_supply_exit_layer = layer();
    }
    int x = g_supply_exit_x;
    let_go(object);
    return x;
}

int Vehicle::own_supply_exit_y()
{
    return g_supply_exit_y;
}

int Vehicle::own_supply_exit_layer()
{
    return g_supply_exit_layer;
}

int Vehicle::own_is_in_supply_building()
{
    CountedObject *object = 0;
    first_object_on(tile_x(), tile_y(), layer(), &object);
    if (object) {
        if (is_building(object)) {
            Building *building = (Building *)object;
            if (building->building_kind == BUILDING_SUPPLY_CENTER && building->is_on) {
                let_go(building);
                return 1;
            }
        }
        let_go(object);
    }
    return 0;
}

int Vehicle::own_is_supply_building_at(int x, int y, int z)
{
    CountedObject *object = 0;
    first_object_on(x, y, z, &object);
    if (object) {
        if (is_building(object)) {
            Building *building = (Building *)object;
            if (building->building_kind == BUILDING_SUPPLY_CENTER && building->is_on) {
                let_go(building);
                return 1;
            }
        }
        let_go(object);
    }
    return 0;
}

// Its script's events

void Vehicle::own_tell_attacked()
{
    call_script_event(0);
}

void Vehicle::own_tell_ammunition_low(CountedObject *weapon)
{
    call_script_event_with(1, number_for_script(weapon));
}

void Vehicle::own_tell_ammunition_short(CountedObject *weapon)
{
    call_script_event_with(2, number_for_script(weapon));
}

int Vehicle::own_tell_enemy_found(CountedObject *weapon, CountedObject *target)
{
    return ask_script_event(3, number_for_script(weapon), ADDRESS_WORD(target));
}

void Vehicle::own_tell_target_gone(CountedObject *weapon, int why)
{
    ask_script_event(4, number_for_script(weapon), why);
}

void Vehicle::own_tell_served(int ticks)
{
    call_script_event_with(5, ticks);
}

RegionArray *RegionArray::deleting_destructor(unsigned flags)
{
    destruct_array(this, &vftable, (Counted **)0);
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- read and written ---------------------------------------------------------

// An object read, held, into a slot
static __forceinline void read_held(Stream *stream, CountedObject *&slot)
{
    let_go(slot);
    slot = 0;
    stream->read_object(&slot);
}

int Vehicle::own_read(Stream *stream)
{
    if (!ScriptedUnit::own_read(stream))
        return 0;
    read_value(stream, destination_x);
    read_value(stream, destination_y);
    read_value(stream, destination_flags);
    read_value(stream, destination_height);
    read_value(stream, way);
    read_value(stream, route);
    read_value(stream, kept_way);
    read_value(stream, routed_x);
    read_value(stream, routed_y);
    read_value(stream, room_search_ticks);
    read_value(stream, waited_way);
    read_value(stream, way_wait_ticks);
    read_value(stream, step_ticks);
    read_value(stream, step_ticks_left);
    read_value(stream, step_end_x);
    read_value(stream, step_end_y);
    read_value(stream, step_end_z);
    read_value(stream, step_curve);
    read_value(stream, step_end_heading);
    read_value(stream, curve_end_point);
    read_value(stream, step_end_frame);
    read_value(stream, step_x);
    read_value(stream, step_y);
    read_value(stream, step_z);
    read_value(stream, step_turn);
    read_value(stream, curve_points);
    read_value(stream, step_frames);
    read_value(stream, step_roll);
    read_value(stream, step_end_tilt);
    read_value(stream, step_tilt);
    read_value(stream, rotor_speed);
    read_value(stream, rotor_angle);
    read_held(stream, moving_effects[0]);
    read_held(stream, moving_effects[1]);
    read_held(stream, ground_effects[0]);
    read_held(stream, ground_effects[1]);
    read_value(stream, top_height);
    read_value(stream, state_wait_ticks);
    read_value(stream, field_190);
    read_held(stream, (CountedObject *&)followed_object);
    return 1;
}

int Vehicle::own_write(Stream *stream)
{
    if (!ScriptedUnit::own_write(stream))
        return 0;
    write_value(stream, destination_x);
    write_value(stream, destination_y);
    write_value(stream, destination_flags);
    write_value(stream, destination_height);
    write_value(stream, way);
    write_value(stream, route);
    write_value(stream, kept_way);
    write_value(stream, routed_x);
    write_value(stream, routed_y);
    write_value(stream, room_search_ticks);
    write_value(stream, waited_way);
    write_value(stream, way_wait_ticks);
    write_value(stream, step_ticks);
    write_value(stream, step_ticks_left);
    write_value(stream, step_end_x);
    write_value(stream, step_end_y);
    write_value(stream, step_end_z);
    write_value(stream, step_curve);
    write_value(stream, step_end_heading);
    write_value(stream, curve_end_point);
    write_value(stream, step_end_frame);
    write_value(stream, step_x);
    write_value(stream, step_y);
    write_value(stream, step_z);
    write_value(stream, step_turn);
    write_value(stream, curve_points);
    write_value(stream, step_frames);
    write_value(stream, step_roll);
    write_value(stream, step_end_tilt);
    write_value(stream, step_tilt);
    write_value(stream, rotor_speed);
    write_value(stream, rotor_angle);
    stream->write_object(moving_effects[0]);
    stream->write_object(moving_effects[1]);
    stream->write_object(ground_effects[0]);
    stream->write_object(ground_effects[1]);
    write_value(stream, top_height);
    write_value(stream, state_wait_ticks);
    write_value(stream, field_190);
    stream->write_object(followed_object);
    return 1;
}

// --- only in Lost Souls ----------------------------------------------------------

// Where native_find_nearest_artefact found what it looked for (src/natives_unit.cpp)
extern "C" int g_found_object_x;        // x
extern "C" int g_found_object_y;        // y
extern "C" int g_found_object_layer;    // the layer

int Vehicle::own_is_on_ground()
{
    if (flies() && !(flags & FLAGS_DOWN))
        return 0;
    return 1;
}

int Vehicle::own_can_be_transported()
{
    return entry_values[VALUE_MOVES] >> 8 & 1;
}

// Whether something it carries is a weapon with bit 0x100 of its field_72
static __forceinline int is_marked(MapObject *object)
{
    return IS_A(object, OBJECT_WEAPON)
           && static_cast<Weapon *>(object)->weapon_flags & 0x100;
}

int Vehicle::own_can_weapon_hit_ground(int weapon)
{
    if (weapon < 0) {
        for (int i = 0; i < 4; i++) {
            MapObject *held = child(i);
            if (held) {
                if (is_marked(held))
                    return 1;
                held = held->child(0);
                if (held && is_marked(held))
                    return 1;
            }
        }
    } else {
        Weapon *mount = this->weapon(weapon);
        if (mount)
            return mount->weapon_flags & 0x100;
    }
    return 0;
}

CountedObject *Vehicle::own_get_last_shooter()
{
    return CActive::own_get_last_shooter();
}

int Vehicle::own_found_object_x()
{
    return g_found_object_x;
}

int Vehicle::own_found_object_y()
{
    return g_found_object_y;
}

int Vehicle::own_found_object_layer()
{
    return g_found_object_layer;
}
