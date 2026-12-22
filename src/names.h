// Files' names made from the program's resources, and their ids in the
// index (src/index.h).
#ifndef E2150_NAMES_H
#define E2150_NAMES_H

#include "index.h"

// A name from two of the resource's strings: its directory (number with
// the low byte 0) and its form, or format where that isn't empty, given
// what follows
extern "C" Type_006fe590 *__cdecl FUN_00462c40(Type_006fe590 *out, unsigned number,
                                               const char *format, ...);

// A path's file name, without its directory and its extension
static __forceinline void bare(Type_006fe590 *name)
{
    int length = name->field_0->field_8;
    {
        Type_006fe590 part;
        name->ref(name->FUN_006ff4c0(&part, length - name->FUN_006ff580('\\', -1) - 1));
        part.release();
    }
    {
        Type_006fe590 part;
        name->ref(name->FUN_006ff440(&part, name->FUN_006ff580('.', -1)));
        part.release();
    }
}

// The null id
extern "C" const GUID DAT_00730960;

// The id a file has in the index, or the null one. The game's inline
// function; how deep the compiler went on inlining it differs by caller.
static __forceinline const GUID &file_id(const char *name, bool deep)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(name, &entry)) {
        ((Type_006cde90 &)entry.field_14).FUN_006cde90();
        entry.field_c.release();
        entry.field_c.field_0 = 0;
        return DAT_00730960;
    }
    const GUID &id = entry.field_14 ? entry.field_14->field_8 : DAT_00730960;
    if (!deep)
        ((Type_006cde90 &)entry.field_14).FUN_006cde90();
    else if (entry.field_14)
        entry.field_14->FUN_00462c20();
    entry.field_c.release();
    entry.field_c.field_0 = 0;
    return id;
}

#endif
