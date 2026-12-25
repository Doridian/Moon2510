// A level read, written and destroyed (Level): what isn't in its
// grid.
#include <windows.h>
#include "player.h"
#include "mission.h"
#include "names.h"
#include "position.h"
#include "serial.h"
#include "resize.h"
#include "region.h"
#include "levels.h"
#include "lists.h"
#include "mapview.h"

// The loading window's bar moved on by a step (src/playersave.cpp)
extern "C" void __stdcall show_loading_step(int step);

// An object that's part of another read or written through its vtable; what
// fails makes the stream fail
template <class T>
static __forceinline void read_part(Stream *stream, T &part)
{
    if (!part.read(stream))
        stream->status = STATUS_MISUSE;
}

template <class T>
static __forceinline void write_part(Stream *stream, T &part)
{
    if (!part.write(stream))
        stream->status = STATUS_MISUSE;
}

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

int Level::read(Stream *stream)
{
    SavedRect *edges = (SavedRect *)&this->edges;
    if (!edges->read(stream))
        stream->status = STATUS_MISUSE;
    if (!header.ReadMisHeader(stream, 0x7000000))
        return 0;
    ByteText name;
    name.init();
    read_string(stream, &name);
    {
        ByteText file;
        header.land_id = file_id(resource_name(&file, 0x1301, g_empty_text,
                                               name.buffer->text)->buffer->text, false);
        file.release();
    }
    if (!read_changed_grids(stream, name.buffer->text)) {
        name.release();
        return 0;
    }
    int left = this->edges.left, top = this->edges.top;
    int width = edges->right - edges->left, height = edges->bottom - edges->top;
    for (int y = top >> 2; y < (height + top) >> 2; y++) {
        for (int x = left >> 2; x < (width + left) >> 2; x++) {
            CellArray *&cell = g_cells[y * GRID_WIDTH + x];
            BYTE there;
            read_value(stream, there);
            if (there) {
                CellArray *made = (CellArray *)allocate_cleared(sizeof(CellArray));
                cell = made ? made->construct_called() : 0;
                cell->read(stream);
            }
            show_loading_step(4);
        }
    }
    if (!read_members(stream)) {
        name.release();
        return 0;
    }
    name.release();
    return 1;
}

int Level::write(Stream *stream)
{
    ByteText name;
    g_index.name_of_id(&name, &header.land_id);
    // The path and the extension taken off
    {
        ByteText part;
        int length = name.buffer->length;
        name.ref(name.right(&part, length - name.find_last('\\', -1) - 1));
        part.release();
    }
    {
        ByteText part;
        name.ref(name.left(&part, name.find_last('.', -1)));
        part.release();
    }
    SavedRect *edges = (SavedRect *)&this->edges;
    if (!edges->write(stream))
        stream->status = STATUS_MISUSE;
    if (!header.WriteMisHeader(stream, 0x7000000)) {
        name.release();
        return 0;
    }
    write_name(stream, name.buffer->text);
    if (!write_grid_changes(stream, name.buffer->text)) {
        name.release();
        return 0;
    }
    int left = this->edges.left, top = this->edges.top;
    int width = edges->right - edges->left, height = edges->bottom - edges->top;
    for (int y = top >> 2; y < (height + top) >> 2; y++) {
        for (int x = left >> 2; x < (width + left) >> 2; x++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            BYTE there = *cell != 0;
            write_value(stream, there);
            if (*cell)
                (*cell)->write(stream);
        }
    }
    if (!write_members(stream)) {
        name.release();
        return 0;
    }
    name.release();
    return 1;
}

int Level::read_members(Stream *stream)
{
    read_string(stream, &name_key);
    read_wide_string(stream, &title);
    if (mission)
        mission->release_reference();
    mission = 0;
    stream->read_object((CountedObject **)&mission);
    read_value(stream, map_scale);
    read_value(stream, map_bits);
    read_value(stream, map_base_height);
    read_value(stream, map_colour_height);
    read_value(stream, border);
    read_value(stream, least_passable_cells);
    read_value(stream, roomy_square_size);
    read_value(stream, mission_ticks);
    read_value(stream, is_land_unsaved);
    read_value(stream, daylight);
    read_value(stream, wind_x);
    read_value(stream, wind_y);
    read_value(stream, wind_strength);
    read_value(stream, weather_move_x);
    read_value(stream, weather_move_y);
    read_value(stream, weather_move_strength);
    read_part(stream, (SavedObject &)weather);
    read_part(stream, (SavedObject &)points);
    read_part(stream, (SavedObject &)waiting_effects);
    read_part(stream, (SavedObject &)waiting_objects);
    read_value(stream, field_1bc);
    read_value(stream, field_1c0);
    return 1;
}

int Level::write_members(Stream *stream)
{
    write_text(stream, name_key.buffer->text);
    write_length_text(stream, title.buffer->text);
    stream->write_object((CountedObject *)mission);
    write_value(stream, map_scale);
    write_value(stream, map_bits);
    write_value(stream, map_base_height);
    write_value(stream, map_colour_height);
    write_value(stream, border);
    write_value(stream, least_passable_cells);
    write_value(stream, roomy_square_size);
    write_value(stream, mission_ticks);
    write_value(stream, is_land_unsaved);
    write_value(stream, daylight);
    write_value(stream, wind_x);
    write_value(stream, wind_y);
    write_value(stream, wind_strength);
    write_value(stream, weather_move_x);
    write_value(stream, weather_move_y);
    write_value(stream, weather_move_strength);
    write_part(stream, (SavedObject &)weather);
    write_part(stream, (SavedObject &)points);
    write_part(stream, (SavedObject &)waiting_effects);
    write_part(stream, (SavedObject &)waiting_objects);
    write_value(stream, field_1bc);
    write_value(stream, field_1c0);
    return 1;
}

// By tile, y first: bit 19 where a tunnel is dug; the tunnels' height, 0x200
// more where there's none; and the regions by kind (src/tiles.cpp)
extern "C" DWORD g_tiles[256][256];
extern "C" WORD g_tunnel_heights[256][256];
extern "C" BYTE g_region_numbers[2][2][256][256];

// A tile of the map view drawn again (src/player.cpp)

// The grid emptied: its objects, the regions its ways are found through,
// and what is kept by tile
void Level::empty_grid()
{
    int x, y;
    for (y = edges.top >> 2; y < edges.bottom >> 2; y++) {
        for (x = edges.left >> 2; x < edges.right >> 2; x++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            int i = -1;
            while (List<ByDestructor>::next_live(*cell, i)) {
                MapObject *object = (MapObject *)(*cell)->elements[i];
                if (object)
                    object->references++;
                if ((object->class_bits() & 0x80000000) == 0x80000000)
                    object->flags &= ~1;
                else
                    object->release_all();
                release(object);
            }
            if (*cell) {
                ((ObjectArray *)*cell)->set_size(0, -1, 1);
                if (*cell)
                    (*cell)->deleting_destructor(1);
                *cell = 0;
            }
        }
    }
    int layer;
    for (layer = 0; layer < 2; layer++)
        for (x = edges.left / 16; x <= (edges.right - 1) / 16; x++)
            for (y = edges.top / 16; y <= (edges.bottom - 1) / 16; y++) {
                RegionArray *regions = &g_sector_regions[y + layer * 16][x];
                for (int i = 0; i < regions->count; i++) {
                    MapRegion *region = regions->elements[i].region;
                    for (int n = region->neighbours.count - 1; n >= 0; n--) {
                        MapRegion *other = region->neighbours.elements[n].region;
                        int back = other->find(region);
                        if (back >= 0)
                            other->unlink(back);
                        region->unlink(n);
                    }
                    regions->elements[i].region->ground_kind &= 0x7f;
                }
                regions->set_size(0, -1, 1);
            }
    for (y = edges.top; y < edges.bottom; y++)
        for (x = edges.left; x < edges.right; x++)
            if (g_tiles[y][x] & 0x80000) {
                g_tiles[y][x] &= ~0x80000;
                if (g_current_level == g_map_level)
                    redraw_map_tile(1, x, y, 1);
                if (g_current_level == g_map_level)
                    redraw_map_tile(1, x, y, 1);
                g_tunnel_heights[y][x] += 0x200;
            }
    for (layer = 0; layer < 2; layer++)
        for (int j = 0; j < 2; j++)
            for (y = edges.top; y < edges.bottom; y++)
                memset(&g_region_numbers[layer][j][y][edges.left], 0, edges.right - edges.left);
}

// The deleting destructor: the grid emptied, then what the level holds from
// the last to the first
void Level::destruct()
{
    set_vftable(this, &vftable);
    Level::empty_grid();
    destruct_array(&waiting_objects, &LevelObjectArrayBase::vftable, (ArrayElement *)0);
    destruct_array(&waiting_effects, &DelayedObjectArrayBase::vftable, (DelayedObject *)0);
    destruct_map(&points, &PointTableBase::vftable, (PointTable::Entry *)0);
    weather.destruct();
    header.mission_name.release();
    // Cleared where the destructor does it, not dropped or put off
    *(ByteText::Buffer *volatile *)&header.mission_name.buffer = 0;
    if (mission)
        mission->give_up();
    title.release();
    title.buffer = 0;
    name_key.release();
    name_key.buffer = 0;
    set_vftable(this, &ArrayRoot::vftable);
}

Level *Level::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}
