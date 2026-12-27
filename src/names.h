// Files' names made from the program's resources, and their ids in the
// index (src/index.h).
#ifndef E2150_NAMES_H
#define E2150_NAMES_H

#include "index.h"

// A name from two of the resource's strings: its directory (number with
// the low byte 0) and its form, or format where that isn't empty, given
// what follows
extern "C" ByteText *resource_name(ByteText *out, unsigned number,
                                   const char *format, ...);

// What the index has for such a name: 0 when there's no such file, else the first half of its id.
// (0x1701: the films; 0x1607: the menu's images)
extern "C" __int64 find_file_stamp(unsigned number, const char *format, ...);

// A path's file name, without its directory and its extension
static inline void bare(ByteText *name)
{
    int length = name->buffer->length;
    {
        ByteText part;
        name->ref(name->right(&part, length - name->find_last('\\', -1) - 1));
        part.release();
    }
    {
        ByteText part;
        name->ref(name->left(&part, name->find_last('.', -1)));
        part.release();
    }
}

// The null id
extern "C" const GUID g_null_id;

// The id a file has in the index, or the null one. The game's inline
// function; how deep the compiler went on inlining it differs by caller.
static inline const GUID &file_id(const char *name, bool deep)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        ((HeldReference &)entry.archive_id).let_go_called();
        entry.entry_name.release();
        entry.entry_name.buffer = 0;
        return g_null_id;
    }
    const GUID &id = entry.archive_id ? entry.archive_id->id : g_null_id;
    if (!deep)
        ((HeldReference &)entry.archive_id).let_go_called();
    else if (entry.archive_id)
        entry.archive_id->release_reference();
    entry.entry_name.release();
    entry.entry_name.buffer = 0;
    return id;
}

// The same with the entry's destructor called
static inline const GUID *id_in_index(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        entry.destruct();
        return &g_null_id;
    }
    const GUID *id = entry.archive_id ? &entry.archive_id->id : &g_null_id;
    entry.destruct();
    return id;
}

#endif
