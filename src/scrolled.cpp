// A window drawn from its image, whose text can be longer than its place
// (src/textscroll.cpp moves it). Only in Lost Souls.
#include <windows.h>
#include "looks.h"
#include "renderer.h"

// A window's image, and one of its lines
__forceinline const WindowLook *image(const Window *window)
{
    return window->images.elements[0];
}

__forceinline ScreenPicture *character(const WindowLook *image, int line, int index)
{
    return image->characters.elements[image->glyphs.elements[line].elements[index]];
}

#ifdef PORT
extern int moon_frames_between;         // the frames that only show one again
#endif

void Window::LS_0063bc80(int how)
{
    int i;
    if (field_3c)
#ifdef PORT
        LS_0067db50(g_frame_number - moon_frames_between, field_4c);
#else
        LS_0067db50(g_frame_number, field_4c);
#endif
    g_dither(1);
    for (i = 0; i < image(this)->field_c.count; i++)
        image(this)->field_c.elements[i]->LS_0066ee90(how);
    for (i = 0; i < image(this)->field_44.count; i++)
        image(this)->field_44.elements[i]->LS_0066ee90(how);
    __try {
        g_dither(0);
        if (field_34) {
            if (field_38)
                find_shown_lines();
            int below = 0;
            for (int line = field_40; line < field_44 && !below; line++)
                for (int i = 0; i < image(this)->glyphs.elements[line].count; i++)
                    if (!character(image(this), line, i)->LS_0066f130(text_scroll, how)) {
                        ScreenPicture *next = LS_0063be90(line, i);
                        if (next)
                            scroll_down_to(next);
                        field_38 = 1;
                        below = 1;
                        break;
                    }
        } else {
            for (int i = 0; i < image(this)->characters.count; i++)
                image(this)->characters.elements[i]->LS_0066ee90(how);
        }
    } __except (1) {
    }
    if (image(this)->field_58)
        image(this)->field_58->LS_0066ee90(how);
    g_dither(1);
}

void Window::LS_0063be50(int how)
{
    int i = 0;
    Window *child;
    while ((child = FUN_005463a0(i)) != 0) {
        child->FUN_00667640(how & ~2);
        i++;
    }
}

ScreenPicture *Window::LS_0063be90(int line, int index)
{
    const WindowLook *shown = image(this);
    index++;
    for (; line < shown->glyphs.count; line++) {
        if (index < shown->glyphs.elements[line].count)
            return character(shown, line, index);
        index = 0;
    }
    return 0;
}

int Window::scroll_down_to(ScreenPicture *character)
{
    RECT place = inner_place();
    if ((DWORD)place.bottom < (DWORD)(text_scroll + character->screen_rect.bottom)) {
        text_scroll = place.bottom - character->screen_rect.bottom;
        LS_00404440();
    }
    return (DWORD)place.bottom < (DWORD)(text_scroll + character->screen_rect.bottom);
}

// How much of a texture's part is cut off with this much of its place
__forceinline float cut(const ScreenPicture *character, int off)
{
    float part = (float)off / (character->screen_rect.bottom - character->screen_rect.top);
    if (part != 0.0f && part < 1.0f)
        return (character->texture_part[3] - character->texture_part[2]) * part;
    return 0;
}

void Window::find_shown_lines()
{
    WindowLook *shown = images.elements[0];
    if (!shown->glyphs.count)
        return;
    RECT place = inner_place();
    field_40 = 0;
    field_44 = shown->glyphs.count;
    for (int line = 0; line < shown->glyphs.count; line++) {
        if (shown->glyphs.elements[line].count) {
            if (character(shown, line, 0)->screen_rect.bottom + text_scroll >= place.top) {
                for (int i = 0; i < shown->glyphs.elements[line].count; i++) {
                    ScreenPicture *whole = character(shown, line, i);
                    whole->field_54 = whole->screen_rect.top;
                    whole->field_58 = whole->screen_rect.bottom;
                    whole->field_28 = whole->field_2c = 0;
                }
            } else
                field_40 = line + 1;
            if (character(shown, line, 0)->screen_rect.bottom + text_scroll > place.bottom) {
                field_44 = line + 1;
                break;
            }
        }
    }
    for (; field_40 < shown->glyphs.count; field_40++)
        if (shown->glyphs.elements[field_40].count)
            break;
    if (field_40 < shown->glyphs.count) {
        int i;
        for (i = 0; i < shown->glyphs.elements[field_40].count; i++) {
            ScreenPicture *first = character(shown, field_40, i);
            int top = first->screen_rect.top;
            first->field_54 = place.top > top + text_scroll ? place.top - text_scroll : top;
            first->field_28 = cut(first, first->field_54 - top);
            first->field_2c = 0;
            first->field_58 = first->screen_rect.bottom;
        }
        if (field_44 >= 0 && field_44 <= shown->glyphs.count)
            for (i = 0; i < shown->glyphs.elements[field_44 - 1].count; i++) {
                ScreenPicture *last = character(shown, field_44 - 1, i);
                int bottom = last->screen_rect.bottom;
                last->field_58 = place.bottom < bottom + text_scroll ? place.bottom - text_scroll : bottom;
                last->field_2c = cut(last, bottom - last->field_58);
            }
    }
    field_38 = 0;
}
