// The parameter database's lookups and the schema's check (src/params.h;
// docs/FORMATS.md, "What the values are")
#include "params.h"

// The value at a byte offset into an entry's values (the schema's offsets)
static __forceinline ParameterValue *at(ParameterValue *values, unsigned offset)
{
    return (ParameterValue *)((char *)values + offset);
}

// An entry's id by its name, or -1
int ParameterDatabase::find_entry(const char *name)
{
    ParameterName *entry = ids_by_name.find(name);
    if (entry)
        return entry->entry_id;
    return -1;
}

// An item's index by its name, case blind, or -1
int ParameterDatabase::find_item(const char *name)
{
    int count = items.count;
    for (int i = 0; i < count; i++) {
        const char *item = items.elements[i].name;
        if (!_stricmp(item, name))
            return i;
    }
    return -1;
}

// Whether every object's entry of the kind has the struct's words: exactly
// size / 4 for the kind itself, at least that for a kind built on it
extern "C" int __stdcall check_sizes_of_kind(ParameterDatabase *db, unsigned kind, unsigned size)
{
    int ok = 1;
    int groups = db->groups.count;
    for (int i = 0; i < groups; i++) {
        ParameterGroup *group = db->groups.at(i);
        int type = group->entry_type;
        if (type == 7 || type == 8 || type == 10 || type == 9)
            continue;
        int entries = group->entry_count;
        for (int j = 0; j < entries; j++) {
            ParameterEntry *entry = group->entry((WORD)j);
            unsigned bits = entry->values->word;
            if ((bits & kind) == kind) {
                if (bits == kind) {
                    if ((unsigned)entry->value_count != size >> 2)
                        ok = 0;
                } else if (entry->value_count < (int)(size >> 2))
                    ok = 0;
            }
        }
    }
    return ok;
}

// Each object's entry of the kind: the name at one offset resolved to its
// entry's id at the other (-1 for no name, or a name of no entry, which
// fails)
extern "C" int __stdcall resolve_names_of_kind(ParameterDatabase *db, unsigned kind, unsigned name_at,
                                               unsigned id_at)
{
    int ok = 1;
    int groups = db->groups.count;
    for (int i = 0; i < groups; i++) {
        ParameterGroup *group = db->groups.at(i);
        int type = group->entry_type;
        if (type == 7 || type == 8 || type == 10 || type == 9)
            continue;
        int entries = group->entry_count;
        for (int j = 0; j < entries; j++) {
            ParameterValue *values = group->entry((WORD)j)->values;
            if ((values->word & kind) == kind) {
                if (at(values, name_at)->text) {
                    int id = db->find_entry(at(values, name_at)->text);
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
extern "C" int __stdcall resolve_names_of_type(ParameterDatabase *db, int type, unsigned name_at,
                                               unsigned id_at)
{
    int ok = 1;
    int groups = db->groups.count;
    for (int i = 0; i < groups; i++) {
        ParameterGroup *group = db->groups.at(i);
        if (group->entry_type != type)
            continue;
        int entries = group->entry_count;
        for (int j = 0; j < entries; j++) {
            ParameterEntry *entry = group->entry((WORD)j);
            ParameterValue *values = entry->values;
            if (at(values, name_at)->text) {
                int id = db->find_entry(at(values, name_at)->text);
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

// The loaded entries checked against the schema, once, as the last step of
// loading them: the sizes, then the names resolved to ids; the names to
// resolve are given back after. True if all of it held.
extern "C" BOOL __stdcall check_schema(ParameterDatabase *db)
{
    BOOL failed = 0;
    if (g_schema_checked)
        return 0;
    g_schema_checked = 1;
    int sizes = g_size_rules.count;
    for (int i = 0; i < sizes; i++) {
        if (!g_size_rules.elements[i].is_for_type)
            failed |= !check_sizes_of_kind(db, g_size_rules.elements[i].kind_or_type,
                                           g_size_rules.elements[i].struct_size);
        else if (g_size_rules.elements[i].kind_or_type != 10 && g_size_rules.elements[i].kind_or_type != 8) {
            int ok = 1;
            int groups = db->groups.count;
            for (int g = 0; g < groups; g++) {
                ParameterGroup *group = db->groups.at(g);
                if ((unsigned)group->entry_type != g_size_rules.elements[i].kind_or_type)
                    continue;
                int entries = group->entry_count;
                for (int j = 0; j < entries; j++)
                    if ((unsigned)group->entry((WORD)j)->value_count
                        != g_size_rules.elements[i].struct_size >> 2)
                        ok = 0;
            }
            failed |= !ok;
        }
    }
    int refs = g_name_rules.count;
    for (int k = 0; k < refs; k++) {
        if (!g_name_rules.elements[k].is_for_type)
            failed |= !resolve_names_of_kind(db, g_name_rules.elements[k].kind_or_type,
                                             g_name_rules.elements[k].name_offset,
                                             g_name_rules.elements[k].id_offset);
        else
            failed |= !resolve_names_of_type(db, g_name_rules.elements[k].kind_or_type,
                                             g_name_rules.elements[k].name_offset,
                                             g_name_rules.elements[k].id_offset);
    }
    g_size_rules.FUN_0057a080(0, -1, 1);
    if (g_name_rules.elements) {
        deallocate(g_name_rules.elements);
        g_name_rules.elements = 0;
    }
    g_name_rules.room = 0;
    g_name_rules.count = 0;
    return !failed;
}
