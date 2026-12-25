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
    void type::deleting(unsigned flags) \
    { \
        destructor(); \
        if (flags & 1) \
            deallocate(this);   \
    }

ARRAY_DESTRUCTORS(ScriptByteArray, destruct, deleting_destructor)
ARRAY_DESTRUCTORS(Class_00751d00, destruct, deleting_destructor)
ARRAY_DESTRUCTORS(ScriptHandlerArray, destruct, deleting_destructor)
ARRAY_DESTRUCTORS(Class_00751ce0, destruct, deleting_destructor)
ARRAY_DESTRUCTORS(Class_00751cd0, destruct, deleting_destructor)

// The pairs of a word and an object, which are let go of
void Class_00751cb0::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (elements) {
        Type_00751cb0 *pair = elements;
        for (int i = count; i; i--, pair++)
            if (pair->field_4)
                pair->field_4->release_reference();
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
}
