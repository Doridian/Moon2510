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
static __forceinline int is_text(const LSType_00715ff0 &string, const WCHAR *text)
{
    if (lstrlenW(text) != string.field_0->field_8)
        return 0;
    return wcscmp(string.field_0->field_c, text) == 0;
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
    field_18 = unit->field_a8;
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
    LS_00716a40(stream, &field_4c);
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
    if (field_68 == 2) {
        if (held(this))
            return held(this)->field_c;
    } else if (field_70 & 1)
        return field_74;
    else if (field_70 & 2) {
        if (held(this))
            return held(this)->field_c;
    }
    return -1;
}

int Class_0073832c::FUN_00550f50()
{
    if (field_68 == 2) {
        if (held(this) && held(held(this)))
            return held(held(this))->field_c;
    } else if ((field_70 & 1) && (field_70 & 2))
        return field_78;
    else if (field_70 & 1) {
        if (held(this) && held(held(this)) && field_74 != -1) {
            const Type_00550230 *takes = values(field_74);
            const DWORD *fits = held(held(this))->field_10;
            if (FUN_0052c2c0(takes[16].word, fits[15]))
                return held(held(this))->field_c;
        }
    } else if (field_70 & 2)
        return field_74;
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
        if (field_c.index_of(i) != -1)
            goto next;
        if (field_54.index_of(i) == -1)
            field_24.insert(i);
        else
            field_3c.insert(i);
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
static __forceinline void put_entry(Class_0072cd70 &array, int id)
{
    int level = id & 0xffff;
    if (level) {
        int i = array.FUN_0052e210((id & 0xffff0000) - 1 + level);
        if (i != -1)
            array.field_4[i] = id;
    } else
        array.FUN_0052e030(id);
}

void Class_00735134::FUN_00529f70(int item)
{
    int groups = DAT_00767ac0.field_4.field_8;
    for (int g = 0; g < groups; g++) {
        Class_00730f78 *group = DAT_00767ac0.field_4.at(g);
        if (group->field_4 != field_8
            && (group->field_4 != 0 || (group->field_8 != 3 && group->field_8 != 7)))
            continue;
        int entries = group->field_c;
        for (int n = 0; n < entries; n++) {
            int id = (g << 16) + n;
            Class_00738318 *entry = &group->field_10[id & 0xffff];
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
                        int i = field_1b4[0].FUN_0052e210((id & 0xffff0000) - 1 + (id & 0xffff));
                        if (i != -1)
                            field_1b4[0].field_4[i] = id;
                    } else
                        field_1b4[0].insert(id);
                    FUN_0052a7e0(&field_260[0], id, 1);
                    FUN_0052a7e0(&field_260[1], id, 1);
                } else if (sort == 2) {
                    if (id & 0xffff) {
                        int i = field_1b4[1].FUN_0052e210((id & 0xffff0000) - 1 + (id & 0xffff));
                        if (i != -1)
                            field_1b4[1].field_4[i] = id;
                    } else
                        field_1b4[1].insert(id);
                    FUN_0052a7e0(&field_260[2], id, 1);
                } else if (sort == 3) {
                    put_entry(field_1b4[2], id);
                    FUN_0052a7e0(&field_260[0], id, 1);
                    FUN_0052a7e0(&field_260[1], id, 1);
                }
                break;
            }
            case 2:
                put_entry(field_1b4[3], id);
                FUN_0052a7e0(&field_260[0], id, 2);
                FUN_0052a7e0(&field_260[1], id, 2);
                FUN_0052a7e0(&field_260[2], id, 2);
                break;
            case 3:
                put_entry(field_1b4[5], id);
                break;
            case 4:
                FUN_0052a570(&field_6c, id);
                for (k = 0; k < 4; k++) {
                    if (!field_84[k])
                        continue;
                    if (field_154[k].FUN_0052e210(id) != -1)
                        field_f4[k].FUN_0052e030(id);
                    else
                        FUN_0052a570(&field_94[k], id);
                }
                break;
            case 6:
                put_entry(field_1b4[4], id);
                FUN_0052a7e0(&field_260[0], id, 6);
                FUN_0052a7e0(&field_260[1], id, 6);
                FUN_0052a7e0(&field_260[2], id, 6);
                break;
            case 7:
                put_entry(field_1b4[6], id);
                break;
            }
next:       ;
        }
    }
}

// What there is without research: the items that need none, the first
// entries of the groups that need none
void Class_00735134::FUN_00528a90(Class_00730a1c *player, int race)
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
    field_1b4[0].FUN_006c5cd0(0, -1, 1);
    field_1b4[1].FUN_006c5cd0(0, -1, 1);
    field_1b4[2].FUN_006c5cd0(0, -1, 1);
    field_1b4[3].FUN_006c5cd0(0, -1, 1);
    field_1b4[4].FUN_006c5cd0(0, -1, 1);
    field_1b4[5].FUN_006c5cd0(0, -1, 1);
    field_1b4[6].FUN_006c5cd0(0, -1, 1);
    field_260[0].FUN_00527f10(0, -1, 1);
    field_260[1].FUN_00527f10(0, -1, 1);
    field_260[2].FUN_00527f10(0, -1, 1);
    field_260[3].FUN_00527f10(0, -1, 1);
    int count = DAT_00767ac0.field_18.field_8;
    for (i = 0; i < count; i++) {
        Class_00735bb0 *it = &DAT_00767ac0.field_18.field_4[i];
        if ((it->field_8 != field_8 && it->field_8 != 0) || it->field_30 != 0)
            continue;
        if (field_54.index_of(i) == -1)
            field_24.insert(i);
        else
            field_3c.insert(i);
    }
    count = DAT_00767ac0.field_4.field_8;
    for (int g = 0; g < count; g++) {
        int id = g << 16;
        Class_00730f78 *group = &DAT_00767ac0.field_4.field_4[id >> 16];
        if (group->field_4 != field_8
            && (group->field_4 != 0 || (group->field_8 != 3 && group->field_8 != 7)))
            continue;
        if (group->field_10->field_8 != 0)
            continue;
        switch (group->field_8) {
        case 1:
            switch (group->FUN_0047b1b0(id)) {
            case 1:
                field_1b4[0].insert(id);
                break;
            case 2:
                field_1b4[1].insert(id);
                break;
            case 3:
                field_1b4[2].insert(id);
                break;
            }
            break;
        case 2:
            field_1b4[3].insert(id);
            break;
        case 3:
            field_1b4[5].insert(id);
            break;
        case 4:
            field_6c.FUN_0052e030(id);
            for (i = 0; i < 4; i++) {
                if (!field_84[i])
                    continue;
                if (field_154[i].FUN_0052e210(id) != -1)
                    field_f4[i].FUN_0052e030(id);
                else
                    FUN_0052a570(&field_94[i], id);
            }
            break;
        case 6:
            field_1b4[4].insert(id);
            break;
        case 7:
            field_1b4[6].insert(id);
            break;
        }
    }
}

void Class_00735134::FUN_0052a7e0(Class_00735110 *records, unsigned id, int kind)
{
    int level = id & 0xffff;
    if (!level)
        return;
    unsigned group = id & 0xffff0000;
    int count = records->field_8;
    for (int n = 0; n < count; n++) {
        Class_00732cc0 *record = &records->field_4[n];
        if (kind == 1) {
            if ((record->field_8 & 0xffff0000) != group)
                continue;
            LSType_00715ff0 name;
            FUN_0052b650(&name, record);
            record->field_8 = id;
            FUN_0052b1d0(record);
            if (name.is(record->field_4c.chars())) {
                LSType_00715ff0 made;
                share(record->field_4c, *FUN_0052b650(&made, record));
                made.release();
            }
            name.release();
        } else if (kind == 7) {
            const Type_00550230 *entry = DAT_00767ac0.values(record->field_8);
            if ((entry[0x64 / 4].word & 0xffff0000) != group)
                continue;
            int most = entry[0x68 / 4].word;
            if (level < most)
                record->field_18 = level;
            else
                record->field_18 = most;
            FUN_0052b1d0(record);
        } else {
            LSType_00715ff0 name;
            int changed = 0;
            int first = 0;
            name.init();
            for (int i = 0; i < 4; i++) {
                if ((record->field_2c[i].field_0 & 0xffff0000) == group) {
                    // The first place's is in the name
                    if (i == 0) {
                        LSType_00715ff0 old;
                        first = 1;
                        share(name, *FUN_0052b650(&old, record));
                        old.release();
                    }
                    record->field_2c[i].field_0 = id;
                    changed = 1;
                }
                if ((record->field_2c[i].field_4 & 0xffff0000) == group) {
                    record->field_2c[i].field_4 = id;
                    changed = 1;
                }
            }
            if (changed) {
                FUN_0052b1d0(record);
                if (first && name.is(record->field_4c.chars())) {
                    LSType_00715ff0 made;
                    share(record->field_4c, *FUN_0052b650(&made, record));
                    made.release();
                }
            }
            name.release();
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

void Class_00735134::FUN_0052b390(const Class_00732cc0 *record, int *a, int *b, int *c, int *d,
                                  int *e)
{
    *a = -1;
    *b = -1;
    *c = -1;
    *d = -1;
    *e = -1;
    if (record->field_8 == -1)
        return;
    const Type_00550230 *entry = DAT_00767ac0.values(record->field_8);
    if ((entry->word & 0x8c00101) == 0x8c00101)
        *e = entry[52].word;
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

// A text shared with a new empty one
static __forceinline void empty_text(LSType_00715ff0 &text)
{
    LSType_00715ff0 empty;
    empty.init();
    text.release();
    text.copy(&empty);
    empty.release();
}

// An entry's name in the player's language, by its id, or its group's short
// one: an empty text where there's none
static __forceinline void entry_name(LSType_00715ff0 &name, int id, const char *start, int first)
{
    if ((id & 0xffff) < DAT_00767ac0.field_4.field_4[id >> 16].field_c) {
        Type_006fe590 key;
        key.make(start);
        key.append(DAT_00767ac0.field_4.field_4[id >> 16].field_10[first ? 0 : id & 0xffff].field_4);
        if (!look_up_text(&name, key.field_0->field_c))
            empty_text(name);
        key.release();
    } else
        empty_text(name);
}

// What the two below do: the name of what's made, and the short one of what
// it has in its first place
static __forceinline LSType_00715ff0 *made_name(LSType_00715ff0 *out, int id, int part)
{
    LSType_00715ff0 name;
    name.init();
    if (id != -1) {
        entry_name(name, id, "translate", 0);
        if (part != -1) {
            LSType_00715ff0 other;
            other.init();
            entry_name(other, part, "translateShort", 1);
            if (other.field_0->field_8 != 0) {
                name.append(L' ');
                name.append(other.chars());
            }
            other.release();
        }
    }
    return name.give(out);
}

extern "C" LSType_00715ff0 *__stdcall FUN_0052b650(LSType_00715ff0 *out, const Class_00732cc0 *record)
{
    return made_name(out, record->field_8, record->field_2c[0].field_0);
}

extern "C" LSType_00715ff0 *__stdcall FUN_0052baf0(LSType_00715ff0 *out, const Type_004b9770 *design)
{
    return made_name(out, design->field_0, design->field_18[0].field_8);
}

void __stdcall Class_00735134::FUN_0052bf90(Type_004b9770 *design)
{
    LSType_00715ff0 name;
    share(design->field_68, *FUN_0052baf0(&name, design));
    name.release();
}

int Class_00735134::FUN_0052ab30(Class_00732cc0 *record)
{
    if (record->field_4c.field_0->field_8 == 0) {
        LSType_00715ff0 name;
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

// Nothing is given at the start here, but the call is still made
void Class_00735134::FUN_005294e0()
{
}
