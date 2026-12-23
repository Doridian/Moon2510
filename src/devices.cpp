// A device the game can draw with, before its backend adds its own.
#include <windows.h>
#include "renderer.h"

Class_0073acdc *Class_0073acdc::FUN_005c20c0()
{
    FUN_006ffc90();
    field_8.field_0 = 0;
    field_8.init();
    field_10 = 0;
    field_14 = 0;
    field_1c = 0;
    set_vftable(this, &vftable);
    return this;
}
