// The textures' images: made, given to the renderer and let go of. The
// renderer holds the ones uploaded in g_held_images; when one more doesn't
// fit, those drawn longest ago go.
#include <windows.h>

#include <stdlib.h>

#include "array.h"
#include "renderer.h"
#include "screen.h"

extern "C" int g_textures_on;           // Graph.Textures
extern "C" int g_drawn_image_pixels;    // the pixels of the images drawn this frame
extern "C" int moon_larger_has_come(const TextureImage *image);     // port/render/larger.h
extern "C" int g_shows_reloading;       // Graph.ShowReloading: say on the console when one drawn
                                        // this frame has to go

// Out of the backend's memory, whichever of its two kinds it's of
inline void unload(TextureImage *texture)
{
    if (texture->is_small)
        g_release_small_texture(texture);
    else
        g_release_texture(texture);
}


// Taken out of them: the last one takes its place
inline void forget(TextureImage *texture)
{
    for (int i = g_held_images.count - 1; i >= 0; i--) {
        if (g_held_images.elements[i] == texture) {
            g_held_images.elements[i] = g_held_images.elements[g_held_images.count - 1];
            array_set_size(&g_held_images, g_held_images.count - 1);
            break;
        }
    }
}

// The same where the size is changed out of line
inline void forget_sized(TextureImage *texture)
{
    for (int i = g_held_images.count - 1; i >= 0; i--) {
        if (g_held_images.elements[i] == texture) {
            g_held_images.elements[i] = g_held_images.elements[g_held_images.count - 1];
            g_held_images.set_size_called(g_held_images.count - 1, -1, 1);
            break;
        }
    }
}

inline void let_go(TextureImage *texture)
{
    if (texture->uploaded_detail >= 1) {
        unload(texture);
        forget(texture);
    }
}

void HeldComObject::destruct()
{
    let_go();
}

inline void destroy(TextureImage *texture)
{
    if (texture->uploaded_detail >= 1) {
        unload(texture);
        forget_sized(texture);
    }
    texture->direct3d_texture.let_go();
    texture->direct3d_surface.let_go();
    if (texture->pixels)
        deallocate(texture->pixels);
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

inline void set_size(TextureImageArray *images, int count)
{
    array_set_size(images, count);
}

TextureImage *TextureImage::construct()
{
    pixels = 0;
    direct3d_surface.object = 0;
    direct3d_texture.object = 0;
    uploaded_detail = 0;
    is_small = 0;
    last_frame = 0;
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

extern "C" void make_images(TextureImageArray *images, int count, int width, int height,
                            DWORD flags)
{
    set_size(images, count);
    for (unsigned i = 0; i < (unsigned)count; i++) {
        images->elements[i].file_format = 0x8888;
        images->elements[i].width = width;
        images->elements[i].height = height;
        images->elements[i].image_flags = flags;
        images->elements[i].pixel_count = width * height;
        images->elements[i].level_count = 1;
        images->elements[i].is_small = 0;
        images->elements[i].last_frame = 0;
        DWORD *pixels = (DWORD *)allocate_cleared(width * height * sizeof(DWORD));
        DWORD *&slot = images->elements[i].pixels;
        if (slot)
            deallocate(slot);
        slot = pixels;
        images->elements[i].detail_to_upload = 0;
    }
}

void TextureImage::take(unsigned detail)
{
    if (!g_textures_on) {
        g_set_textured(0);
        return;
    }
    upload(detail);
    if (is_small)
        g_take_small_texture(this);
    else
        g_take_texture(this);
    if (last_frame != g_frame_number) {
        g_drawn_image_pixels += height * width;
        wanted_detail = detail;
    } else if (detail > wanted_detail) {
        wanted_detail = detail;
    }
    last_frame = g_frame_number;
}

// Orders the images held for qsort: the ones drawn last first (a frame
// either way is the same), then the ones uploaded at least of what was
// asked. The last one is the
// first to go.
extern "C" int compare_held_images(const void *one, const void *other)
{
    const TextureImage *first = *(TextureImage *const *)one;
    const TextureImage *second = *(TextureImage *const *)other;
    int later = (second->last_frame - first->last_frame) & ~1;
    if (later)
        return later;
    return second->detail_to_upload - second->uploaded_detail - first->detail_to_upload
        + first->uploaded_detail;
}

inline void hold(TextureImage *texture)
{
    int index = g_held_images.count;
    if (index >= g_held_images.count)
        g_held_images.set_size_called(index + 1, -1, 1);
    g_held_images.elements[index] = texture;
}

void TextureImage::upload(unsigned detail)
{
    if (uploaded_detail >= detail && !moon_larger_has_come(this))
        return;
    int sorted = 0;
    for (;;) {
        if (uploaded_detail >= 1) {
            unload(this);
            forget_held_image(this);
        }
        if (is_small) {
            detail_to_upload = detail;
            wanted_detail = 0;
            if (g_upload_small_texture(this)) {
                hold(this);
                return;
            }
        } else {
            detail_to_upload = detail;
            wanted_detail = 0;
            if (g_upload_texture(this)) {
                hold(this);
                return;
            }
        }
        if (!sorted) {
            qsort(g_held_images.elements, g_held_images.count, sizeof *g_held_images.elements,
                  compare_held_images);
            sorted = 1;
        }
        if (g_held_images.elements[g_held_images.count - 1]->last_frame == g_frame_number
            && g_shows_reloading)
            print_console("Reload %d\n", g_frame_number);
        TextureImage *last = g_held_images.elements[g_held_images.count - 1];
        let_go(last);
    }
}

extern "C" void forget_held_image(TextureImage *texture)
{
    forget(texture);
}

void TextureImage::forget_upload()
{
    let_go(this);
}

void TextureImage::fill(DWORD color)
{
    DWORD *pixels = this->pixels;
    unsigned count = height * width;
    for (unsigned i = 0; i < count; i++)
        pixels[i] = color;
    let_go(this);
}

void TextureImageArray::set_size(int size, int step, int free)
{
    array_set_size_step(this, size, step, free);
}

void Texture::forget_uploads()
{
    for (int i = 0; i < texture_images.count; i++)
        texture_images.elements[i].forget_upload();
}
