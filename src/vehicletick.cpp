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

// The kind 2's frames, eight of its parameters +0x178 each: the most of it
// that each but the last goes with
extern "C" const BYTE DAT_00745df4[4];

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
        if ((other->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE && other->flies()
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
    flags &= ~6;
    if (FUN_0040def0())
        FUN_0040def0()->FUN_004c4150(this);
    if (player_part())
        player_part()->FUN_004cb810(this, 0);
    FUN_0054c140();
    ++references;
    FUN_00561ad0(this, -1, -1);
    if (flies()) {
        if (!shares_air()) {
            if (flies() && route) {
                if (route <= 15) {
                    int x = tile_x();
                    int y = tile_y();
                    FUN_004b22f0(0, x, y, top_half(x, y), (int)(route & 15) - 1, 1);
                } else {
                    int y = tile_y();
                    int x = tile_x();
                    unsigned __int64 rest = route >> 8;
                    int shift = 0;
                    for (int bits = 8; rest; bits += 8) {
                        step(x, y, (int)((unsigned __int64)way >> shift) & 7);
                        FUN_004b22f0(0, x, y, (int)(rest & 15) - 1,
                                     (int)(route >> (bits + 4) & 15) - 1, 1);
                        shift += 3;
                        rest = route >> (bits + 8);
                    }
                    route &= 0xff;
                    FUN_004b22f0(0, tile_x(), tile_y(), (int)(route & 15) - 1,
                                 (int)(route >> 4 & 15) - 1, 1);
                }
            } else {
                FUN_00547380(0, tile_x(), tile_y(), layer(), 1);
            }
        }
    } else {
        CountedObject *other = 0;
        FUN_00548d30(tile_x(), tile_y(), layer(), &other);
        if (!other)
            set_occupant(tile_x(), tile_y(), layer(), 0);
        let_go(other);
    }
    give_up();
}

// 1 while it does something: a fault (its own data, or what it stands on
// gone) ends the vehicle and not the game
int Vehicle::FUN_004a7ef0()
{
    __try {
        if ((BYTE)(entry_values[38] & 7) == 3 && (IsMoving() || route))
            heading += 2;
        if ((BYTE)(entry_values[38] & 7) == 2) {
            field_179 += field_178 / 6;
            int frame;
            for (frame = 3; frame > 0; frame--)
                if (field_178 > DAT_00745df4[frame - 1])
                    break;
            animation_frames[1] = frame * 8;
        }
        if ((BYTE)(entry_values[38] & 7) == 4)
            animation_frames[1] ^= 16;
        if (action_state != 2 && action_state != 3) {
            if (flies()) {
                level_out(field_175);
                if ((BYTE)(entry_values[38] & 7) != 3 && route > 15)
                    field_2c = field_175;
            }
            if (entry_values[20] == 2) {
                level_out(field_175);
                field_2c = field_175;
            }
            if ((BYTE)(entry_values[38] & 7) == 2 && field_178 > field_16b)
                field_178--;
        }
        if (ScriptedUnit::FUN_00535c00())
            return 1;
        switch (action_state) {
        case 2:                         // moves
        case 3:
            if (!flies()) {
                if (FUN_004a9330())
                    return 1;
                begin_next_step();
            } else if ((entry_values[38] >> 3 & 7) == 3 || (entry_values[38] >> 3 & 7) == 4) {
                if (move_on_in_air())
                    return 1;
                FUN_004ad420();
            } else {
                if (FUN_004b1e30())
                    return 1;
            }
            if (flags & 0x20000)
                return 1;
            if (flags & 0x1000) {
                set_action_state(action_state);
                return 1;
            }
            set_action_state(0);
            return 1;
        case 4:                         // turns; into a building from state 4
        case 5:
            if (FUN_004a90d0())
                return 1;
            if (flies())
                flags &= ~0x200000;
            if (action_state == 4) {
                field_18e = 20;
                set_action_state(6);
                return 1;
            }
            set_done(1);
            set_action_state(0);
            return 1;
        case 6:                         // waits for the building to be there
            if (field_18e > 0) {
                field_18e--;
                set_action_state(6);
                return 1;
            } else {
                CountedObject *object = 0;
                FUN_00549010(tile_x(), tile_y(), layer(), &object);
                if (object && (object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING
                    && ((Building *)object)->building_kind == BUILDING_SUPPLY_CENTER) {
                    if (((Building *)object)->is_on) {
                        ((Building *)object)->FUN_00433760(this);
                        set_done(1);
                        set_action_state(0);
                    } else {
                        field_18e = 20;
                        set_action_state(6);
                    }
                } else {
                    set_done(1);
                    set_action_state(0);
                }
                let_go(object);
                return 1;
            }
        case 7:
            set_done(1);
            set_action_state(0);
            return 1;
        }
        return 0;
    } __except (1) {
        drop();
    }
    return 1;
}
