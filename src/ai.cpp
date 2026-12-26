// The computer player (src/ai.h): what it knows of the entries it could
// research, its production records by role, and what it does in a level.
#include <windows.h>
#include <string.h>
#include "ai.h"
#include "scripterror.h"
#include "player.h"
#include "production.h"
#include "serial.h"
#include "unit.h"
#include "building.h"
#include "mission.h"
#include "command.h"
#include "script.h"
#include "transport.h"
#include "weapon.h"
#include "port.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "race.h"
#include "objectkindmore.h"
#include "aifeatures.h"
#include "researchlists.h"

// Whether two masks match: the same bit 0, and another bit in both
extern "C" int __stdcall masks_match(unsigned a, unsigned b);

// The format of a line about an entry of a group of type 3, which ResearchAi::add_ammunition
// makes and drops
extern "C" const char g_ammunition_line_format[];

// One added at an array's end
template <class A, class E>
static __forceinline void add(A *array, const E &entry)
{
    int index = array->count;
    array->resize(index + 1);
    array->elements[index] = entry;
}

// --- the arrays --------------------------------------------------------------

// The deleting destructors: the template's part, then the root's
template <class A, class Template>
static __forceinline A *delete_array(A *array, unsigned flags)
{
    set_vftable(array, &Template::vftable);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(array);
    return array;
}

AmmunitionResearchArray *AmmunitionResearchArray::deleting_destructor(unsigned flags)
{
    return delete_array<AmmunitionResearchArray, AmmunitionResearchArrayBase>(this, flags);
}

ChassisResearchArray *ChassisResearchArray::deleting_destructor(unsigned flags)
{
    return delete_array<ChassisResearchArray, ChassisResearchArrayBase>(this, flags);
}

EquipmentResearchArray *EquipmentResearchArray::deleting_destructor(unsigned flags)
{
    return delete_array<EquipmentResearchArray, EquipmentResearchArrayBase>(this, flags);
}

PlainResearchArray *PlainResearchArray::deleting_destructor(unsigned flags)
{
    return delete_array<PlainResearchArray, PlainResearchArrayInUse>(this, flags);
}

WeaponResearchArray *WeaponResearchArray::deleting_destructor(unsigned flags)
{
    return delete_array<WeaponResearchArray, WeaponResearchArrayBase>(this, flags);
}

MountResearchArray *MountResearchArray::deleting_destructor(unsigned flags)
{
    return delete_array<MountResearchArray, MountResearchArrayBase>(this, flags);
}

void WeaponResearchArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void AmmunitionResearchArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void ChassisResearchArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

// How many there are, and the step, before the elements, read; what the
// array held is given back
template <class A>
static __forceinline void read_start(A *array, Stream *stream, int &count, int &grow)
{
    count = 0;
    grow = 0;
    read_word(stream, &count);
    read_word(stream, &grow);
    if (grow != -1)
        array->grow_by = grow;
    array_remove_all(array);
}
template <class A>
static __forceinline void read_start(A *array, Stream *stream, int &count)
{
    int grow;
    read_start(array, stream, count, grow);
}

int WeaponResearchArray::read(Stream *stream)
{
    int count;
    read_start(this, stream, count);
    for (int i = 0; i < count; i++) {
        WeaponResearch entry;
        read_entry_id(stream, (int *)&entry.entry_id);
        read_word(stream, &entry.research_time);
        read_word(stream, &entry.fire_rate);
        read_word(stream, &entry.fire_rate);
        read_word(stream, &entry.lasting_fire_rate);
        read_word(stream, &entry.burst_time);
        read_word(stream, &entry.ammunition_kind);
        read_word(stream, &entry.field_18);
        read_word(stream, &entry.mount_mask);
        read_word(stream, &entry.upper_mount_mask);
        add(this, entry);
    }
    return 1;
}

int WeaponResearchArray::write(Stream *stream)
{
    write_word(stream, count);
    write_word(stream, grow_by);
    for (int i = 0; i < count; i++) {
        Element *entry = &elements[i];
        write_entry_id(stream, entry->entry_id);
        write_word(stream, entry->research_time);
        write_word(stream, entry->fire_rate);
        write_word(stream, entry->fire_rate);
        write_word(stream, entry->lasting_fire_rate);
        write_word(stream, entry->burst_time);
        write_word(stream, entry->ammunition_kind);
        write_word(stream, entry->field_18);
        write_word(stream, entry->mount_mask);
        write_word(stream, entry->upper_mount_mask);
    }
    return 1;
}

int AmmunitionResearchArray::read(Stream *stream)
{
    int count;
    read_start(this, stream, count);
    for (int i = 0; i < count; i++) {
        AmmunitionResearch entry;
        read_entry_id(stream, (int *)&entry.entry_id);
        read_word(stream, &entry.research_time);
        read_word(stream, &entry.ammunition_kind);
        read_word(stream, &entry.ammunition_kind);
        read_word(stream, &entry.damage);
        read_word(stream, &entry.field_10);
        add(this, entry);
    }
    return 1;
}

int AmmunitionResearchArray::write(Stream *stream)
{
    write_word(stream, count);
    write_word(stream, grow_by);
    for (int i = 0; i < count; i++) {
        Element *entry = &elements[i];
        write_entry_id(stream, entry->entry_id);
        write_word(stream, entry->research_time);
        write_word(stream, entry->ammunition_kind);
        write_word(stream, entry->ammunition_kind);
        write_word(stream, entry->damage);
        write_word(stream, entry->field_10);
    }
    return 1;
}

int ChassisResearchArray::read(Stream *stream)
{
    int count;
    read_start(this, stream, count);
    for (int i = 0; i < count; i++) {
        ChassisResearch entry;
        read_entry_id(stream, (int *)&entry.entry_id);
        read_word(stream, &entry.research_time);
        read_word(stream, &entry.research_cost);
        read_word(stream, &entry.chassis_kinds);
        read_word(stream, &entry.weapon_mounts);
        read_word(stream, &entry.first_mount_mask);
        read_word(stream, &entry.second_mount_mask);
        read_word(stream, &entry.hit_points);
        read_word(stream, &entry.armour);
        add(this, entry);
    }
    return 1;
}

int ChassisResearchArray::write(Stream *stream)
{
    write_word(stream, count);
    write_word(stream, grow_by);
    for (int i = 0; i < count; i++) {
        Element *entry = &elements[i];
        write_entry_id(stream, entry->entry_id);
        write_word(stream, entry->research_time);
        write_word(stream, entry->research_cost);
        write_word(stream, entry->chassis_kinds);
        write_word(stream, entry->weapon_mounts);
        write_word(stream, entry->first_mount_mask);
        write_word(stream, entry->second_mount_mask);
        write_word(stream, entry->hit_points);
        write_word(stream, entry->armour);
    }
    return 1;
}

int EquipmentResearchArray::read(Stream *stream)
{
    int count;
    read_start(this, stream, count);
    for (int i = 0; i < count; i++) {
        EquipmentResearch entry;
        read_entry_id(stream, (int *)&entry.entry_id);
        read_word(stream, &entry.research_time);
        read_word(stream, &entry.research_cost);
        read_word(stream, &entry.equipment_kind);
        read_word(stream, &entry.mount_mask);
        read_word(stream, &entry.upper_mount_mask);
        add(this, entry);
    }
    return 1;
}

int EquipmentResearchArray::write(Stream *stream)
{
    write_word(stream, count);
    write_word(stream, grow_by);
    for (int i = 0; i < count; i++) {
        Element *entry = &elements[i];
        write_entry_id(stream, entry->entry_id);
        write_word(stream, entry->research_time);
        write_word(stream, entry->research_cost);
        write_word(stream, entry->equipment_kind);
        write_word(stream, entry->mount_mask);
        write_word(stream, entry->upper_mount_mask);
    }
    return 1;
}

int PlainResearchArray::write(Stream *stream)
{
    write_word(stream, count);
    write_word(stream, grow_by);
    for (int i = 0; i < count; i++) {
        Element *entry = &elements[i];
        write_entry_id(stream, entry->entry_id);
        write_word(stream, entry->research_time);
        write_word(stream, entry->research_cost);
    }
    return 1;
}

int PlainResearchArray::read(Stream *stream)
{
    int count;
    read_start(this, stream, count);
    for (int i = 0; i < count; i++) {
        Element entry;
        read_entry_id(stream, (int *)&entry.entry_id);
        read_word(stream, &entry.research_time);
        read_word(stream, &entry.research_cost);
        add(this, entry);
    }
    return 1;
}

int WantedUnitArray::read(Stream *stream)
{
    int count, grow;
    read_start(this, stream, count, grow);
    for (int i = 0; i < count; i++) {
        Element entry;
        read_word(stream, &entry.role);
        read_word(stream, &entry.building_number);
        add(this, entry);
    }
    return 1;
}

// --- what the player's knows -------------------------------------------------

// An entry's values, by its id
static __forceinline ParameterValue *values_of(unsigned id)
{
    return g_parameters.groups.elements[(int)id >> 16].entry((WORD)id)->values;
}
static __forceinline unsigned value_of(unsigned id, int index)
{
    ParameterEntry *entry = g_parameters.groups.elements[(int)id >> 16].entry((WORD)id);
    return ((ParameterValue *)entry->values)[index].word;
}
static __forceinline unsigned value(ParameterValue *values, int index)
{
    return values[index].word;
}

ResearchAi *ResearchAi::construct(Player *player)
{
    CountedRoot::construct();
    weapons_to_research.construct();
    ammunition_to_research.construct();
    chassis_to_research.construct();
    equipment_to_research.construct();
    mounts_to_research.construct();
    shields_to_research.construct();
    buildings_to_research.construct();
    this->player = player;
    set_vftable(this, &vftable);
    work_to_do = 3;
    research_allowed = 0xffffffff;
    return this;
}

ResearchAi *ResearchAi::construct_to_read()
{
    CountedRoot::construct();
    weapons_to_research.construct();
    ammunition_to_research.construct();
    chassis_to_research.construct();
    equipment_to_research.construct();
    mounts_to_research.construct();
    shields_to_research.construct();
    buildings_to_research.construct();
    player = 0;
    set_vftable(this, &vftable);
    work_to_do = 3;
    research_allowed = 0xffffffff;
    return this;
}

// An array's destructor, inline: the template's part, then the root's
template <class A, class Template>
static __forceinline void destroy_array(A *array, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

ResearchAi *ResearchAi::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    player = 0;
    destroy_array(&buildings_to_research, (PlainResearchArrayInUse *)0);
    destroy_array(&shields_to_research, (PlainResearchArrayInUse *)0);
    destroy_array(&mounts_to_research, (MountResearchArrayBase *)0);
    destroy_array(&equipment_to_research, (EquipmentResearchArrayBase *)0);
    destroy_array(&chassis_to_research, (ChassisResearchArrayBase *)0);
    destroy_array(&ammunition_to_research, (AmmunitionResearchArrayBase *)0);
    destroy_array(&weapons_to_research, (WeaponResearchArrayBase *)0);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ResearchAi::tick(int unused)
{
    if (work_to_do & 2) {
        work_to_do &= ~2;
        list_entries_to_research();
    }
    if (work_to_do & 1) {
        work_to_do &= ~1;
        for (int i = 0; i < 16; i++)
            record_by_role[i] = -1;
        record_for_role(ROLE_HARVESTER, 1);
        record_for_role(ROLE_BUILDER, 1);
        record_for_role(ROLE_CARRIER, 1);
        record_for_role(ROLE_SUPPLY_VEHICLE, 1);
    }
    return 1;
}

// ResearchAi::best_ammunition_damage's, inline in ResearchAi::choose_weapon_to_research
static __forceinline unsigned best_of(const ResearchAi *ai, unsigned ammunition_kind, unsigned id)
{
    unsigned best = 0;
    int count = ai->ammunition_to_research.count;
    for (int i = 0; i < count; i++)
        if (ai->ammunition_to_research.elements[i].ammunition_kind == ammunition_kind
            && ai->ammunition_to_research.elements[i].research_time == 0
            && ((id ^ ai->ammunition_to_research.elements[i].entry_id) & 0xffff0000) == 0
            && best < ai->ammunition_to_research.elements[i].damage)
            best = ai->ammunition_to_research.elements[i].damage;
    return best;
}

unsigned ResearchAi::best_ammunition_damage(unsigned ammunition_kind, unsigned id)
{
    return best_of(this, ammunition_kind, id);
}

// Whether one that needs no research goes with the mask
static __forceinline int has_mask(const ResearchAi *ai, unsigned mask)
{
    for (int i = 0; i < ai->chassis_to_research.count; i++) {
        if (ai->chassis_to_research.elements[i].research_time != 0)
            continue;
        if (masks_match(ai->chassis_to_research.elements[i].first_mount_mask, mask)
            || masks_match(ai->chassis_to_research.elements[i].second_mount_mask, mask))
            return 1;
    }
    return 0;
}

int ResearchAi::choose_weapon_to_research()
{
    int best = 0x80000001;
    int chosen = -1;
    for (int i = 0; i < weapons_to_research.count; i++) {
        if (weapons_to_research.elements[i].research_time != 0
            && weapons_to_research.elements[i].research_time < 0x10000) {
            unsigned wanted = weapons_to_research.elements[i].ammunition_kind;
            unsigned most = best_of(this, wanted,
                                    value(values_of(weapons_to_research.elements[i].entry_id), 25));
            int worth = (weapons_to_research.elements[i].lasting_fire_rate
                         + weapons_to_research.elements[i].fire_rate) * most * 10000
                / weapons_to_research.elements[i].research_cost;
            if (!has_mask(this, weapons_to_research.elements[i].mount_mask))
                worth /= 100;
            if (best < worth) {
                best = worth;
                chosen = i;
            }
        }
    }
    return chosen;
}

// Whether a weapon that needs no research shoots a kind of ammunition
static __forceinline int shoots_already(const ResearchAi *ai, unsigned ammunition_kind)
{
    int count = ai->weapons_to_research.count;
    for (int i = 0; i < count; i++)
        if (ai->weapons_to_research.elements[i].research_time == 0
            && ai->weapons_to_research.elements[i].ammunition_kind == ammunition_kind)
            return 1;
    return 0;
}

int ResearchAi::choose_ammunition_to_research()
{
    int best = 0x80000001;
    int chosen = -1;
    int count = ammunition_to_research.count;
    for (int i = 0; i < count; i++) {
        if (ammunition_to_research.elements[i].research_time != 0
            && ammunition_to_research.elements[i].research_time < 0x10000) {
            int worth = (ammunition_to_research.elements[i].field_10
                         + ammunition_to_research.elements[i].damage) * 10000
                / ammunition_to_research.elements[i].research_cost;
            if (!shoots_already(this, ammunition_to_research.elements[i].ammunition_kind))
                worth /= 100;
            if (best < worth) {
                best = worth;
                chosen = i;
            }
        }
    }
    return chosen;
}

int ResearchAi::quickest_weapon_for_mask(unsigned mask)
{
    unsigned least = 0x7fffffff;
    int chosen = -1;
    for (int i = 0; i < weapons_to_research.count; i++)
        if (weapons_to_research.elements[i].research_time != 0
            && weapons_to_research.elements[i].research_time < 0x10000
            && masks_match(mask, weapons_to_research.elements[i].mount_mask)
            && weapons_to_research.elements[i].research_time < least) {
            least = weapons_to_research.elements[i].research_time;
            chosen = i;
        }
    return chosen;
}

// Whether there's one for the mask that needs no research
static __forceinline int has_one(const ResearchAi *ai, unsigned mask)
{
    for (int i = 0; i < ai->weapons_to_research.count; i++)
        if (ai->weapons_to_research.elements[i].research_time == 0
            && masks_match(mask, ai->weapons_to_research.elements[i].mount_mask))
            return 1;
    return 0;
}

int ResearchAi::quickest_weapon_needed()
{
    for (int i = 0; i < chassis_to_research.count; i++) {
        if (chassis_to_research.elements[i].research_time == 0) {
            if (chassis_to_research.elements[i].first_mount_mask
                && !has_one(this, chassis_to_research.elements[i].first_mount_mask))
                return quickest_weapon_for_mask(chassis_to_research.elements[i].first_mount_mask);
            if (chassis_to_research.elements[i].second_mount_mask
                && !has_one(this, chassis_to_research.elements[i].second_mount_mask))
                return quickest_weapon_for_mask(chassis_to_research.elements[i].second_mount_mask);
        }
    }
    return -1;
}

// What the entry needs first, queued
static __forceinline void research(ResearchAi *ai, unsigned id)
{
    int item = ai->first_item_for_entry(id);
    if (item < 0)
        return;
    ai->player->research_item(item);
}

void ResearchAi::research_the_best()
{
    if (player->queued_item_count() != 0)
        return;
    int i;
    int from;
    list_entries_to_research();
    int chosen = quickest_weapon_needed();
    if (chosen == -1)
        chosen = choose_weapon_to_research();
    if (chosen != -1)
        research(this, weapons_to_research.elements[chosen].entry_id);
    chosen = choose_ammunition_to_research();
    if (chosen != -1)
        research(this, ammunition_to_research.elements[chosen].entry_id);

    // The best unit, and the best of those with bit 8
    chosen = -1;
    int best = 0x80000001;
    int best_8 = 0x80000001;
    int chosen_8 = -1;
    for (i = 0; i < chassis_to_research.count; i++) {
        if (chassis_to_research.elements[i].research_time != 0
            && chassis_to_research.elements[i].research_time < 0x10000
            && (!(chassis_to_research.elements[i].chassis_kinds & 4) || (research_allowed & 2))
            && (!(chassis_to_research.elements[i].chassis_kinds & 8) || (research_allowed & 4))
            && (!(chassis_to_research.elements[i].chassis_kinds & 2) || (research_allowed & 8))
            && (!(chassis_to_research.elements[i].chassis_kinds & 0x1f00) || (research_allowed & 0x10))) {
            int worth = chassis_to_research.elements[i].hit_points * 100
                / (100 - chassis_to_research.elements[i].armour)
                * 100 / chassis_to_research.elements[i].research_cost;
            if (chassis_to_research.elements[i].weapon_mounts > 1)
                worth = worth * 3 / 2;
            if (chassis_to_research.elements[i].chassis_kinds & 8)
                worth = worth * 5 / 2;
            if (chassis_to_research.elements[i].first_mount_mask
                && !has_one(this, chassis_to_research.elements[i].first_mount_mask))
                worth /= 2;
            if (chassis_to_research.elements[i].second_mount_mask
                && !has_one(this, chassis_to_research.elements[i].second_mount_mask))
                worth /= 2;
            if (best < worth) {
                best = worth;
                chosen = i;
            }
            if (best_8 < worth && (chassis_to_research.elements[i].chassis_kinds & 8)) {
                best_8 = worth;
                chosen_8 = i;
            }
        }
    }
    if (chosen != -1)
        research(this, chassis_to_research.elements[chosen].entry_id);
    if (chosen_8 != -1 && chosen != chosen_8)
        research(this, chassis_to_research.elements[chosen_8].entry_id);

    // The cheapest of the rest
    chosen = -1;
    from = 0;
    best = 0x80000001;
    for (i = 0; i < equipment_to_research.count; i++) {
        if (equipment_to_research.elements[i].research_time != 0
            && equipment_to_research.elements[i].research_time < 0x10000) {
            int worth = 10000 / equipment_to_research.elements[i].research_cost;
            if (best < worth) {
                chosen = i;
                from = 1;
                best = worth;
            }
        }
    }
    for (i = 0; i < mounts_to_research.count; i++) {
        if (mounts_to_research.elements[i].research_time != 0
            && mounts_to_research.elements[i].research_time < 0x10000) {
            int worth = 10000 / mounts_to_research.elements[i].research_cost;
            if (best < worth) {
                chosen = i;
                from = 2;
                best = worth;
            }
        }
    }
    for (i = 0; i < shields_to_research.count; i++) {
        if (shields_to_research.elements[i].research_time != 0
            && shields_to_research.elements[i].research_time < 0x10000) {
            int worth = 10000 / shields_to_research.elements[i].research_cost;
            if (best < worth) {
                chosen = i;
                from = 3;
                best = worth;
            }
        }
    }
    for (i = 0; i < buildings_to_research.count; i++) {
        if (buildings_to_research.elements[i].research_time != 0
            && buildings_to_research.elements[i].research_time < 0x10000) {
            int worth = 10000 / buildings_to_research.elements[i].research_cost;
            if (best < worth) {
                chosen = i;
                from = 4;
                best = worth;
            }
        }
    }
    if (chosen != -1 && (research_allowed & 1)) {
        switch (from) {
        case 1:
            research(this, equipment_to_research.elements[chosen].entry_id);
            break;
        case 2:
            research(this, mounts_to_research.elements[chosen].entry_id);
            break;
        case 3:
            research(this, shields_to_research.elements[chosen].entry_id);
            break;
        case 4:
            research(this, buildings_to_research.elements[chosen].entry_id);
            break;
        }
    }
}

int ResearchAi::own_read(Stream *stream)
{
    stream->read_object((CountedObject **)&player);
    read_field(stream, &work_to_do);
    for (int i = 0; i < 16; i++)
        read_field(stream, &record_by_role[i]);
    if (!weapons_to_research.read(stream))
        stream->status = STATUS_MISUSE;
    if (!ammunition_to_research.read(stream))
        stream->status = STATUS_MISUSE;
    if (!chassis_to_research.read(stream))
        stream->status = STATUS_MISUSE;
    if (!equipment_to_research.read(stream))
        stream->status = STATUS_MISUSE;
    if (!mounts_to_research.read(stream))
        stream->status = STATUS_MISUSE;
    if (!shields_to_research.read(stream))
        stream->status = STATUS_MISUSE;
    if (!buildings_to_research.read(stream))
        stream->status = STATUS_MISUSE;
    read_field(stream, &research_allowed);
    return 1;
}

int ResearchAi::own_write(Stream *stream)
{
    stream->write_object((CountedObject *)player);
    write_word(stream, work_to_do);
    for (int i = 0; i < 16; i++)
        write_word(stream, record_by_role[i]);
    if (!weapons_to_research.write(stream))
        stream->status = STATUS_MISUSE;
    if (!ammunition_to_research.write(stream))
        stream->status = STATUS_MISUSE;
    if (!chassis_to_research.write(stream))
        stream->status = STATUS_MISUSE;
    if (!equipment_to_research.write(stream))
        stream->status = STATUS_MISUSE;
    if (!mounts_to_research.write(stream))
        stream->status = STATUS_MISUSE;
    if (!shields_to_research.write(stream))
        stream->status = STATUS_MISUSE;
    if (!buildings_to_research.write(stream))
        stream->status = STATUS_MISUSE;
    write_word(stream, research_allowed);
    return 1;
}

int ResearchAi::research_time_of_item(int item, int *cost)
{
    ResearchItem *entry = &g_parameters.items.elements[item];
    if (player->get_research()->researched_items.index_of(item) == -1) {
        if (entry->race != player->race && entry->race != 0)
            return 0x10000;
        if (player->get_research()->held_back_items.index_of(item) != -1)
            return 0x10000;
        int time = entry->written_time();
        *cost += entry->get_cost();
        for (int i = 0; i < entry->needed_item_count; i++) {
            int needed = entry->needed_items[i];
            // The item itself again, not the one it needs
            if (player->get_research()->researched_items.index_of(item) == -1) {
                if (needed == item || player->get_research()->held_back_items.index_of(item) != -1)
                    return 0x10000;
                time += research_time_of_item(needed, cost);
                *cost += entry->get_cost();
            }
        }
        return time;
    }
    return 0;
}

int ResearchAi::research_time_of_entry(unsigned id, int *cost)
{
    ParameterGroup *group = &g_parameters.groups.elements[(int)id >> 16];
    int time = 0;
    int last = id & 0xffff;
    for (int i = 0; i <= last; i++) {
        unsigned before = (id << 16) + i;
        int count = group->entry((WORD)before)->needed_item_count;
        for (int j = 0; j < count; j++)
            for (int k = 0; k < count; k++)
            {
                int item = group->entry((WORD)before)->needed_items[k];
                time += research_time_of_item(item, cost);
            }
    }
    return time;
}

int ResearchAi::first_item_for_item(int item)
{
    ResearchItem *entry = &g_parameters.items.elements[item];
    if (player->get_research()->researched_items.index_of(item) != -1)
        return -1;
    for (int i = 0; i < entry->needed_item_count; i++) {
        int needed = entry->needed_items[i];
        if (needed == item)
            return -2;
        needed = first_item_for_item(needed);
        if (needed >= 0 || needed == -2)
            return needed;
    }
    return item;
}

// ResearchAi::first_item_for_item's, inline in ResearchAi::first_item_for_entry
static __forceinline int first_needed(ResearchAi *ai, int item)
{
    ResearchItem *entry = &g_parameters.items.elements[item];
    if (ai->player->get_research()->researched_items.index_of(item) != -1)
        return -1;
    for (int i = 0; i < entry->needed_item_count; i++) {
        int needed = entry->needed_items[i];
        if (needed == item)
            return -2;
        needed = ai->first_item_for_item(needed);
        if (needed >= 0 || needed == -2)
            return needed;
    }
    return item;
}

int ResearchAi::first_item_for_entry(unsigned id)
{
    ParameterGroup *group = &g_parameters.groups.elements[(int)id >> 16];
    int last = id & 0xffff;
    for (int i = 0; i <= last; i++) {
        unsigned before = (id << 16) + i;
        int count = group->entry((WORD)before)->needed_item_count;
        for (int j = 0; j < count; j++)
            for (int k = 0; k < count; k++) {
                int item = group->entry((WORD)before)->needed_items[k];
                item = first_needed(this, item);
                if (item >= 0 || item == -2)
                    return item;
            }
    }
    return -1;
}

// The same with SetSize inline
template <class A, class E>
static __forceinline void add_inline(A *array, const E &entry)
{
    int index = array->count;
    array_set_size_step(array, index + 1, -1, 1);
    array->elements[index] = entry;
}

void ResearchAi::add_equipment(ParameterGroup *group, unsigned id)
{
    ParameterValue *values = group->entry((WORD)id)->values;
    if (MAKES_A(values, OBJECT_EQUIPMENT)) {
        EquipmentResearch entry;
        memset(&entry, 0, sizeof entry);
        entry.equipment_kind = value(values, 19);
        entry.entry_id = id;
        entry.research_cost = 0;
        entry.research_time = research_time_of_entry(id, (int *)&entry.research_cost);
        add(&mounts_to_research, entry);
    } else {
        EquipmentResearch entry;
        memset(&entry, 0, sizeof entry);
        entry.entry_id = id;
        if (MAKES_A(values, OBJECT_REPAIR_PART))
            entry.equipment_kind = 0;
        else if (MAKES_A(values, OBJECT_WORKING_MOUNT))
            entry.equipment_kind = 1;
        else if (MAKES_A(values, OBJECT_TRANSPORTER_MOUNT))
            return;
        else if ((values->word & 2) == 2)
            return;
        entry.research_cost = 0;
        unsigned time = research_time_of_entry(id, (int *)&entry.research_cost);
        entry.mount_mask = value(values, 15);
        entry.research_time = time;
        entry.upper_mount_mask = value(values, 16);
        add_inline(&equipment_to_research, entry);
    }
}

void ResearchAi::add_chassis(ParameterGroup *group, unsigned id)
{
    ChassisResearch entry;
    memset(&entry, 0, sizeof entry);
    entry.entry_id = id;
    entry.research_cost = 0;
    entry.research_time = research_time_of_entry(id, (int *)&entry.research_cost);
    switch (group->chassis_kind(id)) {
    case 0:
        entry.chassis_kinds = 1;
        break;
    case 1:
        entry.chassis_kinds = 2;
        break;
    case 2:
        entry.chassis_kinds = 4;
        break;
    case 3:
    case 4:
    case 5:
        entry.chassis_kinds = 8;
        break;
    }
    ParameterValue *values = group->entry((WORD)id)->values;
    int places = 0;
    for (int i = 0; i < 4; i++)
        if (value(values, 27 + i)) {
            places = 1;
            break;
        }
    if (MAKES_A(values, OBJECT_MINELAYER))
        entry.chassis_kinds |= 0x100;
    else if (MAKES_A(values, OBJECT_BUILDER))
        entry.chassis_kinds |= 0x200;
    else if (MAKES_A(values, OBJECT_HARVESTER))
        entry.chassis_kinds |= 0x400;
    else if (MAKES_A(values, OBJECT_SUPPLY_VEHICLE))
        entry.chassis_kinds |= 0x800;
    else if (!places)
        entry.chassis_kinds |= 0x1000;
    entry.first_mount_mask = value(values, 27);
    entry.second_mount_mask = value(values, 28);
    entry.hit_points = value(values, 14);
    entry.armour = value(values, 16);
    entry.weapon_mounts = 0;
    if (entry.first_mount_mask)
        entry.weapon_mounts++;
    if (entry.second_mount_mask)
        entry.weapon_mounts++;
    add_inline(&chassis_to_research, entry);
}

// The simulation's generator, inline wherever it's used
static __forceinline int next_random()
{
    g_random_state = g_random_state * 214013 + 2531011;
    return (g_random_state >> 16) & 0x7fff;
}

// A weapon entry's fire_rate, burst_time and lasting_fire_rate (WeaponResearch), by how
// many shots go at a time
static __forceinline unsigned rate_of(ParameterValue *values)
{
    switch (value(values, 30)) {
    case 0:
        return 1000 / (value(values, 31) + 1);
    case 1:
        return value(values, 23) * 1000 / (value(values, 31) + 1);
    case 2:
        return value(values, 23) * 1000 / (value(values, 31) + 1) / 2;
    }
    return 0;
}
static __forceinline unsigned lasts_of(ParameterValue *values)
{
    switch (value(values, 30)) {
    case 0:
        return (value(values, 31) + 1) * value(values, 34);
    case 1:
        return value(values, 34) / value(values, 23) * (value(values, 31) + 1);
    case 2:
        return value(values, 34) / value(values, 23) * (value(values, 31) + 1) / 2;
    }
    return 0;
}
static __forceinline unsigned slower(ParameterValue *values)
{
    unsigned most = value(values, 33);
    unsigned least = value(values, 31) + 1;
    if (least >= most)
        most = least;
    return most;
}
static __forceinline unsigned kept_rate_of(ParameterValue *values)
{
    if (value(values, 32) == 0) {
        switch (value(values, 30)) {
        case 0:
            return 1000 / slower(values);
        case 1:
            return value(values, 23) * 1000 / slower(values);
        case 2:
            return value(values, 23) * 1000 / slower(values) / 2;
        }
    }
    return 0;
}

void ResearchAi::add_weapon(ParameterGroup *group, unsigned id)
{
    ParameterValue *values = group->entry((WORD)id)->values;
    WeaponResearch entry;
    memset(&entry, 0, sizeof entry);
    entry.entry_id = id;
    entry.fire_rate = rate_of(values);
    entry.burst_time = lasts_of(values);
    entry.lasting_fire_rate = kept_rate_of(values);
    entry.ammunition_kind = value(values, 26);
    entry.field_18 = value(values, 29);
    entry.research_cost = 0;
    entry.research_time = research_time_of_entry(id, (int *)&entry.research_cost);
    entry.mount_mask = value(values, 15);
    entry.upper_mount_mask = value(values, 16);
    add_inline(&weapons_to_research, entry);
}

// format_bytes for a string of bytes
extern "C" void __cdecl format_bytes(ByteText *out, const char *format, ...);

void ResearchAi::add_ammunition(ParameterGroup *group, unsigned id)
{
    AmmunitionResearch entry;
    memset(&entry, 0, sizeof entry);
    ParameterValue *values = group->entry((WORD)id)->values;
    ByteText text;
    text.init();
    format_bytes(&text, g_ammunition_line_format, value(values, 21), value(values, 26),
                 value(values, 33), value(values, 32), value(values, 29),
                 value(values, 30), value(values, 22));
    entry.entry_id = id;
    entry.ammunition_kind = value(values, 21);
    entry.damage = value(values, 33);
    entry.field_10 = value(values, 29);
    entry.research_cost = 0;
    entry.research_time = research_time_of_entry(id, (int *)&entry.research_cost);
    add(&ammunition_to_research, entry);
    text.release();
}

void ResearchAi::list_entries_to_research()
{
    weapons_to_research.resize(0);
    ammunition_to_research.resize(0);
    chassis_to_research.resize(0);
    equipment_to_research.resize(0);
    mounts_to_research.resize(0);
    buildings_to_research.resize(0);
    shields_to_research.resize(0);
    int groups = g_parameters.groups.count;
    for (int i = 0; i < groups; i++) {
        ParameterGroup *group = &g_parameters.groups.elements[(int)(i << 16) >> 16];
        if (group->side == player->race
            || (group->side == 0 && (group->entry_type == 3 || group->entry_type == 7))) {
            int count = group->entry_count;
            for (int j = 0; j < count; j++) {
                unsigned id = (i << 16) + j;
                switch (group->entry_type) {
                case 1:
                    add_chassis(group, id);
                    break;
                case 2:
                    add_weapon(group, id);
                    break;
                case 4: {
                    PlainResearch entry;
                    memset(&entry, 0, sizeof entry);
                    entry.entry_id = id;
                    entry.research_cost = 0;
                    entry.research_time = research_time_of_entry(id, (int *)&entry.research_cost);
                    int item = first_item_for_entry(id);
                    if (item < 0 && entry.research_time != 0 && entry.research_time < 0x10000) {
                        research_time_of_entry(id, (int *)&entry.research_cost);
                        first_item_for_entry(id);
                    }
                    add(&buildings_to_research, entry);
                    break;
                }
                case 6:
                    add_equipment(group, id);
                    break;
                case 3:
                    add_ammunition(group, id);
                    break;
                case 7: {
                    PlainResearch entry;
                    memset(&entry, 0, sizeof entry);
                    entry.entry_id = id;
                    entry.research_cost = 0;
                    entry.research_time = research_time_of_entry(id, (int *)&entry.research_cost);
                    int index = shields_to_research.count;
                    array_set_size(&shields_to_research, index + 1);
                    shields_to_research.elements[index] = entry;
                    break;
                }
                }
            }
        }
    }
}

void ResearchAi::forget_record(int id)
{
    for (int i = 0; i < 16; i++)
        if (record_by_role[i] == id)
            record_by_role[i] = -1;
}

int ResearchAi::record_for_role(int role, int update)
{
    if (!update)
        return record_by_role[role];
    if (role == ROLE_ARMED_VEHICLE)
        return record_by_role[ROLE_ARMED_VEHICLE]
            = choose_armed_record(record_by_role[ROLE_ARMED_VEHICLE], role);
    if (role == ROLE_BUILDER)
        return record_by_role[ROLE_BUILDER] = choose_builder_record(record_by_role[ROLE_BUILDER]);
    if (role == ROLE_HARVESTER)
        return record_by_role[ROLE_HARVESTER] = choose_harvester_record(record_by_role[ROLE_HARVESTER]);
    if (role == ROLE_CARRIER)
        return record_by_role[ROLE_CARRIER] = choose_carrier_record(record_by_role[ROLE_CARRIER]);
    if (role == ROLE_SUPPLY_VEHICLE)
        return record_by_role[ROLE_SUPPLY_VEHICLE]
            = choose_supply_vehicle_record(record_by_role[ROLE_SUPPLY_VEHICLE]);
    if (role == ROLE_MINE_LAYER)
        return record_by_role[ROLE_MINE_LAYER] = choose_minelayer_record(record_by_role[ROLE_MINE_LAYER]);
    if (role == ROLE_SHADOW)
        return record_by_role[ROLE_SHADOW] = choose_record_of_kinds(record_by_role[ROLE_SHADOW], 8);
    if (role == ROLE_SCREAMER)
        return record_by_role[ROLE_SCREAMER]
            = choose_record_of_kinds(record_by_role[ROLE_SCREAMER], 4);
    if (role == ROLE_RADAR)
        return record_by_role[ROLE_RADAR] = choose_record_of_kinds(record_by_role[ROLE_RADAR], 2);
    if (role == ROLE_ARMED_FLIER)
        return record_by_role[ROLE_ARMED_FLIER]
            = choose_armed_record(record_by_role[ROLE_ARMED_FLIER], role);
    if (role == ROLE_ARMED_SHIP)
        return record_by_role[ROLE_ARMED_SHIP]
            = choose_armed_record(record_by_role[ROLE_ARMED_SHIP], role);
    if (role == ROLE_REPAIRER)
        return record_by_role[ROLE_REPAIRER] = choose_repairer_record(record_by_role[ROLE_REPAIRER], role);
    if (role == ROLE_CAPTURER)
        return record_by_role[ROLE_CAPTURER] = choose_repairer_record(record_by_role[ROLE_CAPTURER], role);
    if (role == ROLE_TRANSPORTER)
        return record_by_role[ROLE_TRANSPORTER] = choose_transporter_record(record_by_role[ROLE_TRANSPORTER]);
    return record_by_role[role];
}

// The scripts the records are given: the first while the computer plays
// (Player::control is 2)
extern "C" const GUID g_computer_carrier_script_id, g_carrier_script_id;
extern "C" const GUID g_computer_builder_script_id, g_builder_script_id;
extern "C" const GUID g_computer_harvester_script_id, g_harvester_script_id;
extern "C" const GUID g_computer_repairer_script_id, g_repairer_script_id;
extern "C" const GUID g_computer_transporter_script_id, g_transporter_script_id;
extern "C" const GUID g_computer_minelayer_script_id, g_minelayer_script_id;
extern "C" const GUID g_computer_supply_vehicle_script_id, g_supply_vehicle_script_id;

// The record made one of the player's, unless the one with the id is the
// same already; its id returned
#define RETURN_RECORDED                                                                     \
    if (id == -1) {                                                                         \
        id = player->get_research()->add_or_find_record(&record);                           \
        record.destruct_called();                                                           \
        return id;                                                                          \
    }                                                                                       \
    ProductionRecord *old = player->get_research()->record_by_id(id);                       \
    if (old && !old->makes_the_same(&record))                                               \
        id = player->get_research()->add_or_find_record(&record);                           \
    record.destruct_called();                                                               \
    return id;

// The last builder there is
int ResearchAi::choose_builder_record(int id)
{
    ProductionRecord record;
    record.construct();
    SortedNumberArray *made = &player->get_research()->best_entries[BEST_VEHICLES];
    for (int i = made->count - 1; i >= 0; i--) {
        if (MAKES_A(values_of(made->elements[i]), OBJECT_BUILDER)) {
            record.product = made->elements[i];
            record.places[0].equipment = 0xffffffff;
            if (player->control == 2)
                record.script_id = g_computer_builder_script_id;
            else
                record.script_id = g_builder_script_id;
            RETURN_RECORDED
        }
    }
    record.destruct_called();
    return -1;
}

// The first harvester
int ResearchAi::choose_harvester_record(int id)
{
    ProductionRecord record;
    record.construct();
    SortedNumberArray *made = &player->get_research()->best_entries[BEST_VEHICLES];
    int count = made->count;
    for (int i = 0; i < count; i++) {
        if (MAKES_A(values_of(made->elements[i]), OBJECT_HARVESTER)) {
            record.product = made->elements[i];
            record.places[0].equipment = 0xffffffff;
            if (player->control == 2)
                record.script_id = g_computer_harvester_script_id;
            else
                record.script_id = g_harvester_script_id;
            RETURN_RECORDED
        }
    }
    record.destruct_called();
    return -1;
}

// The first mine layer
int ResearchAi::choose_minelayer_record(int id)
{
    ProductionRecord record;
    record.construct();
    SortedNumberArray *made = &player->get_research()->best_entries[BEST_VEHICLES];
    int count = made->count;
    for (int i = 0; i < count; i++) {
        if (MAKES_A(values_of(made->elements[i]), OBJECT_MINELAYER)) {
            record.product = made->elements[i];
            record.places[0].equipment = 0xffffffff;
            if (player->control == 2)
                record.script_id = g_computer_minelayer_script_id;
            else
                record.script_id = g_minelayer_script_id;
            RETURN_RECORDED
        }
    }
    record.destruct_called();
    return -1;
}

// The last supply vehicle, a flier
int ResearchAi::choose_supply_vehicle_record(int id)
{
    ProductionRecord record;
    record.construct();
    SortedNumberArray *made = &player->get_research()->best_entries[BEST_FLIERS];
    for (int i = made->count - 1; i >= 0; i--) {
        if (MAKES_A(values_of(made->elements[i]), OBJECT_SUPPLY_VEHICLE)) {
            record.product = made->elements[i];
            record.places[0].equipment = 0xffffffff;
            if (player->control == 2)
                record.script_id = g_computer_supply_vehicle_script_id;
            else
                record.script_id = g_supply_vehicle_script_id;
            RETURN_RECORDED
        }
    }
    record.destruct_called();
    return -1;
}

// The first entry there is of a kind, and its values
static __forceinline unsigned first_of(SortedNumberArray *parts, unsigned kind, ParameterValue *&values)
{
    int count = parts->count;
    for (int i = 0; i < count; i++) {
        values = values_of(parts->elements[i]);
        if ((values->word & kind) == kind)
            return parts->elements[i];
    }
    return 0xffffffff;
}

// The first vehicle that a carrier's equipment (kind 0x402) fits
int ResearchAi::choose_carrier_record(int id)
{
    ProductionRecord record;
    record.construct();
    SortedNumberArray *parts = &player->get_research()->best_entries[BEST_EQUIPMENT];
    SortedNumberArray *made = &player->get_research()->best_entries[BEST_VEHICLES];
    ParameterValue *values;
    int part = first_of(parts, OBJECT_WORKING_MOUNT, values);
    if (part != -1) {
        int count = made->count;
        for (int i = 0; i < count; i++) {
            unsigned mask = value(values_of(made->elements[i]), 27);
            if (masks_match(mask, value(values, 15))) {
                record.product = made->elements[i];
                record.places[0].equipment = part;
                if (player->control == 2)
                    record.script_id = g_computer_carrier_script_id;
                else
                    record.script_id = g_carrier_script_id;
                RETURN_RECORDED
            }
        }
    }
    record.destruct_called();
    return -1;
}

// What a repairer's part is worth in a role, by the bits of its value 19
static __forceinline int worth_in_role(unsigned bits, int role)
{
    int worth = 0;
    if ((bits & 1) && role == ROLE_REPAIRER)
        worth = 100;
    if ((bits & 2) && role == ROLE_REPAIRER)
        worth += 100;
    if ((bits & 4) && role == ROLE_REPAIRER)
        worth += 10;
    if ((bits & 8) && role == ROLE_REPAIRER)
        worth += 10;
    if ((bits & 0x10) && role == ROLE_REPAIRER)
        worth += 1;
    if ((bits & 0x20) && role == ROLE_REPAIRER)
        worth += 10;
    if ((bits & 0x40) && role == ROLE_CAPTURER)
        worth += 100;
    if ((bits & 0x80) && role == ROLE_CAPTURER)
        worth += 100;
    return worth;
}
static __forceinline unsigned first_for_role(SortedNumberArray *parts, int role,
                                             ParameterValue *&values)
{
    int count = parts->count;
    for (int i = 0; i < count; i++) {
        values = values_of(parts->elements[i]);
        if (MAKES_A(values, OBJECT_REPAIR_PART) && worth_in_role(value(values, 19), role))
            return parts->elements[i];
    }
    return 0xffffffff;
}

// The first vehicle that the first equipment of use in the role fits (kind 0x202)
int ResearchAi::choose_repairer_record(int id, int role)
{
    ProductionRecord record;
    record.construct();
    SortedNumberArray *parts = &player->get_research()->best_entries[BEST_EQUIPMENT];
    SortedNumberArray *made = &player->get_research()->best_entries[BEST_VEHICLES];
    ParameterValue *values;
    int part = first_for_role(parts, role, values);
    if (part != -1) {
        int count = made->count;
        for (int i = 0; i < count; i++) {
            unsigned mask = value(values_of(made->elements[i]), 27);
            if (masks_match(mask, value(values, 15))) {
                record.product = made->elements[i];
                record.places[0].equipment = part;
                if (player->control == 2)
                    record.script_id = g_computer_repairer_script_id;
                else
                    record.script_id = g_repairer_script_id;
                RETURN_RECORDED
            }
        }
    }
    record.destruct_called();
    return -1;
}

// The first flier that a transporter's equipment (kind 0x2002) fits
int ResearchAi::choose_transporter_record(int id)
{
    ProductionRecord record;
    record.construct();
    SortedNumberArray *parts = &player->get_research()->best_entries[BEST_EQUIPMENT];
    SortedNumberArray *made = &player->get_research()->best_entries[BEST_FLIERS];
    ParameterValue *values;
    int part = first_of(parts, OBJECT_TRANSPORTER_MOUNT, values);
    if (part != -1) {
        int count = made->count;
        for (int i = 0; i < count; i++) {
            unsigned mask = value(values_of(made->elements[i]), 27);
            if (masks_match(mask, value(values, 15))) {
                record.product = made->elements[i];
                record.places[0].equipment = part;
                if (player->control == 2)
                    record.script_id = g_computer_transporter_script_id;
                else
                    record.script_id = g_transporter_script_id;
                RETURN_RECORDED
            }
        }
    }
    record.destruct_called();
    return -1;
}

// The first vehicle that equipment (kind 0x802) fits which does one of the things: a
// bit each, 2 a radar, 4 a screamer, 8 a shadow
int ResearchAi::choose_record_of_kinds(int id, unsigned kinds)
{
    ProductionRecord record;
    record.construct();
    SortedNumberArray *parts = &player->get_research()->best_entries[BEST_EQUIPMENT];
    SortedNumberArray *made = &player->get_research()->best_entries[BEST_VEHICLES];
    int count = parts->count;
    for (int i = 0; i < count; i++) {
        int part = parts->elements[i];
        ParameterValue *values = values_of(part);
        if (MAKES_A(values, OBJECT_EQUIPMENT) && (kinds & value(values, 19))) {
            int others = made->count;
            for (int j = 0; j < others; j++) {
                unsigned mask = value_of(made->elements[j], 27);
                if (masks_match(mask, value(values, 15))) {
                    record.product = made->elements[j];
                    record.places[0].equipment = part;
                    RETURN_RECORDED
                }
            }
        }
    }
    record.destruct_called();
    return -1;
}

void ResearchAi::choose_all_records()
{
    for (int i = 0; i < 16; i++)
        record_for_role(i, 1);
}

void ResearchAi::item_researched(int item)
{
    if (player->control == 2) {
        for (int i = 0; i < 16; i++)
            record_for_role(i, 1);
        research_the_best();
    }
}

int ResearchAi::accepts_alliance_with(int player)
{
    if (g_players[player]->control == 2)
        return 1;
    Player *mine = this->player;
    if (mine) {
        int accepts = 0;
        for (int level = 0; level < 4; level++) {
            PlayerPart *part = mine->part_in(level);
            if (part)
                accepts |= part->get_ai()->accepts_alliance(player);
        }
        return accepts;
    }
    return 0;
}

void ResearchAi::choose_parts_for_slot(CActive *unit, int slot, unsigned *first,
                                       unsigned *second, int wanted_targets)
{
    SortedNumberArray *parts = &player->get_research()->best_entries[BEST_WEAPONS];
    *first = 0xffffffff;
    *second = 0xffffffff;
    unsigned mask = unit->entry_values[27 + slot];
    if (mask) {
        unsigned worth;
        *first = choose_weapon_for_mask(mask, &worth, 0, wanted_targets);
        if (*first != 0xffffffff) {
            *first = parts->elements[*first];
            mask = value(values_of(*first), 16);
            if (mask) {
                unsigned worth;
                int index = choose_weapon_for_mask(mask, &worth, 0, 0);
                if (index != -1)
                    *second = parts->elements[index];
            }
        }
    }
}

// A weapon for a mask of the player's own, the best by its worth: by chance
// a little better or worse, and one whose word 27 has none of b's bits only
// if there's no other. Its index in the player's, or -1
int ResearchAi::choose_weapon_for_mask(unsigned mask, unsigned *worth, int chance,
                                       int wanted_targets)
{
    SortedNumberArray *made = &player->get_research()->best_entries[BEST_WEAPONS];
    int chosen = -1;
    *worth = 0;
    for (int i = 0; i < made->count; i++) {
        if (g_parameters.groups.elements[made->elements[i] >> 16].entry_type != 2)
            continue;
        if (!masks_match(mask, value(values_of(made->elements[i]), 15)))
            continue;
        ParameterValue *values = values_of(made->elements[i]);
        unsigned lasts = lasts_of(values);
        unsigned rate = rate_of(values);
        unsigned most = lasts;
        if (lasts >= 200)
            most = 200;
        unsigned kept = kept_rate_of(values);
        unsigned its_worth = lasts_of(values)
            + best_ammunition_damage(value(values, 26), value(values, 25)) * (most * rate + kept * 200) * 10;
        if (!(wanted_targets & value(values, 27)))
            its_worth = 1;
        if (chance)
            its_worth = its_worth * (next_random() % chance + chance / 2 + 100) / 100;
        if (its_worth > *worth) {
            chosen = i;
            *worth = its_worth;
        }
    }
    return chosen;
}

int ResearchAi::role_record_flies(int role)
{
    int id = record_by_role[role];
    if (id == -1)
        return 0;
    return value(values_of(player->get_research()->record_by_id(id)->product), 37) != 0;
}

// --- a player's part's computer player -----------------------------------------

// An array of references' element let go of and the rest moved down (MFC's
// RemoveAt with a count of one), FUN_004048d0's body inline
template <class A>
static __forceinline void remove_deleting(A *array, int index)
{
    int move = array->count - (index + 1);
    give_up_elements(&array->elements[index], 1);
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}

// A list's next live element (src/lists.h has the forms of others), with the elements let go of inline too, as
// the game has it in PartAi::building_by_number and others
static __forceinline bool next_live_deleting(ObjectArray **slot, int &index)
{
    if (!*slot)
        return false;
    if (index >= (*slot)->count)
        return false;
    ++index;
    while (index < (*slot)->count) {
        if ((*slot)->elements[index]->flags & 1)
            return true;
        remove_deleting(*slot, index);
    }
    return false;
}
static __forceinline Building *building_at(ObjectArray **slot, int index)
{
    return (Building *)(*slot)->elements[index];
}

// One element of an array let go of and the rest moved down (MFC's RemoveAt
// with a count of one)
template <class T>
static __forceinline void destroy_elements(T *elements, int count)
{
    for (; count; count--, elements++)
        elements->~T();
}
template <class A>
static __forceinline void remove_at(A *array, int index)
{
    int move = array->count - (index + 1);
    destroy_elements(&array->elements[index], 1);
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}

// The deleting destructors of the arrays whose elements hold references
template <class A, class Template>
static __forceinline A *delete_held(A *array, unsigned flags, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->elements) {
        destroy_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(array);
    return array;
}

OrderedBuildingArray *OrderedBuildingArray::deleting_destructor(unsigned flags)
{
    return delete_held(this, flags, (OrderedBuildingArrayInUse *)0);
}

OrderedProductArray *OrderedProductArray::deleting_destructor(unsigned flags)
{
    return delete_held(this, flags, (OrderedProductArrayInUse *)0);
}

BuildingPlanArray *BuildingPlanArray::deleting_destructor(unsigned flags)
{
    return delete_held(this, flags, (BuildingPlanArrayBase *)0);
}

WantedUnitArray *WantedUnitArray::deleting_destructor(unsigned flags)
{
    return delete_array<WantedUnitArray, WantedUnitArrayBase>(this, flags);
}

ObjectPairArray *ObjectPairArray::deleting_destructor(unsigned flags)
{
    return delete_held(this, flags, (ObjectPairArrayBase *)0);
}

CountedObjectArray *CountedObjectArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &CountedObjectArrayBase::vftable);
    if (elements) {
        give_up_elements(elements, count);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// The arrays' SetSize, their elements let go of where it shrinks
template <class A, class T>
static __forceinline void set_size_held(A *array, T *, int size, int grow, int release)
{
    if (grow != -1)
        array->grow_by = grow;
    if (size == 0 && release) {
        if (array->elements) {
            destroy_elements((T *)array->elements, array->count);
            deallocate(array->elements);
            array->elements = 0;
        }
        array->count = array->room = 0;
    } else if (!array->elements) {
        array->elements = (typename A::Element *)allocate_cleared(size * sizeof(T));
        construct_elements((T *)array->elements, size);
        array->count = array->room = size;
    } else if (size <= array->room) {
        if (size > array->count)
            construct_elements((T *)&array->elements[array->count], size - array->count);
        else if (array->count > size)
            destroy_elements((T *)&array->elements[size], array->count - size);
        array->count = size;
    } else {
        int step = array->grow_by;
        if (step == 0) {
            step = array->count / 8;
            step = step < 4 ? 4 : step > 1024 ? 1024 : step;
        }
        int room = size < array->room + step ? array->room + step : size;
        T *data = (T *)allocate_cleared(room * sizeof(T));
        memcpy(data, array->elements, array->count * sizeof(T));
        construct_elements(&data[array->count], size - array->count);
        deallocate(array->elements);
        array->elements = (typename A::Element *)data;
        array->count = size;
        array->room = room;
    }
}

void OrderedBuildingArray::set_size(int size, int grow, int release)
{
    set_size_held(this, elements, size, grow, release);
}

void OrderedProductArray::set_size(int size, int grow, int release)
{
    set_size_held(this, elements, size, grow, release);
}

void BuildingPlanArray::set_size(int size, int grow, int release)
{
    set_size_held(this, elements, size, grow, release);
}

void ObjectPairArray::set_size(int size, int grow, int release)
{
    set_size_held(this, elements, size, grow, release);
}

static __forceinline void clear_position(Position *position)
{
    position->x = 0;
    position->y = 0;
    position->z = 0;
}
static __forceinline void set_position(Position *position, int x, int y, int z)
{
    short *words = (short *)position;
    words[2] = z;
    words[1] = y;
    words[0] = x;
}

// The members' constructors, inline in both
static __forceinline void construct_members(PartAi *ai)
{
    ai->ordered_buildings.construct();
    ai->asked_buildings.construct();
    ai->ordered_units.construct();
    ai->builders.construct();
    ai->resource_vehicles.construct();
    ai->mine_layers.construct();
    ai->supply_vehicles.construct();
    ai->transporters.construct();
    ai->enemies_near.construct();
    ai->repair_vehicles.construct();
    ai->vehicles_to_take_up.construct();
    construct_array(&ai->assembly_points);
    construct_array(&ai->points_to_guard);
    construct_array(&ai->quarter_points);
    construct_array(&ai->points_to_avoid);
    construct_array(&ai->attack_groups);
    construct_array(&ai->air_attack_groups);
    construct_array(&ai->ship_attack_groups);
    construct_array(&ai->defence_groups);
    construct_array(&ai->air_defence_groups);
    construct_array(&ai->ship_defence_groups);
    ai->building_plans.construct();
    ai->wanted_units.construct();
    ai->waiting_commands.construct();
    construct_array(&ai->buildings_to_attack);
    clear_position(&ai->attack_point);
    construct_array(&ai->building_kinds_to_attack);
}

PartAi *PartAi::construct(PlayerPart *part)
{
    CountedRoot::construct();
    construct_members(this);
    set_vftable(this, &vftable);
    features = 0xffffffff;
    features_2 = 0x800003ff;
    set_position(&attack_point, -0x8000, -0x8000, -0x8000);
    this->part = part;
    attack_group_units = 10;
    air_attack_group_units = 10;
    ship_attack_group_units = 10;
    ai_script = 0;
    orbital_orders_load = 0;
    chosen_enemy = -1;
    attack_interval = 200;
    ai_flags = 0;
    memset(plans_to_skip, 0, sizeof plans_to_skip);
    return this;
}

PartAi *PartAi::construct_to_read()
{
    CountedRoot::construct();
    construct_members(this);
    set_vftable(this, &vftable);
    features = 0xffffffff;
    features_2 = 0x800003ff;
    set_position(&attack_point, -0x8000, -0x8000, -0x8000);
    part = 0;
    orbital_orders_load = 0;
    ai_script = 0;
    chosen_enemy = -1;
    attack_group_units = 10;
    air_attack_group_units = 10;
    ship_attack_group_units = 10;
    attack_interval = 200;
    memset(plans_to_skip, 0, sizeof plans_to_skip);
    return this;
}

PartAi *PartAi::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void PartAi::set_script(RunningScript *script)
{
    ai_script = script;
    if (script)
        script->owner.player = part;
}

int PartAi::is_idle()
{
    return part->player->control != 2;
}

int PartAi::accepts_alliance(int player)
{
    return !(features & FEATURE_NO_ALLIANCES);
}

#define STREAM_PART(part, slot) \
    if (!(&part)->slot(stream)) \
        stream->status = STATUS_MISUSE

int PartAi::own_read(Stream *stream)
{
    STREAM_PART(ordered_buildings, read);
    STREAM_PART(asked_buildings, read);
    STREAM_PART(ordered_units, read);
    stream->read_object((CountedObject **)&part);
    STREAM_PART(builders, read);
    STREAM_PART(resource_vehicles, read);
    STREAM_PART(mine_layers, read);
    STREAM_PART(supply_vehicles, read);
    STREAM_PART(transporters, read);
    STREAM_PART(enemies_near, read);
    STREAM_PART(repair_vehicles, read);
    STREAM_PART(vehicles_to_take_up, read);
    read_field(stream, &orbital_orders_load);
    read_field(stream, &chosen_enemy);
    STREAM_PART(assembly_points, read);
    STREAM_PART(points_to_guard, read);
    STREAM_PART(quarter_points, read);
    STREAM_PART(points_to_avoid, read);
    read_field(stream, &features);
    read_field(stream, &features_2);
    STREAM_PART(building_plans, read);
    STREAM_PART(wanted_units, read);
    STREAM_PART(waiting_commands, read);
    read_field(stream, &attack_group_units);
    read_field(stream, &air_attack_group_units);
    read_field(stream, &ship_attack_group_units);
    STREAM_PART(attack_groups, read);
    STREAM_PART(air_attack_groups, read);
    STREAM_PART(ship_attack_groups, read);
    STREAM_PART(defence_groups, read);
    STREAM_PART(air_defence_groups, read);
    STREAM_PART(ship_defence_groups, read);
    read_field(stream, &ai_flags);
    STREAM_PART(buildings_to_attack, read);
    STREAM_PART(*(SavedPosition *)&attack_point, read_out_of_line);
    STREAM_PART(building_kinds_to_attack, read);
    for (int i = 0; i < 33; i++)
        read_field(stream, &plans_to_skip[i]);
    read_field(stream, &attack_interval);
    return read_running_script(stream, &ai_script, *(ScriptOwner *)&part) != 0;
}

int PartAi::own_write(Stream *stream)
{
    STREAM_PART(ordered_buildings, write);
    STREAM_PART(asked_buildings, write);
    STREAM_PART(ordered_units, write);
    stream->write_object((CountedObject *)part);
    STREAM_PART(builders, write);
    STREAM_PART(resource_vehicles, write);
    STREAM_PART(mine_layers, write);
    STREAM_PART(supply_vehicles, write);
    STREAM_PART(transporters, write);
    STREAM_PART(enemies_near, write);
    STREAM_PART(repair_vehicles, write);
    STREAM_PART(vehicles_to_take_up, write);
    write_word(stream, orbital_orders_load);
    write_word(stream, chosen_enemy);
    STREAM_PART(assembly_points, write);
    STREAM_PART(points_to_guard, write);
    STREAM_PART(quarter_points, write);
    STREAM_PART(points_to_avoid, write);
    write_word(stream, features);
    write_word(stream, features_2);
    STREAM_PART(building_plans, write);
    STREAM_PART(wanted_units, write);
    STREAM_PART(waiting_commands, write);
    write_word(stream, attack_group_units);
    write_word(stream, air_attack_group_units);
    write_word(stream, ship_attack_group_units);
    STREAM_PART(attack_groups, write);
    STREAM_PART(air_attack_groups, write);
    STREAM_PART(ship_attack_groups, write);
    STREAM_PART(defence_groups, write);
    STREAM_PART(air_defence_groups, write);
    STREAM_PART(ship_defence_groups, write);
    write_word(stream, ai_flags);
    STREAM_PART(buildings_to_attack, write);
    STREAM_PART(attack_point, write);
    STREAM_PART(building_kinds_to_attack, write);
    for (int i = 0; i < 33; i++)
        write_word(stream, plans_to_skip[i]);
    write_word(stream, attack_interval);
    return write_running_script(stream, ai_script) != 0;
}

// --- its buildings -------------------------------------------------------------

Building *PartAi::building_by_number(int number)
{
    ObjectArray **list = part->buildings_slot();
    int i = -1;
    while (next_live_deleting(list, i)) {
        Building *building = building_at(list, i);
        if (building->ai_number == number)
            return building;
    }
    return 0;
}

int PartAi::count_of_kind(unsigned kind)
{
    ObjectArray **list = part->buildings_slot();
    int count = 0;
    int i = -1;
    while (next_live_deleting(list, i))
        if ((unsigned)building_at(list, i)->ai_number >> 16 == kind)
            count++;
    return count;
}

// A bit a tile, by y * 256 + x: PartAi::mark_tiles_near_buildings sets those near some buildings
extern "C" unsigned g_tiles_near_buildings[256 * 256 / 32];

static __forceinline void set_near(int tile)
{
    unsigned *word = &g_tiles_near_buildings[tile >> 5];
    *word = *word | 1 << (tile & 31);
}

void PartAi::mark_tiles_near_buildings()
{
    ObjectArray **list = part->buildings_slot();
    memset(g_tiles_near_buildings, 0, sizeof g_tiles_near_buildings);
    int i = -1;
    while (next_live_deleting(list, i)) {
        Building *building = building_at(list, i);
        int kind = building->building_kind;
        if (kind == BUILDING_MINE || kind == BUILDING_MINE_LC
            || kind == BUILDING_MINE_TRANSPORT_LC) {
            ClearedPosition at(building->position);
            int middle_x = at.x >> 8;
            int middle_y = at.y >> 8;
            for (int x = middle_x - 3; x <= middle_x + 3; x++)
                for (int y = middle_y - 3; y <= middle_y + 3; y++)
                    set_near(y * 256 + x);
        }
    }
}

// The parameter entries' names of the buildings, by kind, for each race
#define NAMES(kind, ucs, ed, lc)                                                            \
    case kind:                                                                              \
        switch (race) {                                                                     \
        case 1:                                                                             \
            return ucs;                                                                     \
        case 2:                                                                             \
            return ed;                                                                      \
        case 3:                                                                             \
            return lc;                                                                      \
        }                                                                                   \
        break;
extern "C" const char g_ucsben1_entry_name[], g_edben1_entry_name[], g_ucsbte_entry_name[],
    g_ucsbsh_entry_name[],
    g_edbra_entry_name[], g_ucsbhq_entry_name[], g_edbhq_entry_name[], g_lcbhq_entry_name[],
    g_ucsbsd_entry_name[],
    g_lcbsd_entry_name[], g_ucsbpc_entry_name[], g_edbsi_entry_name[], g_ucsbpb_entry_name[],
    g_edbbc_entry_name[],
    g_lcbwc_entry_name[], g_ucsbbt_entry_name[], g_edbbt_entry_name[], g_ucsbst_entry_name[],
    g_edbst_entry_name[],
    g_ucsbfo_entry_name[], g_lcbde_entry_name[], g_lcbga_entry_name[], g_edbpb_entry_name[],
    g_ucsbab_entry_name[],
    g_edbab_entry_name[], g_lcbab_entry_name[], g_ucsbrc_entry_name[], g_edbrc_entry_name[],
    g_lcbrc_entry_name[],
    g_ucsbwb_entry_name[], g_edbwb_entry_name[], g_lcbbf_entry_name[], g_ucsbfa_entry_name[],
    g_edbfa_entry_name[],
    g_ucsbba_entry_name[], g_edbba_entry_name[], g_lcbsr_entry_name[], g_ucsbtb_entry_name[],
    g_edbtc_entry_name[],
    g_lcbmr_entry_name[], g_ucsbrf_entry_name[], g_edbre_entry_name[], g_edbmi_entry_name[],
    g_lcbba_entry_name[],
    g_ucsbet_entry_name[], g_lcbsb_entry_name[], g_ucsbpr_entry_name[], g_ucsbpp_entry_name[],
    g_edbpp_entry_name[],
    g_lcbpp_entry_name[], g_lcbne_entry_name[], g_ucsbht_entry_name[], g_edbht_entry_name[];

const char *PartAi::building_name(int kind)
{
    int race = part->player->race;
    switch (kind) {
    NAMES(AI_POWER_PLANT, g_ucsbpp_entry_name, g_edbpp_entry_name, g_lcbpp_entry_name)
    NAMES(AI_GENERATOR, g_ucsbpr_entry_name, 0, 0)
    NAMES(AI_SOLAR_BATTERY, 0, 0, g_lcbsb_entry_name)
    NAMES(AI_ENERGY_TRANSMITTER, g_ucsbet_entry_name, 0, 0)
    NAMES(AI_ENERGY_BATTERY, 0, 0, g_lcbba_entry_name)
    NAMES(AI_MINE, 0, g_edbmi_entry_name, 0)
    NAMES(AI_REFINERY, g_ucsbrf_entry_name, g_edbre_entry_name, 0)
    NAMES(AI_MINE_LC, 0, 0, g_lcbmr_entry_name)
    NAMES(AI_RESOURCE_TRANSPORT_BASE, g_ucsbtb_entry_name, g_edbtc_entry_name, 0)
    NAMES(AI_MINE_TRANSPORT_LC, 0, 0, g_lcbsr_entry_name)
    NAMES(AI_BASE, g_ucsbba_entry_name, g_edbba_entry_name, 0)
    NAMES(AI_FACTORY, g_ucsbfa_entry_name, g_edbfa_entry_name, 0)
    NAMES(AI_FACTORY_LC, 0, 0, g_lcbbf_entry_name)
    NAMES(AI_WATER_BASE, g_ucsbwb_entry_name, g_edbwb_entry_name, 0)
    NAMES(AI_RESEARCH_CENTER, g_ucsbrc_entry_name, g_edbrc_entry_name, g_lcbrc_entry_name)
    NAMES(AI_SUPPLY_CENTER, g_ucsbab_entry_name, g_edbab_entry_name, g_lcbab_entry_name)
    NAMES(AI_FIRST_TOWER, 0, g_edbpb_entry_name, 0)
    NAMES(AI_FIRST_TOWER + 1, 0, 0, g_lcbga_entry_name)
    NAMES(AI_FIRST_TOWER + 2, g_ucsbht_entry_name, g_edbht_entry_name, g_lcbde_entry_name)
    NAMES(AI_FIRST_TOWER + 3, g_ucsbfo_entry_name, 0, 0)
    NAMES(AI_FIRST_TOWER + 4, g_ucsbst_entry_name, g_edbst_entry_name, g_lcbne_entry_name)
    NAMES(AI_FIRST_TOWER + 5, g_ucsbbt_entry_name, g_edbbt_entry_name, 0)
    NAMES(AI_SUPERWEAPON_CONTROL, g_ucsbpb_entry_name, g_edbbc_entry_name, g_lcbwc_entry_name)
    NAMES(AI_SUPERWEAPON, g_ucsbpc_entry_name, g_edbsi_entry_name, 0)
    NAMES(AI_SDI_DEFENCE, g_ucsbsd_entry_name, 0, g_lcbsd_entry_name)
    NAMES(AI_HEADQUARTERS, g_ucsbhq_entry_name, g_edbhq_entry_name, g_lcbhq_entry_name)
    NAMES(AI_RADAR, 0, g_edbra_entry_name, 0)
    NAMES(AI_SHADOW_TOWER, g_ucsbsh_entry_name, 0, 0)
    NAMES(AI_TELEPORT, g_ucsbte_entry_name, 0, 0)
    NAMES(AI_TUNNEL_ENTRANCE, g_ucsben1_entry_name, g_edben1_entry_name, 0)
    }
    return 0;
}

void PartAi::send_builder(CActive *unit, int x, int y, int entry, int number)
{
    UnitCommand *command = make_command(COMMAND_BUILD);
    command->parameters[0] = x;
    command->parameters[1] = y;
    command->parameters[2] = 0;
    command->parameters[3] = g_next_building_direction;
    command->entry = entry;
    unit->give_command(command);
    add_building_order(unit, x, y, entry, number);
    release(command);
}

void PartAi::order_building(int x, int y, int entry, int number)
{
    if (part->player->race == RACE_LC) {
        UnitCommand *command = make_command(COMMAND_BUILD_FROM_ORBIT);
        command->parameters[0] = x;
        command->parameters[1] = y;
        command->parameters[2] = 0;
        command->parameters[3] = 0;
        command->entry = entry;
        part->player->carry_out_orbit_order(command, part);
        add_building_order(0, x, y, entry, number);
        release(command);
    } else if (find_free_builder(0)) {
        send_builder((CActive *)find_free_builder(0), x, y, entry, number);
    }
}

// One with nobody, or with the unit held, added at an array's end
static __forceinline void add_order(OrderedBuildingArray *array, CountedObject *unit, WORD x, WORD y,
                                    int number)
{
    int index = array->count;
    array->resize(index + 1);
    OrderedBuilding *order = &array->elements[index];
    hold(order->builder, unit);
    order->tile.x = x;
    order->tile.y = y;
    order->tile.z = 0;
    order->building_number = number;
}

// PartAi::building_by_number's, with the list's next out of line
static __forceinline Building *numbered(PlayerPart *part, int number)
{
    ListSlot *list = (ListSlot *)part->buildings_slot();
    int i = -1;
    while (list->next(&i)) {
        Building *building = building_at(&list->array, i);
        if (building->ai_number == number)
            return building;
    }
    return 0;
}

void PartAi::order_building_part(int number, WORD x, WORD y)
{
    UnitCommand *command = make_command(COMMAND_BUILDING_ADD_PART);
    command->parameters[0] = (BYTE)x;
    command->parameters[1] = (BYTE)y;
    command->parameters[2] = 0;
    command->parameters[3] = g_next_building_direction;
    Building *building = numbered(part, number);
    command->entry = building->entry_values[0xdc / 4];
    building->give_command(command);
    if (part->player->race == RACE_LC)
        orbital_orders_load++;
    add_order(&asked_buildings, 0, x, y, number);
    release(command);
}

// Whether a building can be asked for a unit
static __forceinline int is_free(Building *building)
{
    return building->state == 0 && building->is_on != 0 && !(building->flags & 8);
}

// The next that can after the index, of one kind or of two; 0 at the end
static __forceinline Building *free_building(ListSlot *list, int &i, int kind)
{
    while (list->next(&i)) {
        Building *building = building_at(&list->array, i);
        if (building->building_kind == kind && is_free(building))
            return building;
    }
    return 0;
}
static __forceinline Building *free_building(ListSlot *list, int &i, int kind,
                                             int other)
{
    while (list->next(&i)) {
        Building *building = building_at(&list->array, i);
        if ((building->building_kind == kind || building->building_kind == other) && is_free(building))
            return building;
    }
    return 0;
}
static __forceinline ListSlot *buildings_of(PlayerPart *part)
{
    return (ListSlot *)part->buildings_slot();
}

// An array's Add for elements that are assigned out of line
static __forceinline void add_unit(OrderedProductArray *array, const OrderedProduct &order)
{
    int index = array->count;
    array->resize(index + 1);
    array->elements[index].assign_called(order);
}

int PartAi::order_unit(int unused, int building_number, int role)
{
    int id = part->player->get_research_ai()->record_for_role(role, 0);
    if (id == -1)
        return 0;
    ProductionRecord *record = part->player->research->record_by_id(id);
    if (!record)
        return 0;
    Building *building;
    ListSlot *list;
    int i;
    if (record->kind_flags & RECORD_UNARMED) {
        list = buildings_of(part);
        i = -1;
        building = free_building(list, i, BUILDING_BASE, BUILDING_FACTORY_LC);
    } else if (record->kind_flags & RECORD_SHIP) {
        list = buildings_of(part);
        i = -1;
        building = free_building(list, i, BUILDING_WATER_BASE);
    } else {
        list = buildings_of(part);
        i = -1;
        building = free_building(list, i, BUILDING_FACTORY, BUILDING_FACTORY_LC);
    }
    if (!building)
        return 0;
    UnitCommand *command = make_command(COMMAND_PRODUCE);
    command->parameters[0] = 1;
    command->parameter = id;
    command->parameters[1] = 1;
    building->give_command(command);
    {
        OrderedProduct order(building);
        order.record_id = id;
        order.building_number = building_number;
        order.role = role;
        order.field_c = 0;
        add_unit(&ordered_units, order);
    }
    release(command);
    return 1;
}

void PartAi::add_building_order(CountedObject *unit, WORD x, WORD y, int entry, int number)
{
    if (part->player->race == RACE_LC) {
        PlacedObject *building = static_cast<PlacedObject *>(
                make_map_object(entry, part, 1));
        if (building->is_one_tile)
            orbital_orders_load++;
        else
            orbital_orders_load += 3;
        release(building);
    }
    if (unit)
        ++unit->references;
    add_order(&ordered_buildings, unit, x, y, number);
    release(unit);
}

void PartAi::remove_building_order(unsigned x, unsigned y)
{
    if (part->player->control == 2) {
        for (int i = 0; i < ordered_buildings.count; i++)
            if (ordered_buildings.elements[i].tile.x == x
                && ordered_buildings.elements[i].tile.y == y) {
                remove_at(&ordered_buildings, i);
                if (part->player->race == RACE_LC)
                    orbital_orders_load -= 3;
                return;
            }
    }
}

void PartAi::building_part_added(Building *carrier, Building *building)
{
    if (part->player->control == 2) {
        ClearedPosition at(building->position);
        unsigned y = at.y >> 8;
        unsigned x = at.x >> 8;
        for (int i = 0; i < asked_buildings.count; i++)
            if (asked_buildings.elements[i].tile.x == x
                && asked_buildings.elements[i].tile.y == y) {
                if (part->player->race == RACE_LC)
                    orbital_orders_load--;
                remove_at(&asked_buildings, i);
                return;
            }
    }
}

void PartAi::building_added(Building *building)
{
    building_added_at(high_byte(building->position.x), high_byte(building->position.y), building);
}

// PartAi::building_by_number's, inline
static __forceinline void remove_by_call(ObjectArray *array, int index)
{
    int move = array->count - (index + 1);
    CountedObject **gone = &array->elements[index];
    for (int count = 1; count; count--, gone++)
        FUN_004048d0(gone);
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}
static __forceinline bool next_live_call(ObjectArray **slot, int &index)
{
    if (!*slot)
        return false;
    if (index >= (*slot)->count)
        return false;
    ++index;
    while (index < (*slot)->count) {
        if ((*slot)->elements[index]->flags & 1)
            return true;
        remove_by_call(*slot, index);
    }
    return false;
}
static __forceinline Building *find_numbered(PlayerPart *part, int number)
{
    ObjectArray **list = part->buildings_slot();
    int i = -1;
    while (next_live_call(list, i)) {
        Building *building = building_at(list, i);
        if (building->ai_number == number)
            return building;
    }
    return 0;
}

void PartAi::building_added_at(unsigned x, unsigned y, Building *building)
{
    if (part->player->control == 2) {
        for (int i = 0; i < ordered_buildings.count; i++)
            if (ordered_buildings.elements[i].tile.x == x
                && ordered_buildings.elements[i].tile.y == y) {
                building->ai_number = ordered_buildings.elements[i].building_number;
                remove_at(&ordered_buildings, i);
                if (part->player->race == RACE_LC)
                    orbital_orders_load -= 3;
                return;
            }
    }
    int kind = -1;
    switch (building->building_kind) {
    case BUILDING_DEFENCE:
        kind = 0x11;
        break;
    case BUILDING_POWER_PLANT:
    case BUILDING_SOLAR_POWER_PLANT:
        kind = 1;
        break;
    case BUILDING_ENERGY_TRANSMITTER:
        kind = 4;
        break;
    case BUILDING_ENERGY_BATTERY:
        kind = 5;
        break;
    case BUILDING_BASE:
        kind = 0xb;
        break;
    case BUILDING_FACTORY:
        kind = 0xc;
        break;
    case BUILDING_WATER_BASE:
        kind = 0xe;
        break;
    case BUILDING_SUPPLY_CENTER:
        kind = 0x10;
        break;
    case BUILDING_MINE:
        kind = 6;
        break;
    case BUILDING_REFINERY:
        kind = 7;
        break;
    case BUILDING_RESEARCH_CENTER:
        kind = 0xf;
        break;
    case BUILDING_BALLISTIC_CONTROL:
    case BUILDING_PLASMA_CONTROL:
        kind = 0x17;
        break;
    case BUILDING_MINE_LC:
        kind = 8;
        break;
    case BUILDING_FACTORY_LC:
        kind = 0xd;
        break;
    }
    if (building->ai_number == 0 && kind >= 0) {
        int number = kind << 16;
        while (find_numbered(part, number))
            number++;
        building->ai_number = number;
    }
}

void PartAi::building_removed(Building *building)
{
    Level *level = part->get_level();
    level->mission->call_building_lost_event(building);
    if (part->player->control == 2) {
        for (int i = 0; i < ordered_units.count; i++)
            if (ordered_units.elements[i].maker == building) {
                remove_at(&ordered_units, i);
                break;
            }
        defend(1);
    }
}

void PartAi::forget_vehicle_to_take_up(CountedObject *unit)
{
    for (int i = 0; i < vehicles_to_take_up.count; i++)
        if (vehicles_to_take_up.elements[i] == unit) {
            if (vehicles_to_take_up.count > 1)
                hold(vehicles_to_take_up.elements[i],
                     vehicles_to_take_up.elements[vehicles_to_take_up.count - 1]);
            set_size_held(&vehicles_to_take_up, (HeldElement *)0, vehicles_to_take_up.count - 1, -1, 1);
            return;
        }
}

void PartAi::vehicle_removed(CActive *vehicle)
{
    Level *level = part->get_level();
    level->mission->call_vehicle_lost_event(vehicle);
    if (part->player->control != 2) {
        forget_vehicle_to_take_up(vehicle);
        return;
    }
    int i;
    for (i = 0; i < vehicles_to_take_up.count; i++)
        if (vehicle == vehicles_to_take_up.elements[i]) {
            ((ObjectArray *)&vehicles_to_take_up)->remove_at(i);
            break;
        }
    for (i = 0; i < resource_vehicles.count; i++)
        if (vehicle == resource_vehicles.elements[i]) {
            remove_deleting(&resource_vehicles, i);
            break;
        }
    for (i = 0; i < ordered_buildings.count; i++)
        if (ordered_buildings.elements[i].builder == vehicle
            || ordered_buildings.elements[i].builder && !(ordered_buildings.elements[i].builder->flags & 2)) {
            remove_at(&ordered_buildings, i);
            i--;
        }
}

// --- its units -----------------------------------------------------------------

// The resources in a tile (PartAi::assign_made_unit hands the function on)
extern "C" int __stdcall resources_at_tile(int unused, const int *x, const int *y)
{
    return g_resources[*y][*x];
}

BuildingPlan *BuildingPlan::construct()
{
    field_c = 0;
    return this;
}

PlayerPart *PartAi::enemy_part()
{
    if (chosen_enemy >= 0 && (features & FEATURE_AS_MANY_AS_ENEMY)) {
        Level *level = part->get_level();
        Player *enemy = g_players[chosen_enemy];
        return enemy->part_in(level_index(level));
    }
    return 0;
}

// An element let go of by its deleting destructor (its flags 0),
// and the rest moved down
template <class A>
static __forceinline void remove_by_deleting(A *array, int index)
{
    int move = array->count - (index + 1);
    ArrayElement *gone = (ArrayElement *)&array->elements[index];
    for (int count = 1; count; count--, gone++)
        gone->deleting_destructor(0);
    if (move)
        memcpy(&array->elements[index], &array->elements[index + 1], move * sizeof *array->elements);
    array->count--;
}

static __forceinline ScriptedUnit *patroller(PartAi *ai, int index)
{
    return (ScriptedUnit *)ai->mine_layers.elements[index];
}

static __forceinline int clamped(int value, int least, int most)
{
    return value < least ? least : value > most ? most : value;
}

static __forceinline void add_wanted(WantedUnitArray *array, const WantedUnit &wanted)
{
    int index = array->count;
    array->resize(index + 1);
    array->elements[index] = wanted;
}

void PartAi::plan_mine_layers()
{
    if (!(ai_flags & AI_MAY_MAKE_UNITS))
        return;
    int i;
    for (i = 0; i < mine_layers.count; i++)
        if (!(mine_layers.elements[i]->flags & 2)) {
            remove_by_deleting(&mine_layers, i);
            i--;
        }
    if (!(features_2 & FEATURE_2_MINE_LAYERS))
        return;
    int patrolling = mine_layers.count;
    int count = 0;
    for (i = 0; i < ordered_units.count; i++)
        if (ordered_units.elements[i].role == ROLE_MINE_LAYER)
            count++;
    for (i = 0; i < wanted_units.count; i++)
        if (wanted_units.elements[i].role == ROLE_MINE_LAYER)
            count++;
    if (count + patrolling < 4) {
        WantedUnit wanted;
        wanted.building_number = -1;
        wanted.role = ROLE_MINE_LAYER;
        add_wanted(&wanted_units, wanted);
    }
    for (i = 0; i < mine_layers.count; i++) {
        if (patroller(this, i)->command_in_hand.object == 0 && patroller(this, i)->command == 0) {
            UnitCommand *command = make_command(COMMAND_USER_POINT_0);
            {
                int most = patroller(this, i)->level_right();
                int least = patroller(this, i)->level_left();
                command->parameters[0] = clamped((high_byte(patroller(this, i)->position.x)) - 4
                    + next_random() % 8, least, most);
            }
            {
                int most = patroller(this, i)->level_bottom();
                int least = patroller(this, i)->level_top();
                command->parameters[1] = clamped((high_byte(patroller(this, i)->position.y)) - 4
                    + next_random() % 8, least, most);
            }
            command->parameters[2] = 0;
            patroller(this, i)->give_command(command);
            release(command);
        }
    }
}

// While 0 the enemies it chooses are players the computer doesn't play,
// and otherwise only players it does
extern "C" int g_ai_enemies_are_computers;

// The two natives' own code (src/natives_player.cpp), inline here
static __forceinline void make_diplomacy(WORD type, const char *name, PlayerPart *player,
                                         PlayerPart *other)
{
    if (player && other) {
        UnitCommand *command = make_command(type);
        command->parameters[0] = (BYTE)number_of(player);
        command->parameters[1] = (BYTE)number_of(other);
        player->carry_out_player_command(command);
        release(command);
        return;
    }
    ReportScriptError_X(name, player, SHOWN_ADDRESS(other));
}

static __forceinline int may_be_enemy(PlayerPart *part)
{
    if (g_ai_enemies_are_computers)
        return part && part->player->control == 2;
    return part && part->player->control != 2;
}

void PartAi::choose_enemy()
{
    if (chosen_enemy >= 0) {
        Level *level = part->get_level();
        Player *player = g_players[chosen_enemy];
        PlayerPart *part;
        if (!player || !(part = player->part_in(level_index(level)))
            || !(part->get_ai()->features & FEATURE_PLAYS))
            chosen_enemy = -1;
    }
    if ((features_2 & FEATURE_2_CHOOSES_ENEMY) && chosen_enemy < 0) {
        Level *level = part->get_level();
        PlayerPart *enemy = 0;
        for (int i = 0; i < 16; i++) {
            if (!g_players[i])
                continue;
            PlayerPart *part = g_players[i]->part_in(level_index(level));
            int allowed = may_be_enemy(part);
            if (part && part != this->part && allowed && (chosen_enemy < 0 || (next_random() & 1))) {
                enemy = part;
                chosen_enemy = i;
            } else if (!g_ai_enemies_are_computers && part->player->control == 2 && part != this->part
                       && (features_2 & FEATURE_2_NEUTRAL_TO_COMPUTERS)) {
                make_diplomacy(0x15a, g_set_neutral_name, this->part, part);
            }
        }
        make_diplomacy(0x159, g_set_enemy_name, part, enemy);
    }
}

int PartAi::wanted_research_centres()
{
    if (chosen_enemy >= 0 && (features & FEATURE_AS_MANY_AS_ENEMY)) {
        Level *level = part->get_level();
        Player *player = g_players[chosen_enemy];
        PlayerPart *enemy = player->part_in(level_index(level));
        if (enemy) {
            ObjectArray **list = enemy->get_ai()->part->buildings_slot();
            int count = 0;
            int i = -1;
            while (next_live_deleting(list, i))
                if ((building_at(list, i)->ai_number & 0xffff0000) == AI_RESEARCH_CENTER << 16)
                    count++;
            if (count)
                return count;
        }
    }
    return 1;
}

int PartAi::group_with_room(UnitListArray *groups, int most)
{
    int chosen = -1;
    int count = groups->count;
    int i;
    for (i = 0; i < count; i++) {
        if (!groups->elements[i])
            return -1;
        int units = groups->elements[i]->units.count;
        if ((chosen == -1 || units > 0) && units < 100000 && units < most
            && !(groups->elements[i]->native_flags & 0x10))
            chosen = i;
    }
    if (chosen >= 0)
        return chosen;
    for (i = 0; i < count; i++) {
        if (!groups->elements[i])
            return -1;
        int units = groups->elements[i]->units.count;
        if ((chosen == -1 || units > 0) && units < 100000 && units < most)
            chosen = i;
    }
    return chosen;
}

void PartAi::join_group(UnitList *group, CActive *vehicle, int index)
{
    vehicle->set_leader(group, 1);
    group->place_in_rows();
    if (index >= 0 && index < assembly_points.count) {
        UnitCommand *command = make_command(COMMAND_MOVE);
        command->parameters[0] = (BYTE)assembly_points.elements[index].x;
        command->parameters[1] = (BYTE)assembly_points.elements[index].y;
        command->parameters[2] = (BYTE)assembly_points.elements[index].z;
        group->give_command(command);
        release(command);
    }
}

void PartAi::put_in_smaller_group(UnitListArray *first, UnitListArray *second,
                                  CActive *vehicle, int most)
{
    int i = group_with_room(first, most);
    int j = group_with_room(second, most);
    if (j == -1) {
        if (i != -1)
            join_group(first->elements[i], vehicle, i);
    } else if (i == -1) {
        join_group(second->elements[j], vehicle, i);
    } else {
        UnitList *other = second->elements[j];
        UnitList *group = first->elements[i];
        if (group->units.count < other->units.count)
            join_group(group, vehicle, i);
        else
            join_group(other, vehicle, -1);
    }
}

int PartAi::add_hiding_vehicle_to_group(CActive *vehicle, UnitListArray *first,
                                        UnitListArray *second)
{
    if (((EquipmentMount *)vehicle->child(0))->equipment_kinds & 8) {
        int i;
        for (i = 0; i < first->count; i++)
            if (!first->elements[i]->hides_friends() && first->elements[i]->units.count
                && !(first->elements[i]->native_flags & 0x10)) {
                vehicle->set_leader(first->elements[i], 1);
                return 1;
            }
        for (i = 0; i < second->count; i++)
            if (!second->elements[i]->hides_friends() && second->elements[i]->units.count) {
                vehicle->set_leader(second->elements[i], 1);
                return 1;
            }
        for (i = 0; i < first->count; i++)
            if (!first->elements[i]->hides_friends()) {
                vehicle->set_leader(first->elements[i], 1);
                return 1;
            }
        for (i = 0; i < second->count; i++)
            if (!second->elements[i]->hides_friends()) {
                vehicle->set_leader(second->elements[i], 1);
                return 1;
            }
    }
    return 0;
}

int PartAi::add_radar_or_jammer_to_group(CActive *vehicle, UnitListArray *first,
                                         UnitListArray *second)
{
    if (((EquipmentMount *)vehicle->child(0))->equipment_kinds & 6) {
        int i;
        for (i = 0; i < second->count; i++)
            if (!second->elements[i]->jams_enemies() && !second->elements[i]->has_radar()
                && second->elements[i]->units.count) {
                vehicle->set_leader(second->elements[i], 1);
                return 1;
            }
        for (i = 0; i < first->count; i++)
            if (!first->elements[i]->jams_enemies() && !first->elements[i]->has_radar()
                && first->elements[i]->units.count && !(first->elements[i]->native_flags & 0x10)) {
                vehicle->set_leader(first->elements[i], 1);
                return 1;
            }
        for (i = 0; i < second->count; i++)
            if (!second->elements[i]->jams_enemies()
                && !second->elements[i]->has_radar()) {
                vehicle->set_leader(second->elements[i], 1);
                return 1;
            }
        for (i = 0; i < first->count; i++)
            if (!first->elements[i]->jams_enemies()
                && !first->elements[i]->has_radar()) {
                vehicle->set_leader(first->elements[i], 1);
                return 1;
            }
    }
    return 0;
}

int PartAi::units_in_groups(UnitListArray *groups)
{
    int units = 0;
    for (int i = 0; i < groups->count; i++)
        units += groups->elements[i]->units.count;
    return units;
}

// --- a vehicle to fight with ---------------------------------------------------------------------

extern "C" const GUID g_computer_armed_flier_script_id, g_computer_armed_vehicle_script_id,
    g_armed_flier_script_id, g_vehicle_script_ids;

// The best chassis for the role with the best the player has for its mounts:
// a flier's of its third list, a ship's of its second, an armed vehicle's only of some
int ResearchAi::choose_armed_record(int id, int role)
{
    int shields = 0;
    for (int level = 0; level < 4; level++) {
        PlayerPart *part = player->part_in(level);
        if (part)
            shields = part->get_ai()->features_2 & FEATURE_2_UNIT_SHIELDS;
    }
    ProductionRecord record;
    record.construct();
    SortedNumberArray *made = &player->get_research()->best_entries[BEST_VEHICLES];
    SortedNumberArray *parts = &player->get_research()->best_entries[BEST_WEAPONS];
    if (role == ROLE_ARMED_FLIER)
        made = &player->get_research()->best_entries[BEST_FLIERS];
    else if (role == ROLE_ARMED_SHIP)
        made = &player->get_research()->best_entries[BEST_SHIPS];
    unsigned best = 0;
    int armed = 0;                      // (the original's: kept from one to the next without mounts)
    int found = 0;
    int chance = 0;
    if (player->control == 2)
        chance = 30;
    int i = made->count - 1;
    int b = next_random() % 3 ? 1 : 2;
    for (; i >= 0; i--) {
        ProductionRecord tried;
        tried.construct();
        unsigned worth = 0;
        int chassis = made->elements[i];
        tried.product = chassis;
        ParameterValue *values = values_of(chassis);
        if (role == ROLE_ARMED_SHIP ? !value(values, 0x23)
                                    : role == ROLE_ARMED_FLIER && !value(values, 0x25)) {
            tried.destruct_called();
            continue;
        }
        unsigned kind = value(values, 0);
        if ((kind & OBJECT_MINELAYER) == OBJECT_MINELAYER
            || (kind & OBJECT_BUILDER) == OBJECT_BUILDER || (kind & OBJECT_HARVESTER) == OBJECT_HARVESTER
            || (kind & OBJECT_SUPPLY_VEHICLE) == OBJECT_SUPPLY_VEHICLE || role == ROLE_ARMED_VEHICLE
            && !value(values, 0x1f)) {
            tried.destruct_called();
            continue;
        }
        for (int slot = 0; slot < 4; slot++) {
            unsigned mask = value(values, 0x1b + slot);
            if (!mask)
                continue;
            unsigned its_worth;
            armed = 1;
            int index = choose_weapon_for_mask(mask, &its_worth, chance, b);
            if (index == -1) {
                armed = 0;
                break;
            }
            tried.places[slot].equipment = parts->elements[index];
            worth += its_worth;
            mask = value(values_of(parts->elements[index]), 16);
            if (mask) {
                index = choose_weapon_for_mask(mask, &its_worth, chance, b);
                if (index == -1) {
                    armed = 0;
                    break;
                }
                tried.places[slot].entry_in_equipment = parts->elements[index];
                worth += its_worth;
            }
        }
        worth = value(values, 14) * 100 / (100 - value(values, 16)) * (worth / 1000);
        if (shields)
            tried.shield = player->get_research()->best_shield_for(chassis);
        if (player->control == 2)
            worth = next_random() % 200 * worth / 100;
        if (armed && worth > best) {
            best = worth;
            record = tried;
            found = 1;
        }
        tried.destruct_called();
    }
    if (!found) {
        record.destruct_called();
        return -1;
    }
    if (player->control == 2) {
        if (role == ROLE_ARMED_FLIER)
            record.script_id = g_computer_armed_flier_script_id;
        else
            record.script_id = g_computer_armed_vehicle_script_id;
    } else if (role == ROLE_ARMED_FLIER)
        record.script_id = g_armed_flier_script_id;
    else
        record.script_id = g_vehicle_script_ids;
    RETURN_RECORDED
}
