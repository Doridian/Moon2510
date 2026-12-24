// What a mission's and a land's files begin with (docs/FORMATS.md), and
// what the index has for them.
#ifndef E2150_LANDFILE_H
#define E2150_LANDFILE_H

#include "names.h"
#include "stream.h"

// A text read (src/stream.cpp)
extern "C" Stream *__stdcall read_string(Stream *stream, ByteText *out);

// The files' first numbers: "MD" or "LD", 0, and the version, the older one
// written in the file itself and the newer in its index entry
enum {
    MAGIC_MIS_6 = 0x0600444d,
    MAGIC_MIS_7 = 0x0700444d,
    MAGIC_LND_3 = 0x0300444c,
    MAGIC_LND_4 = 0x0400444c
};

// A name made where it's handed over, let go of with the whole expression
struct Name_maps : public ByteText {
    __forceinline Name_maps() {}
    // The one the index has for an id
    __forceinline Name_maps(const GUID *id) { g_index.name_of_id(this, id); }
    __forceinline ~Name_maps() { release(); }
    __forceinline operator const char *() const { return buffer->text; }
};
// The value the index has for a file, or 0
static __forceinline unsigned value_of(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        entry.destruct();
        return 0;
    }
    unsigned value = entry.field_10;
    entry.destruct();
    return value;
}
static __forceinline unsigned value_of(const GUID *id)
{
    ByteText name;
    unsigned value = value_of(g_index.name_of_id(&name, id)->buffer->text);
    name.release();
    return value;
}

// The first number, from the index entry or the file: whether it's one of
// these two
static __forceinline bool read_magic(ObjectStream &stream, unsigned &magic, unsigned newer,
                                     unsigned older)
{
    if (magic & 0xffff0000)
        return stream.good() && magic == newer;
    stream.read(&magic, sizeof magic);
    return stream.good() && magic == older;
}

// What's between a land's first number and its grids
static __forceinline void skip_land_header(ObjectStream &land, unsigned magic, ByteText &name)
{
    int skipped;
    land.read(&skipped, sizeof skipped);            // the size,
    land.read(&skipped, sizeof skipped);
    land.read(&skipped, sizeof skipped);
    read_string(&land, &name);                      // the name,
    if ((magic & 0xffff0000) == (MAGIC_LND_4 & 0xffff0000)) {
        GUID tiles;
        land.read(&tiles, sizeof tiles);            // and the tile set, by its id or its name
    } else
        read_string(&land, &name);
}

#endif
