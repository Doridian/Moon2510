// A level gone and the player's part in it (0x46d0d0): what the player keeps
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

static CountedObject *const DAT_00730a14 = 0;       // no object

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
        WORD allies = player->field_3c & bits;
        if (allies)
            for (int k = 0; k < 16; k++)
                if ((allies & (1 << k)) && g_players[k])
                    g_players[k]->FUN_0046fda0(player->player_bit);
        player->FUN_0046fda0(bits);
    }
}

// The orders of the part taken out
static __forceinline void remove_orders(Class_00730a68 *orders, PlayerPart *part)
{
    int count = orders->count;
    for (int k = 0; k < count; )
        if (orders->elements[k].field_8 == part) {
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
            ((ListSlot *)&list)->FUN_0056cbf0(i);
            i--;
        }
}

// The part's own things aren't touched with b
void Player::FUN_0046d0d0(Level *level, int b)
{
    int i;
    int index = 0;
    int base = -1;
    PlayerPart *base_part = 0;
    research->FUN_00528a30(level ? level_index(level) : -1);
    end_alliances(this, (WORD)~player_bit);
    if (level)
        index = level_index(level);

    // the last other part whose byte at +0x26 is 1: the base's
    for (i = 0; i < 4; i++)
        if (i != index && parts[i] && parts[i]->is_base == 1) {
            base = i;
            base_part = parts[i];
        }

    PlayerPart *gone = parts[index];
    if (gone && !b) {
        if (field_98 && is_of(field_98, gone))
            clear(field_98, DAT_00730a14);
        // the transport between the base and the mission goes to the base
        if (transport && (is_of(transport, gone)
                          || transport->field_128 == gone)) {
            if (!base_part || base_part == gone) {
                clear(transport, DAT_00730a14);
                empty(field_174);
            } else {
                if (transport->flags & 0x80 && is_of(transport, gone))
                    transport->flags &= ~0x80;
                transport->FUN_0055a0a0(base_part);
                if (!transport->FUN_00558b70()) {
                    clear(transport, DAT_00730a14);
                    empty(field_174);
                } else
                    empty(field_174);
            }
        }
        remove_of_part(field_9c, gone);
        remove_of_part(field_a0, gone);
        remove_orders(&ordered_vehicles, gone);
        remove_orders(&field_ec, gone);
        remove_orders(&field_100, gone);
        i = -1;
        while (List<ByDestructor>::next_live(labs, i))
            if (is_of(labs->elements[i], gone)) {
                List<ByDeleting>::remove_at(labs, i);
                if (labs->count == 0)
                    FUN_0056d130(&labs);
                field_14c[index]--;
                lab_count--;
                i--;
            }
        i = -1;
        while (List<ByDestructor>::next_live(field_174, i))
            if (is_of(field_174->elements[i], gone)
                || ((Transport *)field_174->elements[i])->field_128 == gone) {
                List<ByDeleting>::remove_at(field_174, i);
                if (field_174->count == 0)
                    FUN_0056d130((ObjectArray **)&field_174);
                clear(transport, DAT_00730a14);
                i--;
            }
        // what the part paid for research counts as the base's
        if (base != -1)
            for (i = 0; i < research_queue.count; i++) {
                int paid = research_queue.elements[i].field_c[index];
                if (paid > 0) {
                    research_queue.elements[i].field_c[base] += paid;
                    research_queue.elements[i].field_c[index] = 0;
                }
            }
        remove_objects(field_29c, gone);
        FUN_0046ef20();
        field_a4 -= field_a8[index];
        field_a8[index] = 0;
        field_114 -= field_118[index];
        field_118[index] = 0;
    }

    // its units, and those its buildings are letting out, off the units' limit
    if (index == 0 && parts[0] && !b) {
        int used = 0;
        VehicleArray **units = parts[0]->FUN_004cd390();
        i = -1;
        while (List<Inline>::next_live(*units, i))
            used += LS_004cc3f0((CActive *)(*units)->elements[i]);
        ObjectArray **buildings = parts[0]->buildings_slot();
        i = -1;
        while (List<Inline>::next_live(*buildings, i)) {
            if (((Building *)(*buildings)->elements[i])->FUN_0042ea00()) {
                ((Building *)(*buildings)->elements[i])->FUN_0042ed20();
                CountedObject *vehicle =
                    ((Building *)(*buildings)->elements[i])->FUN_0042ed70();
                if (vehicle)
                    used += LS_004cc3f0((CActive *)vehicle);
            }
        }
        if (used > 0)
            field_6c -= used;
    }

    FUN_0046df00(index);
    if (index == 0 && !b) {
        for (i = 1; i < 4; i++)
            if (parts[i])
                parts[i]->FUN_004caaa0(level);
        if (transport)
            transport->FUN_00547ac0_s15(level);
    }
    for (i = 0; i < 20; i++)
        if (script_units[i] && part_of(script_units[i])
            && part_of(script_units[i])->get_level() == level)
            clear(script_units[i], DAT_00730a14);
    if (parts[index]) {
        parts[index]->deleting_destructor(1);
        parts[index] = 0;
    }
}
