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
extern "C" BYTE g_ended_page_buildings;
extern "C" BYTE LSDAT_007a20b9;
extern "C" BYTE LSDAT_007a2088;
extern "C" BYTE g_ended_page_objects;
extern "C" BYTE g_ended_dialog_objects;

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

extern "C" void destruct_page_buildings()
{
    ENDED(g_ended_page_buildings, 1);
    end_list(&g_page_buildings, &HeldObjectArrayBase::vftable);
}

extern "C" void construct_page_buildings()
{
    make_empty(&g_page_buildings, &ObjectArray::vftable);
    atexit(destruct_page_buildings);
}

// --- the vehicles' page's ---------------------------------------------------

extern "C" void destruct_vehicle_sort_names()
{
    WideText *name = &g_vehicle_sort_names[14];
    for (int i = 14; --i >= 0;)
        (--name)->destroy();
}

extern "C" void construct_vehicle_sort_names()
{
    WideText *name = g_vehicle_sort_names;
    for (int i = 14; --i >= 0; name++) {
        *(WideText::Buffer *volatile *)&name->buffer = 0;           // the original keeps it
        name->init();
    }
    atexit(destruct_vehicle_sort_names);
}

extern "C" void destruct_vehicles_by_sort()
{
    ENDED(LSDAT_007a20b9, 1);
    VehicleArray *vehicles = &g_vehicles_by_sort[14];
    for (int i = 14; --i >= 0;)
        end_list(--vehicles, &OrderArrayBase::vftable);
}

extern "C" void construct_vehicles_by_sort()
{
    VehicleArray *vehicles = g_vehicles_by_sort;
    for (int i = 14; --i >= 0; vehicles++)
        make_empty(vehicles, &OrderArray::vftable);
    atexit(destruct_vehicles_by_sort);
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

extern "C" void destruct_page_places()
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

extern "C" void construct_page_places()
{
    make_empty(&g_page_places, &PagePlaceArray::vftable);
    atexit(destruct_page_places);
}

extern "C" void release_production_building()
{
    if (!(g_ended_page_objects & 1)) {
        g_ended_page_objects |= 1;
        let_go(g_production_building);
    }
}

extern "C" void clear_production_building()
{
    g_production_building = 0;
    atexit(release_production_building);
}

extern "C" void release_page_builder()
{
    if (!(g_ended_page_objects & 2)) {
        g_ended_page_objects |= 2;
        let_go(g_page_builder);
    }
}

extern "C" void clear_page_builder()
{
    g_page_builder = 0;
    atexit(release_page_builder);
}

// --- the design dialog's ----------------------------------------------------

extern "C" void destruct_models_shown()
{
    ENDED(g_ended_dialog_objects, 1);
    end_list(&g_models_shown, &HeldObjectArrayBase::vftable);
}

extern "C" void construct_models_shown()
{
    make_empty(&g_models_shown, &ObjectArray::vftable);
    atexit(destruct_models_shown);
}

extern "C" void release_designed_object()
{
    if (!(g_ended_dialog_objects & 2)) {
        g_ended_dialog_objects |= 2;
        let_go(g_designed_object);
    }
}

extern "C" void clear_designed_object()
{
    g_designed_object = 0;
    atexit(release_designed_object);
}

extern "C" void destruct_dialog_objects()
{
    ENDED(g_ended_dialog_objects, 4);
    end_list(&g_dialog_objects, &HeldObjectArrayBase::vftable);
}

extern "C" void construct_dialog_objects()
{
    make_empty(&g_dialog_objects, &ObjectArray::vftable);
    atexit(destruct_dialog_objects);
}
