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
extern int moon_numbers_between;        // how many of them were frames that aren't counted
#endif

void Window::draw_images(int how)
{
    int i;
    if (scrolling_state)
#ifdef PORT
        advance_scrolling(g_frame_number - moon_numbers_between, scroll_start);
#else
        advance_scrolling(g_frame_number, scroll_start);
#endif
    g_dither(1);
    for (i = 0; i < image(this)->pieces.count; i++)
        image(this)->pieces.elements[i]->draw(how);
    for (i = 0; i < image(this)->selection_pictures.count; i++)
        image(this)->selection_pictures.elements[i]->draw(how);
    __try {
        g_dither(0);
        if (text_scrolls) {
            if (lines_changed)
                find_shown_lines();
            int below = 0;
            for (int line = first_shown_line; line < end_shown_line && !below; line++)
                for (int i = 0; i < image(this)->glyphs.elements[line].count; i++)
                    if (!character(image(this), line, i)->draw_scrolled(text_scroll, how)) {
                        ScreenPicture *next = character_after(line, i);
                        if (next)
                            scroll_down_to(next);
                        lines_changed = 1;
                        below = 1;
                        break;
                    }
        } else {
            for (int i = 0; i < image(this)->characters.count; i++)
                image(this)->characters.elements[i]->draw(how);
        }
    } __except (1) {
    }
    if (image(this)->caret)
        image(this)->caret->draw(how);
    g_dither(1);
}

void Window::draw_children(int how)
{
    int i = 0;
    Window *child;
    while ((child = child_window(i)) != 0) {
        child->draw_window(how & ~2);
        i++;
    }
}

ScreenPicture *Window::character_after(int line, int index)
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
        text_scrolled();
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
    first_shown_line = 0;
    end_shown_line = shown->glyphs.count;
    for (int line = 0; line < shown->glyphs.count; line++) {
        if (shown->glyphs.elements[line].count) {
            if (character(shown, line, 0)->screen_rect.bottom + text_scroll >= place.top) {
                for (int i = 0; i < shown->glyphs.elements[line].count; i++) {
                    ScreenPicture *whole = character(shown, line, i);
                    whole->drawn_top = whole->screen_rect.top;
                    whole->drawn_bottom = whole->screen_rect.bottom;
                    whole->cut_top = whole->cut_bottom = 0;
                }
            } else
                first_shown_line = line + 1;
            if (character(shown, line, 0)->screen_rect.bottom + text_scroll > place.bottom) {
                end_shown_line = line + 1;
                break;
            }
        }
    }
    for (; first_shown_line < shown->glyphs.count; first_shown_line++)
        if (shown->glyphs.elements[first_shown_line].count)
            break;
    if (first_shown_line < shown->glyphs.count) {
        int i;
        for (i = 0; i < shown->glyphs.elements[first_shown_line].count; i++) {
            ScreenPicture *first = character(shown, first_shown_line, i);
            int top = first->screen_rect.top;
            first->drawn_top = place.top > top + text_scroll ? place.top - text_scroll : top;
            first->cut_top = cut(first, first->drawn_top - top);
            first->cut_bottom = 0;
            first->drawn_bottom = first->screen_rect.bottom;
        }
        if (end_shown_line >= 0 && end_shown_line <= shown->glyphs.count)
            for (i = 0; i < shown->glyphs.elements[end_shown_line - 1].count; i++) {
                ScreenPicture *last = character(shown, end_shown_line - 1, i);
                int bottom = last->screen_rect.bottom;
                last->drawn_bottom = place.bottom < bottom + text_scroll ? place.bottom
                    - text_scroll : bottom;
                last->cut_bottom = cut(last, bottom - last->drawn_bottom);
            }
    }
    lines_changed = 0;
}
