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

#pragma inline_depth(255)

// --- the records for later -------------------------------------------------------

// The records like one of them are taken out, or one is put in: the ids of
// its entries by their groups alone
extern "C" void __stdcall FUN_005271d0(int index, const Class_00732cc0 *record)
{
    Class_00735110 *records = &DAT_00789d54[index];
    int count = records->field_8;
    for (int i = 0; i < count; i++)
        if (FUN_00527460(record, &DAT_00789d54[index].field_4[i])) {
            if (i != -1) {
                DAT_00789d54[index].remove_at(i);
                return;
            }
            break;
        }
    char room[sizeof(Class_00732cc0)];
    Class_00732cc0 &made = *(Class_00732cc0 *)room;
    made.FUN_004b9140();
    made.field_18 = record->field_18;
    made.field_8 = record->field_8 & 0xffff0000;
    made.field_4 = -1;
    made.field_1c = record->field_1c;
    share(made.field_4c, record->field_4c);
    for (int place = 0; place < 4; place++) {
        if (record->field_2c[place].field_0 != -1)
            made.field_2c[place].field_0 = record->field_2c[place].field_0 & 0xffff0000;
        if (record->field_2c[place].field_4 != -1)
            made.field_2c[place].field_4 = record->field_2c[place].field_4 & 0xffff0000;
    }
    records->add(made);
    made.FUN_004b9460();
}

static __forceinline void destruct_records(Class_00735110 *records)
{
    set_vftable(records, &Class_00735120::vftable);
    if (records->field_4) {
        destruct_elements(records->field_4, records->field_8);
        FUN_0071e2bc(records->field_4);
        records->field_4 = 0;
    }
    set_vftable(records, &Class_0072b394::vftable);
}

Class_00735100 *Class_00735100::FUN_005269f0()
{
    field_14.field_4 = 0;
    field_14.field_8 = field_14.field_c = field_14.field_10 = 0;
    set_vftable(&field_14, &Class_00735110::vftable);
    set_vftable(this, &vftable);
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
    field_10 = 0;
    return this;
}

Class_00735100 *Class_00735100::FUN_00526a20(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct_records(&field_14);
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_00735100::FUN_00526aa0()
{
    set_vftable(this, &vftable);
    destruct_records(&field_14);
    set_vftable(this, &Class_0072b394::vftable);
}

// MFC's Copy
static __forceinline void copy_records(Class_00735110 *to, const Class_00735110 *from)
{
    array_set_size(to, from->field_8);
    Class_00732cc0 *next = to->field_4;
    const Class_00732cc0 *record = from->field_4;
    for (int count = from->field_8; count; count--)
        *next++ = *record++;
}

// The records themselves aren't saved: the race says them
int Class_00735100::FUN_00526b00(Class_0073d078 *stream)
{
    read_value(stream, field_4);
    read_value(stream, field_8);
    read_value(stream, field_c);
    read_value(stream, field_10);
    if (field_10)
        copy_records(&field_14, &DAT_00789d54[field_10]);
    return 1;
}

int Class_00735100::FUN_00526e50(Class_0073d078 *stream)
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
extern "C" int DAT_00a3ea10;
extern "C" void __stdcall FUN_00475e30(Class_007309d0 *ids);
extern "C" int __stdcall FUN_00494860(const Class_007309d0 *ids, const GUID *id);
extern "C" void __stdcall FUN_004948a0(Class_00732cc0 *record);

// A record of the orders' own
#define MADE_RECORD(name)                                                       \
    int name##_room[sizeof(Class_00732cc0) / sizeof(int)];                      \
    Class_00732cc0 &name = *(Class_00732cc0 *)name##_room;                      \
    name.FUN_004b9140()

// The record ordered, if the player can make it, and out of the array
static __forceinline int order(Class_00735134 *research, Class_00735110 *records, int index)
{
    MADE_RECORD(made);
    int able = Class_00735134::FUN_005277b0(research, &records->field_4[index], &made);
    if (able) {
        DAT_00767a68->FUN_00491e60(&made);
        records->remove_at(index);
    }
    made.FUN_004b9460();
    return able;
}

// In a game of several the scripts' ids are looked at first
void Class_00735100::FUN_00527560()
{
    Class_00735134 *research = DAT_00767a68->FUN_0047e0a0()->field_8->field_58;
    if (DAT_00a3ea10 & 4) {
        Class_007309d0 ids;
        ids.field_4 = 0;
        ids.field_8 = ids.field_c = ids.field_10 = 0;
        set_vftable(&ids, &Class_007309d0::vftable);
        FUN_00475e30(&ids);
        int count = field_14.field_8;
        for (int i = 0; i < count; ) {
            if (FUN_00494860(&ids, &field_14.field_4[i].field_1c) == -1)
                FUN_004948a0(&field_14.field_4[i]);
            if (order(research, &field_14, i))
                count--;
            else
                i++;
        }
        set_vftable(&ids, &Class_007309f0::vftable);
        if (ids.field_4)
            FUN_0071e2bc(ids.field_4);
    } else {
        int count = field_14.field_8;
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
static __forceinline int is_new(Class_00735134 *research, Class_00738318 *entry, int item)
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
    if (!field_c || !field_14.field_8)
        return;
    Class_00735134 *research = DAT_00767a68->FUN_0047e0a0()->field_8->field_58;
    int groups = DAT_00767ac0.field_4.field_8;
    for (int i = 0; i < groups; i++) {
        Class_00730f78 *group = &DAT_00767ac0.field_4.field_4[(short)i];
        if (group->field_4 != field_10)
            continue;
        if (group->field_8 != 1 && group->field_8 != 2 && group->field_8 != 6 && group->field_8 != 7)
            continue;
        if (!is_new(research, group->field_10, item))
            continue;
        int count = field_14.field_8;
        for (int j = 0; j < count; ) {
            if (FUN_005279e0(i << 16, group->field_8, &field_14.field_4[j])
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
        stream->field_8 = STATUS_MISUSE

static __forceinline void read_many(Class_0073d078 *stream, int *values, int count)
{
    for (int i = 0; i < count; i++)
        read_value(stream, values[i]);
}

static __forceinline void write_many(Class_0073d078 *stream, const int *values, int count)
{
    for (int i = 0; i < count; i++)
        write_value(stream, values[i]);
}

Type_004c93a0 *Type_004c93a0::FUN_005263c0()
{
    field_11c.field_0 = 0;
    field_11c.init();
    memset(field_0, 0, sizeof field_0);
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
    field_13c = *(const Type_0046de70 *)&DAT_0073ded8;
    return this;
}

extern "C" Class_0073d078 *__stdcall LS_00716a40(Class_0073d078 *stream, LSType_00715ff0 *string);

extern "C" Class_0073d078 *__stdcall FUN_005267a0(Class_0073d078 *stream, Type_004c93a0 *record)
{
    read_many(stream, record->field_0, 15);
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
    LS_00716a40(stream, &record->field_11c);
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

extern "C" Class_0073d078 *__stdcall FUN_00526460(Class_0073d078 *stream,
                                                  const Type_004c93a0 *record)
{
    write_many(stream, record->field_0, 15);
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

extern "C" void __stdcall FUN_00477030(Class_0073d078 *stream, Class_0072cd70 *ids);
extern "C" void __stdcall FUN_00477220(Class_0073d078 *stream, const Class_0072cd70 *ids);

int Class_00735134::FUN_005285e0(Class_0073d078 *stream)
{
    int i;
    stream->FUN_006ef240((Class_0073d150 **)&field_4);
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
    FUN_00477030(stream, &field_1b4[0]);
    FUN_00477030(stream, &field_1b4[1]);
    FUN_00477030(stream, &field_1b4[2]);
    FUN_00477030(stream, &field_1b4[3]);
    FUN_00477030(stream, &field_1b4[4]);
    FUN_00477030(stream, &field_1b4[5]);
    FUN_00477030(stream, &field_1b4[6]);
    read_value(stream, field_25c);
    STREAM_PART(field_260[0], FUN_00527d10);
    STREAM_PART(field_260[1], FUN_00527d10);
    STREAM_PART(field_260[2], FUN_00527d10);
    STREAM_PART(field_260[3], FUN_00527d10);
    return 1;
}

int Class_00735134::FUN_005287c0(Class_0073d078 *stream)
{
    int i;
    stream->FUN_006ef0b0((Class_0073d150 *)field_4);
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
    FUN_00477220(stream, &field_1b4[0]);
    FUN_00477220(stream, &field_1b4[1]);
    FUN_00477220(stream, &field_1b4[2]);
    FUN_00477220(stream, &field_1b4[3]);
    FUN_00477220(stream, &field_1b4[4]);
    FUN_00477220(stream, &field_1b4[5]);
    FUN_00477220(stream, &field_1b4[6]);
    write_value(stream, field_25c);
    STREAM_PART(field_260[0], FUN_00527e90);
    STREAM_PART(field_260[1], FUN_00527e90);
    STREAM_PART(field_260[2], FUN_00527e90);
    STREAM_PART(field_260[3], FUN_00527e90);
    return 1;
}

static __forceinline void destruct_words(Class_0072cd70 *words)
{
    set_vftable(words, &Class_0072b6b0::vftable);
    if (words->field_4) {
        FUN_0071e2bc(words->field_4);
        words->field_4 = 0;
    }
    set_vftable(words, &Class_0072b394::vftable);
}

void Class_00735134::FUN_00528420()
{
    int i;
    set_vftable(this, &vftable);
    for (i = 4; --i >= 0;)
        field_260[i].FUN_0052e290();
    for (i = 7; --i >= 1;)
        field_1b4[i].FUN_00438a50();
    destruct_words(&field_1b4[0]);
    for (i = 4; --i >= 0;)
        field_154[i].FUN_00438a50();
    for (i = 4; --i >= 0;)
        field_f4[i].FUN_00438a50();
    for (i = 4; --i >= 0;)
        destruct_words(&field_94[i]);
    destruct_words(&field_6c);
    destruct_words(&field_54);
    destruct_words(&field_3c);
    destruct_words(&field_24);
    destruct_words(&field_c);
    set_vftable(this, &Class_0072b394::vftable);
}

Class_00735134 *Class_00735134::FUN_005283f0(unsigned flags)
{
    FUN_00528420();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// Whether an item can take its place in the research tree: each it needs is
// the first of its own line (it needs itself alone) and is among those
// placed (src/params.h)
static __forceinline int is_placed_first(int need, Class_0072cd70 *placed)
{
    Class_00735bb0 *item = &DAT_00767ac0.field_18.field_4[need];
    return item->field_30 == 1 && item->field_34[0] == need && placed->index_of(need) != -1;
}

extern "C" int __stdcall LS_00516cf0(const Class_00735bb0 *item, Class_0072cd70 *placed)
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
extern "C" int __stdcall LS_00517300(const Class_00735bb0 *item, int given, Class_0072cd70 *placed)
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
