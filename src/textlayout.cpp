// A window's text made into its image: its lines (src/text.cpp breaks them),
// and in each its characters, the pictures and the marks between '<' and '>'
// (src/textlayout.h). Only in Lost Souls: the first game has less of it.
//
// The marks here, besides src/text.cpp's: "<r", "<g" and "<b", a number and
// ">" a part of the colour, "<0x" and eight digits the whole of it, "<*>" the
// font's own; "<l" how the characters blink; "<a", a letter, a number how long
// each waits for the one before it, and with a name what sounds then; "<t" the
// tabs; "<br>" and "<sh>" a paragraph's next line and its indent.
#define _WCTYPE_INLINE_DEFINED          // iswspace called, not inline
#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include "globals.h"
#include "looks.h"
#include "mesh.h"
#include "renderer.h"
#include "textlayout.h"
#include "widgets.h"

// Added to the edges of a rectangle's part of a texture: the left and the
// top, and the right and the bottom
extern "C" float g_texture_edge_near;
extern "C" float g_texture_edge_far;

extern "C" int g_frame_count;           // the moment, in ticks


// A text's lines, added to an array, and its size; and one line's size
extern "C" SIZE __stdcall measure_lines(const WCHAR *text, unsigned flags, GameFont *font,
                                        int width, TextLineArray *lines);
extern "C" SIZE __stdcall measure_line(const WCHAR *text, unsigned flags, GameFont *font,
                                       int *, int *at, int *above, GameFont **own);

enum {
    TEXT_TOP = 1,
    TEXT_BOTTOM = 2,
    TEXT_LEFT = 4,
    TEXT_RIGHT = 8,
    TEXT_PLAIN = 0x20,
    TEXT_MARKED = 0x40,
    TEXT_EDITED = 0x100
};

__forceinline int size_of(char offset) { return offset < 0 ? -offset : offset; }

// --- the arrays ---------------------------------------------------------------------------

void LineCharactersArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void WordLineArrayBase::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

LineCharactersArray *LineCharactersArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (elements) {
        destruct_elements(elements, count);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

WordLineArrayBase *WordLineArrayBase::deleting_destructor(unsigned flags)
{
    this->~WordLineArrayBase();
    if (flags & 1)
        deallocate(this);
    return this;
}

TextTabArray *TextTabArray::deleting_destructor(unsigned flags)
{
    this->~TextTabArray();
    if (flags & 1)
        deallocate(this);
    return this;
}

TabCharactersArray *TabCharactersArray::deleting_destructor(unsigned flags)
{
    this->~TabCharactersArray();
    if (flags & 1)
        deallocate(this);
    return this;
}

BrokenLineTable *BrokenLineTable::construct(int block)
{
    set_vftable(this, &vftable);
    buckets = 0;
    bucket_count = 17;
    count = 0;
    free_entries = 0;
    blocks = 0;
    block_size = block;
    return this;
}

BrokenLineTable *BrokenLineTable::deleting_destructor(unsigned flags)
{
    this->~BrokenLineTable();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- a paragraph ----------------------------------------------------------------------------

ParagraphLayout *ParagraphLayout::deleting_destructor(unsigned flags)
{
    this->~ParagraphLayout();
    if (flags & 1)
        deallocate(this);
    return this;
}

int ParagraphLayout::begin_line_with_word(int width, int wrapped)
{
    next_x = left + width;
    if (!wrapped)
        return next_x;
    if (lines.elements[line_index].count) {
        line_index++;
        array_set_size(&lines, line_index + 1);
    }
    if (window->has_scrolling_text())
        array_set_size(&image->glyphs, image->glyphs.count + 1);

    // More words than one: the last goes to the new line
    if (last_character != ' ' && line_index > 0) {
        LineCharactersArray *line = &lines.elements[line_index];
        if (line[-1].count > 1) {
            LineCharacters *word = &line[-1].elements[line[-1].count - 1];
            array_set_size(line, 1);
            {
                LineCharacters &first = line->elements[0];
                int before = first.count;
                first.set_size(word->count + before, -1, 1);
                int *from = word->elements;
                int *to = &first.elements[before];
                for (int count = word->count; count; count--)
                    *to++ = *from++;
            }
            remove_numbers(line[-1], line[-1].count - 1);
            next_x = line->elements[0].count ? left : left + width;
            for (int i = 0; i < line->elements[0].count; i++) {
                RECT &moved = place(line->elements[0].elements[i]);
                OffsetRect(&moved, next_x - moved.left, 0);
                RECT &now = place(line->elements[0].elements[i]);
                next_x += now.right - now.left;
                LineCharactersArray &shown = image->glyphs;
                if (shown.count > 1 && shown.elements[shown.count - 2].count) {
                    LineCharacters &above = shown.elements[shown.count - 2];
                    remove_number(above, above.count - 1);
                    add_number(shown.elements[shown.count - 1], line->elements[0].elements[i]);
                }
            }
            return next_x;
        }
    }
    // One: its last character does
    if (last_character != ' ' && line_index > 0) {
        LineCharactersArray *line = &lines.elements[line_index];
        if (line[-1].count == 1) {
            next_x = left;
            line->set_size(1, -1, 1);
            LineCharacters &above = line[-1].elements[line[-1].count - 1];
            add_number(line->elements[line->count - 1], above.elements[above.count - 1]);
            LineCharacters &cut = line[-1].elements[line[-1].count - 1];
            remove_number(cut, cut.count - 1);
            LineCharacters &word = line->elements[0];
            RECT &moved = place(word.elements[word.count - 1]);
            OffsetRect(&moved, next_x - moved.left, 0);
        }
    }
    return next_x;
}

void ParagraphLayout::stack_lines()
{
    if (!lines.count)
        return;
    int *bottoms = (int *)allocate_cleared(lines.count * sizeof(int));
    int *tops = (int *)allocate_cleared(lines.count * sizeof(int));
    memset(bottoms, 0, lines.count * sizeof(int));
    memset(tops, 0, lines.count * sizeof(int));
    int i;
    for (i = 0; i < lines.count; i++) {
        bottoms[i] = 0x80000000;
        tops[i] = 0x7fffffff;
        for (int j = 0; j < lines.elements[i].count; j++) {
            for (int k = 0; k < lines.elements[i].elements[j].count; k++) {
                if (place(lines.elements[i].elements[j].elements[k]).bottom > bottoms[i])
                    bottoms[i] = place(lines.elements[i].elements[j].elements[k]).bottom;
                if (place(lines.elements[i].elements[j].elements[k]).top < tops[i])
                    tops[i] = place(lines.elements[i].elements[j].elements[k]).top;
            }
        }
    }
    if (lines.count < 2) {
        top += line_gap;
        if (bottoms)
            deallocate(bottoms);
        if (tops)
            deallocate(tops);
        return;
    }
    int down = 0;
    for (i = 1; i < lines.count; i++) {
        down += bottoms[i - 1] - tops[i] + line_gap;
        for (int j = 0; j < lines.elements[i].count; j++) {
            for (int k = 0; k < lines.elements[i].elements[j].count; k++) {
                ScreenPicture *character = characters->elements[lines.elements[i].elements[j].elements[k]];
                OffsetRect(&character->screen_rect, 0, down);
                character->drawn_top += down;
                character->drawn_bottom += down;
            }
        }
    }
    deallocate(bottoms);
    deallocate(tops);
    top += down;
}

void ParagraphLayout::align_lines()
{
    int i;
    switch (alignment) {
    case 'r':
        for (i = 0; i < lines.count; i++) {
            while (i < lines.count && !lines.elements[i].count)
                remove_numbers(lines, i);
            if (i == lines.count)
                return;
            LineCharactersArray &line = lines.elements[i];
            LineCharacters &last = line.elements[line.count - 1];
            move(i, right - place(last.elements[last.count - 1]).right);
        }
        break;
    case 'c':
        for (i = 0; i < lines.count; i++) {
            while (i < lines.count && !lines.elements[i].count)
                remove_numbers(lines, i);
            if (i == lines.count)
                return;
            LineCharactersArray &line = lines.elements[i];
            LineCharacters &last = line.elements[line.count - 1];
            move(i, (right - place(line.elements[0].elements[0]).left
                     - place(last.elements[last.count - 1]).right + left) / 2);
        }
        break;
    case 'l':
        for (i = 0; i < lines.count; i++) {
            while (i < lines.count && !lines.elements[i].count)
                remove_numbers(lines, i);
            if (i == lines.count)
                return;
            move(i, start(i) - place(lines.elements[i].elements[0].elements[0]).left);
        }
        break;
    case 'a': {
        int removed = 0;
        for (i = 0; i < lines.count; i++) {
            while (i < lines.count && !lines.elements[i].count) {
                removed++;
                remove_numbers(lines, i);
            }
            if (i == lines.count)
                return;
            if (broken_lines.at(i + removed)) {
                move(i, start(i) - place(lines.elements[i].elements[0].elements[0]).left);
                continue;
            }
            // The room its words leave, between them; the last line's and one
            // that's full stay as they are
            int room = right - start(i);
            LineCharactersArray &line = lines.elements[i];
            int j;
            for (j = 0; j < line.count; j++) {
                LineCharacters &word = line.elements[j];
                room += place(word.elements[0]).left - place(word.elements[word.count - 1]).right;
            }
            float between = line.count - 1 > 0 ? (float)room / (line.count - 1) : 0.0f;
            float at = (float)start(i);
            for (j = 0; j < lines.elements[i].count; j++) {
                if (j) {
                    LineCharacters &before = lines.elements[i].elements[j - 1];
                    at += place(before.elements[before.count - 1]).right
                          - place(before.elements[0]).left;
                    at += between;
                }
                move_word(i, j, (int)(at - place(lines.elements[i].elements[j].elements[0]).left));
                if (between < 1.0f || i == lines.count - 1)
                    break;
            }
        }
        break;
    }
    }
}

// --- a line ---------------------------------------------------------------------------------

__forceinline void add_character(WindowLook *image, ScreenPicture *character)
{
    int last = image->characters.count;
    image->characters.set_size(last + 1, -1, 1);
    image->characters.elements[last] = character;
}

// The image's last character, where a tab's text or a line that scrolls has it
static __forceinline void note_tab(WindowLook *image, TextTabArray *tabs,
                                   TabCharactersArray &texts, int tab)
{
    if (tab >= 0 && tabs->elements[tab].side != 'l')
        add_number(texts.elements[tab], image->characters.count - 1);
}

static __forceinline void note_line(Window *window, WindowLook *image)
{
    if (window->has_scrolling_text())
        add_number(image->glyphs.elements[image->glyphs.count - 1],
                   image->characters.count - 1);
}

// Look 99, whose states are the fonts and the colours of the marks, or 0
__forceinline Look *mark_look()
{
    return g_look_array.count > 99 ? g_looks[99] : 0;
}

__forceinline int is_side(WCHAR character)
{
    return character == 'l' || character == 'r' || character == 'c';
}

// A picture's part of its texture
__forceinline void show_picture(ScreenPicture *made, Texture *texture, const RECT &part)
{
    float shown[4];
    shown[0] = (part.left + g_texture_edge_near * 32.0f) / (float)(unsigned)texture->texture_images.elements->width;
    shown[1] = (part.right + g_texture_edge_far * 32.0f) / (float)(unsigned)texture->texture_images.elements->width;
    shown[2] = (part.top + g_texture_edge_near * 32.0f) / image(texture, 0, 0, 0)->height;
    shown[3] = (part.bottom + g_texture_edge_far * 32.0f) / image(texture, 0, 0, 0)->height;
    made->make_picture(shown, texture, 0, 0xffffffff, 0, 1, 0, 0, 0, 0);
}

// left: where the line starts; top: in, the top of the line, out, of the next;
// own: the font, which the marks change, and first the text's; numbers, for an
// edited text: in, the line's first character's place in the text, out, what
// src/looks.h says of an image's field_2c; blinks and shown:
// ScreenPicture::make_picture's; paragraph: with 0 the marks for one aren't
// followed; moment, delay and sound: when the characters are first drawn
int Window::lay_out_text(WindowLook *image, const WCHAR *text, unsigned flags, int left,
                         int *top, const RECT *place, GameFont **own,
                         GameFont *first, DWORD, int *numbers, DWORD *color,
                         WORD *blinks, DWORD *shown, int *unused, TextTabArray *tabs,
                         ParagraphLayout *paragraph, int *moment, DWORD *delay,
                         Sound **sound)
{
    static LocalText unused_text;
    int first_shown = 0x7fffffff;
    int last_shown = 0x80000000;
    int line_start = numbers ? *numbers : -1;
    int whole = 0;
    int tab = tabs && tabs->count ? 0 : -1;
    static TabCharactersArray texts;
    int x = left;
    if (tab >= 0)
        x += tabs->elements[tab].tab_place;
    int outside = 0;                    // whether the tab's text has reached the next
    int count = 0;
    if (tabs) {
        if (texts.count < tabs->count)
            array_set_size(&texts, tabs->count);
        count = tabs->count;
    }
    ParagraphLayout none(this, image);
    ParagraphLayout *layout = paragraph ? paragraph : &none;
    int above = 255;
    int number = 0;
    SIZE size = measure_line(text, flags, *own, unused, &number, &above, 0);
    int below = size.cy - above;
    *top += above;
    if (has_scrolling_text() && !layout->has_line_gap)
        array_set_size(&image->glyphs, image->glyphs.count + 1);
    WCHAR before = ' ';                 // the character before
    // What a mark's text was read into stays for the next: a tab's looks at it
    // whether it was read or not
    WCHAR kind = 0;
    WCHAR next = 0;
    WCHAR last = 0;
    int second = 0;
    if (tab < 0)
        x += (*own)->glyphs[' '].glyph_width >> 1;

    for (int i = 0; text[i]; i++) {
        int at = x;
        WCHAR character = 0;
        if (text[i] == '<' && flags & TEXT_MARKED && !numbers) {
            int mark = i;
            i++;
            while (text[i] && text[i] != '>')
                i++;
            if (!text[i]) {
                i--;
                continue;
            }
            const WCHAR *rest = &text[mark + 2];
            int third = 0;
            switch (towlower(text[mark + 1])) {
            case '*':
                if (i - mark == 2) {
                    GameFont *now = *own;
                    const int *values = 0;
                    if (mark_look()) {
                        Look *look = mark_look();
                        for (int state = 0; state < (int)look->states.count; state++)
                            if (look->state_font(state) == now) {
                                if (look->state_values(state, 0))
                                    values = look->state_values(state, 0);
                                break;
                            }
                    }
                    *color = values ? *values : 0xffffffff;
                }
                break;
            case 'c':
            case 'u':
                break;
            case '<':
                if (i - mark == 2)
                    character = '<';
                break;
            case 'a':
                if (swscanf(rest, L"%i%c", &number, &character) == 2 && character == '>'
                    && number > 0 && number < 0x10000) {
                    character = (WCHAR)number;
                    break;
                }
                if (swscanf(rest, L"%c%i%c", &kind, &number, &character) != 3)
                    break;
                if (character == ',') {
                    // A sound's name after it, between "'"s
                    while (*rest && *rest != '>' && *rest++ != '\'')
                        ;
                    character = 0;
                    if (!*rest || *rest == '>')
                        break;
                    char name[260];
                    int length = 0;
#ifdef PORT                                 // no more than there's room for (the original writes on), and one without
                    memset(name, 1, sizeof name);   // its end is none (there, what the stack had decides)
                    while (*rest && *rest != '>' && length < (int)sizeof name - 1) {
#else
                    while (*rest && *rest != '>') {
#endif
                        name[length] = (char)*rest;
                        if (name[length] == '\'') {
                            name[length] = 0;
                            break;
                        }
                        rest++;
                        length++;
                    }
                    if (name[length])
                        break;
                    *sound = load_sound(name);
                    if (*sound)
                        (*sound)->release_reference();
                } else if (character != '>')
                    break;
                character = 0;
                if (kind == 'c' || kind == 'w') {
                    if (delay)
                        *delay = number & 0xffff;
                    *delay |= kind << 16;
                }
                break;
            case 'b':
                if (swscanf(rest, L"%i%c", &number, &character) == 2 && character == '>'
                    && number >= 0 && number < 256)
                    *color = *color & 0xff00ffff | number << 16;
                else if (tolower(text[mark + 2]) == 'r' && layout->has_line_gap)
                    x = layout->break_line();
                character = 0;
                break;
            case 'g':
                if (swscanf(rest, L"%i%c", &number, &character) == 2 && character == '>'
                    && number >= 0 && number < 256)
                    *color = *color & 0xffff00ff | number << 8;
                character = 0;
                break;
            case 'r':
                if (swscanf(rest, L"%i%c", &number, &character) == 2 && character == '>'
                    && number >= 0 && number < 256)
                    *color = *color & 0xffffff00 | number;
                character = 0;
                break;
            case 'f':
                if (i - mark == 2)
                    ;
                else if (text[mark + 2] == '-') {
                    *own = first;
                    const int *values = look->called_values((WORD)image->state, 0);
                    *color = values ? *values : 0xffffffff;
                } else if (swscanf(rest, L"%i%c", &number, &character) == 2 && character == '>') {
                    if (mark_look())
                        *own = g_looks[99]->state_font(
                            number % (int)g_looks[99]->states.count);
                    else
                        *own = g_looks[2]->state_font(0);
                    const int *values = mark_look() ? g_looks[99]->called_values(number, 0) : 0;
                    *color = values ? *values : 0xffffffff;
                }
                character = 0;
                break;
            case 'i': {
                // Its height, how it stands on the line, how long each of its
                // texture's images is shown and whether back and forth; its
                // part of the texture; its name (src/text.cpp)
                double scale = g_screen_width_float * 0.0015625;
                int height = 32;
                RECT part;
                part.left = part.top = part.right = part.bottom = 0;
                WCHAR name[260];
                int read = swscanf(rest, L"co%d%c%d%c,'%255s", &height, &character, &second, &kind, name);
                if (read != 5) {
                    character = 0;
                    read = swscanf(rest, L"co%c%d%c,'%255s", &character, &second, &kind, name);
                    if (read != 4) {
                        read = swscanf(rest, L"co%d%c%d%c,%d,%d,%d,%d,'%255s", &height, &character,
                                       &second, &kind, &part.left, &part.top, &part.right,
                                       &part.bottom, name);
                        if (read != 9)
                            break;
                    }
                }
                ByteText file;
                {
                    WideText wide;
                    wide.make(name);
                    ByteText made;
                    file.copy(wide.to_bytes(&made));
                    made.destroy();
                    wide.destroy();
                }
                int length = 0;
                while (file.own()[length] && file.own()[length] != '\'')
                    length++;
                {
                    ByteText cut;
                    file.ref(file.left(&cut, length));
                    cut.destroy();
                }
                Texture *texture = find_texture(file.chars());
                if (!texture) {
                    character = 0;
                    file.destroy();
                    break;
                }
                {
                    int last = image->mark_textures.count;
                    image->mark_textures.set_size(last + 1, -1, 1);
                    Texture *&slot = image->mark_textures.elements[last];
                    Texture *old = slot;
                    slot = texture;
                    texture->references++;
                    if (old)
                        old->release_reference();
                }
                if (read == 4) {
                    part.right = ::image(texture, 0, 0, 0)->height;
                    part.left = part.top = 0;
                    part.bottom = part.right;
                    height = part.right;
                } else if (read == 5) {
                    part.left = part.top = 0;
                    part.right = part.bottom = ::image(texture, 0, 0, 0)->height;
                }
                height = (int)(height * scale);
                RECT where;
                if (character == 'b') {
                    where.bottom = *top;
                    where.top = where.bottom - height;
                } else if (character == 'j') {
                    where.top = *top - (int)(height * 0.6666667f + 0.5f);
                    where.bottom = where.top + height;
                } else if (character == 't') {
                    where.top = *top - (*own)->ascent;
                    where.bottom = where.top + height;
                }
                int width = (int)(__int64)((double)(part.right - part.left) / (part.bottom - part.top) * height);
                if (layout->has_line_gap) {
                    x = layout->next_x;
                    if (x + width > layout->right)
                        x = layout->left;
                    *top = layout->top;
                }
                where.left = x;
                where.right = x + width;
                if (!has_scrolling_text()) {
                    if (where.left < place->left) {
                        part.left += place->left - where.left;
                        where.left = place->left;
                    }
                    if (where.right > place->right) {
                        part.right += place->right - where.right;
                        where.right = place->right;
                    }
                    if (where.top < place->top) {
                        part.top += place->top - where.top;
                        where.top = place->top;
                    }
                    if (where.bottom > place->bottom) {
                        part.bottom += place->bottom - where.bottom;
                        where.bottom = place->bottom;
                    }
                }
                if (where.right <= where.left) {
                    texture->release_reference();
                    file.destroy();
                    break;
                }
                int wide = where.right - where.left;
                if (width != wide)
                    part.right = (int)((double)wide / width * (part.right - part.left) + part.left);
                x += wide;
                ScreenPicture *made = new_rectangle(&where);
                show_picture(made, texture, part);
                texture->release_reference();
                // What's below the window isn't drawn
                int bottom = made->screen_rect.bottom;
                made->drawn_bottom = min(inner_place().bottom, bottom);
                float hidden = (float)(bottom - made->drawn_bottom) / (made->screen_rect.bottom - made->screen_rect.top);
                if (hidden != 0.0f && hidden < 1.0f)
                    made->cut_bottom = (made->texture_part[3] - made->texture_part[2]) * hidden;
                else
                    made->cut_bottom = 0;
                add_character(image, made);
                if (layout->has_line_gap && image->characters.count)
                    layout->put(image->characters.count - 1, 'A');
                note_tab(image, tabs, texts, tab);
                note_line(this, image);
                if (delay && *delay) {
                    if (HIWORD(*delay) == 'c' || (iswspace(before) && !iswspace(character)))
                        *moment += LOWORD(*delay);
                    if (!iswspace(character)) {
                        made->first_moment = *moment;
                        if (*sound) {
                            if (made->sound)
                                made->sound->release_reference();
                            made->sound = *sound;
                        }
                    }
                }
                before = 'A';
                if (layout->has_line_gap && image->characters.count)
                    x = layout->advance(width);
                if (kind == 'b') {
                    made->animation_start = g_frame_count;
                    if (LOWORD(second))
                        made->animation = LOWORD(second) | 0x50000000;
                } else if (kind == 'l') {
                    made->animation_start = g_frame_count;
                    if (LOWORD(second))
                        made->animation = LOWORD(second) | 0x30000000;
                }
                character = 0;
                file.destroy();
                break;
            }
            case 'l':
                if (i - mark == 2) {
                    *blinks = 0;
                    *shown = 0;
                } else if (swscanf(rest, L"%i,%i%c", &number, &second, &character) == 3
                           && character == '>' && number > 0 && number < 0x10000 && second >= 0
                           && second <= number) {
                    *blinks = (WORD)number;
                    *shown = second % (WORD)number << 16;
                } else if (swscanf(rest, L"%i,%i,%i%c", &number, &second, &third, &character) == 4
                           && character == '>' && number > 0 && number < 0x10000 && second >= 0
                           && second <= number) {
                    *blinks = (WORD)number;
                    *shown = second % (WORD)number << 16;
                    *shown |= third * 2 % (*blinks * 2);
                } else if (swscanf(rest, L"%i%c", &number, &character) == 2 && character == '>'
                           && number > 0 && number < 0x10000) {
                    *blinks = (WORD)number;
                    *shown = number / 2 % (WORD)number << 16;
                }
                character = 0;
                break;
            case 'p':
                if (!paragraph || i - mark == 2)
                    break;
                if (text[mark + 2] == '/') {
                    layout->align_lines();
                    layout->stack_lines();
                    *top = layout->top;
                    x = left;
                    layout->has_line_gap = 0;
                } else {
                    // Its side; how much further its first line starts; how far
                    // it is from the text's edges; the room between its lines,
                    // in hundredths of one
                    WCHAR end;
                    int apart;
                    if (swscanf(rest, L"%c,%c=%i,%c=%i,%c=%i%c", &character, &kind, &second, &next, &third,
                                &last, &apart, &end) != 8
                        || !(character == 'l' || character == 'r' || character == 'a'
                             || character == 'c')
                        || kind != 'f' || next != 'r' || last != 'i' || end != '>')
                        break;
                    if (!has_scrolling_text() && !layout->has_line_gap)
                        array_set_size(&image->glyphs, image->glyphs.count + 1);
                    text_scrolls = 1;
                    text_scroll = 0;
                    paragraph->has_line_gap = 1;
                    apart = first->line_height * apart / 100;
                    int stands = *top;
                    int right = place->right - third;
                    int starts = third + left;
                    paragraph->lines.set_size(0, -1, 1);
                    paragraph->line_index = 0;
                    paragraph->lines.set_size(1, -1, 1);
                    paragraph->left = starts;
                    paragraph->line_gap = apart;
                    paragraph->first_left = starts + second;
                    paragraph->next_x = starts + second;
                    paragraph->line_height = below;
                    paragraph->top = stands + below;
                    paragraph->right = right;
                    paragraph->characters = &image->characters;
                    paragraph->has_line_gap = paragraph->characters != 0;
                    paragraph->alignment = character;
                    array_set_size(&image->glyphs, image->glyphs.count + 1);
                    tab = -1;
                    character = 0;
                }
                break;
            case 's':
                if (swscanf(rest, L"%c%c", &character, &kind) == 2 && character == 'h' && kind == '>'
                    && layout->has_line_gap) {
                    layout->next_x = layout->first_left + layout->left;
                    character = 0;
                }
                break;
            case 't': {
                if (!tabs || i - mark == 2 || layout->has_line_gap)
                    break;
                if (text[mark + 2] == '+' && tab < tabs->count - 1) {
                    tab++;
                    outside = 0;
                    x = tabs->elements[tab].tab_place + left;
                    break;
                }
                if (text[mark + 2] == '-' && tab >= 0) {
                    tab--;
                    outside = 0;
                    x = tabs->elements[tab].tab_place + left;
                    break;
                }
                // One gone to by its number, or put at a point, in pixels or
                // hundredths of the window
                int read = swscanf(rest, L"%i%c%i%c%c%c", &number, &character, &second, &kind, &next,
                                   &last);
                if (kind == '>' || (next == '>' && is_side(kind)))
                    read = 4;
                if (kind == '%' && (next == '>' || (last == '>' && is_side(next))))
                    read = 5;
                if (character == '>')
                    read = 1;
                else if (character == '\'')
                    read = 2;
                if (read == 1) {
                    // Where there's no such tab the '>' is shown
                    if (number <= 0 || number > tabs->count)
                        break;
                    tab = number - 1;
                    outside = 0;
                    x = tabs->elements[tab].tab_place + left;
                } else if (read == 4 || read == 5) {
                    if (read == 5) {
                        RECT inside = inner_place();
                        second = (inside.right - inside.left) * (second % 100) / 100;
                        kind = next;
                    }
                    // The number stays as it was read, for a mark after it that isn't
                    int index = number - 1;
                    if (index <= tabs->count && second >= 0) {
                        RECT inside = inner_place();
                        if (second <= inside.right - inside.left) {
                            if (index < tabs->count) {
                                tabs->elements[index].tab_place = second;
                                if (second == 1) {
                                    outside = 0;
                                    x = left + 1;
                                }
                            } else {
                                TextTab added;
                                added.tab_place = second;
                                added.side = is_side(kind) ? kind : 'l';
                                index = tabs->count;
                                tabs->set_size(index + 1, -1, 1);
                                tabs->elements[index] = added;
                                if (texts.count < tabs->count)
                                    array_set_size(&texts, tabs->count);
                                count = tabs->count;
                                if (tabs->count == 1) {
                                    tab = 0;
                                    outside = 0;
                                    x = tabs->elements[0].tab_place + left;
                                }
                            }
                        }
                    }
                } else
                    break;
                character = 0;
                break;
            }
            default:
                if (i - mark == 11 && text[mark + 1] == '0' && text[mark + 2] == 'x') {
                    DWORD whole_color;
                    if (swscanf(&text[mark + 3], L"%x%c", &whole_color, &character) == 2
                        && character == '>')
                        *color = whole_color;
                }
                character = 0;
                break;
            }
            if (!character)
                continue;
        }

        // Out of its tab: not shown
        if (tab >= 0) {
            if (!character)
                character = text[i];
            if (x < tabs->elements[tab].tab_place + left
                || (tab + 1 < tabs->count
                    && (*own)->glyphs[character].glyph_width + x > tabs->elements[tab + 1].tab_place + left))
                outside = 1;
        }
        if (outside && tab != -1)
            continue;

        if (!character) {
            if (text[i] == '&' && !(flags & TEXT_PLAIN) && !numbers) {
                // The line under the next
                if (!text[i + 1])
                    continue;
                int above = (*own)->ascent;
                BOOL hidden = has_scrolling_text();
                ScreenPicture *made = (*own)->draw_character('_', at, *top - above, place, *color, *blinks,
                                                             *shown, 0, hidden);
                if (made) {
                    add_character(image, made);
                    note_tab(image, tabs, texts, tab);
                    if (layout->has_line_gap && image->characters.count)
                        layout->put(image->characters.count - 1, '_');
                    note_line(this, image);
                }
                continue;
            }
            character = text[i];
        }
        if ((character == '\t' || character == '\f') && !numbers) {
            if (character == '\t')
                x = at + (*own)->glyphs[' '].glyph_width * 8;
            else
                x = ((at - 1) / ((*own)->glyphs[' '].glyph_width * 8) + 1) * (*own)->glyphs[' '].glyph_width
                    * 8;
            continue;
        }
        x = (*own)->glyphs[character].glyph_width + at;
        if (layout->has_line_gap) {
            layout->line_height = (*own)->ascent + below;
            at = (*own)->glyphs[character].glyph_width + layout->next_x > layout->right
                ? layout->left : layout->next_x;
            *top = layout->top;
        }
        if (!layout->has_line_gap || !image->characters.count || character != ' ') {
            int above = (*own)->ascent;
            BOOL hidden = has_scrolling_text();
            ScreenPicture *made = (*own)->draw_character(character, at, *top - above, place, *color, *blinks,
                                                         *shown, 0, hidden);
            if (made) {
                if (i < first_shown) {
                    first_shown = i;
                    whole = (*own)->glyphs[character].glyph_width <= x - made->screen_rect.left;
                }
                if (i > last_shown)
                    last_shown = i;
                add_character(image, made);
                note_line(this, image);
                if (delay && *delay) {
                    // the original looks for the 'c' in the byte above it here
                    if (HIBYTE(HIWORD(*delay)) == 'c' || (isspace(before) && !isspace(character)))
                        *moment += LOWORD(*delay);
                    if (!isspace(character)) {
                        made->first_moment = *moment;
                        if (*sound) {
                            if (made->sound)
                                made->sound->release_reference();
                            made->sound = *sound;
                        }
                    }
                }
                before = character;
                note_tab(image, tabs, texts, tab);
                if (layout->has_line_gap && image->characters.count)
                    layout->put(image->characters.count - 1, character);
            }
            if (layout->has_line_gap && image->characters.count)
                x = layout->advance((*own)->glyphs[character].glyph_width);
        } else {
            before = ' ';
            iswspace(' ');
            layout->last_character = ' ';
            x = layout->advance((*own)->glyphs[character].glyph_width);
        }
    }

    // The texts of the tabs that go by their right or their middle
    if (tabs) {
        for (int i = 0; i < tabs->count; i++) {
            if (tabs->elements[i].side == 'r' && texts.elements[i].count) {
                TextTab next;
                if (i < tabs->count - 1)
                    next = tabs->elements[i + 1];
                else {
                    RECT inside = inner_place();
                    next.tab_place = inside.right - inside.left;
                    next.side = 'l';
                }
                LineCharacters &moved = texts.elements[i];
                int by = next.tab_place
                    - image->characters.elements[moved.elements[moved.count - 1]]->screen_rect.right + left;
                for (int j = 0; j < texts.elements[i].count; j++)
                    OffsetRect(&image->characters.elements[texts.elements[i].elements[j]]->screen_rect, by, 0);
            }
            if (tabs->elements[i].side == 'c' && texts.elements[i].count) {
                TextTab next;
                if (i < tabs->count - 1)
                    next = tabs->elements[i + 1];
                else {
                    RECT inside = inner_place();
                    next.tab_place = inside.right - inside.left;
                    next.side = 'l';
                }
                LineCharacters &moved = texts.elements[i];
                int by = next.tab_place
                    - image->characters.elements[moved.elements[moved.count - 1]]->screen_rect.right + left;
                for (int j = 0; j < texts.elements[i].count; j++)
                    OffsetRect(&image->characters.elements[texts.elements[i].elements[j]]->screen_rect, by / 2, 0);
            }
        }
    }
    if (numbers) {
        if (first_shown == 0x7fffffff)
            *numbers = (line_start & 0x3ff | 0xffe00000) << 10 | image->characters.count & 0x3ff;
        else
            *numbers = (last_shown + line_start) * 0x100000 & 0x3ff00000
                | (first_shown + line_start) * 0x400 & 0xffc00 | (whole ? 0x40000000 : 0)
                | image->characters.count & 0x3ff;
    }
    *top += below;
    for (int j = 0; j < count; j++)
        if (texts.elements[j].count > 0)
            texts.elements[j].count = 0;
    return 1;
}

// --- a text -----------------------------------------------------------------------------------

// Its text put into an image; of another of its images, if there's one: moved
// from where that state has it, in this one's colour
int Window::make_text_images(WindowLook *made, const WindowLook *of)
{
    const WCHAR *text = shown_text();
    unsigned flags = text_flags();
    int state = this->state();
    int across = flags >> 12 & 0x3ff;   // how far it's scrolled
    int down = flags >> 22;
#ifdef PORT
    RECT place = inner_place();
#else
    RECT &place = inner_place();
#endif
    GameFont *font = look->called_font_first((WORD)state);
    static LocalLines lines;
    static TextTabArray tabs;
    static LocalText line;
    static LocalText unused_text;
    WORD blinks = 0;
    DWORD shown = 0;
    made->text.assign(text);
    made->text_flags = flags;
    DWORD color = look->called_values((WORD)state, 0)
        ? *look->called_values((WORD)state, 0) : 0xffffffff;
    int i;
    if (!of) {
        if (lines.count > 0)
            lines.count = 0;
        if (tabs.count > 0)
            tabs.count = 0;
        made->line_lengths.set_size(0, -1, 1);
        SIZE size = measure_lines(text, flags, font, place.right - place.left, &lines);
        // The text's top may be above the window's, whose edges still cut it
        int top;
        if (down)
            top = place.top - down;
        else if (flags & TEXT_TOP)
            top = place.top - (font->shadow_y < 0 ? font->shadow_y : 0);
        else if (flags & TEXT_BOTTOM)
            top = place.bottom - font->line_height * lines.count
                - (font->shadow_y > 0 ? font->shadow_y : 0);
        else
            top = (place.bottom - size_of(font->shadow_y) - place.top - size.cy) / 2 + place.top;
        int edited = flags & TEXT_EDITED;
        if (edited)
            made->text_top = top;
        GameFont *first = font;
        DWORD first_color = color;
        ParagraphLayout paragraph(this, made);
        DWORD delay = 0;
        int moment = g_frame_count;
        Sound *sound = 0;
        int unused;
        for (i = 0; i < lines.count; i++) {
            line.assign(&text[lines.elements[i].first_character]);
            if (line.buffer->length < (unsigned)lines.elements[i].character_count)
                line.append(' ');
            {
                WideText cut;
                line.ref(line.left(&cut, lines.elements[i].character_count));
                cut.destroy();
            }
            int left;
            if (across)
                left = place.left - across;
            else if (flags & TEXT_LEFT)
                left = place.left;
            else if (flags & TEXT_RIGHT)
                left = place.right - lines.elements[i].width;
            else
                left = (place.right - lines.elements[i].width - place.left) / 2 + place.left;
            int number;
            if (edited)
                number = lines.elements[i].first_character;
            lay_out_text(made, line.chars(), flags, left, &top, &place, &font, first, first_color,
                         edited ? &number : 0, &color, &blinks, &shown, &unused, &tabs, &paragraph,
                         &moment, &delay, &sound);
            if (edited) {
                int index = made->line_lengths.count;
                made->line_lengths.set_size(index + 1, -1, 1);
                made->line_lengths.elements[index] = number;
            }
        }
        lines_changed = 1;
        text_scroll = 0;
        if (lines.count > 0)
            lines.count = 0;
        if (tabs.count > 0)
            tabs.count = 0;
        return 1;
    }

    for (i = 0; i < of->characters.count; i++) {
        ScreenPicture *copy = (ScreenPicture *)allocate_cleared(sizeof(ScreenPicture));
        add_character(made, copy ? copy->construct_coloured(of->characters.elements[i], color) : 0);
        const RECT &now = look->freed_piece((WORD)state, 1);
        const RECT &then = look->piece((WORD)of->state, 1);
        const RECT &now_side = look->piece((WORD)state, 3);
        const RECT &then_side = look->piece((WORD)of->state, 3);
        int by = then.top - then.bottom - now.top + now.bottom;
        ScreenPicture *moved = made->characters.elements[i];
        OffsetRect(&moved->screen_rect,
                   now_side.right - then_side.right - now_side.left + then_side.left, by);
        moved->drawn_bottom += by;
        moved->drawn_top += by;
    }
    if (flags & TEXT_EDITED) {
        const RECT &now = look->freed_piece((WORD)state, 1);
        const RECT &then = look->piece((WORD)of->state, 1);
        made->text_top = then.top - then.bottom - now.top + now.bottom + of->text_top;
    }
    for (i = 0; i < of->line_lengths.count; i++) {
        unsigned number = of->line_lengths.elements[i];
        int index = made->line_lengths.count;
        made->line_lengths.set_size(index + 1, -1, 1);
        made->line_lengths.elements[index] = number;
    }
    return 1;
}
