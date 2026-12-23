// A unit's weapons made better: one by its player's order, or all of them
// by what its player's research has, as a repairer does it. Both pay for the
// new weapons, put them in the old ones' places, and keep the old ones'
// ammunition and targets.
#include <windows.h>
#include "unit.h"
#include "building.h"
#include "weapon.h"
#include "effects.h"
#include "carrier.h"
#include "repair.h"
#include "transporter.h"
#include "player.h"
#include "research.h"
#include "params.h"

static __forceinline int has_kind(Class_0073d150 *object, unsigned kind)
{
    return (object->FUN_00404110() & kind) == kind;
}

// What an entry costs
static __forceinline unsigned price_of(int entry)
{
    return DAT_00767ac0.values(entry)[0x10 / 4].word;
}

// Money out of its player's for its weapons: a building's, or a unit's
static __forceinline void pay(Class_0072b6fc *unit, int cost)
{
    if (has_kind(unit, 0x10101)) {
        Class_00733b90 *player = unit->FUN_00477690();
        player->FUN_004c9110(cost, 10);
    } else {
        Class_00733b90 *player = unit->FUN_00477690();
        player->FUN_004c9110(cost, 11);
    }
}

// And counted in its player's record
static __forceinline void count_one(Class_0072b6fc *unit)
{
    Class_00733b90 *player = unit->FUN_00477690();
    player->field_134.field_4c++;
}

// The unit's own class finds its parts again after they changed
static __forceinline void parts_changed(Class_0072b6fc *unit)
{
    if (has_kind(unit, 0x10c00101))
        ((Class_0072de08 *)unit)->FUN_00459a70();
    if (has_kind(unit, 0x20c00101))
        ((Class_007355e0 *)unit)->FUN_0052ed10();
    if (has_kind(unit, 0x40c00101))
        ((LSClass_00754f10 *)unit)->LS_00550890();
    unit->field_4 |= 0x100;
}

// The command 0x11b's: the weapon at the place and the one on it (what's
// bits 0 and 1) turned into the entries
void Class_0072b6fc::FUN_00410d60(int what, int place, int entry, int upper)
{
    if (!FUN_00477690())
        return;
    if (!field_10[(0x6c / 4) + place])
        return;
    if (FUN_005463a0(place) && has_kind(FUN_005463a0(place), 0x1002))
        return;
    int cost = 0;
    if (entry != -1) {
        cost = price_of(entry);
        if (what & 1) {
            Class_00730aec *mount = FUN_005463a0(place);
            if (mount && !((mount->field_c ^ entry) & 0xffff0000))
                cost /= 2;
        } else {
            Class_00730aec *mount = FUN_005463a0(place);
            if (mount && mount->FUN_005463a0(0)
                && !((mount->FUN_005463a0(0)->field_c ^ entry) & 0xffff0000))
                cost /= 2;
        }
    }
    if (upper != -1) {
        int more = price_of(upper);
        Class_00730aec *mount = FUN_005463a0(place);
        if (mount && mount->FUN_005463a0(0)
            && !((mount->FUN_005463a0(0)->field_c ^ upper) & 0xffff0000))
            more /= 2;
        cost += more;
    }
    if (FUN_00477690()->field_48 < cost) {
        if (FUN_00477690()->field_24 == 1)
            FUN_00477690()->FUN_004cb420(5, 0);
        else
            FUN_00477690()->FUN_004cb420(4, 0);
        FUN_00477690()->FUN_004cdbb0(this, 0);
        return;
    }
    pay(this, cost);
    int change = FUN_00411b00(field_10[(0x6c / 4) + place]);
    if (change != -1) {
        Class_0073832c *changing = (Class_0073832c *)FUN_00475550(change, 0, 0);
        changing->FUN_00550db0(this, what, place, entry, upper);
        if (changing)
            changing->give_up();
    } else {
        if ((what & 1) && (what & 2)) {
            Class_00730aec *old = FUN_005463a0(place);
            if (old)
                FUN_00630160(old, place);
            Class_00730aec *made = FUN_00475550(entry, 0, 0);
            FUN_00667c90(made, place, 0);
            made->FUN_00547ac0(-1);
            Class_00730aec *on_it = FUN_00475550(upper, 0, 0);
            made->FUN_00667c90(on_it, -1, 0);
            on_it->FUN_00547ac0(-1);
            on_it->give_up();
            made->give_up();
        } else if (what & 1) {
            Class_00730aec *kept = 0;
            Class_00730aec *old = FUN_005463a0(place);
            if (old) {
                if (old->FUN_005463a0(0)) {
                    kept = old->FUN_005463a0(0);
                    if (kept)
                        ++kept->field_8;
                }
                FUN_00630160(old, place);
            }
            Class_00730aec *made = FUN_00475550(entry, 0, 0);
            FUN_00667c90(made, place, 0);
            made->FUN_00547ac0(-1);
            if (kept && FUN_0052c2c0(made->field_10[0x40 / 4], kept->field_10[0x3c / 4]))
                made->FUN_00667c90(kept, -1, 0);
            made->give_up();
            if (kept)
                kept->give_up();
        } else if (what & 2) {
            Class_00730aec *mount = FUN_005463a0(place);
            if (!mount)
                return;
            if (mount->FUN_005463a0(0))
                mount->FUN_00630160(mount->FUN_005463a0(0), -1);
            Class_00730aec *on_it = FUN_00475550(entry, 0, 0);
            mount->FUN_00667c90(on_it, -1, 0);
            on_it->FUN_00547ac0(-1);
            on_it->give_up();
        } else {
            Class_00730aec *old = FUN_005463a0(place);
            if (old)
                FUN_00630160(old, place);
        }
        FUN_00477690()->FUN_004cdbb0(this, 2);
        parts_changed(this);
    }
    count_one(this);
}

// Half of an entry's price paid, or said that there's not enough: whether
// it's paid
static __forceinline int paid(Class_0072b6fc *unit, int entry)
{
    int cost = price_of(entry) >> 1;
    if (unit->FUN_00477690()->field_48 < cost) {
        if (unit->FUN_00477690()->field_24 == 1)
            unit->FUN_00477690()->FUN_004cb420(5, 0);
        else
            unit->FUN_004107b0(4, 0);
        return 0;
    }
    pay(unit, cost);
    return 1;
}

// All it holds bettered by what its player's research has; what weapons
// (0x102) had of ammunition, and whether they look for targets, kept
void Class_0072b6fc::FUN_004113b0()
{
    int some = 0;
    if (!FUN_00477690())
        return;
    int count = 0;
    int upper_count = 0;
    BYTE looks = 0;
    BYTE upper_looks = 0;
    for (int place = 0; place < 4; place++) {
        int upper = -1;
        Class_00730aec *mount = FUN_005463a0(place);
        if (!mount)
            continue;
        Class_00735134 *research = FUN_00477690()->field_8->field_58;
        int entry = research->FUN_0052c0d0(mount->field_c);
        if (entry == -1 || (entry & 0xffff) <= (mount->field_c & 0xffff))
            entry = -1;
        Class_00730aec *on_it = mount->FUN_005463a0(0);
        if (on_it) {
            Class_00735134 *research = FUN_00477690()->field_8->field_58;
            upper = research->FUN_0052c0d0(on_it->field_c);
            if (upper == -1 || (upper & 0xffff) <= (on_it->field_c & 0xffff))
                upper = -1;
        }
        if (has_kind(mount, 0x1002))
            continue;
        if (entry == -1 && upper == -1)
            continue;
        int what = 0;
        if (entry != -1) {
            if (paid(this, entry))
                what = 1;
            else
                entry = -1;
        }
        if (upper != -1) {
            if (paid(this, upper))
                what |= 2;
            else
                upper = -1;
        }
        if (!what)
            continue;
        int change = FUN_00411b00(field_10[(0x6c / 4) + place]);
        if (change != -1) {
            Class_0073832c *changing = (Class_0073832c *)FUN_00475550(change, 0, 0);
            if (entry == -1)
                changing->FUN_00550db0(this, what, place, upper, -1);
            else
                changing->FUN_00550db0(this, what, place, entry, upper);
            if (changing)
                changing->give_up();
        } else {
            if ((what & 1) && (what & 2)) {
                int upper_weapon = 0;
                int weapon = 0;
                Class_00730aec *old = FUN_005463a0(place);
                if (old) {
                    if (has_kind(old, 0x102)) {
                        weapon = 1;
                        count = ((Class_0072d8d4 *)old)->field_80;
                        looks = ((Class_0072d8d4 *)old)->field_70;
                    }
                    Class_00730aec *old_upper = old->FUN_005463a0(0);
                    if (old_upper && has_kind(old_upper, 0x102)) {
                        upper_weapon = 1;
                        upper_count = ((Class_0072d8d4 *)old_upper)->field_80;
                        upper_looks = ((Class_0072d8d4 *)old_upper)->field_70;
                    }
                    FUN_00630160(old, place);
                }
                Class_00730aec *made = FUN_00475550(entry, 0, 0);
                FUN_00667c90(made, place, 0);
                made->FUN_00547ac0(-1);
                if (weapon && has_kind(made, 0x102)) {
                    ((Class_0072d8d4 *)made)->FUN_0044cfb0(count);
                    ((Class_0072d8d4 *)made)->FUN_00452990(looks);
                }
                Class_00730aec *made_upper = FUN_00475550(upper, 0, 0);
                made->FUN_00667c90(made_upper, -1, 0);
                made_upper->FUN_00547ac0(-1);
                // The game asks the lower one's kind, not the upper one's
                if (upper_weapon && has_kind(made, 0x102)) {
                    ((Class_0072d8d4 *)made_upper)->FUN_0044cfb0(upper_count);
                    ((Class_0072d8d4 *)made_upper)->FUN_00452990(upper_looks);
                }
                made_upper->give_up();
                made->give_up();
            } else if (what & 1) {
                Class_00730aec *kept = 0;
                int weapon = 0;
                Class_00730aec *old = FUN_005463a0(place);
                if (old) {
                    if (has_kind(old, 0x102)) {
                        weapon = 1;
                        count = ((Class_0072d8d4 *)old)->field_80;
                        looks = ((Class_0072d8d4 *)old)->field_70;
                    }
                    if (old->FUN_005463a0(0)) {
                        kept = old->FUN_005463a0(0);
                        if (kept)
                            ++kept->field_8;
                    }
                    FUN_00630160(old, place);
                }
                Class_00730aec *made = FUN_00475550(entry, 0, 0);
                FUN_00667c90(made, place, 0);
                made->FUN_00547ac0(-1);
                if (weapon && has_kind(made, 0x102)) {
                    ((Class_0072d8d4 *)made)->FUN_0044cfb0(count);
                    ((Class_0072d8d4 *)made)->FUN_00452990(looks);
                }
                if (kept && FUN_0052c2c0(made->field_10[0x40 / 4], kept->field_10[0x3c / 4]))
                    made->FUN_00667c90(kept, -1, 0);
                made->give_up();
                if (kept)
                    kept->give_up();
            } else {
                int weapon = 0;
                Class_00730aec *holder = FUN_005463a0(place);
                if (!holder)
                    return;
                Class_00730aec *old = holder->FUN_005463a0(0);
                if (old) {
                    if (has_kind(old, 0x102)) {
                        weapon = 1;
                        upper_count = ((Class_0072d8d4 *)old)->field_80;
                        upper_looks = ((Class_0072d8d4 *)old)->field_70;
                    }
                    holder->FUN_00630160(holder->FUN_005463a0(0), -1);
                }
                Class_00730aec *made = FUN_00475550(upper, 0, 0);
                holder->FUN_00667c90(made, -1, 0);
                made->FUN_00547ac0(-1);
                if (weapon && has_kind(made, 0x102)) {
                    ((Class_0072d8d4 *)made)->FUN_0044cfb0(upper_count);
                    ((Class_0072d8d4 *)made)->FUN_00452990(upper_looks);
                }
                made->give_up();
            }
            parts_changed(this);
        }
        some = 1;
        count_one(this);
    }
    if (some)
        FUN_00477690()->FUN_004cdbb0(this, 2);
}
