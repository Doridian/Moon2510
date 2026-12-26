// A text cut into lines that fit a width.
#include <windows.h>
#include <string.h>
#include "array.h"
#include "widgets.h"
#include "messages.h"

extern "C" const WCHAR g_line_break_mark[];  // a backslash and an n: a new line in a text
// The colours and the like that a line ends with, for the next to begin with
extern "C" int __stdcall find_last_mark(WideText *line, WideText *out);

enum { MEASURE = 0xc0 };                // as drawn, only its size

static __forceinline int width_of(const WCHAR *text, GameFont *font)
{
    return measure_text(text, MEASURE, font, -1, 0).cx;
}

static __forceinline void add_line(WideTextArrayInUse *lines, const WideText *line)
{
    int index = lines->count;
    lines->set_size(index + 1, -1, 1);
    lines->elements[index].ref(line);
}

// A line that ends here: after the first, with the blank before it
static __forceinline void end_line(WideTextArrayInUse *lines, WideText *line,
                                   const WCHAR *blank, const WideText *before,
                                   WideText *text, int from, int count)
{
    if (from <= 0) {
        WideText none;
        none.buffer = 0;
        none.init();
        line->ref(&none);
        none.release();
    } else {
        line->assign(blank);
    }
    line->append(before->buffer->text);
    WideText part;
    line->append(text->middle(&part, from, count)->buffer->text);
    part.release();
    add_line(lines, line);
}

// hangs: the lines after the first begin below what follows its colon.
// How many lines there are
extern "C" int __stdcall cut_into_lines(const WCHAR *text, int width, int hangs, GameFont *font,
                                        WideTextList *out)
{
    WideTextArrayInUse *lines = (WideTextArrayInUse *)out;
    WideText all;
    all.buffer = 0;
    all.init();
    WideText line;
    line.buffer = 0;
    line.init();
    WideText before;
    before.buffer = 0;
    before.init();
    lines->set_size(0, -1, 1);
    if (!text || !font) {
        before.release();
        line.release();
        all.release();
        return 0;
    }
    int whole = width_of(text, font);
    all.assign(text);
    if (width >= whole && !wcsstr(all.buffer->text, g_line_break_mark)) {
        WideText only;
        only.buffer = 0;
        only.make(text);
        add_line(lines, &only);
        only.release();
    } else {
        WCHAR blank[512];
        unsigned at = 0;
        int x = 0;                      // how wide the line is so far,
        int indent = 0;                 // and how far in the next begins
        unsigned colon = all.find(':', -1);
        if (hangs && colon != -1 && colon < all.buffer->length - 1) {
            WideText part;
            line.ref(all.left(&part, colon + 1 + (all.own_char(colon + 1) == ' ')));
            part.release();
            x = width_of(line.buffer->text, font);
            int space = font->glyphs[' '].glyph_width;
            if (space == 0)
                space = 1;
            _wcsnset(blank, ' ', x / space);
            blank[x / space] = 0;
            indent = width_of(blank, font);
            at = colon + 1 + (all.own_char(colon + 1) == ' ');
            if (indent > width * 2 / 5) {
                x = 0;
                indent = 0;
                at = 0;
                blank[0] = 0;
            }
        } else {
            blank[0] = 0;
        }
        int from = 0;
        int space = -1;                 // the last one the line can end at
        while (at < all.buffer->length) {
            if (all.own_char(at) == '\\' && at < all.buffer->length - 1
                && all.own_char(at + 1) == 'n') {
                if (at == 0 || all.own_char(at - 1) != '\\') {
                    end_line(lines, &line, blank, &before, &all, from, at - from);
                    find_last_mark(&line, &before);
                    at += 2;
                    x = indent;
                    space = -1;
                    from = at;
                    continue;
                }
                // Two backslashes: one is meant, and no new line
                WideText left, right, joined;
                all.from(&right, at + 1);
                all.left(&left, at);
                all.ref(join_wide_texts(&joined, &left, &right));
                joined.release();
                left.release();
                right.release();
                at--;
            }
            if (all.own_char(at) == ' ')
                space = at;
            if (all.own_char(at) == '<') {
                if (at < all.buffer->length - 1 && all.own_char(at + 1) == '<') {
                    x += font->glyphs[all.own_char(at)].glyph_width;
                    unsigned next = at + 1;
                    if (next < all.buffer->length - 1 && all.own_char(next + 1) == '>')
                        next = at + 2;
                    at = next;
                } else {
                    // What's between these isn't shown
                    unsigned end = all.find('>', at);
                    if (end == -1)
                        x += font->glyphs[all.own_char(at)].glyph_width;
                    else
                        at = end;
                }
            } else {
                x += font->glyphs[all.own_char(at)].glyph_width;
            }
            if (x > width && space >= 0) {
                end_line(lines, &line, blank, &before, &all, from, space + 1 - from);
                find_last_mark(&line, &before);
                x = indent;
                from = space + 1;
                if ((int)at - from >= 0) {
                    WideText part;
                    line.ref(all.middle(&part, from, at - from + 1));
                    part.release();
                    x = width_of(line.buffer->text, font) + indent;
                }
                space = -1;
            }
            at++;
        }
        if ((int)at > from)
            end_line(lines, &line, blank, &before, &all, from, at - from);
    }
    int count = lines->count;
    before.release();
    line.release();
    all.release();
    return count;
}

// A line without its marks: the icons', and those of a paragraph from the one
// that starts it to the one that ends it
extern "C" WideText *__stdcall text_without_marks(WideText *out, const WCHAR *text)
{
    WideText plain;
    plain.buffer = 0;
    plain.init();
    int icon = 0;
    int paragraph = 0;
    WCHAR c;
    while ((c = *text) != 0) {
        if (c == '<' && text[1] == 'i' && text[2] == 'c' && text[3] == 'o') {
            icon = 1;
        } else if (c == '>' && icon) {
            icon = 0;
        } else if (c == '<' && text[1] == 'p'
                   && (text[2] == 'a' || text[2] == 'l' || text[2] == 'r') && text[3] == ',') {
            paragraph = 1;
        } else if (c == '<' && text[1] == 'p' && text[2] == '/' && text[3] == '>') {
            paragraph = 0;
            text += 4;
            continue;
        } else if (!icon && !paragraph) {
            plain.append(c);
        }
        text++;
    }
    return plain.give(out);
}
