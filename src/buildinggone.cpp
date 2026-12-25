// The buildings (Building, src/building.h) as they're destroyed or
// taken off the map, their whole tick, which lets them collapse, and what
// flies in the way of one that goes up or down.
#include <windows.h>
#include <string.h>
#include "building.h"
#include "buildingstate.h"
#include "lists.h"
#include "level.h"
#include "player.h"
#include "vehicle.h"
#include "command.h"
#include "weapon.h"
#include "buildingkind.h"
#include "objectkindmore.h"

// The null object the game stores in a slot it clears: 0, in .rdata
static CountedObject *const g_null_object_building = 0;

extern "C" int g_random_state;          // a random number's seed

// Random's step: 0 to 0x7fff
static __forceinline int next_random()
{
    g_random_state = g_random_state * 0x343fd + 0x269ec3;
    return (g_random_state >> 16) & 0x7fff;
}

// --- what it holds let go of ---------------------------------------------------

// Slot 14: everything let go of
void Building::own_release_all()
{
    int i;
    CActive::own_release_all();
    clear(supplier, g_null_object_building);
    clear(carrier, g_null_object_building);
    carried.set_size(0, -1, 1);
    empty(supplied);
    empty(other_supplied);
    clear(leaving_vehicle, g_null_object_building);
    clear(raised_building, g_null_object_building);
    for (i = 0; i < 2; i++)
        clear(puff_sources[i], g_null_object_building);
    clear(building_to_carry, g_null_object_building);
    clear(shot_in_silo, g_null_object_building);
    clear(money_transport, g_null_object_building);
    clear(linked_building, g_null_object_building);
    for (i = 0; i < 2; i++) {
        clear(joined_buildings[i], g_null_object_building);
        empty(joined_objects[i]);
    }
    empty(supply_units);
    waiting_orders.set_size(0, -1, 1);
    orders_without_ammunition.set_size(0, -1, 1);
    if (object_pairs.elements) {
        HeldPair *gone = object_pairs.elements;
        for (int n = object_pairs.count; n; n--, gone++)
            gone->deleting_destructor(0);
        deallocate(object_pairs.elements);
        object_pairs.elements = 0;
    }
    object_pairs.room = 0;
    object_pairs.count = 0;
}

// Whether an object's player's part is of the level
static __forceinline int is_of(CountedObject *object, Level *level)
{
    return object && ((CActive *)object)->player_part()->get_level() == level;
}

// MFC's RemoveAt, the element let go of out of line
static __forceinline void drop_at(ObjectWithOrdersArray &waiting, int index)
{
    int move = waiting.count - (index + 1);
    ObjectWithOrders *gone = &waiting.elements[index];
    for (int n = 1; n; n--, gone++)
        gone->destruct();
    if (move)
        memcpy(&waiting.elements[index], &waiting.elements[index + 1],
               move * sizeof *waiting.elements);
    waiting.count--;
}

// And inline
static __forceinline void remove_at(ObjectWithOrdersArray &waiting, int index)
{
    int move = waiting.count - (index + 1);
    ObjectWithOrders *gone = &waiting.elements[index];
    for (int n = 1; n; n--, gone++) {
        gone->weapons_supplied.destruct();
        let_go(gone->object);
    }
    if (move)
        memcpy(&waiting.elements[index], &waiting.elements[index + 1],
               move * sizeof *waiting.elements);
    waiting.count--;
}

// Slot 15: a level going, and what it holds of it
void Building::own_leave_level(Level *level)
{
    CActive::own_leave_level(level);
    if (is_of(leaving_vehicle, level)) {
        state = STATE_IDLE;
        clear(leaving_vehicle, g_null_object_building);
    }
    int i = -1;
    while (List<ByDestructor>::next_live(supply_units, i))
        if (((CActive *)supply_units->elements[i])->player_part()->get_level() == level) {
            ((ListSlot *)&supply_units)->let_go_at(i);
            i--;
        }
    int count = waiting_orders.count;
    for (i = 0; i < count;) {
        if (is_of(waiting_orders.elements[i].object, level)) {
            drop_at(waiting_orders, i);
            count--;
        } else
            i++;
    }
    count = orders_without_ammunition.count;
    for (i = 0; i < count;) {
        if (is_of(orders_without_ammunition.elements[i].object, level)) {
            remove_at(orders_without_ammunition, i);
            count--;
        } else
            i++;
    }
    count = object_pairs.count;
    for (i = 0; i < count;) {
        if (is_of(object_pairs.elements[i].unit, level)
            || is_of(object_pairs.elements[i].supply_vehicle, level)) {
            object_pairs.remove_at(i);
            count--;
        } else
            i++;
    }
    int place;
    Level *of;
    if (mounted_object(0)
        && IS_A(mounted_object(0), OBJECT_VEHICLE)) {
        of = mounted_object(0)->player_part()->get_level();
        place = 0;
    } else if (mounted_object(1)
               && IS_A(mounted_object(1), OBJECT_VEHICLE)) {
        of = mounted_object(1)->player_part()->get_level();
        place = 1;
    } else
        return;
    if (of == level)
        unmount_object(place);
    else
        mounted_object(place)->leave_level(level);
}

// --- destroyed -------------------------------------------------------------------

// The one it goes with forgotten, and it goes too: with the flags of the one
// that's destroyed as if hit, and at once if that isn't enough
__forceinline void Building::go_with(int flags)
{
    clear(linked_building, g_null_object_building);
    if (this->flags & 4) {
        if ((BYTE)flags) {
            take_hit(&position, 0, 0x7fff, 3);
            if (!(this->flags & 2))
                return;
        }
        tell_and_destroy(0, 0);
    }
}

// The same of a building and of the one it goes with
__forceinline void Building::both_go(Building *next)
{
    Held<Building> last(next->linked_building);
    next->go_with(building_flags);
    if (last.object)
        last.object->go_with(building_flags);
}

// Slot 61: taken off the map
void Building::own_be_destroyed()
{
    int i;
    if (building_kind == BUILDING_WALL)
        is_on = 0;
    leave_supply();
    int kind = values()->kind;
    if ((kind == BUILDING_POWER_PLANT && values()->carried_building_entry != -1)
        || kind == BUILDING_SOLAR_POWER_PLANT || kind == BUILDING_BALLISTIC_CONTROL
        || (kind == BUILDING_PLASMA_CONTROL && !(building_flags & BUILDING_IS_TAKEN_DOWN)))
        doom_carried();
    int count = carried.count;
    for (i = 0; i < count; i++) {
        Building *&slot = ((Building *)carried.elements[i])->carrier;
        Building *old = slot;
        slot = 0;
        if (old)
            old->give_up();
    }
    if (leaving_vehicle)
        leaving_vehicle->tell_and_destroy(0, 0);
    if ((building_kind == BUILDING_TUNNEL_ENTRANCE || building_kind == BUILDING_TELEPORT)
        && linked_building && has_passing_vehicle)
        linked_building->state = STATE_IDLE;
    if ((values()->kind == BUILDING_TUNNEL_ENTRANCE || building_kind == BUILDING_COPULA)
        && linked_building && !(building_flags & BUILDING_IS_TAKEN_DOWN)
        && !(linked_building->building_flags & BUILDING_IS_TAKEN_DOWN)) {
        linked_building->go_with(building_flags);
        Held<Building> other(linked_building);
        clear(linked_building, g_null_object_building);
        if (building_kind == BUILDING_COPULA) {
            if (raised_building) {
                Held<Building> next((Building *)raised_building);
                both_go(next.object);
            } else if (other.object->raised_building) {
                Held<Building> next((Building *)other.object->raised_building);
                both_go(next.object);
            }
        }
    }
    if (building_kind == BUILDING_TELEPORT) {
        ObjectArray **buildings = player_part()->buildings_slot();
        i = -1;
        while (List<ByDestructor>::next_live(*buildings, i)) {
            Building *building = (Building *)(*buildings)->elements[i];
            if (building != this && building->building_kind == BUILDING_TELEPORT
                && building->linked_building == this)
                building->link_and_mark_tile(0);
        }
    }
    if (building_kind == BUILDING_COPULA) {
        if (raised_building) {
            if (IS_A(raised_building, OBJECT_BUILDING)
                && !(raised_building->flags & 4) && (building_kind != BUILDING_COPULA || raising_ticks != -1))
                player_part()->event_for_ai(raised_position.x, raised_position.y, position.layer(),
                                            raised_direction, raised_building->entry_id,
                                            ((Building *)raised_building)->carrier);
            if (raised_building->flags & 4)
                raised_building->tell_and_destroy(0, 0);
        }
    } else if (building_kind == BUILDING_UNDER_COPULA) {
        player_part()->event_for_ai(position.tile_x(), position.tile_y(), position.layer(),
                                    heading, entry_id, carrier);
    }
    kind = values()->kind;
    if (kind != BUILDING_LASER_WALL && (kind != BUILDING_TUNNEL_ENTRANCE
        || (position.z & 0xe000) != 0x2000)) {
        if (kind == BUILDING_GENERATOR || kind == BUILDING_SOLAR_BATTERY || kind == BUILDING_SILO
            || kind == BUILDING_PLASMA_CANNON)
            player_part()->statistics.building_counts[2]++;
        else
            player_part()->statistics.building_counts[0]++;
    }
    CActive::own_be_destroyed();
}

// --- its tick --------------------------------------------------------------------

// The height of the ground at a position
static __forceinline int ground_height(const Position &position)
{
    return (position.z & 0xe000)
           + (position.layer() ? 0x800 : g_ground_height[position.tile_y()][position.tile_x()]);
}

// Whether it's in the middle of its tile
static __forceinline int is_centred(const Position &position)
{
    return !(position.x & 0x7f) && !(position.y & 0x7f);
}
static __forceinline void centre(Position &position)
{
    position.x = (position.x & 0xff00) + 0x80;
    position.y = (position.y & 0xff00) + 0x80;
}

// Slot 40: its tick. While it's falling, that; else what its kind does
int Building::own_tick(int bits)
{
    if (!building_flags || !(building_flags & (0xff & ~BUILDING_IS_TAKEN_DOWN))) {
        if (is_to_be_on && is_on) {
            if (!CActive::own_tick(bits))
                return 0;
        } else {
            if (!tick_working_building(bits))
                return 0;
            if (lights_on)
                set_lights(0);
        }
        if (seeks_source) {
            if (!is_to_be_on)
                return 1;
            if (source_search_ticks <= 0) {
                if (find_power_source(1))
                    seeks_source = 0;
                else if (building_kind == BUILDING_ENERGY_TRANSMITTER)
                    source_search_ticks = 0x1e;
                else {
                    say_no_power();
                    source_search_ticks = 0x50;
                }
            } else
                source_search_ticks--;
        }
        if (is_to_be_on && is_on)
            (this->*tick_function)();
        return 1;
    }
    tick_working_building(bits);
    if (!is_to_be_on || !is_on)
        set_lights(0);
    if (ticks_to_destruction) {
        if (building_flags & BUILDING_COLLAPSES) {
            if (ticks_to_destruction == raising_ticks
                && !(building_flags & (BUILDING_DESTROYS_ITSELF | BUILDING_IS_DOOMED | BUILDING_IS_TAKEN_DOWN)))
                leave_remains((WORD)raising_step, ((short *)&raising_step)[1]);
            int ticks = raising_ticks;
            if (ticks_to_destruction <= ticks) {
                WORD ground = ground_height(position);
                if (ticks > 0 && ground < target_point.z) {
                    int height = position.z - (target_point.z - ground) / ticks;
                    position.z = height < 1 ? 0 : height;
                    if (is_centred(position)) {
                        position.x += next_random() % 32 - 0x10;
                        position.y += next_random() % 32 - 0x10;
                    } else
                        centre(position);
                }
            }
        }
        ticks_to_destruction--;
        set_changed();
        return 1;
    }
    ++references;
    if (building_flags & BUILDING_COLLAPSES) {
        if (!is_centred(position))
            centre(position);
        leave_map(0);
        int x = position.tile_x();
        int y = position.tile_y();
        int layer = position.layer();
        CellArray *&cell = g_cells[(position.y >> 10) * GRID_WIDTH
                                             + (position.x >> 10)];
        Held<CActive> found(0, 0);
        int i = -1;
        while (List<Inline>::next_live(cell, i)) {
            hold(found.object, ((MapObject *)cell->elements[i])->vehicle());
            if (!IS_A(found.object, OBJECT_SCENERY))
                continue;
            Position place = found.object->position;
            if (x != place.tile_x() || y != place.tile_y() || layer != place.layer()
                || found.object->entry_id != entry_values[0x34 / 4])
                continue;
            if (!IS_A(found.object, OBJECT_WATCHING_SCENERY))
                found.object->set_footprint_tiles(4, -1, -1, -1, -1);
            break;
        }
    } else if (building_flags & BUILDING_IS_SOLD) {
        take_down();
    } else if (!(building_flags & BUILDING_IS_TAKEN_DOWN)) {
        if (building_flags & BUILDING_DESTROYS_ITSELF)
            take_hit(&position, 0, 0x7fff, 3);
        else
            take_hit(&position, 0, (WORD)GetHP() + 10, 3);
        PlayerPart *part = player_part();
        if (IS_A(this, OBJECT_VEHICLE))
            part->statistics.vehicles_destroyed_by_player[player_part()->player_number]++;
        else if (IS_A(this, OBJECT_BUILDING)) {
            int kind = values()->kind;
            if (kind != BUILDING_LASER_WALL && (building_kind != BUILDING_TUNNEL_ENTRANCE
                || (position.z & 0xe000) != 0x2000) && kind != BUILDING_GENERATOR
                && kind != BUILDING_SOLAR_BATTERY && kind != BUILDING_SILO
                && kind != BUILDING_PLASMA_CANNON)
                part->statistics.buildings_destroyed_by_player[player_part()->player_number]++;
        }
        if (flags & 2)
            leave_map(0);
    }
    give_up();
    return 0;
}
