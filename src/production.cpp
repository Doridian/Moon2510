// The production records (Class_00732cc0) and the designs they're made from
// (Type_004b9770; src/production.h), the arrays that hold them, and a
// player's research and production (Class_00735134, src/research.h): which
// parameter entries it has, by its research items, and the records of what
// it can produce with them.
#include <windows.h>
#include <string.h>
#include "production.h"
#include "effects.h"
#include "params.h"
#include "player.h"

// An entry's values, by its id
static __forceinline const Type_00550230 *values(int id)
{
    return DAT_00767ac0.field_4.field_4[id >> 16].field_10[id & 0xffff].field_18;
}

// Whether a string is the text, inline (its operator ==)
static __forceinline int is_text(const Type_006fe590 &string, const char *text)
{
    unsigned length = strlen(text);
    if (length != string.field_0->field_8)
        return 0;
    return strcmp(string.field_0->field_c, text) == 0;
}

// The order of the sorted arrays (0x4389c0)
extern "C" int __stdcall FUN_004389c0(const int *element, int value);

// A sorted array's constructor, inline but for its base's
static __forceinline void construct(Class_0072cd70 &array)
{
    array.FUN_004389e0(FUN_004389c0);
    set_vftable(&array, &Class_0072cd70::vftable);
}

// What a part holds in its own first place, or 0
static __forceinline Class_00730aec *held(Class_00730aec *part)
{
    return (Class_00730aec *)part->FUN_005463a0(0);
}

Class_00732cc0 *Class_00732cc0::FUN_004b9140()
{
    init_name();
    field_c = 0;
    field_10 = 0;
    field_14 = 0;
    set_vftable(this, &vftable);
    field_4 = -1;
    field_8 = -1;
    field_18 = -1;
    for (int i = 0; i < 4; i++) {
        field_2c[i].field_0 = -1;
        field_2c[i].field_4 = -1;
    }
    field_1c = DAT_0073ded8;
    return this;
}

Class_00732cc0 *Class_00732cc0::FUN_004b9210(const Type_004b9770 *design)
{
    init_name();
    set_vftable(this, &vftable);
    field_4 = -1;
    field_c = 0;
    field_10 = 0;
    field_14 = 0;
    field_8 = design->field_0;
    field_18 = design->field_4;
    field_1c = design->field_8;
    for (int i = 0; i < 4; i++) {
        field_2c[i].field_0 = design->field_18[i].field_8;
        field_2c[i].field_4 = design->field_18[i].field_10;
    }
    share(field_4c, design->field_68);
    return this;
}

// From a unit there is: its entry, its shield and what's in each of its
// places; with no unit, an empty one
Class_00732cc0 *Class_00732cc0::FUN_004b92c0(Class_0072b6fc *unit)
{
    init_name();
    set_vftable(this, &vftable);
    if (!unit) {
        Class_00732cc0 empty;
        *this = *empty.FUN_004b9140();
        empty.destruct();
        return this;
    }
    field_4 = -1;
    field_c = 0;
    field_10 = 0;
    field_14 = 0;
    field_8 = unit->field_c;
    field_18 = unit->field_b0;
    for (int i = 0; i < 4; i++) {
        Class_00730aec *part = (Class_00730aec *)unit->FUN_005463a0(i);
        if (part) {
            if ((part->FUN_00404110() & 0x1002) == 0x1002) {
                Class_0073832c *mount = (Class_0073832c *)part;
                field_2c[i].field_0 = mount->FUN_00550f10();
                field_2c[i].field_4 = mount->FUN_00550f50();
            } else {
                field_2c[i].field_0 = part->field_c;
                if (part->FUN_005463a0(0))
                    field_2c[i].field_4 = ((Class_00730aec *)part->FUN_005463a0(0))->field_c;
                else
                    field_2c[i].field_4 = -1;
            }
        } else {
            field_2c[i].field_0 = -1;
            field_2c[i].field_4 = -1;
        }
    }
    return this;
}

void Class_00732cc0::FUN_004b9460()
{
    destruct();
}

Class_00732cc0 *Class_00732cc0::FUN_004b91c0(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00732cc0::FUN_004b9490(Class_0073d078 *stream)
{
    read(stream, field_4);
    FUN_00476ea0(stream, &field_8);
    read(stream, field_c);
    read(stream, field_10);
    read(stream, field_14);
    read(stream, field_18);
    read(stream, field_1c);
    for (int i = 0; i < 4; i++) {
        FUN_00476ea0(stream, &field_2c[i].field_0);
        FUN_00476ea0(stream, &field_2c[i].field_4);
    }
    FUN_006ff0e0(stream, &field_4c);
    return 1;
}

int Class_00732cc0::FUN_004b9550(Class_0073d078 *stream)
{
    write(stream, field_4);
    FUN_00476f40(stream, field_8);
    write(stream, field_c);
    write(stream, field_10);
    write(stream, field_14);
    write(stream, field_18);
    stream->FUN_006f4990(&field_1c, sizeof field_1c);
    for (int i = 0; i < 4; i++) {
        FUN_00476f40(stream, field_2c[i].field_0);
        FUN_00476f40(stream, field_2c[i].field_4);
    }
    write_text(stream, field_4c.field_0->field_c);
    return 1;
}

int Class_00732cc0::FUN_004b9680(const Class_00732cc0 *other)
{
    if (field_8 != other->field_8)
        return 0;
    if (field_18 != other->field_18)
        return 0;
    for (int i = 0; i < 4; i++) {
        if (field_2c[i].field_0 != other->field_2c[i].field_0)
            return 0;
        if (field_2c[i].field_4 != other->field_2c[i].field_4)
            return 0;
    }
    return !memcmp(&field_1c, &other->field_1c, sizeof field_1c);
}

int Class_00732cc0::FUN_004b9700(const Type_004b9770 *design)
{
    if (field_8 != design->field_0)
        return 0;
    if (field_18 != design->field_4)
        return 0;
    for (int i = 0; i < 4; i++) {
        if (field_2c[i].field_0 != design->field_18[i].field_8)
            return 0;
        if (field_2c[i].field_4 != design->field_18[i].field_10)
            return 0;
    }
    return !memcmp(&field_1c, &design->field_8, sizeof field_1c);
}

Class_00732cc0 *Class_00732cc0::FUN_004d1fd0(const Class_00732cc0 *other)
{
    *this = *other;
    return this;
}

Type_004b9770 *Type_004b9770::FUN_004b9770()
{
    init_name();
    field_0 = -1;
    field_4 = -1;
    clear_places();
    return this;
}

// From a record: what it's built on and what's in its places, with what
// each place takes (the entry's +0x6c on) and what the equipment in it does
// (the equipment's +0x40)
Type_004b9770 *Type_004b9770::FUN_004b97c0(const Class_00732cc0 *record)
{
    init_name();
    field_0 = record->field_8;
    field_4 = record->field_18;
    field_8 = record->field_1c;
    share(field_68, record->field_4c);
    field_6c = 0;
    if (field_0 != -1) {
        const Type_00550230 *base = values(field_0);
        for (int i = 0; i < 4; i++) {
            field_18[i].field_8 = record->field_2c[i].field_0;
            field_18[i].field_10 = record->field_2c[i].field_4;
            field_18[i].field_0 = 0;
            field_18[i].field_4 = base[27 + i].word;
            if (field_18[i].field_4)
                field_18[i].field_0 |= 1;
            if (field_18[i].field_8 != -1) {
                field_18[i].field_0 |= 4;
                field_18[i].field_c = values(field_18[i].field_8)[16].word;
                if (field_18[i].field_c) {
                    field_18[i].field_0 |= 2;
                    if (field_18[i].field_10 != -1)
                        field_18[i].field_0 |= 8;
                }
            } else
                field_18[i].field_c = 0;
        }
    } else
        clear_places();
    return this;
}

int Class_0073832c::FUN_00550f10()
{
    if (field_70 == 2) {
        if (held(this))
            return held(this)->field_c;
    } else if (field_78 & 1)
        return field_7c;
    else if (field_78 & 2) {
        if (held(this))
            return held(this)->field_c;
    }
    return -1;
}

int Class_0073832c::FUN_00550f50()
{
    if (field_70 == 2) {
        if (held(this) && held(held(this)))
            return held(held(this))->field_c;
    } else if ((field_78 & 1) && (field_78 & 2))
        return field_80;
    else if (field_78 & 1) {
        if (held(this) && held(held(this)) && field_7c != -1) {
            const Type_00550230 *takes = values(field_7c);
            const DWORD *fits = held(held(this))->field_10;
            if (FUN_0052c2c0(takes[16].word, fits[15]))
                return held(held(this))->field_c;
        }
    } else if (field_78 & 2)
        return field_7c;
    return -1;
}

// --- the arrays -------------------------------------------------------------

int Class_00735110::FUN_00527d10(Class_0073d078 *stream)
{
    int count = 0, grow = 0;
    read(stream, count);
    read(stream, grow);
    if (grow != -1)
        field_10 = grow;
    remove_all();
    for (int i = 0; i < count; i++) {
        Class_00732cc0 record;
        record.FUN_004b9140();
        Class_00732cc0 *it = &record;
        if (!it->FUN_004b9490(stream))
            stream->field_8 = STATUS_MISUSE;
        add(record);
        record.FUN_004b9460();
    }
    return 1;
}

int Class_00735110::FUN_00527e90(Class_0073d078 *stream)
{
    write(stream, field_8);
    write(stream, field_10);
    for (int i = 0; i < field_8; i++)
        if (!field_4[i].FUN_004b9550(stream))
            stream->field_8 = STATUS_MISUSE;
    return 1;
}

void Class_00735110::FUN_00527f10(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

__forceinline void Class_00735110::destruct()
{
    set_vftable(this, &Class_00735120::vftable);
    if (field_4) {
        destruct_elements(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
}

void Class_00735110::FUN_0052e290()
{
    destruct();
}

Class_00735110 *Class_00735110::FUN_00528150(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0072cd70::FUN_0052e030(int value)
{
    return insert_grown(value);
}

int Class_0072cd70::FUN_0052e210(int value)
{
    int low = 0, high = field_8;
    while (low < high) {
        int middle = (low + high) / 2;
        if (field_14(&field_4[middle], value))
            low = middle + 1;
        else
            high = middle;
    }
    if (low >= field_8)
        return -1;
    if (field_14(&value, field_4[low]))
        return -1;
    return low;
}

// --- a player's research and production --------------------------------------

Class_00735134 *Class_00735134::FUN_005281c0()
{
    int i;
    set_vftable(this, &Class_0072b394::vftable);
    construct(field_c);
    construct(field_24);
    construct(field_3c);
    construct(field_54);
    construct(field_6c);
    for (i = 0; i < 4; i++)
        construct(field_94[i]);
    for (i = 0; i < 4; i++)
        construct(field_f4[i]);
    for (i = 0; i < 4; i++)
        field_154[i].FUN_004381b0();
    construct(field_1b4[0]);
    construct(field_1b4[1]);
    construct(field_1b4[2]);
    construct(field_1b4[3]);
    construct(field_1b4[4]);
    construct(field_1b4[5]);
    construct(field_1b4[6]);
    field_260[0].construct();
    field_260[1].construct();
    field_260[2].construct();
    field_260[3].construct();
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

void Class_00735134::FUN_005289b0(int level)
{
    field_84[level] = 1;
    field_94[level].copy(field_6c);
    field_f4[level].empty();
    field_154[level].empty();
}

void Class_00735134::FUN_00528a30(int level)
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

void Class_00735134::FUN_00529640(int item)
{
    if (field_c.index_of(item) == -1) {
        FUN_00529b80(item);
        FUN_00529f70(item);
    }
}

// The other player's research as this one's, if they're of a race: the
// items, the entries they give, and each level's buildings begun again
void Class_00735134::FUN_005296d0(Class_00730a1c *other)
{
    if (!other || other->field_2c != field_8)
        return;
    Class_00735134 *from = other->FUN_0046dee0();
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
    field_1b4[0].copy(from->field_1b4[0]);
    field_1b4[1].copy(from->field_1b4[1]);
    field_1b4[2].copy(from->field_1b4[2]);
    field_1b4[3].copy(from->field_1b4[3]);
    field_1b4[4].copy(from->field_1b4[4]);
    field_1b4[5].copy(from->field_1b4[5]);
    field_1b4[6].set_size(from->field_1b4[6].field_8);
    Class_0072cd70::copy_elements(field_1b4[6].field_4, from->field_1b4[6].field_4,
                                  from->field_1b4[6].field_8);
}

void Class_00735134::FUN_00529b80(int item)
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
    int count = DAT_00767ac0.field_18.field_8;
    for (int i = 0; i < count; i++) {
        if (i == item)
            continue;
        Class_00735bb0 *it = &DAT_00767ac0.field_18.field_4[i];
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
        if (field_54.index_of(i) == -1)
            field_24.insert(i);
        else
            field_3c.FUN_0052e030(i);
next:   ;
    }
}

int Class_00735134::FUN_0052bff0(int id)
{
    int i = find_in_group(field_1b4[5], id);
    if (i != -1)
        return field_1b4[5].field_4[i];
    return -1;
}

int Class_00735134::FUN_0052c060(int id)
{
    int i = find_in_group(field_1b4[6], id);
    if (i != -1)
        return field_1b4[6].field_4[i];
    return -1;
}

int Class_00735134::FUN_0052c0d0(int id)
{
    int i = find_in_group(field_1b4[3], id);
    if (i != -1)
        return field_1b4[3].field_4[i];
    i = find_in_group(field_1b4[4], id);
    if (i != -1)
        return field_1b4[4].field_4[i];
    return -1;
}

int Class_00735134::FUN_0052c1a0(int id)
{
    int i = find_in_group(field_1b4[0], id);
    if (i != -1)
        return field_1b4[0].field_4[i];
    i = find_in_group(field_1b4[2], id);
    if (i != -1)
        return field_1b4[2].field_4[i];
    i = find_in_group(field_1b4[1], id);
    if (i != -1)
        return field_1b4[1].field_4[i];
    return -1;
}

// Whether two masks go together: the same in bit 0, and one of the others
// in both
static __forceinline int fits_together(unsigned a, unsigned b)
{
    return !((a ^ b) & 1) && (a & b & ~1);
}

extern "C" int __stdcall FUN_0052c2c0(unsigned a, unsigned b)
{
    if ((a ^ b) & 1)
        return 0;
    return (a & b & ~1) != 0;
}

int Class_00735134::FUN_0052c2f0(Class_00732cc0 *record)
{
    Class_00732cc0 *like = FUN_0052d190(record);
    if (like)
        return like->field_4;
    return FUN_0052ab30(record);
}

void Class_00735134::FUN_0052c9e0(int id)
{
    int i, count;
    count = field_260[0].field_8;
    for (i = 0; i < count; i++) {
        if (field_260[0].field_4[i].field_4 == id) {
            field_260[3].add_called(field_260[0].field_4[i]);
            field_260[0].remove_at(i);
            return;
        }
    }
    count = field_260[1].field_8;
    for (i = 0; i < count; i++) {
        if (field_260[1].field_4[i].field_4 == id) {
            field_260[3].add_called(field_260[1].field_4[i]);
            field_260[1].remove_at(i);
            return;
        }
    }
    count = field_260[2].field_8;
    for (i = 0; i < count; i++) {
        if (field_260[2].field_4[i].field_4 == id) {
            field_260[3].add(field_260[2].field_4[i]);
            field_260[2].remove_at(i);
            return;
        }
    }
}

Class_00732cc0 *Class_00735134::FUN_0052d190(const Class_00732cc0 *record)
{
    int i, count;
    count = field_260[0].field_8;
    for (i = 0; i < count; i++)
        if (field_260[0].field_4[i].FUN_004b9680(record))
            return &field_260[0].field_4[i];
    count = field_260[1].field_8;
    for (i = 0; i < count; i++)
        if (field_260[1].field_4[i].FUN_004b9680(record))
            return &field_260[1].field_4[i];
    count = field_260[2].field_8;
    for (i = 0; i < count; i++)
        if (field_260[2].field_4[i].FUN_004b9680(record))
            return &field_260[2].field_4[i];
    return 0;
}

Class_00732cc0 *Class_00735134::FUN_0052d280(const Type_004b9770 *design)
{
    Class_00732cc0 record;
    Class_00732cc0 *found = FUN_0052d190(record.FUN_004b9210(design));
    record.FUN_004b9460();
    return found;
}

Class_00732cc0 *Class_00735134::FUN_0052d2b0(int id)
{
    return field_260[0].find(id);
}

Class_00732cc0 *Class_00735134::FUN_0052d300(int id)
{
    return field_260[1].find(id);
}

Class_00732cc0 *Class_00735134::FUN_0052d350(int id)
{
    return field_260[2].find(id);
}

Class_00732cc0 *Class_00735134::FUN_0052d3a0(int id)
{
    Class_00732cc0 *found = field_260[0].find(id);
    if (found)
        return found;
    found = field_260[1].find(id);
    if (found)
        return found;
    found = field_260[2].find(id);
    if (found)
        return found;
    return 0;
}

void Class_00735134::FUN_0052d460(unsigned fits, Class_0072b6a0 *out)
{
    if (out->field_8 > 0)
        out->field_8 = 0;
    int first = field_1b4[3].field_8;
    int count = field_1b4[4].field_8 + first;
    int in_first = 1;
    int k = 0;
    for (int i = 0; i < count; i++, k++) {
        if (i == first) {
            in_first = 0;
            k = 0;
        }
        int id = in_first ? field_1b4[3].field_4[k] : field_1b4[4].field_4[k];
        if (fits_together(DAT_00767ac0.values(id)[15].word, fits))
            out->add(id);
    }
}

unsigned Class_00735134::FUN_0052d690(int id)
{
    const Type_00550230 *entry = DAT_00767ac0.values(id);
    if (entry[25].word != (unsigned)-1) {
        int i = find_in_group(field_1b4[6], entry[25].word);
        if (i != -1 && field_1b4[6].field_4[i] != -1) {
            return min((unsigned)field_1b4[6].field_4[i] & 0xffff, entry[26].word);
        }
    }
    return (unsigned)-1;
}

int Class_00735134::FUN_0052df60(int item)
{
    Class_00735bb0 *it = &DAT_00767ac0.field_18.field_4[item];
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
void Class_00735134::FUN_0052d750(int level, const char *name, int enabled)
{
    int id = DAT_00767ac0.FUN_004ba660(name);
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
        field_154[level].insert(id);
        int i = field_94[level].index_of(id);
        if (i != -1) {
            field_94[level].remove_at(i);
            field_f4[level].insert(id);
        }
    }
}

// A research item held back or let through: the same, with field_54 the
// ones held back, field_24 those that can be researched, field_3c those
// that could be but are held back
void Class_00735134::FUN_0052db90(const char *name, int enabled)
{
    int item = DAT_00767ac0.FUN_004ba6b0(name);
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
        field_54.insert(item);
        int i = field_24.index_of(item);
        if (i != -1) {
            field_24.remove_at(i);
            field_3c.insert(item);
        }
    }
}

void __stdcall Class_00735134::FUN_0052a570(Class_0072cd70 *array, unsigned id)
{
    unsigned level = id & 0xffff;
    if (level != 0) {
        int before = (id & 0xffff0000) - 1 + level;
        int i = array->index_of(before);
        if (i != -1)
            array->field_4[i] = id;
    } else
        array->insert_grown(id);
}

// --- the records' sums --------------------------------------------------------

// Whether an id is an entry's: its group, and it in the group
static __forceinline int is_entry(int id)
{
    return id != -1 && (id >> 16) < DAT_00767ac0.field_4.field_8 &&
        (id & 0xffff) < DAT_00767ac0.field_4.field_4[id >> 16].field_c;
}

// Values 4 and 5 of its entry and of everything in its places added up, and
// value 0 of its shield's
void __stdcall Class_00735134::FUN_0052b1d0(Class_00732cc0 *record)
{
    if (!is_entry(record->field_8))
        return;
    const Type_00550230 *entry = DAT_00767ac0.values(record->field_8);
    record->field_10 = entry[5].word;
    record->field_14 = entry[4].word;
    for (int i = 0; i < 4; i++) {
        if (is_entry(record->field_2c[i].field_0)) {
            const Type_00550230 *part = DAT_00767ac0.values(record->field_2c[i].field_0);
            record->field_10 += part[5].word;
            record->field_14 += part[4].word;
        }
        if (is_entry(record->field_2c[i].field_4)) {
            const Type_00550230 *part = DAT_00767ac0.values(record->field_2c[i].field_4);
            record->field_10 += part[5].word;
            record->field_14 += part[4].word;
        }
    }
    if (record->field_18 != -1 && entry[25].word) {
        int shield = (entry[25].word & 0xffff0000) + record->field_18;
        if ((shield >> 16) < DAT_00767ac0.field_4.field_8 &&
            (shield & 0xffff) < DAT_00767ac0.field_4.field_4[shield >> 16].field_c)
            record->field_14 += DAT_00767ac0.values(shield)->word;
    }
}

// What a piece of equipment does, for a player: four numbers, each -1 for
// nothing (not decompiled)
extern "C" void __stdcall FUN_00455750(const Type_00550230 *values, int *a, int *b, int *c, int *d,
                                       Class_00735134 *player);

void Class_00735134::FUN_0052b390(const Class_00732cc0 *record, int *a, int *b, int *c, int *d)
{
    *a = -1;
    *b = -1;
    *c = -1;
    *d = -1;
    if (record->field_8 == -1)
        return;
    const Type_00550230 *entry = DAT_00767ac0.values(record->field_8);
    if ((entry->word & 0x8c00101) == 0x8c00101)
        *d = entry[52].word;
    for (int i = 0; i < 4; i++) {
        int add_a, most_b, most_c, add_d;
        if (record->field_2c[i].field_0 == -1)
            continue;
        const Type_00550230 *part = DAT_00767ac0.values(record->field_2c[i].field_0);
        if ((part->word & 0x102) == 0x102) {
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
        if (record->field_2c[i].field_4 == -1)
            continue;
        part = DAT_00767ac0.values(record->field_2c[i].field_4);
        if ((part->word & 0x102) == 0x102) {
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
unsigned __stdcall Class_00735134::FUN_0052b570(const Class_00732cc0 *record)
{
    unsigned bits;
    if (record->field_8 == -1)
        return 0;
    Class_00730f78 *group = &DAT_00767ac0.field_4.field_4[record->field_8 >> 16];
    switch (group->FUN_0047b1b0(record->field_8)) {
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
    if ((group->field_10[record->field_8 & 0xffff].field_18->word & 0x8c00101) == 0x8c00101)
        bits |= 0x10;
    else
        bits |= 0x20;
    for (int i = 0; i < 4; i++) {
        if (record->field_2c[i].field_0 == -1)
            continue;
        if (DAT_00767ac0.field_4.field_4[record->field_2c[i].field_0 >> 16].field_8 == 2)
            bits = bits & 0xf | 0x10;
        else if (!(bits & 0x10))
            bits |= 0x20;
        if (record->field_2c[i].field_4 == -1)
            continue;
        if (DAT_00767ac0.field_4.field_4[record->field_2c[i].field_4 >> 16].field_8 == 2)
            bits = bits & 0xf | 0x10;
        else if (!(bits & 0x10))
            bits |= 0x20;
    }
    return bits;
}

// A name put together of a record's entries' (0x52b650) or a design's
// (0x52baf0), through the language table (not decompiled)
extern "C" Type_006fe590 *__stdcall FUN_0052b650(Type_006fe590 *out, const Class_00732cc0 *record);
extern "C" Type_006fe590 *__stdcall FUN_0052baf0(Type_006fe590 *out, const Type_004b9770 *design);

void __stdcall Class_00735134::FUN_0052bf90(Type_004b9770 *design)
{
    Type_006fe590 name;
    share(design->field_68, *FUN_0052baf0(&name, design));
    name.release();
}

int Class_00735134::FUN_0052ab30(Class_00732cc0 *record)
{
    if (record->field_4c.field_0->field_8 == 0) {
        Type_006fe590 name;
        share(record->field_4c, *FUN_0052b650(&name, record));
        name.release();
    }
    record->field_4 = field_25c++;
    FUN_0052b1d0(record);
    record->field_c = FUN_0052b570(record);
    switch (record->field_c & 0xf) {
    case 2:
        field_260[2].insert_at_grown(0, *record);
        break;
    case 1:
    case 4:
        switch (record->field_c & 0xf0) {
        case 0x10:
            field_260[0].insert_at(0, *record);
            break;
        case 0x20:
            field_260[1].insert_at(0, *record);
            break;
        }
        break;
    }
    return record->field_4;
}

int Class_00735134::FUN_0052c320(Class_00732cc0 *record)
{
    int i, list;
    list = 0x10;
    i = field_260[0].index_of(record->field_4);
    if (i == -1) {
        list = 0x20;
        i = field_260[1].index_of(record->field_4);
    }
    if (i == -1) {
        list = 2;
        i = field_260[2].index_of(record->field_4);
    }
    if (i == -1)
        return 1;
    record->field_c = FUN_0052b570(record);
    FUN_0052b1d0(record);
    if (record->field_c & list) {
        if (list == 2)
            field_260[2].field_4[i] = *record;
        else if (list == 0x10)
            field_260[0].field_4[i] = *record;
        else if (list == 0x20)
            field_260[1].field_4[i] = *record;
        return 1;
    }
    if (list == 2)
        field_260[2].remove_at(i);
    else if (list == 0x10)
        field_260[0].remove_at(i);
    else if (list == 0x20)
        field_260[1].remove_at(i);
    switch (record->field_c & 0xf) {
    case 2:
        field_260[2].insert_at_called(0, *record);
        break;
    case 1:
    case 4:
        switch (record->field_c & 0xf0) {
        case 0x10:
            field_260[0].insert_at_called(0, *record);
            break;
        case 0x20:
            field_260[1].insert_at_called(0, *record);
            break;
        }
        break;
    }
    return 2;
}

// Moved within its list to another's place
void Class_00735134::FUN_0052cd30(int id, int other)
{
    Class_00735110 *list;
    int from = field_260[0].index_of(id), to;
    if (from != -1) {
        list = &field_260[0];
        to = field_260[0].index_of(other);
    } else {
        from = field_260[1].index_of(id);
        if (from != -1) {
            list = &field_260[1];
            to = field_260[1].index_of(other);
        } else {
            from = field_260[2].index_of(id);
            if (from == -1)
                return;
            list = &field_260[2];
            to = field_260[2].index_of(other);
        }
    }
    if (to == -1)
        return;
    Class_00732cc0 record;
    record.copy_construct(list->field_4[from]);
    list->remove_at(from);
    if (from > to)
        list->insert_at(to + 1, record);
    else
        list->insert_at_called(to, record);
    record.FUN_004b9460();
}

int __stdcall Class_00735134::FUN_005277b0(Class_00735134 *player, const Class_00732cc0 *from,
                                           Class_00732cc0 *to)
{
    Class_00732cc0 empty;
    *to = *empty.FUN_004b9140();
    empty.FUN_004b9460();
    if (from->field_8 == -1)
        return 0;
    to->field_8 = player->FUN_0052c1a0(from->field_8);
    if (to->field_8 == -1)
        return 0;
    const Type_00550230 *entry = DAT_00767ac0.values(to->field_8);
    int shield = -1;
    if (from->field_18 != -1) {
        shield = entry[25].word;
        if (shield == -1)
            return 0;
        int best = player->FUN_0052c060(shield);
        if (best == -1)
            return 0;
        shield = from->field_18;
        if ((best & 0xffff) < shield)
            return 0;
    }
    to->field_18 = shield;
    for (int i = 0; i < 4; i++) {
        if (from->field_2c[i].field_0 == -1)
            continue;
        if (entry[27 + i].word == 0)
            return 0;
        int part = player->FUN_0052c0d0(from->field_2c[i].field_0);
        to->field_2c[i].field_0 = part;
        if (part == -1)
            return 0;
        if (from->field_2c[i].field_4 != -1) {
            if (DAT_00767ac0.values(part)[16].word == 0)
                return 0;
            part = player->FUN_0052c0d0(from->field_2c[i].field_4);
            to->field_2c[i].field_4 = part;
            if (part == -1)
                return 0;
        }
    }
    to->field_1c = from->field_1c;
    share(to->field_4c, from->field_4c);
    return 1;
}

extern "C" int __stdcall FUN_005279e0(int id, int type, const Class_00732cc0 *record)
{
    if (type == 1)
        return record->field_8 == id;
    if (type == 2 || type == 6) {
        for (int i = 0; i < 4; i++)
            if (record->field_2c[i].field_0 == id || record->field_2c[i].field_4 == id)
                return 1;
        return 0;
    }
    if (record->field_8 != -1 && record->field_18 != -1)
        return DAT_00767ac0.values(record->field_8)[25].word == (unsigned)id;
    return 0;
}

extern "C" int __stdcall FUN_00527460(const Class_00732cc0 *a, const Class_00732cc0 *b)
{
    if ((a->field_8 ^ b->field_8) & 0xffff0000)
        return 0;
    for (int i = 0; i < 4; i++)
        if (((a->field_2c[i].field_0 ^ b->field_2c[i].field_0) & 0xffff0000) ||
            ((b->field_2c[i].field_4 ^ a->field_2c[i].field_4) & 0xffff0000))
            return 0;
    if (a->field_18 != b->field_18)
        return 0;
    if (memcmp(&a->field_1c, &b->field_1c, sizeof a->field_1c))
        return 0;
    if (!is_text(a->field_4c, b->field_4c.field_0->field_c))
        return 0;
    return 1;
}

// The index of the array's record like this one, or -1
static __forceinline int index_like(Class_00735110 *records, const Class_00732cc0 *record)
{
    int count = records->field_8;
    for (int i = 0; i < count; i++)
        if (FUN_00527460(record, &records->field_4[i]))
            return i;
    return -1;
}

extern "C" int __stdcall FUN_005273f0(int index, const Class_00732cc0 *record)
{
    if (index_like(&DAT_00789d54[index], record) != -1)
        return 1;
    return 0;
}

// An item given at the start, if there's one: named by value 0 of an entry
// of a special group (0x4ba790)
static __forceinline void start_with(Class_00735134 *research, int entry)
{
    const char *name = (const char *)DAT_00767ac0.FUN_004ba790(entry);
    if (name) {
        int item = DAT_00767ac0.FUN_004ba6b0(name);
        if (item != -1 && research->field_c.FUN_0052e210(item) == -1) {
            research->FUN_00529b80(item);
            research->FUN_00529f70(item);
        }
    }
}

// The kind of game, of which 2 is one with an item of its own here
extern "C" int DAT_00745420;

// Whether more than one level is loaded, or another than the first
static __forceinline int is_campaign()
{
    int i, count = 0;
    for (i = 0; i < 4; i++)
        if (DAT_00767aac[i])
            count++;
    if (count > 1)
        return 1;
    for (i = 1; i < 4; i++)
        if (DAT_00767aac[i])
            return 1;
    return 0;
}

void Class_00735134::FUN_005294e0()
{
    if (is_campaign())
        start_with(this, 1);
    else if (DAT_00745420 == 2) {
        start_with(this, 2);
        start_with(this, 3);
    } else {
        start_with(this, 2);
        start_with(this, 4);
    }
}
