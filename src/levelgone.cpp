// A level gone and the player's part in it (Player::level_removed): what the player keeps
// of the part's units and buildings let go of, and the part deleted.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "building.h"
#include "transport.h"
#include "command.h"
#include "lists.h"
#include "arrays.h"

static CountedObject *const g_null_object_player = 0;  // no object

static __forceinline PlayerPart *part_of(CountedObject *object)
{
    return ((MapObject *)object)->player_part();
}

static __forceinline int is_of(CountedObject *object, PlayerPart *part)
{
    return part_of(object) == part;
}

// Its alliances with the players of these bits ended, theirs with it too
static __forceinline void end_alliances(Player *player, WORD bits)
{
    if (!(player->player_bit & bits)) {
        WORD allies = player->allies & bits;
        if (allies)
            for (int k = 0; k < 16; k++)
                if ((allies & (1 << k)) && g_players[k])
                    g_players[k]->make_enemies(player->player_bit);
        player->make_enemies(bits);
    }
}

// The orders of the part taken out
static __forceinline void remove_orders(OrderedVehicleArray *orders, PlayerPart *part)
{
    int count = orders->count;
    for (int k = 0; k < count; )
        if (orders->elements[k].paying_part == part) {
            orders->remove_at(k);
            count--;
        } else {
            k++;
        }
}

// The part's objects taken out of an array
static __forceinline void remove_objects(OrderArray &objects, PlayerPart *part)
{
    int count = objects.count;
    for (int k = 0; k < count; )
        if (is_of(objects.elements[k], part)) {
            remove_object(objects, k);
            count--;
        } else {
            k++;
        }
}

// The elements of the part taken out, and the array once it's empty
static __forceinline void remove_of_part(ObjectArray *&list, PlayerPart *part)
{
    int i = -1;
    while (List<ByDestructor>::next_live(list, i))
        if (is_of(list->elements[i], part)) {
            ((ListSlot *)&list)->let_go_at(i);
            i--;
        }
}

// The part's own things aren't touched with b
void Player::level_removed(Level *level, int everything_goes)
{
    int i;
    int index = 0;
    int base = -1;
    PlayerPart *base_part = 0;
    research->end_level(level ? level_index(level) : -1);
    end_alliances(this, (WORD)~player_bit);
    if (level)
        index = level_index(level);

    // the last other part whose is_base is 1: the base's
    for (i = 0; i < 4; i++)
        if (i != index && parts[i] && parts[i]->is_base == 1) {
            base = i;
            base_part = parts[i];
        }

    PlayerPart *gone = parts[index];
    if (gone && !everything_goes) {
        if (orbit_building && is_of(orbit_building, gone))
            clear(orbit_building, g_null_object_player);
        // the transport between the base and the mission goes to the base
        if (transport && (is_of(transport, gone)
                          || transport->destination_part == gone)) {
            if (!base_part || base_part == gone) {
                clear(transport, g_null_object_player);
                empty(transports_from_orbit);
            } else {
                if (transport->flags & 0x80 && is_of(transport, gone))
                    transport->flags &= ~0x80;
                transport->give_to_part(base_part);
                if (!transport->come_to_destination()) {
                    clear(transport, g_null_object_player);
                    empty(transports_from_orbit);
                } else
                    empty(transports_from_orbit);
            }
        }
        remove_of_part(buildings_waiting_for_transport, gone);
        remove_of_part(buildings_being_served, gone);
        remove_orders(&ordered_vehicles, gone);
        remove_orders(&orders_on_their_way, gone);
        remove_orders(&orders_on_their_way_up, gone);
        i = -1;
        while (List<ByDestructor>::next_live(labs, i))
            if (is_of(labs->elements[i], gone)) {
                List<ByDeleting>::remove_at(labs, i);
                if (labs->count == 0)
                    delete_object_array(&labs);
                labs_by_level[index]--;
                lab_count--;
                i--;
            }
        i = -1;
        while (List<ByDestructor>::next_live(transports_from_orbit, i))
            if (is_of(transports_from_orbit->elements[i], gone)
                || ((Transport *)transports_from_orbit->elements[i])->destination_part == gone) {
                List<ByDeleting>::remove_at(transports_from_orbit, i);
                if (transports_from_orbit->count == 0)
                    delete_object_array((ObjectArray **)&transports_from_orbit);
                clear(transport, g_null_object_player);
                i--;
            }
        // what the part paid for research counts as the base's
        if (base != -1)
            for (i = 0; i < research_queue.count; i++) {
                int paid = research_queue.elements[i].paid_by_part[index];
                if (paid > 0) {
                    research_queue.elements[i].paid_by_part[base] += paid;
                    research_queue.elements[i].paid_by_part[index] = 0;
                }
            }
        remove_objects(special_tab_units, gone);
        labs_changed();
        building_transports_out -= building_transports_by_level[index];
        building_transports_by_level[index] = 0;
        vehicles_awaited -= vehicles_awaited_by_level[index];
        vehicles_awaited_by_level[index] = 0;
    }

    // its units, and those its buildings are letting out, off the units' limit
    if (index == 0 && parts[0] && !everything_goes) {
        int used = 0;
        VehicleArray **units = parts[0]->vehicles_slot();
        i = -1;
        while (List<Inline>::next_live(*units, i))
            used += counted_unit_cost((CActive *)(*units)->elements[i]);
        ObjectArray **buildings = parts[0]->buildings_slot();
        i = -1;
        while (List<Inline>::next_live(*buildings, i)) {
            if (((Building *)(*buildings)->elements[i])->get_makes_units()) {
                ((Building *)(*buildings)->elements[i])->give_back_units_limit();
                CountedObject *vehicle =
                    ((Building *)(*buildings)->elements[i])->get_leaving_vehicle();
                if (vehicle)
                    used += counted_unit_cost((CActive *)vehicle);
            }
        }
        if (used > 0)
            units_limit_used -= used;
    }

    empty_part(index);
    if (index == 0 && !everything_goes) {
        for (i = 1; i < 4; i++)
            if (parts[i])
                parts[i]->leave_level(level);
        if (transport)
            transport->leave_level(level);
    }
    for (i = 0; i < 20; i++)
        if (script_units[i] && part_of(script_units[i])
            && part_of(script_units[i])->get_level() == level)
            clear(script_units[i], g_null_object_player);
    if (parts[index]) {
        parts[index]->deleting_destructor(1);
        parts[index] = 0;
    }
}
