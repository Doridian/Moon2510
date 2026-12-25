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

extern "C" int __stdcall FUN_0056cbd0(const unsigned *a, unsigned b);

extern "C" const Vftable DAT_0072b6b0;      // words' arrays'

// Those already ended, by bit
extern "C" BYTE DAT_0078a08c;
extern "C" BYTE DAT_0078a08d;

// Numbers kept in order by a function (0x18 bytes; vtable SortedTileArray): the
// tiles the map view is to draw again (update_map)
class SortedTileArray : public WordArray {
public:
    static const Vftable vftable;

    int (__stdcall *field_14)(const unsigned *a, unsigned b);   // whether a comes first
};

extern "C" TileTable g_tile_table;          // the terrain's tiles
extern "C" ByteText DAT_0091c8a0;           // a name in the terrain's file (LoadTerrainDat)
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

extern "C" BYTE DAT_0076cc94;       // whether they've ended

extern "C" void FUN_004a5950()
{
    if (!(DAT_0076cc94 & 1)) {
        DAT_0076cc94 |= 1;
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
    mean.field_0 = least;
    mean.field_4 = first;
    mean.field_8 = count;
    mean.field_20 = 0;
}

extern "C" void FUN_004b5430()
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
extern "C" void FUN_004b55c0()
{
    for (int i = 0; i < 2; i++) {
        Mean *mean = &g_flight_means[i];
        NumberArray *numbers = &mean->numbers;
        mean->field_20 -= numbers->elements[mean->field_8 - 1];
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

extern "C" void FUN_004a5900()
{
    Mean *mean = g_flight_means;
    for (int i = 2; --i >= 0; mean++) {
        make_empty(&mean->numbers, &DAT_0072b6b0);
        mean->field_0 = 0x7fffffff;
        mean->field_4 = 0x7fffffff;
        mean->field_8 = 1;
        mean->field_20 = 0;
    }
    atexit(FUN_004a5950);
}

// The grid's cells
extern "C" void FUN_0055b660()
{
    if (!(DAT_0078a08d & 1)) {
        DAT_0078a08d |= 1;
        CellArray **cell = &g_cells[GRID_WIDTH * GRID_WIDTH];
        for (int i = GRID_WIDTH * GRID_WIDTH; --i >= 0;)
            if (*--cell) {
                (*cell)->deleting_destructor(1);
                *cell = 0;
            }
    }
}

extern "C" void FUN_0055b640()
{
    memset(g_cells, 0, GRID_WIDTH * GRID_WIDTH * sizeof *g_cells);
    atexit(FUN_0055b660);
}

extern "C" void FUN_0055b6e0()
{
    if (!(DAT_0078a08c & 1)) {
        DAT_0078a08c |= 1;
        RegionArray *array = &g_sector_regions[0][512];
        for (int i = 512; --i >= 0;) {
            --array;
            destruct_array(array, &RegionArray::vftable, (Counted **)0);
        }
    }
}

extern "C" void FUN_0055b6a0()
{
    RegionArray *array = g_sector_regions[0];
    for (int i = 512; --i >= 0; array++) {
        *(const Vftable *volatile *)array = &ArrayRoot::vftable;       // the original keeps it
        make_empty(array, &RegionArray::vftable);
    }
    atexit(FUN_0055b6e0);
}

extern "C" void FUN_0055b7b0()
{
    if (!(DAT_0078a08c & 2)) {
        DAT_0078a08c |= 2;
        destruct_map(&g_tile_table, &TileTable::vftable, (TileTable::Entry *)0);
    }
}

extern "C" void FUN_0055b770()
{
    set_vftable(&g_tile_table, &TileTable::vftable);
    g_tile_table.buckets = 0;
    g_tile_table.bucket_count = 17;
    g_tile_table.count = 0;
    g_tile_table.free_entries = 0;
    g_tile_table.blocks = 0;
    g_tile_table.block_size = 10;
    atexit(FUN_0055b7b0);
}

extern "C" void FUN_0055b880()
{
    if (!(DAT_0078a08c & 4)) {
        DAT_0078a08c |= 4;
        DAT_0091c8a0.release();
        DAT_0091c8a0.buffer = 0;
    }
}

extern "C" void FUN_0055b860()
{
    DAT_0091c8a0.init();
    atexit(FUN_0055b880);
}

extern "C" void FUN_0055b8e0()
{
    if (!(DAT_0078a08c & 8)) {
        DAT_0078a08c |= 8;
        if (g_map_view_texture)
            g_map_view_texture->release_reference();
    }
}

extern "C" void FUN_0055b8c0()
{
    g_map_view_texture = 0;
    atexit(FUN_0055b8e0);
}

#define ARRAY(array, bit, table, made, ended)                                   \
    extern "C" void ended()                                                     \
    {                                                                           \
        if (!(DAT_0078a08c & bit)) {                                            \
            DAT_0078a08c |= bit;                                                \
            destruct_array(&array, &table, (void **)0);                \
        }                                                                       \
    }                                                                           \
    extern "C" void made()                                                      \
    {                                                                           \
        make_empty(&array, &table);                                    \
        atexit(ended);                                                    \
    }

ARRAY(g_map_surface_points, 0x10, PixelPointerArray::vftable, FUN_0055b910, FUN_0055b940)
ARRAY(g_map_surfaces_changed, 0x20, DAT_0072b6b0, FUN_0055b990, FUN_0055b9c0)

extern "C" void FUN_0055ba50()
{
    if (!(DAT_0078a08c & 0x40)) {
        DAT_0078a08c |= 0x40;
        destruct_array(&g_map_tiles_to_draw, &WordArray::vftable, (void **)0);
    }
}

extern "C" void FUN_0055ba10()
{
    g_map_tiles_to_draw.elements = 0;
    g_map_tiles_to_draw.grow_by = 0;
    g_map_tiles_to_draw.room = 0;
    g_map_tiles_to_draw.count = 0;
    g_map_tiles_to_draw.field_14 = FUN_0056cbd0;
    set_vftable(&g_map_tiles_to_draw, &SortedTileArray::vftable);
    atexit(FUN_0055ba50);
}

extern "C" void FUN_0055baa0()
{
    g_shown_tiles.left = 0;
    g_shown_tiles.top = 0;
    g_shown_tiles.right = 0;
    g_shown_tiles.bottom = 0;
}

extern "C" void FUN_0055bac0()
{
    g_shown_area.left = 0;
    g_shown_area.top = 0;
    g_shown_area.right = 0;
    g_shown_area.bottom = 0;
}
