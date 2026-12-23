// A level (Class_0073a940) made, with its mission's header; its land's file
// read into the grids, or a flat one made; and the land written
// (docs/FORMATS.md, ".lnd").
#include <windows.h>
#include <objbase.h>
#include <string.h>
#include "player.h"
#include "mission.h"
#include "landfile.h"
#include "levels.h"
#include "names.h"
#include "progress.h"
#include "resize.h"
#include "region.h"
#include "serial.h"
#include "port.h"

enum {
    NAME_TERRAIN = 0x1104,
    NAME_LND = 0x1301,

    STAND_FLAT = 0x800,                 // a flat land's height,
    TUNNEL_NONE = 0xa00,                // the tunnels' where there's none,
    LOOK_NONE = 0x40,                   // and their look
    TERRAIN_FLAT = 3
};

extern "C" int DAT_0073a8d0[][2];               // the light at night and by day, by tile set
extern "C" DWORD DAT_0078b098;                  // the tile set's number
extern "C" const GUID DAT_0091c8a8;             // its id in the index
extern "C" BYTE DAT_007b00a0[256][256];         // by tile, below 0x40 where a tunnel is dug
extern "C" WORD DAT_0095c8b8[2][256][256];      // the heights of what stands, by layer:
                                                // the tunnels' 0x200 more where there's none
extern "C" BYTE DAT_008780a0[256][256];         // the terrain's kinds, bits 0 to 2
extern "C" const char DAT_00749460[];           // the tile set there is without another,
extern "C" const char DAT_00749474[];           // and a flat land's

extern "C" const GUID *__cdecl FUN_00465e80(unsigned id, const char *format, ...);
// The tiles' textures loaded, a level's place given
extern "C" void __stdcall FUN_00469ed0(const GUID *terrain, const RECT *, int number);
extern "C" void __stdcall FUN_00469bf0(const WCHAR *title);     // the loading window's
extern "C" void __stdcall FUN_0046a0d0(int step);               // its bar moved on
extern "C" int __stdcall LoadTerrainDat(const GUID *id);        // a tile set read

// The light for the time of day (0x568340)
static __forceinline int light_now()
{
    int time = DAT_00767a50 >> 6 & 0xff;
    int night = DAT_0073a8d0[(BYTE)DAT_0078b098][0], day = DAT_0073a8d0[(BYTE)DAT_0078b098][1];
    int light;
    if (time > 70 && time <= 95)
        light = (day - night) * (time - 70) / 25 + night;
    else if (time > 180 && time <= 210)
        light = (day - night) * (210 - time) / 30 + night;
    else if (time > 95 && time <= 180)
        light = day;
    else
        light = night;
    return light;
}

static __forceinline void set_edges(RECT &edges, int left, int top, int right, int bottom)
{
    RECT made = { left, top, right, bottom };
    edges = made;
}

// --- a level made -----------------------------------------------------------------------

template <class A>
static __forceinline void make_empty(A *array, const Vftable *table)
{
    array->field_4 = 0;
    array->field_10 = 0;
    array->field_c = 0;
    array->field_8 = 0;
    set_vftable(array, table);
}

// MFC's InitHashTable
static __forceinline void make_buckets(Class_0073a978 &points, unsigned count)
{
    if (points.field_4) {
        FUN_0071e2bc(points.field_4);
        points.field_4 = 0;
    }
    points.field_4 = (Class_0073a978::Entry **)FUN_006f32e0(count * sizeof *points.field_4);
    memset(points.field_4, 0, count * sizeof *points.field_4);
    points.field_8 = count;
}

// Its members made, with a mission's header or an empty one, no wind, the
// light for the time of day's night; and its mission, with a script
Class_0073a940 *Class_0073a940::FUN_0055bae0(const Type_00568a30 *header, Type_006ce670 *script)
{
    ((Class_0073d138 *)this)->FUN_006ffb60();
    field_8.left = 0;
    field_8.top = 0;
    field_8.right = 0;
    field_8.bottom = 0;
    field_18.field_0 = 0;
    field_18.init();
    field_1c.field_0 = 0;
    field_1c.init();
    field_20 = 0;
    field_48.construct();
    field_108.FUN_0056d820();
    field_178.FUN_0056ccb0(10);
    set_vftable(&field_178, &Class_0073a978::vftable);
    make_empty(&field_194, &Class_0073a968::vftable);
    make_empty(&field_1a8, &Class_0073a958::vftable);
    set_vftable(this, &vftable);
    make_buckets(field_178, 17);
    RECT none = { 0, 0, 0, 0 };
    field_8 = none;
    if (header)
        field_48.copy(header);
    field_24 = 0;
    field_2c = 0x800;
    field_30 = 0x10;
    field_34 = 0x10;
    field_38 = 2;
    field_3c = 5;
    field_40 = 0;
    field_28 = 0x80001f3a;
    field_108.FUN_0056dd30(this);
    field_f0 = 0;
    field_f4 = 0;
    field_f8 = 0;
    field_fc = 0;
    field_100 = 0;
    field_104 = 0;
    field_ec = DAT_0073a8d0[(BYTE)DAT_0078b098][0];
    field_1bc = 20;
    field_1c0 = 0;
    Class_0073ac24 *mission = (Class_0073ac24 *)FUN_006f32e0(sizeof(Class_0073ac24));
    mission = mission ? mission->FUN_00590300(this, script) : 0;
    Class_0073ac24 *old = field_20;
    if (old && --old->field_4 == 0)
        old->FUN_005901d0(1);
    field_20 = mission;
    return this;
}

// --- its land ---------------------------------------------------------------------------

// The id the index has for a name of nothing: whether that's so
static __forceinline int unknown_id(const GUID *id)
{
    Type_006fe590 name;
    DAT_00759f58.FUN_006f7a70(&name, id);
    int none = same(name, DAT_00759e7c);
    name.release();
    return none;
}

// The land's file after its magic and size
int Class_0073a940::ReadLnd(Class_0073d078 *stream, const GUID *id, int width, int height,
                            unsigned version, int x, int y, int number)
{
    if (!stream->FUN_006f4590(&field_34, sizeof field_34)->good() || field_34 < 0
        || field_34 >= width / 2 || field_34 >= height / 2)
        return 0;
    FUN_006ff0e0(stream, &field_18);
    look_up_text(&field_1c, field_18.field_0->field_c);
    FUN_00469bf0(field_1c.field_0->field_c);
    GUID tiles;
    if ((version & 0xffff0000) == (MAGIC_LND_4 & 0xffff0000)) {
        stream->FUN_006f4590(&tiles, sizeof tiles);
        if (unknown_id(&tiles))
            tiles = file_id(DAT_00749460, false);
    } else {
        Type_006fe590 name;
        name.init();
        FUN_006ff0e0(stream, &name);
        tiles = *FUN_00465e80(NAME_TERRAIN, DAT_00759e7c, name.field_0->field_c);
        name.release();
    }
    if (number == 0 || number == 1) {
        RECT edges = { x, y, width + x, height + y };
        FUN_00469ed0(&tiles, &edges, number);
    }
    if (field_48.field_20 & 1) {
        if (width != field_48.field_1c || height != field_48.field_1e
            || memcmp(&field_48.field_4, id, sizeof *id) != 0)
            return 0;
    }
    field_48.field_1c = width;
    field_48.field_1e = height;
    field_48.field_20 |= 1;
    if (!LoadTerrainDat(&tiles))
        return 0;
    field_ec = light_now();
    if (!stream->good() || width <= 0 || width + x > 256 || height <= 0 || height + y > 256
        || width & 0xf || height & 0xf || x & 0xf || y & 0xf)
        return 0;
    int right = width + x, bottom = height + y;
    set_edges(field_8, x, y, right, bottom);
    int row, i;
    for (row = y; row < bottom; row++) {
        stream->FUN_006f4590(&DAT_0099c8b8[row][x], width * sizeof(WORD));
        memcpy(&DAT_0095c8b8[0][row][x], &DAT_0099c8b8[row][x], width * sizeof(WORD));
    }
    for (row = y; row < bottom; row++) {
        stream->FUN_006f4590(&DAT_007b00a0[row][x], width);
        for (i = x; i < right; i++)
            DAT_0095c8b8[1][row][i] = TUNNEL_NONE;
    }
    for (row = y; row < bottom; row++)
        stream->FUN_006f4590(&DAT_008780a0[row][x], width);
    for (row = y; row < bottom; row++)
        stream->FUN_006f4590(&DAT_009bc8b8[row][x], width);
    stream->FUN_006f4590(&field_2c, sizeof field_2c);
    for (row = y; row < bottom; row++)
        for (i = x; i < right; i++)
            stream->FUN_006f4590(&DAT_008180a0[row][i], sizeof(WORD));
    FUN_0046a0d0(2);
    if (!stream->good())
        return 0;
    field_44 = 0;
    return 1;
}

// A flat land of a size at a place, with the tile set there is, or one read
int Class_0073a940::FUN_0055c5d0(int width, int height, int x, int y)
{
    if (width <= 0 || width + x > 256 || height <= 0 || height + y > 256
        || width & 0xf || height & 0xf || x & 0xf || y & 0xf)
        return 0;
    int right = width + x, bottom = height + y;
    set_edges(field_8, x, y, right, bottom);
    field_48.field_1c = width;
    field_48.field_1e = height;
    field_48.field_20 |= 1;
    if (DAT_0091c8a8 == DAT_0073ded8) {
        if (!LoadTerrainDat(FUN_00465e80(NAME_TERRAIN, DAT_00759e7c, DAT_00749474)))
            return 0;
    }
    field_ec = light_now();
    int row, i;
    for (row = y; row < bottom; row++)
        for (i = x; i < right; i++) {
            DAT_008180a0[row][i] = 0;
            DAT_007b00a0[row][i] = LOOK_NONE;
            DAT_0099c8b8[row][i] = STAND_FLAT;
            DAT_0095c8b8[0][row][i] = STAND_FLAT;
            DAT_0095c8b8[1][row][i] = TUNNEL_NONE;
        }
    for (row = y; row < bottom; row++)
        for (i = x; i < right; i++)
            DAT_008780a0[row][i] = TERRAIN_FLAT;
    for (row = y; row < bottom; row++)
        memset(&DAT_009bc8b8[row][x], 0, width);
    field_44 = 1;
    return 1;
}

// A text in bytes: its length, then its characters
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

// The land written under a name, its id a new one unless it's given
int Class_0073a940::SaveLnd(const char *name, const GUID *id, unsigned version)
{
    Type_006fe590 unused;
    unused.init();
    unsigned magic = MAGIC_LND_4;
    if (version & 0xffff0000)
        magic = (magic & 0xffff) ^ (version & 0xffff0000);
    Class_0073d0b4 *file = (Class_0073d0b4 *)FUN_006f32e0(sizeof(Class_0073d0b4));
    Class_0073cfb0 land;
    land.FUN_006eee00(file ? file->FUN_006f5730(
        FUN_00462c40(TEMPORARY(Name_maps()), NAME_LND, DAT_00759e7c, name)->chars(),
        MODE_WRITE | 0x6000) : 0);
    GUID made;
    if (*id == DAT_0073ded8) {
        if (CoCreateGuid(&made) != S_OK) {
            land.field_8 = STATUS_FAILED;
            goto opened;
        }
        id = &made;
    }
    land.FUN_006f5d30(id, name, magic, 1);
opened:
    int left = field_8.left, top = field_8.top;
    int width = field_8.right - field_8.left, height = field_8.bottom - field_8.top;
    int row, i;
    if (!land.FUN_006f4990(&width, sizeof width)->good()
        || !land.FUN_006f4990(&height, sizeof height)->good()
        || !land.FUN_006f4990(&field_34, sizeof field_34)->good())
        goto failed;
    write_name(&land, field_18.field_0->field_c);
    land.FUN_006f4990(&DAT_0091c8a8, sizeof DAT_0091c8a8);
    for (row = top; row < height + top; row++)
        land.FUN_006f4990(&DAT_0099c8b8[row][left], width * sizeof(WORD));
    for (row = top; row < height + top; row++)
        land.FUN_006f4990(&DAT_007b00a0[row][left], width);
    for (row = top; row < height + top; row++)
        land.FUN_006f4990(&DAT_008780a0[row][left], width);
    for (row = top; row < height + top; row++)
        land.FUN_006f4990(&DAT_009bc8b8[row][left], width);
    land.FUN_006f4990(&field_2c, sizeof field_2c);
    for (row = top; row < height + top; row++)
        for (i = left; i < width + left; i++)
            land.FUN_006f4990(&DAT_008180a0[row][i], sizeof(WORD));
    if (!land.good()) {
failed:
        land.FUN_006eeed0();
        unused.destroy();
        return 0;
    }
    land.FUN_006eef90();
    {
        Type_006fe590 path;
        field_48.field_4 = file_id(FUN_00462c40(&path, NAME_LND, DAT_00759e7c, name)->chars(), true);
        path.release();
    }
    field_44 = 0;
    land.FUN_006eeed0();
    unused.destroy();
    return 1;
}
