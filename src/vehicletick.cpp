// A tick of a vehicle's action (Vehicle, src/vehicle.h), by its state:
// the step it's in, the next one, a turn, and the wait at a building.
#include <windows.h>
#include "vehicle.h"
#include "building.h"
#include "level.h"
#include "lists.h"
#include "mapview.h"
#include "player.h"
#include "buildingkind.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitvalues.h"
#include "unitactions.h"
#include "vehiclebits.h"

// A rotor's four rows of eight frames, by its speed: the most rotor_speed that
// each but the last goes with
extern "C" const BYTE g_rotor_picture_speeds[4];

// A vehicle's roll as it isn't turning: a step back to level
static __forceinline void level_out(signed char &roll)
{
    if (roll > 0)
        roll--;
    else if (roll < 0)
        roll++;
}

// Whether the grid's cell has another vehicle in the air at its tile that
// goes on to the same heights: what it holds there is the other's too
__forceinline int Vehicle::shares_air()
{
    CellArray **cell = &g_cells[(position.y >> 10) * GRID_WIDTH + (position.x >> 10)];
    int i = -1;
    int shared = 0;
    while (List<Inline>::next_live(*cell, i)) {
        Vehicle *other = (Vehicle *)(*cell)->elements[i];
        if (other)
            ++other->references;
        if (IS_A(other, OBJECT_VEHICLE) && other->flies()
            && !((other->position.x ^ position.x) & ~0xff)
            && !((other->position.y ^ position.y) & ~0xff)
            && !((other->position.z ^ position.z) & 0xe000)
            && (other->route & 15) == (route & 15)
            && (other->route & 0xf0) == (route & 0xf0)) {
            shared = 1;
            let_go(other);
            break;
        }
        let_go(other);
    }
    return shared;
}

// The vehicle gone, after a fault: out of its list and its part's, not live
// any more, and what it held of its tile, or of the air on its way, given
// back unless another stands or flies there
__forceinline void Vehicle::drop()
{
    flags &= ~(FLAG_EXISTS | FLAG_ON_MAP);
    if (get_leader())
        get_leader()->let_go_and_tell(this);
    if (player_part())
        player_part()->remove_vehicle(this, 0);
    leave_numbered_objects();
    ++references;
    take_from_grid(this, -1, -1);
    if (flies()) {
        if (!shares_air()) {
            if (flies() && route) {
                if (route <= 15) {
                    int x = tile_x();
                    int y = tile_y();
                    occupy_heights(0, x, y, top_half(x, y), (int)(route & 15) - 1, 1);
                } else {
                    int y = tile_y();
                    int x = tile_x();
                    unsigned __int64 rest = route >> 8;
                    int shift = 0;
                    for (int bits = 8; rest; bits += 8) {
                        step(x, y, (int)((unsigned __int64)way >> shift) & 7);
                        occupy_heights(0, x, y, (int)(rest & 15) - 1,
                                       (int)(route >> (bits + 4) & 15) - 1, 1);
                        shift += 3;
                        rest = route >> (bits + 8);
                    }
                    route &= 0xff;
                    occupy_heights(0, tile_x(), tile_y(), (int)(route & 15) - 1,
                                   (int)(route >> 4 & 15) - 1, 1);
                }
            } else {
                set_footprint_tiles(0, tile_x(), tile_y(), layer(), 1);
            }
        }
    } else {
        CountedObject *other = 0;
        hittable_object_at(tile_x(), tile_y(), layer(), &other);
        if (!other)
            set_occupant(tile_x(), tile_y(), layer(), OCCUPANT_NONE);
        let_go(other);
    }
    give_up();
}

// 1 while it does something: a fault (its own data, or what it stands on
// gone) ends the vehicle and not the game
int Vehicle::own_carry_out_action()
{
    __try {
        if ((BYTE)(entry_values[VALUE_MOVES] & MOVES_MASK) == MOVES_ANY_WAY
            && (IsMoving() || route))
            heading += 2;
        if ((BYTE)(entry_values[VALUE_MOVES] & MOVES_MASK) == MOVES_WITH_ROTOR) {
            rotor_angle += rotor_speed / 6;
            int frame;
            for (frame = 3; frame > 0; frame--)
                if (rotor_speed > g_rotor_picture_speeds[frame - 1])
                    break;
            animation_frames[1] = frame * 8;
        }
        if ((BYTE)(entry_values[VALUE_MOVES] & MOVES_MASK) == MOVES_KIND_4)
            animation_frames[1] ^= 16;
        if (action_state != VEHICLE_MOVES && action_state != VEHICLE_TURNS) {
            if (flies()) {
                level_out(step_roll);
                if ((BYTE)(entry_values[VALUE_MOVES] & MOVES_MASK) != MOVES_ANY_WAY && route > 15)
                    roll = step_roll;
            }
            if (entry_values[VALUE_STANDS] == STANDS_FLYING) {
                level_out(step_roll);
                roll = step_roll;
            }
            if ((BYTE)(entry_values[VALUE_MOVES] & MOVES_MASK) == MOVES_WITH_ROTOR
                && rotor_speed > step_end_frame)
                rotor_speed--;
        }
        if (ScriptedUnit::carry_out_action())
            return 1;
        switch (action_state) {
        case VEHICLE_MOVES:
        case VEHICLE_TURNS:
            if (!flies()) {
                if (move_on_ground())
                    return 1;
                begin_next_step();
            } else if ((entry_values[VALUE_MOVES] >> GOES_SHIFT & 7) == GOES_IN_AIR
                || (entry_values[VALUE_MOVES] >> GOES_SHIFT & 7) == GOES_IN_AIR_4) {
                if (move_on_in_air())
                    return 1;
                begin_next_step_in_air();
            } else {
                if (move_on_as_kind_5())
                    return 1;
            }
            if (flags & FLAG_THROUGH_BUILDING)
                return 1;
            if (flags & FLAG_MOVING) {
                set_action_state(action_state);
                return 1;
            }
            set_action_state(VEHICLE_IDLE);
            return 1;
        case VEHICLE_ENTERS_SUPPLY:
        case VEHICLE_LEAVES_SUPPLY:
            if (tick_move())
                return 1;
            if (flies())
                flags &= ~FLAG_KEEPS_HEIGHT;
            if (action_state == VEHICLE_ENTERS_SUPPLY) {
                state_wait_ticks = 20;
                set_action_state(VEHICLE_WAITS_FOR_SUPPLY);
                return 1;
            }
            set_gives_way(1);
            set_action_state(VEHICLE_IDLE);
            return 1;
        case VEHICLE_WAITS_FOR_SUPPLY:
            if (state_wait_ticks > 0) {
                state_wait_ticks--;
                set_action_state(VEHICLE_WAITS_FOR_SUPPLY);
                return 1;
            } else {
                CountedObject *object = 0;
                first_object_on(tile_x(), tile_y(), layer(), &object);
                if (object && IS_A(object, OBJECT_BUILDING)
                    && ((Building *)object)->building_kind == BUILDING_SUPPLY_CENTER) {
                    if (((Building *)object)->is_on) {
                        ((Building *)object)->refill_unit(this);
                        set_gives_way(1);
                        set_action_state(VEHICLE_IDLE);
                    } else {
                        state_wait_ticks = 20;
                        set_action_state(VEHICLE_WAITS_FOR_SUPPLY);
                    }
                } else {
                    set_gives_way(1);
                    set_action_state(VEHICLE_IDLE);
                }
                let_go(object);
                return 1;
            }
        case VEHICLE_ENDS_WAITING:
            set_gives_way(1);
            set_action_state(VEHICLE_IDLE);
            return 1;
        }
        return 0;
    } __except (1) {
        drop();
    }
    return 1;
}
