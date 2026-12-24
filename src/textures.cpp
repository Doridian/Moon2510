// The textures, kept by their names: g_texture_table has them all, sorted, each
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
    if (images->elements) {
        TextureImage *image = images->elements;
        for (int count = images->count; count; count--, image++)
            image->destruct();
        deallocate(images->elements);
        images->elements = 0;
    }
    set_vftable(images, &ArrayRoot::vftable);
}

void Type_0061b330::destruct()
{
    if (field_0)
        deallocate(field_0);
}

void Class_0073ae50::destruct()
{
    destruct_images(this);
}

Class_0073ae50 *Class_0073ae50::deleting_destructor(unsigned flags)
{
    destruct_images(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073ae60 *Class_0073ae60::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (elements) {
        Type_0073ae60 *element = elements;
        for (int count = this->count; count; count--, element++) {
            destruct_images(&element->field_10);
            if (element->field_c.field_0)
                deallocate(element->field_c.field_0);
        }
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

Texture *Texture::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    field_5c.release();
    field_5c.buffer = 0;
    set_vftable(&field_30, &Class_0073ae60::vftable);
    if (field_30.elements) {
        Type_0073ae60 *element = field_30.elements;
        for (int count = field_30.count; count; count--, element++) {
            element->field_10.destruct();
            element->field_c.destruct();
        }
        deallocate(field_30.elements);
        field_30.elements = 0;
    }
    set_vftable(&field_30, &ArrayRoot::vftable);
    destruct_images(&texture_images);
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- all of them -------------------------------------------------------------

// Whether a texture's name comes before another's
extern "C" int __stdcall FUN_005edb30(Texture **element, Texture *texture)
{
    return _stricmp((*element)->name(), texture->name()) < 0;
}

int TextureTable::FUN_005ec990(const char *name)
{
    return find(name);
}

// One put in its place
__forceinline void TextureTable::add(Texture *texture)
{
    int low = 0;
    int high = count;
    while (low < high) {
        int middle = (high + low) / 2;
        if (field_14(&elements[middle], texture))
            low = middle + 1;
        else
            high = middle;
    }
    int size = count;
    if (low >= size)
        array_set_size(this, low + 1);
    else {
        FUN_00496090(size + 1, -1, 1);
        FUN_0071eb10(&elements[low + 1], &elements[low], (size - low) * sizeof *elements);
        elements[low] = 0;
    }
    elements[low] = texture;
}

// Read from a stream, as the template has it: nothing calls it, and the
// elements are what the stream is
int TextureTable::FUN_005eda90(int stream)
{
    Stream *from = (Stream *)(size_t)stream;
    int count = 0;
    int grow = 0;
    read_value(from, count);
    read_value(from, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        deallocate(elements);
        elements = 0;
    }
    room = 0;
    this->count = 0;
    for (int i = 0; i < count; i++) {
        int index = this->count;
        FUN_00496090(index + 1, -1, 1);
        elements[index] = (Texture *)from;
    }
    return 1;
}

TextureTable *TextureTable::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_0073ae30::vftable);
    if (elements) {
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" void __cdecl FUN_005ec690()
{
    if (DAT_009dc39d & 1)
        return;
    DAT_009dc39d |= 1;
    set_vftable(&g_texture_table, &Class_0073ae30::vftable);
    if (g_texture_table.elements) {
        deallocate(g_texture_table.elements);
        g_texture_table.elements = 0;
    }
    set_vftable(&g_texture_table, &ArrayRoot::vftable);
}

extern "C" void FUN_005ec650()
{
    g_texture_table.elements = 0;
    g_texture_table.count = g_texture_table.room = g_texture_table.grow_by = 0;
    g_texture_table.field_14 = FUN_005edb30;
    set_vftable(&g_texture_table, &TextureTable::vftable);
    atexit(FUN_005ec690);
}

// --- one ---------------------------------------------------------------------

int Texture::release_reference()
{
    return give_up(this);
}

__forceinline void Texture::construct()
{
    set_vftable(this, &ArrayRoot::vftable);
    field_8 = 0;
    set_vftable(&texture_images, &Class_0073ae50::vftable);
    texture_images.elements = 0;
    texture_images.count = texture_images.room = texture_images.grow_by = 0;
    set_vftable(&field_30, &Class_0073ae60::vftable);
    field_30.elements = 0;
    field_30.count = field_30.room = field_30.grow_by = 0;
    field_54 = 0;
    field_58 = 0;
    field_5c.buffer = 0;
    field_5c.init();
    set_vftable(this, &vftable);
    references = 1;
}

static __forceinline Texture *new_texture()
{
    Texture *texture = (Texture *)allocate_cleared(sizeof(Texture));
    if (texture)
        texture->construct();
    return texture;
}

extern "C" Texture *__stdcall FUN_005ecb00(int width, int height, int count, unsigned flags,
                                           const char *name)
{
    Texture *texture = new_texture();
    FUN_00619b00(&texture->texture_images, count, width, height, flags == 0x80 ? 0x20 : 0);
    if (!name) {
        char made[20];
        sprintf(made, DAT_00750e1c, DAT_009dc3cc++);
        texture->field_5c.assign(made);
    } else
        texture->field_5c.assign(name);
    texture->texture_flags = flags | 1;
    texture->FUN_005ed670(count, 0, 0);
    g_texture_table.add(texture);
    return texture;
}

extern "C" Texture *__stdcall FUN_005ece90(const char *name)
{
    if (name) {
        int index = g_texture_table.find(name);
        if (index >= 0) {
            g_texture_table.elements[index]->references++;
            return g_texture_table.elements[index];
        }
    }
    Texture *texture = new_texture();
    int a = 0;
    int b = 0;
    int c = 0;
    if (!FUN_00619e40(&texture->texture_images, name, &a, &b, &c)) {
        if (texture)
            texture->deleting_destructor(1);
        return FUN_005ece90(DAT_00750e24);
    }
    texture->FUN_005ed670(a, b, c);
    texture->field_5c.assign(name);
    texture->FUN_005ed3d0();
    g_texture_table.add(texture);
    return texture;
}

void Texture::use(int number, unsigned detail)
{
    if (DAT_009dc3d0)
        return;
    if (texture_images.count && DAT_00750ddc)
        texture_images.elements[image((unsigned)number)].FUN_0061a5b0(detail);
    else
        DAT_009dd130(0);
}

void Texture::FUN_005ed3d0()
{
    texture_flags = 2;
    if (texture_images.count > 0) {
        TextureImage *first = texture_images.elements;
        texture_flags = 1;
        if (first->field_4 & 0x10)
            texture_flags = 0x81;
        if (first->field_4 & 0x60)
            texture_flags |= 0x80;
        if (first->field_4 & 0x400)
            texture_flags |= 0x40;
        if (first->field_4 & 0x200)
            texture_flags |= 8;
        if (first->field_4 & 0x100)
            texture_flags |= 0x20;
    }
}

void Texture::FUN_005ed670(unsigned a, unsigned b, unsigned c)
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

static __forceinline void unload(Texture *texture)
{
    for (int i = 0; i < texture->texture_images.count; i++)
        texture->texture_images.elements[i].FUN_0061aaf0();
}

// Whether a texture was drawn by the game: its name starts and ends so
static __forceinline int is_made(const char *name)
{
    return name[0] == '#' && name[strlen(name) - 1] == '#';
}

static __forceinline int read_again(int index)
{
    int a, b, c;
    if (!FUN_00619e40(&g_texture_table.elements[index]->texture_images,
                      g_texture_table.elements[index]->name(), &a, &b, &c))
        return 0;
    g_texture_table.elements[index]->FUN_005ed670(a, b, c);
    g_texture_table.elements[index]->FUN_005ed3d0();
    return 1;
}

extern "C" int __stdcall FUN_005ed440()
{
    for (int i = 0; i < g_texture_table.count; i++) {
        unload(g_texture_table.elements[i]);
        const char *name = g_texture_table.elements[i]->name();
        if (!is_made(name) && _stricmp(name, DAT_00750b30) != 0)
            if (!read_again(i))
                return 0;
    }
    return 1;
}

extern "C" int __stdcall FUN_005ed550()
{
    for (int i = 0; i < g_texture_table.count; i++) {
        unload(g_texture_table.elements[i]);
        const char *name = g_texture_table.elements[i]->name();
        if (!is_made(name) && _strnicmp(name, DAT_00750e3c, 5) != 0
            && _stricmp(name, DAT_00750b30) != 0)
            if (!read_again(i))
                return 0;
    }
    return 1;
}

extern "C" void FUN_005ec8b0()
{
    DAT_009dc398 = Command().add_int_function(DAT_00750e00, FUN_005ed440)->add()
                   && Command().add_int_function(DAT_00750de0, FUN_005ed550)->add();
}
