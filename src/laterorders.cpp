// The records a race's player is given for later (Class_00735100,
// src/interface.h): ordered as research makes them possible. And how the
// players' records of their days and their research are saved.
#include <windows.h>
#include <string.h>
#include "production.h"
#include "params.h"
#include "player.h"
#include "part.h"
#include "game.h"
#include "interface.h"
#include "dialog.h"
#include "research.h"
#include "serial.h"
#include "turnflags.h"

#pragma inline_depth(255)

// --- the records for later -------------------------------------------------------

// The records like one of them are taken out, or one is put in: the ids of
// its entries by their groups alone
extern "C" void __stdcall FUN_005271d0(int index, const ProductionRecord *record)
{
    ProductionRecordArray *records = &DAT_00789d54[index];
    int count = records->count;
    for (int i = 0; i < count; i++)
        if (FUN_00527460(record, &DAT_00789d54[index].elements[i])) {
            if (i != -1) {
                DAT_00789d54[index].remove_at(i);
                return;
            }
            break;
        }
    char room[sizeof(ProductionRecord)];
    ProductionRecord &made = *(ProductionRecord *)room;
    made.construct();
    made.shield = record->shield;
    made.product = record->product & 0xffff0000;
    made.record_id = -1;
    made.script_id = record->script_id;
    share(made.record_name, record->record_name);
    for (int place = 0; place < 4; place++) {
        if (record->places[place].equipment != -1)
            made.places[place].equipment = record->places[place].equipment & 0xffff0000;
        if (record->places[place].entry_in_equipment != -1)
            made.places[place].entry_in_equipment = record->places[place].entry_in_equipment & 0xffff0000;
    }
    records->add(made);
    made.FUN_004b9460();
}

static __forceinline void destruct_records(ProductionRecordArray *records)
{
    set_vftable(records, &Class_00735120::vftable);
    if (records->elements) {
        destruct_elements(records->elements, records->count);
        deallocate(records->elements);
        records->elements = 0;
    }
    set_vftable(records, &ArrayRoot::vftable);
}

Class_00735100 *Class_00735100::construct()
{
    field_14.elements = 0;
    field_14.count = field_14.room = field_14.grow_by = 0;
    set_vftable(&field_14, &ProductionRecordArray::vftable);
    set_vftable(this, &vftable);
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
    field_10 = 0;
    return this;
}

Class_00735100 *Class_00735100::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct_records(&field_14);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

void Class_00735100::destruct()
{
    set_vftable(this, &vftable);
    destruct_records(&field_14);
    set_vftable(this, &ArrayRoot::vftable);
}

// MFC's Copy
static __forceinline void copy_records(ProductionRecordArray *to, const ProductionRecordArray *from)
{
    array_set_size(to, from->count);
    ProductionRecord *next = to->elements;
    const ProductionRecord *record = from->elements;
    for (int count = from->count; count; count--)
        *next++ = *record++;
}

// The records themselves aren't saved: the race says them
int Class_00735100::FUN_00526b00(Stream *stream)
{
    read_value(stream, field_4);
    read_value(stream, field_8);
    read_value(stream, field_c);
    read_value(stream, field_10);
    if (field_10)
        copy_records(&field_14, &DAT_00789d54[field_10]);
    return 1;
}

int Class_00735100::FUN_00526e50(Stream *stream)
{
    write_value(stream, field_4);
    write_value(stream, field_8);
    write_value(stream, field_c);
    write_value(stream, field_10);
    return 1;
}

void Class_00735100::FUN_00526ec0(int race, int a)
{
    field_c = a;
    field_10 = race;
    field_4 = 1;
    copy_records(&field_14, &DAT_00789d54[race]);
}

// Bits of the kind of game; 2: one of several
extern "C" int g_turn_flags;
extern "C" void __stdcall list_object_ids(IdArray *ids);
extern "C" int __stdcall FUN_00494860(const IdArray *ids, const GUID *id);
extern "C" void __stdcall FUN_004948a0(ProductionRecord *record);

// A record of the orders' own
#define MADE_RECORD(name)                                                       \
    int name##_room[sizeof(ProductionRecord) / sizeof(int)];                    \
    ProductionRecord &name = *(ProductionRecord *)name##_room;                  \
    name.construct()

// The record ordered, if the player can make it, and out of the array
static __forceinline int order(PlayerResearch *research, ProductionRecordArray *records, int index)
{
    MADE_RECORD(made);
    int able = PlayerResearch::FUN_005277b0(research, &records->elements[index], &made);
    if (able) {
        g_interface->FUN_00491e60(&made);
        records->remove_at(index);
    }
    made.FUN_004b9460();
    return able;
}

// In a game of several the scripts' ids are looked at first
void Class_00735100::FUN_00527560()
{
    PlayerResearch *research = g_interface->get_part()->player->research;
    if (g_turn_flags & TURNS_NETWORK) {
        IdArray ids;
        ids.elements = 0;
        ids.count = ids.room = ids.grow_by = 0;
        set_vftable(&ids, &IdArray::vftable);
        list_object_ids(&ids);
        int count = field_14.count;
        for (int i = 0; i < count; ) {
            if (FUN_00494860(&ids, &field_14.elements[i].script_id) == -1)
                FUN_004948a0(&field_14.elements[i]);
            if (order(research, &field_14, i))
                count--;
            else
                i++;
        }
        set_vftable(&ids, &Class_007309f0::vftable);
        if (ids.elements)
            deallocate(ids.elements);
    } else {
        int count = field_14.count;
        for (int i = 0; i < count; ) {
            if (order(research, &field_14, i))
                count--;
            else
                i++;
        }
    }
}

// Whether the research has every item the group's first entry needs, the
// one now done among them
static __forceinline int is_new(PlayerResearch *research, ParameterEntry *entry, int item)
{
    int count = entry->field_8, i;
    for (i = 0; i < count; i++)
        if ((int)entry->field_c[i] == item)
            break;
    if (i >= count)
        return 0;
    for (i = 0; i < count; i++)
        if (research->field_c.index_of(entry->field_c[i]) == -1)
            return 0;
    return 1;
}

// An item done: of the groups of the race that need it and can now be made,
// the records are ordered
void Class_00735100::FUN_00527a80(int item)
{
    if (!field_c || !field_14.count)
        return;
    PlayerResearch *research = g_interface->get_part()->player->research;
    int groups = g_parameters.groups.count;
    for (int i = 0; i < groups; i++) {
        ParameterGroup *group = &g_parameters.groups.elements[(short)i];
        if (group->field_4 != field_10)
            continue;
        if (group->field_8 != 1 && group->field_8 != 2 && group->field_8 != 6 && group->field_8 != 7)
            continue;
        if (!is_new(research, group->entries, item))
            continue;
        int count = field_14.count;
        for (int j = 0; j < count; ) {
            if (FUN_005279e0(i << 16, group->field_8, &field_14.elements[j])
                && order(research, &field_14, j))
                count--;
            else
                j++;
        }
    }
}

// --- saved --------------------------------------------------------------------

#define STREAM_PART(part, slot)                                                 \
    if (!(&part)->slot(stream))                                                 \
        stream->status = STATUS_MISUSE

static __forceinline void read_many(Stream *stream, int *values, int count)
{
    for (int i = 0; i < count; i++)
        read_value(stream, values[i]);
}

static __forceinline void write_many(Stream *stream, const int *values, int count)
{
    for (int i = 0; i < count; i++)
        write_value(stream, values[i]);
}

PartStatistics *PartStatistics::construct()
{
    field_11c.buffer = 0;
    field_11c.init();
    memset(money_by_reason, 0, sizeof money_by_reason);
    field_3c = 0;
    field_40[0] = 0;
    field_40[1] = 0;
    field_40[2] = 0;
    field_4c = 0;
    field_50 = 0;
    field_54 = 0;
    field_58 = 0;
    field_5c = 0;
    field_60 = 0;
    field_64 = 0;
    field_68 = 0;
    memset(field_6c, 0, sizeof field_6c);
    memset(field_ac, 0, sizeof field_ac);
    memset(field_ec, 0, sizeof field_ec);
    field_124 = 0;
    field_13c = *(const Type_0046de70 *)&g_no_guid;
    return this;
}

extern "C" Stream *__stdcall read_wide_string(Stream *stream, WideText *string);

extern "C" Stream *__stdcall FUN_005267a0(Stream *stream, PartStatistics *record)
{
    read_many(stream, record->money_by_reason, 15);
    read_value(stream, record->field_3c);
    read_value(stream, record->field_40[0]);
    read_value(stream, record->field_40[1]);
    read_value(stream, record->field_40[2]);
    read_value(stream, record->field_4c);
    read_value(stream, record->field_50);
    read_value(stream, record->field_54);
    read_value(stream, record->field_58);
    read_value(stream, record->field_5c);
    read_value(stream, record->field_60);
    read_value(stream, record->field_64);
    read_value(stream, record->field_68);
    read_many(stream, record->field_6c, 16);
    read_many(stream, record->field_ac, 16);
    read_many(stream, record->field_ec, 9);
    read_value(stream, record->field_110);
    read_value(stream, record->field_114);
    read_value(stream, record->field_118);
    read_wide_string(stream, &record->field_11c);
    read_value(stream, record->field_120);
    read_value(stream, record->field_124);
    read_value(stream, record->field_128);
    read_value(stream, record->field_12c);
    read_value(stream, record->field_130);
    read_value(stream, record->field_134);
    read_value(stream, record->field_138);
    read_value(stream, record->field_13c);
    return stream;
}

extern "C" Stream *__stdcall FUN_00526460(Stream *stream,
                                          const PartStatistics *record)
{
    write_many(stream, record->money_by_reason, 15);
    write_value(stream, record->field_3c);
    write_value(stream, record->field_40[0]);
    write_value(stream, record->field_40[1]);
    write_value(stream, record->field_40[2]);
    write_value(stream, record->field_4c);
    write_value(stream, record->field_50);
    write_value(stream, record->field_54);
    write_value(stream, record->field_58);
    write_value(stream, record->field_5c);
    write_value(stream, record->field_60);
    write_value(stream, record->field_64);
    write_value(stream, record->field_68);
    write_many(stream, record->field_6c, 16);
    write_many(stream, record->field_ac, 16);
    write_many(stream, record->field_ec, 9);
    write_value(stream, record->field_110);
    write_value(stream, record->field_114);
    write_value(stream, record->field_118);
    const WCHAR *name = record->field_11c.chars();
    if (name) {
        int length = wcslen(name);
        write_value(stream, length);
        if (length)
            write_bytes(stream, name, length * sizeof *name);
    } else
        write_value(stream, 0);
    write_value(stream, record->field_120);
    write_value(stream, record->field_124);
    write_value(stream, record->field_128);
    write_value(stream, record->field_12c);
    write_value(stream, record->field_130);
    write_value(stream, record->field_134);
    write_value(stream, record->field_138);
    write_bytes(stream, &record->field_13c, sizeof record->field_13c);
    return stream;
}

// --- a player's research --------------------------------------------------------

extern "C" void __stdcall FUN_00477030(Stream *stream, SortedNumberArray *ids);
extern "C" void __stdcall FUN_00477220(Stream *stream, const SortedNumberArray *ids);

int PlayerResearch::FUN_005285e0(Stream *stream)
{
    int i;
    stream->read_object((CountedObject **)&field_4);
    read_value(stream, field_8);
    STREAM_PART(field_c, FUN_00409470);
    STREAM_PART(field_24, FUN_00409470);
    STREAM_PART(field_3c, FUN_00409470);
    STREAM_PART(field_54, FUN_00409470);
    FUN_00477030(stream, &field_6c);
    for (i = 0; i < 4; i++)
        read_value(stream, field_84[i]);
    for (i = 0; i < 4; i++)
        FUN_00477030(stream, &field_94[i]);
    for (i = 0; i < 4; i++)
        FUN_00477030(stream, &field_f4[i]);
    for (i = 0; i < 4; i++)
        FUN_00477030(stream, &field_154[i]);
    FUN_00477030(stream, &best_entries[0]);
    FUN_00477030(stream, &best_entries[1]);
    FUN_00477030(stream, &best_entries[2]);
    FUN_00477030(stream, &best_entries[3]);
    FUN_00477030(stream, &best_entries[4]);
    FUN_00477030(stream, &best_entries[5]);
    FUN_00477030(stream, &best_entries[6]);
    read_value(stream, field_25c);
    STREAM_PART(records[0], FUN_00527d10);
    STREAM_PART(records[1], FUN_00527d10);
    STREAM_PART(records[2], FUN_00527d10);
    STREAM_PART(records[3], FUN_00527d10);
    return 1;
}

int PlayerResearch::FUN_005287c0(Stream *stream)
{
    int i;
    stream->write_object((CountedObject *)field_4);
    write_value(stream, field_8);
    STREAM_PART(field_c, FUN_00409530);
    STREAM_PART(field_24, FUN_00409530);
    STREAM_PART(field_3c, FUN_00409530);
    STREAM_PART(field_54, FUN_00409530);
    FUN_00477220(stream, &field_6c);
    for (i = 0; i < 4; i++)
        write_value(stream, field_84[i]);
    for (i = 0; i < 4; i++)
        FUN_00477220(stream, &field_94[i]);
    for (i = 0; i < 4; i++)
        FUN_00477220(stream, &field_f4[i]);
    for (i = 0; i < 4; i++)
        FUN_00477220(stream, &field_154[i]);
    FUN_00477220(stream, &best_entries[0]);
    FUN_00477220(stream, &best_entries[1]);
    FUN_00477220(stream, &best_entries[2]);
    FUN_00477220(stream, &best_entries[3]);
    FUN_00477220(stream, &best_entries[4]);
    FUN_00477220(stream, &best_entries[5]);
    FUN_00477220(stream, &best_entries[6]);
    write_value(stream, field_25c);
    STREAM_PART(records[0], FUN_00527e90);
    STREAM_PART(records[1], FUN_00527e90);
    STREAM_PART(records[2], FUN_00527e90);
    STREAM_PART(records[3], FUN_00527e90);
    return 1;
}

static __forceinline void destruct_words(SortedNumberArray *words)
{
    set_vftable(words, &Class_0072b6b0::vftable);
    if (words->elements) {
        deallocate(words->elements);
        words->elements = 0;
    }
    set_vftable(words, &ArrayRoot::vftable);
}

void PlayerResearch::destruct()
{
    int i;
    set_vftable(this, &vftable);
    for (i = 4; --i >= 0;)
        records[i].FUN_0052e290();
    for (i = 7; --i >= 1;)
        best_entries[i].destruct();
    destruct_words(&best_entries[0]);
    for (i = 4; --i >= 0;)
        field_154[i].destruct();
    for (i = 4; --i >= 0;)
        field_f4[i].destruct();
    for (i = 4; --i >= 0;)
        destruct_words(&field_94[i]);
    destruct_words(&field_6c);
    destruct_words(&field_54);
    destruct_words(&field_3c);
    destruct_words(&field_24);
    destruct_words(&field_c);
    set_vftable(this, &ArrayRoot::vftable);
}

PlayerResearch *PlayerResearch::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// Whether an item can take its place in the research tree: each it needs is
// the first of its own line (it needs itself alone) and is among those
// placed (src/params.h)
static __forceinline int is_placed_first(int need, SortedNumberArray *placed)
{
    ResearchItem *item = &g_parameters.items.elements[need];
    return item->field_30 == 1 && item->field_34[0] == need && placed->index_of(need) != -1;
}

extern "C" int __stdcall LS_00516cf0(const ResearchItem *item, SortedNumberArray *placed)
{
    if (!item->field_30)
        return 1;
    int i;
    for (i = 0; i < item->field_30; i++) {
        int need = item->field_34[i];
        if (need == item->field_4 || !is_placed_first(need, placed))
            break;
    }
    return i == item->field_30;
}

// The same, where one of the needs is the item given, which isn't asked for
extern "C" int __stdcall LS_00517300(const ResearchItem *item, int given, SortedNumberArray *placed)
{
    int i;
    for (i = 0; i < item->field_30; i++)
        if (item->field_34[i] == given)
            break;
    if (i >= item->field_30)
        return 0;
    for (i = 0; i < item->field_30; i++) {
        int need = item->field_34[i];
        if (need != given && !is_placed_first(need, placed))
            break;
    }
    return i == item->field_30;
}
