// Text laid out and drawn in the looks' fonts (Type_0065de70, src/widgets.h).
// The flags of a text, as these take them: 0x10 its lines are broken at
// spaces to fit, 0x20 a '&' is a character (without, it underlines the one
// after it), 0x40 marks between '<' and '>' are followed, 0x80 a '\n' doesn't
// break it, 0x100 it's one that's edited: a point in it is asked for, and
// neither marks nor '&' count.
//
// The marks: "<<>" is a '<'; "<a", a number and ">" the character with that
// number; "<f", a digit and ">" the font of that state of look 99, or of look
// 2 without one, and "<f->" the text's own again; "<i" and what follows a
// picture; "<p" to "<p/>" a paragraph with a picture its lines go round; "<s",
// a name and ">" a style, which nothing uses here.
#include <windows.h>
#include <ctype.h>
#include <stdio.h>
#include "looks.h"
#include "mesh.h"
#include "renderer.h"
#include "widgets.h"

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
struct LocalText : public LSType_00715ff0 {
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

// A character drawn by Windows put in pixels, the bits that are set in this
// colour. The bits' rows are padded to 4 bytes and go up.
static __forceinline void put_bits(DWORD *row, int across, const BYTE *bits, int width, int height,
                                   int bits_width, DWORD color)
{
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            if (bits[j / 8] & 1 << (7 - j % 8))
                row[j] = color;
        }
        bits += (bits_width + 31) / 32 * 4;
        row -= across;
    }
}

int Type_0065de70::LS_006700c0(DWORD character)
{
    int sizes[4] = {256, 128, 64, 32};
    int line = field_52060 + size_of(field_52065);
    int i;
    for (i = 0; i < 4; i++)
        if ((unsigned)(sizes[i] * sizes[i]) <= (unsigned)(field_5206c * 9) / 10 || sizes[i] < line)
            break;
    if (i == 4 || sizes[i] < line)
        i--;
    int size = sizes[i];
    field_54 = 0;
    field_50 = 0;
    Class_0073ae70 *texture = FUN_005ecb00(size, size, 1, 0x80, 0);
    int last = field_52074.field_8;
    field_52074.FUN_0063b300(last + 1, -1, 1);
    Class_0073ae70 *&slot = field_52074.field_4[last];
    Class_0073ae70 *old = slot;
    slot = texture;
    if (texture)
        texture->field_4++;
    if (old)
        old->FUN_005ed2c0();
    Class_0073ae70 *made = field_52074.field_4[field_52074.field_8 - 1];
    made->field_8++;
    memset(image(made, 0, 0, 0)->field_2c, 0, size * size * sizeof(DWORD));
    made = field_52074.field_4[field_52074.field_8 - 1];
    if (--made->field_8 == 0)
        image(made, 0, 0, 0)->FUN_0061aaf0();
    field_52074.field_4[field_52074.field_8 - 1]->FUN_005ed2c0();   // the one it was made with
    field_52068 = field_52074.field_8 - 1;
    field_5c[(WORD)character].field_3 = (WORD)field_52068;
    return 1;
}

int Type_0065de70::LS_0066ff20(DWORD character)
{
    if (field_52068 == field_52074.field_8) {
        LS_006700c0(character);
        field_52068 = field_52074.field_8 - 1;
    }
    int line = field_52060 + size_of(field_52065);
    Class_0073ae70 **texture = &field_52074.field_4[field_52068];
    Glyph &glyph = field_5c[(WORD)character];
    if (image(*texture, 0, 0, 0)->field_10 < (unsigned)(glyph.field_2 + field_50 + size_of(field_52064))) {
        field_54 += line;
        field_50 = 0;
        if (image(*texture, 0, 0, 0)->field_10 < (unsigned)(field_54 + line))
            LS_006700c0(character);
    }
    glyph.field_0 = (BYTE)field_50;
    glyph.field_1 = (BYTE)field_54;
    glyph.field_3 = (WORD)(field_52074.field_8 - 1);
    field_5206c -= (glyph.field_2 + size_of(field_52064)) * line;
    field_50 += glyph.field_2 + size_of(field_52064);
    LS_00670290(character, character, 0, 0);
    return 1;
}

int Type_0065de70::LS_00670290(DWORD first, DWORD last, DWORD *pixels, int across)
{
    if (!field_40) {
        field_40 = CreateBitmap(field_58, field_8.tmHeight, 1, 1, 0);
        SelectObject(field_0, field_40);
        SelectObject(field_0, field_4);
    }
    int height = field_8.tmHeight;
    WCHAR text[2];
    text[1] = 0;
    BYTE *bits = (BYTE *)FUN_006f32e0((field_58 + 31) / 32 * height * 4);
    for (int character = (WORD)first; character <= (int)(WORD)last; character++) {
        Glyph &glyph = field_5c[character];
        if (!field_52074.field_4[glyph.field_3])
            break;
        text[0] = (WCHAR)character;
        if (character == 0xf0)
            text[0] = ' ';
        int x, y;
        if (!BitBlt(field_0, 0, 0, field_58, field_8.tmHeight, 0, 0, 0, BLACKNESS)) {
            for (x = 0; x < field_58; x++)
                for (y = 0; y < height; y++)
                    SetPixelV(field_0, x, y, 0);
        }
        if (character == 1) {
            // The line under a character
            for (x = 0; x < field_5c[1].field_2; x++)
                for (y = field_8.tmHeight - 1; y < field_8.tmHeight; y++)
                    SetPixelV(field_0, x, y, 0xffffff);
        } else if (character != '\n')
            TextOutW(field_0, 0, 0, text, wcslen(text));
        GetDIBits(field_0, field_40, 0, field_8.tmHeight, bits, field_44, DIB_RGB_COLORS);

        // The shadow, then the character over it
        x = field_52064 > 0 ? field_52064 : 0;
        y = field_52065 > 0 ? field_52065 : 0;
        if (!pixels) {
            Class_0073ae70 *texture = field_52074.field_4[glyph.field_3];
            int wide = texture->field_1c.field_4->field_c;
            texture->field_8++;
            put_bits(&image(texture, 0, 0, 0)->field_2c[(glyph.field_1 + y + field_8.tmHeight - 1) * wide
                                                        + glyph.field_0 + x],
                     wide, bits, glyph.field_2, field_8.tmHeight, field_58, field_4c);
            texture->FUN_00569a50(0);
        } else
            put_bits(&pixels[(glyph.field_1 + y + field_8.tmHeight - 1) * across + glyph.field_0 + x],
                     across, bits, glyph.field_2, field_8.tmHeight, field_58, field_4c);
        x = field_52064 > 0 ? 0 : -field_52064;
        y = field_52065 > 0 ? 0 : -field_52065;
        if (!pixels) {
            Class_0073ae70 *texture = field_52074.field_4[glyph.field_3];
            int wide = texture->field_1c.field_4->field_c;
            texture->field_8++;
            put_bits(&image(texture, 0, 0, 0)->field_2c[(glyph.field_1 + y + field_8.tmHeight - 1) * wide
                                                        + glyph.field_0 + x],
                     wide, bits, glyph.field_2, field_8.tmHeight, field_58, field_48);
            if (--texture->field_8 == 0)
                image(texture, 0, 0, 0)->FUN_0061aaf0();
        } else      // in the shadow's colour too, in the original
            put_bits(&pixels[(glyph.field_1 + y + field_8.tmHeight - 1) * across + glyph.field_0 + x],
                     across, bits, glyph.field_2, field_8.tmHeight, field_58, field_4c);
        field_50060[character / 64] |= (unsigned __int64)1 << character % 64;
    }
    FUN_0071e2bc(bits);
    return 1;
}

Class_0073c8ac *Type_0065de70::FUN_0065e970(DWORD character, int x, int y, const RECT *place,
                                            DWORD color, DWORD blinks, DWORD shown, int underline,
                                            int whole)
{
    DWORD drawn = underline ? 1 : character;
    int index = (WORD)drawn;
    if (!(field_50060[(unsigned)index / 64] & (unsigned __int64)1 << index % 64))
        LS_0066ff20(drawn);
    // its part of the texture, and where that goes: the shadow's with it
    int left = field_5c[index].field_0;
    int top = field_5c[index].field_1;
    int more = underline ? -GetTextCharacterExtra(field_0) : size_of(field_52064);
    int right = field_5c[(WORD)character].field_2 + more + left;
    int bottom = field_52060 + size_of(field_52065) + top;
    RECT at;
    at.left = x + (field_52064 > 0 ? 0 : field_52064);
    at.top = y + (field_52065 > 0 ? 0 : field_52065);
    at.right = right - left + at.left;
    at.bottom = at.top - top + bottom;
    if (!whole) {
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
    }
    Class_0073c8ac *made = new_rectangle(&at);
    if ((WORD)character != ' ' || underline) {
        Class_0073ae70 *texture = field_52074.field_4[field_5c[index].field_3];
        float part[4];
        part[0] = (DAT_009dd0f0 * 32.0f + left) / (float)(unsigned)texture->field_1c.field_4->field_c;
        part[1] = (DAT_009dd0f8 * 32.0f + right) / (float)(unsigned)texture->field_1c.field_4->field_c;
        part[2] = (DAT_009dd0f0 * 32.0f + top) / image(texture, 0, 0, 0)->field_10;
        part[3] = (DAT_009dd0f8 * 32.0f + bottom) / image(texture, 0, 0, 0)->field_10;
        made->LS_0066eda0(part, texture, 0, color, (WORD)blinks, 1, 0, HIWORD(shown), LOWORD(shown), 0);
    }
    return made;
}

// --- the size of a text -----------------------------------------------------------------

__forceinline int larger(int a, int b) { return a > b ? a : b; }

// A paragraph's mark, from after its "<p": the side the picture's on (left,
// right, or two more), and three numbers
__forceinline int is_paragraph(const WCHAR *mark)
{
    WCHAR side, f, r, i, end;
    int first, second, third;
    return swscanf(mark, L"%c,%c=%i,%c=%i,%c=%i%c", &side, &f, &first, &r, &second, &i, &third, &end)
            == 8
        && (side == 'l' || side == 'r' || side == 'a' || side == 'c') && f == 'f' && r == 'r'
        && i == 'i' && end == '>';
}

// A line's width and height, half the space's width on either side. at, for
// an edited text: in, the character asked for; out, where it starts in the
// low 12 bits and ends in the next 10. above, if it isn't 0: how much of the
// line is above where its characters stand. own: the font it starts in, and
// out, the one it ends in.
extern "C" SIZE __stdcall FUN_00665ed0(const WCHAR *text, unsigned flags, Type_0065de70 *font,
                                       int *, int *at, int *above, Type_0065de70 **own)
{
    LocalText style;
    int start = 0;
    int end = -1;
    int broken = 0;                     // whether there was a '\n',
    int paragraph = 0;                  // and a paragraph's mark
    Type_0065de70 *first = font;
    if (own)
        font = *own;
    int height = font->field_52060;
    int width = font->field_5c[' '].field_2 >> 1;
    if (above)
        *above = *above < font->field_52070 ? *above : font->field_52070;
    for (int i = 0; text[i]; i++) {
        WCHAR character = 0;
        if (text[i] == '\n')
            broken = 1;
        if (text[i] == '<' && flags & TEXT_MARKED && !(flags & TEXT_EDITED)) {
            int close = i + 1;
            while (text[close] && text[close] != '>')
                close++;
            if (!text[close]) {
                i = close - 1;
                continue;
            }
            int number;
            switch (towlower(text[i + 1])) {
            case '<':
                if (close - i == 2)
                    character = '<';
                break;
            case 'a':
                if (swscanf(&text[i + 2], L"%i%c", &number, &character) == 2 && character == '>'
                    && number > 0 && number <= 255)
                    character = (char)number;
                else
                    character = 0;
                break;
            case 'f':
                if (close - i == 3) {
                    if (text[i + 2] == '-')
                        font = first;
                    else if (swscanf(&text[i + 2], L"%i%c", &number, &character) == 2
                             && character == '>') {
                        if (DAT_00a3d2e8.field_8 > 99 && DAT_00a3d2ec[99])
                            font = DAT_00a3d2ec[99]->FUN_006378e0(
                                number % (int)DAT_00a3d2ec[99]->field_10.field_c);
                        else
                            font = DAT_00a3d2ec[2]->FUN_006378e0(0);
                    }
                }
                if (above)
                    *above = larger(font->field_52070, *above);
                height = larger(font->field_52060, height);
                character = 0;
                break;
            case 'i': {
                // Its height in 640ths of the screen's width, or as the
                // picture's own; how it stands on the line ('b' below, 'j'
                // two thirds above); its part of the texture; its name
                RECT part;
                part.left = part.top = part.right = part.bottom = 0;
                double scale = DAT_009dcfc8 * 0.0015625;
                int size = 32;
                int unused;
                WCHAR comma;
                WCHAR name[260];
                int read = swscanf(&text[i + 2], L"co%d%c%d%c,'%255s", &size, &character, &unused,
                                   &comma, name);
                if (read != 5) {
                    character = 0;
                    read = swscanf(&text[i + 2], L"co%c%d%c,'%255s", &character, &unused, &comma, name);
                    if (read != 4) {
                        read = swscanf(&text[i + 2], L"co%d%c%d%c,%d,%d,%d,%d,'%255s", &size,
                                       &character, &unused, &comma, &part.left, &part.top,
                                       &part.right, &part.bottom, name);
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
                if (texture) {
                    if (read != 9) {
                        int whole = image(texture, 0, 0, 0)->field_10;
                        if (read == 4)
                            size = whole;
                        part.left = part.top = 0;
                        part.right = part.bottom = whole;
                    }
                    size = (int)(size * scale);
                    if (character == 'b') {
                        size += font->field_52071;
                        if ((!paragraph || !broken) && above)
                            *above = larger(*above, size);
                    }
                    float tall = (float)size;
                    width += (int)((float)(part.right - part.left) / (part.bottom - part.top) * tall);
                    if (!paragraph || !broken) {
                        if (above && character == 'j')
                            *above = larger(*above, (int)(tall * 0.6666667f + 0.5f));
                        height = larger(height, size);
                    }
                    texture->FUN_005ed2c0();
                }
                file.destroy();
                // the original goes on with how it stands as a character:
                // its width is added too
                break;
            }
            case 'p':
                if (is_paragraph(&text[i + 2]))
                    paragraph = 1;
                break;
            case 's': {
                LSType_00715ff0 name;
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
                width += larger(font->field_5c[character].field_2, font->field_5c['_'].field_2);
                i++;
            }
            goto placed;
        } else
            character = text[i];
        if ((character != '\t' && character != '\f') || flags & TEXT_EDITED)
            width += font->field_5c[character].field_2;
        else if (character == '\t') // eight spaces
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
    if (own)
        *own = font;
    SIZE size;
    size.cx = width;
    size.cy = height;
    return size;
}

__forceinline void add_line(Class_0073c974 *lines, const SIZE &size, int start, int length)
{
    int last = lines->field_8;
    lines->FUN_004741c0(last + 1, -1, 1);
    Class_0073c974::Line &line = lines->field_4[last];
    line.field_0 = size.cx;
    line.field_4 = start;
    line.field_8 = length;
    line.field_c = size.cy;
}

// A text's lines, added to an array, and its size: with TEXT_WRAPPED, lines
// wider than this are broken at the last space that lets them fit, or the
// first there is. A paragraph with a picture is one line, up to its "<p/>".
// A mark that starts as one's and isn't ends the text.
extern "C" SIZE __stdcall FUN_00665b70(const WCHAR *text, unsigned flags, Type_0065de70 *font,
                                       int width, Class_0073c974 *lines)
{
    LocalText line;
    LocalText part;
    SIZE size;
    int widest = 0;
    int height = 0;
    int unused = 0;
    Type_0065de70 *own = font;
    int start = 0;
    for (int i = 0; i < (int)(wcslen(text) + 1); i++) {
        if (text[i] == '<' && text[i + 1] == 'p') {
            if (!is_paragraph(&text[i + 2]))
                break;
            int last = i;
            while (text[last] && text[last + 1] && text[last + 2] && text[last + 3]
                   && !(text[last] == '<' && text[last + 1] == 'p' && text[last + 2] == '/'
                        && text[last + 3] == '>'))
                last++;
            if (text[last] && text[last + 1] && text[last + 2] && text[last + 3]) {
                last += 3;
                line.assign(&text[start]);
                int count = last - start;
                {
                    LSType_00715ff0 cut;
                    line.ref(line.LS_00716ca0(&cut, count));
                    cut.destroy();
                }
                size = FUN_00665ed0(line.chars(), flags, font, &unused, 0, 0, &own);
                height += size.cy;
                add_line(lines, size, start, count + 1);
                start = last + 1;
                i = start - 1;
                if (size.cx > widest)
                    widest = size.cx;
                continue;
            }
        }
        if ((text[i] == '\n' && !(flags & TEXT_ONE_LINE)) || !text[i]) {
            line.assign(&text[start]);
            int count = i - start;
            {
                LSType_00715ff0 cut;
                line.ref(line.LS_00716ca0(&cut, count));
                cut.destroy();
            }
            size = FUN_00665ed0(line.chars(), flags, font, &unused, 0, 0, &own);
            if (size.cx > width && flags & TEXT_WRAPPED) {
                int last = -1;
                i = -1;
                do {
                    int space = line.LS_00716da0(' ', last);
                    if (space > 0) {
                        LSType_00715ff0 cut;
                        part.ref(line.LS_00716ca0(&cut, space));
                        cut.destroy();
                        size = FUN_00665ed0(part.chars(), flags, font, &unused, 0, 0, &own);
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
                LSType_00715ff0 cut;
                line.ref(line.LS_00716ca0(&cut, i));
                cut.destroy();
            }
            int above = 0;
            size = FUN_00665ed0(line.chars(), flags, font, &unused, 0, &above, &own);
            height += size.cy;
            add_line(lines, size, start, i + 1);
            start += i + 1;
            i = start - 1;
            if (size.cx > widest)
                widest = size.cx;
        }
    }
    SIZE whole;
    whole.cx = size_of(font->field_52064) + widest;
    whole.cy = size_of(font->field_52065) + height;
    return whole;
}

// A text's size. at, for an edited one: in, the character asked for; out,
// where it starts and ends in its line, and the line in the high 10 bits.
// Its lines and the line it's in are kept from one call to the next.
extern "C" SIZE __stdcall FUN_00665980(const WCHAR *text, unsigned flags, Type_0065de70 *font,
                                       int width, int *at)
{
    static LocalLines lines;
    int unused = 0;
    static LocalText line;
    if (lines.field_8 > 0)
        lines.field_8 = 0;
    if (width <= 0 && flags & TEXT_WRAPPED)
        flags &= ~TEXT_WRAPPED;
    SIZE size = FUN_00665b70(text, flags, font, width, &lines);
    if (at && flags & TEXT_EDITED) {
        for (int i = lines.field_8 - 1; i >= 0; i--) {
            if (*at >= lines.field_4[i].field_4
                && *at < lines.field_4[i].field_8 + lines.field_4[i].field_4) {
                line.assign(&text[lines.field_4[i].field_4]);
                LSType_00715ff0 cut;
                line.ref(line.LS_00716ca0(&cut, lines.field_4[i].field_8 - 1));
                cut.release();
                *at -= lines.field_4[i].field_4;
                FUN_00665ed0(line.chars(), flags, font, &unused, at, 0, 0);
                *at = *at & 0x3fffff | i << 22;
                break;
            }
        }
    }
    if (lines.field_8 > 0)
        lines.field_8 = 0;
    return size;
}
