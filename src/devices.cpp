// A device the game can draw with, before its backend adds its own.
#include <windows.h>
#include "renderer.h"

Class_0073acdc *Class_0073acdc::construct()
{
    Counted::construct();
    field_8.buffer = 0;
    field_8.init();
    field_10 = 0;
    field_14 = 0;
    field_1c = 0;
    set_vftable(this, &vftable);
    return this;
}

// A device's and a mode's deleting destructors
Class_0073acdc *Class_0073acdc::FUN_005e4950(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_14)
        field_14->less();
    if (field_10)
        field_10->less();
    field_8.release();
    field_8.buffer = 0;
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073ac88 *Class_0073ac88::FUN_005e49d0(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_24)
        field_24->less();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}
