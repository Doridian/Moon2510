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
extern "C" void __stdcall FUN_0046a0d0(int step);

// An object that's part of another read or written through its vtable; what
// fails makes the stream fail
template <class T>
static __forceinline void read_part(Stream *stream, T &part)
{
    if (!part.FUN_006ffb90(stream))
        stream->status = STATUS_MISUSE;
}

template <class T>
static __forceinline void write_part(Stream *stream, T &part)
{
    if (!part.FUN_006ffbb0(stream))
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

int Level::FUN_0055d340(Stream *stream)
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
        header.field_4 = file_id(resource_name(&file, 0x1301, g_empty_text,
                                               name.buffer->text)->buffer->text, false);
        file.release();
    }
    if (!FUN_0055d9a0(stream, name.buffer->text)) {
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
                cell = made ? made->FUN_0056cbb0() : 0;
                cell->FUN_004159c0(stream);
            }
            FUN_0046a0d0(4);
        }
    }
    if (!FUN_0055dc00(stream)) {
        name.release();
        return 0;
    }
    name.release();
    return 1;
}

int Level::FUN_0055dde0(Stream *stream)
{
    ByteText name;
    g_index.name_of_id(&name, &header.field_4);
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
    if (!FUN_0055e070(stream, name.buffer->text)) {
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
                (*cell)->FUN_00474150(stream);
        }
    }
    if (!FUN_0055e520(stream)) {
        name.release();
        return 0;
    }
    name.release();
    return 1;
}

int Level::FUN_0055dc00(Stream *stream)
{
    read_string(stream, &field_18);
    read_wide_string(stream, &field_1c);
    if (mission)
        mission->FUN_0046c620();
    mission = 0;
    stream->read_object((CountedObject **)&mission);
    read_value(stream, field_24);
    read_value(stream, field_28);
    read_value(stream, field_2c);
    read_value(stream, field_30);
    read_value(stream, border);
    read_value(stream, field_38);
    read_value(stream, field_3c);
    read_value(stream, field_40);
    read_value(stream, field_44);
    read_value(stream, field_ec);
    read_value(stream, field_f0);
    read_value(stream, field_f4);
    read_value(stream, field_f8);
    read_value(stream, field_fc);
    read_value(stream, field_100);
    read_value(stream, field_104);
    read_part(stream, (SavedObject &)weather);
    read_part(stream, (SavedObject &)points);
    read_part(stream, (SavedObject &)field_194);
    read_part(stream, (SavedObject &)field_1a8);
    read_value(stream, field_1bc);
    read_value(stream, field_1c0);
    return 1;
}

int Level::FUN_0055e520(Stream *stream)
{
    write_text(stream, field_18.buffer->text);
    write_length_text(stream, field_1c.buffer->text);
    stream->write_object((CountedObject *)mission);
    write_value(stream, field_24);
    write_value(stream, field_28);
    write_value(stream, field_2c);
    write_value(stream, field_30);
    write_value(stream, border);
    write_value(stream, field_38);
    write_value(stream, field_3c);
    write_value(stream, field_40);
    write_value(stream, field_44);
    write_value(stream, field_ec);
    write_value(stream, field_f0);
    write_value(stream, field_f4);
    write_value(stream, field_f8);
    write_value(stream, field_fc);
    write_value(stream, field_100);
    write_value(stream, field_104);
    write_part(stream, (SavedObject &)weather);
    write_part(stream, (SavedObject &)points);
    write_part(stream, (SavedObject &)field_194);
    write_part(stream, (SavedObject &)field_1a8);
    write_value(stream, field_1bc);
    write_value(stream, field_1c0);
    return 1;
}

// By tile, y first: bit 19 where a tunnel is dug; the tunnels' height, 0x200
// more where there's none; and the regions by kind (src/tiles.cpp)
extern "C" DWORD g_tiles[256][256];
extern "C" WORD DAT_0097c8b8[256][256];
extern "C" BYTE DAT_0089c8a0[2][2][256][256];

// A tile of the map view drawn again (src/player.cpp)

// The grid emptied: its objects, the regions its ways are found through,
// and what is kept by tile
void Level::FUN_0055cdb0()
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
                    object->FUN_004a7da0_s14();
                release(object);
            }
            if (*cell) {
                ((ObjectArray *)*cell)->FUN_0056cee0(0, -1, 1);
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
                RegionArray *regions = &DAT_0089a0a0[y + layer * 16][x];
                for (int i = 0; i < regions->count; i++) {
                    MapRegion *region = regions->elements[i].region;
                    for (int n = region->field_28.count - 1; n >= 0; n--) {
                        MapRegion *other = region->field_28.elements[n].region;
                        int back = other->find(region);
                        if (back >= 0)
                            other->unlink(back);
                        region->unlink(n);
                    }
                    regions->elements[i].region->field_10 &= 0x7f;
                }
                regions->FUN_0063b4f0(0, -1, 1);
            }
    for (y = edges.top; y < edges.bottom; y++)
        for (x = edges.left; x < edges.right; x++)
            if (g_tiles[y][x] & 0x80000) {
                g_tiles[y][x] &= ~0x80000;
                if (g_current_level == g_map_level)
                    FUN_0056a730(1, x, y, 1);
                if (g_current_level == g_map_level)
                    FUN_0056a730(1, x, y, 1);
                DAT_0097c8b8[y][x] += 0x200;
            }
    for (layer = 0; layer < 2; layer++)
        for (int j = 0; j < 2; j++)
            for (y = edges.top; y < edges.bottom; y++)
                memset(&DAT_0089c8a0[layer][j][y][edges.left], 0, edges.right - edges.left);
}

// The deleting destructor: the grid emptied, then what the level holds from
// the last to the first
void Level::deleting_destructor()
{
    set_vftable(this, &vftable);
    Level::FUN_0055cdb0();
    destruct_array(&field_1a8, &Class_0073a9a8::vftable, (Type_00404820 *)0);
    destruct_array(&field_194, &Class_0073a998::vftable, (Type_00568470 *)0);
    destruct_map(&points, &Class_0073a988::vftable, (Class_0073a978::Entry *)0);
    weather.destruct();
    header.field_0.release();
    // Cleared where the destructor does it, not dropped or put off
    *(ByteText::Buffer *volatile *)&header.field_0.buffer = 0;
    if (mission)
        mission->give_up();
    field_1c.release();
    field_1c.buffer = 0;
    field_18.release();
    field_18.buffer = 0;
    set_vftable(this, &ArrayRoot::vftable);
}

Level *Level::FUN_0055bdd0(unsigned flags)
{
    deleting_destructor();
    if (flags & 1)
        deallocate(this);
    return this;
}
