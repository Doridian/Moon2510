// The maps' files opened and written: a mission (.mis) with the land (.lnd)
// its header names, or a land alone (docs/FORMATS.md). A level reads and
// writes itself after their first numbers.
#include <windows.h>
#include <objbase.h>
#include "player.h"
#include "levels.h"
#include "names.h"
#include "progress.h"
#include "state.h"
#include "stream.h"
#include "string.h"

extern "C" int DAT_00767a2c;            // the number of the level read or written, and
extern "C" int DAT_00767b28;            // whether one is

// The files' first numbers: "MD" or "LD", 0, and the version, the older one
// written in the file itself and the newer in its index entry
enum {
    MAGIC_MIS_6 = 0x0600444d,
    MAGIC_MIS_7 = 0x0700444d,
    MAGIC_LND_3 = 0x0300444c,
    MAGIC_LND_4 = 0x0400444c
};

// The files' names, with their directories (src/names.h)
enum { NAME_MIS = 0x1302 };

extern "C" const WCHAR LSDAT_0077ae2c[];        // no text
extern "C" const GUID DAT_0073ded8;     // no id

// A file opened by its id in the index, or 0 without the memory
static __forceinline Class_0073d0b4 *open(const GUID *id)
{
    Class_0073d0b4 *stream = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
    return stream ? stream->FUN_006f5780(id, MODE_READ | 0x6000) : 0;
}

// A name made where it's handed over, let go of with the whole expression
struct Name_maps : public Type_006fe590 {
    __forceinline Name_maps() {}
    // The one the index has for an id
    __forceinline Name_maps(const GUID *id) { DAT_00759f58.FUN_006f7a70(this, id); }
    __forceinline ~Name_maps() { release(); }
    __forceinline operator const char *() const { return field_0->field_c; }
};
#pragma warning(disable: 4238)          // the address of a temporary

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

// The version asked for in a number's high word taken off it: whether it's
// the file's
static __forceinline bool same_version(unsigned magic, unsigned &version)
{
    if (version & 0xffff0000) {
        if ((version & 0xffff0000) != (magic & 0xffff0000))
            return false;
        version &= 0xffff;
    }
    return true;
}

// A mission and its land, as the level of a number: 0 the surface, beside
// the levels there are, or 1 to 3 a tunnel of 64 by 80 tiles. number is the
// player who sees it from the start. The players its header has starting
// points for are made unless they're there. 1 if it worked.
extern "C" int __stdcall LoadMisAndLnd(const GUID *id, Type_006ce670 *script, unsigned version, int index,
                                       int number)
{
    int loaded = 0;
    Type_00568a30 header;
    header.FUN_00568a30();
    Class_0073cfb0 land;
    land.FUN_006eece0();
    if ((index == 0 || index == 1) && !DAT_00767a28)
        show_progress(LSDAT_0077ae2c, 0);
    Class_0073cfb0 stream;
    stream.FUN_006eee00(open(id));
    unsigned magic = value_of(id);
    unsigned land_magic;
    int width;
    int height;
    int x;
    int y;
    int i;
    Class_0073a940 *level;
    Class_0073d0b4 *file;
    if (!read_magic(stream, magic, MAGIC_MIS_7, MAGIC_MIS_6) || !same_version(magic, version)
        || !header.ReadMisHeader(&stream, (magic & 0xffff0000) | version))
        goto end;
    if (index != 0 || DAT_00767aac[1]) {
        for (i = 0; i < 16; i++) {
            if (header.field_24[i].field_4 & 1 && header.field_24[i].field_0 != -1
                && !DAT_00767a6c[i]) {
                if (!make_player(i, i, (int)header.field_24[i].field_4 >> 2 & 3, 16, 0, 0, 0,
                                 true))
                    goto end;
            }
        }
    }
    file = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
    if (!land.FUN_006eee80(file ? file->FUN_006f5730(
            Name_maps(&header.field_4).field_0->field_c,
            MODE_READ | 0x6000) : 0))
        goto end;
    land_magic = value_of(&header.field_4);
    if (!read_magic(land, land_magic, MAGIC_LND_4, MAGIC_LND_3))
        goto end;
    if (!land.FUN_006f4590(&width, sizeof width)->good() || width != header.field_1c
        || !land.FUN_006f4590(&height, sizeof height)->good() || height != header.field_1e)
        goto end;
    if (index > 0 && (width != 64 || height != 80 || DAT_00767aac[index]))
        goto end;
    if (index == 0) {
        if (count_levels() > (DAT_00767aac[0] != 0) && width + 64 > 256)
            goto end;
        if (DAT_00767aac[0]) {
            x = DAT_00767aac[0]->field_8.left;
            y = DAT_00767aac[0]->field_8.top;
            FUN_004691d0(DAT_00767aac[0], 0);
        } else if (count_levels()) {
            x = 64;
            y = 0;
        } else {
            x = 0;
            y = 0;
        }
    } else {
        x = 0;
        y = (index - 1) * 80;
    }
    level = (Class_0073a940 *)FUN_006f32e0(sizeof(Class_0073a940));
    if (!level || !(level = level->FUN_0055bae0(&header, script))
        || !level->ReadLnd(&land, &header.field_4, width, height,
                           (land_magic & 0xffff0000) | version, x, y, index)) {
        change(4, CALLS_DESTROY);
        hide_progress();
        stream.FUN_006eeed0();
        land.FUN_006eeed0();
        header.field_0.release();
        return 0;
    }
    FUN_00469000(level, index, number);
    DAT_00767b28 = 1;
    DAT_00767a2c = index;
    i = level->ReadMisBody(&stream, (magic & 0xffff0000) | version);
    DAT_00767b28 = 0;
    DAT_00767a2c = index;
    if (i)
        loaded = 1;
end:
    if (LSDAT_00788cb8 || ((index == 0 || index == 3) && !LSDAT_00788cb4))
        hide_progress();
    stream.FUN_006eeed0();
    land.FUN_006eeed0();
    header.field_0.release();
    return loaded;
}

// The current level's number, or -1
static __forceinline int current_number()
{
    for (int i = 0; i < 4; i++)
        if (DAT_00767aac[i] == DAT_00767abc)
            return i;
    return -1;
}

// The current level written as a mission of this name, under an id or a new
// one, and its land beside it, under the name it had or the mission's
extern "C" int __stdcall SaveMisAndLnd(const char *name, const GUID *id, unsigned version)
{
    Type_006fe590 land;
    land.init();
    unsigned magic = MAGIC_MIS_7;
    if (version & 0xffff0000) {
        magic = (magic & 0xffff) ^ (version & 0xffff0000);
        version &= 0xffff;
    }
    Class_0073cfb0 stream;
    Class_0073d0b4 *file = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
    stream.FUN_006eee00(file ? file->FUN_006f5730(
        FUN_00462c40(&Name_maps(), NAME_MIS, DAT_00759e7c, name)->chars(),
        MODE_WRITE | 0x6000) : 0);
    GUID made;
    if (*id == DAT_0073ded8) {
        if (CoCreateGuid(&made) != S_OK)
            stream.field_8 = STATUS_FAILED;
        else
            stream.FUN_006f5d30(&made, name, magic, 1);
    } else
        stream.FUN_006f5d30(id, name, magic, 1);
    if (DAT_00767abc->field_48.field_4 == DAT_0073ded8)
        land.assign(name);
    else {
        {
            Type_006fe590 path;
            DAT_00759f58.FUN_006f7a70(&path, &DAT_00767abc->field_48.field_4);
            land.ref(&path);
            path.release();
        }
        bare(&land);
    }
    int ok = DAT_00767abc->SaveLnd(land.field_0->field_c, &DAT_0073ded8, version) && stream.good();
    if (!ok) {
        stream.FUN_006eeed0();
        land.release();
        return 0;
    }
    int number = current_number();
    DAT_00767b28 = 1;
    DAT_00767a2c = number;
    int saved = DAT_00767abc->WriteMisBody(&stream, (magic & 0xffff0000) | version);
    DAT_00767a2c = current_number();
    DAT_00767b28 = 0;
    stream.FUN_006eeed0();
    land.release();
    return saved;
}

// A land alone, as the surface; 1 if it worked
extern "C" int __stdcall LoadLnd(const GUID *id, unsigned version)
{
    Class_0073cfb0 stream;
    stream.FUN_006eee00(open(id));
    unsigned magic = value_of(id);
    int width;
    int height;
    if (read_magic(stream, magic, MAGIC_LND_4, MAGIC_LND_3) && same_version(magic, version)
        && stream.FUN_006f4590(&width, sizeof width)->good()
        && stream.FUN_006f4590(&height, sizeof height)->good()) {
        FUN_004691d0(0, 0);
        Class_0073a940 *level = (Class_0073a940 *)FUN_006f32e0(sizeof(Class_0073a940));
        if (level && (level = level->FUN_0055bae0(0, 0))
            && level->ReadLnd(&stream, id, width, height, (magic & 0xffff0000) | version, 0, 0, 0)) {
            FUN_00469000(level, 0, -1);
            each_level(level, 1);
            stream.FUN_006eeed0();
            return 1;
        }
        change(4, CALLS_DESTROY);
    }
    stream.FUN_006eeed0();
    return 0;
}
