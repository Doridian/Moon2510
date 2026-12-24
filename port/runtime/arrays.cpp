// The arrays' functions, each for its own class. The original's linker kept
// one of those whose code came out the same: a table of numbers and one of
// addresses are alike when both have 4 bytes an element. tools/port_link.py
// would give all of them the one body src/ has.
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "../../src/address.h"
#include "../../src/ai.h"
#include "../../src/array.h"
#include "../../src/arrays.h"
#include "../../src/building.h"
#include "../../src/command.h"
#include "../../src/console.h"
#include "../../src/daystats.h"
#include "../../src/dialog.h"
#include "../../src/found.h"
#include "../../src/looks.h"
#include "../../src/mesh.h"
#include "../../src/meshtext.h"
#include "../../src/pages.h"
#include "../../src/part.h"
#include "../../src/region.h"
#include "../../src/renderer.h"
#include "../../src/scene.h"
#include "../../src/script.h"
#include "../../src/stream.h"
#include "../../src/terrain.h"
#include "../../src/textlayout.h"
#include "../../src/weapon.h"
#include "../../src/widgets.h"

namespace {

// MFC's SetSize for elements that only have bytes, as the one body has it
template <class A>
void resize_array(A *array, int size, int step, int free)
{
    const size_t one = sizeof(*array->field_4);
    char *elements = (char *)array->field_4;
    if (step != -1)
        array->field_10 = step;
    if (size == 0 && free) {
        FUN_0071e2bc(elements);
        elements = 0;
        array->field_8 = array->field_c = 0;
    } else if (size > array->field_c || !elements) {
        int grow = array->field_10;
        if (grow == 0) {
            grow = array->field_8 / 8;
            grow = grow < 4 ? 4 : grow > 1024 ? 1024 : grow;
        }
        int room = elements && size < array->field_c + grow ? array->field_c + grow : size;
        char *larger = (char *)FUN_006f32e0((unsigned)(room * one));
        if (elements)
            memcpy(larger, elements, array->field_8 * one);
        FUN_0071e2bc(elements);
        elements = larger;
        array->field_8 = size;
        array->field_c = room;
    } else {
        if (size > array->field_8)
            memset(elements + array->field_8 * one, 0, (size - array->field_8) * one);
        array->field_8 = size;
    }
    memcpy((void *)&array->field_4, &elements, sizeof(elements));
}

}

#define SET_SIZE(Class, name)                                                   \
    void Class::name(int size, int step, int free) { resize_array(this, size, step, free); }

SET_SIZE(Class_0072b384, FUN_0056cee0)
SET_SIZE(Class_0072bca8, FUN_0056cee0)
SET_SIZE(Class_0072cd50, FUN_0056cee0)
SET_SIZE(Class_0072cd60, FUN_0056cee0)
SET_SIZE(Class_0072dd6c, FUN_0056cee0)
SET_SIZE(Class_00730aa8, FUN_0056cee0)
SET_SIZE(Class_00733c50, FUN_0056cee0)
SET_SIZE(Class_00733c60, FUN_0056cee0)
SET_SIZE(Class_00733c70, FUN_0056cee0)
SET_SIZE(Class_0073d034, FUN_0056cee0)
SET_SIZE(Class_0072ccf0, FUN_0058f7a0)
SET_SIZE(Class_00730980, FUN_0046abb0)
SET_SIZE(Class_00730990, FUN_0046ae60)
SET_SIZE(Class_0073ab70, FUN_0046ae60)
SET_SIZE(Class_0073afa4, FUN_0046ae60)
SET_SIZE(Class_00751d00, FUN_0046ae60)
SET_SIZE(LSClass_00759ce0, LS_0067ece0)
SET_SIZE(LSClass_0075a3dc, FUN_0046ae60)
SET_SIZE(Class_007309d0, FUN_004741c0)
SET_SIZE(Class_0073afe8, FUN_004741c0)
SET_SIZE(Class_0073b070, FUN_004741c0)
SET_SIZE(Class_0073b0a0, FUN_004741c0)
SET_SIZE(Class_0073c974, FUN_004741c0)
SET_SIZE(Class_00731178, FUN_00496090)
SET_SIZE(Class_00732674, FUN_00496090)
SET_SIZE(Class_00734968, FUN_006c5cd0)
SET_SIZE(Class_0073ad48, FUN_006c5cd0)
SET_SIZE(Class_0073adf8, FUN_006c5cd0)
SET_SIZE(Class_0073ae20, FUN_00496090)
SET_SIZE(Class_0073b030, FUN_006c5cd0)
SET_SIZE(Class_0073d024, FUN_006c5cd0)
SET_SIZE(LineCharacters, FUN_00496090)
SET_SIZE(LSClass_0075aa8c, FUN_00496090)
SET_SIZE(Class_00733d80, FUN_00525b90)
SET_SIZE(Class_007377e4, FUN_004bd970)
SET_SIZE(Class_0073aa88, FUN_004bd970)
SET_SIZE(Class_0073afb4, FUN_004bd970)
SET_SIZE(Class_0073b060, FUN_004bd970)
SET_SIZE(Class_0073aa78, FUN_00577e10)
SET_SIZE(Class_0073aa98, FUN_00577e10)
SET_SIZE(Class_00751cd0, LS_006e71b0)

#define PAGE(T, Table)                                                          \
    template <>                                                                 \
    void PageArray<T, Table>::FUN_006c5cd0(int size, int step, int free)        \
    {                                                                           \
        resize_array(this, size, step, free);                                       \
    }
PAGE(Class_0073b264 *, Class_00731084)
PAGE(Class_0073b310 *, Class_00731084)
PAGE(Class_0073b5e8 *, Class_00731084)
PAGE(Class_0073badc *, Class_00731084)
PAGE(Class_0073bd58 *, Class_00731084)
PAGE(const Type_004e4970 *, Class_00733eb0)

// An element's place
Type_006ce670_f *Class_00751cd0::FUN_004961d0(int index)
{
    return &field_4[index];
}

Type_006ce670_f *Class_00751ce0::FUN_004961d0(int index)
{
    return &field_4[index];
}
