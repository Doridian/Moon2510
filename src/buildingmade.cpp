// The buildings (Building, src/building.h) made and destroyed.
#include <windows.h>
#include "building.h"
#include "lists.h"

// The null object the game stores in a slot it clears: 0, in .rdata
static CountedObject *const DAT_0072c740 = 0;

// An array in it, empty
template <class T>
static __forceinline void construct(T &array)
{
    array.elements = 0;
    array.grow_by = 0;
    array.room = 0;
    array.count = 0;
    set_vftable(&array, &T::vftable);
}

// And a list of its own let go of
template <class T>
static __forceinline void destroy(T *&list)
{
    if (list) {
        delete_array(list);
        list = 0;
    }
}

Building *Building::construct()
{
    CActive::construct();
    int i;
    field_104.clear();
    supplier = 0;
    for (i = 0; i < 2; i++)
        field_124[i] = 0;
    field_134 = 0;
    ::construct(field_13c);
    carrier = 0;
    ::construct(carried);
    supplied = 0;
    field_17c = 0;
    ::construct(production_queue);
    leaving_vehicle = 0;
    field_1d8.clear();
    mined_tile.clear();
    field_228 = 0;
    field_230.clear();
    field_238 = 0;
    field_23c.clear();
    field_24c.left = 0;
    field_24c.top = 0;
    field_24c.right = 0;
    field_24c.bottom = 0;
    for (i = 0; i < 2; i++)
        field_268[i] = 0;
    for (i = 0; i < 2; i++)
        field_270[i] = 0;
    money_transport = 0;
    field_294 = 0;
    field_2a4 = 0;
    ::construct(waiting_orders);
    ::construct(field_2c0);
    ::construct(field_2d4);
    set_vftable(this, &vftable);
    is_to_be_on = 1;
    is_on = 0;
    building_kind = 0;
    field_100 = 0;
    state_ticks = 0;
    is_source = 0;
    field_180 = 0;
    field_184 = 0;
    field_188 = 0;
    field_18c = 0;
    field_118 = 0;
    field_11c = 0;
    building_flags = 0;
    field_122 = 0x7fff;
    field_170 = 0;
    field_1cc = 0;
    field_1bc = -1;
    field_1c0 = 0;
    field_1c4 = 0;
    field_1c8 = -1;
    field_22c = 0;
    field_1e0 = 0;
    field_1e4 = 0;
    field_1e8 = 0;
    field_1ec = 0;
    field_1f0 = 0;
    field_12c = 0;
    field_138 = 0;
    field_2a8 = -1;
    field_2a0 = 2;
    field_2e8 = 0;
    number = -1;
    field_224 = -1;
    for (i = 0; i < 2; i++) {
        clear(field_270[i], DAT_0072c740);
        field_278[i] = 0;
    }
    field_29c = 0;
    field_132 = 0x1e;
    field_260 = 0;
    field_2ef = -1;
    ai_number = 0;
    field_1d4 = 0;
    money = 0;
    field_284 = 0;
    field_1a4 = 0;
    return this;
}

void Building::destruct()
{
    set_vftable(this, &vftable);
    field_2d4.destruct();
    field_2c0.destruct();
    waiting_orders.destruct();
    destroy(field_2a4);
    let_go(field_294);
    let_go(money_transport);
    let_go_all(field_270, 2);
    for (int i = 1; i >= 0; i--)
        if (field_268[i])
            FUN_0056d130((ObjectArray **)&field_268[i]);
    let_go(field_238);
    let_go(field_228);
    let_go(leaving_vehicle);
    production_queue.destruct();
    destroy(field_17c);
    destroy(supplied);
    carried.destruct();
    let_go(carrier);
    set_vftable(&field_13c, &Class_0072cd20::vftable);
    if (field_13c.elements) {
        deallocate(field_13c.elements);
        field_13c.elements = 0;
    }
    set_vftable(&field_13c, &ArrayRoot::vftable);
    let_go(field_134);
    let_go_all(field_124, 2);
    let_go(supplier);
    CActive::destruct();
}

Building *Building::FUN_00417610(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}
