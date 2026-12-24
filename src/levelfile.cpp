// A level (Level) made, with its mission's header; its land's file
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

extern "C" int DAT_0073a8d0[8][2];               // the light at night and by day, by tile set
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
    int time = g_world_tick >> 6 & 0xff;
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
    array->elements = 0;
    array->grow_by = 0;
    array->room = 0;
    array->count = 0;
    set_vftable(array, table);
}

// MFC's InitHashTable
static __forceinline void make_buckets(Class_0073a978 &points, unsigned count)
{
    if (points.field_4) {
        deallocate(points.field_4);
        points.field_4 = 0;
    }
    points.field_4 = (Class_0073a978::Entry **)allocate_cleared(count * sizeof *points.field_4);
    memset(points.field_4, 0, count * sizeof *points.field_4);
    points.field_8 = count;
}

// Its members made, with a mission's header or an empty one, no wind, the
// light for the time of day's night; and its mission, with a script
Level *Level::FUN_0055bae0(const MissionHeader *header, RunningScript *script)
{
    ((SavedObject *)this)->construct();
    edges.left = 0;
    edges.top = 0;
    edges.right = 0;
    edges.bottom = 0;
    field_18.buffer = 0;
    field_18.init();
    field_1c.buffer = 0;
    field_1c.init();
    mission = 0;
    this->header.construct();
    weather.construct();
    points.FUN_0056ccb0(10);
    set_vftable(&points, &Class_0073a978::vftable);
    make_empty(&field_194, &Class_0073a968::vftable);
    make_empty(&field_1a8, &Class_0073a958::vftable);
    set_vftable(this, &vftable);
    make_buckets(points, 17);
    RECT none = { 0, 0, 0, 0 };
    edges = none;
    if (header)
        this->header.copy(header);
    field_24 = 0;
    field_2c = 0x800;
    field_30 = 0x10;
    border = 0x10;
    field_38 = 2;
    field_3c = 5;
    field_40 = 0;
    field_28 = 0x80001f3a;
    weather.FUN_0056dd30(this);
    field_f0 = 0;
    field_f4 = 0;
    field_f8 = 0;
    field_fc = 0;
    field_100 = 0;
    field_104 = 0;
    field_ec = DAT_0073a8d0[(BYTE)DAT_0078b098][0];
    field_1bc = 20;
    field_1c0 = 0;
    Mission *mission = (Mission *)allocate_cleared(sizeof(Mission));
    mission = mission ? mission->construct(this, script) : 0;
    Mission *old = this->mission;
    if (old && --old->field_4 == 0)
        old->deleting_destructor(1);
    this->mission = mission;
    return this;
}

// --- its land ---------------------------------------------------------------------------

// The id the index has for a name of nothing: whether that's so
static __forceinline int unknown_id(const GUID *id)
{
    ByteText name;
    g_index.name_of_id(&name, id);
    int none = same(name, g_empty_text);
    name.release();
    return none;
}

// The land's file after its magic and size
int Level::ReadLnd(Stream *stream, const GUID *id, int width, int height,
                   unsigned version, int x, int y, int number)
{
    if (!stream->read(&border, sizeof border)->good() || border < 0
        || border >= width / 2 || border >= height / 2)
        return 0;
    read_string(stream, &field_18);
    look_up_text(&field_1c, field_18.buffer->text);
    FUN_00469bf0(field_1c.buffer->text);
    GUID tiles;
    if ((version & 0xffff0000) == (MAGIC_LND_4 & 0xffff0000)) {
        stream->read(&tiles, sizeof tiles);
        if (unknown_id(&tiles))
            tiles = file_id(DAT_00749460, false);
    } else {
        ByteText name;
        name.init();
        read_string(stream, &name);
        tiles = *FUN_00465e80(NAME_TERRAIN, g_empty_text, name.buffer->text);
        name.release();
    }
    if (number == 0 || number == 1) {
        RECT edges = { x, y, width + x, height + y };
        FUN_00469ed0(&tiles, &edges, number);
    }
    if (header.field_20 & 1) {
        if (width != header.field_1c || height != header.field_1e
            || memcmp(&header.field_4, id, sizeof *id) != 0)
            return 0;
    }
    header.field_1c = width;
    header.field_1e = height;
    header.field_20 |= 1;
    if (!LoadTerrainDat(&tiles))
        return 0;
    field_ec = light_now();
    if (!stream->good() || width <= 0 || width + x > 256 || height <= 0 || height + y > 256
        || width & 0xf || height & 0xf || x & 0xf || y & 0xf)
        return 0;
    int right = width + x, bottom = height + y;
    set_edges(edges, x, y, right, bottom);
    int row, i;
    for (row = y; row < bottom; row++) {
        stream->read(&g_ground_height[row][x], width * sizeof(WORD));
        memcpy(&DAT_0095c8b8[0][row][x], &g_ground_height[row][x], width * sizeof(WORD));
    }
    for (row = y; row < bottom; row++) {
        stream->read(&DAT_007b00a0[row][x], width);
        for (i = x; i < right; i++)
            DAT_0095c8b8[1][row][i] = TUNNEL_NONE;
    }
    for (row = y; row < bottom; row++)
        stream->read(&DAT_008780a0[row][x], width);
    for (row = y; row < bottom; row++)
        stream->read(&g_resources[row][x], width);
    stream->read(&field_2c, sizeof field_2c);
    for (row = y; row < bottom; row++)
        for (i = x; i < right; i++)
            stream->read(&g_water_height[row][i], sizeof(WORD));
    FUN_0046a0d0(2);
    if (!stream->good())
        return 0;
    field_44 = 0;
    return 1;
}

// A flat land of a size at a place, with the tile set there is, or one read
int Level::FUN_0055c5d0(int width, int height, int x, int y)
{
    if (width <= 0 || width + x > 256 || height <= 0 || height + y > 256
        || width & 0xf || height & 0xf || x & 0xf || y & 0xf)
        return 0;
    int right = width + x, bottom = height + y;
    set_edges(edges, x, y, right, bottom);
    header.field_1c = width;
    header.field_1e = height;
    header.field_20 |= 1;
    if (DAT_0091c8a8 == g_no_guid) {
        if (!LoadTerrainDat(FUN_00465e80(NAME_TERRAIN, g_empty_text, DAT_00749474)))
            return 0;
    }
    field_ec = light_now();
    int row, i;
    for (row = y; row < bottom; row++)
        for (i = x; i < right; i++) {
            g_water_height[row][i] = 0;
            DAT_007b00a0[row][i] = LOOK_NONE;
            g_ground_height[row][i] = STAND_FLAT;
            DAT_0095c8b8[0][row][i] = STAND_FLAT;
            DAT_0095c8b8[1][row][i] = TUNNEL_NONE;
        }
    for (row = y; row < bottom; row++)
        for (i = x; i < right; i++)
            DAT_008780a0[row][i] = TERRAIN_FLAT;
    for (row = y; row < bottom; row++)
        memset(&g_resources[row][x], 0, width);
    field_44 = 1;
    return 1;
}

// A text in bytes: its length, then its characters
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

// The land written under a name, its id a new one unless it's given
int Level::SaveLnd(const char *name, const GUID *id, unsigned version)
{
    ByteText unused;
    unused.init();
    unsigned magic = MAGIC_LND_4;
    if (version & 0xffff0000)
        magic = (magic & 0xffff) ^ (version & 0xffff0000);
    IndexedFile *file = (IndexedFile *)allocate_cleared(sizeof(IndexedFile));
    ObjectStream land;
    land.FUN_006eee00(file ? file->FUN_006f5730(
        resource_name(TEMPORARY(Name_maps()), NAME_LND, g_empty_text, name)->chars(),
        MODE_WRITE | 0x6000) : 0);
    GUID made;
    if (*id == g_no_guid) {
        if (CoCreateGuid(&made) != S_OK) {
            land.status = STATUS_FAILED;
            goto opened;
        }
        id = &made;
    }
    land.FUN_006f5d30(id, name, magic, 1);
opened:
    int left = edges.left, top = edges.top;
    int width = edges.right - edges.left, height = edges.bottom - edges.top;
    int row, i;
    if (!land.write(&width, sizeof width)->good()
        || !land.write(&height, sizeof height)->good()
        || !land.write(&border, sizeof border)->good())
        goto failed;
    write_name(&land, field_18.buffer->text);
    land.write(&DAT_0091c8a8, sizeof DAT_0091c8a8);
    for (row = top; row < height + top; row++)
        land.write(&g_ground_height[row][left], width * sizeof(WORD));
    for (row = top; row < height + top; row++)
        land.write(&DAT_007b00a0[row][left], width);
    for (row = top; row < height + top; row++)
        land.write(&DAT_008780a0[row][left], width);
    for (row = top; row < height + top; row++)
        land.write(&g_resources[row][left], width);
    land.write(&field_2c, sizeof field_2c);
    for (row = top; row < height + top; row++)
        for (i = left; i < width + left; i++)
            land.write(&g_water_height[row][i], sizeof(WORD));
    if (!land.good()) {
failed:
        land.FUN_006eeed0();
        unused.destroy();
        return 0;
    }
    land.FUN_006eef90();
    {
        ByteText path;
        header.field_4 = file_id(resource_name(&path, NAME_LND, g_empty_text, name)->chars(), true);
        path.release();
    }
    field_44 = 0;
    land.FUN_006eeed0();
    unused.destroy();
    return 1;
}
