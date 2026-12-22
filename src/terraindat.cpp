// A tile set's file (Terrains, .dat) read: the terrain's tiles by the kinds
// of their corners (src/tiles.cpp), and the textures' file it names.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "names.h"
#include "landfile.h"
#include "stream.h"

extern "C" Class_0073a910 DAT_0078a070;         // the terrain's tiles
extern "C" GUID DAT_0091c8a8;                   // the id of the file they're from
extern "C" Type_006fe590 DAT_0091c8a0;          // its name, in the file or the index
extern "C" DWORD DAT_0078b098;                  // the tile set, in the low byte
extern "C" int DAT_0078b074[8];                 // the colours the map view has the ground in, by kind

extern "C" int __stdcall FUN_00562790(WORD *corners);
extern "C" int __stdcall FUN_004692a0(Class_0073a940 *level, int a);
extern "C" int __stdcall FUN_005ce270(const char *file);
extern "C" void __stdcall FUN_0046a0d0(int step);

enum {
    MAGIC_TERRAIN_4 = 0x04004454,
    MAGIC_TERRAIN_5 = 0x05004454,
    NAME_TERRAIN_TEXTURES = 0x1103,
    TERRAIN_TILES = 0x201,
    TERRAIN_BUCKETS = 113
};

// The arrays of the map's entries given back
extern "C" void __stdcall LS_00565370(Class_0073a9b8 **array, int count)
{
    while (--count >= 0)
        if (array[count])
            array[count]->FUN_00525510(1);
}

// MFC's RemoveAll and InitHashTable
static __forceinline void empty_tiles()
{
    if (DAT_0078a070.field_4) {
        for (unsigned i = 0; i < DAT_0078a070.field_8; i++)
            for (Class_0073a910::Entry *entry = DAT_0078a070.field_4[i]; entry;
                 entry = entry->field_0)
                LS_00565370(&entry->field_c, 1);
        if (DAT_0078a070.field_4)
            FUN_0071e2bc(DAT_0078a070.field_4);
    }
    DAT_0078a070.field_4 = 0;
    DAT_0078a070.field_c = 0;
    DAT_0078a070.field_10 = 0;
    DAT_0078a070.field_14->FUN_006ffe50();
    DAT_0078a070.field_14 = 0;
    if (DAT_0078a070.field_4) {
        FUN_0071e2bc(DAT_0078a070.field_4);
        DAT_0078a070.field_4 = 0;
    }
    DAT_0078a070.field_4 = (Class_0073a910::Entry **)FUN_006f32e0(
        TERRAIN_BUCKETS * sizeof(Class_0073a910::Entry *));
    memset(DAT_0078a070.field_4, 0, TERRAIN_BUCKETS * sizeof(Class_0073a910::Entry *));
    DAT_0078a070.field_8 = TERRAIN_BUCKETS;
}

// MFC's operator []
static __forceinline Class_0073a9b8 *&tiles_of(WORD key)
{
    unsigned hash = (key >> 4) % DAT_0078a070.field_8;
    Class_0073a910::Entry *entry = 0;
    if (!DAT_0078a070.field_4) {
        unsigned buckets = DAT_0078a070.field_8;
        DAT_0078a070.field_4 = (Class_0073a910::Entry **)FUN_006f32e0(
            buckets * sizeof(Class_0073a910::Entry *));
        memset(DAT_0078a070.field_4, 0, buckets * sizeof(Class_0073a910::Entry *));
        DAT_0078a070.field_8 = buckets;
    } else
        for (entry = DAT_0078a070.field_4[hash]; entry; entry = entry->field_0)
            if (entry->field_8 == key)
                break;
    if (!entry) {
        entry = DAT_0078a070.FUN_0056d3e0();
        entry->field_4 = hash;
        entry->field_8 = key;
        entry->field_0 = DAT_0078a070.field_4[hash];
        DAT_0078a070.field_4[hash] = entry;
    }
    return entry->field_c;
}

// Its first number, from the index or the file, and its name with it
static __forceinline bool open_terrain(Class_0073cfb0 &stream, const GUID *id)
{
    unsigned magic = value_of(id);
    if (magic == MAGIC_TERRAIN_5) {
        const char *name;
        {
            Type_006fe590 path;
            Type_006f67d0 entry;
            const char *file = DAT_00759f58.FUN_006f7a70(&path, id)->field_0->field_c;
            entry.FUN_006f67d0();
            if (DAT_00759f58.FUN_006f7530(file, &entry))
                name = entry.field_c.field_0->field_c;      // the index keeps it
            else
                name = 0;
            entry.FUN_00408670();
            path.release();
        }
        DAT_0091c8a0.assign(name);
        return true;
    }
    stream.FUN_006f4590(&magic, sizeof magic);
    if (!stream.good() || magic != MAGIC_TERRAIN_4)
        return false;
    FUN_006ff0e0(&stream, &DAT_0091c8a0);
    return true;
}

extern "C" int __stdcall LoadTerrainDat(const GUID *id)
{
    Type_006fe590 textures;
    textures.init();
    if (DAT_0091c8a8 == *id) {
        textures.release();
        return 1;
    }
    empty_tiles();
    Class_0073cfb0 stream;
    Class_0073d0b4 *file = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
    stream.FUN_006eee00(file ? file->FUN_006f5780(id, MODE_READ) : 0);
    if (!open_terrain(stream, id)) {
        stream.FUN_006eeed0();
        textures.release();
        return 0;
    }
    stream.FUN_006f4590(&DAT_0078b098, 1);
    for (int tile = 0; tile < TERRAIN_TILES; tile++) {
        if (!stream.good())
            break;
        WORD key;
        stream.FUN_006f4590(&key, sizeof key);
        if (key == 0xffff)
            break;
        int turned = FUN_00562790(&key);
        Class_0073a9b8 *tiles;
        if (!DAT_0078a070.lookup(key, tiles)) {
            tiles = (Class_0073a9b8 *)FUN_006f32e0(sizeof(Class_0073a9b8));
            if (tiles) {
                tiles->field_4 = 0;
                tiles->field_10 = 0;
                tiles->field_c = 0;
                tiles->field_8 = 0;
                set_vftable(tiles, &Class_0073a9b8::vftable);
            }
        }
        int size = tiles->field_8;
        tiles->FUN_00525b90(size + 1, -1, 1);
        tiles->field_4[size] = (WORD)(turned << 9 | tile);
        tiles_of(key) = tiles;
    }
    int colours[8];
    FUN_006ff0e0(&stream, &textures);
    stream.FUN_006f4590(colours, sizeof colours);
    if (!stream.good()) {
        stream.FUN_006eeed0();
        textures.release();
        return 0;
    }
    stream.FUN_006eef90();
    memcpy(DAT_0078b074, colours, sizeof colours);
    FUN_004692a0(0, 0);
    DAT_0091c8a8 = *id;
    int loaded;
    {
        Type_006fe590 path;
        loaded = FUN_005ce270(FUN_00462c40(&path, NAME_TERRAIN_TEXTURES, DAT_00759e7c,
                                           textures.field_0->field_c, 0)->field_0->field_c);
        path.release();
    }
    FUN_0046a0d0(1);
    stream.FUN_006eeed0();
    textures.release();
    return loaded;
}
