// The destructors of the script image's arrays (0x61b4c0 to 0x61b99f), which
// VC6 made from MFC's CArray for each type of element
#include <windows.h>

#include "array.h"
#include "script.h"

#define ARRAY_DESTRUCTORS(type, destructor, deleting) \
    void type::destructor() \
    { \
        array_destruct(this); \
    } \
    type *type::deleting(unsigned flags) \
    { \
        destructor(); \
        if (flags & 1) \
            FUN_0071e2bc(this); \
        return this; \
    }

ARRAY_DESTRUCTORS(Class_00751cc0, FUN_0061b7e0, FUN_0061b4c0)
ARRAY_DESTRUCTORS(Class_00751d00, FUN_0061b8a0, FUN_0061b540)
ARRAY_DESTRUCTORS(Class_00751cf0, FUN_0061b8e0, FUN_0061b580)
ARRAY_DESTRUCTORS(Class_00751ce0, FUN_0061b920, FUN_0061b5c0)
ARRAY_DESTRUCTORS(Class_00751cd0, FUN_0061b960, FUN_0061b600)

// The pairs of a word and an object, which are let go of
Class_00751cb0 *Class_00751cb0::FUN_0061b500(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_4) {
        Type_00751cb0 *pair = field_4;
        for (int i = field_8; i; i--, pair++)
            if (pair->field_4)
                pair->field_4->FUN_00462c20();
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}
