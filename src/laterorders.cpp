// The records a race's player is given for later (LaterOrders,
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
extern "C" void __stdcall switch_later_record(int index, const ProductionRecord *record)
{
    ProductionRecordArray *records = &g_kept_records[index];
    int count = records->count;
    for (int i = 0; i < count; i++)
        if (are_records_alike(record, &g_kept_records[index].elements[i])) {
            if (i != -1) {
                g_kept_records[index].remove_at(i);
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
    made.destruct_called();
}

static __forceinline void destruct_records(ProductionRecordArray *records)
{
    set_vftable(records, &ProductionRecordArrayBase::vftable);
    if (records->elements) {
        destruct_elements(records->elements, records->count);
        deallocate(records->elements);
        records->elements = 0;
    }
    set_vftable(records, &ArrayRoot::vftable);
}

LaterOrders *LaterOrders::construct()
{
    records.elements = 0;
    records.count = records.room = records.grow_by = 0;
    set_vftable(&records, &ProductionRecordArray::vftable);
    set_vftable(this, &vftable);
    records_taken = 0;
    field_8 = 0;
    is_on = 0;
    race = 0;
    return this;
}

LaterOrders *LaterOrders::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct_records(&records);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

void LaterOrders::destruct()
{
    set_vftable(this, &vftable);
    destruct_records(&records);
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
int LaterOrders::read_orders(Stream *stream)
{
    read_value(stream, records_taken);
    read_value(stream, field_8);
    read_value(stream, is_on);
    read_value(stream, race);
    if (race)
        copy_records(&records, &g_kept_records[race]);
    return 1;
}

int LaterOrders::write_orders(Stream *stream)
{
    write_value(stream, records_taken);
    write_value(stream, field_8);
    write_value(stream, is_on);
    write_value(stream, race);
    return 1;
}

void LaterOrders::take_records(int race, int is_on)
{
    this->is_on = is_on;
    this->race = race;
    records_taken = 1;
    copy_records(&records, &g_kept_records[race]);
}

// Bits of the kind of game; 2: one of several
extern "C" int g_turn_flags;
extern "C" void __stdcall list_script_ids(IdArray *ids);
extern "C" int __stdcall index_of_id(const IdArray *ids, const GUID *id);
extern "C" void __stdcall set_default_script(ProductionRecord *record);

// A record of the orders' own
#define MADE_RECORD(name)                                                       \
    int name##_room[sizeof(ProductionRecord) / sizeof(int)];                    \
    ProductionRecord &name = *(ProductionRecord *)name##_room;                  \
    name.construct()

// The record ordered, if the player can make it, and out of the array
static __forceinline int order(PlayerResearch *research, ProductionRecordArray *records, int index)
{
    MADE_RECORD(made);
    int able = PlayerResearch::improve_record(research, &records->elements[index], &made);
    if (able) {
        g_interface->send_record_added(&made);
        records->remove_at(index);
    }
    made.destruct_called();
    return able;
}

// In a game of several the scripts' ids are looked at first
void LaterOrders::order_possible()
{
    PlayerResearch *research = g_interface->get_part()->player->research;
    if (g_turn_flags & TURNS_NETWORK) {
        IdArray ids;
        ids.elements = 0;
        ids.count = ids.room = ids.grow_by = 0;
        set_vftable(&ids, &IdArray::vftable);
        list_script_ids(&ids);
        int count = records.count;
        for (int i = 0; i < count; ) {
            if (index_of_id(&ids, &records.elements[i].script_id) == -1)
                set_default_script(&records.elements[i]);
            if (order(research, &records, i))
                count--;
            else
                i++;
        }
        set_vftable(&ids, &HeldArrayBase::vftable);
        if (ids.elements)
            deallocate(ids.elements);
    } else {
        int count = records.count;
        for (int i = 0; i < count; ) {
            if (order(research, &records, i))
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
    int count = entry->needed_item_count, i;
    for (i = 0; i < count; i++)
        if ((int)entry->needed_items[i] == item)
            break;
    if (i >= count)
        return 0;
    for (i = 0; i < count; i++)
        if (research->researched_items.index_of(entry->needed_items[i]) == -1)
            return 0;
    return 1;
}

// An item done: of the groups of the race that need it and can now be made,
// the records are ordered
void LaterOrders::research_done(int item)
{
    if (!is_on || !records.count)
        return;
    PlayerResearch *research = g_interface->get_part()->player->research;
    int groups = g_parameters.groups.count;
    for (int i = 0; i < groups; i++) {
        ParameterGroup *group = &g_parameters.groups.elements[(short)i];
        if (group->side != race)
            continue;
        if (group->entry_type != 1 && group->entry_type != 2 && group->entry_type != 6 && group->entry_type
            != 7)
            continue;
        if (!is_new(research, group->entries, item))
            continue;
        int count = records.count;
        for (int j = 0; j < count; ) {
            if (record_uses_entry(i << 16, group->entry_type, &records.elements[j])
                && order(research, &records, j))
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
    player_name.buffer = 0;
    player_name.init();
    memset(money_by_reason, 0, sizeof money_by_reason);
    buildings_made = 0;
    building_counts[0] = 0;
    building_counts[1] = 0;
    building_counts[2] = 0;
    shields_bought = 0;
    research_done = 0;
    vehicles_made = 0;
    vehicles_captured = 0;
    vehicles_received = 0;
    vehicles_lost = 0;
    vehicles_lost_to_capture = 0;
    vehicles_given_away = 0;
    memset(buildings_destroyed_by_player, 0, sizeof buildings_destroyed_by_player);
    memset(vehicles_destroyed_by_player, 0, sizeof vehicles_destroyed_by_player);
    memset(vehicles_by_rank, 0, sizeof vehicles_by_rank);
    player_is_shown = 0;
    picture = *(const PlayerPictureId *)&g_no_guid;
    return this;
}

extern "C" Stream *__stdcall read_part_statistics(Stream *stream, PartStatistics *record)
{
    read_many(stream, record->money_by_reason, 15);
    read_value(stream, record->buildings_made);
    read_value(stream, record->building_counts[0]);
    read_value(stream, record->building_counts[1]);
    read_value(stream, record->building_counts[2]);
    read_value(stream, record->shields_bought);
    read_value(stream, record->research_done);
    read_value(stream, record->vehicles_made);
    read_value(stream, record->vehicles_captured);
    read_value(stream, record->vehicles_received);
    read_value(stream, record->vehicles_lost);
    read_value(stream, record->vehicles_lost_to_capture);
    read_value(stream, record->vehicles_given_away);
    read_many(stream, record->buildings_destroyed_by_player, 16);
    read_many(stream, record->vehicles_destroyed_by_player, 16);
    read_many(stream, record->vehicles_by_rank, 9);
    read_value(stream, record->score);
    read_value(stream, record->buildings_destroyed);
    read_value(stream, record->vehicles_destroyed);
    read_wide_string(stream, &record->player_name);
    read_value(stream, record->player_control);
    read_value(stream, record->player_is_shown);
    read_value(stream, record->player_bit);
    read_value(stream, record->player_number);
    read_value(stream, record->race);
    read_value(stream, record->player_colour);
    read_value(stream, record->money);
    read_value(stream, record->picture);
    return stream;
}

// And written, the same way round
extern "C" Stream *__stdcall write_part_statistics(Stream *stream,
                                                   const PartStatistics *record)
{
    write_many(stream, record->money_by_reason, 15);
    write_value(stream, record->buildings_made);
    write_value(stream, record->building_counts[0]);
    write_value(stream, record->building_counts[1]);
    write_value(stream, record->building_counts[2]);
    write_value(stream, record->shields_bought);
    write_value(stream, record->research_done);
    write_value(stream, record->vehicles_made);
    write_value(stream, record->vehicles_captured);
    write_value(stream, record->vehicles_received);
    write_value(stream, record->vehicles_lost);
    write_value(stream, record->vehicles_lost_to_capture);
    write_value(stream, record->vehicles_given_away);
    write_many(stream, record->buildings_destroyed_by_player, 16);
    write_many(stream, record->vehicles_destroyed_by_player, 16);
    write_many(stream, record->vehicles_by_rank, 9);
    write_value(stream, record->score);
    write_value(stream, record->buildings_destroyed);
    write_value(stream, record->vehicles_destroyed);
    const WCHAR *name = record->player_name.chars();
    if (name) {
        int length = wcslen(name);
        write_value(stream, length);
        if (length)
            write_bytes(stream, name, length * sizeof *name);
    } else
        write_value(stream, 0);
    write_value(stream, record->player_control);
    write_value(stream, record->player_is_shown);
    write_value(stream, record->player_bit);
    write_value(stream, record->player_number);
    write_value(stream, record->race);
    write_value(stream, record->player_colour);
    write_value(stream, record->money);
    write_bytes(stream, &record->picture, sizeof record->picture);
    return stream;
}

// --- a player's research --------------------------------------------------------

extern "C" void __stdcall read_sorted_ids(Stream *stream, SortedNumberArray *ids);
extern "C" void __stdcall write_sorted_ids(Stream *stream, const SortedNumberArray *ids);

int PlayerResearch::own_read(Stream *stream)
{
    int i;
    stream->read_object((CountedObject **)&player);
    read_value(stream, race);
    STREAM_PART(researched_items, read);
    STREAM_PART(open_items, read);
    STREAM_PART(held_back_open_items, read);
    STREAM_PART(held_back_items, read);
    read_sorted_ids(stream, &building_entries);
    for (i = 0; i < 4; i++)
        read_value(stream, level_begun[i]);
    for (i = 0; i < 4; i++)
        read_sorted_ids(stream, &buildings_by_level[i]);
    for (i = 0; i < 4; i++)
        read_sorted_ids(stream, &held_back_buildings_by_level[i]);
    for (i = 0; i < 4; i++)
        read_sorted_ids(stream, &disabled_buildings_by_level[i]);
    read_sorted_ids(stream, &best_entries[0]);
    read_sorted_ids(stream, &best_entries[1]);
    read_sorted_ids(stream, &best_entries[2]);
    read_sorted_ids(stream, &best_entries[3]);
    read_sorted_ids(stream, &best_entries[4]);
    read_sorted_ids(stream, &best_entries[5]);
    read_sorted_ids(stream, &best_entries[6]);
    read_value(stream, next_record_id);
    STREAM_PART(records[0], read);
    STREAM_PART(records[1], read);
    STREAM_PART(records[2], read);
    STREAM_PART(records[3], read);
    return 1;
}

int PlayerResearch::own_write(Stream *stream)
{
    int i;
    stream->write_object((CountedObject *)player);
    write_value(stream, race);
    STREAM_PART(researched_items, write);
    STREAM_PART(open_items, write);
    STREAM_PART(held_back_open_items, write);
    STREAM_PART(held_back_items, write);
    write_sorted_ids(stream, &building_entries);
    for (i = 0; i < 4; i++)
        write_value(stream, level_begun[i]);
    for (i = 0; i < 4; i++)
        write_sorted_ids(stream, &buildings_by_level[i]);
    for (i = 0; i < 4; i++)
        write_sorted_ids(stream, &held_back_buildings_by_level[i]);
    for (i = 0; i < 4; i++)
        write_sorted_ids(stream, &disabled_buildings_by_level[i]);
    write_sorted_ids(stream, &best_entries[0]);
    write_sorted_ids(stream, &best_entries[1]);
    write_sorted_ids(stream, &best_entries[2]);
    write_sorted_ids(stream, &best_entries[3]);
    write_sorted_ids(stream, &best_entries[4]);
    write_sorted_ids(stream, &best_entries[5]);
    write_sorted_ids(stream, &best_entries[6]);
    write_value(stream, next_record_id);
    STREAM_PART(records[0], write);
    STREAM_PART(records[1], write);
    STREAM_PART(records[2], write);
    STREAM_PART(records[3], write);
    return 1;
}

static __forceinline void destruct_words(SortedNumberArray *words)
{
    set_vftable(words, &NumberArrayBase::vftable);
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
        records[i].destruct_called();
    for (i = 7; --i >= 1;)
        best_entries[i].destruct();
    destruct_words(&best_entries[0]);
    for (i = 4; --i >= 0;)
        disabled_buildings_by_level[i].destruct();
    for (i = 4; --i >= 0;)
        held_back_buildings_by_level[i].destruct();
    for (i = 4; --i >= 0;)
        destruct_words(&buildings_by_level[i]);
    destruct_words(&building_entries);
    destruct_words(&held_back_items);
    destruct_words(&held_back_open_items);
    destruct_words(&open_items);
    destruct_words(&researched_items);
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
    return item->needed_item_count == 1 && item->needed_items[0] == need && placed->index_of(need) != -1;
}

extern "C" int __stdcall are_needs_placed(const ResearchItem *item, SortedNumberArray *placed)
{
    if (!item->needed_item_count)
        return 1;
    int i;
    for (i = 0; i < item->needed_item_count; i++) {
        int need = item->needed_items[i];
        if (need == item->item_index || !is_placed_first(need, placed))
            break;
    }
    return i == item->needed_item_count;
}

// The same, where one of the needs is the item given, which isn't asked for
extern "C" int __stdcall are_other_needs_placed(const ResearchItem *item, int given,
                                                SortedNumberArray *placed)
{
    int i;
    for (i = 0; i < item->needed_item_count; i++)
        if (item->needed_items[i] == given)
            break;
    if (i >= item->needed_item_count)
        return 0;
    for (i = 0; i < item->needed_item_count; i++) {
        int need = item->needed_items[i];
        if (need != given && !is_placed_first(need, placed))
            break;
    }
    return i == item->needed_item_count;
}
