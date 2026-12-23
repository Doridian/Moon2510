// The arrays the controls and the scripts share: MFC's SetSize of bytes and
// of textures, a texture's holder copied, and other parts the compiler has
// out of line.
#include <windows.h>
#include "widgets.h"
#include "script.h"
#include "array.h"

static __forceinline void destruct_elements(Class_0073ae70 **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            (*elements)->FUN_005ed2c0();
}

void Class_00751cc0::FUN_0063acb0(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

void Class_0073ae40::FUN_0063b300(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

Type_0063ac90 *Type_0063ac90::FUN_0063ac90(const Type_0063ac90 *other)
{
    field_0 = other->field_0;
    if (field_0)
        ++field_0->field_4;
    return this;
}

Type_0063ac90::Type_0063ac90(const Type_0063ac90 &other)
{
    FUN_0063ac90(&other);
}

LSType_00715ff0 *LSType_00715ff0::LS_00640fe0(const WCHAR *text)
{
    make(text);
    return this;
}

// The words a dialog's template is read into, given back at the end
extern "C" Class_00731084 LSDAT_00a5db34;

extern "C" void LS_00633400()
{
    array_destruct(&LSDAT_00a5db34);
}

Class_0073c8d0 *Class_0073c26c::LS_0063fc30()
{
    return field_88;
}
