// The buildings (Building, src/building.h) as they're destroyed or
// taken off the map, their whole tick, which lets them collapse, and what
// flies in the way of one that goes up or down.
#include <windows.h>
#include <string.h>
#include "building.h"
#include "lists.h"
#include "level.h"
#include "player.h"
#include "vehicle.h"
#include "command.h"
#include "weapon.h"
#include "buildingkind.h"
#include "objectkind.h"

// The null object the game stores in a slot it clears: 0, in .rdata
static CountedObject *const DAT_0072c740 = 0;

extern "C" int g_random_state;          // a random number's seed

// Random's step: 0 to 0x7fff
static __forceinline int next_random()
{
    g_random_state = g_random_state * 0x343fd + 0x269ec3;
    return (g_random_state >> 16) & 0x7fff;
}

// --- what it holds let go of ---------------------------------------------------

// Slot 14: everything let go of
void Building::FUN_004211b0()
{
    int i;
    CActive::FUN_0040c3d0();
    clear(supplier, DAT_0072c740);
    clear(carrier, DAT_0072c740);
    carried.FUN_0056cee0(0, -1, 1);
    empty(supplied);
    empty(field_17c);
    clear(leaving_vehicle, DAT_0072c740);
    clear(field_238, DAT_0072c740);
    for (i = 0; i < 2; i++)
        clear(field_124[i], DAT_0072c740);
    clear(field_134, DAT_0072c740);
    clear(field_228, DAT_0072c740);
    clear(money_transport, DAT_0072c740);
    clear(field_294, DAT_0072c740);
    for (i = 0; i < 2; i++) {
        clear(field_270[i], DAT_0072c740);
        empty(field_268[i]);
    }
    empty(field_2a4);
    waiting_orders.FUN_00438ab0(0, -1, 1);
    field_2c0.FUN_00438ab0(0, -1, 1);
    if (field_2d4.elements) {
        Type_00438150 *gone = field_2d4.elements;
        for (int n = field_2d4.count; n; n--, gone++)
            gone->deleting_destructor(0);
        deallocate(field_2d4.elements);
        field_2d4.elements = 0;
    }
    field_2d4.room = 0;
    field_2d4.count = 0;
}

// Whether an object's player's part is of the level
static __forceinline int is_of(CountedObject *object, Level *level)
{
    return object && ((CActive *)object)->player_part()->get_level() == level;
}

// MFC's RemoveAt, the element let go of out of line
static __forceinline void drop_at(Class_0072cd00 &waiting, int index)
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
static __forceinline void remove_at(Class_0072cd00 &waiting, int index)
{
    int move = waiting.count - (index + 1);
    ObjectWithOrders *gone = &waiting.elements[index];
    for (int n = 1; n; n--, gone++) {
        gone->field_10.destruct();
        let_go(gone->object);
    }
    if (move)
        memcpy(&waiting.elements[index], &waiting.elements[index + 1],
               move * sizeof *waiting.elements);
    waiting.count--;
}

// Slot 15: a level going, and what it holds of it
void Building::LS_00421490(Level *level)
{
    CActive::FUN_0040c510(level);
    if (is_of(leaving_vehicle, level)) {
        state = 0;
        clear(leaving_vehicle, DAT_0072c740);
    }
    int i = -1;
    while (List<ByDestructor>::next_live(field_2a4, i))
        if (((CActive *)field_2a4->elements[i])->player_part()->get_level() == level) {
            ((ListSlot *)&field_2a4)->FUN_0056cbf0(i);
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
    count = field_2c0.count;
    for (i = 0; i < count;) {
        if (is_of(field_2c0.elements[i].object, level)) {
            remove_at(field_2c0, i);
            count--;
        } else
            i++;
    }
    count = field_2d4.count;
    for (i = 0; i < count;) {
        if (is_of(field_2d4.elements[i].field_0, level) || is_of(field_2d4.elements[i].field_4, level)) {
            field_2d4.remove_at(i);
            count--;
        } else
            i++;
    }
    int place;
    Level *of;
    if (FUN_005463a0_s33(0)
        && (FUN_005463a0_s33(0)->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE) {
        of = FUN_005463a0_s33(0)->player_part()->get_level();
        place = 0;
    } else if (FUN_005463a0_s33(1)
               && (FUN_005463a0_s33(1)->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE) {
        of = FUN_005463a0_s33(1)->player_part()->get_level();
        place = 1;
    } else
        return;
    if (of == level)
        FUN_005463a0_s35(place);
    else
        FUN_005463a0_s33(place)->FUN_00547ac0_s15(level);
}

// --- destroyed -------------------------------------------------------------------

// The one it goes with forgotten, and it goes too: with the flags of the one
// that's destroyed as if hit, and at once if that isn't enough
__forceinline void Building::go_with(int flags)
{
    clear(field_294, DAT_0072c740);
    if (this->flags & 4) {
        if ((BYTE)flags) {
            FUN_0054a1c0(&position, 0, 0x7fff, 3);
            if (!(this->flags & 2))
                return;
        }
        FUN_004778d0(0, 0);
    }
}

// The same of a building and of the one it goes with
__forceinline void Building::both_go(Building *next)
{
    Held<Building> last(next->field_294);
    next->go_with(building_flags);
    if (last.object)
        last.object->go_with(building_flags);
}

// Slot 61: taken off the map
void Building::FUN_00421a60()
{
    int i;
    if (building_kind == BUILDING_WALL)
        is_on = 0;
    FUN_00421990();
    int kind = values()->kind;
    if ((kind == 1 && values()->field_dc != -1) || kind == 2 || kind == 0xe
        || (kind == 0xf && !(building_flags & 0x10)))
        FUN_00422170();
    int count = carried.count;
    for (i = 0; i < count; i++) {
        Building *&slot = ((Building *)carried.elements[i])->carrier;
        Building *old = slot;
        slot = 0;
        if (old)
            old->give_up();
    }
    if (leaving_vehicle)
        leaving_vehicle->FUN_004778d0(0, 0);
    if ((building_kind == BUILDING_TUNNEL_ENTRANCE || building_kind == BUILDING_TELEPORT)
        && field_294 && field_298)
        field_294->state = 0;
    if ((values()->kind == 0x19 || building_kind == BUILDING_COPULA) && field_294
        && !(building_flags & 0x10) && !(field_294->building_flags & 0x10)) {
        field_294->go_with(building_flags);
        Held<Building> other(field_294);
        clear(field_294, DAT_0072c740);
        if (building_kind == BUILDING_COPULA) {
            if (field_238) {
                Held<Building> next((Building *)field_238);
                both_go(next.object);
            } else if (other.object->field_238) {
                Held<Building> next((Building *)other.object->field_238);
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
                && building->field_294 == this)
                building->FUN_00430ba0(0);
        }
    }
    if (building_kind == BUILDING_COPULA) {
        if (field_238) {
            if ((field_238->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING
                && !(field_238->flags & 4) && (building_kind != BUILDING_COPULA || field_25c != -1))
                player_part()->FUN_004cc8e0(field_23c.x, field_23c.y, position.layer(),
                                            field_244, field_238->entry_id,
                                            ((Building *)field_238)->carrier);
            if (field_238->flags & 4)
                field_238->FUN_004778d0(0, 0);
        }
    } else if (building_kind == BUILDING_UNDER_COPULA) {
        player_part()->FUN_004cc8e0(position.tile_x(), position.tile_y(), position.layer(),
                                    heading, entry_id, carrier);
    }
    kind = values()->kind;
    if (kind != 0x1b && (kind != 0x19 || (position.z & 0xe000) != 0x2000)) {
        if (kind == 0x16 || kind == 0x17 || kind == 0x14 || kind == 0x15)
            player_part()->statistics.field_40[2]++;
        else
            player_part()->statistics.field_40[0]++;
    }
    CActive::FUN_0040d6e0();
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
int Building::FUN_00424f10(int a)
{
    if (!building_flags || !(building_flags & 0xef)) {
        if (is_to_be_on && is_on) {
            if (!FUN_0040e800(a))
                return 0;
        } else {
            if (!FUN_0040eaf0(a))
                return 0;
            if (lights_on)
                FUN_00477de0(0);
        }
        if (field_118) {
            if (!is_to_be_on)
                return 1;
            if (field_11c <= 0) {
                if (find_power_source(1))
                    field_118 = 0;
                else if (building_kind == BUILDING_ENERGY_TRANSMITTER)
                    field_11c = 0x1e;
                else {
                    FUN_00410840();
                    field_11c = 0x50;
                }
            } else
                field_11c--;
        }
        if (is_to_be_on && is_on)
            (this->*tick_function)();
        return 1;
    }
    FUN_0040eaf0(a);
    if (!is_to_be_on || !is_on)
        FUN_00477de0(0);
    if (field_122) {
        if (building_flags & 4) {
            if (field_122 == field_25c && !(building_flags & 0x13))
                FUN_00477b80((WORD)field_264, ((short *)&field_264)[1]);
            int ticks = field_25c;
            if (field_122 <= ticks) {
                WORD ground = ground_height(position);
                if (ticks > 0 && ground < field_104.z) {
                    int height = position.z - (field_104.z - ground) / ticks;
                    position.z = height < 1 ? 0 : height;
                    if (is_centred(position)) {
                        position.x += next_random() % 32 - 0x10;
                        position.y += next_random() % 32 - 0x10;
                    } else
                        centre(position);
                }
            }
        }
        field_122--;
        set_changed();
        return 1;
    }
    ++references;
    if (building_flags & 4) {
        if (!is_centred(position))
            centre(position);
        FUN_00476a20(0);
        int x = position.tile_x();
        int y = position.tile_y();
        int layer = position.layer();
        CellArray *&cell = g_cells[(position.y >> 10) * GRID_WIDTH
                                             + (position.x >> 10)];
        Held<CActive> found(0, 0);
        int i = -1;
        while (List<Inline>::next_live(cell, i)) {
            hold(found.object, ((MapObject *)cell->elements[i])->vehicle());
            if ((found.object->class_bits() & OBJECT_SCENERY) != OBJECT_SCENERY)
                continue;
            Position place = found.object->position;
            if (x != place.tile_x() || y != place.tile_y() || layer != place.layer()
                || found.object->entry_id != entry_values[0x34 / 4])
                continue;
            if ((found.object->class_bits() & 0x20201) != 0x20201)
                found.object->FUN_00547380(4, -1, -1, -1, -1);
            break;
        }
    } else if (building_flags & 8) {
        LS_00434e80();
    } else if (!(building_flags & 0x10)) {
        if (building_flags & 1)
            FUN_0054a1c0(&position, 0, 0x7fff, 3);
        else
            FUN_0054a1c0(&position, 0, (WORD)GetHP() + 10, 3);
        PlayerPart *part = player_part();
        if ((class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE)
            part->statistics.field_ac[player_part()->player_number]++;
        else if ((class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
            int kind = values()->kind;
            if (kind != 0x1b && (building_kind != BUILDING_TUNNEL_ENTRANCE
                || (position.z & 0xe000) != 0x2000) && kind != 0x16 && kind != 0x17 && kind != 0x14
                && kind != 0x15)
                part->statistics.field_6c[player_part()->player_number]++;
        }
        if (flags & 2)
            FUN_00476a20(0);
    }
    give_up();
    return 0;
}
