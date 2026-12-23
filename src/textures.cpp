// The textures, kept by their names: DAT_009dc3a0 has them all, sorted, each
// let go of with its last reference.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "renderer.h"
#include "widgets.h"
#include "found.h"
#include "console.h"
#include "texturetable.h"
#include "serial.h"

#pragma inline_depth(255)

extern "C" BYTE DAT_009dc39d;           // bit 0 once they're let go of
extern "C" int DAT_009dc398;            // whether the commands below were added
extern "C" int DAT_009dc3cc;            // the number of the next name made up
extern "C" int DAT_009dc3d0;            // 1: no image is taken for what's drawn
extern "C" int DAT_00750ddc;            // whether there are any textures
extern "C" const char DAT_00750de0[];   // the commands' names
extern "C" const char DAT_00750e00[];
extern "C" const char DAT_00750e1c[];   // a made-up name's form
extern "C" const char DAT_00750e24[];   // the texture for the ones that aren't there
extern "C" const char DAT_00750e3c[];   // the terrain's names start so
extern "C" const char DAT_00750b30[];   // the banner's name
extern "C" int __stdcall FUN_00619e40(Class_0073ae50 *images, const char *name, int *sides, int *b,
                                      int *c);

class Class_0073ae30 { public: static const Vftable vftable; };     // the sorted array's base

// --- the parts let go of -----------------------------------------------------

static __forceinline void destruct_images(Class_0073ae50 *images)
{
    set_vftable(images, &Class_0073ae50::vftable);
    if (images->field_4) {
        Type_0061a5b0 *image = images->field_4;
        for (int count = images->field_8; count; count--, image++)
            image->FUN_00619a60();
        FUN_0071e2bc(images->field_4);
        images->field_4 = 0;
    }
    set_vftable(images, &Class_0072b394::vftable);
}

void Type_0073ae60::Block::FUN_0061b330()
{
    if (field_0)
        FUN_0071e2bc(field_0);
}

void Class_0073ae50::FUN_005edb60()
{
    destruct_images(this);
}

Class_0073ae50 *Class_0073ae50::FUN_005edbb0(unsigned flags)
{
    destruct_images(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073ae60 *Class_0073ae60::FUN_005edc20(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_4) {
        Type_0073ae60 *element = field_4;
        for (int count = field_8; count; count--, element++) {
            destruct_images(&element->field_10);
            if (element->field_c.field_0)
                FUN_0071e2bc(element->field_c.field_0);
        }
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073ae70 *Class_0073ae70::FUN_005eca20(unsigned flags)
{
    set_vftable(this, &vftable);
    field_5c.release();
    field_5c.field_0 = 0;
    set_vftable(&field_30, &Class_0073ae60::vftable);
    if (field_30.field_4) {
        Type_0073ae60 *element = field_30.field_4;
        for (int count = field_30.field_8; count; count--, element++) {
            element->field_10.FUN_005edb60();
            element->field_c.FUN_0061b330();
        }
        FUN_0071e2bc(field_30.field_4);
        field_30.field_4 = 0;
    }
    set_vftable(&field_30, &Class_0072b394::vftable);
    destruct_images(&field_1c);
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- all of them -------------------------------------------------------------

// Whether a texture's name comes before another's
extern "C" int __stdcall FUN_005edb30(Class_0073ae70 **element, Class_0073ae70 *texture)
{
    return _stricmp((*element)->name(), texture->name()) < 0;
}

int Class_0073ae20::FUN_005ec990(const char *name)
{
    return find(name);
}

// One put in its place
__forceinline void Class_0073ae20::add(Class_0073ae70 *texture)
{
    int low = 0;
    int high = field_8;
    while (low < high) {
        int middle = (high + low) / 2;
        if (field_14(&field_4[middle], texture))
            low = middle + 1;
        else
            high = middle;
    }
    int size = field_8;
    if (low >= size)
        array_set_size(this, low + 1);
    else {
        FUN_00496090(size + 1, -1, 1);
        FUN_0071eb10(&field_4[low + 1], &field_4[low], (size - low) * sizeof *field_4);
        field_4[low] = 0;
    }
    field_4[low] = texture;
}

// Read from a stream, as the template has it: nothing calls it, and the
// elements are what the stream is
int Class_0073ae20::FUN_005eda90(int stream)
{
    Class_0073d078 *from = (Class_0073d078 *)(size_t)stream;
    int count = 0;
    int grow = 0;
    read_value(from, count);
    read_value(from, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_c = 0;
    field_8 = 0;
    for (int i = 0; i < count; i++) {
        int index = field_8;
        FUN_00496090(index + 1, -1, 1);
        field_4[index] = (Class_0073ae70 *)from;
    }
    return 1;
}

Class_0073ae20 *Class_0073ae20::FUN_005ec6e0(unsigned flags)
{
    set_vftable(this, &Class_0073ae30::vftable);
    if (field_4) {
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

extern "C" void __cdecl FUN_005ec690()
{
    if (DAT_009dc39d & 1)
        return;
    DAT_009dc39d |= 1;
    set_vftable(&DAT_009dc3a0, &Class_0073ae30::vftable);
    if (DAT_009dc3a0.field_4) {
        FUN_0071e2bc(DAT_009dc3a0.field_4);
        DAT_009dc3a0.field_4 = 0;
    }
    set_vftable(&DAT_009dc3a0, &Class_0072b394::vftable);
}

extern "C" void FUN_005ec650()
{
    DAT_009dc3a0.field_4 = 0;
    DAT_009dc3a0.field_8 = DAT_009dc3a0.field_c = DAT_009dc3a0.field_10 = 0;
    DAT_009dc3a0.field_14 = FUN_005edb30;
    set_vftable(&DAT_009dc3a0, &Class_0073ae20::vftable);
    atexit(FUN_005ec690);
}

// --- one ---------------------------------------------------------------------

int Class_0073ae70::FUN_005ed2c0()
{
    return give_up(this);
}

__forceinline void Class_0073ae70::construct()
{
    set_vftable(this, &Class_0072b394::vftable);
    field_8 = 0;
    set_vftable(&field_1c, &Class_0073ae50::vftable);
    field_1c.field_4 = 0;
    field_1c.field_8 = field_1c.field_c = field_1c.field_10 = 0;
    set_vftable(&field_30, &Class_0073ae60::vftable);
    field_30.field_4 = 0;
    field_30.field_8 = field_30.field_c = field_30.field_10 = 0;
    field_54 = 0;
    field_58 = 0;
    field_5c.field_0 = 0;
    field_5c.init();
    set_vftable(this, &vftable);
    field_4 = 1;
}

static __forceinline Class_0073ae70 *new_texture()
{
    Class_0073ae70 *texture = (Class_0073ae70 *)FUN_006f32e0(sizeof(Class_0073ae70));
    if (texture)
        texture->construct();
    return texture;
}

extern "C" Class_0073ae70 *__stdcall FUN_005ecb00(int width, int height, int count, unsigned flags,
                                                  const char *name)
{
    Class_0073ae70 *texture = new_texture();
    FUN_00619b00(&texture->field_1c, count, width, height, flags == 0x80 ? 0x20 : 0);
    if (!name) {
        char made[20];
        sprintf(made, DAT_00750e1c, DAT_009dc3cc++);
        texture->field_5c.assign(made);
    } else
        texture->field_5c.assign(name);
    texture->field_44 = flags | 1;
    texture->FUN_005ed670(count, 0, 0);
    DAT_009dc3a0.add(texture);
    return texture;
}

extern "C" Class_0073ae70 *__stdcall FUN_005ece90(const char *name)
{
    if (name) {
        int index = DAT_009dc3a0.find(name);
        if (index >= 0) {
            DAT_009dc3a0.field_4[index]->field_4++;
            return DAT_009dc3a0.field_4[index];
        }
    }
    Class_0073ae70 *texture = new_texture();
    int a = 0;
    int b = 0;
    int c = 0;
    if (!FUN_00619e40(&texture->field_1c, name, &a, &b, &c)) {
        if (texture)
            texture->FUN_005eca20(1);
        return FUN_005ece90(DAT_00750e24);
    }
    texture->FUN_005ed670(a, b, c);
    texture->field_5c.assign(name);
    texture->FUN_005ed3d0();
    DAT_009dc3a0.add(texture);
    return texture;
}

void Class_0073ae70::FUN_005ed240(int number, unsigned detail)
{
    if (DAT_009dc3d0)
        return;
    if (field_1c.field_8 && DAT_00750ddc)
        field_1c.field_4[image((unsigned)number)].FUN_0061a5b0(detail);
    else
        DAT_009dd130(0);
}

void Class_0073ae70::FUN_005ed3d0()
{
    field_44 = 2;
    if (field_1c.field_8 > 0) {
        Type_0061a5b0 *first = field_1c.field_4;
        field_44 = 1;
        if (first->field_4 & 0x10)
            field_44 = 0x81;
        if (first->field_4 & 0x60)
            field_44 |= 0x80;
        if (first->field_4 & 0x400)
            field_44 |= 0x40;
        if (first->field_4 & 0x200)
            field_44 |= 8;
        if (first->field_4 & 0x100)
            field_44 |= 0x20;
    }
}

void Class_0073ae70::FUN_005ed670(unsigned a, unsigned b, unsigned c)
{
    BYTE shift = 0;
    unsigned bit = 1;
    field_c = field_10 = field_14 = 0;
    field_1a = 0;
    field_1b = 4;
    while (c > 1) {
        field_14 |= bit;
        bit += bit;
        c >>= 1;
        shift++;
        field_1b--;
    }
    field_18 = shift;
    bit = 1;
    while (a > 1) {
        field_c |= bit;
        if (a > 2 && a & 1)
            a++;
        a >>= 1;
        bit += bit;
        shift++;
    }
    field_19 = shift;
    bit = 1;
    while (b > 1) {
        field_10 |= bit;
        bit += bit;
        b >>= 1;
    }
}

// --- read again --------------------------------------------------------------

static __forceinline void unload(Class_0073ae70 *texture)
{
    for (int i = 0; i < texture->field_1c.field_8; i++)
        texture->field_1c.field_4[i].FUN_0061aaf0();
}

// Whether a texture was drawn by the game: its name starts and ends so
static __forceinline int is_made(const char *name)
{
    return name[0] == '#' && name[strlen(name) - 1] == '#';
}

static __forceinline int read_again(int index)
{
    int a, b, c;
    if (!FUN_00619e40(&DAT_009dc3a0.field_4[index]->field_1c,
                      DAT_009dc3a0.field_4[index]->name(), &a, &b, &c))
        return 0;
    DAT_009dc3a0.field_4[index]->FUN_005ed670(a, b, c);
    DAT_009dc3a0.field_4[index]->FUN_005ed3d0();
    return 1;
}

extern "C" int __stdcall FUN_005ed440()
{
    for (int i = 0; i < DAT_009dc3a0.field_8; i++) {
        unload(DAT_009dc3a0.field_4[i]);
        const char *name = DAT_009dc3a0.field_4[i]->name();
        if (!is_made(name) && _stricmp(name, DAT_00750b30) != 0)
            if (!read_again(i))
                return 0;
    }
    return 1;
}

extern "C" int __stdcall FUN_005ed550()
{
    for (int i = 0; i < DAT_009dc3a0.field_8; i++) {
        unload(DAT_009dc3a0.field_4[i]);
        const char *name = DAT_009dc3a0.field_4[i]->name();
        if (!is_made(name) && _strnicmp(name, DAT_00750e3c, 5) != 0
            && _stricmp(name, DAT_00750b30) != 0)
            if (!read_again(i))
                return 0;
    }
    return 1;
}

extern "C" void FUN_005ec8b0()
{
    DAT_009dc398 = Command().FUN_006f0d00(DAT_00750e00, FUN_005ed440)->FUN_006f1480()
                   && Command().FUN_006f0d00(DAT_00750de0, FUN_005ed550)->FUN_006f1480();
}
