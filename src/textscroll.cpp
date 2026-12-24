// A window whose text scrolls by itself (its field_3c: 1 about to start, 2 on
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
void Window::FUN_00667640(int how)
{
    if (window_flags >> 7 & 1 || !images.count)
        return;
    LS_0063bc80(how);
    Window *child;
    for (int i = 0; (child = FUN_005463a0(i)) != 0; i++)
        child->FUN_00667640(how & ~2);
}

void Window::LS_0067a900()
{
    int bottom = 0x80000000;
    if (last_bottom(images.elements[0], bottom))
        text_scroll = inner_place().top - bottom;
}

void Window::LS_0067a980()
{
    int top = 0x7fffffff;
    if (first_top(images.elements[0], top))
        text_scroll = inner_place().bottom - top;
}

void Window::LS_0067db50(DWORD now, int from)
{
    if (field_3c == 1) {
        switch (from) {
        case 0: {
            int top = 0x7fffffff;
            if (first_top(images.elements[0], top))
                text_scroll = inner_place().top - top;
            break;
        }
        case 1:
            LS_0067a900();
            break;
        case 2: {
            int bottom = 0x80000000;
            if (last_bottom(images.elements[0], bottom))
                text_scroll = inner_place().bottom - bottom;
            break;
        }
        case 3:
            LS_0067a980();
            break;
        }
        field_3c = 2;
        field_50 = now;
    }
    int before = text_scroll;
    field_54(now - field_50, &text_scroll);
    field_38 = field_38 || before != text_scroll;
}
