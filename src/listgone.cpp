// A list let go of, and the arrays it has: their deleting destructors
#include <windows.h>
#include "widgets.h"
#include "array.h"
#include "collection.h"

__forceinline void destruct(LSClass_00759cf0 *array)
{
    set_vftable(array, &LSClass_00759cf0::vftable);
    if (array->field_4) {
        FUN_006ffd10(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

LSClass_00759cf0 *LSClass_00759cf0::LS_0064a950(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

LSClass_00759ce0 *LSClass_00759ce0::LS_0064a9a0(unsigned flags)
{
    array_destruct(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073b96c *Class_0073b96c::FUN_0063b140(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_4) {
        Class_0073c320 **line = field_4;
        for (int count = field_8; count; count--, line++) {
            Class_0073c320 *gone = *line;
            if (gone)
                gone->give_up();
        }
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073b8b0 *Class_0073b8b0::FUN_00632250(unsigned flags)
{
    set_vftable(&field_cc, &Class_0073b96c::vftable);
    if (field_cc.field_4) {
        Type_006cde90 *line = (Type_006cde90 *)field_cc.field_4;
        for (int count = field_cc.field_8; count; count--, line++)
            line->FUN_006cde90();
        FUN_0071e2bc(field_cc.field_4);
        field_cc.field_4 = 0;
    }
    set_vftable(&field_cc, &Class_0072b394::vftable);
    array_destruct(&field_b4);
    array_destruct(&field_a0);
    array_destruct(&field_8c);
    destruct(&field_78);
    // The scrolled control's, inline
    set_vftable(this, &Class_0073c134::vftable);
    if (field_74)
        field_74->FUN_00462c20();
    if (field_70)
        field_70->FUN_00462c20();
    if (field_6c)
        field_6c->FUN_00462c20();
    if (field_68)
        field_68->FUN_00462c20();
    LS_00637830();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}
