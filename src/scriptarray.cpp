// The destructors of the script image's arrays, which VC6 made from MFC's
// CArray for each type of element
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
ARRAY_DESTRUCTORS(ScriptNativeCallArray, destruct, deleting_destructor)
ARRAY_DESTRUCTORS(ScriptHandlerArray, destruct, deleting_destructor)
ARRAY_DESTRUCTORS(ScriptEventArray, destruct, deleting_destructor)
ARRAY_DESTRUCTORS(ScriptStateArray, destruct, deleting_destructor)

// The pairs of a word and an object, which are let go of
void NumberedObjectArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (elements) {
        NumberedObject *pair = elements;
        for (int i = count; i; i--, pair++)
            if (pair->object)
                pair->object->release_reference();
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
}
