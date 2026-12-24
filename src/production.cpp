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
#include "player.h"
#include "objectkind.h"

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

// The order of the sorted arrays (0x4389c0)
extern "C" int __stdcall FUN_004389c0(const int *element, int value);

// A sorted array's constructor, inline but for its base's
static __forceinline void construct(SortedNumberArray &array)
{
    array.construct(FUN_004389c0);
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
    field_c = 0;
    field_10 = 0;
    field_14 = 0;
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

ProductionRecord *ProductionRecord::FUN_004b9210(const VehicleDesign *design)
{
    init_name();
    set_vftable(this, &vftable);
    record_id = -1;
    field_c = 0;
    field_10 = 0;
    field_14 = 0;
    product = design->field_0;
    shield = design->shield;
    script_id = design->field_8;
    for (int i = 0; i < 4; i++) {
        places[i].equipment = design->places[i].field_8;
        places[i].entry_in_equipment = design->places[i].field_10;
    }
    share(record_name, design->design_name);
    return this;
}

// From a unit there is: its entry, its shield and what's in each of its
// places; with no unit, an empty one
ProductionRecord *ProductionRecord::FUN_004b92c0(CActive *unit)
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
    field_c = 0;
    field_10 = 0;
    field_14 = 0;
    product = unit->entry_id;
    shield = unit->shield_entry;
    for (int i = 0; i < 4; i++) {
        MapObject *part = (MapObject *)unit->child(i);
        if (part) {
            if ((part->class_bits() & 0x1002) == 0x1002) {
                Class_0073832c *mount = (Class_0073832c *)part;
                places[i].equipment = mount->FUN_00550f10();
                places[i].entry_in_equipment = mount->FUN_00550f50();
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

void ProductionRecord::FUN_004b9460()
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

int ProductionRecord::FUN_004b9490(Stream *stream)
{
    read(stream, record_id);
    read_entry_id(stream, &product);
    read(stream, field_c);
    read(stream, field_10);
    read(stream, field_14);
    read(stream, shield);
    read(stream, script_id);
    for (int i = 0; i < 4; i++) {
        read_entry_id(stream, &places[i].equipment);
        read_entry_id(stream, &places[i].entry_in_equipment);
    }
    read_wide_string(stream, &record_name);
    return 1;
}

int ProductionRecord::FUN_004b9550(Stream *stream)
{
    write(stream, record_id);
    write_entry_id(stream, product);
    write(stream, field_c);
    write(stream, field_10);
    write(stream, field_14);
    write(stream, shield);
    stream->write(&script_id, sizeof script_id);
    for (int i = 0; i < 4; i++) {
        write_entry_id(stream, places[i].equipment);
        write_entry_id(stream, places[i].entry_in_equipment);
    }
    write_text(stream, record_name.buffer->text);
    return 1;
}

int ProductionRecord::FUN_004b9680(const ProductionRecord *other)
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

int ProductionRecord::FUN_004b9700(const VehicleDesign *design)
{
    if (product != design->field_0)
        return 0;
    if (shield != design->shield)
        return 0;
    for (int i = 0; i < 4; i++) {
        if (places[i].equipment != design->places[i].field_8)
            return 0;
        if (places[i].entry_in_equipment != design->places[i].field_10)
            return 0;
    }
    return !memcmp(&script_id, &design->field_8, sizeof script_id);
}

ProductionRecord *ProductionRecord::FUN_004d1fd0(const ProductionRecord *other)
{
    *this = *other;
    return this;
}

VehicleDesign *VehicleDesign::construct()
{
    init_name();
    field_0 = -1;
    shield = -1;
    clear_places();
    return this;
}

// From a record: what it's built on and what's in its places, with what
// each place takes (the entry's +0x6c on) and what the equipment in it does
// (the equipment's +0x40)
VehicleDesign *VehicleDesign::FUN_004b97c0(const ProductionRecord *record)
{
    init_name();
    field_0 = record->product;
    shield = record->shield;
    field_8 = record->script_id;
    share(design_name, record->record_name);
    field_6c = 0;
    if (field_0 != -1) {
        const ParameterValue *base = values(field_0);
        for (int i = 0; i < 4; i++) {
            places[i].field_8 = record->places[i].equipment;
            places[i].field_10 = record->places[i].entry_in_equipment;
            places[i].field_0 = 0;
            places[i].field_4 = base[27 + i].word;
            if (places[i].field_4)
                places[i].field_0 |= 1;
            if (places[i].field_8 != -1) {
                places[i].field_0 |= 4;
                places[i].field_c = values(places[i].field_8)[16].word;
                if (places[i].field_c) {
                    places[i].field_0 |= 2;
                    if (places[i].field_10 != -1)
                        places[i].field_0 |= 8;
                }
            } else
                places[i].field_c = 0;
        }
    } else
        clear_places();
    return this;
}

int Class_0073832c::FUN_00550f10()
{
    if (field_68 == 2) {
        if (held(this))
            return held(this)->entry_id;
    } else if (field_70 & 1)
        return field_74;
    else if (field_70 & 2) {
        if (held(this))
            return held(this)->entry_id;
    }
    return -1;
}

int Class_0073832c::FUN_00550f50()
{
    if (field_68 == 2) {
        if (held(this) && held(held(this)))
            return held(held(this))->entry_id;
    } else if ((field_70 & 1) && (field_70 & 2))
        return field_78;
    else if (field_70 & 1) {
        if (held(this) && held(held(this)) && field_74 != -1) {
            const ParameterValue *takes = values(field_74);
            const DWORD *fits = held(held(this))->entry_values;
            if (masks_match(takes[16].word, fits[15]))
                return held(held(this))->entry_id;
        }
    } else if (field_70 & 2)
        return field_74;
    return -1;
}

// --- the arrays -------------------------------------------------------------

int ProductionRecordArray::FUN_00527d10(Stream *stream)
{
    int count = 0, grow = 0;
    read(stream, count);
    read(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all();
    for (int i = 0; i < count; i++) {
        ProductionRecord record;
        record.construct();
        ProductionRecord *it = &record;
        if (!it->FUN_004b9490(stream))
            stream->status = STATUS_MISUSE;
        add(record);
        record.FUN_004b9460();
    }
    return 1;
}

int ProductionRecordArray::FUN_00527e90(Stream *stream)
{
    write(stream, count);
    write(stream, grow_by);
    for (int i = 0; i < count; i++)
        if (!elements[i].FUN_004b9550(stream))
            stream->status = STATUS_MISUSE;
    return 1;
}

void ProductionRecordArray::FUN_00527f10(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

__forceinline void ProductionRecordArray::destruct()
{
    set_vftable(this, &Class_00735120::vftable);
    if (elements) {
        destruct_elements(elements, count);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
}

void ProductionRecordArray::FUN_0052e290()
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

int SortedNumberArray::FUN_0052e030(int value)
{
    return insert_grown(value);
}

int SortedNumberArray::FUN_0052e210(int value)
{
    int low = 0, high = count;
    while (low < high) {
        int middle = (low + high) / 2;
        if (field_14(&elements[middle], value))
            low = middle + 1;
        else
            high = middle;
    }
    if (low >= count)
        return -1;
    if (field_14(&value, elements[low]))
        return -1;
    return low;
}

// --- a player's research and production --------------------------------------

PlayerResearch *PlayerResearch::construct()
{
    int i;
    set_vftable(this, &ArrayRoot::vftable);
    ::construct(field_c);
    ::construct(field_24);
    ::construct(field_3c);
    ::construct(field_54);
    ::construct(field_6c);
    for (i = 0; i < 4; i++)
        ::construct(field_94[i]);
    for (i = 0; i < 4; i++)
        ::construct(field_f4[i]);
    for (i = 0; i < 4; i++)
        field_154[i].FUN_004381b0();
    ::construct(best_entries[0]);
    ::construct(best_entries[1]);
    ::construct(best_entries[2]);
    ::construct(best_entries[3]);
    ::construct(best_entries[4]);
    ::construct(best_entries[5]);
    ::construct(best_entries[6]);
    records[0].construct();
    records[1].construct();
    records[2].construct();
    records[3].construct();
    *(const Vftable *volatile *)this = &vftable;
    field_4 = 0;
    field_8 = 0;
    field_25c = 0;
    field_84[0] = 0;
    field_84[1] = 0;
    field_84[2] = 0;
    field_84[3] = 0;
    return this;
}

void PlayerResearch::FUN_005289b0(int level)
{
    field_84[level] = 1;
    field_94[level].copy(field_6c);
    field_f4[level].empty();
    field_154[level].empty();
}

void PlayerResearch::FUN_00528a30(int level)
{
    for (int i = 0; i < 4; i++) {
        if (level == -1 || i == level) {
            field_84[i] = 0;
            field_94[i].empty();
            field_f4[i].empty();
            field_154[i].empty();
        }
    }
}

void PlayerResearch::FUN_00529640(int item)
{
    if (field_c.index_of(item) == -1) {
        finish_item(item);
        open_group_entries(item);
    }
}

// The other player's research as this one's, if they're of a race: the
// items, the entries they give, and each level's buildings begun again
void PlayerResearch::FUN_005296d0(Player *other)
{
    if (!other || other->race != field_8)
        return;
    PlayerResearch *from = other->get_research();
    field_c.copy(from->field_c);
    field_24.copy(from->field_24);
    field_3c.copy(from->field_3c);
    field_54.copy(from->field_3c);
    field_6c.copy(from->field_6c);
    for (int i = 0; i < 4; i++) {
        if (field_84[i]) {
            field_94[i].copy(field_6c);
            field_f4[i].empty();
            field_154[i].empty();
        }
    }
    best_entries[0].copy(from->best_entries[0]);
    best_entries[1].copy(from->best_entries[1]);
    best_entries[2].copy(from->best_entries[2]);
    best_entries[3].copy(from->best_entries[3]);
    best_entries[4].copy(from->best_entries[4]);
    best_entries[5].copy(from->best_entries[5]);
    best_entries[6].set_size(from->best_entries[6].count);
    SortedNumberArray::copy_elements(best_entries[6].elements, from->best_entries[6].elements,
                                     from->best_entries[6].count);
}

void PlayerResearch::finish_item(int item)
{
    int at = field_24.index_of(item);
    if (at != -1)
        field_24.remove_at(at);
    else {
        at = field_3c.index_of(item);
        if (at != -1)
            field_3c.remove_at(at);
    }
    field_c.insert(item);
    int count = g_parameters.items.count;
    for (int i = 0; i < count; i++) {
        if (i == item)
            continue;
        ResearchItem *it = &g_parameters.items.elements[i];
        if (it->field_8 != field_8 && it->field_8 != 0)
            continue;
        int needs = it->field_30;
        int k;
        for (k = 0; k < needs; k++)
            if (it->field_34[k] == item)
                goto needed;
        continue;
needed:
        for (k = 0; k < needs; k++)
            if (field_c.index_of(it->field_34[k]) == -1)
                goto next;
        if (field_c.index_of(i) != -1)
            goto next;
        if (field_54.index_of(i) == -1)
            field_24.insert(i);
        else
            field_3c.insert(i);
next:   ;
    }
}

int PlayerResearch::FUN_0052bff0(int id)
{
    int i = find_in_group(best_entries[5], id);
    if (i != -1)
        return best_entries[5].elements[i];
    return -1;
}

int PlayerResearch::FUN_0052c060(int id)
{
    int i = find_in_group(best_entries[6], id);
    if (i != -1)
        return best_entries[6].elements[i];
    return -1;
}

int PlayerResearch::FUN_0052c0d0(int id)
{
    int i = find_in_group(best_entries[3], id);
    if (i != -1)
        return best_entries[3].elements[i];
    i = find_in_group(best_entries[4], id);
    if (i != -1)
        return best_entries[4].elements[i];
    return -1;
}

int PlayerResearch::FUN_0052c1a0(int id)
{
    int i = find_in_group(best_entries[0], id);
    if (i != -1)
        return best_entries[0].elements[i];
    i = find_in_group(best_entries[2], id);
    if (i != -1)
        return best_entries[2].elements[i];
    i = find_in_group(best_entries[1], id);
    if (i != -1)
        return best_entries[1].elements[i];
    return -1;
}

// Whether two masks go together: the same in bit 0, and one of the others
// in both
static __forceinline int fits_together(unsigned a, unsigned b)
{
    return !((a ^ b) & 1) && (a & b & ~1);
}

extern "C" int __stdcall masks_match(unsigned a, unsigned b)
{
    if ((a ^ b) & 1)
        return 0;
    return (a & b & ~1) != 0;
}

int PlayerResearch::FUN_0052c2f0(ProductionRecord *record)
{
    ProductionRecord *like = FUN_0052d190(record);
    if (like)
        return like->record_id;
    return FUN_0052ab30(record);
}

void PlayerResearch::FUN_0052c9e0(int id)
{
    int i, count;
    count = records[0].count;
    for (i = 0; i < count; i++) {
        if (records[0].elements[i].record_id == id) {
            records[3].add_called(records[0].elements[i]);
            records[0].remove_at(i);
            return;
        }
    }
    count = records[1].count;
    for (i = 0; i < count; i++) {
        if (records[1].elements[i].record_id == id) {
            records[3].add_called(records[1].elements[i]);
            records[1].remove_at(i);
            return;
        }
    }
    count = records[2].count;
    for (i = 0; i < count; i++) {
        if (records[2].elements[i].record_id == id) {
            records[3].add(records[2].elements[i]);
            records[2].remove_at(i);
            return;
        }
    }
}

ProductionRecord *PlayerResearch::FUN_0052d190(const ProductionRecord *record)
{
    int i, count;
    count = records[0].count;
    for (i = 0; i < count; i++)
        if (records[0].elements[i].FUN_004b9680(record))
            return &records[0].elements[i];
    count = records[1].count;
    for (i = 0; i < count; i++)
        if (records[1].elements[i].FUN_004b9680(record))
            return &records[1].elements[i];
    count = records[2].count;
    for (i = 0; i < count; i++)
        if (records[2].elements[i].FUN_004b9680(record))
            return &records[2].elements[i];
    return 0;
}

ProductionRecord *PlayerResearch::FUN_0052d280(const VehicleDesign *design)
{
    ProductionRecord record;
    ProductionRecord *found = FUN_0052d190(record.FUN_004b9210(design));
    record.FUN_004b9460();
    return found;
}

ProductionRecord *PlayerResearch::FUN_0052d2b0(int id)
{
    return records[0].find(id);
}

ProductionRecord *PlayerResearch::FUN_0052d300(int id)
{
    return records[1].find(id);
}

ProductionRecord *PlayerResearch::FUN_0052d350(int id)
{
    return records[2].find(id);
}

ProductionRecord *PlayerResearch::FUN_0052d3a0(int id)
{
    ProductionRecord *found = records[0].find(id);
    if (found)
        return found;
    found = records[1].find(id);
    if (found)
        return found;
    found = records[2].find(id);
    if (found)
        return found;
    return 0;
}

void PlayerResearch::FUN_0052d460(unsigned fits, NumberArray *out)
{
    if (out->count > 0)
        out->count = 0;
    int first = best_entries[3].count;
    int count = best_entries[4].count + first;
    int in_first = 1;
    int k = 0;
    for (int i = 0; i < count; i++, k++) {
        if (i == first) {
            in_first = 0;
            k = 0;
        }
        int id = in_first ? best_entries[3].elements[k] : best_entries[4].elements[k];
        if (fits_together(g_parameters.values(id)[15].word, fits))
            out->add(id);
    }
}

unsigned PlayerResearch::FUN_0052d690(int id)
{
    const ParameterValue *entry = g_parameters.values(id);
    if (entry[25].word != (unsigned)-1) {
        int i = find_in_group(best_entries[6], entry[25].word);
        if (i != -1 && best_entries[6].elements[i] != -1) {
            return min((unsigned)best_entries[6].elements[i] & 0xffff, entry[26].word);
        }
    }
    return (unsigned)-1;
}

int PlayerResearch::FUN_0052df60(int item)
{
    ResearchItem *it = &g_parameters.items.elements[item];
    for (int i = 0; i < it->field_30; i++) {
        int need = it->field_34[i];
        if (need != item && field_c.index_of(need) == -1)
            return 0;
    }
    return 1;
}

// A level's building held back or let through. Held back, its entry goes
// to field_154, and out of field_94 into field_f4 if it was there; let
// through, back the same way.
void PlayerResearch::FUN_0052d750(int level, const char *name, int enabled)
{
    int id = g_parameters.find_entry(name);
    if (id == -1)
        return;
    if (enabled) {
        int i = field_154[level].index_of(id);
        if (i != -1)
            field_154[level].remove_at(i);
        i = field_f4[level].index_of(id);
        if (i != -1) {
            field_f4[level].remove_at(i);
            field_94[level].insert(id);
        }
    } else {
        if (field_154[level].index_of(id) == -1)
            field_154[level].insert(id);
        int i = field_94[level].index_of(id);
        if (i != -1) {
            field_94[level].remove_at(i);
            field_f4[level].FUN_0052e030(id);
        }
    }
}

// A research item held back or let through: the same, with field_54 the
// ones held back, field_24 those that can be researched, field_3c those
// that could be but are held back
void PlayerResearch::FUN_0052db90(const char *name, int enabled)
{
    int item = g_parameters.FUN_004ba6b0(name);
    if (item == -1)
        return;
    if (enabled) {
        int i = field_54.index_of(item);
        if (i != -1)
            field_54.remove_at(i);
        i = field_3c.index_of(item);
        if (i != -1) {
            field_3c.remove_at(i);
            field_24.insert(item);
        }
    } else {
        if (field_54.index_of(item) == -1)
            field_54.insert(item);
        int i = field_24.index_of(item);
        if (i != -1) {
            field_24.remove_at(i);
            field_3c.FUN_0052e030(item);
        }
    }
}

// An entry of a group into an array: the first one added, a later one in the
// place of the one before it
static __forceinline void put_entry(SortedNumberArray &array, int id)
{
    int level = id & 0xffff;
    if (level) {
        int i = array.FUN_0052e210((id & 0xffff0000) - 1 + level);
        if (i != -1)
            array.elements[i] = id;
    } else
        array.FUN_0052e030(id);
}

void PlayerResearch::open_group_entries(int item)
{
    int groups = g_parameters.groups.count;
    for (int g = 0; g < groups; g++) {
        ParameterGroup *group = g_parameters.groups.at(g);
        if (group->field_4 != field_8
            && (group->field_4 != 0 || (group->field_8 != 3 && group->field_8 != 7)))
            continue;
        int entries = group->entry_count;
        for (int n = 0; n < entries; n++) {
            int id = (g << 16) + n;
            ParameterEntry *entry = &group->entries[id & 0xffff];
            int k;
            for (k = 0; k < entry->field_8; k++)
                if (entry->field_c[k] == item)
                    goto needed;
            continue;
needed:
            for (k = 0; k < entry->field_8; k++)
                if (field_c.index_of(entry->field_c[k]) == -1)
                    goto next;
            switch (group->field_8) {
            case 1: {
                int sort = group->FUN_0047b1b0(id);
                if (sort == 1) {
                    if (id & 0xffff) {
                        int i = best_entries[0].FUN_0052e210((id & 0xffff0000) - 1 + (id & 0xffff));
                        if (i != -1)
                            best_entries[0].elements[i] = id;
                    } else
                        best_entries[0].insert(id);
                    bring_designs_up_to_level(&records[0], id, 1);
                    bring_designs_up_to_level(&records[1], id, 1);
                } else if (sort == 2) {
                    if (id & 0xffff) {
                        int i = best_entries[1].FUN_0052e210((id & 0xffff0000) - 1 + (id & 0xffff));
                        if (i != -1)
                            best_entries[1].elements[i] = id;
                    } else
                        best_entries[1].insert(id);
                    bring_designs_up_to_level(&records[2], id, 1);
                } else if (sort == 3) {
                    put_entry(best_entries[2], id);
                    bring_designs_up_to_level(&records[0], id, 1);
                    bring_designs_up_to_level(&records[1], id, 1);
                }
                break;
            }
            case 2:
                put_entry(best_entries[3], id);
                bring_designs_up_to_level(&records[0], id, 2);
                bring_designs_up_to_level(&records[1], id, 2);
                bring_designs_up_to_level(&records[2], id, 2);
                break;
            case 3:
                put_entry(best_entries[5], id);
                break;
            case 4:
                replace_by_next_level(&field_6c, id);
                for (k = 0; k < 4; k++) {
                    if (!field_84[k])
                        continue;
                    if (field_154[k].FUN_0052e210(id) != -1)
                        field_f4[k].FUN_0052e030(id);
                    else
                        replace_by_next_level(&field_94[k], id);
                }
                break;
            case 6:
                put_entry(best_entries[4], id);
                bring_designs_up_to_level(&records[0], id, 6);
                bring_designs_up_to_level(&records[1], id, 6);
                bring_designs_up_to_level(&records[2], id, 6);
                break;
            case 7:
                put_entry(best_entries[6], id);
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
    field_8 = race;
    field_4 = player;
    field_c.FUN_006c5cd0(0, -1, 1);
    field_24.FUN_006c5cd0(0, -1, 1);
    field_6c.FUN_006c5cd0(0, -1, 1);
    for (i = 0; i < 4; i++)
        field_84[i] = 0;
    for (i = 0; i < 4; i++) {
        field_94[i].FUN_006c5cd0(0, -1, 1);
        field_f4[i].FUN_006c5cd0(0, -1, 1);
        field_154[i].FUN_006c5cd0(0, -1, 1);
    }
    best_entries[0].FUN_006c5cd0(0, -1, 1);
    best_entries[1].FUN_006c5cd0(0, -1, 1);
    best_entries[2].FUN_006c5cd0(0, -1, 1);
    best_entries[3].FUN_006c5cd0(0, -1, 1);
    best_entries[4].FUN_006c5cd0(0, -1, 1);
    best_entries[5].FUN_006c5cd0(0, -1, 1);
    best_entries[6].FUN_006c5cd0(0, -1, 1);
    records[0].FUN_00527f10(0, -1, 1);
    records[1].FUN_00527f10(0, -1, 1);
    records[2].FUN_00527f10(0, -1, 1);
    records[3].FUN_00527f10(0, -1, 1);
    int count = g_parameters.items.count;
    for (i = 0; i < count; i++) {
        ResearchItem *it = &g_parameters.items.elements[i];
        if ((it->field_8 != field_8 && it->field_8 != 0) || it->field_30 != 0)
            continue;
        if (field_54.index_of(i) == -1)
            field_24.insert(i);
        else
            field_3c.insert(i);
    }
    count = g_parameters.groups.count;
    for (int g = 0; g < count; g++) {
        int id = g << 16;
        ParameterGroup *group = &g_parameters.groups.elements[id >> 16];
        if (group->field_4 != field_8
            && (group->field_4 != 0 || (group->field_8 != 3 && group->field_8 != 7)))
            continue;
        if (group->entries->field_8 != 0)
            continue;
        switch (group->field_8) {
        case 1:
            switch (group->FUN_0047b1b0(id)) {
            case 1:
                best_entries[0].insert(id);
                break;
            case 2:
                best_entries[1].insert(id);
                break;
            case 3:
                best_entries[2].insert(id);
                break;
            }
            break;
        case 2:
            best_entries[3].insert(id);
            break;
        case 3:
            best_entries[5].insert(id);
            break;
        case 4:
            field_6c.FUN_0052e030(id);
            for (i = 0; i < 4; i++) {
                if (!field_84[i])
                    continue;
                if (field_154[i].FUN_0052e210(id) != -1)
                    field_f4[i].FUN_0052e030(id);
                else
                    replace_by_next_level(&field_94[i], id);
            }
            break;
        case 6:
            best_entries[4].insert(id);
            break;
        case 7:
            best_entries[6].insert(id);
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
            FUN_0052b650(&name, record);
            record->product = id;
            FUN_0052b1d0(record);
            if (name.is(record->record_name.chars())) {
                WideText made;
                share(record->record_name, *FUN_0052b650(&made, record));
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
            FUN_0052b1d0(record);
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
                        share(name, *FUN_0052b650(&old, record));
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
                FUN_0052b1d0(record);
                if (first && name.is(record->record_name.chars())) {
                    WideText made;
                    share(record->record_name, *FUN_0052b650(&made, record));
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
void __stdcall PlayerResearch::FUN_0052b1d0(ProductionRecord *record)
{
    if (!is_entry(record->product))
        return;
    const ParameterValue *entry = g_parameters.values(record->product);
    record->field_10 = entry[5].word;
    record->field_14 = entry[4].word;
    for (int i = 0; i < 4; i++) {
        if (is_entry(record->places[i].equipment)) {
            const ParameterValue *part = g_parameters.values(record->places[i].equipment);
            record->field_10 += part[5].word;
            record->field_14 += part[4].word;
        }
        if (is_entry(record->places[i].entry_in_equipment)) {
            const ParameterValue *part = g_parameters.values(record->places[i].entry_in_equipment);
            record->field_10 += part[5].word;
            record->field_14 += part[4].word;
        }
    }
    if (record->shield != -1 && entry[25].word) {
        int shield = (entry[25].word & 0xffff0000) + record->shield;
        if ((shield >> 16) < g_parameters.groups.count &&
            (shield & 0xffff) < g_parameters.groups.elements[shield >> 16].entry_count)
            record->field_14 += g_parameters.values(shield)->word;
    }
}

// What a piece of equipment does, for a player: four numbers, each -1 for
// nothing (not decompiled)
extern "C" void __stdcall FUN_00455750(const ParameterValue *values, int *a, int *b, int *c, int *d,
                                       PlayerResearch *player);

void PlayerResearch::FUN_0052b390(const ProductionRecord *record, int *a, int *b, int *c, int *d,
                                  int *e)
{
    *a = -1;
    *b = -1;
    *c = -1;
    *d = -1;
    *e = -1;
    if (record->product == -1)
        return;
    const ParameterValue *entry = g_parameters.values(record->product);
    if (MAKES_A(entry, OBJECT_MINELAYER))
        *e = entry[52].word;
    for (int i = 0; i < 4; i++) {
        int add_a, most_b, most_c, add_d;
        if (record->places[i].equipment == -1)
            continue;
        const ParameterValue *part = g_parameters.values(record->places[i].equipment);
        if (MAKES_A(part, OBJECT_WEAPON)) {
            FUN_00455750(part, &add_a, &most_b, &most_c, &add_d, this);
            if (add_a != -1)
                if (*a == -1)
                    *a = add_a;
                else
                    *a += add_a;
            if (most_b > *b)
                *b = most_b;
            if (most_c > *c)
                *c = most_c;
            if (*d == -1)
                *d = add_d;
            else
                *d += add_d;
        }
        if (record->places[i].entry_in_equipment == -1)
            continue;
        part = g_parameters.values(record->places[i].entry_in_equipment);
        if (MAKES_A(part, OBJECT_WEAPON)) {
            FUN_00455750(part, &add_a, &most_b, &most_c, &add_d, this);
            if (add_a != -1)
                if (*a == -1)
                    *a = add_a;
                else
                    *a += add_a;
            if (most_b > *b)
                *b = most_b;
            if (most_c > *c)
                *c = most_c;
            if (*d == -1)
                *d = add_d;
            else
                *d += add_d;
        }
    }
}

// Which of the lists a record goes in: bits 0 to 3 its kind (1, 2 or 4, by
// 0x47b1b0), 0x10 when it's armed (its entry's kind, or something of a
// group of type 2 in a place), else 0x20
unsigned __stdcall PlayerResearch::FUN_0052b570(const ProductionRecord *record)
{
    unsigned bits;
    if (record->product == -1)
        return 0;
    ParameterGroup *group = &g_parameters.groups.elements[record->product >> 16];
    switch (group->FUN_0047b1b0(record->product)) {
    case 3:
        bits = 4;
        break;
    case 2:
        bits = 2;
        break;
    case 1:
    default:
        bits = 1;
        break;
    }
    if ((group->entries[record->product & 0xffff].values->word & OBJECT_MINELAYER) == OBJECT_MINELAYER)
        bits |= 0x10;
    else
        bits |= 0x20;
    for (int i = 0; i < 4; i++) {
        if (record->places[i].equipment == -1)
            continue;
        if (g_parameters.groups.elements[record->places[i].equipment >> 16].field_8 == 2)
            bits = bits & 0xf | 0x10;
        else if (!(bits & 0x10))
            bits |= 0x20;
        if (record->places[i].entry_in_equipment == -1)
            continue;
        if (g_parameters.groups.elements[record->places[i].entry_in_equipment >> 16].field_8 == 2)
            bits = bits & 0xf | 0x10;
        else if (!(bits & 0x10))
            bits |= 0x20;
    }
    return bits;
}

// A text shared with a new empty one
static __forceinline void empty_text(WideText &text)
{
    WideText empty;
    empty.init();
    text.release();
    text.copy(&empty);
    empty.release();
}

// An entry's name in the player's language, by its id, or its group's short
// one: an empty text where there's none
static __forceinline void entry_name(WideText &name, int id, const char *start, int first)
{
    if ((id & 0xffff) < g_parameters.groups.elements[id >> 16].entry_count) {
        ByteText key;
        key.make(start);
        key.append(g_parameters.groups.elements[id >> 16].entries[first ? 0 : id & 0xffff].field_4);
        if (!look_up_text(&name, key.buffer->text))
            empty_text(name);
        key.release();
    } else
        empty_text(name);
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

extern "C" WideText *__stdcall FUN_0052b650(WideText *out, const ProductionRecord *record)
{
    return made_name(out, record->product, record->places[0].equipment);
}

extern "C" WideText *__stdcall FUN_0052baf0(WideText *out, const VehicleDesign *design)
{
    return made_name(out, design->field_0, design->places[0].field_8);
}

void __stdcall PlayerResearch::FUN_0052bf90(VehicleDesign *design)
{
    WideText name;
    share(design->design_name, *FUN_0052baf0(&name, design));
    name.release();
}

int PlayerResearch::FUN_0052ab30(ProductionRecord *record)
{
    if (record->record_name.buffer->length == 0) {
        WideText name;
        share(record->record_name, *FUN_0052b650(&name, record));
        name.release();
    }
    record->record_id = field_25c++;
    FUN_0052b1d0(record);
    record->field_c = FUN_0052b570(record);
    switch (record->field_c & 0xf) {
    case 2:
        records[2].insert_at_grown(0, *record);
        break;
    case 1:
    case 4:
        switch (record->field_c & 0xf0) {
        case 0x10:
            records[0].insert_at(0, *record);
            break;
        case 0x20:
            records[1].insert_at(0, *record);
            break;
        }
        break;
    }
    return record->record_id;
}

int PlayerResearch::FUN_0052c320(ProductionRecord *record)
{
    int i, list;
    list = 0x10;
    i = records[0].index_of(record->record_id);
    if (i == -1) {
        list = 0x20;
        i = records[1].index_of(record->record_id);
    }
    if (i == -1) {
        list = 2;
        i = records[2].index_of(record->record_id);
    }
    if (i == -1)
        return 1;
    record->field_c = FUN_0052b570(record);
    FUN_0052b1d0(record);
    if (record->field_c & list) {
        if (list == 2)
            records[2].elements[i] = *record;
        else if (list == 0x10)
            records[0].elements[i] = *record;
        else if (list == 0x20)
            records[1].elements[i] = *record;
        return 1;
    }
    if (list == 2)
        records[2].remove_at(i);
    else if (list == 0x10)
        records[0].remove_at(i);
    else if (list == 0x20)
        records[1].remove_at(i);
    switch (record->field_c & 0xf) {
    case 2:
        records[2].insert_at_called(0, *record);
        break;
    case 1:
    case 4:
        switch (record->field_c & 0xf0) {
        case 0x10:
            records[0].insert_at_called(0, *record);
            break;
        case 0x20:
            records[1].insert_at_called(0, *record);
            break;
        }
        break;
    }
    return 2;
}

// Moved within its list to another's place
void PlayerResearch::FUN_0052cd30(int id, int other)
{
    ProductionRecordArray *list;
    int from = records[0].index_of(id), to;
    if (from != -1) {
        list = &records[0];
        to = records[0].index_of(other);
    } else {
        from = records[1].index_of(id);
        if (from != -1) {
            list = &records[1];
            to = records[1].index_of(other);
        } else {
            from = records[2].index_of(id);
            if (from == -1)
                return;
            list = &records[2];
            to = records[2].index_of(other);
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
    record.FUN_004b9460();
}

int __stdcall PlayerResearch::FUN_005277b0(PlayerResearch *player, const ProductionRecord *from,
                                           ProductionRecord *to)
{
    ProductionRecord empty;
    *to = *empty.construct();
    empty.FUN_004b9460();
    if (from->product == -1)
        return 0;
    to->product = player->FUN_0052c1a0(from->product);
    if (to->product == -1)
        return 0;
    const ParameterValue *entry = g_parameters.values(to->product);
    int shield = -1;
    if (from->shield != -1) {
        shield = entry[25].word;
        if (shield == -1)
            return 0;
        int best = player->FUN_0052c060(shield);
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
        int part = player->FUN_0052c0d0(from->places[i].equipment);
        to->places[i].equipment = part;
        if (part == -1)
            return 0;
        if (from->places[i].entry_in_equipment != -1) {
            if (g_parameters.values(part)[16].word == 0)
                return 0;
            part = player->FUN_0052c0d0(from->places[i].entry_in_equipment);
            to->places[i].entry_in_equipment = part;
            if (part == -1)
                return 0;
        }
    }
    to->script_id = from->script_id;
    share(to->record_name, from->record_name);
    return 1;
}

extern "C" int __stdcall FUN_005279e0(int id, int type, const ProductionRecord *record)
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

extern "C" int __stdcall FUN_00527460(const ProductionRecord *a, const ProductionRecord *b)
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
        if (FUN_00527460(record, &records->elements[i]))
            return i;
    return -1;
}

extern "C" int __stdcall FUN_005273f0(int index, const ProductionRecord *record)
{
    if (index_like(&DAT_00789d54[index], record) != -1)
        return 1;
    return 0;
}

// Nothing is given at the start here, but the call is still made
void PlayerResearch::FUN_005294e0()
{
}
