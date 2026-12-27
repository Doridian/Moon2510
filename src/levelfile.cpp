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
#include "../port/runtime/filefaults.h"

enum {
    NAME_TERRAIN = 0x1104,
    NAME_LND = 0x1301,

    STAND_FLAT = 0x800,                 // a flat land's height,
    TUNNEL_NONE = 0xa00,                // the tunnels' where there's none,
    LOOK_NONE = 0x40,                   // and their look
    TERRAIN_FLAT = 3
};

extern "C" int g_light_of_tile_sets[8][2];       // the light at night and by day, by tile set
extern "C" DWORD g_terrain_type;                // the tile set's number
extern "C" const GUID g_terrain_file_id;        // its id in the index
extern "C" BYTE g_tunnel_tile_looks[256][256];  // by tile, below 0x40 where a tunnel is dug
extern "C" WORD g_heights_reached[2][256][256];  // the heights of what stands, by layer:
                                                // the tunnels' 0x200 more where there's none
extern "C" BYTE g_terrain_kinds[256][256];      // the terrain's kinds, bits 0 to 2
extern "C" const char g_default_tile_set_name[];  // the tile set there is without another,
extern "C" const char g_flat_land_terrain_name[];  // and a flat land's

extern "C" const GUID *file_id_in_directory(unsigned id, const char *format, ...);
// The tiles' textures loaded, a level's place given
extern "C" void share_level_progress(const GUID *terrain, const RECT *, int number);
extern "C" void set_progress_title(const WCHAR *title);            // the loading window's
extern "C" void show_loading_step(int step);                    // its bar moved on
extern "C" int LoadTerrainDat(const GUID *id);                  // a tile set read

// The light for the time of day (Level::daylight_now)
static inline int light_now()
{
    int time = g_world_tick >> 6 & 0xff;
    int night = g_light_of_tile_sets[(BYTE)g_terrain_type][0],
        day = g_light_of_tile_sets[(BYTE)g_terrain_type][1];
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

static inline void set_edges(RECT &edges, int left, int top, int right, int bottom)
{
    RECT made = { left, top, right, bottom };
    edges = made;
}

// --- a level made -----------------------------------------------------------------------

template <class A>
static inline void make_empty(A *array, const Vftable *table)
{
    array->elements = 0;
    array->grow_by = 0;
    array->room = 0;
    array->count = 0;
    set_vftable(array, table);
}

// MFC's InitHashTable
static inline void make_buckets(PointTable &points, unsigned count)
{
    if (points.buckets) {
        deallocate(points.buckets);
        points.buckets = 0;
    }
    points.buckets = (PointTable::Entry **)allocate_cleared(count * sizeof *points.buckets);
    memset(points.buckets, 0, count * sizeof *points.buckets);
    points.bucket_count = count;
}

// Its members made, with a mission's header or an empty one, no wind, the
// light for the time of day's night; and its mission, with a script
Level *Level::construct(const MissionHeader *header, RunningScript *script)
{
    ((SavedObject *)this)->construct();
    edges.left = 0;
    edges.top = 0;
    edges.right = 0;
    edges.bottom = 0;
    name_key.buffer = 0;
    name_key.init();
    title.buffer = 0;
    title.init();
    mission = 0;
    this->header.construct();
    weather.construct();
    points.construct(10);
    set_vftable(&points, &PointTable::vftable);
    make_empty(&waiting_effects, &DelayedObjectArray::vftable);
    make_empty(&waiting_objects, &LevelObjectArray::vftable);
    set_vftable(this, &vftable);
    make_buckets(points, 17);
    RECT none = { 0, 0, 0, 0 };
    edges = none;
    if (header)
        this->header.copy(header);
    map_scale = 0;
    map_base_height = 0x800;
    map_colour_height = 0x10;
    border = 0x10;
    least_passable_cells = 2;
    roomy_square_size = 5;
    mission_ticks = 0;
    map_bits = 0x80001f3a;
    weather.set_level(this);
    wind_x = 0;
    wind_y = 0;
    wind_strength = 0;
    weather_move_x = 0;
    weather_move_y = 0;
    weather_move_strength = 0;
    daylight = g_light_of_tile_sets[(BYTE)g_terrain_type][0];
    field_1bc = 20;
    field_1c0 = 0;
    Mission *mission = (Mission *)allocate_cleared(sizeof(Mission));
    mission = mission ? mission->construct(this, script) : 0;
    Mission *old = this->mission;
    if (old && --old->references == 0)
        old->deleting_destructor(1);
    this->mission = mission;
    return this;
}

// --- its land ---------------------------------------------------------------------------

// The id the index has for a name of nothing: whether that's so
static inline int unknown_id(const GUID *id)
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
        || border >= width / 2 || border >= height / 2) {
        moon_fault("the land has no room inside its border");
        return 0;
    }
    read_string(stream, &name_key);
    look_up_text(&title, name_key.buffer->text);
    set_progress_title(title.buffer->text);
    GUID tiles;
    if ((version & 0xffff0000) == (MAGIC_LND_4 & 0xffff0000)) {
        stream->read(&tiles, sizeof tiles);
        if (unknown_id(&tiles))
            tiles = file_id(g_default_tile_set_name, false);
    } else {
        ByteText name;
        name.init();
        read_string(stream, &name);
        tiles = *file_id_in_directory(NAME_TERRAIN, g_empty_text, name.buffer->text);
        name.release();
    }
    if (number == 0 || number == 1) {
        RECT edges = { x, y, width + x, height + y };
        share_level_progress(&tiles, &edges, number);
    }
    if (header.header_flags & 1) {
        if (width != header.land_width || height != header.land_height
            || memcmp(&header.land_id, id, sizeof *id) != 0)
            return 0;
    }
    header.land_width = width;
    header.land_height = height;
    header.header_flags |= 1;
    if (!stream->good() || width <= 0 || width + x > 256 || height <= 0 || height + y > 256
        || width & 0xf || height & 0xf || x & 0xf || y & 0xf) {
        moon_fault("the land's size or start isn't right");
        return 0;
    }
    if (!LoadTerrainDat(&tiles))
        return 0;
    daylight = light_now();
    int right = width + x, bottom = height + y;
    set_edges(edges, x, y, right, bottom);
    int row, i;
    for (row = y; row < bottom; row++) {
        stream->read(&g_ground_height[row][x], width * sizeof(WORD));
        memcpy(&g_heights_reached[0][row][x], &g_ground_height[row][x], width * sizeof(WORD));
    }
    for (row = y; row < bottom; row++) {
        stream->read(&g_tunnel_tile_looks[row][x], width);
        for (i = x; i < right; i++)
            g_heights_reached[1][row][i] = TUNNEL_NONE;
    }
    for (row = y; row < bottom; row++)
        stream->read(&g_terrain_kinds[row][x], width);
    for (row = y; row < bottom; row++)
        stream->read(&g_resources[row][x], width);
    stream->read(&map_base_height, sizeof map_base_height);
    for (row = y; row < bottom; row++)
        for (i = x; i < right; i++)
            stream->read(&g_water_height[row][i], sizeof(WORD));
    show_loading_step(2);
    if (!stream->good()) {
        moon_fault("the land isn't whole");
        return 0;
    }
    is_land_unsaved = 0;
    return 1;
}

// A flat land of a size at a place, with the tile set there is, or one read
int Level::make_flat(int width, int height, int x, int y)
{
    if (width <= 0 || width + x > 256 || height <= 0 || height + y > 256
        || width & 0xf || height & 0xf || x & 0xf || y & 0xf)
        return 0;
    int right = width + x, bottom = height + y;
    set_edges(edges, x, y, right, bottom);
    header.land_width = width;
    header.land_height = height;
    header.header_flags |= 1;
    if (g_terrain_file_id == g_no_guid) {
        if (!LoadTerrainDat(file_id_in_directory(NAME_TERRAIN, g_empty_text, g_flat_land_terrain_name)))
            return 0;
    }
    daylight = light_now();
    int row, i;
    for (row = y; row < bottom; row++)
        for (i = x; i < right; i++) {
            g_water_height[row][i] = 0;
            g_tunnel_tile_looks[row][i] = LOOK_NONE;
            g_ground_height[row][i] = STAND_FLAT;
            g_heights_reached[0][row][i] = STAND_FLAT;
            g_heights_reached[1][row][i] = TUNNEL_NONE;
        }
    for (row = y; row < bottom; row++)
        for (i = x; i < right; i++)
            g_terrain_kinds[row][i] = TERRAIN_FLAT;
    for (row = y; row < bottom; row++)
        memset(&g_resources[row][x], 0, width);
    is_land_unsaved = 1;
    return 1;
}

// A text in bytes: its length, then its characters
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
    land.construct_on(file ? file->construct_opened(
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
    land.write_header(id, name, magic, 1);
opened:
    int left = edges.left, top = edges.top;
    int width = edges.right - edges.left, height = edges.bottom - edges.top;
    int row, i;
    if (!land.write(&width, sizeof width)->good()
        || !land.write(&height, sizeof height)->good()
        || !land.write(&border, sizeof border)->good())
        goto failed;
    write_name(&land, name_key.buffer->text);
    land.write(&g_terrain_file_id, sizeof g_terrain_file_id);
    for (row = top; row < height + top; row++)
        land.write(&g_ground_height[row][left], width * sizeof(WORD));
    for (row = top; row < height + top; row++)
        land.write(&g_tunnel_tile_looks[row][left], width);
    for (row = top; row < height + top; row++)
        land.write(&g_terrain_kinds[row][left], width);
    for (row = top; row < height + top; row++)
        land.write(&g_resources[row][left], width);
    land.write(&map_base_height, sizeof map_base_height);
    for (row = top; row < height + top; row++)
        for (i = left; i < width + left; i++)
            land.write(&g_water_height[row][i], sizeof(WORD));
    if (!land.good()) {
failed:
        land.destruct_called();
        unused.destroy();
        return 0;
    }
    land.own_finish();
    {
        ByteText path;
        header.land_id = file_id(resource_name(&path, NAME_LND, g_empty_text, name)->chars(), true);
        path.release();
    }
    is_land_unsaved = 0;
    land.destruct_called();
    unused.destroy();
    return 1;
}
