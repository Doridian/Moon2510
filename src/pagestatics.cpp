// The pages' objects that are there from the program's start to its end
// (src/pages.h, as src/levelstatics.cpp's): each is made by a function the
// C runtime calls first, which has it call the one that ends it.
#include <windows.h>
#include <stdlib.h>
#include "pages.h"
#include "part.h"
#include "unit.h"
#include "building.h"
#include "dialog.h"

// Those already ended, by bit
extern "C" BYTE DAT_0078105d;
extern "C" BYTE LSDAT_007a20b9;
extern "C" BYTE LSDAT_007a2088;
extern "C" BYTE DAT_00780ed0;
extern "C" BYTE DAT_00780e10;

extern "C" Class_0072bcd4 DAT_00781060;     // the buildings' page's buildings
extern "C" LSType_00715ff0 DAT_00781000[14];    // the sorts of vehicles' names
extern "C" Class_00733c50 DAT_00780f10[14];     // and their vehicles
extern "C" PageArray<Type_00780ee4, Class_00734390> DAT_00780ee0;
extern "C" Class_0072c744 *DAT_00780ed4;    // what the panel of what's made shows
extern "C" Class_0073d150 *DAT_00780ecc;
extern "C" Class_00730aec *DAT_00780e0c;    // what the design dialog shows (src/design.cpp)

extern "C" const Vftable LSDAT_00750200;
extern "C" const Vftable LSDAT_00750210;

template <class A>
static __forceinline void make_empty(A *array, const Vftable *table)
{
    array->field_4 = 0;
    array->field_10 = 0;
    array->field_c = 0;
    array->field_8 = 0;
    set_vftable(array, table);
}

template <class T>
static __forceinline void destruct_held(T **objects, int count)
{
    for (; count; count--, objects++)
        if (*objects)
            (*objects)->give_up();
}

template <class A>
static __forceinline void end_list(A *list, const Vftable *table)
{
    set_vftable(list, table);
    if (list->field_4) {
        destruct_held(list->field_4, list->field_8);
        FUN_0071e2bc(list->field_4);
        list->field_4 = 0;
    }
    set_vftable(list, &Class_0072b394::vftable);
}

#define ENDED(guard, bit)                                                      \
    if (guard & bit)                                                           \
        return;                                                                \
    guard |= bit

// --- the buildings' page's --------------------------------------------------

extern "C" void FUN_004ee8b0()
{
    ENDED(DAT_0078105d, 1);
    end_list(&DAT_00781060, &Class_0072bce4::vftable);
}

extern "C" void FUN_004ee880()
{
    make_empty(&DAT_00781060, &Class_0072bcd4::vftable);
    atexit(FUN_004ee8b0);
}

// --- the vehicles' page's ---------------------------------------------------

extern "C" void FUN_004f0550()
{
    LSType_00715ff0 *name = &DAT_00781000[14];
    for (int i = 14; --i >= 0;)
        (--name)->destroy();
}

extern "C" void FUN_004f0510()
{
    LSType_00715ff0 *name = DAT_00781000;
    for (int i = 14; --i >= 0; name++) {
        *(LSType_00715ff0::Buffer *volatile *)&name->field_0 = 0;   // the original keeps it
        name->init();
    }
    atexit(FUN_004f0550);
}

extern "C" void LS_004efc80()
{
    ENDED(LSDAT_007a20b9, 1);
    Class_00733c50 *vehicles = &DAT_00780f10[14];
    for (int i = 14; --i >= 0;)
        end_list(--vehicles, &Class_0072b374::vftable);
}

extern "C" void LS_004efc50()
{
    Class_00733c50 *vehicles = DAT_00780f10;
    for (int i = 14; --i >= 0; vehicles++)
        make_empty(vehicles, &Class_0072b384::vftable);
    atexit(LS_004efc80);
}

// --- the panel of what's made's ---------------------------------------------

static __forceinline void destruct_places(Type_00780ee4 *places, int count)
{
    for (; count; count--, places++) {
        set_vftable(&places->field_8, &Class_0072b6b0::vftable);
        if (places->field_8.field_4) {
            FUN_0071e2bc(places->field_8.field_4);
            places->field_8.field_4 = 0;
        }
        set_vftable(&places->field_8, &Class_0072b394::vftable);
        if (places->field_0)
            places->field_0->give_up();
    }
}

extern "C" void FUN_004f2530()
{
    ENDED(LSDAT_007a2088, 1);
    set_vftable(&DAT_00780ee0, &LSDAT_00750210);
    if (DAT_00780ee0.field_4) {
        destruct_places(DAT_00780ee0.field_4, DAT_00780ee0.field_8);
        FUN_0071e2bc(DAT_00780ee0.field_4);
        DAT_00780ee0.field_4 = 0;
    }
    set_vftable(&DAT_00780ee0, &Class_0072b394::vftable);
}

extern "C" void FUN_004f2500()
{
    make_empty(&DAT_00780ee0, &Class_00734390::vftable);
    atexit(FUN_004f2530);
}

extern "C" void FUN_004f2630()
{
    if (!(DAT_00780ed0 & 1)) {
        DAT_00780ed0 |= 1;
        let_go(DAT_00780ed4);
    }
}

extern "C" void FUN_004f2610()
{
    DAT_00780ed4 = 0;
    atexit(FUN_004f2630);
}

extern "C" void FUN_004f26a0()
{
    if (!(DAT_00780ed0 & 2)) {
        DAT_00780ed0 |= 2;
        let_go(DAT_00780ecc);
    }
}

extern "C" void FUN_004f2680()
{
    DAT_00780ecc = 0;
    atexit(FUN_004f26a0);
}

// --- the design dialog's ----------------------------------------------------

extern "C" void FUN_004f77d0()
{
    ENDED(DAT_00780e10, 1);
    end_list(&DAT_00780e18, &Class_0072bce4::vftable);
}

extern "C" void FUN_004f77a0()
{
    make_empty(&DAT_00780e18, &Class_0072bcd4::vftable);
    atexit(FUN_004f77d0);
}

extern "C" void FUN_004f7890()
{
    if (!(DAT_00780e10 & 2)) {
        DAT_00780e10 |= 2;
        let_go(DAT_00780e0c);
    }
}

extern "C" void FUN_004f7870()
{
    DAT_00780e0c = 0;
    atexit(FUN_004f7890);
}

extern "C" void FUN_004f7910()
{
    ENDED(DAT_00780e10, 4);
    end_list(&DAT_00780df8, &Class_0072bce4::vftable);
}

extern "C" void FUN_004f78e0()
{
    make_empty(&DAT_00780df8, &Class_0072bcd4::vftable);
    atexit(FUN_004f7910);
}
