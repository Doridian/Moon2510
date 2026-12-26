// The production records (ProductionRecord) and the designs they're made from
// (VehicleDesign; src/production.h), the arrays that hold them, and a
// player's research and production (PlayerResearch, src/research.h): which
// parameter entries it has, by its research items, and the records of what
// it can produce with them.
#include <windows.h>
#include <string.h>
#include "production.h"
#include "effects.h"
#include "params.h"
#include "entryname.h"
#include "player.h"
#include "objectkind.h"
#include "researchlists.h"
#ifdef PORT
#include "../port/runtime/fixes.h"
#endif

// An entry's values, by its id
static __forceinline const ParameterValue *values(int id)
{
    return g_parameters.groups.elements[id >> 16].entries[id & 0xffff].values;
}

// Whether a string is the text, inline (its operator ==)
static __forceinline int is_text(const WideText &string, const WCHAR *text)
{
    if (lstrlenW(text) != string.buffer->length)
        return 0;
    return wcscmp(string.buffer->text, text) == 0;
}

// The order of the sorted arrays (is_less)
extern "C" int __stdcall is_less(const int *element, int value);

// A sorted array's constructor, inline but for its base's
static __forceinline void construct(SortedNumberArray &array)
{
    array.construct(is_less);
    set_vftable(&array, &SortedNumberArray::vftable);
}

// What a part holds in its own first place, or 0
static __forceinline MapObject *held(MapObject *part)
{
    return (MapObject *)part->child(0);
}

ProductionRecord *ProductionRecord::construct()
{
    init_name();
    kind_flags = 0;
    build_ticks = 0;
    cost = 0;
    set_vftable(this, &vftable);
    record_id = -1;
    product = -1;
    shield = -1;
    for (int i = 0; i < 4; i++) {
        places[i].equipment = -1;
        places[i].entry_in_equipment = -1;
    }
    script_id = g_no_guid;
    return this;
}

ProductionRecord *ProductionRecord::construct_from_design(const VehicleDesign *design)
{
    init_name();
    set_vftable(this, &vftable);
    record_id = -1;
    kind_flags = 0;
    build_ticks = 0;
    cost = 0;
    product = design->chassis;
    shield = design->shield;
    script_id = design->script_id;
    for (int i = 0; i < 4; i++) {
        places[i].equipment = design->places[i].equipment;
        places[i].entry_in_equipment = design->places[i].entry_in_equipment;
    }
    share(record_name, design->design_name);
    return this;
}

// From a unit there is: its entry, its shield and what's in each of its
// places; with no unit, an empty one
ProductionRecord *ProductionRecord::construct_from_unit(CActive *unit)
{
    init_name();
    set_vftable(this, &vftable);
    if (!unit) {
        ProductionRecord empty;
        *this = *empty.construct();
        empty.destruct();
        return this;
    }
    record_id = -1;
    kind_flags = 0;
    build_ticks = 0;
    cost = 0;
    product = unit->entry_id;
    shield = unit->shield_entry;
    for (int i = 0; i < 4; i++) {
        MapObject *part = (MapObject *)unit->child(i);
        if (part) {
            if ((part->class_bits() & 0x1002) == 0x1002) {
                WeaponChange *mount = (WeaponChange *)part;
                places[i].equipment = mount->first_entry();
                places[i].entry_in_equipment = mount->second_entry();
            } else {
                places[i].equipment = part->entry_id;
                if (part->child(0))
                    places[i].entry_in_equipment = ((MapObject *)part->child(0))->entry_id;
                else
                    places[i].entry_in_equipment = -1;
            }
        } else {
            places[i].equipment = -1;
            places[i].entry_in_equipment = -1;
        }
    }
    return this;
}

void ProductionRecord::destruct_called()
{
    destruct();
}

ProductionRecord *ProductionRecord::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ProductionRecord::read(Stream *stream)
{
    ::read(stream, record_id);
    read_entry_id(stream, &product);
    ::read(stream, kind_flags);
    ::read(stream, build_ticks);
    ::read(stream, cost);
    ::read(stream, shield);
    ::read(stream, script_id);
    for (int i = 0; i < 4; i++) {
        read_entry_id(stream, &places[i].equipment);
        read_entry_id(stream, &places[i].entry_in_equipment);
    }
    read_wide_string(stream, &record_name);
    return 1;
}

int ProductionRecord::write(Stream *stream)
{
    ::write(stream, record_id);
    write_entry_id(stream, product);
    ::write(stream, kind_flags);
    ::write(stream, build_ticks);
    ::write(stream, cost);
    ::write(stream, shield);
    stream->write(&script_id, sizeof script_id);
    for (int i = 0; i < 4; i++) {
        write_entry_id(stream, places[i].equipment);
        write_entry_id(stream, places[i].entry_in_equipment);
    }
    write_text(stream, record_name.buffer->text);
    return 1;
}

int ProductionRecord::makes_the_same(const ProductionRecord *other)
{
    if (product != other->product)
        return 0;
    if (shield != other->shield)
        return 0;
    for (int i = 0; i < 4; i++) {
        if (places[i].equipment != other->places[i].equipment)
            return 0;
        if (places[i].entry_in_equipment != other->places[i].entry_in_equipment)
            return 0;
    }
    return !memcmp(&script_id, &other->script_id, sizeof script_id);
}

int ProductionRecord::makes_design(const VehicleDesign *design)
{
    if (product != design->chassis)
        return 0;
    if (shield != design->shield)
        return 0;
    for (int i = 0; i < 4; i++) {
        if (places[i].equipment != design->places[i].equipment)
            return 0;
        if (places[i].entry_in_equipment != design->places[i].entry_in_equipment)
            return 0;
    }
    return !memcmp(&script_id, &design->script_id, sizeof script_id);
}

ProductionRecord *ProductionRecord::assign_called(const ProductionRecord *other)
{
    *this = *other;
    return this;
}

VehicleDesign *VehicleDesign::construct()
{
    init_name();
    chassis = -1;
    shield = -1;
    clear_places();
    return this;
}

// From a record: what it's built on and what's in its places, with what
// each place takes and what the equipment in it does
VehicleDesign *VehicleDesign::construct_from_record(const ProductionRecord *record)
{
    init_name();
    chassis = record->product;
    shield = record->shield;
    script_id = record->script_id;
    share(design_name, record->record_name);
    field_6c = 0;
    if (chassis != -1) {
        const ParameterValue *base = values(chassis);
        for (int i = 0; i < 4; i++) {
            places[i].equipment = record->places[i].equipment;
            places[i].entry_in_equipment = record->places[i].entry_in_equipment;
            places[i].place_flags = 0;
            places[i].fitting = base[27 + i].word;
            if (places[i].fitting)
                places[i].place_flags |= 1;
            if (places[i].equipment != -1) {
                places[i].place_flags |= 4;
                places[i].fitting_in_equipment = values(places[i].equipment)[16].word;
                if (places[i].fitting_in_equipment) {
                    places[i].place_flags |= 2;
                    if (places[i].entry_in_equipment != -1)
                        places[i].place_flags |= 8;
                }
            } else
                places[i].fitting_in_equipment = 0;
        }
    } else
        clear_places();
    return this;
}

int WeaponChange::first_entry()
{
    if (change_state == 2) {
        if (held(this))
            return held(this)->entry_id;
    } else if (changed_parts & 1)
        return weapon_entry;
    else if (changed_parts & 2) {
        if (held(this))
            return held(this)->entry_id;
    }
    return -1;
}

int WeaponChange::second_entry()
{
    if (change_state == 2) {
        if (held(this) && held(held(this)))
            return held(held(this))->entry_id;
    } else if ((changed_parts & 1) && (changed_parts & 2))
        return second_weapon_entry;
    else if (changed_parts & 1) {
        if (held(this) && held(held(this)) && weapon_entry != -1) {
            const ParameterValue *takes = values(weapon_entry);
            const DWORD *fits = held(held(this))->entry_values;
            if (masks_match(takes[16].word, fits[15]))
                return held(held(this))->entry_id;
        }
    } else if (changed_parts & 2)
        return weapon_entry;
    return -1;
}

// --- the arrays -------------------------------------------------------------

int ProductionRecordArray::read(Stream *stream)
{
    int count = 0, grow = 0;
    ::read(stream, count);
    ::read(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all();
    for (int i = 0; i < count; i++) {
        ProductionRecord record;
        record.construct();
        ProductionRecord *it = &record;
        if (!it->read(stream))
            stream->status = STATUS_MISUSE;
        add(record);
        record.destruct_called();
    }
    return 1;
}

int ProductionRecordArray::write(Stream *stream)
{
    ::write(stream, count);
    ::write(stream, grow_by);
    for (int i = 0; i < count; i++)
        if (!elements[i].write(stream))
            stream->status = STATUS_MISUSE;
    return 1;
}

void ProductionRecordArray::set_size(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

__forceinline void ProductionRecordArray::destruct()
{
    set_vftable(this, &ProductionRecordArrayBase::vftable);
    if (elements) {
        destruct_elements(elements, count);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
}

void ProductionRecordArray::destruct_called()
{
    destruct();
}

ProductionRecordArray *ProductionRecordArray::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int SortedNumberArray::insert_called(int value)
{
    return insert_grown(value);
}

int SortedNumberArray::index_of_called(int value)
{
    int low = 0, high = count;
    while (low < high) {
        int middle = (low + high) / 2;
        if (is_before(&elements[middle], value))
            low = middle + 1;
        else
            high = middle;
    }
    if (low >= count)
        return -1;
    if (is_before(&value, elements[low]))
        return -1;
    return low;
}

// --- a player's research and production --------------------------------------

PlayerResearch *PlayerResearch::construct()
{
    int i;
    set_vftable(this, &ArrayRoot::vftable);
    ::construct(researched_items);
    ::construct(open_items);
    ::construct(held_back_open_items);
    ::construct(held_back_items);
    ::construct(building_entries);
    for (i = 0; i < 4; i++)
        ::construct(buildings_by_level[i]);
    for (i = 0; i < 4; i++)
        ::construct(held_back_buildings_by_level[i]);
    for (i = 0; i < 4; i++)
        disabled_buildings_by_level[i].construct_ascending();
    ::construct(best_entries[BEST_VEHICLES]);
    ::construct(best_entries[BEST_SHIPS]);
    ::construct(best_entries[BEST_FLIERS]);
    ::construct(best_entries[BEST_WEAPONS]);
    ::construct(best_entries[BEST_EQUIPMENT]);
    ::construct(best_entries[BEST_AMMUNITION]);
    ::construct(best_entries[BEST_SHIELDS]);
    records[RECORDS_ARMED].construct();
    records[RECORDS_UNARMED].construct();
    records[RECORDS_SHIPS].construct();
    records[RECORDS_GONE].construct();
    *(const Vftable *volatile *)this = &vftable;
    player = 0;
    race = 0;
    next_record_id = 0;
    level_begun[0] = 0;
    level_begun[1] = 0;
    level_begun[2] = 0;
    level_begun[3] = 0;
    return this;
}

void PlayerResearch::begin_level(int level)
{
    level_begun[level] = 1;
    buildings_by_level[level].copy(building_entries);
    held_back_buildings_by_level[level].empty();
    disabled_buildings_by_level[level].empty();
}

void PlayerResearch::end_level(int level)
{
    for (int i = 0; i < 4; i++) {
        if (level == -1 || i == level) {
            level_begun[i] = 0;
            buildings_by_level[i].empty();
            held_back_buildings_by_level[i].empty();
            disabled_buildings_by_level[i].empty();
        }
    }
}

void PlayerResearch::research_item(int item)
{
    if (researched_items.index_of(item) == -1) {
        finish_item(item);
        open_group_entries(item);
    }
}

// The other player's research as this one's, if they're of a race: the
// items, the entries they give, and each level's buildings begun again
void PlayerResearch::take_over_research(Player *other)
{
    if (!other || other->race != race)
        return;
    PlayerResearch *from = other->get_research();
    researched_items.copy(from->researched_items);
    open_items.copy(from->open_items);
    held_back_open_items.copy(from->held_back_open_items);
#ifdef PORT
    if (is_mended(MEND_HELD_RESEARCH))
        held_back_items.copy(from->held_back_items);
    else
#endif
    // The original's slip: those whose turn hasn't come yet aren't held back any more
    held_back_items.copy(from->held_back_open_items);
    building_entries.copy(from->building_entries);
    for (int i = 0; i < 4; i++) {
        if (level_begun[i]) {
            buildings_by_level[i].copy(building_entries);
            held_back_buildings_by_level[i].empty();
            disabled_buildings_by_level[i].empty();
        }
    }
    best_entries[BEST_VEHICLES].copy(from->best_entries[BEST_VEHICLES]);
    best_entries[BEST_SHIPS].copy(from->best_entries[BEST_SHIPS]);
    best_entries[BEST_FLIERS].copy(from->best_entries[BEST_FLIERS]);
    best_entries[BEST_WEAPONS].copy(from->best_entries[BEST_WEAPONS]);
    best_entries[BEST_EQUIPMENT].copy(from->best_entries[BEST_EQUIPMENT]);
    best_entries[BEST_AMMUNITION].copy(from->best_entries[BEST_AMMUNITION]);
    best_entries[BEST_SHIELDS].set_size(from->best_entries[BEST_SHIELDS].count);
    SortedNumberArray::copy_elements(best_entries[BEST_SHIELDS].elements, from->best_entries[BEST_SHIELDS].elements,
                                     from->best_entries[BEST_SHIELDS].count);
}

void PlayerResearch::finish_item(int item)
{
    int at = open_items.index_of(item);
    if (at != -1)
        open_items.remove_at(at);
    else {
        at = held_back_open_items.index_of(item);
        if (at != -1)
            held_back_open_items.remove_at(at);
    }
    researched_items.insert(item);
    int count = g_parameters.items.count;
    for (int i = 0; i < count; i++) {
        if (i == item)
            continue;
        ResearchItem *it = &g_parameters.items.elements[i];
        if (it->race != race && it->race != 0)
            continue;
        int needs = it->needed_item_count;
        int k;
        for (k = 0; k < needs; k++)
            if (it->needed_items[k] == item)
                goto needed;
        continue;
needed:
        for (k = 0; k < needs; k++)
            if (researched_items.index_of(it->needed_items[k]) == -1)
                goto next;
        if (researched_items.index_of(i) != -1)
            goto next;
        if (held_back_items.index_of(i) == -1)
            open_items.insert(i);
        else
            held_back_open_items.insert(i);
next:   ;
    }
}

int PlayerResearch::best_entry_of_group(int id)
{
    int i = find_in_group(best_entries[BEST_AMMUNITION], id);
    if (i != -1)
        return best_entries[BEST_AMMUNITION].elements[i];
    return -1;
}

int PlayerResearch::best_shield(int id)
{
    int i = find_in_group(best_entries[BEST_SHIELDS], id);
    if (i != -1)
        return best_entries[BEST_SHIELDS].elements[i];
    return -1;
}

int PlayerResearch::best_part(int id)
{
    int i = find_in_group(best_entries[BEST_WEAPONS], id);
    if (i != -1)
        return best_entries[BEST_WEAPONS].elements[i];
    i = find_in_group(best_entries[BEST_EQUIPMENT], id);
    if (i != -1)
        return best_entries[BEST_EQUIPMENT].elements[i];
    return -1;
}

int PlayerResearch::best_chassis(int id)
{
    int i = find_in_group(best_entries[BEST_VEHICLES], id);
    if (i != -1)
        return best_entries[BEST_VEHICLES].elements[i];
    i = find_in_group(best_entries[BEST_FLIERS], id);
    if (i != -1)
        return best_entries[BEST_FLIERS].elements[i];
    i = find_in_group(best_entries[BEST_SHIPS], id);
    if (i != -1)
        return best_entries[BEST_SHIPS].elements[i];
    return -1;
}

// Whether two masks go together: the same in bit 0, and one of the others
// in both
static __forceinline int fits_together(unsigned mask, unsigned other)
{
    return !((mask ^ other) & 1) && (mask & other & ~1);
}

extern "C" int __stdcall masks_match(unsigned mask, unsigned other)
{
    if ((mask ^ other) & 1)
        return 0;
    return (mask & other & ~1) != 0;
}

int PlayerResearch::add_or_find_record(ProductionRecord *record)
{
    ProductionRecord *like = record_like(record);
    if (like)
        return like->record_id;
    return add_record(record);
}

void PlayerResearch::remove_record(int id)
{
    int i, count;
    count = records[RECORDS_ARMED].count;
    for (i = 0; i < count; i++) {
        if (records[RECORDS_ARMED].elements[i].record_id == id) {
            records[RECORDS_GONE].add_called(records[RECORDS_ARMED].elements[i]);
            records[RECORDS_ARMED].remove_at(i);
            return;
        }
    }
    count = records[RECORDS_UNARMED].count;
    for (i = 0; i < count; i++) {
        if (records[RECORDS_UNARMED].elements[i].record_id == id) {
            records[RECORDS_GONE].add_called(records[RECORDS_UNARMED].elements[i]);
            records[RECORDS_UNARMED].remove_at(i);
            return;
        }
    }
    count = records[RECORDS_SHIPS].count;
    for (i = 0; i < count; i++) {
        if (records[RECORDS_SHIPS].elements[i].record_id == id) {
            records[RECORDS_GONE].add(records[RECORDS_SHIPS].elements[i]);
            records[RECORDS_SHIPS].remove_at(i);
            return;
        }
    }
}

ProductionRecord *PlayerResearch::record_like(const ProductionRecord *record)
{
    int i, count;
    count = records[RECORDS_ARMED].count;
    for (i = 0; i < count; i++)
        if (records[RECORDS_ARMED].elements[i].makes_the_same(record))
            return &records[RECORDS_ARMED].elements[i];
    count = records[RECORDS_UNARMED].count;
    for (i = 0; i < count; i++)
        if (records[RECORDS_UNARMED].elements[i].makes_the_same(record))
            return &records[RECORDS_UNARMED].elements[i];
    count = records[RECORDS_SHIPS].count;
    for (i = 0; i < count; i++)
        if (records[RECORDS_SHIPS].elements[i].makes_the_same(record))
            return &records[RECORDS_SHIPS].elements[i];
    return 0;
}

ProductionRecord *PlayerResearch::record_like_design(const VehicleDesign *design)
{
    ProductionRecord record;
    ProductionRecord *found = record_like(record.construct_from_design(design));
    record.destruct_called();
    return found;
}

ProductionRecord *PlayerResearch::find_armed_record(int id)
{
    return records[RECORDS_ARMED].find(id);
}

ProductionRecord *PlayerResearch::find_unarmed_record(int id)
{
    return records[RECORDS_UNARMED].find(id);
}

ProductionRecord *PlayerResearch::find_ship_record(int id)
{
    return records[RECORDS_SHIPS].find(id);
}

ProductionRecord *PlayerResearch::record_by_id(int id)
{
    ProductionRecord *found = records[RECORDS_ARMED].find(id);
    if (found)
        return found;
    found = records[RECORDS_UNARMED].find(id);
    if (found)
        return found;
    found = records[RECORDS_SHIPS].find(id);
    if (found)
        return found;
    return 0;
}

void PlayerResearch::list_fitting_equipment(unsigned fits, NumberArray *out)
{
    if (out->count > 0)
        out->count = 0;
    int first = best_entries[BEST_WEAPONS].count;
    int count = best_entries[BEST_EQUIPMENT].count + first;
    int in_first = 1;
    int k = 0;
    for (int i = 0; i < count; i++, k++) {
        if (i == first) {
            in_first = 0;
            k = 0;
        }
        int id = in_first ? best_entries[BEST_WEAPONS].elements[k] : best_entries[BEST_EQUIPMENT].elements[k];
        if (fits_together(g_parameters.values(id)[15].word, fits))
            out->add(id);
    }
}

unsigned PlayerResearch::best_shield_for(int id)
{
    const ParameterValue *entry = g_parameters.values(id);
    if (entry[25].word != (unsigned)-1) {
        int i = find_in_group(best_entries[BEST_SHIELDS], entry[25].word);
        if (i != -1 && best_entries[BEST_SHIELDS].elements[i] != -1) {
            return min((unsigned)best_entries[BEST_SHIELDS].elements[i] & 0xffff, entry[26].word);
        }
    }
    return (unsigned)-1;
}

int PlayerResearch::has_needed_items(int item)
{
    ResearchItem *it = &g_parameters.items.elements[item];
    for (int i = 0; i < it->needed_item_count; i++) {
        int need = it->needed_items[i];
        if (need != item && researched_items.index_of(need) == -1)
            return 0;
    }
    return 1;
}

// A level's building held back or let through. Held back, its entry goes
// to disabled_buildings_by_level, and out of buildings_by_level into held_back_buildings_by_level if it was
// there; let through, back the same way.
void PlayerResearch::enable_building(int level, const char *name, int enabled)
{
    int id = g_parameters.find_entry(name);
    if (id == -1)
        return;
    if (enabled) {
        int i = disabled_buildings_by_level[level].index_of(id);
        if (i != -1)
            disabled_buildings_by_level[level].remove_at(i);
        i = held_back_buildings_by_level[level].index_of(id);
        if (i != -1) {
            held_back_buildings_by_level[level].remove_at(i);
            buildings_by_level[level].insert(id);
        }
    } else {
        if (disabled_buildings_by_level[level].index_of(id) == -1)
            disabled_buildings_by_level[level].insert(id);
        int i = buildings_by_level[level].index_of(id);
        if (i != -1) {
            buildings_by_level[level].remove_at(i);
            held_back_buildings_by_level[level].insert_called(id);
        }
    }
}

// A research item held back or let through: the same, with held_back_items the
// ones held back, open_items those that can be researched, held_back_open_items those
// that could be but are held back
void PlayerResearch::enable_research(const char *name, int enabled)
{
    int item = g_parameters.find_item(name);
    if (item == -1)
        return;
    if (enabled) {
        int i = held_back_items.index_of(item);
        if (i != -1)
            held_back_items.remove_at(i);
        i = held_back_open_items.index_of(item);
        if (i != -1) {
            held_back_open_items.remove_at(i);
            open_items.insert(item);
        }
    } else {
        if (held_back_items.index_of(item) == -1)
            held_back_items.insert(item);
        int i = open_items.index_of(item);
        if (i != -1) {
            open_items.remove_at(i);
            held_back_open_items.insert_called(item);
        }
    }
}

// An entry of a group into an array: the first one added, a later one in the
// place of the one before it
static __forceinline void put_entry(SortedNumberArray &array, int id)
{
    int level = id & 0xffff;
    if (level) {
        int i = array.index_of_called((id & 0xffff0000) - 1 + level);
        if (i != -1)
            array.elements[i] = id;
    } else
        array.insert_called(id);
}

void PlayerResearch::open_group_entries(int item)
{
    int groups = g_parameters.groups.count;
    for (int g = 0; g < groups; g++) {
        ParameterGroup *group = g_parameters.groups.at(g);
        if (group->side != race
            && (group->side != 0 || (group->entry_type != 3 && group->entry_type != 7)))
            continue;
        int entries = group->entry_count;
        for (int n = 0; n < entries; n++) {
            int id = (g << 16) + n;
            ParameterEntry *entry = &group->entries[id & 0xffff];
            int k;
            for (k = 0; k < entry->needed_item_count; k++)
                if (entry->needed_items[k] == item)
                    goto needed;
            continue;
needed:
            for (k = 0; k < entry->needed_item_count; k++)
                if (researched_items.index_of(entry->needed_items[k]) == -1)
                    goto next;
            switch (group->entry_type) {
            case 1: {
                int sort = group->record_kind(id);
                if (sort == 1) {
                    if (id & 0xffff) {
                        int i = best_entries[BEST_VEHICLES].index_of_called((id & 0xffff0000) - 1 + (id & 0xffff));
                        if (i != -1)
                            best_entries[BEST_VEHICLES].elements[i] = id;
                    } else
                        best_entries[BEST_VEHICLES].insert(id);
                    bring_designs_up_to_level(&records[RECORDS_ARMED], id, 1);
                    bring_designs_up_to_level(&records[RECORDS_UNARMED], id, 1);
                } else if (sort == 2) {
                    if (id & 0xffff) {
                        int i = best_entries[BEST_SHIPS].index_of_called((id & 0xffff0000) - 1 + (id & 0xffff));
                        if (i != -1)
                            best_entries[BEST_SHIPS].elements[i] = id;
                    } else
                        best_entries[BEST_SHIPS].insert(id);
                    bring_designs_up_to_level(&records[RECORDS_SHIPS], id, 1);
                } else if (sort == 3) {
                    put_entry(best_entries[BEST_FLIERS], id);
                    bring_designs_up_to_level(&records[RECORDS_ARMED], id, 1);
                    bring_designs_up_to_level(&records[RECORDS_UNARMED], id, 1);
                }
                break;
            }
            case 2:
                put_entry(best_entries[BEST_WEAPONS], id);
                bring_designs_up_to_level(&records[RECORDS_ARMED], id, 2);
                bring_designs_up_to_level(&records[RECORDS_UNARMED], id, 2);
                bring_designs_up_to_level(&records[RECORDS_SHIPS], id, 2);
                break;
            case 3:
                put_entry(best_entries[BEST_AMMUNITION], id);
                break;
            case 4:
                replace_by_next_level(&building_entries, id);
                for (k = 0; k < 4; k++) {
                    if (!level_begun[k])
                        continue;
                    if (disabled_buildings_by_level[k].index_of_called(id) != -1)
                        held_back_buildings_by_level[k].insert_called(id);
                    else
                        replace_by_next_level(&buildings_by_level[k], id);
                }
                break;
            case 6:
                put_entry(best_entries[BEST_EQUIPMENT], id);
                bring_designs_up_to_level(&records[RECORDS_ARMED], id, 6);
                bring_designs_up_to_level(&records[RECORDS_UNARMED], id, 6);
                bring_designs_up_to_level(&records[RECORDS_SHIPS], id, 6);
                break;
            case 7:
                put_entry(best_entries[BEST_SHIELDS], id);
                break;
            }
next:       ;
        }
    }
}

// What there is without research: the items that need none, the first
// entries of the groups that need none
void PlayerResearch::start_research(Player *player, int race)
{
    int i;
    this->race = race;
    this->player = player;
    researched_items.set_size_called(0, -1, 1);
    open_items.set_size_called(0, -1, 1);
    building_entries.set_size_called(0, -1, 1);
    for (i = 0; i < 4; i++)
        level_begun[i] = 0;
    for (i = 0; i < 4; i++) {
        buildings_by_level[i].set_size_called(0, -1, 1);
        held_back_buildings_by_level[i].set_size_called(0, -1, 1);
        disabled_buildings_by_level[i].set_size_called(0, -1, 1);
    }
    best_entries[BEST_VEHICLES].set_size_called(0, -1, 1);
    best_entries[BEST_SHIPS].set_size_called(0, -1, 1);
    best_entries[BEST_FLIERS].set_size_called(0, -1, 1);
    best_entries[BEST_WEAPONS].set_size_called(0, -1, 1);
    best_entries[BEST_EQUIPMENT].set_size_called(0, -1, 1);
    best_entries[BEST_AMMUNITION].set_size_called(0, -1, 1);
    best_entries[BEST_SHIELDS].set_size_called(0, -1, 1);
    records[RECORDS_ARMED].set_size(0, -1, 1);
    records[RECORDS_UNARMED].set_size(0, -1, 1);
    records[RECORDS_SHIPS].set_size(0, -1, 1);
    records[RECORDS_GONE].set_size(0, -1, 1);
    int count = g_parameters.items.count;
    for (i = 0; i < count; i++) {
        ResearchItem *it = &g_parameters.items.elements[i];
        if ((it->race != this->race && it->race != 0) || it->needed_item_count != 0)
            continue;
        if (held_back_items.index_of(i) == -1)
            open_items.insert(i);
        else
            held_back_open_items.insert(i);
    }
    count = g_parameters.groups.count;
    for (int g = 0; g < count; g++) {
        int id = g << 16;
        ParameterGroup *group = &g_parameters.groups.elements[id >> 16];
        if (group->side != this->race
            && (group->side != 0 || (group->entry_type != 3 && group->entry_type != 7)))
            continue;
        if (group->entries->needed_item_count != 0)
            continue;
        switch (group->entry_type) {
        case 1:
            switch (group->record_kind(id)) {
            case 1:
                best_entries[BEST_VEHICLES].insert(id);
                break;
            case 2:
                best_entries[BEST_SHIPS].insert(id);
                break;
            case 3:
                best_entries[BEST_FLIERS].insert(id);
                break;
            }
            break;
        case 2:
            best_entries[BEST_WEAPONS].insert(id);
            break;
        case 3:
            best_entries[BEST_AMMUNITION].insert(id);
            break;
        case 4:
            building_entries.insert_called(id);
            for (i = 0; i < 4; i++) {
                if (!level_begun[i])
                    continue;
                if (disabled_buildings_by_level[i].index_of_called(id) != -1)
                    held_back_buildings_by_level[i].insert_called(id);
                else
                    replace_by_next_level(&buildings_by_level[i], id);
            }
            break;
        case 6:
            best_entries[BEST_EQUIPMENT].insert(id);
            break;
        case 7:
            best_entries[BEST_SHIELDS].insert(id);
            break;
        }
    }
}

void PlayerResearch::bring_designs_up_to_level(ProductionRecordArray *records, unsigned id, int kind)
{
    int level = id & 0xffff;
    if (!level)
        return;
    unsigned group = id & 0xffff0000;
    int count = records->count;
    for (int n = 0; n < count; n++) {
        ProductionRecord *record = &records->elements[n];
        if (kind == 1) {
            if ((record->product & 0xffff0000) != group)
                continue;
            WideText name;
            name_of_record(&name, record);
            record->product = id;
            add_up_costs(record);
            if (name.is(record->record_name.chars())) {
                WideText made;
                share(record->record_name, *name_of_record(&made, record));
                made.release();
            }
            name.release();
        } else if (kind == 7) {
            const ParameterValue *entry = g_parameters.values(record->product);
            if ((entry[0x64 / 4].word & 0xffff0000) != group)
                continue;
            int most = entry[0x68 / 4].word;
            if (level < most)
                record->shield = level;
            else
                record->shield = most;
            add_up_costs(record);
        } else {
            WideText name;
            int changed = 0;
            int first = 0;
            name.init();
            for (int i = 0; i < 4; i++) {
                if ((record->places[i].equipment & 0xffff0000) == group) {
                    // The first place's is in the name
                    if (i == 0) {
                        WideText old;
                        first = 1;
                        share(name, *name_of_record(&old, record));
                        old.release();
                    }
                    record->places[i].equipment = id;
                    changed = 1;
                }
                if ((record->places[i].entry_in_equipment & 0xffff0000) == group) {
                    record->places[i].entry_in_equipment = id;
                    changed = 1;
                }
            }
            if (changed) {
                add_up_costs(record);
                if (first && name.is(record->record_name.chars())) {
                    WideText made;
                    share(record->record_name, *name_of_record(&made, record));
                    made.release();
                }
            }
            name.release();
        }
    }
}

void __stdcall PlayerResearch::replace_by_next_level(SortedNumberArray *array, unsigned id)
{
    unsigned level = id & 0xffff;
    if (level != 0) {
        int before = (id & 0xffff0000) - 1 + level;
        int i = array->index_of(before);
        if (i != -1)
            array->elements[i] = id;
    } else
        array->insert_grown(id);
}

// --- the records' sums --------------------------------------------------------

// Whether an id is an entry's: its group, and it in the group
static __forceinline int is_entry(int id)
{
    return id != -1 && (id >> 16) < g_parameters.groups.count &&
        (id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count;
}

// Values 4 and 5 of its entry and of everything in its places added up, and
// value 0 of its shield's
void __stdcall PlayerResearch::add_up_costs(ProductionRecord *record)
{
    if (!is_entry(record->product))
        return;
    const ParameterValue *entry = g_parameters.values(record->product);
    record->build_ticks = entry[5].word;
    record->cost = entry[4].word;
    for (int i = 0; i < 4; i++) {
        if (is_entry(record->places[i].equipment)) {
            const ParameterValue *part = g_parameters.values(record->places[i].equipment);
            record->build_ticks += part[5].word;
            record->cost += part[4].word;
        }
        if (is_entry(record->places[i].entry_in_equipment)) {
            const ParameterValue *part = g_parameters.values(record->places[i].entry_in_equipment);
            record->build_ticks += part[5].word;
            record->cost += part[4].word;
        }
    }
    if (record->shield != -1 && entry[25].word) {
        int shield = (entry[25].word & 0xffff0000) + record->shield;
        if ((shield >> 16) < g_parameters.groups.count &&
            (shield & 0xffff) < g_parameters.groups.elements[shield >> 16].entry_count)
            record->cost += g_parameters.values(shield)->word;
    }
}

// What a piece of equipment does, for a player: four numbers, each -1 for
// nothing (not decompiled)
extern "C" void __stdcall weapon_values_with_best(const ParameterValue *values, int *a, int *b, int *c,
                                                  int *d,
                                                  PlayerResearch *player);

void PlayerResearch::get_record_weapon_values(const ProductionRecord *record, int *hits, int *distance,
                                              int *flying,
                                              int *ammunition, int *mines)
{
    *hits = -1;
    *distance = -1;
    *flying = -1;
    *ammunition = -1;
    *mines = -1;
    if (record->product == -1)
        return;
    const ParameterValue *entry = g_parameters.values(record->product);
    if (MAKES_A(entry, OBJECT_MINELAYER))
        *mines = entry[52].word;
    for (int i = 0; i < 4; i++) {
        int add_a, most_b, most_c, add_d;
        if (record->places[i].equipment == -1)
            continue;
        const ParameterValue *part = g_parameters.values(record->places[i].equipment);
        if (MAKES_A(part, OBJECT_WEAPON)) {
            weapon_values_with_best(part, &add_a, &most_b, &most_c, &add_d, this);
            if (add_a != -1)
                if (*hits == -1)
                    *hits = add_a;
                else
                    *hits += add_a;
            if (most_b > *distance)
                *distance = most_b;
            if (most_c > *flying)
                *flying = most_c;
            if (*ammunition == -1)
                *ammunition = add_d;
            else
                *ammunition += add_d;
        }
        if (record->places[i].entry_in_equipment == -1)
            continue;
        part = g_parameters.values(record->places[i].entry_in_equipment);
        if (MAKES_A(part, OBJECT_WEAPON)) {
            weapon_values_with_best(part, &add_a, &most_b, &most_c, &add_d, this);
            if (add_a != -1)
                if (*hits == -1)
                    *hits = add_a;
                else
                    *hits += add_a;
            if (most_b > *distance)
                *distance = most_b;
            if (most_c > *flying)
                *flying = most_c;
            if (*ammunition == -1)
                *ammunition = add_d;
            else
                *ammunition += add_d;
        }
    }
}

// Which of the lists a record goes in: bits 0 to 3 its kind (1, 2 or 4, by
// ParameterGroup::record_kind), 0x10 when it's armed (its entry's kind, or something of a
// group of type 2 in a place), else 0x20
unsigned __stdcall PlayerResearch::list_flags_of_record(const ProductionRecord *record)
{
    unsigned bits;
    if (record->product == -1)
        return 0;
    ParameterGroup *group = &g_parameters.groups.elements[record->product >> 16];
    switch (group->record_kind(record->product)) {
    case 3:
        bits = RECORD_FLIER;
        break;
    case 2:
        bits = RECORD_SHIP;
        break;
    case 1:
    default:
        bits = RECORD_VEHICLE;
        break;
    }
    if ((group->entries[record->product & 0xffff].values->word & OBJECT_MINELAYER) == OBJECT_MINELAYER)
        bits |= RECORD_ARMED;
    else
        bits |= RECORD_UNARMED;
    for (int i = 0; i < 4; i++) {
        if (record->places[i].equipment == -1)
            continue;
        if (g_parameters.groups.elements[record->places[i].equipment >> 16].entry_type == 2)
            bits = bits & 0xf | RECORD_ARMED;
        else if (!(bits & RECORD_ARMED))
            bits |= RECORD_UNARMED;
        if (record->places[i].entry_in_equipment == -1)
            continue;
        if (g_parameters.groups.elements[record->places[i].entry_in_equipment >> 16].entry_type == 2)
            bits = bits & 0xf | RECORD_ARMED;
        else if (!(bits & RECORD_ARMED))
            bits |= RECORD_UNARMED;
    }
    return bits;
}

// What the two below do: the name of what's made, and the short one of what
// it has in its first place
static __forceinline WideText *made_name(WideText *out, int id, int part)
{
    WideText name;
    name.init();
    if (id != -1) {
        entry_name(name, id, "translate", 0);
        if (part != -1) {
            WideText other;
            other.init();
            entry_name(other, part, "translateShort", 1);
            if (other.buffer->length != 0) {
                name.append(L' ');
                name.append(other.chars());
            }
            other.release();
        }
    }
    return name.give(out);
}

extern "C" WideText *__stdcall name_of_record(WideText *out, const ProductionRecord *record)
{
    return made_name(out, record->product, record->places[0].equipment);
}

extern "C" WideText *__stdcall name_of_design(WideText *out, const VehicleDesign *design)
{
    return made_name(out, design->chassis, design->places[0].equipment);
}

void __stdcall PlayerResearch::make_design_name(VehicleDesign *design)
{
    WideText name;
    share(design->design_name, *name_of_design(&name, design));
    name.release();
}

int PlayerResearch::add_record(ProductionRecord *record)
{
    if (record->record_name.buffer->length == 0) {
        WideText name;
        share(record->record_name, *name_of_record(&name, record));
        name.release();
    }
    record->record_id = next_record_id++;
    add_up_costs(record);
    record->kind_flags = list_flags_of_record(record);
    switch (record->kind_flags & 0xf) {
    case RECORD_SHIP:
        records[RECORDS_SHIPS].insert_at_grown(0, *record);
        break;
    case RECORD_VEHICLE:
    case RECORD_FLIER:
        switch (record->kind_flags & 0xf0) {
        case RECORD_ARMED:
            records[RECORDS_ARMED].insert_at(0, *record);
            break;
        case RECORD_UNARMED:
            records[RECORDS_UNARMED].insert_at(0, *record);
            break;
        }
        break;
    }
    return record->record_id;
}

int PlayerResearch::change_record(ProductionRecord *record)
{
    int i, list;
    list = RECORD_ARMED;
    i = records[RECORDS_ARMED].index_of(record->record_id);
    if (i == -1) {
        list = RECORD_UNARMED;
        i = records[RECORDS_UNARMED].index_of(record->record_id);
    }
    if (i == -1) {
        list = RECORD_SHIP;
        i = records[RECORDS_SHIPS].index_of(record->record_id);
    }
    if (i == -1)
        return 1;
    record->kind_flags = list_flags_of_record(record);
    add_up_costs(record);
    if (record->kind_flags & list) {
        if (list == RECORD_SHIP)
            records[RECORDS_SHIPS].elements[i] = *record;
        else if (list == RECORD_ARMED)
            records[RECORDS_ARMED].elements[i] = *record;
        else if (list == RECORD_UNARMED)
            records[RECORDS_UNARMED].elements[i] = *record;
        return 1;
    }
    if (list == RECORD_SHIP)
        records[RECORDS_SHIPS].remove_at(i);
    else if (list == RECORD_ARMED)
        records[RECORDS_ARMED].remove_at(i);
    else if (list == RECORD_UNARMED)
        records[RECORDS_UNARMED].remove_at(i);
    switch (record->kind_flags & 0xf) {
    case RECORD_SHIP:
        records[RECORDS_SHIPS].insert_at_called(0, *record);
        break;
    case RECORD_VEHICLE:
    case RECORD_FLIER:
        switch (record->kind_flags & 0xf0) {
        case RECORD_ARMED:
            records[RECORDS_ARMED].insert_at_called(0, *record);
            break;
        case RECORD_UNARMED:
            records[RECORDS_UNARMED].insert_at_called(0, *record);
            break;
        }
        break;
    }
    return 2;
}

// Moved within its list to another's place
void PlayerResearch::move_record(int id, int other)
{
    ProductionRecordArray *list;
    int from = records[RECORDS_ARMED].index_of(id), to;
    if (from != -1) {
        list = &records[RECORDS_ARMED];
        to = records[RECORDS_ARMED].index_of(other);
    } else {
        from = records[RECORDS_UNARMED].index_of(id);
        if (from != -1) {
            list = &records[RECORDS_UNARMED];
            to = records[RECORDS_UNARMED].index_of(other);
        } else {
            from = records[RECORDS_SHIPS].index_of(id);
            if (from == -1)
                return;
            list = &records[RECORDS_SHIPS];
            to = records[RECORDS_SHIPS].index_of(other);
        }
    }
    if (to == -1)
        return;
    ProductionRecord record;
    record.copy_construct(list->elements[from]);
    list->remove_at(from);
    if (from > to)
        list->insert_at(to + 1, record);
    else
        list->insert_at_called(to, record);
    record.destruct_called();
}

int __stdcall PlayerResearch::improve_record(PlayerResearch *player, const ProductionRecord *from,
                                             ProductionRecord *to)
{
    ProductionRecord empty;
    *to = *empty.construct();
    empty.destruct_called();
    if (from->product == -1)
        return 0;
    to->product = player->best_chassis(from->product);
    if (to->product == -1)
        return 0;
    const ParameterValue *entry = g_parameters.values(to->product);
    int shield = -1;
    if (from->shield != -1) {
        shield = entry[25].word;
        if (shield == -1)
            return 0;
        int best = player->best_shield(shield);
        if (best == -1)
            return 0;
        shield = from->shield;
        if ((best & 0xffff) < shield)
            return 0;
    }
    to->shield = shield;
    for (int i = 0; i < 4; i++) {
        if (from->places[i].equipment == -1)
            continue;
        if (entry[27 + i].word == 0)
            return 0;
        int part = player->best_part(from->places[i].equipment);
        to->places[i].equipment = part;
        if (part == -1)
            return 0;
        if (from->places[i].entry_in_equipment != -1) {
            if (g_parameters.values(part)[16].word == 0)
                return 0;
            part = player->best_part(from->places[i].entry_in_equipment);
            to->places[i].entry_in_equipment = part;
            if (part == -1)
                return 0;
        }
    }
    to->script_id = from->script_id;
    share(to->record_name, from->record_name);
    return 1;
}

extern "C" int __stdcall record_uses_entry(int id, int type, const ProductionRecord *record)
{
    if (type == 1)
        return record->product == id;
    if (type == 2 || type == 6) {
        for (int i = 0; i < 4; i++)
            if (record->places[i].equipment == id || record->places[i].entry_in_equipment == id)
                return 1;
        return 0;
    }
    if (record->product != -1 && record->shield != -1)
        return g_parameters.values(record->product)[25].word == (unsigned)id;
    return 0;
}

extern "C" int __stdcall are_records_alike(const ProductionRecord *a, const ProductionRecord *b)
{
    if ((a->product ^ b->product) & 0xffff0000)
        return 0;
    for (int i = 0; i < 4; i++)
        if (((a->places[i].equipment ^ b->places[i].equipment) & 0xffff0000) ||
            ((b->places[i].entry_in_equipment ^ a->places[i].entry_in_equipment) & 0xffff0000))
            return 0;
    if (a->shield != b->shield)
        return 0;
    if (memcmp(&a->script_id, &b->script_id, sizeof a->script_id))
        return 0;
    if (!is_text(a->record_name, b->record_name.buffer->text))
        return 0;
    return 1;
}

// The index of the array's record like this one, or -1
static __forceinline int index_like(ProductionRecordArray *records, const ProductionRecord *record)
{
    int count = records->count;
    for (int i = 0; i < count; i++)
        if (are_records_alike(record, &records->elements[i]))
            return i;
    return -1;
}

extern "C" int __stdcall is_record_kept(int index, const ProductionRecord *record)
{
    if (index_like(&g_kept_records[index], record) != -1)
        return 1;
    return 0;
}

// Nothing is given at the start here, but the call is still made
void PlayerResearch::FUN_00479fc0()
{
}
