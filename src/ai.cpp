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

// Whether two masks match: the same bit 0, and another bit in both
extern "C" int __stdcall FUN_0052c2c0(unsigned a, unsigned b);

// The format of a line about an entry of a group of type 3, which 0x575520
// makes and drops
extern "C" const char DAT_00749830[];

// One added at an array's end
template <class A, class E>
static __forceinline void add(A *array, const E &entry)
{
    int index = array->field_8;
    array->resize(index + 1);
    array->field_4[index] = entry;
}

// --- the arrays --------------------------------------------------------------

// The deleting destructors: the template's part, then the root's
template <class A, class Template>
static __forceinline A *delete_array(A *array, unsigned flags)
{
    set_vftable(array, &Template::vftable);
    if (array->field_4) {
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(array);
    return array;
}

Class_0073aab8 *Class_0073aab8::FUN_00573820(unsigned flags)
{
    return delete_array<Class_0073aab8, Class_0073aae8>(this, flags);
}

Class_0073aaa8 *Class_0073aaa8::FUN_00573860(unsigned flags)
{
    return delete_array<Class_0073aaa8, Class_0073aaf8>(this, flags);
}

Class_0073aa98 *Class_0073aa98::FUN_005738a0(unsigned flags)
{
    return delete_array<Class_0073aa98, Class_0073ab08>(this, flags);
}

Class_0073aa88 *Class_0073aa88::FUN_005738e0(unsigned flags)
{
    return delete_array<Class_0073aa88, Class_0073ab28>(this, flags);
}

Class_0073aac8 *Class_0073aac8::FUN_005781d0(unsigned flags)
{
    return delete_array<Class_0073aac8, Class_0073aad8>(this, flags);
}

Class_0073aa78 *Class_0073aa78::FUN_00578210(unsigned flags)
{
    return delete_array<Class_0073aa78, Class_0073ab18>(this, flags);
}

void Class_0073aac8::FUN_00577c30(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void Class_0073aab8::FUN_00577e10(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void Class_0073aaa8::FUN_00577ff0(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

// How many there are, and the step, before the elements, read; what the
// array held is given back
template <class A>
static __forceinline void read_start(A *array, Class_0073d078 *stream, int &count, int &grow)
{
    count = 0;
    grow = 0;
    read_word(stream, &count);
    read_word(stream, &grow);
    if (grow != -1)
        array->field_10 = grow;
    array_remove_all(array);
}
template <class A>
static __forceinline void read_start(A *array, Class_0073d078 *stream, int &count)
{
    int grow;
    read_start(array, stream, count, grow);
}

int Class_0073aac8::FUN_00577060(Class_0073d078 *stream)
{
    int count;
    read_start(this, stream, count);
    for (int i = 0; i < count; i++) {
        Type_00577c30 entry;
        FUN_00476ea0(stream, (int *)&entry.field_0);
        read_word(stream, &entry.field_4);
        read_word(stream, &entry.field_8);
        read_word(stream, &entry.field_8);
        read_word(stream, &entry.field_c);
        read_word(stream, &entry.field_10);
        read_word(stream, &entry.field_14);
        read_word(stream, &entry.field_18);
        read_word(stream, &entry.field_20);
        read_word(stream, &entry.field_24);
        add(this, entry);
    }
    return 1;
}

int Class_0073aac8::FUN_005771e0(Class_0073d078 *stream)
{
    write_word(stream, field_8);
    write_word(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        Element *entry = &field_4[i];
        FUN_00476f40(stream, entry->field_0);
        write_word(stream, entry->field_4);
        write_word(stream, entry->field_8);
        write_word(stream, entry->field_8);
        write_word(stream, entry->field_c);
        write_word(stream, entry->field_10);
        write_word(stream, entry->field_14);
        write_word(stream, entry->field_18);
        write_word(stream, entry->field_20);
        write_word(stream, entry->field_24);
    }
    return 1;
}

int Class_0073aab8::FUN_00577340(Class_0073d078 *stream)
{
    int count;
    read_start(this, stream, count);
    for (int i = 0; i < count; i++) {
        Type_00577e10 entry;
        FUN_00476ea0(stream, (int *)&entry.field_0);
        read_word(stream, &entry.field_4);
        read_word(stream, &entry.field_8);
        read_word(stream, &entry.field_8);
        read_word(stream, &entry.field_c);
        read_word(stream, &entry.field_10);
        add(this, entry);
    }
    return 1;
}

int Class_0073aab8::FUN_00577470(Class_0073d078 *stream)
{
    write_word(stream, field_8);
    write_word(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        Element *entry = &field_4[i];
        FUN_00476f40(stream, entry->field_0);
        write_word(stream, entry->field_4);
        write_word(stream, entry->field_8);
        write_word(stream, entry->field_8);
        write_word(stream, entry->field_c);
        write_word(stream, entry->field_10);
    }
    return 1;
}

int Class_0073aaa8::FUN_00577580(Class_0073d078 *stream)
{
    int count;
    read_start(this, stream, count);
    for (int i = 0; i < count; i++) {
        Type_00577ff0 entry;
        FUN_00476ea0(stream, (int *)&entry.field_0);
        read_word(stream, &entry.field_4);
        read_word(stream, &entry.field_8);
        read_word(stream, &entry.field_c);
        read_word(stream, &entry.field_10);
        read_word(stream, &entry.field_14);
        read_word(stream, &entry.field_18);
        read_word(stream, &entry.field_1c);
        read_word(stream, &entry.field_20);
        add(this, entry);
    }
    return 1;
}

int Class_0073aaa8::FUN_005776f0(Class_0073d078 *stream)
{
    write_word(stream, field_8);
    write_word(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        Element *entry = &field_4[i];
        FUN_00476f40(stream, entry->field_0);
        write_word(stream, entry->field_4);
        write_word(stream, entry->field_8);
        write_word(stream, entry->field_c);
        write_word(stream, entry->field_10);
        write_word(stream, entry->field_14);
        write_word(stream, entry->field_18);
        write_word(stream, entry->field_1c);
        write_word(stream, entry->field_20);
    }
    return 1;
}

int Class_0073aa98::FUN_00577840(Class_0073d078 *stream)
{
    int count;
    read_start(this, stream, count);
    for (int i = 0; i < count; i++) {
        Type_00574b90 entry;
        FUN_00476ea0(stream, (int *)&entry.field_0);
        read_word(stream, &entry.field_4);
        read_word(stream, &entry.field_8);
        read_word(stream, &entry.field_c);
        read_word(stream, &entry.field_10);
        read_word(stream, &entry.field_14);
        add(this, entry);
    }
    return 1;
}

int Class_0073aa98::FUN_00577970(Class_0073d078 *stream)
{
    write_word(stream, field_8);
    write_word(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        Element *entry = &field_4[i];
        FUN_00476f40(stream, entry->field_0);
        write_word(stream, entry->field_4);
        write_word(stream, entry->field_8);
        write_word(stream, entry->field_c);
        write_word(stream, entry->field_10);
        write_word(stream, entry->field_14);
    }
    return 1;
}

int Class_0073aa88::FUN_00577b70(Class_0073d078 *stream)
{
    write_word(stream, field_8);
    write_word(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        Element *entry = &field_4[i];
        FUN_00476f40(stream, entry->field_0);
        write_word(stream, entry->field_4);
        write_word(stream, entry->field_8);
    }
    return 1;
}

int Class_0073aa88::FUN_00577a80(Class_0073d078 *stream)
{
    int count;
    read_start(this, stream, count);
    for (int i = 0; i < count; i++) {
        Element entry;
        FUN_00476ea0(stream, (int *)&entry.field_0);
        read_word(stream, &entry.field_4);
        read_word(stream, &entry.field_8);
        add(this, entry);
    }
    return 1;
}

int Class_0073ab70::FUN_0058ebd0(Class_0073d078 *stream)
{
    int count, grow;
    read_start(this, stream, count, grow);
    for (int i = 0; i < count; i++) {
        Element entry;
        read_word(stream, &entry.field_4);
        read_word(stream, &entry.field_0);
        add(this, entry);
    }
    return 1;
}

// --- what the player's knows -------------------------------------------------

// An entry's values, by its id
static __forceinline Type_00550230 *values_of(unsigned id)
{
    return DAT_00767ac0.field_4.field_4[(int)id >> 16].entry((WORD)id)->field_18;
}
static __forceinline unsigned value_of(unsigned id, int index)
{
    Class_00738318 *entry = DAT_00767ac0.field_4.field_4[(int)id >> 16].entry((WORD)id);
    return ((Type_00550230 *)entry->field_18)[index].word;
}
static __forceinline unsigned value(Type_00550230 *values, int index)
{
    return values[index].word;
}

Class_0073aa64 *Class_0073aa64::FUN_00573920(Class_00730a1c *player)
{
    FUN_006ffce0();
    field_50.construct();
    field_64.construct();
    field_78.construct();
    field_8c.construct();
    field_a0.construct();
    field_b4.construct();
    field_c8.construct();
    field_8 = player;
    set_vftable(this, &vftable);
    field_c = 3;
    field_dc = 0xffffffff;
    return this;
}

Class_0073aa64 *Class_0073aa64::FUN_005735f0()
{
    FUN_006ffce0();
    field_50.construct();
    field_64.construct();
    field_78.construct();
    field_8c.construct();
    field_a0.construct();
    field_b4.construct();
    field_c8.construct();
    field_8 = 0;
    set_vftable(this, &vftable);
    field_c = 3;
    field_dc = 0xffffffff;
    return this;
}

// An array's destructor, inline: the template's part, then the root's
template <class A, class Template>
static __forceinline void destroy_array(A *array, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->field_4) {
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

Class_0073aa64 *Class_0073aa64::FUN_005736e0(unsigned flags)
{
    set_vftable(this, &vftable);
    field_8 = 0;
    destroy_array(&field_c8, (Class_0073ab28 *)0);
    destroy_array(&field_b4, (Class_0073ab28 *)0);
    destroy_array(&field_a0, (Class_0073ab18 *)0);
    destroy_array(&field_8c, (Class_0073ab08 *)0);
    destroy_array(&field_78, (Class_0073aaf8 *)0);
    destroy_array(&field_64, (Class_0073aae8 *)0);
    destroy_array(&field_50, (Class_0073aad8 *)0);
    FUN_0054f920();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073aa64::FUN_00573a20(int a)
{
    if (field_c & 2) {
        field_c &= ~2;
        FUN_00575620();
    }
    if (field_c & 1) {
        field_c &= ~1;
        for (int i = 0; i < 16; i++)
            field_10[i] = -1;
        FUN_005759f0(1, 1);
        FUN_005759f0(7, 1);
        FUN_005759f0(0, 1);
        FUN_005759f0(6, 1);
    }
    return 1;
}

// 0x573a90's, inline in 0x573ae0
static __forceinline unsigned best_of(const Class_0073aa64 *ai, unsigned a, unsigned id)
{
    unsigned best = 0;
    int count = ai->field_64.field_8;
    for (int i = 0; i < count; i++)
        if (ai->field_64.field_4[i].field_8 == a && ai->field_64.field_4[i].field_4 == 0
            && ((id ^ ai->field_64.field_4[i].field_0) & 0xffff0000) == 0
            && best < ai->field_64.field_4[i].field_c)
            best = ai->field_64.field_4[i].field_c;
    return best;
}

unsigned Class_0073aa64::FUN_00573a90(unsigned a, unsigned id)
{
    return best_of(this, a, id);
}

// Whether one that needs no research goes with the mask
static __forceinline int has_mask(const Class_0073aa64 *ai, unsigned mask)
{
    for (int i = 0; i < ai->field_78.field_8; i++) {
        if (ai->field_78.field_4[i].field_4 != 0)
            continue;
        if (FUN_0052c2c0(ai->field_78.field_4[i].field_14, mask)
            || FUN_0052c2c0(ai->field_78.field_4[i].field_18, mask))
            return 1;
    }
    return 0;
}

int Class_0073aa64::FUN_00573ae0()
{
    int best = 0x80000001;
    int chosen = -1;
    for (int i = 0; i < field_50.field_8; i++) {
        if (field_50.field_4[i].field_4 != 0 && field_50.field_4[i].field_4 < 0x10000) {
            unsigned wanted = field_50.field_4[i].field_14;
            unsigned most = best_of(this, wanted,
                                    value(values_of(field_50.field_4[i].field_0), 25));
            int worth = (field_50.field_4[i].field_c + field_50.field_4[i].field_8) * most * 10000
                / field_50.field_4[i].field_1c;
            if (!has_mask(this, field_50.field_4[i].field_20))
                worth /= 100;
            if (best < worth) {
                best = worth;
                chosen = i;
            }
        }
    }
    return chosen;
}

// Whether one that needs no research has the word at +0x14
static __forceinline int has_word(const Class_0073aa64 *ai, unsigned word)
{
    int count = ai->field_50.field_8;
    for (int i = 0; i < count; i++)
        if (ai->field_50.field_4[i].field_4 == 0 && ai->field_50.field_4[i].field_14 == word)
            return 1;
    return 0;
}

int Class_0073aa64::FUN_00573c50()
{
    int best = 0x80000001;
    int chosen = -1;
    int count = field_64.field_8;
    for (int i = 0; i < count; i++) {
        if (field_64.field_4[i].field_4 != 0 && field_64.field_4[i].field_4 < 0x10000) {
            int worth = (field_64.field_4[i].field_10 + field_64.field_4[i].field_c) * 10000
                / field_64.field_4[i].field_14;
            if (!has_word(this, field_64.field_4[i].field_8))
                worth /= 100;
            if (best < worth) {
                best = worth;
                chosen = i;
            }
        }
    }
    return chosen;
}

int Class_0073aa64::FUN_00573d30(unsigned mask)
{
    unsigned least = 0x7fffffff;
    int chosen = -1;
    for (int i = 0; i < field_50.field_8; i++)
        if (field_50.field_4[i].field_4 != 0 && field_50.field_4[i].field_4 < 0x10000
            && FUN_0052c2c0(mask, field_50.field_4[i].field_20)
            && field_50.field_4[i].field_4 < least) {
            least = field_50.field_4[i].field_4;
            chosen = i;
        }
    return chosen;
}

// Whether there's one for the mask that needs no research
static __forceinline int has_one(const Class_0073aa64 *ai, unsigned mask)
{
    for (int i = 0; i < ai->field_50.field_8; i++)
        if (ai->field_50.field_4[i].field_4 == 0
            && FUN_0052c2c0(mask, ai->field_50.field_4[i].field_20))
            return 1;
    return 0;
}

int Class_0073aa64::FUN_00573db0()
{
    for (int i = 0; i < field_78.field_8; i++) {
        if (field_78.field_4[i].field_4 == 0) {
            if (field_78.field_4[i].field_14 && !has_one(this, field_78.field_4[i].field_14))
                return FUN_00573d30(field_78.field_4[i].field_14);
            if (field_78.field_4[i].field_18 && !has_one(this, field_78.field_4[i].field_18))
                return FUN_00573d30(field_78.field_4[i].field_18);
        }
    }
    return -1;
}

// What the entry needs first, queued
static __forceinline void research(Class_0073aa64 *ai, unsigned id)
{
    int item = ai->FUN_005749d0(id);
    if (item < 0)
        return;
    ai->field_8->FUN_0046e880(item);
}

void Class_0073aa64::FUN_00573ed0()
{
    if (field_8->FUN_0046ef10() != 0)
        return;
    int i;
    int from;
    FUN_00575620();
    int chosen = FUN_00573db0();
    if (chosen == -1)
        chosen = FUN_00573ae0();
    if (chosen != -1)
        research(this, field_50.field_4[chosen].field_0);
    chosen = FUN_00573c50();
    if (chosen != -1)
        research(this, field_64.field_4[chosen].field_0);

    // The best unit, and the best of those with bit 8
    chosen = -1;
    int best = 0x80000001;
    int best_8 = 0x80000001;
    int chosen_8 = -1;
    for (i = 0; i < field_78.field_8; i++) {
        if (field_78.field_4[i].field_4 != 0 && field_78.field_4[i].field_4 < 0x10000
            && (!(field_78.field_4[i].field_c & 4) || (field_dc & 2))
            && (!(field_78.field_4[i].field_c & 8) || (field_dc & 4))
            && (!(field_78.field_4[i].field_c & 2) || (field_dc & 8))
            && (!(field_78.field_4[i].field_c & 0x1f00) || (field_dc & 0x10))) {
            int worth = field_78.field_4[i].field_1c * 100 / (100 - field_78.field_4[i].field_20)
                * 100 / field_78.field_4[i].field_8;
            if (field_78.field_4[i].field_10 > 1)
                worth = worth * 3 / 2;
            if (field_78.field_4[i].field_c & 8)
                worth = worth * 5 / 2;
            if (field_78.field_4[i].field_14 && !has_one(this, field_78.field_4[i].field_14))
                worth /= 2;
            if (field_78.field_4[i].field_18 && !has_one(this, field_78.field_4[i].field_18))
                worth /= 2;
            if (best < worth) {
                best = worth;
                chosen = i;
            }
            if (best_8 < worth && (field_78.field_4[i].field_c & 8)) {
                best_8 = worth;
                chosen_8 = i;
            }
        }
    }
    if (chosen != -1)
        research(this, field_78.field_4[chosen].field_0);
    if (chosen_8 != -1 && chosen != chosen_8)
        research(this, field_78.field_4[chosen_8].field_0);

    // The cheapest of the rest
    chosen = -1;
    from = 0;
    best = 0x80000001;
    for (i = 0; i < field_8c.field_8; i++) {
        if (field_8c.field_4[i].field_4 != 0 && field_8c.field_4[i].field_4 < 0x10000) {
            int worth = 10000 / field_8c.field_4[i].field_8;
            if (best < worth) {
                chosen = i;
                from = 1;
                best = worth;
            }
        }
    }
    for (i = 0; i < field_a0.field_8; i++) {
        if (field_a0.field_4[i].field_4 != 0 && field_a0.field_4[i].field_4 < 0x10000) {
            int worth = 10000 / field_a0.field_4[i].field_8;
            if (best < worth) {
                chosen = i;
                from = 2;
                best = worth;
            }
        }
    }
    for (i = 0; i < field_b4.field_8; i++) {
        if (field_b4.field_4[i].field_4 != 0 && field_b4.field_4[i].field_4 < 0x10000) {
            int worth = 10000 / field_b4.field_4[i].field_8;
            if (best < worth) {
                chosen = i;
                from = 3;
                best = worth;
            }
        }
    }
    for (i = 0; i < field_c8.field_8; i++) {
        if (field_c8.field_4[i].field_4 != 0 && field_c8.field_4[i].field_4 < 0x10000) {
            int worth = 10000 / field_c8.field_4[i].field_8;
            if (best < worth) {
                chosen = i;
                from = 4;
                best = worth;
            }
        }
    }
    if (chosen != -1 && (field_dc & 1)) {
        switch (from) {
        case 1:
            research(this, field_8c.field_4[chosen].field_0);
            break;
        case 2:
            research(this, field_a0.field_4[chosen].field_0);
            break;
        case 3:
            research(this, field_b4.field_4[chosen].field_0);
            break;
        case 4:
            research(this, field_c8.field_4[chosen].field_0);
            break;
        }
    }
}

int Class_0073aa64::FUN_00574360(Class_0073d078 *stream)
{
    stream->FUN_006ef240((Class_0073d150 **)&field_8);
    read_field(stream, &field_c);
    for (int i = 0; i < 16; i++)
        read_field(stream, &field_10[i]);
    if (!field_50.FUN_00577060(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_64.FUN_00577340(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_78.FUN_00577580(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_8c.FUN_00577840(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_a0.FUN_00577840(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_b4.FUN_00577a80(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_c8.FUN_00577a80(stream))
        stream->field_8 = STATUS_MISUSE;
    read_field(stream, &field_dc);
    return 1;
}

int Class_0073aa64::FUN_00574460(Class_0073d078 *stream)
{
    stream->FUN_006ef0b0((Class_0073d150 *)field_8);
    write_word(stream, field_c);
    for (int i = 0; i < 16; i++)
        write_word(stream, field_10[i]);
    if (!field_50.FUN_005771e0(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_64.FUN_00577470(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_78.FUN_005776f0(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_8c.FUN_00577970(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_a0.FUN_00577970(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_b4.FUN_00577b70(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!field_c8.FUN_00577b70(stream))
        stream->field_8 = STATUS_MISUSE;
    write_word(stream, field_dc);
    return 1;
}

int Class_0073aa64::FUN_00574580(int item, int *cost)
{
    Class_00735bb0 *entry = &DAT_00767ac0.field_18.field_4[item];
    if (field_8->FUN_0046dee0()->field_c.index_of(item) == -1) {
        if (entry->field_8 != field_8->field_2c && entry->field_8 != 0)
            return 0x10000;
        if (field_8->FUN_0046dee0()->field_54.index_of(item) != -1)
            return 0x10000;
        int time = entry->FUN_00531ef0();
        *cost += entry->FUN_00531eb0();
        for (int i = 0; i < entry->field_30; i++) {
            int needed = entry->field_34[i];
            // The item itself again, not the one it needs
            if (field_8->FUN_0046dee0()->field_c.index_of(item) == -1) {
                if (needed == item || field_8->FUN_0046dee0()->field_54.index_of(item) != -1)
                    return 0x10000;
                time += FUN_00574580(needed, cost);
                *cost += entry->FUN_00531eb0();
            }
        }
        return time;
    }
    return 0;
}

int Class_0073aa64::FUN_00574830(unsigned id, int *cost)
{
    Class_00730f78 *group = &DAT_00767ac0.field_4.field_4[(int)id >> 16];
    int time = 0;
    int last = id & 0xffff;
    for (int i = 0; i <= last; i++) {
        unsigned before = (id << 16) + i;
        int count = group->entry((WORD)before)->field_8;
        for (int j = 0; j < count; j++)
            for (int k = 0; k < count; k++)
            {
                int item = group->entry((WORD)before)->field_c[k];
                time += FUN_00574580(item, cost);
            }
    }
    return time;
}

int Class_0073aa64::FUN_005748e0(int item)
{
    Class_00735bb0 *entry = &DAT_00767ac0.field_18.field_4[item];
    if (field_8->FUN_0046dee0()->field_c.index_of(item) != -1)
        return -1;
    for (int i = 0; i < entry->field_30; i++) {
        int needed = entry->field_34[i];
        if (needed == item)
            return -2;
        needed = FUN_005748e0(needed);
        if (needed >= 0 || needed == -2)
            return needed;
    }
    return item;
}

// 0x5748e0's, inline in 0x5749d0
static __forceinline int first_needed(Class_0073aa64 *ai, int item)
{
    Class_00735bb0 *entry = &DAT_00767ac0.field_18.field_4[item];
    if (ai->field_8->FUN_0046dee0()->field_c.index_of(item) != -1)
        return -1;
    for (int i = 0; i < entry->field_30; i++) {
        int needed = entry->field_34[i];
        if (needed == item)
            return -2;
        needed = ai->FUN_005748e0(needed);
        if (needed >= 0 || needed == -2)
            return needed;
    }
    return item;
}

int Class_0073aa64::FUN_005749d0(unsigned id)
{
    Class_00730f78 *group = &DAT_00767ac0.field_4.field_4[(int)id >> 16];
    int last = id & 0xffff;
    for (int i = 0; i <= last; i++) {
        unsigned before = (id << 16) + i;
        int count = group->entry((WORD)before)->field_8;
        for (int j = 0; j < count; j++)
            for (int k = 0; k < count; k++) {
                int item = group->entry((WORD)before)->field_c[k];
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
    int index = array->field_8;
    array_set_size_step(array, index + 1, -1, 1);
    array->field_4[index] = entry;
}

void Class_0073aa64::FUN_00574b90(Class_00730f78 *group, unsigned id)
{
    Type_00550230 *values = group->entry((WORD)id)->field_18;
    if ((values->word & 0x802) == 0x802) {
        Type_00574b90 entry;
        memset(&entry, 0, sizeof entry);
        entry.field_c = value(values, 19);
        entry.field_0 = id;
        entry.field_8 = 0;
        entry.field_4 = FUN_00574830(id, (int *)&entry.field_8);
        add(&field_a0, entry);
    } else {
        Type_00574b90 entry;
        memset(&entry, 0, sizeof entry);
        entry.field_0 = id;
        if ((values->word & 0x202) == 0x202)
            entry.field_c = 0;
        else if ((values->word & 0x402) == 0x402)
            entry.field_c = 1;
        else if ((values->word & 0x2002) == 0x2002)
            return;
        else if ((values->word & 2) == 2)
            return;
        entry.field_8 = 0;
        unsigned time = FUN_00574830(id, (int *)&entry.field_8);
        entry.field_10 = value(values, 15);
        entry.field_4 = time;
        entry.field_14 = value(values, 16);
        add_inline(&field_8c, entry);
    }
}

void Class_0073aa64::FUN_00574ea0(Class_00730f78 *group, unsigned id)
{
    Type_00577ff0 entry;
    memset(&entry, 0, sizeof entry);
    entry.field_0 = id;
    entry.field_8 = 0;
    entry.field_4 = FUN_00574830(id, (int *)&entry.field_8);
    switch (group->FUN_0047b230(id)) {
    case 0:
        entry.field_c = 1;
        break;
    case 1:
        entry.field_c = 2;
        break;
    case 2:
        entry.field_c = 4;
        break;
    case 3:
    case 4:
    case 5:
        entry.field_c = 8;
        break;
    }
    Type_00550230 *values = group->entry((WORD)id)->field_18;
    int places = 0;
    for (int i = 0; i < 4; i++)
        if (value(values, 27 + i)) {
            places = 1;
            break;
        }
    if ((values->word & 0x8c00101) == 0x8c00101)
        entry.field_c |= 0x100;
    else if ((values->word & 0x2c00101) == 0x2c00101)
        entry.field_c |= 0x200;
    else if ((values->word & 0x4c00101) == 0x4c00101)
        entry.field_c |= 0x400;
    else if ((values->word & 0x1c00101) == 0x1c00101)
        entry.field_c |= 0x800;
    else if (!places)
        entry.field_c |= 0x1000;
    entry.field_14 = value(values, 27);
    entry.field_18 = value(values, 28);
    entry.field_1c = value(values, 14);
    entry.field_20 = value(values, 16);
    entry.field_10 = 0;
    if (entry.field_14)
        entry.field_10++;
    if (entry.field_18)
        entry.field_10++;
    add_inline(&field_78, entry);
}

// The simulation's generator, inline wherever it's used
static __forceinline int next_random()
{
    DAT_00757134 = DAT_00757134 * 214013 + 2531011;
    return (DAT_00757134 >> 16) & 0x7fff;
}

// Three rates of a weapon's entry, by how it fires (+0x78)
static __forceinline unsigned rate_of(Type_00550230 *values)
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
static __forceinline unsigned lasts_of(Type_00550230 *values)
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
static __forceinline unsigned slower(Type_00550230 *values)
{
    unsigned most = value(values, 33);
    unsigned least = value(values, 31) + 1;
    if (least >= most)
        most = least;
    return most;
}
static __forceinline unsigned kept_rate_of(Type_00550230 *values)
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

void Class_0073aa64::FUN_005751d0(Class_00730f78 *group, unsigned id)
{
    Type_00550230 *values = group->entry((WORD)id)->field_18;
    Type_00577c30 entry;
    memset(&entry, 0, sizeof entry);
    entry.field_0 = id;
    entry.field_8 = rate_of(values);
    entry.field_10 = lasts_of(values);
    entry.field_c = kept_rate_of(values);
    entry.field_14 = value(values, 26);
    entry.field_18 = value(values, 29);
    entry.field_1c = 0;
    entry.field_4 = FUN_00574830(id, (int *)&entry.field_1c);
    entry.field_20 = value(values, 15);
    entry.field_24 = value(values, 16);
    add_inline(&field_50, entry);
}

// 0x408c50 for a string of bytes
extern "C" void __cdecl FUN_00408c50(Type_006fe590 *out, const char *format, ...);

void Class_0073aa64::FUN_00575520(Class_00730f78 *group, unsigned id)
{
    Type_00577e10 entry;
    memset(&entry, 0, sizeof entry);
    Type_00550230 *values = group->entry((WORD)id)->field_18;
    Type_006fe590 text;
    text.init();
    FUN_00408c50(&text, DAT_00749830, value(values, 21), value(values, 26),
                 value(values, 33), value(values, 32), value(values, 29),
                 value(values, 30), value(values, 22));
    entry.field_0 = id;
    entry.field_8 = value(values, 21);
    entry.field_c = value(values, 33);
    entry.field_10 = value(values, 29);
    entry.field_14 = 0;
    entry.field_4 = FUN_00574830(id, (int *)&entry.field_14);
    add(&field_64, entry);
    text.release();
}

void Class_0073aa64::FUN_00575620()
{
    field_50.resize(0);
    field_64.resize(0);
    field_78.resize(0);
    field_8c.resize(0);
    field_a0.resize(0);
    field_c8.resize(0);
    field_b4.resize(0);
    int groups = DAT_00767ac0.field_4.field_8;
    for (int i = 0; i < groups; i++) {
        Class_00730f78 *group = &DAT_00767ac0.field_4.field_4[(int)(i << 16) >> 16];
        if (group->field_4 == field_8->field_2c
            || (group->field_4 == 0 && (group->field_8 == 3 || group->field_8 == 7))) {
            int count = group->field_c;
            for (int j = 0; j < count; j++) {
                unsigned id = (i << 16) + j;
                switch (group->field_8) {
                case 1:
                    FUN_00574ea0(group, id);
                    break;
                case 2:
                    FUN_005751d0(group, id);
                    break;
                case 4: {
                    Type_00577a80 entry;
                    memset(&entry, 0, sizeof entry);
                    entry.field_0 = id;
                    entry.field_8 = 0;
                    entry.field_4 = FUN_00574830(id, (int *)&entry.field_8);
                    int item = FUN_005749d0(id);
                    if (item < 0 && entry.field_4 != 0 && entry.field_4 < 0x10000) {
                        FUN_00574830(id, (int *)&entry.field_8);
                        FUN_005749d0(id);
                    }
                    add(&field_c8, entry);
                    break;
                }
                case 6:
                    FUN_00574b90(group, id);
                    break;
                case 3:
                    FUN_00575520(group, id);
                    break;
                case 7: {
                    Type_00577a80 entry;
                    memset(&entry, 0, sizeof entry);
                    entry.field_0 = id;
                    entry.field_8 = 0;
                    entry.field_4 = FUN_00574830(id, (int *)&entry.field_8);
                    int index = field_b4.field_8;
                    array_set_size(&field_b4, index + 1);
                    field_b4.field_4[index] = entry;
                    break;
                }
                }
            }
        }
    }
}

void Class_0073aa64::FUN_005759c0(int id)
{
    for (int i = 0; i < 16; i++)
        if (field_10[i] == id)
            field_10[i] = -1;
}

int Class_0073aa64::FUN_005759f0(int role, int update)
{
    if (!update)
        return field_10[role];
    if (role == 8)
        return field_10[8] = FUN_00576920(field_10[8], role);
    if (role == 7)
        return field_10[7] = FUN_00575b40(field_10[7]);
    if (role == 1)
        return field_10[1] = FUN_00575ca0(field_10[1]);
    if (role == 0)
        return field_10[0] = FUN_005760e0(field_10[0]);
    if (role == 6)
        return field_10[6] = FUN_00575f80(field_10[6]);
    if (role == 5)
        return field_10[5] = FUN_00575e10(field_10[5]);
    if (role == 2)
        return field_10[2] = FUN_00576480(field_10[2], 8);
    if (role == 3)
        return field_10[3] = FUN_00576480(field_10[3], 4);
    if (role == 4)
        return field_10[4] = FUN_00576480(field_10[4], 2);
    if (role == 11)
        return field_10[11] = FUN_00576920(field_10[11], role);
    if (role == 13)
        return field_10[13] = FUN_00576920(field_10[13], role);
    if (role == 12)
        return field_10[12] = FUN_005762b0(field_10[12], role);
    if (role == 14)
        return field_10[14] = FUN_005762b0(field_10[14], role);
    if (role == 15)
        return field_10[15] = LS_00578170(field_10[15]);
    return field_10[role];
}

// The scripts the records are given: the first while the computer plays
// (its player's +0x48 is 2)
extern "C" const GUID DAT_00748e08, DAT_00748d68;
extern "C" const GUID DAT_00748e18, DAT_00748d78;
extern "C" const GUID DAT_00748e28, DAT_00748d88;
extern "C" const GUID DAT_00748e38, DAT_00748d98;
extern "C" const GUID LSDAT_00767a30, LSDAT_00767980;
extern "C" const GUID DAT_00748e48, DAT_00748da8;
extern "C" const GUID DAT_00748e58, DAT_00748db8;

// The record made one of the player's, unless the one with the id is the
// same already; its id returned
#define RETURN_RECORDED                                                                     \
    if (id == -1) {                                                                         \
        id = field_8->FUN_0046dee0()->FUN_0052c2f0(&record);                                \
        record.FUN_004b9460();                                                              \
        return id;                                                                          \
    }                                                                                       \
    Class_00732cc0 *old = field_8->FUN_0046dee0()->FUN_0052d3a0(id);                        \
    if (old && !old->FUN_004b9680(&record))                                                 \
        id = field_8->FUN_0046dee0()->FUN_0052c2f0(&record);                                \
    record.FUN_004b9460();                                                                  \
    return id;

// The last vehicle there is of a kind (0x2c00101)
int Class_0073aa64::FUN_00575b40(int id)
{
    Class_00732cc0 record;
    record.FUN_004b9140();
    Class_0072cd70 *made = &field_8->FUN_0046dee0()->field_1b4[0];
    for (int i = made->field_8 - 1; i >= 0; i--) {
        if ((values_of(made->field_4[i])->word & 0x2c00101) == 0x2c00101) {
            record.field_8 = made->field_4[i];
            record.field_2c[0].field_0 = 0xffffffff;
            if (field_8->field_4c == 2)
                record.field_1c = DAT_00748e18;
            else
                record.field_1c = DAT_00748d78;
            RETURN_RECORDED
        }
    }
    record.FUN_004b9460();
    return -1;
}

// The first there is of two kinds (0x4c00101, 0x8c00101), and the last (0x1c00101)
int Class_0073aa64::FUN_00575ca0(int id)
{
    Class_00732cc0 record;
    record.FUN_004b9140();
    Class_0072cd70 *made = &field_8->FUN_0046dee0()->field_1b4[0];
    int count = made->field_8;
    for (int i = 0; i < count; i++) {
        if ((values_of(made->field_4[i])->word & 0x4c00101) == 0x4c00101) {
            record.field_8 = made->field_4[i];
            record.field_2c[0].field_0 = 0xffffffff;
            if (field_8->field_4c == 2)
                record.field_1c = DAT_00748e28;
            else
                record.field_1c = DAT_00748d88;
            RETURN_RECORDED
        }
    }
    record.FUN_004b9460();
    return -1;
}

int Class_0073aa64::FUN_00575e10(int id)
{
    Class_00732cc0 record;
    record.FUN_004b9140();
    Class_0072cd70 *made = &field_8->FUN_0046dee0()->field_1b4[0];
    int count = made->field_8;
    for (int i = 0; i < count; i++) {
        if ((values_of(made->field_4[i])->word & 0x8c00101) == 0x8c00101) {
            record.field_8 = made->field_4[i];
            record.field_2c[0].field_0 = 0xffffffff;
            if (field_8->field_4c == 2)
                record.field_1c = DAT_00748e48;
            else
                record.field_1c = DAT_00748da8;
            RETURN_RECORDED
        }
    }
    record.FUN_004b9460();
    return -1;
}

int Class_0073aa64::FUN_00575f80(int id)
{
    Class_00732cc0 record;
    record.FUN_004b9140();
    Class_0072cd70 *made = &field_8->FUN_0046dee0()->field_1b4[2];
    for (int i = made->field_8 - 1; i >= 0; i--) {
        if ((values_of(made->field_4[i])->word & 0x1c00101) == 0x1c00101) {
            record.field_8 = made->field_4[i];
            record.field_2c[0].field_0 = 0xffffffff;
            if (field_8->field_4c == 2)
                record.field_1c = DAT_00748e58;
            else
                record.field_1c = DAT_00748db8;
            RETURN_RECORDED
        }
    }
    record.FUN_004b9460();
    return -1;
}

// The first entry there is of a kind, and its values
static __forceinline unsigned first_of(Class_0072cd70 *parts, unsigned kind, Type_00550230 *&values)
{
    int count = parts->field_8;
    for (int i = 0; i < count; i++) {
        values = values_of(parts->field_4[i]);
        if ((values->word & kind) == kind)
            return parts->field_4[i];
    }
    return 0xffffffff;
}

// The first there is that a part fits: a part of kind 0x402, of kind 0x202,
// and of kind 0x802 whose +0x4c has one of the bits
int Class_0073aa64::FUN_005760e0(int id)
{
    Class_00732cc0 record;
    record.FUN_004b9140();
    Class_0072cd70 *parts = &field_8->FUN_0046dee0()->field_1b4[4];
    Class_0072cd70 *made = &field_8->FUN_0046dee0()->field_1b4[0];
    Type_00550230 *values;
    int part = first_of(parts, 0x402, values);
    if (part != -1) {
        int count = made->field_8;
        for (int i = 0; i < count; i++) {
            unsigned mask = value(values_of(made->field_4[i]), 27);
            if (FUN_0052c2c0(mask, value(values, 15))) {
                record.field_8 = made->field_4[i];
                record.field_2c[0].field_0 = part;
                if (field_8->field_4c == 2)
                    record.field_1c = DAT_00748e08;
                else
                    record.field_1c = DAT_00748d68;
                RETURN_RECORDED
            }
        }
    }
    record.FUN_004b9460();
    return -1;
}

// What a part of kind 0x202 is worth in a role, by the bits of its value 19
static __forceinline int worth_in_role(unsigned bits, int role)
{
    int worth = 0;
    if ((bits & 1) && role == 12)
        worth = 100;
    if ((bits & 2) && role == 12)
        worth += 100;
    if ((bits & 4) && role == 12)
        worth += 10;
    if ((bits & 8) && role == 12)
        worth += 10;
    if ((bits & 0x10) && role == 12)
        worth += 1;
    if ((bits & 0x20) && role == 12)
        worth += 10;
    if ((bits & 0x40) && role == 14)
        worth += 100;
    if ((bits & 0x80) && role == 14)
        worth += 100;
    return worth;
}
static __forceinline unsigned first_for_role(Class_0072cd70 *parts, int role,
                                             Type_00550230 *&values)
{
    int count = parts->field_8;
    for (int i = 0; i < count; i++) {
        values = values_of(parts->field_4[i]);
        if ((values->word & 0x202) == 0x202 && worth_in_role(value(values, 19), role))
            return parts->field_4[i];
    }
    return 0xffffffff;
}

int Class_0073aa64::FUN_005762b0(int id, int role)
{
    Class_00732cc0 record;
    record.FUN_004b9140();
    Class_0072cd70 *parts = &field_8->FUN_0046dee0()->field_1b4[4];
    Class_0072cd70 *made = &field_8->FUN_0046dee0()->field_1b4[0];
    Type_00550230 *values;
    int part = first_for_role(parts, role, values);
    if (part != -1) {
        int count = made->field_8;
        for (int i = 0; i < count; i++) {
            unsigned mask = value(values_of(made->field_4[i]), 27);
            if (FUN_0052c2c0(mask, value(values, 15))) {
                record.field_8 = made->field_4[i];
                record.field_2c[0].field_0 = part;
                if (field_8->field_4c == 2)
                    record.field_1c = DAT_00748e38;
                else
                    record.field_1c = DAT_00748d98;
                RETURN_RECORDED
            }
        }
    }
    record.FUN_004b9460();
    return -1;
}

// The same of kind 0x2002, for the role 15
int Class_0073aa64::LS_00578170(int id)
{
    Class_00732cc0 record;
    record.FUN_004b9140();
    Class_0072cd70 *parts = &field_8->FUN_0046dee0()->field_1b4[4];
    Class_0072cd70 *made = &field_8->FUN_0046dee0()->field_1b4[2];
    Type_00550230 *values;
    int part = first_of(parts, 0x2002, values);
    if (part != -1) {
        int count = made->field_8;
        for (int i = 0; i < count; i++) {
            unsigned mask = value(values_of(made->field_4[i]), 27);
            if (FUN_0052c2c0(mask, value(values, 15))) {
                record.field_8 = made->field_4[i];
                record.field_2c[0].field_0 = part;
                if (field_8->field_4c == 2)
                    record.field_1c = LSDAT_00767a30;
                else
                    record.field_1c = LSDAT_00767980;
                RETURN_RECORDED
            }
        }
    }
    record.FUN_004b9460();
    return -1;
}

int Class_0073aa64::FUN_00576480(int id, unsigned kinds)
{
    Class_00732cc0 record;
    record.FUN_004b9140();
    Class_0072cd70 *parts = &field_8->FUN_0046dee0()->field_1b4[4];
    Class_0072cd70 *made = &field_8->FUN_0046dee0()->field_1b4[0];
    int count = parts->field_8;
    for (int i = 0; i < count; i++) {
        int part = parts->field_4[i];
        Type_00550230 *values = values_of(part);
        if ((values->word & 0x802) == 0x802 && (kinds & value(values, 19))) {
            int others = made->field_8;
            for (int j = 0; j < others; j++) {
                unsigned mask = value_of(made->field_4[j], 27);
                if (FUN_0052c2c0(mask, value(values, 15))) {
                    record.field_8 = made->field_4[j];
                    record.field_2c[0].field_0 = part;
                    RETURN_RECORDED
                }
            }
        }
    }
    record.FUN_004b9460();
    return -1;
}

void Class_0073aa64::FUN_00576e90()
{
    for (int i = 0; i < 16; i++)
        FUN_005759f0(i, 1);
}

void Class_0073aa64::FUN_00576eb0(int item)
{
    if (field_8->field_4c == 2) {
        for (int i = 0; i < 16; i++)
            FUN_005759f0(i, 1);
        FUN_00573ed0();
    }
}

int Class_0073aa64::FUN_00576ee0(int player)
{
    if (DAT_00767a6c[player]->field_4c == 2)
        return 1;
    Class_00730a1c *mine = field_8;
    if (mine) {
        int accepts = 0;
        for (int level = 0; level < 4; level++) {
            Class_00733b90 *part = mine->FUN_0046ded0(level);
            if (part)
                accepts |= part->FUN_004c8ff0()->FUN_00580320(player);
        }
        return accepts;
    }
    return 0;
}

void Class_0073aa64::FUN_00576f50(Class_0072b6fc *unit, int slot, unsigned *first,
                                  unsigned *second, int b)
{
    Class_0072cd70 *parts = &field_8->FUN_0046dee0()->field_1b4[3];
    *first = 0xffffffff;
    *second = 0xffffffff;
    unsigned mask = unit->field_10[27 + slot];
    if (mask) {
        unsigned worth;
        *first = FUN_00576620(mask, &worth, 0, b);
        if (*first != 0xffffffff) {
            *first = parts->field_4[*first];
            mask = value(values_of(*first), 16);
            if (mask) {
                unsigned worth;
                int index = FUN_00576620(mask, &worth, 0, 0);
                if (index != -1)
                    *second = parts->field_4[index];
            }
        }
    }
}

// A weapon for a mask of the player's own, the best by its worth: by chance
// a little better or worse, and one whose word 27 has none of b's bits only
// if there's no other. Its index in the player's, or -1
int Class_0073aa64::FUN_00576620(unsigned mask, unsigned *worth, int chance, int b)
{
    Class_0072cd70 *made = &field_8->FUN_0046dee0()->field_1b4[3];
    int chosen = -1;
    *worth = 0;
    for (int i = 0; i < made->field_8; i++) {
        if (DAT_00767ac0.field_4.field_4[made->field_4[i] >> 16].field_8 != 2)
            continue;
        if (!FUN_0052c2c0(mask, value(values_of(made->field_4[i]), 15)))
            continue;
        Type_00550230 *values = values_of(made->field_4[i]);
        unsigned lasts = lasts_of(values);
        unsigned rate = rate_of(values);
        unsigned most = lasts;
        if (lasts >= 200)
            most = 200;
        unsigned kept = kept_rate_of(values);
        unsigned its_worth = lasts_of(values)
            + FUN_00573a90(value(values, 26), value(values, 25)) * (most * rate + kept * 200) * 10;
        if (!(b & value(values, 27)))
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

int Class_0073aa64::FUN_00577000(int role)
{
    int id = field_10[role];
    if (id == -1)
        return 0;
    return value(values_of(field_8->FUN_0046dee0()->FUN_0052d3a0(id)->field_8), 37) != 0;
}

// --- a player's part's computer player -----------------------------------------

// An array of references' element let go of and the rest moved down (MFC's
// RemoveAt with a count of one), 0x497010's body inline
template <class A>
static __forceinline void remove_deleting(A *array, int index)
{
    int move = array->field_8 - (index + 1);
    give_up_elements(&array->field_4[index], 1);
    if (move)
        memcpy(&array->field_4[index], &array->field_4[index + 1], move * sizeof *array->field_4);
    array->field_8--;
}

// A list's next live element (src/lists.h has the forms of others), with the elements let go of inline too, as
// the game has it in 0x5784a0 and others
static __forceinline bool next_live_deleting(Class_0072bcd4 **slot, int &index)
{
    if (!*slot)
        return false;
    if (index >= (*slot)->field_8)
        return false;
    ++index;
    while (index < (*slot)->field_8) {
        if ((*slot)->field_4[index]->field_4 & 1)
            return true;
        remove_deleting(*slot, index);
    }
    return false;
}
static __forceinline Class_0072c744 *building_at(Class_0072bcd4 **slot, int index)
{
    return (Class_0072c744 *)(*slot)->field_4[index];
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
    int move = array->field_8 - (index + 1);
    destroy_elements(&array->field_4[index], 1);
    if (move)
        memcpy(&array->field_4[index], &array->field_4[index + 1], move * sizeof *array->field_4);
    array->field_8--;
}

// The deleting destructors of the arrays whose elements hold references
template <class A, class Template>
static __forceinline A *delete_held(A *array, unsigned flags, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->field_4) {
        destroy_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(array);
    return array;
}

Class_0073aba0 *Class_0073aba0::FUN_00578ec0(unsigned flags)
{
    return delete_held(this, flags, (Class_0073abb0 *)0);
}

Class_0073ab90 *Class_0073ab90::FUN_00578f50(unsigned flags)
{
    return delete_held(this, flags, (Class_0073abc0 *)0);
}

Class_0073ab80 *Class_0073ab80::FUN_00579010(unsigned flags)
{
    return delete_held(this, flags, (Class_0073abd0 *)0);
}

Class_0073ab70 *Class_0073ab70::FUN_005790a0(unsigned flags)
{
    return delete_array<Class_0073ab70, Class_0073abe0>(this, flags);
}

Class_0073ab60 *Class_0073ab60::FUN_005790e0(unsigned flags)
{
    return delete_held(this, flags, (Class_0073abf0 *)0);
}

Class_0073ab50 *Class_0073ab50::FUN_005791a0(unsigned flags)
{
    set_vftable(this, &Class_0073ac00::vftable);
    if (field_4) {
        give_up_elements(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// The arrays' SetSize, their elements let go of where it shrinks
template <class A, class T>
static __forceinline void set_size_held(A *array, T *, int size, int grow, int release)
{
    if (grow != -1)
        array->field_10 = grow;
    if (size == 0 && release) {
        if (array->field_4) {
            destroy_elements((T *)array->field_4, array->field_8);
            FUN_0071e2bc(array->field_4);
            array->field_4 = 0;
        }
        array->field_8 = array->field_c = 0;
    } else if (!array->field_4) {
        array->field_4 = (typename A::Element *)FUN_006f32e0(size * sizeof(T));
        construct_elements((T *)array->field_4, size);
        array->field_8 = array->field_c = size;
    } else if (size <= array->field_c) {
        if (size > array->field_8)
            construct_elements((T *)&array->field_4[array->field_8], size - array->field_8);
        else if (array->field_8 > size)
            destroy_elements((T *)&array->field_4[size], array->field_8 - size);
        array->field_8 = size;
    } else {
        int step = array->field_10;
        if (step == 0) {
            step = array->field_8 / 8;
            step = step < 4 ? 4 : step > 1024 ? 1024 : step;
        }
        int room = size < array->field_c + step ? array->field_c + step : size;
        T *data = (T *)FUN_006f32e0(room * sizeof(T));
        memcpy(data, array->field_4, array->field_8 * sizeof(T));
        construct_elements(&data[array->field_8], size - array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = (typename A::Element *)data;
        array->field_8 = size;
        array->field_c = room;
    }
}

void Class_0073aba0::FUN_0058edd0(int size, int grow, int release)
{
    set_size_held(this, field_4, size, grow, release);
}

void Class_0073ab90::FUN_0058f070(int size, int grow, int release)
{
    set_size_held(this, field_4, size, grow, release);
}

void Class_0073ab80::FUN_0058f470(int size, int grow, int release)
{
    set_size_held(this, field_4, size, grow, release);
}

void Class_0073ab60::FUN_0058f7a0(int size, int grow, int release)
{
    set_size_held(this, field_4, size, grow, release);
}

static __forceinline void clear_position(Type_004127b0 *position)
{
    position->field_0 = 0;
    position->field_2 = 0;
    position->field_4 = 0;
}
static __forceinline void set_position(Type_004127b0 *position, int x, int y, int z)
{
    short *words = (short *)position;
    words[2] = z;
    words[1] = y;
    words[0] = x;
}

// The members' constructors, inline in both
static __forceinline void construct_members(Class_0073ab3c *ai)
{
    ai->field_8.construct();
    ai->field_1c.construct();
    ai->field_30.construct();
    ai->field_48.construct();
    ai->field_5c.construct();
    ai->field_70.construct();
    ai->field_84.construct();
    ai->field_98.construct();
    ai->field_ac.construct();
    ai->field_c0.construct();
    ai->field_d4.construct();
    construct_array(&ai->field_f0);
    construct_array(&ai->field_104);
    construct_array(&ai->field_118);
    construct_array(&ai->field_12c);
    construct_array(&ai->field_14c);
    construct_array(&ai->field_160);
    construct_array(&ai->field_174);
    construct_array(&ai->field_188);
    construct_array(&ai->field_19c);
    construct_array(&ai->field_1b0);
    ai->field_1d0.construct();
    ai->field_1e4.construct();
    ai->field_1f8.construct();
    construct_array(&ai->field_20c);
    clear_position(&ai->field_2a8);
    construct_array(&ai->field_2b0);
}

Class_0073ab3c *Class_0073ab3c::FUN_00579570(Class_00733b90 *part)
{
    FUN_006ffce0();
    construct_members(this);
    set_vftable(this, &vftable);
    field_1c4 = 0xffffffff;
    field_1c8 = 0x800003ff;
    set_position(&field_2a8, -0x8000, -0x8000, -0x8000);
    field_44 = part;
    field_140 = 10;
    field_144 = 10;
    field_148 = 10;
    field_2c8 = 0;
    field_e8 = 0;
    field_ec = -1;
    field_2a4 = 200;
    field_1cc = 0;
    memset(field_220, 0, sizeof field_220);
    return this;
}

Class_0073ab3c *Class_0073ab3c::FUN_00578b10()
{
    FUN_006ffce0();
    construct_members(this);
    set_vftable(this, &vftable);
    field_1c4 = 0xffffffff;
    field_1c8 = 0x800003ff;
    set_position(&field_2a8, -0x8000, -0x8000, -0x8000);
    field_44 = 0;
    field_e8 = 0;
    field_2c8 = 0;
    field_ec = -1;
    field_140 = 10;
    field_144 = 10;
    field_148 = 10;
    field_2a4 = 200;
    memset(field_220, 0, sizeof field_220);
    return this;
}

Class_0073ab3c *Class_0073ab3c::FUN_00578e90(unsigned flags)
{
    FUN_00579900();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0073ab3c::FUN_00579c80(Type_006ce670 *script)
{
    field_2c8 = script;
    if (script)
        script->field_0.player = field_44;
}

int Class_0073ab3c::FUN_0057a420()
{
    return field_44->field_8->field_4c != 2;
}

int Class_0073ab3c::FUN_00580320(int player)
{
    return !(field_1c4 & 0x80000000);
}

#define STREAM_PART(part, slot) \
    if (!(&part)->slot(stream)) \
        stream->field_8 = STATUS_MISUSE

int Class_0073ab3c::FUN_0057a710(Class_0073d078 *stream)
{
    STREAM_PART(field_8, FUN_0058e2d0);
    STREAM_PART(field_1c, FUN_0058e2d0);
    STREAM_PART(field_30, FUN_0058e530);
    stream->FUN_006ef240((Class_0073d150 **)&field_44);
    STREAM_PART(field_48, FUN_004159c0);
    STREAM_PART(field_5c, FUN_004159c0);
    STREAM_PART(field_70, FUN_004159c0);
    STREAM_PART(field_84, FUN_004159c0);
    STREAM_PART(field_98, FUN_004159c0);
    STREAM_PART(field_ac, FUN_004045d0);
    STREAM_PART(field_c0, FUN_004159c0);
    STREAM_PART(field_d4, FUN_004159c0);
    read_field(stream, &field_e8);
    read_field(stream, &field_ec);
    STREAM_PART(field_f0, FUN_00438790);
    STREAM_PART(field_104, FUN_00438790);
    STREAM_PART(field_118, FUN_00438790);
    STREAM_PART(field_12c, FUN_00438790);
    read_field(stream, &field_1c4);
    read_field(stream, &field_1c8);
    STREAM_PART(field_1d0, FUN_0058e880);
    STREAM_PART(field_1e4, FUN_0058ebd0);
    STREAM_PART(field_1f8, FUN_00438510);
    read_field(stream, &field_140);
    read_field(stream, &field_144);
    read_field(stream, &field_148);
    STREAM_PART(field_14c, FUN_004159c0);
    STREAM_PART(field_160, FUN_004159c0);
    STREAM_PART(field_174, FUN_004159c0);
    STREAM_PART(field_188, FUN_004159c0);
    STREAM_PART(field_19c, FUN_004159c0);
    STREAM_PART(field_1b0, FUN_004159c0);
    read_field(stream, &field_1cc);
    STREAM_PART(field_20c, FUN_004159c0);
    STREAM_PART(*(Type_006ff990 *)&field_2a8, FUN_006ff990);
    STREAM_PART(field_2b0, FUN_00409470);
    for (int i = 0; i < 33; i++)
        read_field(stream, &field_220[i]);
    read_field(stream, &field_2a4);
    return FUN_006ce550(stream, &field_2c8, *(Type_006ce670_0 *)&field_44) != 0;
}

int Class_0073ab3c::FUN_0057aa60(Class_0073d078 *stream)
{
    STREAM_PART(field_8, FUN_0058e470);
    STREAM_PART(field_1c, FUN_0058e470);
    STREAM_PART(field_30, FUN_0058e780);
    stream->FUN_006ef0b0((Class_0073d150 *)field_44);
    STREAM_PART(field_48, FUN_00474150);
    STREAM_PART(field_5c, FUN_00474150);
    STREAM_PART(field_70, FUN_00474150);
    STREAM_PART(field_84, FUN_00474150);
    STREAM_PART(field_98, FUN_00474150);
    STREAM_PART(field_ac, FUN_00404720);
    STREAM_PART(field_c0, FUN_00474150);
    STREAM_PART(field_d4, FUN_00474150);
    write_word(stream, field_e8);
    write_word(stream, field_ec);
    STREAM_PART(field_f0, FUN_00438870);
    STREAM_PART(field_104, FUN_00438870);
    STREAM_PART(field_118, FUN_00438870);
    STREAM_PART(field_12c, FUN_00438870);
    write_word(stream, field_1c4);
    write_word(stream, field_1c8);
    STREAM_PART(field_1d0, FUN_0058eaa0);
    STREAM_PART(field_1e4, FUN_0058eca0);
    STREAM_PART(field_1f8, FUN_00438710);
    write_word(stream, field_140);
    write_word(stream, field_144);
    write_word(stream, field_148);
    STREAM_PART(field_14c, FUN_00474150);
    STREAM_PART(field_160, FUN_00474150);
    STREAM_PART(field_174, FUN_00474150);
    STREAM_PART(field_188, FUN_00474150);
    STREAM_PART(field_19c, FUN_00474150);
    STREAM_PART(field_1b0, FUN_00474150);
    write_word(stream, field_1cc);
    STREAM_PART(field_20c, FUN_00474150);
    STREAM_PART(field_2a8, FUN_006ff930);
    STREAM_PART(field_2b0, FUN_00409530);
    for (int i = 0; i < 33; i++)
        write_word(stream, field_220[i]);
    write_word(stream, field_2a4);
    return FUN_006ce5e0(stream, field_2c8) != 0;
}

// --- its buildings -------------------------------------------------------------

Class_0072c744 *Class_0073ab3c::FUN_005784a0(int number)
{
    Class_0072bcd4 **list = field_44->FUN_004cb610();
    int i = -1;
    while (next_live_deleting(list, i)) {
        Class_0072c744 *building = building_at(list, i);
        if (building->field_2f0 == number)
            return building;
    }
    return 0;
}

int Class_0073ab3c::FUN_005785a0(unsigned kind)
{
    Class_0072bcd4 **list = field_44->FUN_004cb610();
    int count = 0;
    int i = -1;
    while (next_live_deleting(list, i))
        if ((unsigned)building_at(list, i)->field_2f0 >> 16 == kind)
            count++;
    return count;
}

// A bit a tile, by y * 256 + x: 0x5786b0 sets those near some buildings
extern "C" unsigned DAT_009d0970[256 * 256 / 32];

static __forceinline void set_near(int tile)
{
    unsigned *word = &DAT_009d0970[tile >> 5];
    *word = *word | 1 << (tile & 31);
}

void Class_0073ab3c::FUN_005786b0()
{
    Class_0072bcd4 **list = field_44->FUN_004cb610();
    memset(DAT_009d0970, 0, sizeof DAT_009d0970);
    int i = -1;
    while (next_live_deleting(list, i)) {
        Class_0072c744 *building = building_at(list, i);
        int kind = building->field_fc;
        if (kind == 9 || kind == 0x1f || kind == 0x20) {
            Inline_004127b0 at(building->field_24);
            int middle_x = at.field_0 >> 8;
            int middle_y = at.field_2 >> 8;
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
extern "C" const char DAT_007498fc[], DAT_00749904[], DAT_0074990c[], DAT_00749914[],
    DAT_0074991c[], DAT_00749924[], DAT_0074992c[], DAT_00749934[], DAT_0074993c[],
    DAT_00749944[], DAT_0074994c[], DAT_00749954[], DAT_0074995c[], DAT_00749964[],
    DAT_0074996c[], DAT_00749974[], DAT_0074997c[], DAT_00749984[], DAT_0074998c[],
    DAT_00749994[], DAT_0074999c[], DAT_007499a4[], DAT_007499ac[], DAT_007499b4[],
    DAT_007499bc[], DAT_007499c4[], DAT_007499cc[], DAT_007499d4[], DAT_007499dc[],
    DAT_007499e4[], DAT_007499ec[], DAT_007499f4[], DAT_007499fc[], DAT_00749a04[],
    DAT_00749a0c[], DAT_00749a14[], DAT_00749a1c[], DAT_00749a24[], DAT_00749a2c[],
    DAT_00749a34[], DAT_00749a3c[], DAT_00749a44[], DAT_00749a4c[], DAT_00749a54[],
    DAT_00749a5c[], DAT_00749a64[], DAT_00749a6c[], DAT_00749a74[], DAT_00749a7c[],
    DAT_00749a84[], LSDAT_007684a4[], LSDAT_007684b4[], LSDAT_007684bc[];

const char *Class_0073ab3c::FUN_0057b290(int kind)
{
    int race = field_44->field_8->field_2c;
    switch (kind) {
    NAMES(1, DAT_00749a74, DAT_00749a7c, DAT_00749a84)
    NAMES(2, DAT_00749a6c, 0, 0)
    NAMES(3, 0, 0, DAT_00749a64)
    NAMES(4, DAT_00749a5c, 0, 0)
    NAMES(5, 0, 0, DAT_00749a54)
    NAMES(6, 0, DAT_00749a4c, 0)
    NAMES(7, DAT_00749a3c, DAT_00749a44, 0)
    NAMES(8, 0, 0, DAT_00749a34)
    NAMES(9, DAT_00749a24, DAT_00749a2c, 0)
    NAMES(0xa, 0, 0, DAT_00749a1c)
    NAMES(0xb, DAT_00749a0c, DAT_00749a14, 0)
    NAMES(0xc, DAT_007499fc, DAT_00749a04, 0)
    NAMES(0xd, 0, 0, DAT_007499f4)
    NAMES(0xe, DAT_007499e4, DAT_007499ec, 0)
    NAMES(0xf, DAT_007499cc, DAT_007499d4, DAT_007499dc)
    NAMES(0x10, DAT_007499b4, DAT_007499bc, DAT_007499c4)
    NAMES(0x11, 0, DAT_007499ac, 0)
    NAMES(0x12, 0, 0, DAT_007499a4)
    NAMES(0x13, LSDAT_007684b4, LSDAT_007684bc, DAT_0074999c)
    NAMES(0x14, DAT_00749994, 0, 0)
    NAMES(0x15, DAT_00749984, DAT_0074998c, LSDAT_007684a4)
    NAMES(0x16, DAT_00749974, DAT_0074997c, 0)
    NAMES(0x17, DAT_0074995c, DAT_00749964, DAT_0074996c)
    NAMES(0x18, DAT_0074994c, DAT_00749954, 0)
    NAMES(0x19, DAT_0074993c, 0, DAT_00749944)
    NAMES(0x1a, DAT_00749924, DAT_0074992c, DAT_00749934)
    NAMES(0x1b, 0, DAT_0074991c, 0)
    NAMES(0x1c, DAT_00749914, 0, 0)
    NAMES(0x1d, DAT_0074990c, 0, 0)
    NAMES(0x1e, DAT_007498fc, DAT_00749904, 0)
    }
    return 0;
}

void Class_0073ab3c::FUN_0057adf0(Class_0072b6fc *unit, int x, int y, int entry, int number)
{
    Class_0072dd94 *command = make_command(0x20);
    command->field_10[0] = x;
    command->field_10[1] = y;
    command->field_10[2] = 0;
    command->field_10[3] = DAT_009da990;
    command->field_1c = entry;
    unit->FUN_005463a0_s346(command);
    FUN_005855a0(unit, x, y, entry, number);
    release(command);
}

void Class_0073ab3c::FUN_0057b1c0(int x, int y, int entry, int number)
{
    if (field_44->field_8->field_2c == 3) {
        Class_0072dd94 *command = make_command(0x160);
        command->field_10[0] = x;
        command->field_10[1] = y;
        command->field_10[2] = 0;
        command->field_10[3] = 0;
        command->field_1c = entry;
        field_44->field_8->FUN_00471870(command, field_44);
        FUN_005855a0(0, x, y, entry, number);
        release(command);
    } else if (FUN_0057afd0(0)) {
        FUN_0057adf0((Class_0072b6fc *)FUN_0057afd0(0), x, y, entry, number);
    }
}

// One with nobody, or with the unit held, added at an array's end
static __forceinline void add_order(Class_0073aba0 *array, Class_0073d150 *unit, WORD x, WORD y,
                                    int number)
{
    int index = array->field_8;
    array->resize(index + 1);
    Type_0058edd0 *order = &array->field_4[index];
    hold(order->field_0, unit);
    order->field_4.field_0 = x;
    order->field_4.field_2 = y;
    order->field_4.field_4 = 0;
    order->field_c = number;
}

// 0x5784a0's, with the list's next out of line
static __forceinline Class_0072c744 *numbered(Class_00733b90 *part, int number)
{
    Type_00455890 *list = (Type_00455890 *)part->FUN_004cb610();
    int i = -1;
    while (list->FUN_00455890(&i)) {
        Class_0072c744 *building = building_at(&list->field_0, i);
        if (building->field_2f0 == number)
            return building;
    }
    return 0;
}

void Class_0073ab3c::FUN_0057ae90(int number, WORD x, WORD y)
{
    Class_0072dd94 *command = make_command(0x121);
    command->field_10[0] = (BYTE)x;
    command->field_10[1] = (BYTE)y;
    command->field_10[2] = 0;
    command->field_10[3] = DAT_009da990;
    Class_0072c744 *building = numbered(field_44, number);
    command->field_1c = building->field_10[0xdc / 4];
    building->FUN_005463a0_s346(command);
    if (field_44->field_8->field_2c == 3)
        field_e8++;
    add_order(&field_1c, 0, x, y, number);
    release(command);
}

// Whether a building can be asked for a unit
static __forceinline int is_free(Class_0072c744 *building)
{
    return building->field_150 == 0 && building->field_114 != 0 && !(building->field_4 & 8);
}

// The next that can after the index, of one kind or of two; 0 at the end
static __forceinline Class_0072c744 *free_building(Type_00455890 *list, int &i, int kind)
{
    while (list->FUN_00455890(&i)) {
        Class_0072c744 *building = building_at(&list->field_0, i);
        if (building->field_fc == kind && is_free(building))
            return building;
    }
    return 0;
}
static __forceinline Class_0072c744 *free_building(Type_00455890 *list, int &i, int kind,
                                                   int other)
{
    while (list->FUN_00455890(&i)) {
        Class_0072c744 *building = building_at(&list->field_0, i);
        if ((building->field_fc == kind || building->field_fc == other) && is_free(building))
            return building;
    }
    return 0;
}
static __forceinline Type_00455890 *buildings_of(Class_00733b90 *part)
{
    return (Type_00455890 *)part->FUN_004cb610();
}

// An array's Add for elements that are assigned out of line
static __forceinline void add_unit(Class_0073ab90 *array, const Type_0058f070 &order)
{
    int index = array->field_8;
    array->resize(index + 1);
    array->field_4[index].FUN_0058fff0(order);
}

int Class_0073ab3c::FUN_0057b690(int unused, int a, int role)
{
    int id = field_44->field_8->FUN_0046def0()->FUN_005759f0(role, 0);
    if (id == -1)
        return 0;
    Class_00732cc0 *record = field_44->field_8->field_58->FUN_0052d3a0(id);
    if (!record)
        return 0;
    Class_0072c744 *building;
    Type_00455890 *list;
    int i;
    if (record->field_c & 0x20) {
        list = buildings_of(field_44);
        i = -1;
        building = free_building(list, i, 5, 0x21);
    } else if (record->field_c & 2) {
        list = buildings_of(field_44);
        i = -1;
        building = free_building(list, i, 7);
    } else {
        list = buildings_of(field_44);
        i = -1;
        building = free_building(list, i, 6, 0x21);
    }
    if (!building)
        return 0;
    Class_0072dd94 *command = make_command(0x12e);
    command->field_10[0] = 1;
    command->field_18 = id;
    command->field_10[1] = 1;
    building->FUN_005463a0_s346(command);
    {
        Type_0058f070 order(building);
        order.field_8 = id;
        order.field_14 = a;
        order.field_4 = role;
        order.field_c = 0;
        add_unit(&field_30, order);
    }
    release(command);
    return 1;
}

void Class_0073ab3c::FUN_005855a0(Class_0073d150 *unit, WORD x, WORD y, int entry, int number)
{
    if (field_44->field_8->field_2c == 3) {
        Class_007372b8 *building = static_cast<Class_007372b8 *>(
                FUN_00475550(entry, field_44, 1));
        if (building->field_54)
            field_e8++;
        else
            field_e8 += 3;
        release(building);
    }
    if (unit)
        ++unit->field_8;
    add_order(&field_8, unit, x, y, number);
    release(unit);
}

void Class_0073ab3c::FUN_005856a0(unsigned x, unsigned y)
{
    if (field_44->field_8->field_4c == 2) {
        for (int i = 0; i < field_8.field_8; i++)
            if (field_8.field_4[i].field_4.field_0 == x
                && field_8.field_4[i].field_4.field_2 == y) {
                remove_at(&field_8, i);
                if (field_44->field_8->field_2c == 3)
                    field_e8 -= 3;
                return;
            }
    }
}

void Class_0073ab3c::FUN_00586120(Class_0072c744 *a, Class_0072c744 *building)
{
    if (field_44->field_8->field_4c == 2) {
        Inline_004127b0 at(building->field_24);
        unsigned y = at.field_2 >> 8;
        unsigned x = at.field_0 >> 8;
        for (int i = 0; i < field_1c.field_8; i++)
            if (field_1c.field_4[i].field_4.field_0 == x
                && field_1c.field_4[i].field_4.field_2 == y) {
                if (field_44->field_8->field_2c == 3)
                    field_e8--;
                remove_at(&field_1c, i);
                return;
            }
    }
}

void Class_0073ab3c::FUN_00585110(Class_0072c744 *building)
{
    FUN_005857b0(high_byte(building->field_24.field_0), high_byte(building->field_24.field_2), building);
}

// 0x5784a0's, inline
static __forceinline void remove_by_call(Class_0072bcd4 *array, int index)
{
    int move = array->field_8 - (index + 1);
    Class_0073d150 **gone = &array->field_4[index];
    for (int count = 1; count; count--, gone++)
        FUN_00497010(gone);
    if (move)
        memcpy(&array->field_4[index], &array->field_4[index + 1], move * sizeof *array->field_4);
    array->field_8--;
}
static __forceinline bool next_live_call(Class_0072bcd4 **slot, int &index)
{
    if (!*slot)
        return false;
    if (index >= (*slot)->field_8)
        return false;
    ++index;
    while (index < (*slot)->field_8) {
        if ((*slot)->field_4[index]->field_4 & 1)
            return true;
        remove_by_call(*slot, index);
    }
    return false;
}
static __forceinline Class_0072c744 *find_numbered(Class_00733b90 *part, int number)
{
    Class_0072bcd4 **list = part->FUN_004cb610();
    int i = -1;
    while (next_live_call(list, i)) {
        Class_0072c744 *building = building_at(list, i);
        if (building->field_2f0 == number)
            return building;
    }
    return 0;
}

void Class_0073ab3c::FUN_005857b0(unsigned x, unsigned y, Class_0072c744 *building)
{
    if (field_44->field_8->field_4c == 2) {
        for (int i = 0; i < field_8.field_8; i++)
            if (field_8.field_4[i].field_4.field_0 == x
                && field_8.field_4[i].field_4.field_2 == y) {
                building->field_2f0 = field_8.field_4[i].field_c;
                remove_at(&field_8, i);
                if (field_44->field_8->field_2c == 3)
                    field_e8 -= 3;
                return;
            }
    }
    int kind = -1;
    switch (building->field_fc) {
    case 0:
        kind = 0x11;
        break;
    case 1:
    case 2:
        kind = 1;
        break;
    case 3:
        kind = 4;
        break;
    case 4:
        kind = 5;
        break;
    case 5:
        kind = 0xb;
        break;
    case 6:
        kind = 0xc;
        break;
    case 7:
        kind = 0xe;
        break;
    case 8:
        kind = 0x10;
        break;
    case 9:
        kind = 6;
        break;
    case 10:
        kind = 7;
        break;
    case 0xc:
        kind = 0xf;
        break;
    case 0xe:
    case 0xf:
        kind = 0x17;
        break;
    case 0x1f:
        kind = 8;
        break;
    case 0x21:
        kind = 0xd;
        break;
    }
    if (building->field_2f0 == 0 && kind >= 0) {
        int number = kind << 16;
        while (find_numbered(field_44, number))
            number++;
        building->field_2f0 = number;
    }
}

void Class_0073ab3c::FUN_00585ab0(Class_0072c744 *building)
{
    Class_0073a940 *level = field_44->FUN_004c82b0();
    level->field_20->FUN_005b5580(building);
    if (field_44->field_8->field_4c == 2) {
        for (int i = 0; i < field_30.field_8; i++)
            if (field_30.field_4[i].field_0 == building) {
                remove_at(&field_30, i);
                break;
            }
        FUN_0057c510(1);
    }
}

void Class_0073ab3c::FUN_00585be0(Class_0073d150 *unit)
{
    for (int i = 0; i < field_d4.field_8; i++)
        if (field_d4.field_4[i] == unit) {
            if (field_d4.field_8 > 1)
                hold(field_d4.field_4[i], field_d4.field_4[field_d4.field_8 - 1]);
            set_size_held(&field_d4, (Held_0073d150 *)0, field_d4.field_8 - 1, -1, 1);
            return;
        }
}

void Class_0073ab3c::FUN_00585ed0(Class_0072b6fc *vehicle)
{
    Class_0073a940 *level = field_44->FUN_004c82b0();
    level->field_20->FUN_005b5560(vehicle);
    if (field_44->field_8->field_4c != 2) {
        FUN_00585be0(vehicle);
        return;
    }
    int i;
    for (i = 0; i < field_d4.field_8; i++)
        if (vehicle == field_d4.field_4[i]) {
            ((Class_0072bcd4 *)&field_d4)->remove_at(i);
            break;
        }
    for (i = 0; i < field_5c.field_8; i++)
        if (vehicle == field_5c.field_4[i]) {
            remove_deleting(&field_5c, i);
            break;
        }
    for (i = 0; i < field_8.field_8; i++)
        if (field_8.field_4[i].field_0 == vehicle
            || field_8.field_4[i].field_0 && !(field_8.field_4[i].field_0->field_4 & 2)) {
            remove_at(&field_8, i);
            i--;
        }
}

// --- its units -----------------------------------------------------------------

// The resources in a tile (0x583fd0 hands the function on)
extern "C" int __stdcall FUN_005850f0(int unused, const int *x, const int *y)
{
    return DAT_009bc8b8[*y][*x];
}

Type_0058f470 *Type_0058f470::FUN_0057d380()
{
    field_c = 0;
    return this;
}

Class_00733b90 *Class_0073ab3c::FUN_00580650()
{
    if (field_ec >= 0 && (field_1c4 & 0x8000000)) {
        Class_0073a940 *level = field_44->FUN_004c82b0();
        Class_00730a1c *enemy = DAT_00767a6c[field_ec];
        return enemy->FUN_0046ded0(level_index(level));
    }
    return 0;
}

// An element let go of by its deleting destructor (0x404820, its flags 0),
// and the rest moved down
template <class A>
static __forceinline void remove_by_deleting(A *array, int index)
{
    int move = array->field_8 - (index + 1);
    Type_00404820 *gone = (Type_00404820 *)&array->field_4[index];
    for (int count = 1; count; count--, gone++)
        gone->FUN_00404820(0);
    if (move)
        memcpy(&array->field_4[index], &array->field_4[index + 1], move * sizeof *array->field_4);
    array->field_8--;
}

static __forceinline Class_0073619c *patroller(Class_0073ab3c *ai, int index)
{
    return (Class_0073619c *)ai->field_70.field_4[index];
}

static __forceinline int clamped(int value, int least, int most)
{
    return value < least ? least : value > most ? most : value;
}

static __forceinline void add_wanted(Class_0073ab70 *array, const Type_0057d6b0 &wanted)
{
    int index = array->field_8;
    array->resize(index + 1);
    array->field_4[index] = wanted;
}

void Class_0073ab3c::FUN_00580070()
{
    if (!(field_1cc & 2))
        return;
    int i;
    for (i = 0; i < field_70.field_8; i++)
        if (!(field_70.field_4[i]->field_4 & 2)) {
            remove_by_deleting(&field_70, i);
            i--;
        }
    if (!(field_1c8 & 8))
        return;
    int patrolling = field_70.field_8;
    int count = 0;
    for (i = 0; i < field_30.field_8; i++)
        if (field_30.field_4[i].field_4 == 5)
            count++;
    for (i = 0; i < field_1e4.field_8; i++)
        if (field_1e4.field_4[i].field_4 == 5)
            count++;
    if (count + patrolling < 4) {
        Type_0057d6b0 wanted;
        wanted.field_0 = -1;
        wanted.field_4 = 5;
        add_wanted(&field_1e4, wanted);
    }
    for (i = 0; i < field_70.field_8; i++) {
        if (patroller(this, i)->field_fc.field_0 == 0 && patroller(this, i)->field_d4 == 0) {
            Class_0072dd94 *command = make_command(0x5e);
            {
                int most = patroller(this, i)->FUN_0049bd90_s93();
                int least = patroller(this, i)->FUN_0049bd90_s91();
                command->field_10[0] = clamped((high_byte(patroller(this, i)->field_24.field_0)) - 4
                    + next_random() % 8, least, most);
            }
            {
                int most = patroller(this, i)->FUN_0049bd90_s94();
                int least = patroller(this, i)->FUN_0049bd90_s92();
                command->field_10[1] = clamped((high_byte(patroller(this, i)->field_24.field_2)) - 4
                    + next_random() % 8, least, most);
            }
            command->field_10[2] = 0;
            patroller(this, i)->FUN_005463a0_s346(command);
            release(command);
        }
    }
}

// While 0 the enemies it chooses are players the computer doesn't play,
// and otherwise only players it does
extern "C" int DAT_009da98c;

// The two natives' own code (src/natives_player.cpp), inline here
static __forceinline void make_diplomacy(WORD type, const char *name, Class_00733b90 *player,
                                         Class_00733b90 *other)
{
    if (player && other) {
        Class_0072dd94 *command = make_command(type);
        command->field_10[0] = (BYTE)number_of(player);
        command->field_10[1] = (BYTE)number_of(other);
        player->FUN_004c96e0(command);
        release(command);
        return;
    }
    ReportScriptError_X(name, player, SHOWN_ADDRESS(other));
}

static __forceinline int may_be_enemy(Class_00733b90 *part)
{
    if (DAT_009da98c)
        return part && part->field_8->field_4c == 2;
    return part && part->field_8->field_4c != 2;
}

void Class_0073ab3c::FUN_0057e850()
{
    if (field_ec >= 0) {
        Class_0073a940 *level = field_44->FUN_004c82b0();
        Class_00730a1c *player = DAT_00767a6c[field_ec];
        Class_00733b90 *part;
        if (!player || !(part = player->FUN_0046ded0(level_index(level)))
            || !(part->FUN_004c8ff0()->field_1c4 & 1))
            field_ec = -1;
    }
    if ((field_1c8 & 0x10) && field_ec < 0) {
        Class_0073a940 *level = field_44->FUN_004c82b0();
        Class_00733b90 *enemy = 0;
        for (int i = 0; i < 16; i++) {
            if (!DAT_00767a6c[i])
                continue;
            Class_00733b90 *part = DAT_00767a6c[i]->FUN_0046ded0(level_index(level));
            int allowed = may_be_enemy(part);
            if (part && part != field_44 && allowed && (field_ec < 0 || (next_random() & 1))) {
                enemy = part;
                field_ec = i;
            } else if (!DAT_009da98c && part->field_8->field_4c == 2 && part != field_44
                       && (field_1c8 & 0x20)) {
                make_diplomacy(0x15a, DAT_00749a98, field_44, part);
            }
        }
        make_diplomacy(0x159, DAT_00749a8c, field_44, enemy);
    }
}

int Class_0073ab3c::FUN_005806b0()
{
    if (field_ec >= 0 && (field_1c4 & 0x8000000)) {
        Class_0073a940 *level = field_44->FUN_004c82b0();
        Class_00730a1c *player = DAT_00767a6c[field_ec];
        Class_00733b90 *enemy = player->FUN_0046ded0(level_index(level));
        if (enemy) {
            Class_0072bcd4 **list = enemy->FUN_004c8ff0()->field_44->FUN_004cb610();
            int count = 0;
            int i = -1;
            while (next_live_deleting(list, i))
                if ((building_at(list, i)->field_2f0 & 0xffff0000) == 0xf0000)
                    count++;
            if (count)
                return count;
        }
    }
    return 1;
}

int Class_0073ab3c::FUN_00583aa0(Class_00733c60 *groups, int most)
{
    int chosen = -1;
    int count = groups->field_8;
    int i;
    for (i = 0; i < count; i++) {
        if (!groups->field_4[i])
            return -1;
        int units = groups->field_4[i]->field_114.field_8;
        if ((chosen == -1 || units > 0) && units < 100000 && units < most
            && !(groups->field_4[i]->field_154 & 0x10))
            chosen = i;
    }
    if (chosen >= 0)
        return chosen;
    for (i = 0; i < count; i++) {
        if (!groups->field_4[i])
            return -1;
        int units = groups->field_4[i]->field_114.field_8;
        if ((chosen == -1 || units > 0) && units < 100000 && units < most)
            chosen = i;
    }
    return chosen;
}

void Class_0073ab3c::FUN_00583b40(Class_00733594 *group, Class_0072b6fc *vehicle, int index)
{
    vehicle->FUN_0040df00(group, 1);
    group->FUN_004c5160();
    if (index >= 0 && index < field_f0.field_8) {
        Class_0072dd94 *command = make_command(7);
        command->field_10[0] = (BYTE)field_f0.field_4[index].field_0;
        command->field_10[1] = (BYTE)field_f0.field_4[index].field_2;
        command->field_10[2] = (BYTE)field_f0.field_4[index].field_4;
        group->FUN_005463a0_s346(command);
        release(command);
    }
}

void Class_0073ab3c::FUN_00583bf0(Class_00733c60 *first, Class_00733c60 *second,
                                  Class_0072b6fc *vehicle, int most)
{
    int i = FUN_00583aa0(first, most);
    int j = FUN_00583aa0(second, most);
    if (j == -1) {
        if (i != -1)
            FUN_00583b40(first->field_4[i], vehicle, i);
    } else if (i == -1) {
        FUN_00583b40(second->field_4[j], vehicle, i);
    } else {
        Class_00733594 *other = second->field_4[j];
        Class_00733594 *group = first->field_4[i];
        if (group->field_114.field_8 < other->field_114.field_8)
            FUN_00583b40(group, vehicle, i);
        else
            FUN_00583b40(other, vehicle, -1);
    }
}

int Class_0073ab3c::FUN_00583ca0(Class_0072b6fc *vehicle, Class_00733c60 *first,
                                 Class_00733c60 *second)
{
    if (((Class_0073118c *)vehicle->FUN_005463a0(0))->field_6c & 8) {
        int i;
        for (i = 0; i < first->field_8; i++)
            if (!first->field_4[i]->FUN_0049bd90_s134() && first->field_4[i]->field_114.field_8
                && !(first->field_4[i]->field_154 & 0x10)) {
                vehicle->FUN_0040df00(first->field_4[i], 1);
                return 1;
            }
        for (i = 0; i < second->field_8; i++)
            if (!second->field_4[i]->FUN_0049bd90_s134() && second->field_4[i]->field_114.field_8) {
                vehicle->FUN_0040df00(second->field_4[i], 1);
                return 1;
            }
        for (i = 0; i < first->field_8; i++)
            if (!first->field_4[i]->FUN_0049bd90_s134()) {
                vehicle->FUN_0040df00(first->field_4[i], 1);
                return 1;
            }
        for (i = 0; i < second->field_8; i++)
            if (!second->field_4[i]->FUN_0049bd90_s134()) {
                vehicle->FUN_0040df00(second->field_4[i], 1);
                return 1;
            }
    }
    return 0;
}

int Class_0073ab3c::FUN_00583e10(Class_0072b6fc *vehicle, Class_00733c60 *first,
                                 Class_00733c60 *second)
{
    if (((Class_0073118c *)vehicle->FUN_005463a0(0))->field_6c & 6) {
        int i;
        for (i = 0; i < second->field_8; i++)
            if (!second->field_4[i]->FUN_0049bd90_s133() && !second->field_4[i]->FUN_0049bd90_s132()
                && second->field_4[i]->field_114.field_8) {
                vehicle->FUN_0040df00(second->field_4[i], 1);
                return 1;
            }
        for (i = 0; i < first->field_8; i++)
            if (!first->field_4[i]->FUN_0049bd90_s133() && !first->field_4[i]->FUN_0049bd90_s132()
                && first->field_4[i]->field_114.field_8 && !(first->field_4[i]->field_154 & 0x10)) {
                vehicle->FUN_0040df00(first->field_4[i], 1);
                return 1;
            }
        for (i = 0; i < second->field_8; i++)
            if (!second->field_4[i]->FUN_0049bd90_s133()
                && !second->field_4[i]->FUN_0049bd90_s132()) {
                vehicle->FUN_0040df00(second->field_4[i], 1);
                return 1;
            }
        for (i = 0; i < first->field_8; i++)
            if (!first->field_4[i]->FUN_0049bd90_s133()
                && !first->field_4[i]->FUN_0049bd90_s132()) {
                vehicle->FUN_0040df00(first->field_4[i], 1);
                return 1;
            }
    }
    return 0;
}

int Class_0073ab3c::FUN_00586250(Class_00733c60 *groups)
{
    int units = 0;
    for (int i = 0; i < groups->field_8; i++)
        units += groups->field_4[i]->field_114.field_8;
    return units;
}

// --- a vehicle to fight with ---------------------------------------------------------------------

extern "C" const GUID DAT_00748e68, DAT_00748de8, DAT_00748dc8, DAT_00748d48;

// The best chassis for the role with the best the player has for its mounts:
// role 0xb of its third list, 0xd of its second, 8 only of some
int Class_0073aa64::FUN_00576920(int id, int role)
{
    int shields = 0;
    for (int level = 0; level < 4; level++) {
        Class_00733b90 *part = field_8->FUN_0046ded0(level);
        if (part)
            shields = part->FUN_004c8ff0()->field_1c8 & 0x80;
    }
    Class_00732cc0 record;
    record.FUN_004b9140();
    Class_0072cd70 *made = &field_8->FUN_0046dee0()->field_1b4[0];
    Class_0072cd70 *parts = &field_8->FUN_0046dee0()->field_1b4[3];
    if (role == 0xb)
        made = &field_8->FUN_0046dee0()->field_1b4[2];
    else if (role == 0xd)
        made = &field_8->FUN_0046dee0()->field_1b4[1];
    unsigned best = 0;
    int armed = 0;                      // (the original's: kept from one to the next without mounts)
    int found = 0;
    int chance = 0;
    if (field_8->field_4c == 2)
        chance = 30;
    int i = made->field_8 - 1;
    int b = next_random() % 3 ? 1 : 2;
    for (; i >= 0; i--) {
        Class_00732cc0 tried;
        tried.FUN_004b9140();
        unsigned worth = 0;
        int chassis = made->field_4[i];
        tried.field_8 = chassis;
        Type_00550230 *values = values_of(chassis);
        if (role == 0xd ? !value(values, 0x23) : role == 0xb && !value(values, 0x25)) {
            tried.FUN_004b9460();
            continue;
        }
        unsigned kind = value(values, 0);
        if ((kind & 0x8c00101) == 0x8c00101 || (kind & 0x2c00101) == 0x2c00101
            || (kind & 0x4c00101) == 0x4c00101 || (kind & 0x1c00101) == 0x1c00101
            || role == 8 && !value(values, 0x1f)) {
            tried.FUN_004b9460();
            continue;
        }
        for (int slot = 0; slot < 4; slot++) {
            unsigned mask = value(values, 0x1b + slot);
            if (!mask)
                continue;
            unsigned its_worth;
            armed = 1;
            int index = FUN_00576620(mask, &its_worth, chance, b);
            if (index == -1) {
                armed = 0;
                break;
            }
            tried.field_2c[slot].field_0 = parts->field_4[index];
            worth += its_worth;
            mask = value(values_of(parts->field_4[index]), 16);
            if (mask) {
                index = FUN_00576620(mask, &its_worth, chance, b);
                if (index == -1) {
                    armed = 0;
                    break;
                }
                tried.field_2c[slot].field_4 = parts->field_4[index];
                worth += its_worth;
            }
        }
        worth = value(values, 14) * 100 / (100 - value(values, 16)) * (worth / 1000);
        if (shields)
            tried.field_18 = field_8->FUN_0046dee0()->FUN_0052d690(chassis);
        if (field_8->field_4c == 2)
            worth = next_random() % 200 * worth / 100;
        if (armed && worth > best) {
            best = worth;
            record = tried;
            found = 1;
        }
        tried.FUN_004b9460();
    }
    if (!found) {
        record.FUN_004b9460();
        return -1;
    }
    if (field_8->field_4c == 2) {
        if (role == 0xb)
            record.field_1c = DAT_00748e68;
        else
            record.field_1c = DAT_00748de8;
    } else if (role == 0xb)
        record.field_1c = DAT_00748dc8;
    else
        record.field_1c = DAT_00748d48;
    RETURN_RECORDED
}
