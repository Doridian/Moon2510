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
extern "C" int g_takes_no_images;       // 1: no image is taken for what's drawn
extern "C" int DAT_00750ddc;            // whether there are any textures
extern "C" const char g_graph_texture_reload_objects_name[];  // the commands' names
extern "C" const char g_graph_texture_reload_all_name[];
extern "C" const char DAT_00750e1c[];   // a made-up name's form
extern "C" const char DAT_00750e24[];   // the texture for the ones that aren't there
extern "C" const char g_teren_name[];   // the terrain's names start so
extern "C" const char DAT_00750b30[];   // the banner's name
extern "C" int __stdcall FUN_00619e40(TextureImageArray *images, const char *name, int *sides,
                                      int *second_count,
                                      int *first_count);

class Class_0073ae30 { public: static const Vftable vftable; };     // the sorted array's base

// --- the parts let go of -----------------------------------------------------

static __forceinline void destruct_images(TextureImageArray *images)
{
    set_vftable(images, &TextureImageArray::vftable);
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

void TextureImageArray::destruct()
{
    destruct_images(this);
}

TextureImageArray *TextureImageArray::deleting_destructor(unsigned flags)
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
    texture_name.release();
    texture_name.buffer = 0;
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

int TextureTable::find_name(const char *name)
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
        if (comes_before(&elements[middle], texture))
            low = middle + 1;
        else
            high = middle;
    }
    int size = count;
    if (low >= size)
        array_set_size(this, low + 1);
    else {
        set_size(size + 1, -1, 1);
        move_bytes(&elements[low + 1], &elements[low], (size - low) * sizeof *elements);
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
        set_size(index + 1, -1, 1);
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
    g_texture_table.comes_before = FUN_005edb30;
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
    writers = 0;
    set_vftable(&texture_images, &TextureImageArray::vftable);
    texture_images.elements = 0;
    texture_images.count = texture_images.room = texture_images.grow_by = 0;
    set_vftable(&field_30, &Class_0073ae60::vftable);
    field_30.elements = 0;
    field_30.count = field_30.room = field_30.grow_by = 0;
    field_54 = 0;
    field_58 = 0;
    texture_name.buffer = 0;
    texture_name.init();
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

extern "C" Texture *__stdcall make_texture(int width, int height, int count, unsigned flags,
                                           const char *name)
{
    Texture *texture = new_texture();
    make_images(&texture->texture_images, count, width, height, flags == 0x80 ? 0x20 : 0);
    if (!name) {
        char made[20];
        sprintf(made, DAT_00750e1c, DAT_009dc3cc++);
        texture->texture_name.assign(made);
    } else
        texture->texture_name.assign(name);
    texture->texture_flags = flags | 1;
    texture->set_image_counts(count, 0, 0);
    g_texture_table.add(texture);
    return texture;
}

extern "C" Texture *__stdcall find_texture(const char *name)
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
        return find_texture(DAT_00750e24);
    }
    texture->set_image_counts(a, b, c);
    texture->texture_name.assign(name);
    texture->find_flags();
    g_texture_table.add(texture);
    return texture;
}

void Texture::use(int number, unsigned detail)
{
    if (g_takes_no_images)
        return;
    if (texture_images.count && DAT_00750ddc)
        texture_images.elements[image((unsigned)number)].take(detail);
    else
        g_set_textured(0);
}

void Texture::find_flags()
{
    texture_flags = 2;
    if (texture_images.count > 0) {
        TextureImage *first = texture_images.elements;
        texture_flags = 1;
        if (first->image_flags & 0x10)
            texture_flags = 0x81;
        if (first->image_flags & 0x60)
            texture_flags |= 0x80;
        if (first->image_flags & 0x400)
            texture_flags |= 0x40;
        if (first->image_flags & 0x200)
            texture_flags |= 8;
        if (first->image_flags & 0x100)
            texture_flags |= 0x20;
    }
}

void Texture::set_image_counts(unsigned third_count, unsigned second_count, unsigned first_count)
{
    BYTE shift = 0;
    unsigned bit = 1;
    third_mask = second_mask = first_mask = 0;
    first_shift = 0;
    field_1b = 4;
    while (first_count > 1) {
        first_mask |= bit;
        bit += bit;
        first_count >>= 1;
        shift++;
        field_1b--;
    }
    third_shift = shift;
    bit = 1;
    while (third_count > 1) {
        third_mask |= bit;
        if (third_count > 2 && third_count & 1)
            third_count++;
        third_count >>= 1;
        bit += bit;
        shift++;
    }
    second_shift = shift;
    bit = 1;
    while (second_count > 1) {
        second_mask |= bit;
        bit += bit;
        second_count >>= 1;
    }
}

// --- read again --------------------------------------------------------------

static __forceinline void unload(Texture *texture)
{
    for (int i = 0; i < texture->texture_images.count; i++)
        texture->texture_images.elements[i].forget_upload();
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
    g_texture_table.elements[index]->set_image_counts(a, b, c);
    g_texture_table.elements[index]->find_flags();
    return 1;
}

extern "C" int __stdcall graph_texture_reload_all_command()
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

extern "C" int __stdcall graph_texture_reload_objects_command()
{
    for (int i = 0; i < g_texture_table.count; i++) {
        unload(g_texture_table.elements[i]);
        const char *name = g_texture_table.elements[i]->name();
        if (!is_made(name) && _strnicmp(name, g_teren_name, 5) != 0
            && _stricmp(name, DAT_00750b30) != 0)
            if (!read_again(i))
                return 0;
    }
    return 1;
}

extern "C" void FUN_005ec8b0()
{
    DAT_009dc398 = Command().add_int_function(g_graph_texture_reload_all_name,
                                              graph_texture_reload_all_command)->add()
                   && Command().add_int_function(g_graph_texture_reload_objects_name,
                                                 graph_texture_reload_objects_command)->add();
}
