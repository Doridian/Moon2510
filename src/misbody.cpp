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

// BuildingKind's (src/buildingkind.h), which has others the compiler orders
// ReadMisBody's code by
enum {
    BUILDING_TELEPORT = 0x10,
    BUILDING_SILO = 0x14,
    BUILDING_PLASMA_CANNON = 0x15,
    BUILDING_GENERATOR = 0x16,
    BUILDING_SOLAR_BATTERY = 0x17
};

extern "C" BYTE g_tunnel_tile_looks[256][256];  // by tile, below 0x40 where a tunnel is dug
extern "C" WORD g_heights_reached[2][256][256];  // the heights of what stands, by layer
extern "C" WORD g_tunnel_heights[256][256];     // the tunnels', 0x200 more where there's none
extern "C" BYTE g_terrain_kinds[256][256];      // the terrain's kinds, bits 0 to 2

extern "C" const char g_default_tile_set_name[];  // the tile set there is without another: a file's name

extern "C" void show_loading_step(int step);
extern "C" const GUID *file_id_in_directory(unsigned id, const char *format, ...);

// An object's line read and written (src/objectfiles.cpp)
extern "C" CountedObject *read_object_line(const char *text, int scenery, int *link_x,
                                           int *link_y, int *linked);
extern "C" int write_object_line(CActive *object, int x, int y, ByteText *out);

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
extern "C" ObjectArray g_unlinked_objects;
extern "C" PositionArray g_unlinked_tiles;
extern "C" BYTE g_read_mis_body_statics;        // bits 0 and 1: they're made

extern "C" void destruct_unlinked_tiles()
{
    set_vftable(&g_unlinked_tiles, &PositionArrayBase::vftable);
    if (g_unlinked_tiles.elements) {
        deallocate(g_unlinked_tiles.elements);
        g_unlinked_tiles.elements = 0;
    }
    set_vftable(&g_unlinked_tiles, &ArrayRoot::vftable);
}

extern "C" void destruct_unlinked_objects()
{
    set_vftable(&g_unlinked_objects, &HeldObjectArrayBase::vftable);
    if (g_unlinked_objects.elements) {
        CountedObject **object = (CountedObject **)g_unlinked_objects.elements;
        for (int count = g_unlinked_objects.count; count; count--, object++)
            if (*object)
                (*object)->give_up();
        deallocate(g_unlinked_objects.elements);
        g_unlinked_objects.elements = 0;
    }
    set_vftable(&g_unlinked_objects, &ArrayRoot::vftable);
}

// --- read ------------------------------------------------------------------------------

static inline void empty_links()
{
    if (g_unlinked_objects.count > 0) {
        CountedObject **object = (CountedObject **)g_unlinked_objects.elements;
        for (int count = g_unlinked_objects.count; count; count--, object++)
            if (*object)
                (*object)->give_up();
        g_unlinked_objects.count = 0;
    }
    if (g_unlinked_tiles.count > 0)
        g_unlinked_tiles.count = 0;
}

// An object taken out of its cell, and the cell's array with the last
static inline void take_out(CellArray **cell, int index)
{
    List<ByDeleting>::remove_at(*cell, index);
    if ((*cell)->count == 0)
        delete_object_array((ObjectArray **)cell);
}

// A point set (MFC's operator [], its NewAssoc called)
static inline void set_point(PointTable &points, unsigned key, unsigned value)
{
    unsigned hash;
    PointTable::Entry *entry = points.find(key, hash);
    if (!entry) {
        if (!points.buckets)
            points.make_buckets(points.bucket_count);
        entry = points.new_entry_called();
        entry->bucket = hash;
        entry->key = key;
        entry->next = points.buckets[hash];
        points.buckets[hash] = entry;
    }
    entry->value = value;
}

// Whether a tile is one of a level's
static inline bool is_on_level(const Level *level, int x, int y)
{
    return x >= level->edges.left && x < level->edges.right && y >= level->edges.top
        && y < level->edges.bottom;
}

// What a mission has besides its header (docs/FORMATS.md, ".mis"): the ground and the tunnels as
// they differ from the .lnd, and what stands there; the objects that go together are joined last
int Level::ReadMisBody(Stream *stream, unsigned version)
{
    ByteText unused;
    unused.init();
    int left = edges.left, top = edges.top;
    int width = edges.right - edges.left, height = edges.bottom - edges.top;
    int x, y;
    WORD count = 0;
    BYTE more = 0;
    stream->read(&count, sizeof count);
    if (count) {
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                stream->read(&count, sizeof count);
                g_ground_height[y][x] += count;
                g_heights_reached[0][y][x] = g_ground_height[y][x];
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                stream->read(&more, sizeof more);
                g_tunnel_tile_looks[y][x] += more;
                g_tunnel_heights[y][x] = 0xa00;
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                stream->read(&more, sizeof more);
                g_terrain_kinds[y][x] += more;
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                stream->read(&more, sizeof more);
                g_resources[y][x] += more;
            }
        stream->read(&map_base_height, sizeof map_base_height);
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++)   // (the original's: a row's all go to its first)
                stream->read(&g_water_height[y][left], sizeof(WORD));
        if (!stream->good()) {
            unused.release();
            return 0;
        }
    }
    show_loading_step(3);
    stream->read(&count, sizeof count);
    int i;
    for (i = 0; i < count; i++) {
        unsigned key = 0, value = 0;
        stream->read(&key, sizeof key);
        stream->read(&value, sizeof value);
        if (!stream->good())
            break;
        // Beside the level there's nothing a script could ask for
        if ((int)(value & 0xff) >= width || (int)(value >> 8 & 0xff) >= height)
            continue;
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
        header.resources_left = sum;
    }
    if (!is_one_level_file()) {
        for (y = top >> 2; y < (height + top) >> 2; y++)
            for (x = left >> 2; x < (width + left) >> 2; x++)
                if (!((CellSlot *)&g_cells[y * GRID_WIDTH + x])->read(stream))
                    stream->status = STATUS_MISUSE;
        // What's of no player, and what's on it, is only there if it's asked for
        for (y = top >> 2; y < (height + top) >> 2; y++)
            for (x = left >> 2; x < (width + left) >> 2; x++) {
                CellArray **cell = &g_cells[y * GRID_WIDTH + x];
                i = -1;
                while (List<ByDestructor>::next_live(*cell, i)) {
                    PlacedObject *object = (PlacedObject *)(*cell)->elements[i];
                    if (object->parent) {
                        if (IS_A(object->parent, OBJECT_ACTIVE)
                            && (!object->parent->player_part() || version & MIS_SCENERY)) {
                            take_out(cell, i);
                            i--;
                        }
                    } else if (IS_A(object, OBJECT_ACTIVE)
                               && (!object->player_part() || version & MIS_SCENERY)) {
                        object->release_all();
                        take_out(cell, i);
                        i--;
                    } else if (IS_A(object, OBJECT_MINE)
                               && (!((Player *)object)->get_units_limit()
                                   || version & MIS_SCENERY)) {
                        object->release_all();
                        take_out(cell, i);
                        i--;
                    }
                }
            }
        finish_loading();
        unused.release();
        return 1;
    }
    work_out_tiles(0x80000001);
    show_loading_step(7);
    ByteText line;
    line.init();
    Building *other = 0;
    make_once(g_unlinked_objects, g_read_mis_body_statics, 1, destruct_unlinked_objects);
    make_once(g_unlinked_tiles, g_read_mis_body_statics, 2, destruct_unlinked_tiles);
    empty_links();
    read_string(stream, &line);
    while (line.buffer && line.buffer->length) {
        int to_x, to_y, linked;
        CountedObject *object = read_object_line(line.buffer->text, version & MIS_SCENERY,
                                                 &to_x, &to_y, &linked);
        if (to_x != -1 && object && is_on_level(this, to_x, to_y)) {
            add(&g_unlinked_objects, object);
            Position to(to_x, to_y, linked);
            int size = g_unlinked_tiles.count;
            g_unlinked_tiles.set_size_called(size + 1, -1, 1);
            g_unlinked_tiles.elements[size] = to;
        }
        read_string(stream, &line);
    }
    for (i = 0; i < g_unlinked_objects.count; i++) {
        Building *building = (Building *)g_unlinked_objects.elements[i];
        first_object_on(g_unlinked_tiles.elements[i].x, g_unlinked_tiles.elements[i].y,
                        g_unlinked_tiles.elements[i].z, (CountedObject **)&other);
        if (!other || !IS_A(other, OBJECT_BUILDING))
            continue;
        PlayerPart *part = building->player_part();
        if (other->player_part() != part)
            continue;
        int kind = building->values()->kind;
        if (kind == BUILDING_TELEPORT) {
            if (other->values()->kind == BUILDING_TELEPORT)
                building->link_and_mark_tile(other);
        } else if ((kind == BUILDING_GENERATOR || kind == BUILDING_SOLAR_BATTERY || kind == BUILDING_SILO
                    || kind == BUILDING_PLASMA_CANNON)
                   && other->values()->carried_building_entry == building->entry_id) {
            hold((CountedObject *&)building->carrier, (CountedObject *)other);
            if (!other->carries_all_it_can())
                other->start_carrying(building);
        }
    }
    empty_links();
    show_loading_step(4);
    work_out_tiles(0);
    if (other)
        other->give_up();
    line.release();
    unused.release();
    return 1;
}

// --- written ---------------------------------------------------------------------------

// A text written: its length, then its characters
static inline void write_name(Stream *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length);
    } else
        write_value(stream, 0);
}

// And written, for the editor
int Level::WriteMisBody(Stream *stream, unsigned version)
{
    ByteText unused;
    unused.init();
    int left = edges.left, top = edges.top;
    int width = edges.right - edges.left, height = edges.bottom - edges.top;
    int i;
    // The players' races, and which have something here
    for (i = 0; i < 16; i++) {
        header.starting_points[i].start_flags &= ~2;
        int race = g_players[i] ? g_players[i]->race : 0;
        header.starting_points[i].start_flags = header.starting_points[i].start_flags & ~0xc | race << 2;
    }
    int x, y;
    for (y = top >> 2; y < (height + top) >> 2; y++)
        for (x = left >> 2; x < (width + left) >> 2; x++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            i = -1;
            while (List<ByDestructor>::next_live(*cell, i)) {
                PlacedObject *object = (PlacedObject *)(*cell)->elements[i];
                if (!object->parent && IS_A(object, OBJECT_ACTIVE)
                    && !IS_A(object, OBJECT_STARTING_POINT))
                    header.starting_points[object->player_part()->player_number].start_flags |= 2;
            }
        }
    int sum = 0;
    for (y = top; y < height + top; y++)
        for (x = left; x < width + left; x++)
            sum += g_resources[y][x];
    header.resources_left = sum;
    if (!header.WriteMisHeader(stream, version)) {
        unused.release();
        return 0;
    }
    WORD count;
    if (is_land_unsaved == 0) {
        count = 0;
        stream->write(&count, sizeof count);
    } else {
        count = 1;
        stream->write(&count, sizeof count);
        ObjectStream land;
        IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
        land.construct_on(file ? file->construct_by_id(&header.land_id, MODE_READ | 0x6000) : 0);
        unsigned magic = value_of(&header.land_id);
        if (!read_magic(land, magic, MAGIC_LND_4, MAGIC_LND_3)) {
            land.destruct_called();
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
                was = g_tunnel_tile_looks[y][x] - was;
                stream->write(&was, sizeof was);
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                land.read(&was, sizeof was);
                was = g_terrain_kinds[y][x] - was;
                stream->write(&was, sizeof was);
            }
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++) {
                land.read(&was, sizeof was);
                was = g_resources[y][x] - was;
                stream->write(&was, sizeof was);
            }
        stream->write(&map_base_height, sizeof map_base_height);
        for (y = top; y < height + top; y++)
            for (x = left; x < width + left; x++)
                // The row's first tile each time, as the original has it, and as
                // it's read back
                stream->write(&g_water_height[y][left], sizeof(WORD));
        if (!stream->good()) {
            name.release();
            name.buffer = 0;
            land.destruct_called();
            unused.release();
            return 0;
        }
        name.release();
        name.buffer = 0;
        land.destruct_called();
    }
    count = (WORD)points.count;
    stream->write(&count, sizeof count);
    PointTable::Entry *position = points.count == 0 ? 0 : (PointTable::Entry *)-1;
    while (position) {
        unsigned key, value;
        position = points.next(position, key, value);
        write_value(stream, key);
        write_value(stream, value);
    }
    if (!is_one_level_file()) {
        for (y = top >> 2; y < (height + top) >> 2; y++)
            for (x = left >> 2; x < (width + left) >> 2; x++) {
                CellArray *cell = g_cells[y * GRID_WIDTH + x];
                write_value(stream, (BYTE)(cell != 0));
                if (cell)
                    cell->write(stream);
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
                if (!object->parent && write_object_line(object, left, top, &line))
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
extern "C" int read_map_header(const GUID *id, FullMissionHeader *header, unsigned version)
{
    ObjectStream stream;
    stream.construct_called();
    ByteText name;
    name.init();
    unsigned magic, land_magic;
    int width, height, border;
    IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    if (!stream.attach(file ? file->construct_by_id(id, MODE_READ | 0x6000) : 0))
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
    stream.own_finish();
    file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    if (!stream.attach(file ? file->construct_by_id(&header->header.land_id,
                                                    MODE_READ | 0x6000) : 0))
        goto failed;
    land_magic = value_of(&header->header.land_id);
    if (!read_magic(stream, land_magic, MAGIC_LND_4, MAGIC_LND_3))
        goto failed;
    if (stream.read(&width, sizeof width)->good() && width == header->header.land_width
        && stream.read(&height, sizeof height)->good()
        && height == header->header.land_height
        && stream.read(&border, sizeof border)->good()
        && border >= 0 && border < width / 2 && border < height / 2
        && read_string(&stream, &name)->good()) {
        header->land_name.assign(name.buffer->text);
        GUID tiles;
        if ((land_magic & 0xffff0000) == (MAGIC_LND_4 & 0xffff0000))
            stream.read(&tiles, sizeof tiles);
        else {
            ByteText named;
            named.init();
            read_string(&stream, &named);
            tiles = *file_id_in_directory(NAME_TERRAIN, g_empty_text, named.buffer->text);
            named.release();
        }
        if (!stream.good())
            goto failed;
        stream.own_finish();
        bool gone;
        {
            ByteText found;
            g_index.name_of_id(&found, &tiles);
            gone = found.is(g_empty_text) != 0;
            found.release();
        }
        if (gone)
            tiles = file_id(g_default_tile_set_name, true);
        header->tile_set_id = tiles;
        {
            ByteText found;
            const char *chars;
            IndexRecord entry;
            const char *path = g_index.name_of_id(&found, &tiles)->buffer->text;
            entry.construct();
            if (g_index.find_file(path, &entry))
                chars = entry.entry_name.buffer->text;      // the index keeps it
            else
                chars = g_empty_text;   // (a mod's tile set can say that a file holds it which isn't there)
            entry.destruct();
            found.release();
            header->tile_set_file.assign(chars);
        }
        if (value_of(&tiles) != MAGIC_TERRAIN)
            goto failed;
        file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
        if (!stream.attach(file ? file->construct_by_id(&tiles, MODE_READ) : 0))
            goto failed;
        BYTE first;
        stream.read(&first, sizeof first);
        if (!stream.good())
            goto failed;
        header->tile_set_first_byte = first;
        name.release();
        name.buffer = 0;
        stream.destruct_called();
        return 1;
    }
failed:
    name.release();
    name.buffer = 0;
    stream.destruct_called();
    return 0;
}
