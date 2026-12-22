// The building that has units brought ammunition (kind 8, src/building.h):
// what those that wait lack, whether a vehicle's load is enough for them,
// and a vehicle loaded with it (src/supply.cpp has the vehicles).
#include <windows.h>
#include <string.h>
#include "arrays.h"
#include "building.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "research.h"
#include "weapon.h"

#pragma inline_depth(255)

// --- those that wait ------------------------------------------------------------

// Whether one that waits is still there, and its player's still
__forceinline int is_ours(Class_0072c744 *building, Class_0073d150 *object)
{
    if (!(object->field_4 & 2) || !(object->field_4 & 4))
        return 0;
    return ((Class_0072b6fc *)object)->FUN_00477690() == building->FUN_00477690();
}

// MFC's RemoveAt, the element let go of out of line
static __forceinline void drop_at(Class_0072cd00 &waiting, int index)
{
    int move = waiting.field_8 - (index + 1);
    Type_00437b30 *gone = &waiting.field_4[index];
    for (int n = 1; n; n--, gone++)
        gone->FUN_00431570();
    if (move)
        memcpy(&waiting.field_4[index], &waiting.field_4[index + 1],
               move * sizeof *waiting.field_4);
    waiting.field_8--;
}

__forceinline void Type_00437b30::let_go()
{
    set_vftable(&field_10, &Class_0072b6b0::vftable);
    if (field_10.field_4) {
        FUN_005f0340(field_10.field_4, field_10.field_8);
        FUN_0071e2bc(field_10.field_4);
        field_10.field_4 = 0;
    }
    ((Class_0072b6b0 *)&field_10)->FUN_00431d00();
    ::let_go(field_0);
}

// Whether an object is a weapon that isn't full
static __forceinline int lacks(Class_00730aec *object)
{
    return (object->FUN_00404110() & 0x102) == 0x102
        && (((Class_0072d8d4 *)object)->field_72 & 1)
        && object->field_10[0x88 / 4] != ((Class_0072d8d4 *)object)->field_80;
}

// The best its player has of the ammunition, or -1
__forceinline int Class_0072c744::ammunition(int id)
{
    Class_00735134 *research = FUN_00477690()->field_8->field_58;
    return research->FUN_0052bff0(id);
}

// Those for whom its player now has ammunition, moved to those that wait
// for a vehicle
void Class_0072c744::FUN_00431a80()
{
    int count = field_2c0.field_8;
    Class_0073d150 *object = 0;
    int i = 0;
    while (i < count) {
        if (!is_ours(this, field_2c0.field_4[i].field_0)) {
            drop_at(field_2c0, i);
            count--;
            continue;
        }
        if (!FUN_00431940(field_2c0.field_4[i].field_0)) {
            i++;
            continue;
        }
        hold(object, field_2c0.field_4[i].field_0);
        int a = field_2c0.field_4[i].field_4;
        int tick = field_2c0.field_4[i].field_c;
        field_2c0.remove_at(i);
        count--;
        FUN_004313d0(object, tick, a);
    }
    let_go(object);
}

// --- what one of them lacks -------------------------------------------------------

static __forceinline void add(Class_007377e4 &loads, int weapon, int id, int count)
{
    int index = loads.field_8;
    loads.FUN_004bd970(index + 1, -1, 1);
    Type_0054f070 *load = &loads.field_4[index];
    load->field_0 = weapon;
    load->field_4 = id;
    load->field_8 = count;
}

BYTE Class_0072c744::FUN_004324b0(Type_00437b30 *waiting, int room, int money,
                                  Type_0054c470 *what, int *weight, int *cost)
{
    *cost = 0;
    *weight = 0;
    hold(what->field_0, (Class_0072b6fc *)waiting->field_0);
    what->field_4 = 0;
    what->field_8 = waiting->field_c;
    if (what->field_c.field_8 > 0)
        what->field_c.field_8 = 0;
    Class_0072b6fc *object = what->field_0;
    if ((object->FUN_00404110() & 0x10101) == 0x10101
        && ((Class_0072c744 *)object)->field_fc == 0x14) {
        Class_0072c744 *silo = (Class_0072c744 *)object;
        if (silo->field_150 != 0xd || !silo->field_114)
            return 1;
        int id = ammunition(silo->field_224);
        if (id == -1)
            return 0;
        Type_00550230 *values = entry_values(id);
        if ((int)values[0x5c / 4].word > room || (int)values[0x10 / 4].word > money)
            return 0;
        *cost = values[0x10 / 4].word;
        *weight = values[0x5c / 4].word;
        add(what->field_c, -1, id, 1);
        return 3;
    }
    int left_out = 0;
    int needs = 0;
    if ((object->FUN_00404110() & 0x8c00101) == 0x8c00101) {
        Class_00735bc4 *flyer = (Class_00735bc4 *)object;
        int count = flyer->field_10[0xd0 / 4] - flyer->field_198;
        if (count) {
            int id = flyer->field_10[0xcc / 4];
            needs = 1;
            Type_00550230 *values = entry_values(id);
            if ((int)values[0x54 / 4].word * count + *weight > room)
                return 0;
            if ((int)values[0x10 / 4].word * count + *cost > money)
                return 0;
            *cost += values[0x10 / 4].word * count;
            *weight += values[0x54 / 4].word * count;
            add(what->field_c, -1, id, count);
        }
    }
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = object->FUN_005463a0(i);
        if (!weapon)
            continue;
        if (lacks(weapon) && waiting->field_10.index_of(i * 2) == -1) {
            needs = 1;
            int id = ammunition(((Class_0072d8d4 *)weapon)->field_7c);
            if (id != -1) {
                int count = weapon->field_10[0x88 / 4] - ((Class_0072d8d4 *)weapon)->field_80;
                Type_00550230 *values = entry_values(id);
                if ((int)values[0x5c / 4].word * count + *weight > room
                    || (int)values[0x10 / 4].word * count + *cost > money) {
                    left_out = 1;
                    break;
                }
                *cost += values[0x10 / 4].word * count;
                *weight += values[0x5c / 4].word * count;
                add(what->field_c, i * 2, id, count);
            }
        }
        weapon = weapon->FUN_005463a0(0);
        if (weapon && lacks(weapon) && waiting->field_10.index_of(i * 2 + 1) == -1) {
            needs = 1;
            int id = ammunition(((Class_0072d8d4 *)weapon)->field_7c);
            if (id != -1) {
                int count = weapon->field_10[0x88 / 4] - ((Class_0072d8d4 *)weapon)->field_80;
                Type_00550230 *values = entry_values(id);
                if ((int)values[0x5c / 4].word * count + *weight > room
                    || (int)values[0x10 / 4].word * count + *cost > money) {
                    left_out = 1;
                    break;
                }
                *cost += values[0x10 / 4].word * count;
                *weight += values[0x5c / 4].word * count;
                add(what->field_c, i * 2 + 1, id, count);
            }
        }
    }
    if (what->field_c.field_8 == 0)
        return needs == 0;
    return 2 + !left_out;
}

// Whether there's one that waits on the surface that a vehicle can bring
// something
int Class_0072c744::FUN_00432bd0(Class_0072b6fc *vehicle)
{
    Room<Type_0054c470> what;
    what->FUN_0054c470();
    int found = 0;
    int count = field_2ac.field_8;
    for (int i = 0; i < count; i++) {
        if (((Class_00730aec *)field_2ac.field_4[i].field_0)->field_24.layer() == 1)
            continue;
        int weight;
        int cost;
        BYTE how = FUN_004324b0(&field_2ac.field_4[i], vehicle->field_10[0xc4 / 4],
                                FUN_00477690()->field_48, what.operator->(), &weight, &cost);
        if (how != 0 && how != 1) {
            found = 1;
            break;
        }
    }
    destruct_array(&what->field_c, &Class_0072cd80::vftable, what->field_c.field_4);
    let_go(what->field_0);
    return found;
}

// Whether those that wait on the surface lack as much together as it takes to
// send a vehicle (its +0x2a8), or it's told not to ask (-1: no)
int Class_0072c744::FUN_00433270()
{
    if (field_2a8 == -1)
        return 0;
    int count = field_2ac.field_8;
    int total = 0;
    int i = 0;
    while (i < count) {
        Class_0072b6fc *object = (Class_0072b6fc *)field_2ac.field_4[i].field_0;
        if (!is_ours(this, object)) {
            drop_at(field_2ac, i);
            count--;
            continue;
        }
        if (object->field_24.layer() != 1) {
            if ((object->FUN_00404110() & 0x10101) == 0x10101
                && ((Class_0072c744 *)object)->field_fc == 0x14) {
                Class_0072c744 *silo = (Class_0072c744 *)object;
                if (silo->field_150 == 0xd && silo->field_114) {
                    int id = ammunition(silo->field_224);
                    if (id != -1) {
                        total += entry_values(id)[0x5c / 4].word;
                        if (total >= field_2a8)
                            return 1;
                    }
                }
            } else {
                if ((object->FUN_00404110() & 0x8c00101) == 0x8c00101) {
                    Class_00735bc4 *flyer = (Class_00735bc4 *)object;
                    int lack = flyer->field_10[0xd0 / 4] - flyer->field_198;
                    if (lack) {
                        total += entry_values(flyer->field_10[0xcc / 4])[0x54 / 4].word * lack;
                        if (total >= field_2a8)
                            return 1;
                    }
                }
                for (int k = 0; k < 4; k++) {
                    Class_00730aec *weapon = object->FUN_005463a0(k);
                    if (!weapon)
                        continue;
                    if (lacks(weapon)
                        && field_2ac.field_4[i].field_10.index_of(k * 2) == -1) {
                        int id = ammunition(((Class_0072d8d4 *)weapon)->field_7c);
                        if (id != -1) {
                            total += entry_values(id)[0x5c / 4].word
                                     * (weapon->field_10[0x88 / 4]
                                        - ((Class_0072d8d4 *)weapon)->field_80);
                            if (total >= field_2a8)
                                return 1;
                        }
                    }
                    weapon = weapon->FUN_005463a0(0);
                    if (weapon && lacks(weapon)
                        && field_2ac.field_4[i].field_10.index_of(k * 2 + 1) == -1) {
                        int id = ammunition(((Class_0072d8d4 *)weapon)->field_7c);
                        if (id != -1) {
                            total += entry_values(id)[0x5c / 4].word
                                     * (weapon->field_10[0x88 / 4]
                                        - ((Class_0072d8d4 *)weapon)->field_80);
                            if (total >= field_2a8)
                                return 1;
                        }
                    }
                }
            }
        }
        i++;
    }
    return total >= field_2a8;
}

// --- a vehicle loaded ---------------------------------------------------------------

// A pair of the unit and the vehicle that goes to it added, both held
static __forceinline void add(Class_0072ccf0 &pairs, const Type_00438150 &pair)
{
    int index = pairs.field_8;
    pairs.FUN_0058f7a0(index + 1, -1, 1);
    Type_00438150 *to = &pairs.field_4[index];
    hold(to->field_0, pair.field_0);
    hold(to->field_4, pair.field_4);
}

static __forceinline void destroy(Type_0054c470 *what)
{
    destruct_array(&what->field_c, &Class_0072cd80::vftable, what->field_c.field_4);
    let_go(what->field_0);
}

static __forceinline void destroy_called(Type_0054c470 *what)
{
    ((Type_00438a80 *)&what->field_c)->FUN_00438a80();
    let_go(what->field_0);
}

// Loaded for as many of those that wait as it has room and its player has
// money for, in turn; it's sent out then
void Class_0072c744::FUN_00431d10(Class_007377f4 *vehicle)
{
    int count = field_2ac.field_8;
    int room;
    vehicle->FUN_0054ddb0(&room);
    int i = 0;
    while (i < count) {
        if (!is_ours(this, field_2ac.field_4[i].field_0)) {
            drop_at(field_2ac, i);
            count--;
            continue;
        }
        if (((Class_00730aec *)field_2ac.field_4[i].field_0)->field_24.layer() == 1) {
            i++;
            continue;
        }
        Room<Type_0054c470> what;
        what->FUN_0054c470();
        int weight;
        int cost;
        BYTE how = FUN_004324b0(&field_2ac.field_4[i], room, FUN_00477690()->field_48,
                                what.operator->(), &weight, &cost);
        if (how == 0) {
            i++;
            destroy_called(what.operator->());
        } else if (how == 1) {
            i++;
            destroy_called(what.operator->());
        } else if (how == 2) {
            if (cost > FUN_00477690()->field_48
                || !vehicle->FUN_0054df50(what.operator->(), weight, &room)) {
                destroy_called(what.operator->());
                break;
            }
            FUN_00477690()->FUN_004c9110(cost, 12);
            Type_00438150 pair;
            start(pair.field_0, field_2ac.field_4[i].field_0);
            start(pair.field_4, (Class_0073d150 *)vehicle);
            add(field_2d4, pair);
            for (int k = 0; k < what->field_c.field_8; k++)
                field_2ac.field_4[i].field_10.insert(what->field_c.field_4[k].field_0);
            let_go(pair.field_4);
            FUN_00497010(&pair.field_0);
            i++;
            destroy(what.operator->());
        } else {
            if (cost > FUN_00477690()->field_48
                || !vehicle->FUN_0054df50(what.operator->(), weight, &room)) {
                destroy_called(what.operator->());
                break;
            }
            FUN_00477690()->FUN_004c9110(cost, 12);
            Type_00438150 pair;
            start(pair.field_0, field_2ac.field_4[i].field_0);
            start(pair.field_4, (Class_0073d150 *)vehicle);
            add(field_2d4, pair);
            {
                int move = field_2ac.field_8 - (i + 1);
                Type_00437b30 *gone = &field_2ac.field_4[i];
                for (int n = 1; n; n--, gone++) {
                    gone->field_10.FUN_00438a50();
                    let_go(gone->field_0);
                }
                if (move)
                    memcpy(&field_2ac.field_4[i], &field_2ac.field_4[i + 1],
                           move * sizeof *field_2ac.field_4);
                field_2ac.field_8--;
            }
            count--;
            let_go(pair.field_4);
            let_go(pair.field_0);
            destroy(what.operator->());
        }
    }
    vehicle->FUN_0054e070();
    field_1a0 = 1;
}
