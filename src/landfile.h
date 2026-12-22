// What a mission's and a land's files begin with (docs/FORMATS.md), and
// what the index has for them.
#ifndef E2150_LANDFILE_H
#define E2150_LANDFILE_H

#include "names.h"
#include "stream.h"

// The files' first numbers: "MD" or "LD", 0, and the version, the older one
// written in the file itself and the newer in its index entry
enum {
    MAGIC_MIS_6 = 0x0600444d,
    MAGIC_MIS_7 = 0x0700444d,
    MAGIC_LND_3 = 0x0300444c,
    MAGIC_LND_4 = 0x0400444c
};

// A name made where it's handed over, let go of with the whole expression
struct Name_maps : public Type_006fe590 {
    __forceinline Name_maps() {}
    // The one the index has for an id
    __forceinline Name_maps(const GUID *id) { DAT_00759f58.FUN_006f7a70(this, id); }
    __forceinline ~Name_maps() { release(); }
    __forceinline operator const char *() const { return field_0->field_c; }
};
// The value the index has for a file, or 0
static __forceinline unsigned value_of(const char *name)
{
    Type_006f67d0 entry;
    entry.FUN_006f67d0();
    if (!DAT_00759f58.FUN_006f7530(name, &entry)) {
        entry.FUN_00408670();
        return 0;
    }
    unsigned value = entry.field_10;
    entry.FUN_00408670();
    return value;
}
static __forceinline unsigned value_of(const GUID *id)
{
    Type_006fe590 name;
    unsigned value = value_of(DAT_00759f58.FUN_006f7a70(&name, id)->field_0->field_c);
    name.release();
    return value;
}

// The first number, from the index entry or the file: whether it's one of
// these two
static __forceinline bool read_magic(Class_0073cfb0 &stream, unsigned &magic, unsigned newer,
                                     unsigned older)
{
    if (magic & 0xffff0000)
        return stream.good() && magic == newer;
    stream.FUN_006f4590(&magic, sizeof magic);
    return stream.good() && magic == older;
}

#endif
