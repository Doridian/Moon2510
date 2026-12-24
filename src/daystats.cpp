// The array of what the parts have made of their days (src/daystats.h) let
// go of
#include <windows.h>
#include "arrays.h"
#include "daystats.h"

static __forceinline void destruct_elements(PartStatistics *elements, int count)
{
    for (; count; count--, elements++) {
        elements->field_11c.release();
        elements->field_11c.buffer = 0;
    }
}

Class_00730980 *Class_00730980::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, elements, flags);
}
