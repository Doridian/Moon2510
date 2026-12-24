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
#include "objectkind.h"

extern "C" BYTE DAT_007b00a0[256][256];         // by tile, below 0x40 where a tunnel is dug
extern "C" WORD DAT_0095c8b8[2][256][256];      // the heights of what stands, by layer
extern "C" WORD DAT_0097c8b8[256][256];         // the tunnels', 0x200 more where there's none
extern "C" BYTE DAT_008780a0[256][256];         // the terrain's kinds, bits 0 to 2

extern "C" const char DAT_00749460[];           // the tile set there is without another: a file's name

extern "C" void __stdcall FUN_0046a0d0(int step);
extern "C" const GUID *__cdecl FUN_00465e80(unsigned id, const char *format, ...);

// An object's line read and written (src/objectfiles.cpp)
extern "C" CountedObject *__stdcall FUN_00479420(const char *text, int scenery, int *link_x,
                                                 int *link_y, int *linked);
extern "C" int __stdcall FUN_00479d50(CActive *object, int x, int y, ByteText *out);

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
extern "C" ObjectArray DAT_00789de8;
extern "C" PositionArray DAT_00789dd0;
extern "C" BYTE DAT_00789dfc;                   // bits 0 and 1: they're made

extern "C" void FUN_0055f710()
{
    set_vftable(&DAT_00789dd0, &Class_0072cd20::vftable);
    if (DAT_00789dd0.elements) {
        deallocate(DAT_00789dd0.elements);
        DAT_00789dd0.elements = 0;
    }
    set_vftable(&DAT_00789dd0, &ArrayRoot::vftable);
}

extern "C" void FUN_0055f750()
{
    set_vftable(&DAT_00789de8, &Class_0072bce4::vftable);
    if (DAT_00789de8.elements) {
        CountedObject **object = (CountedObject **)DAT_00789de8.elements;
        for (int count = DAT_00789de8.count; count; count--, object++)
            if (*object)
                (*object)->give_up();
        deallocate(DAT_00789de8.elements);
        DAT_00789de8.elements = 0;
    }
    set_vftable(&DAT_00789de8, &ArrayRoot::vftable);
}

// --- read ------------------------------------------------------------------------------

static __forceinline void empty_links()
{
    if (DAT_00789de8.count > 0) {
        CountedObject **object = (CountedObject **)DAT_00789de8.elements;
        for (int count = DAT_00789de8.count; count; count--, object++)
            if (*object)
                (*object)->give_up();
        DAT_00789de8.count = 0;
    }
    if (DAT_00789dd0.count > 0)
        DAT_00789dd0.count = 0;
}

// An object taken out of its cell, and the cell's array with the last
static __forceinline void take_out(CellArray **cell, int index)
{
    List<ByDeleting>::remove_at(*cell, index);
    if ((*cell)->count == 0)
        FUN_0056d130((ObjectArray **)cell);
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
        entry->next = points.field_4[hash];
        points.field_4[hash] = entry;
    }
    entry->field_c = value;
}

int Level::ReadMisBody(Stream *stream, unsigned version)
{
    ByteText unused;
    unused.init();
    int left = edges.left, top = edges.top;
    int width = edges.right - edges.left, height = edges.bottom - edges.top;
    int x, y;
    WORD count;
    BYTE more;
    stream->read(&count, sizeof count);
    if (count) {
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                stream->read(&count, sizeof count);
                g_ground_height[y][x] += count;
                DAT_0095c8b8[0][y][x] = g_ground_height[y][x];
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                stream->read(&more, sizeof more);
                DAT_007b00a0[y][x] += more;
                DAT_0097c8b8[y][x] = 0xa00;
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                stream->read(&more, sizeof more);
                DAT_008780a0[y][x] += more;
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                stream->read(&more, sizeof more);
                g_resources[y][x] += more;
            }
        stream->read(&field_2c, sizeof field_2c);
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++)   // (the original's: a row's all go to its first)
                stream->read(&g_water_height[y][left], sizeof(WORD));
        if (!stream->good()) {
            unused.release();
            return 0;
        }
    }
    FUN_0046a0d0(3);
    stream->read(&count, sizeof count);
    int i;
    for (i = 0; i < count; i++) {
        unsigned key, value;
        stream->read(&key, sizeof key);
        stream->read(&value, sizeof value);
        set_point(points, key, value);
    }
    unsigned resources = version & MIS_RESOURCES;
    if (resources != MIS_RESOURCES) {
        int sum = 0;
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                g_resources[y][x] = (BYTE)(g_resources[y][x] * resources / 15);
                sum += g_resources[y][x];
            }
        header.field_18 = sum;
    }
    if (!FUN_00468ec0()) {
        for (y = top >> 2; y < (height + top) >> 2; y++)
            for (x = left >> 2; x < (width + left) >> 2; x++)
                if (!((Type_0056d370 *)&g_cells[y * GRID_WIDTH + x])->FUN_0056d370(stream))
                    stream->status = STATUS_MISUSE;
        // What's of no player, and what's on it, is only there if it's asked for
        for (y = top >> 2; y < (height + top) >> 2; y++)
            for (x = left >> 2; x < (width + left) >> 2; x++) {
                CellArray **cell = &g_cells[y * GRID_WIDTH + x];
                i = -1;
                while (List<ByDestructor>::next_live(*cell, i)) {
                    PlacedObject *object = (PlacedObject *)(*cell)->elements[i];
                    if (object->parent) {
                        if ((object->parent->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE
                            && (!object->parent->player_part() || version & MIS_SCENERY)) {
                            take_out(cell, i);
                            i--;
                        }
                    } else if ((object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE
                               && (!object->player_part() || version & MIS_SCENERY)) {
                        object->FUN_004a7da0_s14();
                        take_out(cell, i);
                        i--;
                    } else if ((object->class_bits() & OBJECT_MINE) == OBJECT_MINE
                               && (!((Player *)object)->FUN_006320b0()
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
    ByteText line;
    line.init();
    Building *other = 0;
    make_once(DAT_00789de8, DAT_00789dfc, 1, FUN_0055f750);
    make_once(DAT_00789dd0, DAT_00789dfc, 2, FUN_0055f710);
    empty_links();
    read_string(stream, &line);
    while (line.buffer && line.buffer->length) {
        int to_x, to_y, linked;
        CountedObject *object = FUN_00479420(line.buffer->text, version & MIS_SCENERY,
                                             &to_x, &to_y, &linked);
        if (to_x != -1 && object) {
            add(&DAT_00789de8, object);
            Position to(to_x, to_y, linked);
            int size = DAT_00789dd0.count;
            DAT_00789dd0.FUN_00416040(size + 1, -1, 1);
            DAT_00789dd0.elements[size] = to;
        }
        read_string(stream, &line);
    }
    for (i = 0; i < DAT_00789de8.count; i++) {
        Building *building = (Building *)DAT_00789de8.elements[i];
        FUN_00549010(DAT_00789dd0.elements[i].x, DAT_00789dd0.elements[i].y,
                     DAT_00789dd0.elements[i].z, (CountedObject **)&other);
        if (!other || (other->class_bits() & OBJECT_BUILDING) != OBJECT_BUILDING)
            continue;
        PlayerPart *part = building->player_part();
        if (other->player_part() != part)
            continue;
        int kind = building->values()->kind;
        if (kind == 0x10) {
            if (other->values()->kind == 0x10)
                building->FUN_00430ba0(other);
        } else if ((kind == 0x16 || kind == 0x17 || kind == 0x14 || kind == 0x15)
                   && other->values()->field_dc == building->entry_id) {
            hold((CountedObject *&)building->carrier, (CountedObject *)other);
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
static __forceinline void write_name(Stream *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length);
    } else
        write_value(stream, 0);
}

int Level::WriteMisBody(Stream *stream, unsigned version)
{
    ByteText unused;
    unused.init();
    int left = edges.left, top = edges.top;
    int width = edges.right - edges.left, height = edges.bottom - edges.top;
    int i;
    // The players' races, and which have something here
    for (i = 0; i < 16; i++) {
        header.starting_points[i].field_4 &= ~2;
        int race = g_players[i] ? g_players[i]->race : 0;
        header.starting_points[i].field_4 = header.starting_points[i].field_4 & ~0xc | race << 2;
    }
    int x, y;
    for (y = top >> 2; y < (height + top) >> 2; y++)
        for (x = left >> 2; x < (width + left) >> 2; x++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            i = -1;
            while (List<ByDestructor>::next_live(*cell, i)) {
                PlacedObject *object = (PlacedObject *)(*cell)->elements[i];
                if (!object->parent && (object->class_bits() & OBJECT_ACTIVE) == OBJECT_ACTIVE
                    && (object->class_bits() & OBJECT_STARTING_POINT) != OBJECT_STARTING_POINT)
                    header.starting_points[object->player_part()->player_number].field_4 |= 2;
            }
        }
    int sum = 0;
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++)
            sum += g_resources[y][x];
    header.field_18 = sum;
    if (!header.WriteMisHeader(stream, version)) {
        unused.release();
        return 0;
    }
    WORD count;
    if (field_44 == 0) {
        count = 0;
        stream->write(&count, sizeof count);
    } else {
        count = 1;
        stream->write(&count, sizeof count);
        ObjectStream land;
        IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
        land.FUN_006eee00(file ? file->FUN_006f5780(&header.field_4, MODE_READ | 0x6000) : 0);
        unsigned magic = value_of(&header.field_4);
        if (!read_magic(land, magic, MAGIC_LND_4, MAGIC_LND_3)) {
            land.FUN_006eeed0();
            unused.release();
            return 0;
        }
        ByteText name;
        name.init();
        skip_land_header(land, magic, name);
        BYTE was;
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                land.read(&count, sizeof count);
                count = g_ground_height[y][x] - count;
                stream->write(&count, sizeof count);
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                land.read(&was, sizeof was);
                was = DAT_007b00a0[y][x] - was;
                stream->write(&was, sizeof was);
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                land.read(&was, sizeof was);
                was = DAT_008780a0[y][x] - was;
                stream->write(&was, sizeof was);
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                land.read(&was, sizeof was);
                was = g_resources[y][x] - was;
                stream->write(&was, sizeof was);
            }
        stream->write(&field_2c, sizeof field_2c);
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++)
                stream->write(&g_water_height[y][x], sizeof(WORD));
        if (!stream->good()) {
            name.release();
            name.buffer = 0;
            land.FUN_006eeed0();
            unused.release();
            return 0;
        }
        name.release();
        name.buffer = 0;
        land.FUN_006eeed0();
    }
    count = (WORD)points.field_c;
    stream->write(&count, sizeof count);
    Class_0073a978::Entry *position = points.field_c == 0 ? 0 : (Class_0073a978::Entry *)-1;
    while (position) {
        unsigned key, value;
        position = points.next(position, key, value);
        write_value(stream, key);
        write_value(stream, value);
    }
    if (!FUN_00468ec0()) {
        for (y = top >> 2; y < (height + top) >> 2; y++)
            for (x = left >> 2; x < (width + left) >> 2; x++) {
                CellArray *cell = g_cells[y * GRID_WIDTH + x];
                write_value(stream, (BYTE)(cell != 0));
                if (cell)
                    cell->FUN_00474150(stream);
            }
        unused.release();
        return 1;
    }
    ByteText line;
    line.init();
    for (y = top >> 2; y < (height + top) >> 2; y++)
        for (x = left >> 2; x < (width + left) >> 2; x++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            i = -1;
            while (List<Inline>::next_live(*cell, i)) {
                CActive *object = (CActive *)(*cell)->elements[i];
                if (!object->parent && FUN_00479d50(object, left, top, &line))
                    write_name(stream, line.buffer->text);
            }
        }
    write_name(stream, g_empty_text);
    line.release();
    unused.release();
    return 1;
}

// --- the headers alone ------------------------------------------------------------------

// A mission's header, and what its land and tile set say; 1 if it worked
extern "C" int __stdcall FUN_005602e0(const GUID *id, Type_00568f70 *header, unsigned version)
{
    ObjectStream stream;
    stream.FUN_006eece0();
    ByteText name;
    name.init();
    unsigned magic, land_magic;
    int width, height, border;
    IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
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
    if (!header->header.ReadMisHeader(&stream, magic & 0xffff0000 | version))
        goto failed;
    stream.FUN_006eef90();
    file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    if (!stream.FUN_006eee80(file ? file->FUN_006f5780(&header->header.field_4,
                                                       MODE_READ | 0x6000) : 0))
        goto failed;
    land_magic = value_of(&header->header.field_4);
    if (!read_magic(stream, land_magic, MAGIC_LND_4, MAGIC_LND_3))
        goto failed;
    if (stream.read(&width, sizeof width)->good() && width == header->header.field_1c
        && stream.read(&height, sizeof height)->good()
        && height == header->header.field_1e
        && stream.read(&border, sizeof border)->good()
        && border >= 0 && border < width / 2 && border < height / 2
        && read_string(&stream, &name)->good()) {
        header->field_a4.assign(name.buffer->text);
        GUID tiles;
        if ((land_magic & 0xffff0000) == (MAGIC_LND_4 & 0xffff0000))
            stream.read(&tiles, sizeof tiles);
        else {
            ByteText named;
            named.init();
            read_string(&stream, &named);
            tiles = *FUN_00465e80(NAME_TERRAIN, g_empty_text, named.buffer->text);
            named.release();
        }
        if (!stream.good())
            goto failed;
        stream.FUN_006eef90();
        bool gone;
        {
            ByteText found;
            g_index.name_of_id(&found, &tiles);
            gone = found.is(g_empty_text) != 0;
            found.release();
        }
        if (gone)
            tiles = file_id(DAT_00749460, true);
        header->field_a8 = tiles;
        {
            ByteText found;
            const char *chars;
            IndexRecord entry;
            const char *path = g_index.name_of_id(&found, &tiles)->buffer->text;
            entry.construct();
            if (g_index.find_file(path, &entry))
                chars = entry.entry_name.buffer->text;      // the index keeps it
            else
                chars = 0;
            entry.destruct();
            found.release();
            header->field_b8.assign(chars);
        }
        if (value_of(&tiles) != MAGIC_TERRAIN)
            goto failed;
        file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
        if (!stream.FUN_006eee80(file ? file->FUN_006f5780(&tiles, MODE_READ) : 0))
            goto failed;
        BYTE first;
        stream.read(&first, sizeof first);
        if (!stream.good())
            goto failed;
        header->field_bc = first;
        name.release();
        name.buffer = 0;
        stream.FUN_006eeed0();
        return 1;
    }
failed:
    name.release();
    name.buffer = 0;
    stream.FUN_006eeed0();
    return 0;
}
