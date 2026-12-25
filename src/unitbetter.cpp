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
#include "objectflags.h"
#include "unitvalues.h"

static __forceinline int has_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

// What an entry costs
static __forceinline unsigned price_of(int entry)
{
    return g_parameters.values(entry)[0x10 / 4].word;
}

// Money out of its player's for its weapons: a building's, or a unit's
static __forceinline void pay(CActive *unit, int cost)
{
    if (has_kind(unit, 0x10101)) {
        PlayerPart *player = unit->player_part();
        player->pay(cost, 10);
    } else {
        PlayerPart *player = unit->player_part();
        player->pay(cost, 11);
    }
}

// And counted in its player's record
static __forceinline void count_one(CActive *unit)
{
    PlayerPart *player = unit->player_part();
    player->statistics.shields_bought++;
}

// The unit's own class finds its parts again after they changed
static __forceinline void parts_changed(CActive *unit)
{
    if (has_kind(unit, 0x10c00101))
        ((CarrierVehicle *)unit)->find_carrying_mount();
    if (has_kind(unit, 0x20c00101))
        ((RepairVehicle *)unit)->find_repair_part();
    if (has_kind(unit, 0x40c00101))
        ((Transporter *)unit)->find_transport_mount();
    unit->flags |= FLAG_CHANGED;
}

// The command 0x11b's: the weapon at the place and the one on it (what's
// bits 0 and 1) turned into the entries
void CActive::change_weapon(int what, int place, int entry, int upper)
{
    if (!player_part())
        return;
    if (!entry_values[VALUE_MOUNTS + place])
        return;
    if (child(place) && has_kind(child(place), 0x1002))
        return;
    int cost = 0;
    if (entry != -1) {
        cost = price_of(entry);
        if (what & 1) {
            MapObject *mount = child(place);
            if (mount && !((mount->entry_id ^ entry) & 0xffff0000))
                cost /= 2;
        } else {
            MapObject *mount = child(place);
            if (mount && mount->child(0)
                && !((mount->child(0)->entry_id ^ entry) & 0xffff0000))
                cost /= 2;
        }
    }
    if (upper != -1) {
        int more = price_of(upper);
        MapObject *mount = child(place);
        if (mount && mount->child(0)
            && !((mount->child(0)->entry_id ^ upper) & 0xffff0000))
            more /= 2;
        cost += more;
    }
    if (player_part()->money < cost) {
        if (player_part()->is_base == 1)
            player_part()->say(5, 0);
        else
            player_part()->say(4, 0);
        player_part()->object_changed(this, 0);
        return;
    }
    pay(this, cost);
    int change = weapon_change_entry(entry_values[VALUE_MOUNTS + place]);
    if (change != -1) {
        WeaponChange *changing = (WeaponChange *)make_map_object(change, 0, 0);
        changing->put_on_unit(this, what, place, entry, upper);
        if (changing)
            changing->give_up();
    } else {
        if ((what & 1) && (what & 2)) {
            MapObject *old = child(place);
            if (old)
                remove_child(old, place);
            MapObject *made = make_map_object(entry, 0, 0);
            put_child(made, place, 0);
            made->set_up(-1);
            MapObject *on_it = make_map_object(upper, 0, 0);
            made->put_child(on_it, -1, 0);
            on_it->set_up(-1);
            on_it->give_up();
            made->give_up();
        } else if (what & 1) {
            MapObject *kept = 0;
            MapObject *old = child(place);
            if (old) {
                if (old->child(0)) {
                    kept = old->child(0);
                    if (kept)
                        ++kept->references;
                }
                remove_child(old, place);
            }
            MapObject *made = make_map_object(entry, 0, 0);
            put_child(made, place, 0);
            made->set_up(-1);
            if (kept && masks_match(made->entry_values[0x40 / 4], kept->entry_values[0x3c / 4]))
                made->put_child(kept, -1, 0);
            made->give_up();
            if (kept)
                kept->give_up();
        } else if (what & 2) {
            MapObject *mount = child(place);
            if (!mount)
                return;
            if (mount->child(0))
                mount->remove_child(mount->child(0), -1);
#ifdef PORT                                 // only taken off: the original makes an object of entry -1, and crashes
            if (entry != -1) {
#endif
            MapObject *on_it = make_map_object(entry, 0, 0);
            mount->put_child(on_it, -1, 0);
            on_it->set_up(-1);
            on_it->give_up();
#ifdef PORT
            }
#endif
        } else {
            MapObject *old = child(place);
            if (old)
                remove_child(old, place);
        }
        player_part()->object_changed(this, 2);
        parts_changed(this);
    }
    count_one(this);
}

// Half of an entry's price paid, or said that there's not enough: whether
// it's paid
static __forceinline int paid(CActive *unit, int entry)
{
    int cost = price_of(entry) >> 1;
    if (unit->player_part()->money < cost) {
        if (unit->player_part()->is_base == 1)
            unit->player_part()->say(5, 0);
        else
            unit->say_message(4, 0);
        return 0;
    }
    pay(unit, cost);
    return 1;
}

// All it holds bettered by what its player's research has; what weapons
// (0x102) had of ammunition, and whether they look for targets, kept
void CActive::improve_weapons()
{
    int some = 0;
    if (!player_part())
        return;
    int count = 0;
    int upper_count = 0;
    BYTE looks = 0;
    BYTE upper_looks = 0;
    for (int place = 0; place < 4; place++) {
        int upper = -1;
        MapObject *mount = child(place);
        if (!mount)
            continue;
        int mounted = mount->entry_id;
        int entry = player_part()->player->research->best_part(mounted);
        if (entry == -1 || (entry & 0xffff) <= (mount->entry_id & 0xffff))
            entry = -1;
        MapObject *on_it = mount->child(0);
        if (on_it) {
            int mounted = on_it->entry_id;
            upper = player_part()->player->research->best_part(mounted);
            if (upper == -1 || (upper & 0xffff) <= (on_it->entry_id & 0xffff))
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
        int change = weapon_change_entry(entry_values[VALUE_MOUNTS + place]);
        if (change != -1) {
            WeaponChange *changing = (WeaponChange *)make_map_object(change, 0, 0);
            if (entry == -1)
                changing->put_on_unit(this, what, place, upper, -1);
            else
                changing->put_on_unit(this, what, place, entry, upper);
            if (changing)
                changing->give_up();
        } else {
            if ((what & 1) && (what & 2)) {
                int upper_weapon = 0;
                int weapon = 0;
                MapObject *old = child(place);
                if (old) {
                    if (has_kind(old, 0x102)) {
                        weapon = 1;
                        count = ((Weapon *)old)->ammunition;
                        looks = ((Weapon *)old)->seeks_targets;
                    }
                    MapObject *old_upper = old->child(0);
                    if (old_upper && has_kind(old_upper, 0x102)) {
                        upper_weapon = 1;
                        upper_count = ((Weapon *)old_upper)->ammunition;
                        upper_looks = ((Weapon *)old_upper)->seeks_targets;
                    }
                    remove_child(old, place);
                }
                MapObject *made = make_map_object(entry, 0, 0);
                put_child(made, place, 0);
                made->set_up(-1);
                if (weapon && has_kind(made, 0x102)) {
                    ((Weapon *)made)->set_ammunition(count);
                    ((Weapon *)made)->set_seeks_targets(looks);
                }
                MapObject *made_upper = make_map_object(upper, 0, 0);
                made->put_child(made_upper, -1, 0);
                made_upper->set_up(-1);
                // The game asks the lower one's kind, not the upper one's
                if (upper_weapon && has_kind(made, 0x102)) {
                    ((Weapon *)made_upper)->set_ammunition(upper_count);
                    ((Weapon *)made_upper)->set_seeks_targets(upper_looks);
                }
                made_upper->give_up();
                made->give_up();
            } else if (what & 1) {
                MapObject *kept = 0;
                int weapon = 0;
                MapObject *old = child(place);
                if (old) {
                    if (has_kind(old, 0x102)) {
                        weapon = 1;
                        count = ((Weapon *)old)->ammunition;
                        looks = ((Weapon *)old)->seeks_targets;
                    }
                    if (old->child(0)) {
                        kept = old->child(0);
                        if (kept)
                            ++kept->references;
                    }
                    remove_child(old, place);
                }
                MapObject *made = make_map_object(entry, 0, 0);
                put_child(made, place, 0);
                made->set_up(-1);
                if (weapon && has_kind(made, 0x102)) {
                    ((Weapon *)made)->set_ammunition(count);
                    ((Weapon *)made)->set_seeks_targets(looks);
                }
                if (kept && masks_match(made->entry_values[0x40 / 4], kept->entry_values[0x3c / 4]))
                    made->put_child(kept, -1, 0);
                made->give_up();
                if (kept)
                    kept->give_up();
            } else {
                int weapon = 0;
                MapObject *holder = child(place);
                if (!holder)
                    return;
                MapObject *old = holder->child(0);
                if (old) {
                    if (has_kind(old, 0x102)) {
                        weapon = 1;
                        upper_count = ((Weapon *)old)->ammunition;
                        upper_looks = ((Weapon *)old)->seeks_targets;
                    }
                    holder->remove_child(holder->child(0), -1);
                }
                MapObject *made = make_map_object(upper, 0, 0);
                holder->put_child(made, -1, 0);
                made->set_up(-1);
                if (weapon && has_kind(made, 0x102)) {
                    ((Weapon *)made)->set_ammunition(upper_count);
                    ((Weapon *)made)->set_seeks_targets(upper_looks);
                }
                made->give_up();
            }
            parts_changed(this);
        }
        some = 1;
        count_one(this);
    }
    if (some)
        player_part()->object_changed(this, 2);
}
