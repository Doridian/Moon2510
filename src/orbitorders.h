// Orders from orbit (OrderedVehicle, src/part.h) in arrays and in functions, made
// and let go of inline (src/orbit.cpp, src/orbitrow.cpp).
#ifndef E2150_ORBITORDERS_H
#define E2150_ORBITORDERS_H

#include "part.h"
#include "counted.h"

static __forceinline void construct_elements(OrderedVehicle *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct_empty();
}

static __forceinline void destruct_elements(OrderedVehicle *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

// An order made in a function let go of, inline
static __forceinline void destruct(OrderedVehicle *order)
{
    set_vftable(order, &OrbitOrderVtable::vftable);
    let_go(order->ordered_by);
    let_go(order->command);
}

#endif
