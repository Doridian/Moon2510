// A window's text made into its image: its lines (src/text.cpp breaks them),
// and in each its characters, the pictures and the marks between '<' and '>'
// (src/textlayout.h). Only in Lost Souls: the first game has less of it at
// 0x662b90.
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
extern "C" float DAT_009dd0f0;
extern "C" float DAT_009dd0f8;

extern "C" int DAT_00759f2c;            // the moment, in ticks

extern "C" Sound *__stdcall FUN_006762a0(const char *name);     // a sound, a reference held

// A text's lines, added to an array, and its size; and one line's size
extern "C" SIZE __stdcall FUN_00665b70(const WCHAR *text, unsigned flags, Type_0065de70 *font,
                                       int width, Class_0073c974 *lines);
extern "C" SIZE __stdcall FUN_00665ed0(const WCHAR *text, unsigned flags, Type_0065de70 *font,
                                       int *, int *at, int *above, Type_0065de70 **own);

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

void LSClass_0075a2d4::LS_0067df40(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void LSClass_0075a3cc::LS_0067e1b0(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

LSClass_0075a2d4 *LSClass_0075a2d4::LS_0067e690(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_4) {
        destruct_elements(field_4, field_8);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

LSClass_0075a3cc *LSClass_0075a3cc::LS_0067e770(unsigned flags)
{
    this->~LSClass_0075a3cc();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

LSClass_0075a3dc *LSClass_0075a3dc::LS_0067e8f0(unsigned flags)
{
    this->~LSClass_0075a3dc();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

LSClass_0075a408 *LSClass_0075a408::LS_0067e930(unsigned flags)
{
    this->~LSClass_0075a408();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

LSClass_0075a3b8 *LSClass_0075a3b8::LS_0067e180(int block)
{
    set_vftable(this, &vftable);
    field_4 = 0;
    field_8 = 17;
    field_c = 0;
    field_10 = 0;
    field_14 = 0;
    field_18 = block;
    return this;
}

LSClass_0075a3b8 *LSClass_0075a3b8::LS_0067e6f0(unsigned flags)
{
    this->~LSClass_0075a3b8();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- a paragraph ----------------------------------------------------------------------------

LSClass_0075a3c8 *LSClass_0075a3c8::LS_0067c700(unsigned flags)
{
    this->~LSClass_0075a3c8();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int LSClass_0075a3c8::LS_0067c7d0(int width, int wrapped)
{
    field_10 = field_4 + width;
    if (!wrapped)
        return field_10;
    if (field_58.field_4[field_50].field_8) {
        field_50++;
        array_set_size(&field_58, field_50 + 1);
    }
    if (field_28->LS_004082b0())
        array_set_size(&field_2c->field_5c, field_2c->field_5c.field_8 + 1);

    // More words than one: the last goes to the new line
    if (field_54 != ' ' && field_50 > 0) {
        LSClass_0075a2d4 *line = &field_58.field_4[field_50];
        if (line[-1].field_8 > 1) {
            LineCharacters *word = &line[-1].field_4[line[-1].field_8 - 1];
            array_set_size(line, 1);
            {
                LineCharacters &first = line->field_4[0];
                int before = first.field_8;
                first.FUN_00496090(word->field_8 + before, -1, 1);
                int *from = word->field_4;
                int *to = &first.field_4[before];
                for (int count = word->field_8; count; count--)
                    *to++ = *from++;
            }
            remove_numbers(line[-1], line[-1].field_8 - 1);
            field_10 = line->field_4[0].field_8 ? field_4 : field_4 + width;
            for (int i = 0; i < line->field_4[0].field_8; i++) {
                RECT &moved = place(line->field_4[0].field_4[i]);
                OffsetRect(&moved, field_10 - moved.left, 0);
                RECT &now = place(line->field_4[0].field_4[i]);
                field_10 += now.right - now.left;
                LSClass_0075a2d4 &shown = field_2c->field_5c;
                if (shown.field_8 > 1 && shown.field_4[shown.field_8 - 2].field_8) {
                    LineCharacters &above = shown.field_4[shown.field_8 - 2];
                    remove_number(above, above.field_8 - 1);
                    add_number(shown.field_4[shown.field_8 - 1], line->field_4[0].field_4[i]);
                }
            }
            return field_10;
        }
    }
    // One: its last character does
    if (field_54 != ' ' && field_50 > 0) {
        LSClass_0075a2d4 *line = &field_58.field_4[field_50];
        if (line[-1].field_8 == 1) {
            field_10 = field_4;
            line->LS_0067df40(1, -1, 1);
            LineCharacters &above = line[-1].field_4[line[-1].field_8 - 1];
            add_number(line->field_4[line->field_8 - 1], above.field_4[above.field_8 - 1]);
            LineCharacters &cut = line[-1].field_4[line[-1].field_8 - 1];
            remove_number(cut, cut.field_8 - 1);
            LineCharacters &word = line->field_4[0];
            RECT &moved = place(word.field_4[word.field_8 - 1]);
            OffsetRect(&moved, field_10 - moved.left, 0);
        }
    }
    return field_10;
}

void LSClass_0075a3c8::LS_0067d110()
{
    if (!field_58.field_8)
        return;
    int *bottoms = (int *)FUN_006f32e0(field_58.field_8 * sizeof(int));
    int *tops = (int *)FUN_006f32e0(field_58.field_8 * sizeof(int));
    memset(bottoms, 0, field_58.field_8 * sizeof(int));
    memset(tops, 0, field_58.field_8 * sizeof(int));
    int i;
    for (i = 0; i < field_58.field_8; i++) {
        bottoms[i] = 0x80000000;
        tops[i] = 0x7fffffff;
        for (int j = 0; j < field_58.field_4[i].field_8; j++) {
            for (int k = 0; k < field_58.field_4[i].field_4[j].field_8; k++) {
                if (place(field_58.field_4[i].field_4[j].field_4[k]).bottom > bottoms[i])
                    bottoms[i] = place(field_58.field_4[i].field_4[j].field_4[k]).bottom;
                if (place(field_58.field_4[i].field_4[j].field_4[k]).top < tops[i])
                    tops[i] = place(field_58.field_4[i].field_4[j].field_4[k]).top;
            }
        }
    }
    if (field_58.field_8 < 2) {
        field_14 += field_1c;
        if (bottoms)
            FUN_0071e2bc(bottoms);
        if (tops)
            FUN_0071e2bc(tops);
        return;
    }
    int down = 0;
    for (i = 1; i < field_58.field_8; i++) {
        down += bottoms[i - 1] - tops[i] + field_1c;
        for (int j = 0; j < field_58.field_4[i].field_8; j++) {
            for (int k = 0; k < field_58.field_4[i].field_4[j].field_8; k++) {
                Class_0073c8ac *character = field_30->field_4[field_58.field_4[i].field_4[j].field_4[k]];
                OffsetRect(&character->field_8, 0, down);
                character->field_54 += down;
                character->field_58 += down;
            }
        }
    }
    FUN_0071e2bc(bottoms);
    FUN_0071e2bc(tops);
    field_14 += down;
}

void LSClass_0075a3c8::LS_0067d3a0()
{
    int i;
    switch (field_24) {
    case 'r':
        for (i = 0; i < field_58.field_8; i++) {
            while (i < field_58.field_8 && !field_58.field_4[i].field_8)
                remove_numbers(field_58, i);
            if (i == field_58.field_8)
                return;
            LSClass_0075a2d4 &line = field_58.field_4[i];
            LineCharacters &last = line.field_4[line.field_8 - 1];
            move(i, field_8 - place(last.field_4[last.field_8 - 1]).right);
        }
        break;
    case 'c':
        for (i = 0; i < field_58.field_8; i++) {
            while (i < field_58.field_8 && !field_58.field_4[i].field_8)
                remove_numbers(field_58, i);
            if (i == field_58.field_8)
                return;
            LSClass_0075a2d4 &line = field_58.field_4[i];
            LineCharacters &last = line.field_4[line.field_8 - 1];
            move(i, (field_8 - place(line.field_4[0].field_4[0]).left
                     - place(last.field_4[last.field_8 - 1]).right + field_4) / 2);
        }
        break;
    case 'l':
        for (i = 0; i < field_58.field_8; i++) {
            while (i < field_58.field_8 && !field_58.field_4[i].field_8)
                remove_numbers(field_58, i);
            if (i == field_58.field_8)
                return;
            move(i, start(i) - place(field_58.field_4[i].field_4[0].field_4[0]).left);
        }
        break;
    case 'a': {
        int removed = 0;
        for (i = 0; i < field_58.field_8; i++) {
            while (i < field_58.field_8 && !field_58.field_4[i].field_8) {
                removed++;
                remove_numbers(field_58, i);
            }
            if (i == field_58.field_8)
                return;
            if (field_34.at(i + removed)) {
                move(i, start(i) - place(field_58.field_4[i].field_4[0].field_4[0]).left);
                continue;
            }
            // The room its words leave, between them; the last line's and one
            // that's full stay as they are
            int room = field_8 - start(i);
            LSClass_0075a2d4 &line = field_58.field_4[i];
            int j;
            for (j = 0; j < line.field_8; j++) {
                LineCharacters &word = line.field_4[j];
                room += place(word.field_4[0]).left - place(word.field_4[word.field_8 - 1]).right;
            }
            float between = line.field_8 - 1 > 0 ? (float)room / (line.field_8 - 1) : 0.0f;
            float at = (float)start(i);
            for (j = 0; j < field_58.field_4[i].field_8; j++) {
                if (j) {
                    LineCharacters &before = field_58.field_4[i].field_4[j - 1];
                    at += place(before.field_4[before.field_8 - 1]).right
                          - place(before.field_4[0]).left;
                    at += between;
                }
                move_word(i, j, (int)(at - place(field_58.field_4[i].field_4[j].field_4[0]).left));
                if (between < 1.0f || i == field_58.field_8 - 1)
                    break;
            }
        }
        break;
    }
    }
}

// --- a line ---------------------------------------------------------------------------------

__forceinline void add_character(Class_0073c8bc *image, Class_0073c8ac *character)
{
    int last = image->field_70.field_8;
    image->field_70.FUN_00668e80(last + 1, -1, 1);
    image->field_70.field_4[last] = character;
}

// The image's last character, where a tab's text or a line that scrolls has it
static __forceinline void note_tab(Class_0073c8bc *image, LSClass_0075a3dc *tabs,
                                   LSClass_0075a408 &texts, int tab)
{
    if (tab >= 0 && tabs->field_4[tab].field_4 != 'l')
        add_number(texts.field_4[tab], image->field_70.field_8 - 1);
}

static __forceinline void note_line(Class_0073c8d0 *window, Class_0073c8bc *image)
{
    if (window->LS_004082b0())
        add_number(image->field_5c.field_4[image->field_5c.field_8 - 1],
                   image->field_70.field_8 - 1);
}

// Look 99, whose states are the fonts and the colours of the marks, or 0
__forceinline Class_0073c898 *mark_look()
{
    return DAT_00a3d2e8.field_8 > 99 ? DAT_00a3d2ec[99] : 0;
}

__forceinline int is_side(WCHAR character)
{
    return character == 'l' || character == 'r' || character == 'c';
}

// A picture's part of its texture
__forceinline void show_picture(Class_0073c8ac *made, Class_0073ae70 *texture, const RECT &part)
{
    float shown[4];
    shown[0] = (part.left + DAT_009dd0f0 * 32.0f) / (float)(unsigned)texture->field_1c.field_4->field_c;
    shown[1] = (part.right + DAT_009dd0f8 * 32.0f) / (float)(unsigned)texture->field_1c.field_4->field_c;
    shown[2] = (part.top + DAT_009dd0f0 * 32.0f) / image(texture, 0, 0, 0)->field_10;
    shown[3] = (part.bottom + DAT_009dd0f8 * 32.0f) / image(texture, 0, 0, 0)->field_10;
    made->LS_0066eda0(shown, texture, 0, 0xffffffff, 0, 1, 0, 0, 0, 0);
}

// left: where the line starts; top: in, the top of the line, out, of the next;
// own: the font, which the marks change, and first the text's; numbers, for an
// edited text: in, the line's first character's place in the text, out, what
// src/looks.h says of an image's field_2c; blinks and shown:
// Class_0073c8ac::LS_0066eda0's; paragraph: with 0 the marks for one aren't
// followed; moment, delay and sound: when the characters are first drawn
int Class_0073c8d0::LS_00675800(Class_0073c8bc *image, const WCHAR *text, unsigned flags, int left,
                                int *top, const RECT *place, Type_0065de70 **own,
                                Type_0065de70 *first, DWORD, int *numbers, DWORD *color,
                                WORD *blinks, DWORD *shown, int *unused, LSClass_0075a3dc *tabs,
                                LSClass_0075a3c8 *paragraph, int *moment, DWORD *delay,
                                Sound **sound)
{
    static LocalText unused_text;
    int first_shown = 0x7fffffff;
    int last_shown = 0x80000000;
    int line_start = numbers ? *numbers : -1;
    int whole = 0;
    int tab = tabs && tabs->field_8 ? 0 : -1;
    static LSClass_0075a408 texts;
    int x = left;
    if (tab >= 0)
        x += tabs->field_4[tab].field_0;
    int outside = 0;                    // whether the tab's text has reached the next
    int count = 0;
    if (tabs) {
        if (texts.field_8 < tabs->field_8)
            array_set_size(&texts, tabs->field_8);
        count = tabs->field_8;
    }
    LSClass_0075a3c8 none(this, image);
    LSClass_0075a3c8 *layout = paragraph ? paragraph : &none;
    int above = 255;
    int number = 0;
    SIZE size = FUN_00665ed0(text, flags, *own, unused, &number, &above, 0);
    int below = size.cy - above;
    *top += above;
    if (LS_004082b0() && !layout->field_20)
        array_set_size(&image->field_5c, image->field_5c.field_8 + 1);
    WCHAR before = ' ';                 // the character before
    // What a mark's text was read into stays for the next: a tab's looks at it
    // whether it was read or not
    WCHAR kind = 0;
    WCHAR next = 0;
    WCHAR last = 0;
    int second = 0;
    if (tab < 0)
        x += (*own)->field_5c[' '].field_2 >> 1;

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
                    Type_0065de70 *now = *own;
                    const int *values = 0;
                    if (mark_look()) {
                        Class_0073c898 *look = mark_look();
                        for (int state = 0; state < (int)look->field_10.field_c; state++)
                            if (look->FUN_006378e0(state) == now) {
                                if (look->FUN_00629170(state, 0))
                                    values = look->FUN_00629170(state, 0);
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
                    while (*rest && *rest != '>') {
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
                    *sound = FUN_006762a0(name);
                    if (*sound)
                        (*sound)->FUN_00676180();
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
                else if (tolower(text[mark + 2]) == 'r' && layout->field_20)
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
                    const int *values = field_1c->called_values((WORD)image->field_8, 0);
                    *color = values ? *values : 0xffffffff;
                } else if (swscanf(rest, L"%i%c", &number, &character) == 2 && character == '>') {
                    if (mark_look())
                        *own = DAT_00a3d2ec[99]->FUN_006378e0(
                            number % (int)DAT_00a3d2ec[99]->field_10.field_c);
                    else
                        *own = DAT_00a3d2ec[2]->FUN_006378e0(0);
                    const int *values = mark_look() ? DAT_00a3d2ec[99]->called_values(number, 0) : 0;
                    *color = values ? *values : 0xffffffff;
                }
                character = 0;
                break;
            case 'i': {
                // Its height, how it stands on the line, how long each of its
                // texture's images is shown and whether back and forth; its
                // part of the texture; its name (src/text.cpp)
                double scale = DAT_009dcfc8 * 0.0015625;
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
                Type_006fe590 file;
                {
                    LSType_00715ff0 wide;
                    wide.make(name);
                    Type_006fe590 made;
                    file.copy(wide.LS_00717cd0(&made));
                    made.destroy();
                    wide.destroy();
                }
                int length = 0;
                while (file.own()[length] && file.own()[length] != '\'')
                    length++;
                {
                    Type_006fe590 cut;
                    file.ref(file.FUN_006ff440(&cut, length));
                    cut.destroy();
                }
                Class_0073ae70 *texture = FUN_005ece90(file.chars());
                if (!texture) {
                    character = 0;
                    file.destroy();
                    break;
                }
                {
                    int last = image->field_84.field_8;
                    image->field_84.FUN_0063b300(last + 1, -1, 1);
                    Class_0073ae70 *&slot = image->field_84.field_4[last];
                    Class_0073ae70 *old = slot;
                    slot = texture;
                    texture->field_4++;
                    if (old)
                        old->FUN_005ed2c0();
                }
                if (read == 4) {
                    part.right = ::image(texture, 0, 0, 0)->field_10;
                    part.left = part.top = 0;
                    part.bottom = part.right;
                    height = part.right;
                } else if (read == 5) {
                    part.left = part.top = 0;
                    part.right = part.bottom = ::image(texture, 0, 0, 0)->field_10;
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
                    where.top = *top - (*own)->field_52070;
                    where.bottom = where.top + height;
                }
                int width = (int)((double)(part.right - part.left) / (part.bottom - part.top) * height);
                if (layout->field_20) {
                    x = layout->field_10;
                    if (x + width > layout->field_8)
                        x = layout->field_4;
                    *top = layout->field_14;
                }
                where.left = x;
                where.right = x + width;
                if (!LS_004082b0()) {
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
                    texture->FUN_005ed2c0();
                    file.destroy();
                    break;
                }
                int wide = where.right - where.left;
                if (width != wide)
                    part.right = (int)((double)wide / width * (part.right - part.left) + part.left);
                x += wide;
                Class_0073c8ac *made = new_rectangle(&where);
                show_picture(made, texture, part);
                texture->FUN_005ed2c0();
                // What's below the window isn't drawn
                int bottom = made->field_8.bottom;
                made->field_58 = min(FUN_006676d0().bottom, bottom);
                float hidden = (float)(bottom - made->field_58) / (made->field_8.bottom - made->field_8.top);
                if (hidden != 0.0f && hidden < 1.0f)
                    made->field_2c = (made->field_18[3] - made->field_18[2]) * hidden;
                else
                    made->field_2c = 0;
                add_character(image, made);
                if (layout->field_20 && image->field_70.field_8)
                    layout->put(image->field_70.field_8 - 1, 'A');
                note_tab(image, tabs, texts, tab);
                note_line(this, image);
                if (delay && *delay) {
                    if (HIWORD(*delay) == 'c' || (iswspace(before) && !iswspace(character)))
                        *moment += LOWORD(*delay);
                    if (!iswspace(character)) {
                        made->field_40 = *moment;
                        if (*sound) {
                            if (made->field_50)
                                made->field_50->FUN_00676180();
                            made->field_50 = *sound;
                        }
                    }
                }
                before = 'A';
                if (layout->field_20 && image->field_70.field_8)
                    x = layout->advance(width);
                if (kind == 'b') {
                    made->field_48 = DAT_00759f2c;
                    if (LOWORD(second))
                        made->field_44 = LOWORD(second) | 0x50000000;
                } else if (kind == 'l') {
                    made->field_48 = DAT_00759f2c;
                    if (LOWORD(second))
                        made->field_44 = LOWORD(second) | 0x30000000;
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
                    layout->LS_0067d3a0();
                    layout->LS_0067d110();
                    *top = layout->field_14;
                    x = left;
                    layout->field_20 = 0;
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
                    if (!LS_004082b0() && !layout->field_20)
                        array_set_size(&image->field_5c, image->field_5c.field_8 + 1);
                    field_34 = 1;
                    field_48 = 0;
                    paragraph->field_20 = 1;
                    apart = first->field_52060 * apart / 100;
                    int stands = *top;
                    int right = place->right - third;
                    int starts = third + left;
                    paragraph->field_58.LS_0067e1b0(0, -1, 1);
                    paragraph->field_50 = 0;
                    paragraph->field_58.LS_0067e1b0(1, -1, 1);
                    paragraph->field_4 = starts;
                    paragraph->field_1c = apart;
                    paragraph->field_c = starts + second;
                    paragraph->field_10 = starts + second;
                    paragraph->field_18 = below;
                    paragraph->field_14 = stands + below;
                    paragraph->field_8 = right;
                    paragraph->field_30 = &image->field_70;
                    paragraph->field_20 = paragraph->field_30 != 0;
                    paragraph->field_24 = character;
                    array_set_size(&image->field_5c, image->field_5c.field_8 + 1);
                    tab = -1;
                    character = 0;
                }
                break;
            case 's':
                if (swscanf(rest, L"%c%c", &character, &kind) == 2 && character == 'h' && kind == '>'
                    && layout->field_20) {
                    layout->field_10 = layout->field_c + layout->field_4;
                    character = 0;
                }
                break;
            case 't': {
                if (!tabs || i - mark == 2 || layout->field_20)
                    break;
                if (text[mark + 2] == '+' && tab < tabs->field_8 - 1) {
                    tab++;
                    outside = 0;
                    x = tabs->field_4[tab].field_0 + left;
                    break;
                }
                if (text[mark + 2] == '-' && tab >= 0) {
                    tab--;
                    outside = 0;
                    x = tabs->field_4[tab].field_0 + left;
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
                    if (number <= 0 || number > tabs->field_8)
                        break;
                    tab = number - 1;
                    outside = 0;
                    x = tabs->field_4[tab].field_0 + left;
                } else if (read == 4 || read == 5) {
                    if (read == 5) {
                        RECT inside = FUN_006676d0();
                        second = (inside.right - inside.left) * (second % 100) / 100;
                        kind = next;
                    }
                    // The number stays as it was read, for a mark after it that isn't
                    int index = number - 1;
                    if (index <= tabs->field_8 && second >= 0) {
                        RECT inside = FUN_006676d0();
                        if (second <= inside.right - inside.left) {
                            if (index < tabs->field_8) {
                                tabs->field_4[index].field_0 = second;
                                if (second == 1) {
                                    outside = 0;
                                    x = left + 1;
                                }
                            } else {
                                TextTab added;
                                added.field_0 = second;
                                added.field_4 = is_side(kind) ? kind : 'l';
                                index = tabs->field_8;
                                tabs->FUN_0046ae60(index + 1, -1, 1);
                                tabs->field_4[index] = added;
                                if (texts.field_8 < tabs->field_8)
                                    array_set_size(&texts, tabs->field_8);
                                count = tabs->field_8;
                                if (tabs->field_8 == 1) {
                                    tab = 0;
                                    outside = 0;
                                    x = tabs->field_4[0].field_0 + left;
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
            if (x < tabs->field_4[tab].field_0 + left
                || (tab + 1 < tabs->field_8
                    && (*own)->field_5c[character].field_2 + x > tabs->field_4[tab + 1].field_0 + left))
                outside = 1;
        }
        if (outside && tab != -1)
            continue;

        if (!character) {
            if (text[i] == '&' && !(flags & TEXT_PLAIN) && !numbers) {
                // The line under the next
                if (!text[i + 1])
                    continue;
                Class_0073c8ac *made = (*own)->FUN_0065e970('_', at, *top - (*own)->field_52070, place,
                                                            *color, *blinks, *shown, 0, LS_004082b0());
                if (made) {
                    add_character(image, made);
                    note_tab(image, tabs, texts, tab);
                    if (layout->field_20 && image->field_70.field_8)
                        layout->put(image->field_70.field_8 - 1, '_');
                    note_line(this, image);
                }
                continue;
            }
            character = text[i];
        }
        if ((character == '\t' || character == '\f') && !numbers) {
            if (character == '\t')
                x = at + (*own)->field_5c[' '].field_2 * 8;
            else
                x = ((at - 1) / ((*own)->field_5c[' '].field_2 * 8) + 1) * (*own)->field_5c[' '].field_2
                    * 8;
            continue;
        }
        x = (*own)->field_5c[character].field_2 + at;
        if (layout->field_20) {
            layout->field_18 = (*own)->field_52070 + below;
            at = (*own)->field_5c[character].field_2 + layout->field_10 > layout->field_8
                ? layout->field_4 : layout->field_10;
            *top = layout->field_14;
        }
        if (!layout->field_20 || !image->field_70.field_8 || character != ' ') {
            Class_0073c8ac *made = (*own)->FUN_0065e970(character, at, *top - (*own)->field_52070, place,
                                                        *color, *blinks, *shown, 0, LS_004082b0());
            if (made) {
                if (i < first_shown) {
                    first_shown = i;
                    whole = (*own)->field_5c[character].field_2 <= x - made->field_8.left;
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
                        made->field_40 = *moment;
                        if (*sound) {
                            if (made->field_50)
                                made->field_50->FUN_00676180();
                            made->field_50 = *sound;
                        }
                    }
                }
                before = character;
                note_tab(image, tabs, texts, tab);
                if (layout->field_20 && image->field_70.field_8)
                    layout->put(image->field_70.field_8 - 1, character);
            }
            if (layout->field_20 && image->field_70.field_8)
                x = layout->advance((*own)->field_5c[character].field_2);
        } else {
            before = ' ';
            iswspace(' ');
            layout->field_54 = ' ';
            x = layout->advance((*own)->field_5c[character].field_2);
        }
    }

    // The texts of the tabs that go by their right or their middle
    if (tabs) {
        for (int i = 0; i < tabs->field_8; i++) {
            if (tabs->field_4[i].field_4 == 'r' && texts.field_4[i].field_8) {
                TextTab next;
                if (i < tabs->field_8 - 1)
                    next = tabs->field_4[i + 1];
                else {
                    RECT inside = FUN_006676d0();
                    next.field_0 = inside.right - inside.left;
                    next.field_4 = 'l';
                }
                LineCharacters &moved = texts.field_4[i];
                int by = next.field_0
                    - image->field_70.field_4[moved.field_4[moved.field_8 - 1]]->field_8.right + left;
                for (int j = 0; j < texts.field_4[i].field_8; j++)
                    OffsetRect(&image->field_70.field_4[texts.field_4[i].field_4[j]]->field_8, by, 0);
            }
            if (tabs->field_4[i].field_4 == 'c' && texts.field_4[i].field_8) {
                TextTab next;
                if (i < tabs->field_8 - 1)
                    next = tabs->field_4[i + 1];
                else {
                    RECT inside = FUN_006676d0();
                    next.field_0 = inside.right - inside.left;
                    next.field_4 = 'l';
                }
                LineCharacters &moved = texts.field_4[i];
                int by = next.field_0
                    - image->field_70.field_4[moved.field_4[moved.field_8 - 1]]->field_8.right + left;
                for (int j = 0; j < texts.field_4[i].field_8; j++)
                    OffsetRect(&image->field_70.field_4[texts.field_4[i].field_4[j]]->field_8, by / 2, 0);
            }
        }
    }
    if (numbers) {
        if (first_shown == 0x7fffffff)
            *numbers = (line_start & 0x3ff | 0xffe00000) << 10 | image->field_70.field_8 & 0x3ff;
        else
            *numbers = (last_shown + line_start) * 0x100000 & 0x3ff00000
                | (first_shown + line_start) * 0x400 & 0xffc00 | (whole ? 0x40000000 : 0)
                | image->field_70.field_8 & 0x3ff;
    }
    *top += below;
    for (int j = 0; j < count; j++)
        if (texts.field_4[j].field_8 > 0)
            texts.field_4[j].field_8 = 0;
    return 1;
}

// --- a text -----------------------------------------------------------------------------------

// Its text put into an image; of another of its images, if there's one: moved
// from where that state has it, in this one's colour
int Class_0073c8d0::LS_006745b0(Class_0073c8bc *made, const Class_0073c8bc *of)
{
    const WCHAR *text = FUN_0049bd90_s11();
    unsigned flags = FUN_0049bd90_s12();
    int state = FUN_0049bd90_s10();
    int across = flags >> 12 & 0x3ff;   // how far it's scrolled
    int down = flags >> 22;
#ifdef PORT
    RECT place = FUN_006676d0();
#else
    RECT &place = FUN_006676d0();
#endif
    Type_0065de70 *font = field_1c->called_font_first((WORD)state);
    static LocalLines lines;
    static LSClass_0075a3dc tabs;
    static LocalText line;
    static LocalText unused_text;
    WORD blinks = 0;
    DWORD shown = 0;
    made->field_24.assign(text);
    made->field_20 = flags;
    DWORD color = field_1c->called_values((WORD)state, 0)
        ? *field_1c->called_values((WORD)state, 0) : 0xffffffff;
    int i;
    if (!of) {
        if (lines.field_8 > 0)
            lines.field_8 = 0;
        if (tabs.field_8 > 0)
            tabs.field_8 = 0;
        made->field_2c.FUN_00496090(0, -1, 1);
        SIZE size = FUN_00665b70(text, flags, font, place.right - place.left, &lines);
        // The text's top may be above the window's, whose edges still cut it
        int top;
        if (down)
            top = place.top - down;
        else if (flags & TEXT_TOP)
            top = place.top - (font->field_52065 < 0 ? font->field_52065 : 0);
        else if (flags & TEXT_BOTTOM)
            top = place.bottom - font->field_52060 * lines.field_8
                - (font->field_52065 > 0 ? font->field_52065 : 0);
        else
            top = (place.bottom - size_of(font->field_52065) - place.top - size.cy) / 2 + place.top;
        int edited = flags & TEXT_EDITED;
        if (edited)
            made->field_28 = top;
        Type_0065de70 *first = font;
        DWORD first_color = color;
        LSClass_0075a3c8 paragraph(this, made);
        DWORD delay = 0;
        int moment = DAT_00759f2c;
        Sound *sound = 0;
        int unused;
        for (i = 0; i < lines.field_8; i++) {
            line.assign(&text[lines.field_4[i].field_4]);
            if (line.field_0->field_8 < (unsigned)lines.field_4[i].field_8)
                line.append(' ');
            {
                LSType_00715ff0 cut;
                line.ref(line.LS_00716ca0(&cut, lines.field_4[i].field_8));
                cut.destroy();
            }
            int left;
            if (across)
                left = place.left - across;
            else if (flags & TEXT_LEFT)
                left = place.left;
            else if (flags & TEXT_RIGHT)
                left = place.right - lines.field_4[i].field_0;
            else
                left = (place.right - lines.field_4[i].field_0 - place.left) / 2 + place.left;
            int number;
            if (edited)
                number = lines.field_4[i].field_4;
            LS_00675800(made, line.chars(), flags, left, &top, &place, &font, first, first_color,
                        edited ? &number : 0, &color, &blinks, &shown, &unused, &tabs, &paragraph,
                        &moment, &delay, &sound);
            if (edited) {
                int index = made->field_2c.field_8;
                made->field_2c.FUN_00496090(index + 1, -1, 1);
                made->field_2c.field_4[index] = number;
            }
        }
        field_38 = 1;
        field_48 = 0;
        if (lines.field_8 > 0)
            lines.field_8 = 0;
        if (tabs.field_8 > 0)
            tabs.field_8 = 0;
        return 1;
    }

    for (i = 0; i < of->field_70.field_8; i++) {
        Class_0073c8ac *copy = (Class_0073c8ac *)FUN_006f32e0(sizeof(Class_0073c8ac));
        add_character(made, copy ? copy->LS_0066ece0(of->field_70.field_4[i], color) : 0);
        const RECT &now = field_1c->freed_piece((WORD)state, 1);
        const RECT &then = field_1c->piece((WORD)of->field_8, 1);
        const RECT &now_side = field_1c->piece((WORD)state, 3);
        const RECT &then_side = field_1c->piece((WORD)of->field_8, 3);
        int by = then.top - then.bottom - now.top + now.bottom;
        Class_0073c8ac *moved = made->field_70.field_4[i];
        OffsetRect(&moved->field_8,
                   now_side.right - then_side.right - now_side.left + then_side.left, by);
        moved->field_58 += by;
        moved->field_54 += by;
    }
    if (flags & TEXT_EDITED) {
        const RECT &now = field_1c->freed_piece((WORD)state, 1);
        const RECT &then = field_1c->piece((WORD)of->field_8, 1);
        made->field_28 = then.top - then.bottom - now.top + now.bottom + of->field_28;
    }
    for (i = 0; i < of->field_2c.field_8; i++) {
        unsigned number = of->field_2c.field_4[i];
        int index = made->field_2c.field_8;
        made->field_2c.FUN_00496090(index + 1, -1, 1);
        made->field_2c.field_4[index] = number;
    }
    return 1;
}
