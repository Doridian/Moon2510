// What the window library's parts share in Lost Souls: the looks and what they
// name let go of and read again, a window put below the others, a text's size.
#include <windows.h>
#include "index.h"
#include "globals.h"
#include "looks.h"
#include "renderer.h"

extern "C" int __stdcall read_looks_file(const char *file);  // the looks read

// Rooms that are kept and only grow: one for a text's characters, one more
extern "C" WCHAR *g_text_characters_room;
extern "C" int g_text_room_length;
extern "C" void *LSDAT_00a60184;
extern "C" int LSDAT_00a60188;

// The looks, the sounds, the textures and the fonts let go of
extern "C" void release_looks()
{
    g_look_array.set_size(0, -1, 1);
    g_look_sounds.set_size(0, -1, 1);
    g_look_textures.set_size(0, -1, 1);
    if (g_fonts.elements) {
        GameFont **fonts = g_fonts.elements;
        for (int i = g_fonts.count - 1; i >= 0; i--) {
            GameFont *font = fonts[i];
            if (font) {
                font->textures.destruct_textures();
                deallocate(font);
            }
        }
        deallocate(g_fonts.elements);
        g_fonts.elements = 0;
    }
    g_fonts.room = 0;
    g_fonts.count = 0;
}

// Another file of looks, if it is one (its value in the index): all windows
// closed, and what there was let go of
extern "C" int __stdcall open_looks_file(const char *file)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(file, &entry)) {
        entry.release();
        return 0;
    }
    int kind = entry.value;
    entry.release();
    if (kind != 0x1004449)
        return 0;
    for (int i = g_shown_windows.count - 1; i >= 0; i--)
        remove_shown_window(g_shown_windows.elements[i]);
    g_shown_windows.set_size_called(0, -1, 1);
    if (g_focus_window)
        g_focus_window->give_up();
    g_focus_window = 0;
    g_look_array.set_size(0, -1, 1);
    g_look_sounds.set_size(0, -1, 1);
    g_look_textures.set_size(0, -1, 1);
    g_fonts.set_size(0, -1, 1);
    if (LSDAT_00a60184) {
        deallocate(LSDAT_00a60184);
        LSDAT_00a60188 = 0;
    }
    LSDAT_00a60184 = 0;
    if (g_text_characters_room) {
        deallocate(g_text_characters_room);
        g_text_room_length = 0;
    }
    g_text_characters_room = 0;
    return read_looks_file(file);
}

// Room for this many characters
extern "C" WCHAR *__stdcall character_buffer(int length)
{
    if (length && length > g_text_room_length) {
        if (g_text_characters_room) {
            deallocate(g_text_characters_room);
            g_text_characters_room = 0;
        }
        g_text_characters_room = (WCHAR *)allocate_cleared(length * sizeof(WCHAR));
        g_text_room_length = length;
    }
    return g_text_characters_room;
}

// The size a text of bytes takes
extern "C" SIZE __stdcall measure_byte_text(const char *text, unsigned flags, GameFont *font,
                                            int width, int *at)
{
    ByteText bytes;
    bytes.make(text);
    WideText wide;
    bytes.to_wide(&wide);
    WideText held;
    held.copy(&wide);
    SIZE size = measure_text(held.buffer->text, flags, font, width, at);
    held.release();
    wide.destroy();
    bytes.release();
    return size;
}

// A window put below all the others
extern "C" void __stdcall put_window_lowest(Window *window)
{
    g_shown_windows.insert_at_inline(0, window);
    for (int i = g_shown_windows.count - 1; i > 0; i--)
        if (g_shown_windows.elements[i] == window)
            g_shown_windows.remove_at(i);
}

// The place in the screen's middle for something of this size
extern "C" RECT *__stdcall centred_on_screen(RECT *out, const SIZE *size, int)
{
    int width = size->cx;
    int left = ((int)g_screen_width_float - width) / 2;
    int height = size->cy;
    int top = ((int)g_screen_height_float - height) / 2;
    out->left = left;
    out->top = top;
    out->right = width + left;
    out->bottom = height + top;
    return out;
}

// Put in a place without a look: its images let go of
int Window::place_bare(const RECT *place)
{
    screen_place = *place;
    window_flags = 0x41;
    if (images.elements) {
        WindowLook **image = images.elements;
        for (int count = images.count; count; count--, image++)
            if (*image)
                (*image)->release_reference();
        deallocate(images.elements);
        images.elements = 0;
    }
    images.room = 0;
    images.count = 0;
    return 1;
}
