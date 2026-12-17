// The parameter database's lookups and the schema's check (src/params.h;
// docs/FORMATS.md, "What the values are")
#include "params.h"

// The value at a byte offset into an entry's values (the schema's offsets)
static __forceinline Type_00550230 *at(Type_00550230 *values, unsigned offset)
{
    return (Type_00550230 *)((char *)values + offset);
}

// An entry's id by its name, or -1 (the names' map, built by 0x4ba3d0)
int Class_00732cd4::FUN_004ba660(const char *name)
{
    Type_004ba660 *entry = field_40.find(name);
    if (entry)
        return entry->field_c;
    return -1;
}

// An item's index by its name, case blind, or -1
int Class_00732cd4::FUN_004ba6b0(const char *name)
{
    int count = field_18.field_8;
    for (int i = 0; i < count; i++) {
        const char *item = field_18.field_4[i].field_1c;
        if (!_stricmp(item, name))
            return i;
    }
    return -1;
}

// Whether every object's entry of the kind has the struct's words: exactly
// size / 4 for the kind itself, at least that for a kind built on it
extern "C" int __stdcall FUN_004bd6b0(Class_00732cd4 *db, unsigned kind, unsigned size)
{
    int ok = 1;
    int groups = db->field_4.field_8;
    for (int i = 0; i < groups; i++) {
        Class_00730f78 *group = db->field_4.at(i);
        int type = group->field_8;
        if (type == 7 || type == 8 || type == 10 || type == 9)
            continue;
        int entries = group->field_c;
        for (int j = 0; j < entries; j++) {
            Class_00738318 *entry = group->entry((WORD)j);
            unsigned bits = entry->field_18->word;
            if ((bits & kind) == kind) {
                if (bits == kind) {
                    if ((unsigned)entry->field_10 != size >> 2)
                        ok = 0;
                } else if (entry->field_10 < (int)(size >> 2))
                    ok = 0;
            }
        }
    }
    return ok;
}

// Each object's entry of the kind: the name at one offset resolved to its
// entry's id at the other (-1 for no name, or a name of no entry, which
// fails)
extern "C" int __stdcall FUN_004bd790(Class_00732cd4 *db, unsigned kind, unsigned name_at,
                                      unsigned id_at)
{
    int ok = 1;
    int groups = db->field_4.field_8;
    for (int i = 0; i < groups; i++) {
        Class_00730f78 *group = db->field_4.at(i);
        int type = group->field_8;
        if (type == 7 || type == 8 || type == 10 || type == 9)
            continue;
        int entries = group->field_c;
        for (int j = 0; j < entries; j++) {
            Type_00550230 *values = group->entry((WORD)j)->field_18;
            if ((values->word & kind) == kind) {
                if (at(values, name_at)->text) {
                    int id = db->FUN_004ba660(at(values, name_at)->text);
                    if (id != -1)
                        at(values, id_at)->word = id;
                    else {
                        ok = 0;
                        at(values, id_at)->word = (unsigned)-1;
                    }
                } else
                    at(values, id_at)->word = (unsigned)-1;
            }
        }
    }
    return ok;
}

// The same for every entry of the groups of a type
extern "C" int __stdcall FUN_004bd890(Class_00732cd4 *db, int type, unsigned name_at,
                                      unsigned id_at)
{
    int ok = 1;
    int groups = db->field_4.field_8;
    for (int i = 0; i < groups; i++) {
        Class_00730f78 *group = db->field_4.at(i);
        if (group->field_8 != type)
            continue;
        int entries = group->field_c;
        for (int j = 0; j < entries; j++) {
            Class_00738318 *entry = group->entry((WORD)j);
            Type_00550230 *values = entry->field_18;
            if (at(values, name_at)->text) {
                int id = db->FUN_004ba660(at(values, name_at)->text);
                if (id != -1)
                    at(values, id_at)->word = id;
                else {
                    ok = 0;
                    at(values, id_at)->word = (unsigned)-1;
                }
            } else
                at(values, id_at)->word = (unsigned)-1;
        }
    }
    return ok;
}

// The loaded entries checked against the schema, once (0x4b9d40's last
// step): the sizes, then the names resolved to ids; the names to resolve
// are given back after. True if all of it held.
extern "C" BOOL __stdcall FUN_004bd4e0(Class_00732cd4 *db)
{
    BOOL failed = 0;
    if (DAT_0076cedc)
        return 0;
    DAT_0076cedc = 1;
    int sizes = DAT_0076cec8.field_8;
    for (int i = 0; i < sizes; i++) {
        if (!DAT_0076cec8.field_4[i].field_0)
            failed |= !FUN_004bd6b0(db, DAT_0076cec8.field_4[i].field_4,
                                    DAT_0076cec8.field_4[i].field_8);
        else if (DAT_0076cec8.field_4[i].field_4 != 10 && DAT_0076cec8.field_4[i].field_4 != 8) {
            int ok = 1;
            int groups = db->field_4.field_8;
            for (int g = 0; g < groups; g++) {
                Class_00730f78 *group = db->field_4.at(g);
                if ((unsigned)group->field_8 != DAT_0076cec8.field_4[i].field_4)
                    continue;
                int entries = group->field_c;
                for (int j = 0; j < entries; j++)
                    if ((unsigned)group->entry((WORD)j)->field_10
                        != DAT_0076cec8.field_4[i].field_8 >> 2)
                        ok = 0;
            }
            failed |= !ok;
        }
    }
    int refs = DAT_0076ceb0.field_8;
    for (int k = 0; k < refs; k++) {
        if (!DAT_0076ceb0.field_4[k].field_0)
            failed |= !FUN_004bd790(db, DAT_0076ceb0.field_4[k].field_4,
                                    DAT_0076ceb0.field_4[k].field_8, DAT_0076ceb0.field_4[k].field_c);
        else
            failed |= !FUN_004bd890(db, DAT_0076ceb0.field_4[k].field_4,
                                    DAT_0076ceb0.field_4[k].field_8, DAT_0076ceb0.field_4[k].field_c);
    }
    DAT_0076cec8.FUN_004bd970(0, -1, 1);
    if (DAT_0076ceb0.field_4) {
        FUN_0071e2bc(DAT_0076ceb0.field_4);
        DAT_0076ceb0.field_4 = 0;
    }
    DAT_0076ceb0.field_c = 0;
    DAT_0076ceb0.field_8 = 0;
    return !failed;
}
