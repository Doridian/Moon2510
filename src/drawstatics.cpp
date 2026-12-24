// The drawing's objects that are there from the program's start to its end:
// the views' and the cameras' arrays, the renderer's, the terrain's and its
// textures. Each is made by a function the C runtime calls first, which has
// it call the one that ends it (as src/levelstatics.cpp and
// src/pagestatics.cpp). The deleting destructors of the arrays' classes are
// beside theirs.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "view.h"
#include "terrain.h"
#include "renderer.h"
#include "mesh.h"
#include "screen.h"
#include "script.h"
#include "arrays.h"

// The devices' (vtable 0x73af2c; Type_009dcfd0 by its vtable)
class Class_0073af2c {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073af2c *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Counted **elements;
    int count;
    int room;
    int grow_by;
};

// Those already ended, by bit
extern "C" BYTE DAT_009dc7c4;
extern "C" BYTE DAT_009dc784;
extern "C" BYTE DAT_009dcdd8;
extern "C" BYTE DAT_009dcdbc;
extern "C" BYTE DAT_00a203c4;
extern "C" BYTE DAT_00a20380;
extern "C" BYTE DAT_00a202d4;
extern "C" BYTE DAT_00a308c8;
extern "C" BYTE DAT_00a3c8d8;

extern "C" Class_0073aec8 DAT_009dc7c8;     // the cameras' records put away
extern "C" Type_009dcd6c DAT_009dcd18;      // the current view's, copied
extern "C" MapObject *DAT_009dcd10;         // the object the mouse is over
extern "C" WordArray DAT_00a20318[3];
extern "C" Class_0073b090 DAT_00a202d8[3];
extern "C" CellLightArray DAT_00a202a8;

template <class A>
static __forceinline void make_empty(A *array, const Vftable *table)
{
    set_vftable(array, table);
    array->elements = 0;
    array->grow_by = 0;
    array->room = 0;
    array->count = 0;
}

static __forceinline void destruct_elements(Type_005fb9b0 *elements, int count)
{
    for (; count; count--, elements++)
        let_go(elements->field_c0);
}

static __forceinline void destruct_elements(Counted **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->less();
}

static __forceinline void destruct_elements(Type_005fff60 *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->field_0)
            elements->field_0->release_reference();
}

// An array whose elements have nothing to let go of
template <class A>
static __forceinline void end_plain(A *array, const Vftable *table)
{
    set_vftable(array, table);
    if (array->elements) {
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

#define ENDED(guard, bit)                                                      \
    if (guard & bit)                                                           \
        return;                                                                \
    guard |= bit

// An array made and ended
#define ARRAY(make, end, array, name, guard, bit, how)                         \
    extern "C" void end()                                                      \
    {                                                                          \
        ENDED(guard, bit);                                                     \
        how;                                                                   \
    }                                                                          \
                                                                               \
    extern "C" void make()                                                     \
    {                                                                          \
        make_empty(&array, &name::vftable);                                    \
        atexit(end);                                                           \
    }

#define PLAIN(make, end, array, name, guard, bit)                              \
    ARRAY(make, end, array, name, guard, bit, end_plain(&array, &name::vftable))

#define FULL(make, end, array, name, guard, bit)                               \
    ARRAY(make, end, array, name, guard, bit,                                  \
          destruct_array(&array, &name::vftable, array.elements))

// A texture held, made and ended
#define TEXTURE(make, end, texture, guard, bit)                                \
    extern "C" void end()                                                      \
    {                                                                          \
        ENDED(guard, bit);                                                     \
        if (texture)                                                           \
            texture->release_reference();                                      \
    }                                                                          \
                                                                               \
    extern "C" void make()                                                     \
    {                                                                          \
        texture = 0;                                                           \
        atexit(end);                                                           \
    }

// The deleting destructor of an array whose elements have none
#define PLAIN_DELETED(name, destructor)                                        \
    name *name::destructor(unsigned flags)                                     \
    {                                                                          \
        end_plain(this, &name::vftable);                                       \
        if (flags & 1)                                                         \
            deallocate(this);                                                  \
        return this;                                                           \
    }

// --- the views' and the cameras' --------------------------------------------

FULL(FUN_005f9030, FUN_005f9060, DAT_009dc7c8, Class_0073aec8, DAT_009dc7c4, 1)
FULL(FUN_005f9100, FUN_005f9130, g_camera_records, Class_0073aec8, DAT_009dc7c4, 2)
PLAIN(FUN_005f91d0, FUN_005f9200, DAT_009dcd68, Class_0073aed8, DAT_009dc7c4, 4)

extern "C" void FUN_005f92b0()
{
    if (!(DAT_009dc7c4 & 8)) {
        DAT_009dc7c4 |= 8;
        let_go(g_camera_record.field_c0);
    }
}

extern "C" void FUN_005f9250()
{
    g_camera_record.empty();
    atexit(FUN_005f92b0);
}

// The current view's, its two places empty
extern "C" void FUN_005f9300()
{
    DAT_009dcd18.field_c.left = 0;
    DAT_009dcd18.field_c.top = 0;
    DAT_009dcd18.field_c.right = 0;
    DAT_009dcd18.field_c.bottom = 0;
    DAT_009dcd18.field_38.left = 0;
    DAT_009dcd18.field_38.top = 0;
    DAT_009dcd18.field_38.right = 0;
    DAT_009dcd18.field_38.bottom = 0;
}

extern "C" void FUN_005f9980()
{
    if (!(DAT_009dc784 & 1)) {
        DAT_009dc784 |= 1;
        let_go(DAT_009dcd10);
    }
}

extern "C" void FUN_005f9960()
{
    DAT_009dcd10 = 0;
    atexit(FUN_005f9980);
}

PLAIN_DELETED(Class_0073aed8, deleting_destructor)

// --- the renderer's ---------------------------------------------------------

PLAIN(FUN_005fd0e0, FUN_005fd110, DAT_009dcf98, Class_0073af0c, DAT_009dcdd8, 1)
PLAIN(FUN_005fd160, FUN_005fd190, DAT_009dcf68, Class_0073af1c, DAT_009dcdd8, 2)
PLAIN(FUN_005fd1e0, FUN_005fd210, DAT_009dcf50, Class_0073af1c, DAT_009dcdd8, 4)
FULL(FUN_005fd260, FUN_005fd290, DAT_009dcfd0, Class_0073af2c, DAT_009dcdd8, 8)
FULL(FUN_005feea0, FUN_005feed0, DAT_009dcdc0, Class_0073af44, DAT_009dcdbc, 1)

PLAIN_DELETED(Class_0073af0c, deleting_destructor)
PLAIN_DELETED(Class_0073af1c, deleting_destructor)

Class_0073af2c *Class_0073af2c::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, elements, flags);
}

Class_0073af44 *Class_0073af44::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, elements, flags);
}

// A texture let go of by its slot
Type_005ca120 *Type_005ca120::FUN_005ca120(unsigned flags)
{
    destroy();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- the terrain's ----------------------------------------------------------

PLAIN(FUN_00609480, FUN_006094b0, g_cell_lights, CellLightArray, DAT_00a203c4, 1)
PLAIN(FUN_00609500, FUN_00609530, DAT_00a203b0, Class_0073b070, DAT_00a203c4, 2)
PLAIN(FUN_00609580, FUN_006095b0, g_cell_looks, CellLookArray, DAT_00a203c4, 4)

TEXTURE(FUN_00609600, FUN_00609620, DAT_00a20398, DAT_00a203c4, 8)
TEXTURE(FUN_00609650, FUN_00609670, DAT_00a20394, DAT_00a203c4, 0x10)
TEXTURE(FUN_006096a0, FUN_006096c0, DAT_00a20390, DAT_00a203c4, 0x20)
TEXTURE(FUN_006096f0, FUN_00609710, DAT_00a2038c, DAT_00a203c4, 0x40)
TEXTURE(FUN_00609740, FUN_00609760, DAT_00a20388, DAT_00a203c4, 0x80)
TEXTURE(FUN_00609790, FUN_006097b0, DAT_00a20384, DAT_00a20380, 1)
TEXTURE(FUN_006097e0, FUN_00609800, DAT_00a2037c, DAT_00a20380, 2)
TEXTURE(FUN_00609830, FUN_00609850, DAT_00a20378, DAT_00a20380, 4)
TEXTURE(FUN_00609880, FUN_006098a0, DAT_00a20374, DAT_00a20380, 8)
TEXTURE(FUN_006098d0, FUN_006098f0, DAT_00a20370, DAT_00a20380, 0x10)
TEXTURE(FUN_00609920, FUN_00609940, DAT_00a2036c, DAT_00a20380, 0x20)
TEXTURE(FUN_00609970, FUN_00609990, DAT_00a20368, DAT_00a20380, 0x40)

// Something with nothing to make
extern "C" void FUN_006099c0() {}

// Three of them, ended from the last
#define THREE(make, end, arrays, name, guard, bit)                             \
    extern "C" void end()                                                      \
    {                                                                          \
        ENDED(guard, bit);                                                     \
        name *array = &arrays[3];                                              \
        for (int i = 3; --i >= 0;)                                             \
            end_plain(--array, &name::vftable);                                \
    }                                                                          \
                                                                               \
    extern "C" void make()                                                     \
    {                                                                          \
        name *array = arrays;                                                  \
        for (int i = 3; --i >= 0; array++)                                     \
            make_empty(array, &name::vftable);                                 \
        atexit(end);                                                           \
    }

THREE(FUN_006099d0, FUN_00609a10, DAT_00a20318, WordArray, DAT_00a20380, 0x80)
THREE(FUN_00609a70, FUN_00609ab0, DAT_00a202d8, Class_0073b090, DAT_00a202d4, 1)

PLAIN(FUN_00609b10, FUN_00609b40, DAT_00a202c0, Class_0073b0a0, DAT_00a202d4, 2)
PLAIN(FUN_00609b90, FUN_00609bc0, DAT_00a202a8, CellLightArray, DAT_00a202d4, 4)

// --- the screens' and the images' -------------------------------------------

TEXTURE(FUN_00618e60, FUN_00618e80, DAT_00a308cc, DAT_00a308c8, 1)
TEXTURE(FUN_00618eb0, FUN_00618ed0, DAT_00a308c4, DAT_00a308c8, 2)
PLAIN(FUN_006199e0, FUN_00619a10, DAT_00a3c8e0, Class_0073adf8, DAT_00a3c8d8, 1)

PLAIN_DELETED(Class_0073adf8, deleting_destructor)
