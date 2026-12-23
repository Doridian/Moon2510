// The buildings (Class_0072c744, src/building.h) made and destroyed.
#include <windows.h>
#include "building.h"
#include "lists.h"

// The null object the game stores in a slot it clears: 0, in .rdata
static Class_0073d150 *const DAT_0072c740 = 0;

// An array in it, empty
template <class T>
static __forceinline void construct(T &array)
{
    array.field_4 = 0;
    array.field_10 = 0;
    array.field_c = 0;
    array.field_8 = 0;
    set_vftable(&array, &T::vftable);
}

// And a list of its own let go of
template <class T>
static __forceinline void destroy(T *&list)
{
    if (list) {
        delete_array(list);
        list = 0;
    }
}

Class_0072c744 *Class_0072c744::FUN_004172e0()
{
    FUN_0040bb80();
    int i;
    field_104.clear();
    field_10c = 0;
    for (i = 0; i < 2; i++)
        field_124[i] = 0;
    field_134 = 0;
    construct(field_13c);
    field_154 = 0;
    construct(field_158);
    field_178 = 0;
    field_17c = 0;
    construct(field_1a8);
    field_1d0 = 0;
    field_1d8.clear();
    field_200.clear();
    field_228 = 0;
    field_230.clear();
    field_238 = 0;
    field_23c.clear();
    field_24c.left = 0;
    field_24c.top = 0;
    field_24c.right = 0;
    field_24c.bottom = 0;
    for (i = 0; i < 2; i++)
        field_268[i] = 0;
    for (i = 0; i < 2; i++)
        field_270[i] = 0;
    field_288 = 0;
    field_294 = 0;
    field_2a4 = 0;
    construct(field_2ac);
    construct(field_2c0);
    construct(field_2d4);
    set_vftable(this, &vftable);
    field_110 = 1;
    field_114 = 0;
    field_fc = 0;
    field_100 = 0;
    field_1a0 = 0;
    field_174 = 0;
    field_180 = 0;
    field_184 = 0;
    field_188 = 0;
    field_18c = 0;
    field_118 = 0;
    field_11c = 0;
    field_120 = 0;
    field_122 = 0x7fff;
    field_170 = 0;
    field_1cc = 0;
    field_1bc = -1;
    field_1c0 = 0;
    field_1c4 = 0;
    field_1c8 = -1;
    field_22c = 0;
    field_1e0 = 0;
    field_1e4 = 0;
    field_1e8 = 0;
    field_1ec = 0;
    field_1f0 = 0;
    field_12c = 0;
    field_138 = 0;
    field_2a8 = -1;
    field_2a0 = 2;
    field_2e8 = 0;
    field_f8 = -1;
    field_224 = -1;
    for (i = 0; i < 2; i++) {
        clear(field_270[i], DAT_0072c740);
        field_278[i] = 0;
    }
    field_29c = 0;
    field_132 = 0x1e;
    field_260 = 0;
    field_2ef = -1;
    field_2f0 = 0;
    field_1d4 = 0;
    field_21c = 0;
    field_284 = 0;
    field_1a4 = 0;
    return this;
}

void Class_0072c744::FUN_004177f0()
{
    set_vftable(this, &vftable);
    field_2d4.FUN_00438ec0();
    field_2c0.FUN_00438df0();
    field_2ac.FUN_00438df0();
    destroy(field_2a4);
    let_go(field_294);
    let_go(field_288);
    let_go_all(field_270, 2);
    for (int i = 1; i >= 0; i--)
        if (field_268[i])
            FUN_0056d130((Class_0072bcd4 **)&field_268[i]);
    let_go(field_238);
    let_go(field_228);
    let_go(field_1d0);
    field_1a8.FUN_00438a50();
    destroy(field_17c);
    destroy(field_178);
    field_158.FUN_00438f80();
    let_go(field_154);
    set_vftable(&field_13c, &Class_0072cd20::vftable);
    if (field_13c.field_4) {
        FUN_0071e2bc(field_13c.field_4);
        field_13c.field_4 = 0;
    }
    set_vftable(&field_13c, &Class_0072b394::vftable);
    let_go(field_134);
    let_go_all(field_124, 2);
    let_go(field_10c);
    Class_0072b6fc::FUN_0040beb0();
}

Class_0072c744 *Class_0072c744::FUN_00417610(unsigned flags)
{
    FUN_004177f0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}
