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

extern "C" ObjectArray g_page_buildings;    // the buildings' page's buildings
extern "C" WideText g_vehicle_sort_names[14];   // the sorts of vehicles' names
extern "C" VehicleArray g_vehicles_by_sort[14];  // and their vehicles
extern "C" PageArray<PagePlace, PagePlaceArray> g_page_places;
extern "C" Building *g_production_building;  // what the panel of what's made shows
extern "C" CountedObject *g_page_builder;
extern "C" MapObject *g_designed_object;    // what the design dialog shows (src/design.cpp)

extern "C" const Vftable LSDAT_00750200;
extern "C" const Vftable LSDAT_00750210;

template <class A>
static __forceinline void make_empty(A *array, const Vftable *table)
{
    array->elements = 0;
    array->grow_by = 0;
    array->room = 0;
    array->count = 0;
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
    if (list->elements) {
        destruct_held(list->elements, list->count);
        deallocate(list->elements);
        list->elements = 0;
    }
    set_vftable(list, &ArrayRoot::vftable);
}

#define ENDED(guard, bit)                                                      \
    if (guard & bit)                                                           \
        return;                                                                \
    guard |= bit

// --- the buildings' page's --------------------------------------------------

extern "C" void FUN_004ee8b0()
{
    ENDED(DAT_0078105d, 1);
    end_list(&g_page_buildings, &HeldObjectArrayBase::vftable);
}

extern "C" void FUN_004ee880()
{
    make_empty(&g_page_buildings, &ObjectArray::vftable);
    atexit(FUN_004ee8b0);
}

// --- the vehicles' page's ---------------------------------------------------

extern "C" void FUN_004f0550()
{
    WideText *name = &g_vehicle_sort_names[14];
    for (int i = 14; --i >= 0;)
        (--name)->destroy();
}

extern "C" void FUN_004f0510()
{
    WideText *name = g_vehicle_sort_names;
    for (int i = 14; --i >= 0; name++) {
        *(WideText::Buffer *volatile *)&name->buffer = 0;           // the original keeps it
        name->init();
    }
    atexit(FUN_004f0550);
}

extern "C" void LS_004efc80()
{
    ENDED(LSDAT_007a20b9, 1);
    VehicleArray *vehicles = &g_vehicles_by_sort[14];
    for (int i = 14; --i >= 0;)
        end_list(--vehicles, &OrderArrayBase::vftable);
}

extern "C" void LS_004efc50()
{
    VehicleArray *vehicles = g_vehicles_by_sort;
    for (int i = 14; --i >= 0; vehicles++)
        make_empty(vehicles, &OrderArray::vftable);
    atexit(LS_004efc80);
}

// --- the panel of what's made's ---------------------------------------------

static __forceinline void destruct_places(PagePlace *places, int count)
{
    for (; count; count--, places++) {
        set_vftable(&places->first_items, &NumberArrayBase::vftable);
        if (places->first_items.elements) {
            deallocate(places->first_items.elements);
            places->first_items.elements = 0;
        }
        set_vftable(&places->first_items, &ArrayRoot::vftable);
        if (places->object)
            places->object->give_up();
    }
}

extern "C" void FUN_004f2530()
{
    ENDED(LSDAT_007a2088, 1);
    set_vftable(&g_page_places, &LSDAT_00750210);
    if (g_page_places.elements) {
        destruct_places(g_page_places.elements, g_page_places.count);
        deallocate(g_page_places.elements);
        g_page_places.elements = 0;
    }
    set_vftable(&g_page_places, &ArrayRoot::vftable);
}

extern "C" void FUN_004f2500()
{
    make_empty(&g_page_places, &PagePlaceArray::vftable);
    atexit(FUN_004f2530);
}

extern "C" void FUN_004f2630()
{
    if (!(DAT_00780ed0 & 1)) {
        DAT_00780ed0 |= 1;
        let_go(g_production_building);
    }
}

extern "C" void FUN_004f2610()
{
    g_production_building = 0;
    atexit(FUN_004f2630);
}

extern "C" void FUN_004f26a0()
{
    if (!(DAT_00780ed0 & 2)) {
        DAT_00780ed0 |= 2;
        let_go(g_page_builder);
    }
}

extern "C" void FUN_004f2680()
{
    g_page_builder = 0;
    atexit(FUN_004f26a0);
}

// --- the design dialog's ----------------------------------------------------

extern "C" void FUN_004f77d0()
{
    ENDED(DAT_00780e10, 1);
    end_list(&g_models_shown, &HeldObjectArrayBase::vftable);
}

extern "C" void FUN_004f77a0()
{
    make_empty(&g_models_shown, &ObjectArray::vftable);
    atexit(FUN_004f77d0);
}

extern "C" void FUN_004f7890()
{
    if (!(DAT_00780e10 & 2)) {
        DAT_00780e10 |= 2;
        let_go(g_designed_object);
    }
}

extern "C" void FUN_004f7870()
{
    g_designed_object = 0;
    atexit(FUN_004f7890);
}

extern "C" void FUN_004f7910()
{
    ENDED(DAT_00780e10, 4);
    end_list(&g_dialog_objects, &HeldObjectArrayBase::vftable);
}

extern "C" void FUN_004f78e0()
{
    make_empty(&g_dialog_objects, &ObjectArray::vftable);
    atexit(FUN_004f7910);
}
