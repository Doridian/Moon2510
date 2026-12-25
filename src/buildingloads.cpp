// The supply centre, which has units brought ammunition (src/building.h):
// what those that wait lack, whether a vehicle's load is enough for them,
// and a vehicle loaded with it (src/supply.cpp has the vehicles).
#include <windows.h>
#include <string.h>
#include "arrays.h"
#include "building.h"
#include "buildingstate.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "research.h"
#include "weapon.h"
#include "buildingkind.h"
#include "objectkind.h"

#pragma inline_depth(255)

// --- those that wait ------------------------------------------------------------

// Whether one that waits is still there, and its player's still
__forceinline int is_ours(Building *building, CountedObject *object)
{
    if (!(object->flags & 2) || !(object->flags & 4))
        return 0;
    return ((CActive *)object)->player_part() == building->player_part();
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

__forceinline void ObjectWithOrders::let_go()
{
    set_vftable(&weapons_supplied, &NumberArrayBase::vftable);
    if (weapons_supplied.elements) {
        destruct_words_called(weapons_supplied.elements, weapons_supplied.count);
        deallocate(weapons_supplied.elements);
        weapons_supplied.elements = 0;
    }
    ((NumberArrayBase *)&weapons_supplied)->destruct_root();
    ::let_go(object);
}

// Whether an object is a weapon that isn't full
static __forceinline int lacks(MapObject *object)
{
    return IS_A(object, OBJECT_WEAPON)
        && (((Weapon *)object)->weapon_flags & 1)
        && object->entry_values[0x88 / 4] != ((Weapon *)object)->ammunition;
}

// The best its player has of the ammunition, or -1
__forceinline int Building::ammunition(int id)
{
    PlayerResearch *research = player_part()->player->research;
    return research->best_entry_of_group(id);
}

// Those for whom its player now has ammunition, moved to those that wait
// for a vehicle
void Building::recheck_units_without_ammunition()
{
    int count = orders_without_ammunition.count;
    CountedObject *object = 0;
    int i = 0;
    while (i < count) {
        if (!is_ours(this, orders_without_ammunition.elements[i].object)) {
            drop_at(orders_without_ammunition, i);
            count--;
            continue;
        }
        if (!has_ammunition_for(orders_without_ammunition.elements[i].object)) {
            i++;
            continue;
        }
        hold(object, orders_without_ammunition.elements[i].object);
        int a = orders_without_ammunition.elements[i].goes_first;
        int tick = orders_without_ammunition.elements[i].since_tick;
        orders_without_ammunition.remove_at(i);
        count--;
        add_waiting_unit(object, tick, a);
    }
    let_go(object);
}

// --- what one of them lacks -------------------------------------------------------

static __forceinline void add(AmmunitionLoadArray &loads, int weapon, int id, int count)
{
    int index = loads.count;
    loads.set_size(index + 1, -1, 1);
    AmmunitionLoad *load = &loads.elements[index];
    load->weapon_number = weapon;
    load->ammunition_entry = id;
    load->amount = count;
}

BYTE Building::find_lacking_ammunition(ObjectWithOrders *waiting, int room, int money,
                                       SupplyRequest *what, int *weight, int *cost)
{
    *cost = 0;
    *weight = 0;
    hold(what->supplied_unit, (CActive *)waiting->object);
    what->urgency = 0;
    what->asked_tick = waiting->since_tick;
    if (what->ammunition.count > 0)
        what->ammunition.count = 0;
    CActive *object = what->supplied_unit;
    if (IS_A(object, OBJECT_BUILDING)
        && ((Building *)object)->building_kind == BUILDING_SILO) {
        Building *silo = (Building *)object;
        if (silo->state != STATE_SILO_EMPTY || !silo->is_on)
            return 1;
        int id = ammunition(silo->ammunition_entry);
        if (id == -1)
            return 0;
        ParameterValue *values = ::entry_values(id);
        if ((int)values[0x5c / 4].word > room || (int)values[0x10 / 4].word > money)
            return 0;
        *cost = values[0x10 / 4].word;
        *weight = values[0x5c / 4].word;
        add(what->ammunition, -1, id, 1);
        return 3;
    }
    int left_out = 0;
    int needs = 0;
    if (IS_A(object, OBJECT_MINELAYER)) {
        MineLayer *flyer = (MineLayer *)object;
        int count = flyer->entry_values[0xd0 / 4] - flyer->ammunition;
        if (count) {
            int id = flyer->entry_values[0xcc / 4];
            needs = 1;
            ParameterValue *values = ::entry_values(id);
            if ((int)values[0x54 / 4].word * count + *weight > room)
                return 0;
            if ((int)values[0x10 / 4].word * count + *cost > money)
                return 0;
            *cost += values[0x10 / 4].word * count;
            *weight += values[0x54 / 4].word * count;
            add(what->ammunition, -1, id, count);
        }
    }
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = object->child(i);
        if (!weapon)
            continue;
        if (lacks(weapon) && waiting->weapons_supplied.index_of(i * 2) == -1) {
            needs = 1;
            int id = ammunition(((Weapon *)weapon)->ammunition_entry);
            if (id != -1) {
                int count = weapon->entry_values[0x88 / 4] - ((Weapon *)weapon)->ammunition;
                ParameterValue *values = ::entry_values(id);
                if ((int)values[0x5c / 4].word * count + *weight > room
                    || (int)values[0x10 / 4].word * count + *cost > money) {
                    left_out = 1;
                    break;
                }
                *cost += values[0x10 / 4].word * count;
                *weight += values[0x5c / 4].word * count;
                add(what->ammunition, i * 2, id, count);
            }
        }
        weapon = weapon->child(0);
        if (weapon && lacks(weapon) && waiting->weapons_supplied.index_of(i * 2 + 1) == -1) {
            needs = 1;
            int id = ammunition(((Weapon *)weapon)->ammunition_entry);
            if (id != -1) {
                int count = weapon->entry_values[0x88 / 4] - ((Weapon *)weapon)->ammunition;
                ParameterValue *values = ::entry_values(id);
                if ((int)values[0x5c / 4].word * count + *weight > room
                    || (int)values[0x10 / 4].word * count + *cost > money) {
                    left_out = 1;
                    break;
                }
                *cost += values[0x10 / 4].word * count;
                *weight += values[0x5c / 4].word * count;
                add(what->ammunition, i * 2 + 1, id, count);
            }
        }
    }
    if (what->ammunition.count == 0)
        return needs == 0;
    return 2 + !left_out;
}

// Whether there's one that waits on the surface that a vehicle can bring
// something
int Building::can_supply_any(CActive *vehicle)
{
    Room<SupplyRequest> what;
    what->construct();
    int found = 0;
    int count = waiting_orders.count;
    for (int i = 0; i < count; i++) {
        if (((MapObject *)waiting_orders.elements[i].object)->position.layer() == 1)
            continue;
        int weight;
        int cost;
        BYTE how = find_lacking_ammunition(&waiting_orders.elements[i], vehicle->entry_values[0xc4 / 4],
                                           player_part()->money, what.operator->(), &weight, &cost);
        if (how != 0 && how != 1) {
            found = 1;
            break;
        }
    }
    destruct_array(&what->ammunition, &AmmunitionLoadArrayBase::vftable, what->ammunition.elements);
    let_go(what->supplied_unit);
    return found;
}

// Whether those that wait on the surface lack as much together as it takes to
// send a vehicle (its supply_unit_room), or it's told not to ask (-1: no)
int Building::is_load_worth_sending()
{
    if (supply_unit_room == -1)
        return 0;
    int count = waiting_orders.count;
    int total = 0;
    int i = 0;
    while (i < count) {
        CActive *object = (CActive *)waiting_orders.elements[i].object;
        if (!is_ours(this, object)) {
            drop_at(waiting_orders, i);
            count--;
            continue;
        }
        if (object->position.layer() != 1) {
            if (IS_A(object, OBJECT_BUILDING)
                && ((Building *)object)->building_kind == BUILDING_SILO) {
                Building *silo = (Building *)object;
                if (silo->state == STATE_SILO_EMPTY && silo->is_on) {
                    int id = ammunition(silo->ammunition_entry);
                    if (id != -1) {
                        total += ::entry_values(id)[0x5c / 4].word;
                        if (total >= supply_unit_room)
                            return 1;
                    }
                }
            } else {
                if (IS_A(object, OBJECT_MINELAYER)) {
                    MineLayer *flyer = (MineLayer *)object;
                    int lack = flyer->entry_values[0xd0 / 4] - flyer->ammunition;
                    if (lack) {
                        total += ::entry_values(flyer->entry_values[0xcc / 4])[0x54 / 4].word * lack;
                        if (total >= supply_unit_room)
                            return 1;
                    }
                }
                for (int k = 0; k < 4; k++) {
                    MapObject *weapon = object->child(k);
                    if (!weapon)
                        continue;
                    if (lacks(weapon)
                        && waiting_orders.elements[i].weapons_supplied.index_of(k * 2) == -1) {
                        int id = ammunition(((Weapon *)weapon)->ammunition_entry);
                        if (id != -1) {
                            total += ::entry_values(id)[0x5c / 4].word
                                     * (weapon->entry_values[0x88 / 4]
                                        - ((Weapon *)weapon)->ammunition);
                            if (total >= supply_unit_room)
                                return 1;
                        }
                    }
                    weapon = weapon->child(0);
                    if (weapon && lacks(weapon)
                        && waiting_orders.elements[i].weapons_supplied.index_of(k * 2 + 1) == -1) {
                        int id = ammunition(((Weapon *)weapon)->ammunition_entry);
                        if (id != -1) {
                            total += ::entry_values(id)[0x5c / 4].word
                                     * (weapon->entry_values[0x88 / 4]
                                        - ((Weapon *)weapon)->ammunition);
                            if (total >= supply_unit_room)
                                return 1;
                        }
                    }
                }
            }
        }
        i++;
    }
    return total >= supply_unit_room;
}

// --- a vehicle loaded ---------------------------------------------------------------

// A pair of the unit and the vehicle that goes to it added, both held
static __forceinline void add(HeldPairArray &pairs, const HeldPair &pair)
{
    int index = pairs.count;
    pairs.set_size(index + 1, -1, 1);
    HeldPair *to = &pairs.elements[index];
    hold(to->unit, pair.unit);
    hold(to->supply_vehicle, pair.supply_vehicle);
}

static __forceinline void destroy(SupplyRequest *what)
{
    destruct_array(&what->ammunition, &AmmunitionLoadArrayBase::vftable, what->ammunition.elements);
    let_go(what->supplied_unit);
}

static __forceinline void destroy_called(SupplyRequest *what)
{
    ((Type_00438a80 *)&what->ammunition)->destruct();
    let_go(what->supplied_unit);
}

// Loaded for as many of those that wait as it has room and its player has
// money for, in turn; it's sent out then
void Building::load_supply_vehicle(SupplyVehicle *vehicle)
{
    int count = waiting_orders.count;
    int room;
    vehicle->unload_supplies(&room);
    int i = 0;
    while (i < count) {
        if (!is_ours(this, waiting_orders.elements[i].object)) {
            drop_at(waiting_orders, i);
            count--;
            continue;
        }
        if (((MapObject *)waiting_orders.elements[i].object)->position.layer() == 1) {
            i++;
            continue;
        }
        Room<SupplyRequest> what;
        what->construct();
        int weight;
        int cost;
        BYTE how = find_lacking_ammunition(&waiting_orders.elements[i], room, player_part()->money,
                                           what.operator->(), &weight, &cost);
        if (how == 0) {
            i++;
            destroy_called(what.operator->());
        } else if (how == 1) {
            i++;
            destroy_called(what.operator->());
        } else if (how == 2) {
            if (cost > player_part()->money
                || !vehicle->add_unit_to_supply(what.operator->(), weight, &room)) {
                destroy_called(what.operator->());
                break;
            }
            player_part()->pay(cost, 12);
            HeldPair pair;
            start(pair.unit, waiting_orders.elements[i].object);
            start(pair.supply_vehicle, (CountedObject *)vehicle);
            add(object_pairs, pair);
            for (int k = 0; k < what->ammunition.count; k++)
                waiting_orders.elements[i].weapons_supplied.insert(what->ammunition.elements[k].weapon_number);
            let_go(pair.supply_vehicle);
            FUN_00497010(&pair.unit);
            i++;
            ::destroy(what.operator->());
        } else {
            if (cost > player_part()->money
                || !vehicle->add_unit_to_supply(what.operator->(), weight, &room)) {
                destroy_called(what.operator->());
                break;
            }
            player_part()->pay(cost, 12);
            HeldPair pair;
            start(pair.unit, waiting_orders.elements[i].object);
            start(pair.supply_vehicle, (CountedObject *)vehicle);
            add(object_pairs, pair);
            {
                int move = waiting_orders.count - (i + 1);
                ObjectWithOrders *gone = &waiting_orders.elements[i];
                for (int n = 1; n; n--, gone++) {
                    gone->weapons_supplied.destruct();
                    let_go(gone->object);
                }
                if (move)
                    memcpy(&waiting_orders.elements[i], &waiting_orders.elements[i + 1],
                           move * sizeof *waiting_orders.elements);
                waiting_orders.count--;
            }
            count--;
            let_go(pair.supply_vehicle);
            let_go(pair.unit);
            ::destroy(what.operator->());
        }
    }
    vehicle->begin_supplying();
    state_ticks = 1;
}
