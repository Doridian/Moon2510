// A tile set's file (Terrains, .dat) read: the terrain's tiles by the kinds
// of their corners (src/tiles.cpp), and the textures' file it names.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "names.h"
#include "landfile.h"
#include "stream.h"
#include "mapview.h"
#include "../port/runtime/filefaults.h"

extern "C" TileTable g_tile_table;              // the terrain's tiles
extern "C" GUID g_terrain_file_id;              // the id of the file they're from
extern "C" ByteText g_terrain_file_name;        // its name, in the file or the index
extern "C" DWORD g_terrain_type;                // the tile set, in the low byte


extern "C" int turn_corners_lowest(WORD *corners);
extern "C" int redraw_level(Level *level, int a);
extern "C" int load_terrain_look(const char *file);
extern "C" void destroy_objects(CountedObject **objects, int count);            // level.cpp
extern "C" void show_loading_step(int step);

enum {
    MAGIC_TERRAIN_4 = 0x04004454,
    MAGIC_TERRAIN_5 = 0x05004454,
    NAME_TERRAIN_TEXTURES = 0x1103,
    TERRAIN_TILES = 0x201,
    TERRAIN_TYPES = 8,                  // the tile sets the game has its light for
    TERRAIN_BUCKETS = 113
};

// MFC's RemoveAll and InitHashTable
static inline void empty_tiles()
{
    if (g_tile_table.buckets) {
        for (unsigned i = 0; i < g_tile_table.bucket_count; i++)
            for (TileTable::Entry *entry = g_tile_table.buckets[i]; entry;
                 entry = entry->next)
                destroy_objects((CountedObject **)&entry->numbers, 1);
        if (g_tile_table.buckets)
            deallocate(g_tile_table.buckets);
    }
    g_tile_table.buckets = 0;
    g_tile_table.count = 0;
    g_tile_table.free_entries = 0;
    g_tile_table.blocks->free_chain();
    g_tile_table.blocks = 0;
    if (g_tile_table.buckets) {
        deallocate(g_tile_table.buckets);
        g_tile_table.buckets = 0;
    }
    g_tile_table.buckets = (TileTable::Entry **)allocate_cleared(
        TERRAIN_BUCKETS * sizeof(TileTable::Entry *));
    memset(g_tile_table.buckets, 0, TERRAIN_BUCKETS * sizeof(TileTable::Entry *));
    g_tile_table.bucket_count = TERRAIN_BUCKETS;
}

// MFC's operator []
static inline ShortArray *&tiles_of(WORD key)
{
    unsigned hash = (key >> 4) % g_tile_table.bucket_count;
    TileTable::Entry *entry = 0;
    if (!g_tile_table.buckets) {
        unsigned buckets = g_tile_table.bucket_count;
        g_tile_table.buckets = (TileTable::Entry **)allocate_cleared(
            buckets * sizeof(TileTable::Entry *));
        memset(g_tile_table.buckets, 0, buckets * sizeof(TileTable::Entry *));
        g_tile_table.bucket_count = buckets;
    } else
        for (entry = g_tile_table.buckets[hash]; entry; entry = entry->next)
            if (entry->key == key)
                break;
    if (!entry) {
        entry = g_tile_table.new_entry();
        entry->bucket = hash;
        entry->key = key;
        entry->next = g_tile_table.buckets[hash];
        g_tile_table.buckets[hash] = entry;
    }
    return entry->numbers;
}

// Its first number, from the index or the file, and its name with it
static inline bool open_terrain(ObjectStream &stream, const GUID *id)
{
    unsigned magic = value_of(id);
    if (magic == MAGIC_TERRAIN_5) {
        const char *name;
        {
            ByteText path;
            IndexRecord entry;
            const char *file = g_index.name_of_id(&path, id)->buffer->text;
            entry.construct();
            if (g_index.find_file(file, &entry))
                name = entry.entry_name.buffer->text;       // the index keeps it
            else
                name = g_empty_text;
            entry.destruct();
            path.release();
        }
        g_terrain_file_name.assign(name);
        return true;
    }
    stream.read(&magic, sizeof magic);
    if (!stream.good() || magic != MAGIC_TERRAIN_4)
        return false;
    read_string(&stream, &g_terrain_file_name);
    return true;
}

extern "C" int LoadTerrainDat(const GUID *id)
{
    ByteText textures;
    textures.init();
    if (g_terrain_file_id == *id) {
        textures.release();
        return 1;
    }
    empty_tiles();
    g_terrain_file_id = g_no_guid;      // until they're another's
    ObjectStream stream;
    IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    stream.construct_on(file ? file->construct_by_id(id, MODE_READ) : 0);
    if (!open_terrain(stream, id)) {
        stream.destruct_called();
        textures.release();
        moon_fault("its tile set isn't there");
        return 0;
    }
    BYTE type = TERRAIN_TYPES;
    stream.read(&type, 1);
    if (type >= TERRAIN_TYPES) {
        stream.destruct_called();
        textures.release();
        moon_fault("there's no such kind of terrain");
        return 0;
    }
    g_terrain_type = (g_terrain_type & ~0xffu) | type;
    for (int tile = 0; tile < TERRAIN_TILES; tile++) {
        if (!stream.good())
            break;
        WORD key = 0xffff;
        stream.read(&key, sizeof key);
        if (key == 0xffff)
            break;
        int turned = turn_corners_lowest(&key);
        ShortArray *tiles;
        if (!g_tile_table.lookup(key, tiles)) {
            tiles = (ShortArray *)allocate_cleared(sizeof(ShortArray));
            if (tiles) {
                tiles->elements = 0;
                tiles->grow_by = 0;
                tiles->room = 0;
                tiles->count = 0;
                set_vftable(tiles, &ShortArray::vftable);
            }
        }
        int size = tiles->count;
        tiles->set_size(size + 1, -1, 1);
        tiles->elements[size] = (WORD)(turned << 9 | tile);
        tiles_of(key) = tiles;
    }
    int colours[8];
    read_string(&stream, &textures);
    stream.read(colours, sizeof colours);
    if (!stream.good()) {
        stream.destruct_called();
        textures.release();
        moon_fault("the tile set isn't whole");
        return 0;
    }
    stream.own_finish();
    memcpy(&g_map_shades[7][SHADE_GROUND], colours, sizeof colours);
    redraw_level(0, 0);
    g_terrain_file_id = *id;
    int loaded;
    {
        ByteText path;
        loaded = load_terrain_look(resource_name(&path, NAME_TERRAIN_TEXTURES, g_empty_text,
                                                 textures.buffer->text, 0)->buffer->text);
        path.release();
    }
    show_loading_step(1);
    stream.destruct_called();
    textures.release();
    return loaded;
}
