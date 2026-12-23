// A text cut into lines that fit a width.
#include <windows.h>
#include <string.h>
#include "array.h"
#include "widgets.h"
#include "messages.h"

extern "C" const WCHAR DAT_00752414[];  // a backslash and an n: a new line in a text
// The colours and the like that a line ends with, for the next to begin with
extern "C" int __stdcall FUN_0065a750(LSType_00715ff0 *line, LSType_00715ff0 *out);

enum { MEASURE = 0xc0 };                // as drawn, only its size

static __forceinline int width_of(const WCHAR *text, Type_0065de70 *font)
{
    return FUN_00665980(text, MEASURE, font, -1, 0).cx;
}

static __forceinline void add_line(LSClass_0074facc *lines, const LSType_00715ff0 *line)
{
    int index = lines->field_8;
    lines->FUN_004095a0(index + 1, -1, 1);
    lines->field_4[index].ref(line);
}

// A line that ends here: after the first, with the blank before it
static __forceinline void end_line(LSClass_0074facc *lines, LSType_00715ff0 *line,
                                   const WCHAR *blank, const LSType_00715ff0 *before,
                                   LSType_00715ff0 *text, int from, int count)
{
    if (from <= 0) {
        LSType_00715ff0 none;
        none.field_0 = 0;
        none.init();
        line->ref(&none);
        none.release();
    } else {
        line->assign(blank);
    }
    line->append(before->field_0->field_c);
    LSType_00715ff0 part;
    line->append(text->LS_00716c10(&part, from, count)->field_0->field_c);
    part.release();
    add_line(lines, line);
}

// hangs: the lines after the first begin below what follows its colon.
// How many lines there are
extern "C" int __stdcall FUN_006598d0(const WCHAR *text, int width, int hangs, Type_0065de70 *font,
                                      LSClass_0074faa4 *out)
{
    LSClass_0074facc *lines = (LSClass_0074facc *)out;
    LSType_00715ff0 all;
    all.field_0 = 0;
    all.init();
    LSType_00715ff0 line;
    line.field_0 = 0;
    line.init();
    LSType_00715ff0 before;
    before.field_0 = 0;
    before.init();
    lines->FUN_004095a0(0, -1, 1);
    if (!text || !font) {
        before.release();
        line.release();
        all.release();
        return 0;
    }
    int whole = width_of(text, font);
    all.assign(text);
    if (width >= whole && !wcsstr(all.field_0->field_c, DAT_00752414)) {
        LSType_00715ff0 only;
        only.field_0 = 0;
        only.make(text);
        add_line(lines, &only);
        only.release();
    } else {
        WCHAR blank[512];
        unsigned at = 0;
        int x = 0;                      // how wide the line is so far,
        int indent = 0;                 // and how far in the next begins
        unsigned colon = all.LS_00716da0(':', -1);
        if (hangs && colon != -1 && colon < all.field_0->field_8 - 1) {
            LSType_00715ff0 part;
            line.ref(all.LS_00716ca0(&part, colon + 1 + (all.own_char(colon + 1) == ' ')));
            part.release();
            x = width_of(line.field_0->field_c, font);
            int space = font->field_5c[' '].field_2;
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
        while (at < all.field_0->field_8) {
            if (all.own_char(at) == '\\' && at < all.field_0->field_8 - 1
                && all.own_char(at + 1) == 'n') {
                if (at == 0 || all.own_char(at - 1) != '\\') {
                    end_line(lines, &line, blank, &before, &all, from, at - from);
                    FUN_0065a750(&line, &before);
                    at += 2;
                    x = indent;
                    space = -1;
                    from = at;
                    continue;
                }
                // Two backslashes: one is meant, and no new line
                LSType_00715ff0 left, right, joined;
                all.LS_00716bf0(&right, at + 1);
                all.LS_00716ca0(&left, at);
                all.ref(LS_00716de0(&joined, &left, &right));
                joined.release();
                left.release();
                right.release();
                at--;
            }
            if (all.own_char(at) == ' ')
                space = at;
            if (all.own_char(at) == '<') {
                if (at < all.field_0->field_8 - 1 && all.own_char(at + 1) == '<') {
                    x += font->field_5c[all.own_char(at)].field_2;
                    unsigned next = at + 1;
                    if (next < all.field_0->field_8 - 1 && all.own_char(next + 1) == '>')
                        next = at + 2;
                    at = next;
                } else {
                    // What's between these isn't shown
                    unsigned end = all.LS_00716da0('>', at);
                    if (end == -1)
                        x += font->field_5c[all.own_char(at)].field_2;
                    else
                        at = end;
                }
            } else {
                x += font->field_5c[all.own_char(at)].field_2;
            }
            if (x > width && space >= 0) {
                end_line(lines, &line, blank, &before, &all, from, space + 1 - from);
                FUN_0065a750(&line, &before);
                x = indent;
                from = space + 1;
                if ((int)at - from >= 0) {
                    LSType_00715ff0 part;
                    line.ref(all.LS_00716c10(&part, from, at - from + 1));
                    part.release();
                    x = width_of(line.field_0->field_c, font) + indent;
                }
                space = -1;
            }
            at++;
        }
        if ((int)at > from)
            end_line(lines, &line, blank, &before, &all, from, at - from);
    }
    int count = lines->field_8;
    before.release();
    line.release();
    all.release();
    return count;
}

// A line without its marks: the icons', and those of a paragraph from the one
// that starts it to the one that ends it
extern "C" LSType_00715ff0 *__stdcall LS_0065c820(LSType_00715ff0 *out, const WCHAR *text)
{
    LSType_00715ff0 plain;
    plain.field_0 = 0;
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
