// The levels' objects that are there from the program's start to its end:
// made by functions the C runtime calls first, each of which has it call
// the one that ends it.
#include <windows.h>
#include <stdlib.h>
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

// Numbers kept in order by a function (0x18 bytes; vtable 0x73a930): the
// tiles the map view is to draw again (0x56c120)
class Class_0073a930 : public Class_00731084 {
public:
    static const Vftable vftable;

    int (__stdcall *field_14)(const unsigned *a, unsigned b);   // whether a comes first
};

extern "C" Class_0073a910 DAT_0078a070;     // the terrain's tiles
extern "C" Type_006fe590 DAT_0091c8a0;      // a name in the terrain's file (0x562030)
extern "C" Class_0073ae70 *DAT_0078a06c;    // the map view's surfaces
extern "C" Class_0073a920 DAT_0078a058;     // and their points, by surface
extern "C" Class_0072b6a0 DAT_0078a040;     // and which of them are held
extern "C" Class_0073a930 DAT_0078a028;
extern "C" RECT DAT_0078a018;               // what the map view shows
extern "C" RECT DAT_0078a000;

template <class A>
static __forceinline void make_empty(A *array, const Vftable *table)
{
    set_vftable(array, table);
    array->field_4 = 0;
    array->field_10 = 0;
    array->field_c = 0;
    array->field_8 = 0;
}

// A reference given up; `delete` on the last tests it again
static __forceinline void give_up(Class_0073d168 *element)
{
    if (--element->field_4 == 0)
        if (element)
            element->FUN_006ffca0(1);
}

static __forceinline void destruct_elements(DWORD *, int) {}
static __forceinline void destruct_elements(void **, int) {}

static __forceinline void destruct_elements(Class_0073d168 **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            give_up(*elements);
}

// A mean of the last numbers given (0x24 bytes): made with the two bounds at
// their highest and no numbers
struct Mean {
    int field_0;
    int field_4;
    int field_8;
    Class_0072b6a0 field_c;     // the numbers
    int field_20;
};

extern "C" BYTE DAT_0076cc94;       // whether they've ended
extern "C" Mean DAT_0076cc98[2];    // 0x4b5430 sets their bounds

extern "C" void FUN_004a5950()
{
    if (!(DAT_0076cc94 & 1)) {
        DAT_0076cc94 |= 1;
        Mean *mean = &DAT_0076cc98[2];
        for (int i = 2; --i >= 0;) {
            --mean;
            set_vftable(&mean->field_c, &DAT_0072b6b0);
            if (mean->field_c.field_4) {
                volatile int count = mean->field_c.field_8;     // the original keeps it
                FUN_0071e2bc(mean->field_c.field_4);
                mean->field_c.field_4 = 0;
            }
            set_vftable(&mean->field_c, &Class_0072b394::vftable);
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
    set_bounds(DAT_0076cc98[0], 5, 0x32, 0x14);
    ((Class_00731084 *)&DAT_0076cc98[0].field_c)->FUN_00496090(0x14, -1, 1);
    for (i = 0; i < 0x14; i++)
        DAT_0076cc98[0].field_c.field_4[i] = 0;
    set_bounds(DAT_0076cc98[1], 1, 4, 0x14);
    array_set_size(&DAT_0076cc98[1].field_c, 0x14);
    for (i = 0; i < 0x14; i++)
        DAT_0076cc98[1].field_c.field_4[i] = 0;
}

// A tick: the oldest number out of each, and room for the new one
extern "C" void FUN_004b55c0()
{
    for (int i = 0; i < 2; i++) {
        Mean *mean = &DAT_0076cc98[i];
        Class_0072b6a0 *numbers = &mean->field_c;
        mean->field_20 -= numbers->field_4[mean->field_8 - 1];
        int index = numbers->field_8 - 1;
        int after = numbers->field_8 - index - 1;
        if (after)
            FUN_0071eb10(&numbers->field_4[index], &numbers->field_4[index + 1], after * sizeof(int));
        numbers->field_8--;
        if (numbers->field_8 <= 0) {
            array_set_size(numbers, 1);
        } else {
            int size = numbers->field_8;
            ((Class_00731084 *)numbers)->FUN_00496090(size + 1, -1, 1);
            FUN_0071eb10(&numbers->field_4[1], &numbers->field_4[0], size * sizeof(int));
            numbers->field_4[0] = 0;
        }
        numbers->field_4[0] = 0;
    }
}

extern "C" void FUN_004a5900()
{
    Mean *mean = DAT_0076cc98;
    for (int i = 2; --i >= 0; mean++) {
        make_empty(&mean->field_c, &DAT_0072b6b0);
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
        Class_00733c70 **cell = &DAT_009cc8b8[GRID_WIDTH * GRID_WIDTH];
        for (int i = GRID_WIDTH * GRID_WIDTH; --i >= 0;)
            if (*--cell) {
                (*cell)->FUN_004d0e60(1);
                *cell = 0;
            }
    }
}

extern "C" void FUN_0055b640()
{
    memset(DAT_009cc8b8, 0, GRID_WIDTH * GRID_WIDTH * sizeof *DAT_009cc8b8);
    atexit(FUN_0055b660);
}

extern "C" void FUN_0055b6e0()
{
    if (!(DAT_0078a08c & 1)) {
        DAT_0078a08c |= 1;
        Class_00732c54 *array = &DAT_0089a0a0[0][512];
        for (int i = 512; --i >= 0;) {
            --array;
            destruct_array(array, &Class_00732c54::vftable, (Class_0073d168 **)0);
        }
    }
}

extern "C" void FUN_0055b6a0()
{
    Class_00732c54 *array = DAT_0089a0a0[0];
    for (int i = 512; --i >= 0; array++) {
        *(const Vftable *volatile *)array = &Class_0072b394::vftable;  // the original keeps it
        make_empty(array, &Class_00732c54::vftable);
    }
    atexit(FUN_0055b6e0);
}

extern "C" void FUN_0055b7b0()
{
    if (!(DAT_0078a08c & 2)) {
        DAT_0078a08c |= 2;
        destruct_map(&DAT_0078a070, &Class_0073a910::vftable, (Class_0073a910::Entry *)0);
    }
}

extern "C" void FUN_0055b770()
{
    set_vftable(&DAT_0078a070, &Class_0073a910::vftable);
    DAT_0078a070.field_4 = 0;
    DAT_0078a070.field_8 = 17;
    DAT_0078a070.field_c = 0;
    DAT_0078a070.field_10 = 0;
    DAT_0078a070.field_14 = 0;
    DAT_0078a070.field_18 = 10;
    atexit(FUN_0055b7b0);
}

extern "C" void FUN_0055b880()
{
    if (!(DAT_0078a08c & 4)) {
        DAT_0078a08c |= 4;
        DAT_0091c8a0.release();
        DAT_0091c8a0.field_0 = 0;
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
        if (DAT_0078a06c)
            DAT_0078a06c->FUN_005ed2c0();
    }
}

extern "C" void FUN_0055b8c0()
{
    DAT_0078a06c = 0;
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

ARRAY(DAT_0078a058, 0x10, Class_0073a920::vftable, FUN_0055b910, FUN_0055b940)
ARRAY(DAT_0078a040, 0x20, DAT_0072b6b0, FUN_0055b990, FUN_0055b9c0)

extern "C" void FUN_0055ba50()
{
    if (!(DAT_0078a08c & 0x40)) {
        DAT_0078a08c |= 0x40;
        destruct_array(&DAT_0078a028, &Class_00731084::vftable, (void **)0);
    }
}

extern "C" void FUN_0055ba10()
{
    DAT_0078a028.field_4 = 0;
    DAT_0078a028.field_10 = 0;
    DAT_0078a028.field_c = 0;
    DAT_0078a028.field_8 = 0;
    DAT_0078a028.field_14 = FUN_0056cbd0;
    set_vftable(&DAT_0078a028, &Class_0073a930::vftable);
    atexit(FUN_0055ba50);
}

extern "C" void FUN_0055baa0()
{
    DAT_0078a018.left = 0;
    DAT_0078a018.top = 0;
    DAT_0078a018.right = 0;
    DAT_0078a018.bottom = 0;
}

extern "C" void FUN_0055bac0()
{
    DAT_0078a000.left = 0;
    DAT_0078a000.top = 0;
    DAT_0078a000.right = 0;
    DAT_0078a000.bottom = 0;
}
