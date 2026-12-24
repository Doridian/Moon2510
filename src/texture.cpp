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
__forceinline void unload(TextureImage *texture)
{
    if (texture->field_84)
        DAT_009dd148(texture);
    else
        DAT_009dd13c(texture);
}


// Taken out of them: the last one takes its place
__forceinline void forget(TextureImage *texture)
{
    for (int i = DAT_00a3c8e0.count - 1; i >= 0; i--) {
        if (DAT_00a3c8e0.elements[i] == texture) {
            DAT_00a3c8e0.elements[i] = DAT_00a3c8e0.elements[DAT_00a3c8e0.count - 1];
            array_set_size(&DAT_00a3c8e0, DAT_00a3c8e0.count - 1);
            break;
        }
    }
}

// The same where the size is changed out of line
__forceinline void forget_sized(TextureImage *texture)
{
    for (int i = DAT_00a3c8e0.count - 1; i >= 0; i--) {
        if (DAT_00a3c8e0.elements[i] == texture) {
            DAT_00a3c8e0.elements[i] = DAT_00a3c8e0.elements[DAT_00a3c8e0.count - 1];
            DAT_00a3c8e0.FUN_006c5cd0(DAT_00a3c8e0.count - 1, -1, 1);
            break;
        }
    }
}

__forceinline void let_go(TextureImage *texture)
{
    if (texture->field_58 >= 1) {
        unload(texture);
        forget(texture);
    }
}

void Type_0061b340::destruct()
{
    let_go();
}

__forceinline void destroy(TextureImage *texture)
{
    if (texture->field_58 >= 1) {
        unload(texture);
        forget_sized(texture);
    }
    texture->field_60.let_go();
    texture->field_5c.let_go();
    if (texture->field_2c)
        deallocate(texture->field_2c);
}

// MFC's for the images' array
inline void construct_elements(TextureImage *elements, int count)
{
    memset(elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}

inline void destruct_elements(TextureImage *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

inline void set_size(Class_0073ae50 *images, int count)
{
    array_set_size(images, count);
}

TextureImage *TextureImage::construct()
{
    field_2c = 0;
    field_5c.field_0 = 0;
    field_60.field_0 = 0;
    field_58 = 0;
    field_84 = 0;
    field_0 = 0;
    return this;
}

void TextureImage::destruct()
{
    destroy(this);
}

TextureImage *TextureImage::deleting_destructor(unsigned flags)
{
    destroy(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" void __stdcall FUN_00619b00(Class_0073ae50 *images, int count, int width, int height,
                                       DWORD flags)
{
    set_size(images, count);
    for (unsigned i = 0; i < (unsigned)count; i++) {
        images->elements[i].field_8 = 0x8888;
        images->elements[i].field_c = width;
        images->elements[i].field_10 = height;
        images->elements[i].field_4 = flags;
        images->elements[i].field_28 = width * height;
        images->elements[i].field_14 = 1;
        images->elements[i].field_84 = 0;
        images->elements[i].field_0 = 0;
        DWORD *pixels = (DWORD *)allocate_cleared(width * height * sizeof(DWORD));
        DWORD *&slot = images->elements[i].field_2c;
        if (slot)
            deallocate(slot);
        slot = pixels;
        images->elements[i].field_54 = 0;
    }
}

void TextureImage::FUN_0061a5b0(unsigned detail)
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
    if (field_0 != g_frame_number) {
        DAT_009dcfc0 += field_10 * field_c;
        field_50 = detail;
    } else if (detail > field_50) {
        field_50 = detail;
    }
    field_0 = g_frame_number;
}

// Orders the images held for qsort: the ones drawn last first (a frame
// either way is the same), then the ones uploaded at least of what was
// asked. The last one is the
// first to go.
extern "C" int __cdecl FUN_0061a640(const void *a, const void *b)
{
    const TextureImage *first = *(TextureImage *const *)a;
    const TextureImage *second = *(TextureImage *const *)b;
    int later = (second->field_0 - first->field_0) & ~1;
    if (later)
        return later;
    return second->field_54 - second->field_58 - first->field_54 + first->field_58;
}

__forceinline void hold(TextureImage *texture)
{
    int index = DAT_00a3c8e0.count;
    if (index >= DAT_00a3c8e0.count)
        DAT_00a3c8e0.FUN_006c5cd0(index + 1, -1, 1);
    DAT_00a3c8e0.elements[index] = texture;
}

void TextureImage::FUN_0061a670(unsigned detail)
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
            qsort(DAT_00a3c8e0.elements, DAT_00a3c8e0.count, sizeof *DAT_00a3c8e0.elements,
                  FUN_0061a640);
            sorted = 1;
        }
        if (DAT_00a3c8e0.elements[DAT_00a3c8e0.count - 1]->field_0 == g_frame_number && DAT_00a3c8fc)
            print_console("Reload %d\n", g_frame_number);
        TextureImage *last = DAT_00a3c8e0.elements[DAT_00a3c8e0.count - 1];
        let_go(last);
    }
}

extern "C" void __stdcall FUN_0061a960(TextureImage *texture)
{
    forget(texture);
}

void TextureImage::FUN_0061aaf0()
{
    let_go(this);
}

void TextureImage::FUN_0061ac90(DWORD color)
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

void Texture::FUN_005ed3a0()
{
    for (int i = 0; i < texture_images.count; i++)
        texture_images.elements[i].FUN_0061aaf0();
}
