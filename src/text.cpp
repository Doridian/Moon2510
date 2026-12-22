// Text laid out and drawn in the looks' fonts (Type_0065de70, src/widgets.h).
// The flags of a text, as these take them: 0x10 its lines are broken at
// spaces to fit, 0x20 a '&' is a character (without, it underlines the one
// after it), 0x40 marks between '<' and '>' are followed, 0x80 a '\n' doesn't
// break it, 0x100 it's one that's edited: a point in it is asked for, and
// neither marks nor '&' count.
#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include "looks.h"
#include "renderer.h"
#include "widgets.h"

extern "C" const char DAT_00752424[];   // a mark's: a number in any base, and the character after it
// Added to the edges of a rectangle's part of a texture: the left and the
// top, and the right and the bottom
extern "C" float DAT_009dd0f0;
extern "C" float DAT_009dd0f8;


enum {
    TEXT_WRAPPED = 0x10,
    TEXT_PLAIN = 0x20,
    TEXT_MARKED = 0x40,
    TEXT_ONE_LINE = 0x80,
    TEXT_EDITED = 0x100
};

// A string, as its class's constructor and destructor have it
struct LocalText : public Type_006fe590 {
    __forceinline LocalText() { init(); }
    __forceinline ~LocalText() { destroy(); }
};

struct LocalLines : public Class_0073c974 {
    __forceinline LocalLines()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
    }
    __forceinline ~LocalLines()
    {
        set_vftable(this, &vftable);
        if (field_4)
            FUN_0071e2bc(field_4);
    }
};

__forceinline int size_of(char offset) { return offset < 0 ? -offset : offset; }

// --- a character ------------------------------------------------------------------------

Class_0073c8ac *Type_0065de70::FUN_0065e970(BYTE character, int x, int y, const RECT *place,
                                            DWORD color, BYTE blinks)
{
    Class_0073c8ac *made = 0;
    __try {
        if (character < ' ')
            return 0;
        const Glyph &glyph = field_5c[character];
        // its part of the texture, and where that goes: the shadow's with it
        int left = glyph.field_0;
        int right = glyph.field_2 + size_of(field_52064) + left;
        int top = glyph.field_1;
        int bottom = field_52060 + size_of(field_52065) + top;
        RECT at;
        at.left = x + (field_52064 > 0 ? 0 : field_52064);
        at.top = y + (field_52065 > 0 ? 0 : field_52065);
        at.right = right - left + at.left;
        at.bottom = at.top - top + bottom;
        if (at.left < place->left) {
            left += place->left - at.left;
            at.left = place->left;
        }
        if (at.right > place->right) {
            right += place->right - at.right;
            at.right = place->right;
        }
        if (at.top < place->top) {
            top += place->top - at.top;
            at.top = place->top;
        }
        if (at.bottom > place->bottom) {
            bottom += place->bottom - at.bottom;
            at.bottom = place->bottom;
        }
        if (at.right - at.left <= 0 || at.bottom - at.top <= 0)
            return 0;
        made = new_rectangle(&at);
        if (character != ' ') {
            Class_0073ae70 *texture = field_52074.field_4[glyph.field_3];
            float part[4];
            part[0] = (DAT_009dd0f0 * 32.0f + left) / (int)texture->field_1c.field_4->field_c;
            part[1] = (DAT_009dd0f8 * 32.0f + right) / (int)texture->field_1c.field_4->field_c;
            part[2] = (DAT_009dd0f0 * 32.0f + top) / (int)image(texture, 0, 0, 0)->field_10;
            part[3] = (DAT_009dd0f8 * 32.0f + bottom) / (int)image(texture, 0, 0, 0)->field_10;
            made->LS_0066eda0(part, texture, 0, color, blinks, 1, 0, 0, 0, 0);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return made;
}

// --- the size of a text -----------------------------------------------------------------

// A line's width and height, half the space's width on either side. Marks:
// "<<>" is a '<', "<a", a number and ">" the character with that number,
// "<s", a name and ">" is what follows' style, which nothing uses here. at,
// for an edited text: in, the character asked for; out, where it starts in
// the low 12 bits and ends in the next 10.
extern "C" SIZE __stdcall FUN_00665ed0(const char *text, unsigned flags, const Type_0065de70 *font,
                                       BYTE *, int *at)
{
    LocalText style;
    int height = font->field_52060;
    int start = 0;
    int end = -1;
    int width = font->field_5c[' '].field_2 >> 1;
    for (int i = 0; text[i]; i++) {
        BYTE character = 0;
        if (text[i] == '<' && flags & TEXT_MARKED && !(flags & TEXT_EDITED)) {
            int close = i + 1;
            while (text[close] && text[close] != '>')
                close++;
            if (!text[close]) {
                i = close - 1;
                continue;
            }
            switch (tolower(text[i + 1])) {
            case '<':
                if (close - i == 2)
                    character = '<';
                break;
            case 'a': {
                int number;
                if (sscanf(&text[i + 2], DAT_00752424, &number, &character) == 2
                    && character == '>' && number > 0 && number <= 255)
                    character = (BYTE)number;
                else
                    character = 0;
                break;
            }
            case 's': {
                Type_006fe590 name;
                name.make(&text[i + 1], close - i - 2);
                style.ref(&name);
                name.destroy();
                break;
            }
            }
            i = close;
            if (!character)
                continue;
        } else if (text[i] == '&' && !(flags & TEXT_PLAIN) && !(flags & TEXT_EDITED)) {
            // as wide as the line under it at least
            if (text[i + 1]) {
                character = text[i + 1];
                if (character < ' ' || character > 255)
                    character = ' ';
                if (font->field_5c[character].field_2 > font->field_5c['_'].field_2)
                    width += font->field_5c[character].field_2;
                else
                    width += font->field_5c['_'].field_2;
                i++;
            }
            goto placed;
        } else
            character = text[i];
        if ((character != '\t' && character != '\f') || flags & TEXT_EDITED) {
            if (character < ' ' || character > 255)
                character = ' ';
            width += font->field_5c[character].field_2;
        } else if (character == '\t') // eight spaces
            width += font->field_5c[' '].field_2 * 8;
        else                    // to the next eight's end
            width = ((width - 1) / (font->field_5c[' '].field_2 * 8) + 1) * font->field_5c[' '].field_2
                    * 8;
    placed:
        if (at && end == -1) {
            if (i < *at)
                start = width;
            else
                end = width;
        }
    }
    if (flags & TEXT_EDITED) {
        if (at) {
            if (end == -1)
                end = width;
            *at = (font->field_5c[' '].field_2 + end) << 12 | start;
        }
        width += font->field_5c[' '].field_2;
    } else
        width += font->field_5c[' '].field_2 >> 1;
    SIZE size;
    size.cx = width;
    size.cy = height;
    return size;
}

// A text's lines, added to an array, and its size: with TEXT_WRAPPED, lines
// wider than this are broken at the last space that lets them fit, or the
// first there is
extern "C" SIZE __stdcall FUN_00665b70(const char *text, unsigned flags, const Type_0065de70 *font,
                                       int width, Class_0073c974 *lines)
{
    LocalText line;
    LocalText part;
    SIZE size;
    size.cx = size.cy = 0;
    BYTE unused = 0;
    int widest = 0;
    int start = 0;
    for (int i = 0; i < (int)(strlen(text) + 1); i++) {
        if ((text[i] == '\n' && !(flags & TEXT_ONE_LINE)) || !text[i]) {
            line.assign(&text[start]);
            int count = i - start;
            {
                Type_006fe590 cut;
                line.ref(line.FUN_006ff440(&cut, count));
                cut.destroy();
            }
            size = FUN_00665ed0(line.chars(), flags, font, &unused, 0);
            if (size.cx > width && flags & TEXT_WRAPPED) {
                int last = -1;
                i = -1;
                do {
                    int space = line.FUN_006ff540(' ', last);
                    if (space > 0) {
                        Type_006fe590 cut;
                        part.ref(line.FUN_006ff440(&cut, space));
                        cut.destroy();
                        size = FUN_00665ed0(part.chars(), flags, font, &unused, 0);
                    }
                    if (size.cx > width && space >= 0) {
                        if (last < 0)
                            last = space;
                        i = last;
                    } else if (space < 0)
                        i = last >= 0 ? last : count;
                    else
                        last = space;
                } while (i == -1);
            } else
                i = count;
            {
                Type_006fe590 cut;
                line.ref(line.FUN_006ff440(&cut, i));
                cut.destroy();
            }
            size = FUN_00665ed0(line.chars(), flags, font, &unused, 0);
            int last = lines->field_8;
            lines->FUN_004741c0(last + 1, -1, 1);
            lines->field_4[last].field_0 = size.cx;
            lines->field_4[last].field_4 = start;
            lines->field_4[last].field_8 = i + 1;
            lines->field_4[last].field_c = size.cy;
            start += i + 1;
            i = start - 1;
            if (size.cx > widest)
                widest = size.cx;
        }
    }
    SIZE whole;
    whole.cx = size_of(font->field_52064) + widest;
    whole.cy = lines->field_8 * size.cy + size_of(font->field_52065);
    return whole;
}

// A text's size. at, for an edited one: in, the character asked for; out,
// where it starts and ends in its line, and the line in the high 10 bits.
extern "C" SIZE __stdcall FUN_00665980(const WCHAR *text, unsigned flags, Type_0065de70 *font,
                                       int width, int *at)
{
    LocalLines lines;
    BYTE unused = 0;
    LocalText line;
    if (width <= 0 && flags & TEXT_WRAPPED)
        flags &= ~TEXT_WRAPPED;
    SIZE size = FUN_00665b70((const char *)text, flags, font, width, &lines);
    if (at && flags & TEXT_EDITED) {
        int i;
        for (i = lines.field_8 - 1; i >= 0; i--)
            if (*at >= lines.field_4[i].field_4
                && *at < lines.field_4[i].field_8 + lines.field_4[i].field_4)
                break;
        line.assign((const char *)&text[lines.field_4[i].field_4]);
        Type_006fe590 cut;
        line.ref(line.FUN_006ff440(&cut, lines.field_4[i].field_8 - 1));
        cut.release();
        *at -= lines.field_4[i].field_4;
        FUN_00665ed0(line.chars(), flags, font, &unused, at);
        *at = *at & 0x3fffff | i << 22;
    }
    return size;
}
