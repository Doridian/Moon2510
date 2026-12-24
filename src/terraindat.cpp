// A tile set's file (Terrains, .dat) read: the terrain's tiles by the kinds
// of their corners (src/tiles.cpp), and the textures' file it names.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "names.h"
#include "landfile.h"
#include "stream.h"
#include "mapview.h"

extern "C" TileTable g_tile_table;              // the terrain's tiles
extern "C" GUID DAT_0091c8a8;                   // the id of the file they're from
extern "C" ByteText DAT_0091c8a0;               // its name, in the file or the index
extern "C" DWORD DAT_0078b098;                  // the tile set, in the low byte


extern "C" int __stdcall FUN_00562790(WORD *corners);
extern "C" int __stdcall FUN_004692a0(Level *level, int a);
extern "C" int __stdcall FUN_005ce270(const char *file);
extern "C" void __stdcall FUN_00562860(CountedObject **objects, int count);    // level.cpp
extern "C" void __stdcall FUN_0046a0d0(int step);

enum {
    MAGIC_TERRAIN_4 = 0x04004454,
    MAGIC_TERRAIN_5 = 0x05004454,
    NAME_TERRAIN_TEXTURES = 0x1103,
    TERRAIN_TILES = 0x201,
    TERRAIN_BUCKETS = 113
};

// MFC's RemoveAll and InitHashTable
static __forceinline void empty_tiles()
{
    if (g_tile_table.field_4) {
        for (unsigned i = 0; i < g_tile_table.field_8; i++)
            for (TileTable::Entry *entry = g_tile_table.field_4[i]; entry;
                 entry = entry->next)
                FUN_00562860((CountedObject **)&entry->field_c, 1);
        if (g_tile_table.field_4)
            deallocate(g_tile_table.field_4);
    }
    g_tile_table.field_4 = 0;
    g_tile_table.field_c = 0;
    g_tile_table.field_10 = 0;
    g_tile_table.field_14->free_chain();
    g_tile_table.field_14 = 0;
    if (g_tile_table.field_4) {
        deallocate(g_tile_table.field_4);
        g_tile_table.field_4 = 0;
    }
    g_tile_table.field_4 = (TileTable::Entry **)allocate_cleared(
        TERRAIN_BUCKETS * sizeof(TileTable::Entry *));
    memset(g_tile_table.field_4, 0, TERRAIN_BUCKETS * sizeof(TileTable::Entry *));
    g_tile_table.field_8 = TERRAIN_BUCKETS;
}

// MFC's operator []
static __forceinline Class_0073a9b8 *&tiles_of(WORD key)
{
    unsigned hash = (key >> 4) % g_tile_table.field_8;
    TileTable::Entry *entry = 0;
    if (!g_tile_table.field_4) {
        unsigned buckets = g_tile_table.field_8;
        g_tile_table.field_4 = (TileTable::Entry **)allocate_cleared(
            buckets * sizeof(TileTable::Entry *));
        memset(g_tile_table.field_4, 0, buckets * sizeof(TileTable::Entry *));
        g_tile_table.field_8 = buckets;
    } else
        for (entry = g_tile_table.field_4[hash]; entry; entry = entry->next)
            if (entry->key == key)
                break;
    if (!entry) {
        entry = g_tile_table.FUN_0056d3e0();
        entry->bucket = hash;
        entry->key = key;
        entry->next = g_tile_table.field_4[hash];
        g_tile_table.field_4[hash] = entry;
    }
    return entry->field_c;
}

// Its first number, from the index or the file, and its name with it
static __forceinline bool open_terrain(ObjectStream &stream, const GUID *id)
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
                name = 0;
            entry.destruct();
            path.release();
        }
        DAT_0091c8a0.assign(name);
        return true;
    }
    stream.read(&magic, sizeof magic);
    if (!stream.good() || magic != MAGIC_TERRAIN_4)
        return false;
    read_string(&stream, &DAT_0091c8a0);
    return true;
}

extern "C" int __stdcall LoadTerrainDat(const GUID *id)
{
    ByteText textures;
    textures.init();
    if (DAT_0091c8a8 == *id) {
        textures.release();
        return 1;
    }
    empty_tiles();
    ObjectStream stream;
    IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    stream.FUN_006eee00(file ? file->FUN_006f5780(id, MODE_READ) : 0);
    if (!open_terrain(stream, id)) {
        stream.FUN_006eeed0();
        textures.release();
        return 0;
    }
    stream.read(&DAT_0078b098, 1);
    for (int tile = 0; tile < TERRAIN_TILES; tile++) {
        if (!stream.good())
            break;
        WORD key;
        stream.read(&key, sizeof key);
        if (key == 0xffff)
            break;
        int turned = FUN_00562790(&key);
        Class_0073a9b8 *tiles;
        if (!g_tile_table.lookup(key, tiles)) {
            tiles = (Class_0073a9b8 *)allocate_cleared(sizeof(Class_0073a9b8));
            if (tiles) {
                tiles->elements = 0;
                tiles->grow_by = 0;
                tiles->room = 0;
                tiles->count = 0;
                set_vftable(tiles, &Class_0073a9b8::vftable);
            }
        }
        int size = tiles->count;
        tiles->FUN_00525b90(size + 1, -1, 1);
        tiles->elements[size] = (WORD)(turned << 9 | tile);
        tiles_of(key) = tiles;
    }
    int colours[8];
    read_string(&stream, &textures);
    stream.read(colours, sizeof colours);
    if (!stream.good()) {
        stream.FUN_006eeed0();
        textures.release();
        return 0;
    }
    stream.FUN_006eef90();
    memcpy(&DAT_0078a094[7][SHADE_GROUND], colours, sizeof colours);
    FUN_004692a0(0, 0);
    DAT_0091c8a8 = *id;
    int loaded;
    {
        ByteText path;
        loaded = FUN_005ce270(resource_name(&path, NAME_TERRAIN_TEXTURES, g_empty_text,
                                            textures.buffer->text, 0)->buffer->text);
        path.release();
    }
    FUN_0046a0d0(1);
    stream.FUN_006eeed0();
    textures.release();
    return loaded;
}
