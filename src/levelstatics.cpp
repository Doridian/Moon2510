// The levels' objects that are there from the program's start to its end:
// made by functions the C runtime calls first, each of which has it call
// the one that ends it.
#include <windows.h>
#include <stdlib.h>
#include "mean.h"
#include "player.h"
#include "script.h"
#include "vehicle.h"
#include "mesh.h"
#include "string.h"
#include "mapview.h"
#include "resize.h"
#include "region.h"

extern "C" int __stdcall is_number_below(const unsigned *a, unsigned b);

extern "C" const Vftable DAT_0072b6b0;      // words' arrays'

// Those already ended, by bit
extern "C" BYTE g_ended_level_statics;
extern "C" BYTE g_ended_level_statics_2;

// Numbers kept in order by a function (0x18 bytes; vtable SortedTileArray): the
// tiles the map view is to draw again (update_map)
class SortedTileArray : public WordArray {
public:
    static const Vftable vftable;

    int (__stdcall *is_before)(const unsigned *a, unsigned b);  // whether a comes first
};

extern "C" TileTable g_tile_table;          // the terrain's tiles
extern "C" ByteText g_terrain_file_name;    // a name in the terrain's file (LoadTerrainDat)
extern "C" Texture *g_map_view_texture;     // the map view's surfaces
extern "C" PixelPointerArray g_map_surface_points;  // and their points, by surface
extern "C" NumberArray g_map_surfaces_changed;  // and which of them are held
extern "C" SortedTileArray g_map_tiles_to_draw;

template <class A>
static __forceinline void make_empty(A *array, const Vftable *table)
{
    set_vftable(array, table);
    array->elements = 0;
    array->grow_by = 0;
    array->room = 0;
    array->count = 0;
}

// A reference given up; `delete` on the last tests it again
static __forceinline void give_up(Counted *element)
{
    if (--element->references == 0)
        if (element)
            element->deleting_destructor(1);
}

static __forceinline void destruct_elements(DWORD *, int) {}
static __forceinline void destruct_elements(DWORD **, int) {}

// VC6 takes this one over src/resize.h's, which does the same
#ifndef PORT
static __forceinline void destruct_elements(Counted **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            give_up(*elements);
}
#endif

extern "C" BYTE g_ended_mean_statics;  // whether they've ended

extern "C" void destruct_flight_means()
{
    if (!(g_ended_mean_statics & 1)) {
        g_ended_mean_statics |= 1;
        Mean *mean = &g_flight_means[2];
        for (int i = 2; --i >= 0;) {
            --mean;
            set_vftable(&mean->numbers, &DAT_0072b6b0);
            if (mean->numbers.elements) {
                volatile int count = mean->numbers.count;       // the original keeps it
                deallocate(mean->numbers.elements);
                mean->numbers.elements = 0;
            }
            set_vftable(&mean->numbers, &ArrayRoot::vftable);
        }
    }
}

static __forceinline void set_bounds(Mean &mean, int least, int first, int count)
{
    mean.least = least;
    mean.mean = first;
    mean.number_count = count;
    mean.sum = 0;
}

extern "C" void set_up_search_budgets()
{
    int i;
    set_bounds(g_flight_means[0], 5, 0x32, 0x14);
    ((WordArray *)&g_flight_means[0].numbers)->set_size(0x14, -1, 1);
    for (i = 0; i < 0x14; i++)
        g_flight_means[0].numbers.elements[i] = 0;
    set_bounds(g_flight_means[1], 1, 4, 0x14);
    array_set_size(&g_flight_means[1].numbers, 0x14);
    for (i = 0; i < 0x14; i++)
        g_flight_means[1].numbers.elements[i] = 0;
}

// A tick: the oldest number out of each, and room for the new one
extern "C" void age_search_budgets()
{
    for (int i = 0; i < 2; i++) {
        Mean *mean = &g_flight_means[i];
        NumberArray *numbers = &mean->numbers;
        mean->sum -= numbers->elements[mean->number_count - 1];
        int index = numbers->count - 1;
        int after = numbers->count - index - 1;
        if (after)
            move_bytes(&numbers->elements[index], &numbers->elements[index + 1], after * sizeof(int));
        numbers->count--;
        if (numbers->count <= 0) {
            array_set_size(numbers, 1);
        } else {
            int size = numbers->count;
            ((WordArray *)numbers)->set_size(size + 1, -1, 1);
            move_bytes(&numbers->elements[1], &numbers->elements[0], size * sizeof(int));
            numbers->elements[0] = 0;
        }
        numbers->elements[0] = 0;
    }
}

extern "C" void construct_flight_means()
{
    Mean *mean = g_flight_means;
    for (int i = 2; --i >= 0; mean++) {
        make_empty(&mean->numbers, &DAT_0072b6b0);
        mean->least = 0x7fffffff;
        mean->mean = 0x7fffffff;
        mean->number_count = 1;
        mean->sum = 0;
    }
    atexit(destruct_flight_means);
}

// The grid's cells
extern "C" void destruct_cells()
{
    if (!(g_ended_level_statics_2 & 1)) {
        g_ended_level_statics_2 |= 1;
        CellArray **cell = &g_cells[GRID_WIDTH * GRID_WIDTH];
        for (int i = GRID_WIDTH * GRID_WIDTH; --i >= 0;)
            if (*--cell) {
                (*cell)->deleting_destructor(1);
                *cell = 0;
            }
    }
}

extern "C" void construct_cells()
{
    memset(g_cells, 0, GRID_WIDTH * GRID_WIDTH * sizeof *g_cells);
    atexit(destruct_cells);
}

extern "C" void destruct_sector_regions()
{
    if (!(g_ended_level_statics & 1)) {
        g_ended_level_statics |= 1;
        RegionArray *array = &g_sector_regions[0][512];
        for (int i = 512; --i >= 0;) {
            --array;
            destruct_array(array, &RegionArray::vftable, (Counted **)0);
        }
    }
}

extern "C" void construct_sector_regions()
{
    RegionArray *array = g_sector_regions[0];
    for (int i = 512; --i >= 0; array++) {
        *(const Vftable *volatile *)array = &ArrayRoot::vftable;       // the original keeps it
        make_empty(array, &RegionArray::vftable);
    }
    atexit(destruct_sector_regions);
}

extern "C" void destruct_tile_table()
{
    if (!(g_ended_level_statics & 2)) {
        g_ended_level_statics |= 2;
        destruct_map(&g_tile_table, &TileTable::vftable, (TileTable::Entry *)0);
    }
}

extern "C" void construct_tile_table()
{
    set_vftable(&g_tile_table, &TileTable::vftable);
    g_tile_table.buckets = 0;
    g_tile_table.bucket_count = 17;
    g_tile_table.count = 0;
    g_tile_table.free_entries = 0;
    g_tile_table.blocks = 0;
    g_tile_table.block_size = 10;
    atexit(destruct_tile_table);
}

extern "C" void destruct_terrain_file_name()
{
    if (!(g_ended_level_statics & 4)) {
        g_ended_level_statics |= 4;
        g_terrain_file_name.release();
        g_terrain_file_name.buffer = 0;
    }
}

extern "C" void construct_terrain_file_name()
{
    g_terrain_file_name.init();
    atexit(destruct_terrain_file_name);
}

extern "C" void destruct_map_view_texture()
{
    if (!(g_ended_level_statics & 8)) {
        g_ended_level_statics |= 8;
        if (g_map_view_texture)
            g_map_view_texture->release_reference();
    }
}

extern "C" void construct_map_view_texture()
{
    g_map_view_texture = 0;
    atexit(destruct_map_view_texture);
}

#define ARRAY(array, bit, table, made, ended)                                   \
    extern "C" void ended()                                                     \
    {                                                                           \
        if (!(g_ended_level_statics & bit)) {                                   \
            g_ended_level_statics |= bit;                                       \
            destruct_array(&array, &table, (void **)0);                \
        }                                                                       \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        make_empty(&array, &table);                                    \
        atexit(ended);                                                    \
    }

ARRAY(g_map_surface_points, 0x10, PixelPointerArray::vftable, construct_map_surface_points,
      destruct_map_surface_points)
ARRAY(g_map_surfaces_changed, 0x20, DAT_0072b6b0, construct_map_surfaces_changed,
      destruct_map_surfaces_changed)

extern "C" void destruct_map_tiles_to_draw()
{
    if (!(g_ended_level_statics & 0x40)) {
        g_ended_level_statics |= 0x40;
        destruct_array(&g_map_tiles_to_draw, &WordArray::vftable, (void **)0);
    }
}

extern "C" void construct_map_tiles_to_draw()
{
    g_map_tiles_to_draw.elements = 0;
    g_map_tiles_to_draw.grow_by = 0;
    g_map_tiles_to_draw.room = 0;
    g_map_tiles_to_draw.count = 0;
    g_map_tiles_to_draw.is_before = is_number_below;
    set_vftable(&g_map_tiles_to_draw, &SortedTileArray::vftable);
    atexit(destruct_map_tiles_to_draw);
}

extern "C" void construct_shown_tiles()
{
    g_shown_tiles.left = 0;
    g_shown_tiles.top = 0;
    g_shown_tiles.right = 0;
    g_shown_tiles.bottom = 0;
}

extern "C" void construct_shown_area()
{
    g_shown_area.left = 0;
    g_shown_area.top = 0;
    g_shown_area.right = 0;
    g_shown_area.bottom = 0;
}
