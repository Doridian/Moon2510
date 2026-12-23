// The dialogs' textures, held in DAT_009dc3b8 until nothing else holds them
// (src/keeptextures.h).
#include <windows.h>
#include "renderer.h"
#include "widgets.h"
#include "keeptextures.h"
#include "texturetable.h"

#pragma inline_depth(255)

extern "C" BYTE DAT_009dc39c;           // bit 0 once they're let go of

static __forceinline void construct_elements(Class_0073ae70 **elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            *elements = 0;
}

// The array's shrinking calls the search
static __forceinline void destruct_elements(Class_0073ae70 **elements, int count)
{
    for (; count; count--, elements++) {
        Class_0073ae70 *texture = *elements;
        if (texture && --texture->field_4 == 0) {
            if (texture->field_1c.field_8 > 0) {
                int index = DAT_009dc3a0.FUN_005ec990(texture->name());
                int move = DAT_009dc3a0.field_8 - index - 1;
                if (move)
                    memcpy(&DAT_009dc3a0.field_4[index], &DAT_009dc3a0.field_4[index + 1],
                           move * sizeof *DAT_009dc3a0.field_4);
                DAT_009dc3a0.field_8--;
            }
            texture->FUN_005eca20(1);
        }
    }
}

static __forceinline void let_go(Class_0073ae70 **elements, int count)
{
    for (; count; count--, elements++)
        if (*elements)
            give_up(*elements);
}

extern "C" void __cdecl FUN_005ec750()
{
    if (DAT_009dc39c & 1)
        return;
    DAT_009dc39c |= 1;
    set_vftable(&DAT_009dc3b8, &Class_0073ae40::vftable);
    if (DAT_009dc3b8.field_4) {
        let_go(DAT_009dc3b8.field_4, DAT_009dc3b8.field_8);
        FUN_0071e2bc(DAT_009dc3b8.field_4);
        DAT_009dc3b8.field_4 = 0;
    }
    set_vftable(&DAT_009dc3b8, &Class_0072b394::vftable);
}

extern "C" void FUN_005ec720()
{
    set_vftable(&DAT_009dc3b8, &Class_0073ae40::vftable);
    DAT_009dc3b8.field_4 = 0;
    DAT_009dc3b8.field_8 = DAT_009dc3b8.field_c = DAT_009dc3b8.field_10 = 0;
    atexit(FUN_005ec750);
}

Class_0073ae40 *Class_0073ae40::FUN_005edd30(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_4) {
        let_go(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// The ones nothing else holds let go of: the last takes such a one's place
extern "C" void FUN_005ed700()
{
    for (int i = 0; i < DAT_009dc3b8.field_8; i++) {
        Class_0073ae70 *&slot = DAT_009dc3b8.field_4[i];
        if (slot->field_4 != 1)
            continue;
        if (slot)
            slot->FUN_005ed2c0();
        slot = 0;
        if (i < DAT_009dc3b8.field_8 - 1) {
            Class_0073ae70 *last = DAT_009dc3b8.field_4[DAT_009dc3b8.field_8 - 1];
            Class_0073ae70 *old = DAT_009dc3b8.field_4[i];
            DAT_009dc3b8.field_4[i] = last;
            if (last)
                last->field_4++;
            i--;
            if (old)
                give_up(old);
        }
        array_set_size(&DAT_009dc3b8, DAT_009dc3b8.field_8 - 1);
    }
}
