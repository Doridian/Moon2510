// The array of what the parts have made of their days (src/daystats.h) let
// go of
#include <windows.h>
#include "arrays.h"
#include "daystats.h"

static __forceinline void destruct_elements(Type_004c93a0 *elements, int count)
{
    for (; count; count--, elements++) {
        elements->field_11c.release();
        elements->field_11c.field_0 = 0;
    }
}

Class_00730980 *Class_00730980::FUN_00524aa0(unsigned flags)
{
    return delete_array(this, &vftable, field_4, flags);
}
