// Text laid out and drawn in the looks' fonts (GameFont, src/widgets.h).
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
#include "textlayout.h"
#include "widgets.h"

// Added to the edges of a rectangle's part of a texture: the left and the
// top, and the right and the bottom
extern "C" float g_texture_edge_near;
extern "C" float g_texture_edge_far;


enum {
    TEXT_WRAPPED = 0x10,
    TEXT_PLAIN = 0x20,
    TEXT_MARKED = 0x40,
    TEXT_ONE_LINE = 0x80,
    TEXT_EDITED = 0x100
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

int GameFont::add_texture(DWORD character)
{
    int sizes[4] = {256, 128, 64, 32};
    int line = line_height + size_of(shadow_y);
    int i;
    for (i = 0; i < 4; i++)
        if ((unsigned)(sizes[i] * sizes[i]) <= (unsigned)(glyphs_area * 9) / 10 || sizes[i] < line)
            break;
    if (i == 4 || sizes[i] < line)
        i--;
    int size = sizes[i];
    next_glyph_y = 0;
    next_glyph_x = 0;
    Texture *texture = make_texture(size, size, 1, 0x80, 0);
    int last = textures.count;
    textures.set_size(last + 1, -1, 1);
    Texture *&slot = textures.elements[last];
    Texture *old = slot;
    slot = texture;
    if (texture)
        texture->references++;
    if (old)
        old->release_reference();
    Texture *made = textures.elements[textures.count - 1];
    made->writers++;
    memset(image(made, 0, 0, 0)->pixels, 0, size * size * sizeof(DWORD));
    made = textures.elements[textures.count - 1];
    if (--made->writers == 0)
        image(made, 0, 0, 0)->forget_upload();
    textures.elements[textures.count - 1]->release_reference();        // the one it was made with
    last_texture = textures.count - 1;
    glyphs[(WORD)character].texture_index = (WORD)last_texture;
    return 1;
}

int GameFont::place_character(DWORD character)
{
    if (last_texture == textures.count) {
        add_texture(character);
        last_texture = textures.count - 1;
    }
    int line = line_height + size_of(shadow_y);
    Texture **texture = &textures.elements[last_texture];
    Glyph &glyph = glyphs[(WORD)character];
    if (image(*texture, 0, 0, 0)->height < (unsigned)(glyph.glyph_width + next_glyph_x + size_of(shadow_x))) {
        next_glyph_y += line;
        next_glyph_x = 0;
        if (image(*texture, 0, 0, 0)->height < (unsigned)(next_glyph_y + line))
            add_texture(character);
    }
    glyph.place_x = (BYTE)next_glyph_x;
    glyph.place_y = (BYTE)next_glyph_y;
    glyph.texture_index = (WORD)(textures.count - 1);
    glyphs_area -= (glyph.glyph_width + size_of(shadow_x)) * line;
    next_glyph_x += glyph.glyph_width + size_of(shadow_x);
    draw_glyphs(character, character, 0, 0);
    return 1;
}

int GameFont::draw_glyphs(DWORD first, DWORD last, DWORD *pixels, int across)
{
    if (!glyph_bitmap) {
        glyph_bitmap = CreateBitmap(widest_glyph, text_metrics.tmHeight, 1, 1, 0);
        SelectObject(device_context, glyph_bitmap);
        SelectObject(device_context, windows_font);
    }
    int height = text_metrics.tmHeight;
    WCHAR text[2];
    text[1] = 0;
    BYTE *bits = (BYTE *)allocate_cleared((widest_glyph + 31) / 32 * height * 4);
    for (int character = (WORD)first; character <= (int)(WORD)last; character++) {
        Glyph &glyph = glyphs[character];
        if (!textures.elements[glyph.texture_index])
            break;
        text[0] = (WCHAR)character;
        if (character == 0xf0)
            text[0] = ' ';
        int x, y;
        if (!BitBlt(device_context, 0, 0, widest_glyph, text_metrics.tmHeight, 0, 0, 0, BLACKNESS)) {
            for (x = 0; x < widest_glyph; x++)
                for (y = 0; y < height; y++)
                    SetPixelV(device_context, x, y, 0);
        }
        if (character == 1) {
            // The line under a character
            for (x = 0; x < glyphs[1].glyph_width; x++)
                for (y = text_metrics.tmHeight - 1; y < text_metrics.tmHeight; y++)
                    SetPixelV(device_context, x, y, 0xffffff);
        } else if (character != '\n')
            TextOutW(device_context, 0, 0, text, wcslen(text));
        GetDIBits(device_context, glyph_bitmap, 0, text_metrics.tmHeight, bits, bitmap_format,
                  DIB_RGB_COLORS);

        // The shadow, then the character over it
        x = shadow_x > 0 ? shadow_x : 0;
        y = shadow_y > 0 ? shadow_y : 0;
        if (!pixels) {
            Texture *texture = textures.elements[glyph.texture_index];
            int wide = texture->texture_images.elements->width;
            texture->writers++;
            put_bits(&image(texture, 0, 0, 0)->pixels[(glyph.place_y + y + text_metrics.tmHeight - 1) * wide
                                                        + glyph.place_x + x],
                     wide, bits, glyph.glyph_width, text_metrics.tmHeight, widest_glyph, shadow_colour);
            texture->release_image(0);
        } else
            put_bits(&pixels[(glyph.place_y + y + text_metrics.tmHeight - 1) * across + glyph.place_x + x],
                     across, bits, glyph.glyph_width, text_metrics.tmHeight, widest_glyph, shadow_colour);
        x = shadow_x > 0 ? 0 : -shadow_x;
        y = shadow_y > 0 ? 0 : -shadow_y;
        if (!pixels) {
            Texture *texture = textures.elements[glyph.texture_index];
            int wide = texture->texture_images.elements->width;
            texture->writers++;
            put_bits(&image(texture, 0, 0, 0)->pixels[(glyph.place_y + y + text_metrics.tmHeight - 1) * wide
                                                        + glyph.place_x + x],
                     wide, bits, glyph.glyph_width, text_metrics.tmHeight, widest_glyph, text_colour);
            if (--texture->writers == 0)
                image(texture, 0, 0, 0)->forget_upload();
        } else      // in the shadow's colour too, in the original
            put_bits(&pixels[(glyph.place_y + y + text_metrics.tmHeight - 1) * across + glyph.place_x + x],
                     across, bits, glyph.glyph_width, text_metrics.tmHeight, widest_glyph, shadow_colour);
        drawn_glyphs[character / 64] |= (unsigned __int64)1 << character % 64;
    }
    deallocate(bits);
    return 1;
}

ScreenPicture *GameFont::draw_character(DWORD character, int x, int y, const RECT *place,
                                        DWORD color, WORD blinks, DWORD shown, int underline,
                                        int whole)
{
    DWORD drawn = underline ? 1 : character;
    int index = (WORD)drawn;
    if (!(drawn_glyphs[(unsigned)index / 64] & (unsigned __int64)1 << index % 64))
        place_character(drawn);
    // its part of the texture, and where that goes: the shadow's with it
    int left = glyphs[index].place_x;
    int top = glyphs[index].place_y;
    int more = underline ? -GetTextCharacterExtra(device_context) : size_of(shadow_x);
    int right = glyphs[(WORD)character].glyph_width + more + left;
    int bottom = line_height + size_of(shadow_y) + top;
    RECT at;
    at.left = x + (shadow_x > 0 ? 0 : shadow_x);
    at.top = y + (shadow_y > 0 ? 0 : shadow_y);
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
    ScreenPicture *made = new_rectangle(&at);
    if ((WORD)character != ' ' || underline) {
        Texture *texture = textures.elements[glyphs[index].texture_index];
        float part[4];
        float wide = (float)(unsigned)texture->texture_images.elements->width;
        part[0] = (g_texture_edge_near * 32.0f + left) / wide;
        part[1] = (g_texture_edge_far * 32.0f + right) / wide;
        float high = (float)(unsigned)image(texture, 0, 0, 0)->height;
        part[2] = (g_texture_edge_near * 32.0f + top) / high;
        part[3] = (g_texture_edge_far * 32.0f + bottom) / high;
        made->make_picture(part, texture, 0, color, (WORD)blinks, 1, 0, HIWORD(shown), LOWORD(shown), 0);
    }
    return made;
}

// --- the size of a text -----------------------------------------------------------------

__forceinline int larger(int first, int second) { return first > second ? first : second; }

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
extern "C" SIZE __stdcall measure_line(const WCHAR *text, unsigned flags, GameFont *font,
                                       int *, int *at, int *above, GameFont **own)
{
    LocalText style;
    int start = 0;
    int end = -1;
    int broken = 0;                     // whether there was a '\n',
    int paragraph = 0;                  // and a paragraph's mark
    GameFont *first = font;
    if (own)
        font = *own;
    int height = font->line_height;
    int width = font->glyphs[' '].glyph_width >> 1;
    if (above)
        *above = *above < font->ascent ? *above : font->ascent;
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
                        if (g_look_array.count > 99 && g_looks[99])
                            font = g_looks[99]->state_font(
                                number % (int)g_looks[99]->states.count);
                        else
                            font = g_looks[2]->state_font(0);
                    }
                }
                if (above)
                    *above = larger(font->ascent, *above);
                height = larger(font->line_height, height);
                character = 0;
                break;
            case 'i': {
                // Its height in 640ths of the screen's width, or as the
                // picture's own; how it stands on the line ('b' below, 'j'
                // two thirds above); its part of the texture; its name
                RECT part;
                part.left = part.top = part.right = part.bottom = 0;
                double scale = g_screen_width_float * 0.0015625;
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
                if (texture) {
                    if (read != 9) {
                        int whole = image(texture, 0, 0, 0)->height;
                        if (read == 4)
                            size = whole;
                        part.left = part.top = 0;
                        part.right = part.bottom = whole;
                    }
                    size = (int)(size * scale);
                    if (character == 'b') {
                        size += font->descent;
                        if ((!paragraph || !broken) && above)
                            *above = larger(*above, size);
                    }
                    float tall = (float)size;
                    width += (int)(__int64)((float)(part.right - part.left) / (part.bottom - part.top) * tall);
                    if (!paragraph || !broken) {
                        if (above && character == 'j')
                            *above = larger(*above, (int)(tall * 0.6666667f + 0.5f));
                        height = larger(height, size);
                    }
                    texture->release_reference();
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
                WideText name;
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
                width += larger(font->glyphs[character].glyph_width, font->glyphs['_'].glyph_width);
                i++;
            }
            goto placed;
        } else
            character = text[i];
        if ((character != '\t' && character != '\f') || flags & TEXT_EDITED)
            width += font->glyphs[character].glyph_width;
        else if (character == '\t') // eight spaces
            width += font->glyphs[' '].glyph_width * 8;
        else                    // to the next eight's end
            width = ((width - 1) / (font->glyphs[' '].glyph_width * 8) + 1) * font->glyphs[' '].glyph_width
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
            *at = (font->glyphs[' '].glyph_width + end) << 12 | start;
        }
        width += font->glyphs[' '].glyph_width;
    } else
        width += font->glyphs[' '].glyph_width >> 1;
    if (own)
        *own = font;
    SIZE size;
    size.cx = width;
    size.cy = height;
    return size;
}

__forceinline void add_line(TextLineArray *lines, const SIZE &size, int start, int length)
{
    int last = lines->count;
    lines->set_size(last + 1, -1, 1);
    TextLineArray::Line &line = lines->elements[last];
    line.width = size.cx;
    line.first_character = start;
    line.character_count = length;
    line.height = size.cy;
}

// A text's lines, added to an array, and its size: with TEXT_WRAPPED, lines
// wider than this are broken at the last space that lets them fit, or the
// first there is. A paragraph with a picture is one line, up to its "<p/>".
// A mark that starts as one's and isn't ends the text.
extern "C" SIZE __stdcall measure_lines(const WCHAR *text, unsigned flags, GameFont *font,
                                        int width, TextLineArray *lines)
{
    LocalText line;
    LocalText part;
    SIZE size;
    int widest = 0;
    int height = 0;
    int unused = 0;
    GameFont *own = font;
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
                    WideText cut;
                    line.ref(line.left(&cut, count));
                    cut.destroy();
                }
                size = measure_line(line.chars(), flags, font, &unused, 0, 0, &own);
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
                WideText cut;
                line.ref(line.left(&cut, count));
                cut.destroy();
            }
            size = measure_line(line.chars(), flags, font, &unused, 0, 0, &own);
            if (size.cx > width && flags & TEXT_WRAPPED) {
                int last = -1;
                i = -1;
                do {
                    int space = line.find(' ', last);
                    if (space > 0) {
                        WideText cut;
                        part.ref(line.left(&cut, space));
                        cut.destroy();
                        size = measure_line(part.chars(), flags, font, &unused, 0, 0, &own);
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
                WideText cut;
                line.ref(line.left(&cut, i));
                cut.destroy();
            }
            int above = 0;
            size = measure_line(line.chars(), flags, font, &unused, 0, &above, &own);
            height += size.cy;
            add_line(lines, size, start, i + 1);
            start += i + 1;
            i = start - 1;
            if (size.cx > widest)
                widest = size.cx;
        }
    }
    SIZE whole;
    whole.cx = size_of(font->shadow_x) + widest;
    whole.cy = size_of(font->shadow_y) + height;
    return whole;
}

// A text's size. at, for an edited one: in, the character asked for; out,
// where it starts and ends in its line, and the line in the high 10 bits.
// Its lines and the line it's in are kept from one call to the next.
extern "C" SIZE __stdcall measure_text(const WCHAR *text, unsigned flags, GameFont *font,
                                       int width, int *at)
{
    static LocalLines lines;
    int unused = 0;
    static LocalText line;
    if (lines.count > 0)
        lines.count = 0;
    if (width <= 0 && flags & TEXT_WRAPPED)
        flags &= ~TEXT_WRAPPED;
    SIZE size = measure_lines(text, flags, font, width, &lines);
    if (at && flags & TEXT_EDITED) {
        for (int i = lines.count - 1; i >= 0; i--) {
            if (*at >= lines.elements[i].first_character
                && *at < lines.elements[i].character_count + lines.elements[i].first_character) {
                line.assign(&text[lines.elements[i].first_character]);
                WideText cut;
                line.ref(line.left(&cut, lines.elements[i].character_count - 1));
                cut.release();
                *at -= lines.elements[i].first_character;
                measure_line(line.chars(), flags, font, &unused, at, 0, 0);
                *at = *at & 0x3fffff | i << 22;
                break;
            }
        }
    }
    if (lines.count > 0)
        lines.count = 0;
    return size;
}
