// The computer player's buildings in a level (src/ai.h): the power they
// need, and what its launchers aim at.
#include <windows.h>
#include <string.h>
#include "ai.h"
#include "player.h"
#include "part.h"
#include "unit.h"
#include "building.h"
#include "command.h"
#include "lists.h"
#include "mission.h"

// The simulation's generator, inline wherever it's used
static __forceinline int next_random()
{
    DAT_00757134 = DAT_00757134 * 214013 + 2531011;
    return (DAT_00757134 >> 16) & 0x7fff;
}

static __forceinline Class_0072c744 *building_at(Class_0072bcd4 *list, int index)
{
    return static_cast<Class_0072c744 *>(list->field_4[index]);
}

// The part's building of a number (Class_0072c744's field_2ec), or 0
static __forceinline Class_0072c744 *numbered(Class_00733b90 *part, int number)
{
    Type_00455890 *list = (Type_00455890 *)part->FUN_004cb610();
    int i = -1;
    while (list->FUN_00455890(&i)) {
        Class_0072c744 *building = building_at(list->field_0, i);
        if (building->field_2f0 == number)
            return building;
    }
    return 0;
}

// How many buildings the part has of a kind, by those numbers: the walk out
// of line, and inline
static __forceinline int count_of(Class_00733b90 *part, int kind)
{
    Type_00455890 *list = (Type_00455890 *)part->FUN_004cb610();
    int count = 0;
    int i = -1;
    while (list->FUN_00455890(&i))
        if ((building_at(list->field_0, i)->field_2f0 & (int)0xffff0000) == kind << 16)
            count++;
    return count;
}
static __forceinline int count_inline(Class_00733b90 *part, int kind)
{
    Class_0072bcd4 **list = part->FUN_004cb610();
    int count = 0;
    int i = -1;
    while (List<ByDeleting>::next_live(*list, i))
        if ((building_at(*list, i)->field_2f0 & (int)0xffff0000) == kind << 16)
            count++;
    return count;
}

// --- power --------------------------------------------------------------------------

// Something carried by a building meant to be built: count of it
static __forceinline void plan_carried(Class_0073ab3c *ai, int number, int count)
{
    Type_0058f470 *plan = ai->FUN_0057ceb0(0xff);
    plan->field_0 = 1;
    plan->field_8 = number;
    plan->field_18 = count;
}

// Whether it's one of the kinds that make power or pass it on
static __forceinline int is_supply(int kind)
{
    return kind == 1 || kind == 2 || kind == 0x17 || kind == 0x16;
}

static __forceinline BOOL needs_power(Class_0072c744 *building)
{
    return (unsigned)building->values()->field_d4 > 0;
}

void Class_0073ab3c::FUN_00586280()
{
    if (field_1c4 & 0x400) {
        field_1cc |= 0x10;
        Class_0072bcd4 **list = field_44->FUN_004cb610();
        int i = -1;
        if (field_44->field_8->field_2c == 3) {
            int made = 0, needed = 0, given = 0;
            while (List<ByDeleting>::next_live(*list, i)) {
                Class_0072c744 *building = building_at(*list, i);
                int kind = building->field_fc;
                if (!is_supply(kind)) {
                    if (kind == 4)
                        given += building->values()->field_f0;
                    else
                        needed += building->values()->field_d4;
                } else
                    made += building->FUN_004203c0();
            }
            if (given < needed)
                FUN_0057d390(5, -1, -1, -1, 0xff);
            if (needed * 2 < made)
                return;
            int number = 0x10000;
            Class_0072c744 *building;
            for (; (building = numbered(field_44, number)) != 0; number++)
                if (building->FUN_0042efe0() < 7) {
                    plan_carried(this, number, 7);
                    field_1cc &= ~0x10;
                    return;
                }
            number = 0x10000;
            while (FUN_005784a0(number))
                number++;
            plan_carried(this, number, 7);
            FUN_0057d390(1, number, -1, -1, 0xff);
            field_1cc &= ~0x10;
            return;
        }
        while (List<ByDeleting>::next_live(*list, i)) {
            Class_0072c744 *building = building_at(*list, i);
            if (is_supply(building->field_fc) || !needs_power(building) || building->field_114
                || !building->field_110)
                continue;
            int n = -1;
            Class_0072c744 *supplier;
            while ((supplier = building->FUN_0041f150(&n).field_0) != 0) {
                int most = supplier->values()->field_e0;
            if (supplier->FUN_0042efe0() >= most)
                    continue;
                int needed = building->values()->field_d4;
                int most_given = supplier->FUN_00422d30();
                if (most_given - supplier->FUN_00422d70() < needed) {
                    int number = supplier->field_2f0;
                    int count = supplier->FUN_0042efe0() + 1;
                    plan_carried(this, number, count);
                    field_1cc &= ~0x10;
                    return;
                }
            }
            switch ((unsigned)count_of(field_44, 1)) {
            case 0:
            case 1:
                next_random();
            case 2:
                next_random();
            }
            if (next_random() & 1 && field_44->field_8->field_2c == 1 && count_inline(field_44, 1) > 0)
                FUN_0057d390(4, -1, high_byte(building->field_24.field_0), high_byte(building->field_24.field_2),
                             0xff);
            else
                FUN_0057d390(1, -1, high_byte(building->field_24.field_0), high_byte(building->field_24.field_2),
                             0xff);
        }
    } else
        field_1cc |= 0x10;
}

// --- its launchers ---------------------------------------------------------------------

// The first of an enemy's buildings in the level of a kind, or of any for -1
static __forceinline Class_0072c744 *enemy_building(Class_0073ab3c *ai, int kind)
{
    Class_00730a1c *enemy = DAT_00767a6c[ai->field_ec];
    Class_0073a940 *level = ai->field_44->FUN_004c82b0();
    if (!enemy)
        return 0;
    Type_00455890 *list
        = (Type_00455890 *)enemy->FUN_0046ded0(level_index(level))->FUN_004cb610();
    int i = -1;
    while (list->FUN_00455890(&i)) {
        Class_0072c744 *building = building_at(list->field_0, i);
        if (building->field_fc == kind || kind < 0)
            return building;
    }
    return 0;
}

// A launcher told to fire at an object's tile
static __forceinline void fire(Class_0072c744 *launcher, int type, Class_0072c744 *target)
{
    Class_0072dd94 *command = make_command(type);
    command->field_10[0] = high_byte(target->field_24.field_0);
    command->field_10[1] = high_byte(target->field_24.field_2);
    launcher->FUN_005463a0_s346(command);
    release(command);
}

void Class_0073ab3c::FUN_00580b30()
{
    if (!(field_1c4 & 0x80000))
        return;
    FUN_0057e850();
    if (field_ec < 0)
        return;
    for (int number = 0x170000; number < 0x170004; number++) {
        Class_0072c744 *launcher = numbered(field_44, number);
        if (!launcher)
            continue;
        while (field_20c.field_8 && !(field_20c.field_4[0]->field_4 & 2))
            List<ByDeleting>::remove_at(&field_20c, 0);
        Class_0072c744 *target = 0;
        if (field_20c.field_8)
            target = (Class_0072c744 *)field_20c.field_4[0];
        for (int i = 0; i < field_2b0.field_8; i++) {
            target = enemy_building(this, field_2b0.field_4[i]);
            if (target)
                break;
        }
        if (!target)
            target = enemy_building(this, 1);
        if (!target)
            target = enemy_building(this, 2);
        if (!target)
            target = enemy_building(this, -1);
        if (!target)
            continue;
        if (field_44->field_8->field_2c == 3) {
            if (launcher->FUN_00434a10() && field_44->FUN_004c82b0()->FUN_00568160())
                fire(launcher, 0x131, target);
            else if (launcher->FUN_00434a10() && field_44->FUN_004c82b0()->FUN_00568180())
                fire(launcher, 0x132, target);
        } else
            fire(launcher, 0x120, target);
    }
}
