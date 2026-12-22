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

static Class_0073d150 *const DAT_00730a14 = 0;      // no object

static __forceinline Class_00733b90 *part_of(Class_0073d150 *object)
{
    return ((Class_00730aec *)object)->FUN_00477690();
}

static __forceinline int is_of(Class_0073d150 *object, Class_00733b90 *part)
{
    return part_of(object) == part;
}

// Its alliances with the players of these bits ended, theirs with it too
static __forceinline void end_alliances(Class_00730a1c *player, WORD bits)
{
    if (!(player->field_30 & bits)) {
        WORD allies = player->field_3c & bits;
        if (allies)
            for (int k = 0; k < 16; k++)
                if ((allies & (1 << k)) && DAT_00767a6c[k])
                    DAT_00767a6c[k]->FUN_0046fda0(player->field_30);
        player->FUN_0046fda0(bits);
    }
}

// The orders of the part taken out
static __forceinline void remove_orders(Class_00730a68 *orders, const Class_00730a1c *player,
                                        int index)
{
    int count = orders->field_8;
    for (int k = 0; k < count; )
        if (orders->field_4[k].field_8 == player->field_8[index]) {
            orders->remove_at(k);
            count--;
        } else {
            k++;
        }
}

// The part's objects taken out of an array
static __forceinline void remove_objects(Class_0072b384 &objects, Class_00733b90 *part)
{
    int count = objects.field_8;
    for (int k = 0; k < count; )
        if (is_of(objects.field_4[k], part)) {
            remove_object(objects, k);
            count--;
        } else {
            k++;
        }
}

// The elements of the part taken out, and the array once it's empty
static __forceinline void remove_of_part(Class_0072bcd4 *&list, const Class_00730a1c *player,
                                         int index)
{
    int i = -1;
    while (List<ByDestructor>::next_live(list, i))
        if (is_of(list->field_4[i], player->field_8[index])) {
            ((Type_00455890 *)&list)->FUN_0056cbf0(i);
            i--;
        }
}

// The part's own things aren't touched with b
// The scripts' units of its part in the level let go of, before the level is
// destroyed
void Class_00730a1c::LS_0046e880(Class_0073a940 *level, int a)
{
    Class_00733b90 *part = field_8[level ? level_index(level) : 0];
    if (part)
        remove_objects(field_29c, part);
}

void Class_00730a1c::FUN_0046d0d0(Class_0073a940 *level, int b)
{
    int i;
    int index = 0;
    int base = -1;
    Class_00733b90 *base_part = 0;
    field_58->FUN_00528a30(level ? level_index(level) : -1);
    end_alliances(this, (WORD)~field_30);
    if (level)
        index = level_index(level);

    // the last other part whose byte at +0x26 is 1: the base's
    for (i = 0; i < 4; i++)
        if (i != index && field_8[i] && field_8[i]->field_24 == 1) {
            base = i;
            base_part = field_8[i];
        }

    Class_00733b90 *gone = field_8[index];
    if (gone && !b) {
        if (field_98 && is_of(field_98, gone))
            clear(field_98, DAT_00730a14);
        // the transport between the base and the mission goes to the base
        if (field_170 && (is_of(field_170, field_8[index])
                          || field_170->field_128 == field_8[index])) {
            if (!base_part || base_part == field_8[index]) {
                clear(field_170, DAT_00730a14);
                empty(field_174);
            } else {
                if (field_170->field_4 & 0x80 && is_of(field_170, field_8[index]))
                    field_170->field_4 &= ~0x80;
                field_170->FUN_0055a0a0(base_part);
                if (!field_170->FUN_00558b70()) {
                    clear(field_170, DAT_00730a14);
                    empty(field_174);
                } else
                    empty(field_174);
            }
        }
        remove_of_part(field_9c, this, index);
        remove_of_part(field_a0, this, index);
        remove_orders(&field_d8, this, index);
        remove_orders(&field_ec, this, index);
        remove_orders(&field_100, this, index);
        i = -1;
        while (List<ByDestructor>::next_live(field_144, i))
            if (is_of(field_144->field_4[i], field_8[index])) {
                List<ByDeleting>::remove_at(field_144, i);
                if (field_144->field_8 == 0)
                    FUN_0056d130(&field_144);
                field_14c[index]--;
                field_148--;
                i--;
            }
        i = -1;
        while (List<ByDestructor>::next_live(field_174, i))
            if (is_of(field_174->field_4[i], field_8[index])
                || ((Class_007398f0 *)field_174->field_4[i])->field_128 == field_8[index]) {
                List<ByDeleting>::remove_at(field_174, i);
                if (field_174->field_8 == 0)
                    FUN_0056d130((Class_0072bcd4 **)&field_174);
                clear(field_170, DAT_00730a14);
                i--;
            }
        // what the part paid for research counts as the base's
        if (base != -1)
            for (i = 0; i < field_12c.field_8; i++) {
                int paid = field_12c.field_4[i].field_c[index];
                if (paid > 0) {
                    field_12c.field_4[i].field_c[base] += paid;
                    field_12c.field_4[i].field_c[index] = 0;
                }
            }
        remove_objects(field_29c, field_8[index]);
        FUN_0046ef20();
        field_a4 -= field_a8[index];
        field_a8[index] = 0;
        field_114 -= field_118[index];
        field_118[index] = 0;
    }

    // its units, and those its buildings are letting out, off the units' limit
    if (index == 0 && field_8[0] && !b) {
        int used = 0;
        Class_00733c50 **units = field_8[0]->FUN_004cd390();
        i = -1;
        while (List<Inline>::next_live(*units, i))
            used += FUN_004cba20((Class_0072b6fc *)(*units)->field_4[i]);
        Class_0072bcd4 **buildings = field_8[0]->FUN_004cb610();
        i = -1;
        while (List<Inline>::next_live(*buildings, i)) {
            if (((Class_0072c744 *)(*buildings)->field_4[i])->FUN_0042ea00()) {
                ((Class_0072c744 *)(*buildings)->field_4[i])->FUN_0042ed20();
                Class_0073d150 *vehicle =
                    ((Class_0072c744 *)(*buildings)->field_4[i])->FUN_0042ed70();
                if (vehicle)
                    used += FUN_004cba20((Class_0072b6fc *)vehicle);
            }
        }
        if (used > 0)
            field_6c -= used;
    }

    FUN_0046df00(index);
    if (index == 0 && !b) {
        for (i = 1; i < 4; i++)
            if (field_8[i])
                field_8[i]->FUN_004caaa0(level);
        if (field_170)
            field_170->FUN_00547ac0_s15(level);
    }
    for (i = 0; i < 20; i++)
        if (field_1ec[i] && part_of(field_1ec[i])
            && part_of(field_1ec[i])->FUN_004c82b0() == level)
            clear(field_1ec[i], DAT_00730a14);
    if (field_8[index]) {
        field_8[index]->FUN_004c7500(1);
        field_8[index] = 0;
    }
}
