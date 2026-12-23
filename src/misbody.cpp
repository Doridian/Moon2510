// A mission's file after its header (docs/FORMATS.md): the changes to its
// land's grids, its points by number, and its objects, a line each; and the
// headers alone, for the lists of maps.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "building.h"
#include "mission.h"
#include "misheader.h"
#include "landfile.h"
#include "serial.h"
#include "resize.h"
#include "levels.h"
#include "lists.h"
#include "mapfind.h"

extern "C" BYTE DAT_007b00a0[256][256];         // by tile, below 0x40 where a tunnel is dug
extern "C" WORD DAT_0095c8b8[2][256][256];      // the heights of what stands, by layer
extern "C" WORD DAT_0097c8b8[256][256];         // the tunnels', 0x200 more where there's none
extern "C" BYTE DAT_008780a0[256][256];         // the terrain's kinds, bits 0 to 2

extern "C" const char DAT_00749460[];           // the tile set there is without another: a file's name

extern "C" void __stdcall FUN_0046a0d0(int step);
extern "C" const GUID *__cdecl FUN_00465e80(unsigned id, const char *format, ...);

// An object's line read and written (src/objectfiles.cpp)
extern "C" Class_0073d150 *__stdcall FUN_00479420(const char *text, int scenery, int *link_x,
                                                  int *link_y, int *linked);
extern "C" int __stdcall FUN_00479d50(Class_0072b6fc *object, int x, int y, Type_006fe590 *out);

enum {
    NAME_TERRAIN = 0x1104,
    MAGIC_TERRAIN = 0x05004454
};

// ReadMisBody's version: how much there is of the resources, of 15; and
// whether the objects of no player are in the file, and not to be taken out
enum {
    MIS_RESOURCES = 0xf,
    MIS_SCENERY = 0x10
};

// The objects read that are linked to one that wasn't made yet, and the
// tiles that one is at
extern "C" Class_0072bcd4 DAT_00789de8;
extern "C" Class_0072cd10 DAT_00789dd0;
extern "C" BYTE DAT_00789dfc;                   // bits 0 and 1: they're made

extern "C" void FUN_0055f710()
{
    set_vftable(&DAT_00789dd0, &Class_0072cd20::vftable);
    if (DAT_00789dd0.field_4) {
        FUN_0071e2bc(DAT_00789dd0.field_4);
        DAT_00789dd0.field_4 = 0;
    }
    set_vftable(&DAT_00789dd0, &Class_0072b394::vftable);
}

extern "C" void FUN_0055f750()
{
    set_vftable(&DAT_00789de8, &Class_0072bce4::vftable);
    if (DAT_00789de8.field_4) {
        Class_0073d150 **object = (Class_0073d150 **)DAT_00789de8.field_4;
        for (int count = DAT_00789de8.field_8; count; count--, object++)
            if (*object)
                (*object)->give_up();
        FUN_0071e2bc(DAT_00789de8.field_4);
        DAT_00789de8.field_4 = 0;
    }
    set_vftable(&DAT_00789de8, &Class_0072b394::vftable);
}

// --- read ------------------------------------------------------------------------------

static __forceinline void empty_links()
{
    if (DAT_00789de8.field_8 > 0) {
        Class_0073d150 **object = (Class_0073d150 **)DAT_00789de8.field_4;
        for (int count = DAT_00789de8.field_8; count; count--, object++)
            if (*object)
                (*object)->give_up();
        DAT_00789de8.field_8 = 0;
    }
    if (DAT_00789dd0.field_8 > 0)
        DAT_00789dd0.field_8 = 0;
}

// An object taken out of its cell, and the cell's array with the last
static __forceinline void take_out(Class_00733c70 **cell, int index)
{
    List<ByDeleting>::remove_at(*cell, index);
    if ((*cell)->field_8 == 0)
        FUN_0056d130((Class_0072bcd4 **)cell);
}

// A point set (MFC's operator [], its NewAssoc called)
static __forceinline void set_point(Class_0073a978 &points, unsigned key, unsigned value)
{
    unsigned hash;
    Class_0073a978::Entry *entry = points.find(key, hash);
    if (!entry) {
        if (!points.field_4)
            points.make_buckets(points.field_8);
        entry = points.FUN_0056d440();
        entry->field_4 = hash;
        entry->field_8 = key;
        entry->field_0 = points.field_4[hash];
        points.field_4[hash] = entry;
    }
    entry->field_c = value;
}

int Class_0073a940::ReadMisBody(Class_0073d078 *stream, unsigned version)
{
    Type_006fe590 unused;
    unused.init();
    int left = field_8.left, top = field_8.top;
    int width = field_8.right - field_8.left, height = field_8.bottom - field_8.top;
    int x, y;
    WORD count;
    BYTE more;
    stream->FUN_006f4590(&count, sizeof count);
    if (count) {
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                stream->FUN_006f4590(&count, sizeof count);
                DAT_0099c8b8[y][x] += count;
                DAT_0095c8b8[0][y][x] = DAT_0099c8b8[y][x];
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                stream->FUN_006f4590(&more, sizeof more);
                DAT_007b00a0[y][x] += more;
                DAT_0097c8b8[y][x] = 0xa00;
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                stream->FUN_006f4590(&more, sizeof more);
                DAT_008780a0[y][x] += more;
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                stream->FUN_006f4590(&more, sizeof more);
                DAT_009bc8b8[y][x] += more;
            }
        stream->FUN_006f4590(&field_2c, sizeof field_2c);
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++)   // (the original's: a row's all go to its first)
                stream->FUN_006f4590(&DAT_008180a0[y][left], sizeof(WORD));
        if (!stream->good()) {
            unused.release();
            return 0;
        }
    }
    FUN_0046a0d0(3);
    stream->FUN_006f4590(&count, sizeof count);
    int i;
    for (i = 0; i < count; i++) {
        unsigned key, value;
        stream->FUN_006f4590(&key, sizeof key);
        stream->FUN_006f4590(&value, sizeof value);
        set_point(field_178, key, value);
    }
    unsigned resources = version & MIS_RESOURCES;
    if (resources != MIS_RESOURCES) {
        int sum = 0;
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                DAT_009bc8b8[y][x] = (BYTE)(DAT_009bc8b8[y][x] * resources / 15);
                sum += DAT_009bc8b8[y][x];
            }
        field_48.field_18 = sum;
    }
    if (!FUN_00468ec0()) {
        for (y = top >> 2; y < (height + top) >> 2; y++)
            for (x = left >> 2; x < (width + left) >> 2; x++)
                if (!((Type_0056d370 *)&DAT_009cc8b8[y * GRID_WIDTH + x])->FUN_0056d370(stream))
                    stream->field_8 = STATUS_MISUSE;
        // What's of no player, and what's on it, is only there if it's asked for
        for (y = top >> 2; y < (height + top) >> 2; y++)
            for (x = left >> 2; x < (width + left) >> 2; x++) {
                Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];
                i = -1;
                while (List<ByDestructor>::next_live(*cell, i)) {
                    Class_007372b8 *object = (Class_007372b8 *)(*cell)->field_4[i];
                    if (object->field_30) {
                        if ((object->field_30->FUN_00404110() & 0x101) == 0x101
                            && (!object->field_30->FUN_00477690() || version & MIS_SCENERY)) {
                            take_out(cell, i);
                            i--;
                        }
                    } else if ((object->FUN_00404110() & 0x101) == 0x101
                               && (!object->FUN_00477690() || version & MIS_SCENERY)) {
                        object->FUN_004a7da0_s14();
                        take_out(cell, i);
                        i--;
                    } else if ((object->FUN_00404110() & 0x801) == 0x801
                               && (!((Class_00730a1c *)object)->FUN_006320b0()
                                   || version & MIS_SCENERY)) {
                        object->FUN_004a7da0_s14();
                        take_out(cell, i);
                        i--;
                    }
                }
            }
        FUN_0055e7b0();
        unused.release();
        return 1;
    }
    FUN_00560c60(0x80000001);
    FUN_0046a0d0(7);
    Type_006fe590 line;
    line.init();
    Class_0072c744 *other = 0;
    make_once(DAT_00789de8, DAT_00789dfc, 1, FUN_0055f750);
    make_once(DAT_00789dd0, DAT_00789dfc, 2, FUN_0055f710);
    empty_links();
    FUN_006ff0e0(stream, &line);
    while (line.field_0 && line.field_0->field_8) {
        int to_x, to_y, linked;
        Class_0073d150 *object = FUN_00479420(line.field_0->field_c, version & MIS_SCENERY,
                                              &to_x, &to_y, &linked);
        if (to_x != -1 && object) {
            add(&DAT_00789de8, object);
            Type_004127b0 to(to_x, to_y, linked);
            int size = DAT_00789dd0.field_8;
            DAT_00789dd0.FUN_00416040(size + 1, -1, 1);
            DAT_00789dd0.field_4[size] = to;
        }
        FUN_006ff0e0(stream, &line);
    }
    for (i = 0; i < DAT_00789de8.field_8; i++) {
        Class_0072c744 *building = (Class_0072c744 *)DAT_00789de8.field_4[i];
        FUN_00549010(DAT_00789dd0.field_4[i].field_0, DAT_00789dd0.field_4[i].field_2,
                     DAT_00789dd0.field_4[i].field_4, (Class_0073d150 **)&other);
        if (!other || (other->FUN_00404110() & 0x10101) != 0x10101)
            continue;
        Class_00733b90 *part = building->FUN_00477690();
        if (other->FUN_00477690() != part)
            continue;
        int kind = building->values()->field_7c;
        if (kind == 0x10) {
            if (other->values()->field_7c == 0x10)
                building->FUN_00430ba0(other);
        } else if ((kind == 0x16 || kind == 0x17 || kind == 0x14 || kind == 0x15)
                   && other->values()->field_dc == building->field_c) {
            hold((Class_0073d150 *&)building->field_154, (Class_0073d150 *)other);
            if (!other->FUN_0041ef80())
                other->FUN_0041ec10(building);
        }
    }
    empty_links();
    FUN_0046a0d0(4);
    FUN_00560c60(0);
    if (other)
        other->give_up();
    line.release();
    unused.release();
    return 1;
}

// --- written ---------------------------------------------------------------------------

// A text written: its length, then its characters
static __forceinline void write_name(Class_0073d078 *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length);
    } else
        write_value(stream, 0);
}

int Class_0073a940::WriteMisBody(Class_0073d078 *stream, unsigned version)
{
    Type_006fe590 unused;
    unused.init();
    int left = field_8.left, top = field_8.top;
    int width = field_8.right - field_8.left, height = field_8.bottom - field_8.top;
    int i;
    // The players' races, and which have something here
    for (i = 0; i < 16; i++) {
        field_48.field_24[i].field_4 &= ~2;
        int race = DAT_00767a6c[i] ? DAT_00767a6c[i]->field_2c : 0;
        field_48.field_24[i].field_4 = field_48.field_24[i].field_4 & ~0xc | race << 2;
    }
    int x, y;
    for (y = top >> 2; y < (height + top) >> 2; y++)
        for (x = left >> 2; x < (width + left) >> 2; x++) {
            Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];
            i = -1;
            while (List<ByDestructor>::next_live(*cell, i)) {
                Class_007372b8 *object = (Class_007372b8 *)(*cell)->field_4[i];
                if (!object->field_30 && (object->FUN_00404110() & 0x101) == 0x101
                    && (object->FUN_00404110() & 0x80101) != 0x80101)
                    field_48.field_24[object->FUN_00477690()->field_1c].field_4 |= 2;
            }
        }
    int sum = 0;
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++)
            sum += DAT_009bc8b8[y][x];
    field_48.field_18 = sum;
    if (!field_48.WriteMisHeader(stream, version)) {
        unused.release();
        return 0;
    }
    WORD count;
    if (field_44 == 0) {
        count = 0;
        stream->FUN_006f4990(&count, sizeof count);
    } else {
        count = 1;
        stream->FUN_006f4990(&count, sizeof count);
        Class_0073cfb0 land;
        Class_0073d0b4 *file = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
        land.FUN_006eee00(file ? file->FUN_006f5780(&field_48.field_4, MODE_READ | 0x6000) : 0);
        unsigned magic = value_of(&field_48.field_4);
        if (!read_magic(land, magic, MAGIC_LND_4, MAGIC_LND_3)) {
            land.FUN_006eeed0();
            unused.release();
            return 0;
        }
        Type_006fe590 name;
        name.init();
        skip_land_header(land, magic, name);
        BYTE was;
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                land.FUN_006f4590(&count, sizeof count);
                count = DAT_0099c8b8[y][x] - count;
                stream->FUN_006f4990(&count, sizeof count);
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                land.FUN_006f4590(&was, sizeof was);
                was = DAT_007b00a0[y][x] - was;
                stream->FUN_006f4990(&was, sizeof was);
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                land.FUN_006f4590(&was, sizeof was);
                was = DAT_008780a0[y][x] - was;
                stream->FUN_006f4990(&was, sizeof was);
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                land.FUN_006f4590(&was, sizeof was);
                was = DAT_009bc8b8[y][x] - was;
                stream->FUN_006f4990(&was, sizeof was);
            }
        stream->FUN_006f4990(&field_2c, sizeof field_2c);
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++)
                stream->FUN_006f4990(&DAT_008180a0[y][x], sizeof(WORD));
        if (!stream->good()) {
            name.release();
            name.field_0 = 0;
            land.FUN_006eeed0();
            unused.release();
            return 0;
        }
        name.release();
        name.field_0 = 0;
        land.FUN_006eeed0();
    }
    count = (WORD)field_178.field_c;
    stream->FUN_006f4990(&count, sizeof count);
    Class_0073a978::Entry *position = field_178.field_c == 0 ? 0 : (Class_0073a978::Entry *)-1;
    while (position) {
        unsigned key, value;
        position = field_178.next(position, key, value);
        write_value(stream, key);
        write_value(stream, value);
    }
    if (!FUN_00468ec0()) {
        for (y = top >> 2; y < (height + top) >> 2; y++)
            for (x = left >> 2; x < (width + left) >> 2; x++) {
                Class_00733c70 *cell = DAT_009cc8b8[y * GRID_WIDTH + x];
                write_value(stream, (BYTE)(cell != 0));
                if (cell)
                    cell->FUN_00474150(stream);
            }
        unused.release();
        return 1;
    }
    Type_006fe590 line;
    line.init();
    for (y = top >> 2; y < (height + top) >> 2; y++)
        for (x = left >> 2; x < (width + left) >> 2; x++) {
            Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];
            i = -1;
            while (List<Inline>::next_live(*cell, i)) {
                Class_0072b6fc *object = (Class_0072b6fc *)(*cell)->field_4[i];
                if (!object->field_30 && FUN_00479d50(object, left, top, &line))
                    write_name(stream, line.field_0->field_c);
            }
        }
    write_name(stream, DAT_00759e7c);
    line.release();
    unused.release();
    return 1;
}

// --- the headers alone ------------------------------------------------------------------

// A mission's header, and what its land and tile set say; 1 if it worked
extern "C" int __stdcall FUN_005602e0(const GUID *id, Type_00568f70 *header, unsigned version)
{
    Class_0073cfb0 stream;
    stream.FUN_006eece0();
    Type_006fe590 name;
    name.init();
    unsigned magic, land_magic;
    int width, height, border;
    Class_0073d0b4 *file = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
    if (!stream.FUN_006eee80(file ? file->FUN_006f5780(id, MODE_READ | 0x6000) : 0))
        goto failed;
    magic = value_of(id);
    if (!read_magic(stream, magic, MAGIC_MIS_7, MAGIC_MIS_6))
        goto failed;
    if (version & 0xffff0000) {
        if ((version & 0xffff0000) != (magic & 0xffff0000))
            goto failed;
        version &= 0xffff;
    }
    if (!header->field_0.ReadMisHeader(&stream, magic & 0xffff0000 | version))
        goto failed;
    stream.FUN_006eef90();
    file = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
    if (!stream.FUN_006eee80(file ? file->FUN_006f5780(&header->field_0.field_4,
                                                       MODE_READ | 0x6000) : 0))
        goto failed;
    land_magic = value_of(&header->field_0.field_4);
    if (!read_magic(stream, land_magic, MAGIC_LND_4, MAGIC_LND_3))
        goto failed;
    if (stream.FUN_006f4590(&width, sizeof width)->good() && width == header->field_0.field_1c
        && stream.FUN_006f4590(&height, sizeof height)->good()
        && height == header->field_0.field_1e
        && stream.FUN_006f4590(&border, sizeof border)->good()
        && border >= 0 && border < width / 2 && border < height / 2
        && FUN_006ff0e0(&stream, &name)->good()) {
        header->field_a4.assign(name.field_0->field_c);
        GUID tiles;
        if ((land_magic & 0xffff0000) == (MAGIC_LND_4 & 0xffff0000))
            stream.FUN_006f4590(&tiles, sizeof tiles);
        else {
            Type_006fe590 named;
            named.init();
            FUN_006ff0e0(&stream, &named);
            tiles = *FUN_00465e80(NAME_TERRAIN, DAT_00759e7c, named.field_0->field_c);
            named.release();
        }
        if (!stream.good())
            goto failed;
        stream.FUN_006eef90();
        bool gone;
        {
            Type_006fe590 found;
            DAT_00759f58.FUN_006f7a70(&found, &tiles);
            gone = found.is(DAT_00759e7c) != 0;
            found.release();
        }
        if (gone)
            tiles = file_id(DAT_00749460, true);
        header->field_a8 = tiles;
        {
            Type_006fe590 found;
            const char *chars;
            Type_006f67d0 entry;
            const char *path = DAT_00759f58.FUN_006f7a70(&found, &tiles)->field_0->field_c;
            entry.FUN_006f67d0();
            if (DAT_00759f58.FUN_006f7530(path, &entry))
                chars = entry.field_c.field_0->field_c;     // the index keeps it
            else
                chars = 0;
            entry.FUN_00408670();
            found.release();
            header->field_b8.assign(chars);
        }
        if (value_of(&tiles) != MAGIC_TERRAIN)
            goto failed;
        file = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
        if (!stream.FUN_006eee80(file ? file->FUN_006f5780(&tiles, MODE_READ) : 0))
            goto failed;
        BYTE first;
        stream.FUN_006f4590(&first, sizeof first);
        if (!stream.good())
            goto failed;
        header->field_bc = first;
        name.release();
        name.field_0 = 0;
        stream.FUN_006eeed0();
        return 1;
    }
failed:
    name.release();
    name.field_0 = 0;
    stream.FUN_006eeed0();
    return 0;
}
