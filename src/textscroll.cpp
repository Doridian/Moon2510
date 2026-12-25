// A window whose text scrolls by itself (its scrolling_state: 1 about to start, 2 on
// its way), and a window drawn from its image. Only in Lost Souls.
#include <windows.h>
#include "looks.h"

// The top of the first line with any characters, as its image has them: the
// least of theirs; none: no line has any
static __forceinline int first_top(const WindowLook *image, int &top)
{
    int line = 0;
    for (; line < image->glyphs.count; line++)
        if (image->glyphs.elements[line].count)
            break;
    if (line == image->glyphs.count)
        return 0;
    const LineCharacters &characters = image->glyphs.elements[line];
    for (int i = 0; i < characters.count; i++)
        if (top > image->characters.elements[characters.elements[i]]->screen_rect.top)
            top = image->characters.elements[characters.elements[i]]->screen_rect.top;
    return 1;
}

// And the bottom of the last with any: the most of theirs
static __forceinline int last_bottom(const WindowLook *image, int &bottom)
{
    int line = image->glyphs.count - 1;
    for (; line >= 0; line--)
        if (image->glyphs.elements[line].count)
            break;
    if (line == -1)
        return 0;
    const LineCharacters &characters = image->glyphs.elements[line];
    for (int i = 0; i < characters.count; i++)
        if (bottom < image->characters.elements[characters.elements[i]]->screen_rect.bottom)
            bottom = image->characters.elements[characters.elements[i]]->screen_rect.bottom;
    return 1;
}

// Drawn from its image, unless it's hidden or has none, and its children
void Window::draw_window(int how)
{
    if (window_flags >> 7 & 1 || !images.count)
        return;
    draw_images(how);
    Window *child;
    for (int i = 0; (child = child_window(i)) != 0; i++)
        child->draw_window(how & ~2);
}

void Window::scroll_past_end()
{
    int bottom = 0x80000000;
    if (last_bottom(images.elements[0], bottom))
        text_scroll = inner_place().top - bottom;
}

void Window::scroll_before_start()
{
    int top = 0x7fffffff;
    if (first_top(images.elements[0], top))
        text_scroll = inner_place().bottom - top;
}

void Window::advance_scrolling(DWORD now, int from)
{
    if (scrolling_state == 1) {
        switch (from) {
        case 0: {
            int top = 0x7fffffff;
            if (first_top(images.elements[0], top))
                text_scroll = inner_place().top - top;
            break;
        }
        case 1:
            scroll_past_end();
            break;
        case 2: {
            int bottom = 0x80000000;
            if (last_bottom(images.elements[0], bottom))
                text_scroll = inner_place().bottom - bottom;
            break;
        }
        case 3:
            scroll_before_start();
            break;
        }
        scrolling_state = 2;
        scroll_start_moment = now;
    }
    int before = text_scroll;
    scroll_step(now - scroll_start_moment, &text_scroll);
    lines_changed = lines_changed || before != text_scroll;
}
