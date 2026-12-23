// The textures' images: made, given to the renderer and let go of. The
// renderer holds the ones uploaded in DAT_00a3c8e0; when one more doesn't
// fit, those drawn longest ago go.
#include <windows.h>

#include <stdlib.h>

#include "array.h"
#include "renderer.h"
#include "screen.h"

extern "C" int DAT_00751c48;            // Graph.Textures
extern "C" int DAT_009dcfc0;            // the pixels of the images drawn this frame
extern "C" int DAT_00a3c8fc;            // Graph.ShowReloading: say on the console when one drawn
                                        // this frame has to go

// Out of the backend's memory, whichever of its two kinds it's of
__forceinline void unload(Type_0061a5b0 *texture)
{
    if (texture->field_84)
        DAT_009dd148(texture);
    else
        DAT_009dd13c(texture);
}


// Taken out of them: the last one takes its place
__forceinline void forget(Type_0061a5b0 *texture)
{
    for (int i = DAT_00a3c8e0.field_8 - 1; i >= 0; i--) {
        if (DAT_00a3c8e0.field_4[i] == texture) {
            DAT_00a3c8e0.field_4[i] = DAT_00a3c8e0.field_4[DAT_00a3c8e0.field_8 - 1];
            array_set_size(&DAT_00a3c8e0, DAT_00a3c8e0.field_8 - 1);
            break;
        }
    }
}

// The same where the size is changed out of line
__forceinline void forget_sized(Type_0061a5b0 *texture)
{
    for (int i = DAT_00a3c8e0.field_8 - 1; i >= 0; i--) {
        if (DAT_00a3c8e0.field_4[i] == texture) {
            DAT_00a3c8e0.field_4[i] = DAT_00a3c8e0.field_4[DAT_00a3c8e0.field_8 - 1];
            DAT_00a3c8e0.FUN_006c5cd0(DAT_00a3c8e0.field_8 - 1, -1, 1);
            break;
        }
    }
}

__forceinline void let_go(Type_0061a5b0 *texture)
{
    if (texture->field_58 >= 1) {
        unload(texture);
        forget(texture);
    }
}

void Type_0061b340::FUN_0061b340()
{
    let_go();
}

__forceinline void destroy(Type_0061a5b0 *texture)
{
    if (texture->field_58 >= 1) {
        unload(texture);
        forget_sized(texture);
    }
    texture->field_60.let_go();
    texture->field_5c.let_go();
    if (texture->field_2c)
        FUN_0071e2bc(texture->field_2c);
}

// MFC's for the images' array
inline void construct_elements(Type_0061a5b0 *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->FUN_00619e20();
}

inline void destruct_elements(Type_0061a5b0 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_0061b350(0);
}

inline void set_size(Class_0073ae50 *images, int count)
{
    array_set_size(images, count);
}

Type_0061a5b0 *Type_0061a5b0::FUN_00619e20()
{
    field_2c = 0;
    field_5c.field_0 = 0;
    field_60.field_0 = 0;
    field_58 = 0;
    field_84 = 0;
    field_0 = 0;
    return this;
}

void Type_0061a5b0::FUN_00619a60()
{
    destroy(this);
}

Type_0061a5b0 *Type_0061a5b0::FUN_0061b350(unsigned flags)
{
    destroy(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" void __stdcall FUN_00619b00(Class_0073ae50 *images, int count, int width, int height,
                                       DWORD flags)
{
    set_size(images, count);
    for (unsigned i = 0; i < (unsigned)count; i++) {
        images->field_4[i].field_8 = 0x8888;
        images->field_4[i].field_c = width;
        images->field_4[i].field_10 = height;
        images->field_4[i].field_4 = flags;
        images->field_4[i].field_28 = width * height;
        images->field_4[i].field_14 = 1;
        images->field_4[i].field_84 = 0;
        images->field_4[i].field_0 = 0;
        DWORD *pixels = (DWORD *)FUN_006f32e0(width * height * sizeof(DWORD));
        DWORD *&slot = images->field_4[i].field_2c;
        if (slot)
            FUN_0071e2bc(slot);
        slot = pixels;
        images->field_4[i].field_54 = 0;
    }
}

void Type_0061a5b0::FUN_0061a5b0(unsigned detail)
{
    if (!DAT_00751c48) {
        DAT_009dd130(0);
        return;
    }
    FUN_0061a670(detail);
    if (field_84)
        DAT_009dd140(this);
    else
        DAT_009dd134(this);
    if (field_0 != DAT_009dd0c8) {
        DAT_009dcfc0 += field_10 * field_c;
        field_50 = detail;
    } else if (detail > field_50) {
        field_50 = detail;
    }
    field_0 = DAT_009dd0c8;
}

// Orders the images held for qsort: the ones drawn last first (a frame
// either way is the same), then the ones uploaded at least of what was
// asked. The last one is the
// first to go.
extern "C" int __cdecl FUN_0061a640(const void *a, const void *b)
{
    const Type_0061a5b0 *first = *(Type_0061a5b0 *const *)a;
    const Type_0061a5b0 *second = *(Type_0061a5b0 *const *)b;
    int later = (second->field_0 - first->field_0) & ~1;
    if (later)
        return later;
    return second->field_54 - second->field_58 - first->field_54 + first->field_58;
}

__forceinline void hold(Type_0061a5b0 *texture)
{
    int index = DAT_00a3c8e0.field_8;
    if (index >= DAT_00a3c8e0.field_8)
        DAT_00a3c8e0.FUN_006c5cd0(index + 1, -1, 1);
    DAT_00a3c8e0.field_4[index] = texture;
}

void Type_0061a5b0::FUN_0061a670(unsigned detail)
{
    if (field_58 >= detail)
        return;
    int sorted = 0;
    for (;;) {
        if (field_58 >= 1) {
            unload(this);
            FUN_0061a960(this);
        }
        if (field_84) {
            field_54 = detail;
            field_50 = 0;
            if (DAT_009dd144(this)) {
                hold(this);
                return;
            }
        } else {
            field_54 = detail;
            field_50 = 0;
            if (DAT_009dd138(this)) {
                hold(this);
                return;
            }
        }
        if (!sorted) {
            qsort(DAT_00a3c8e0.field_4, DAT_00a3c8e0.field_8, sizeof *DAT_00a3c8e0.field_4,
                  FUN_0061a640);
            sorted = 1;
        }
        if (DAT_00a3c8e0.field_4[DAT_00a3c8e0.field_8 - 1]->field_0 == DAT_009dd0c8 && DAT_00a3c8fc)
            FUN_00619740("Reload %d\n", DAT_009dd0c8);
        Type_0061a5b0 *last = DAT_00a3c8e0.field_4[DAT_00a3c8e0.field_8 - 1];
        let_go(last);
    }
}

extern "C" void __stdcall FUN_0061a960(Type_0061a5b0 *texture)
{
    forget(texture);
}

void Type_0061a5b0::FUN_0061aaf0()
{
    let_go(this);
}

void Type_0061a5b0::FUN_0061ac90(DWORD color)
{
    DWORD *pixels = field_2c;
    unsigned count = field_10 * field_c;
    for (unsigned i = 0; i < count; i++)
        pixels[i] = color;
    let_go(this);
}

void Class_0073ae50::FUN_0061b020(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

void Class_0073ae70::FUN_005ed3a0()
{
    for (int i = 0; i < field_1c.field_8; i++)
        field_1c.field_4[i].FUN_0061aaf0();
}
