// The briefings' and the goals' texts cut into lines as wide as their window,
// as Lost Souls does it: each line filled up with spaces between its words,
// and what's in <> not counted (it's a mark, drawn as a picture or a colour).
#include <windows.h>
#include "dialog.h"
#include "string.h"
#include "widgets.h"
#include "window.h"

extern "C" const WCHAR LSDAT_00770cf4[];        // what every line starts with
extern "C" const WCHAR LSDAT_00763e24[];        // what fills it up
extern "C" const char LSDAT_0077ac84[];         // the empty line, in bytes
extern "C" const WCHAR DAT_00745ccc[];          // the end of a line
extern "C" int LSDAT_00a5db00;                  // how many lines the briefings' list shows

// The next line of a text from *start on, which is set to where the one after
// it starts, or -1: as much as is less than width pixels wide; fill: with
// spaces up to that
extern "C" LSType_00715ff0 *__stdcall LS_006300f0(LSType_00715ff0 *out, LSType_00715ff0 *text,
                                                  int *start, int width, int fill);
// Whether a text has more lines than the list shows
extern "C" int __stdcall LS_006305f0(LSType_00715ff0 text, int width);
// The characters from start to end, which are used pixels wide, with their
// spaces made more until that's nearly width
extern "C" LSType_00715ff0 *__stdcall LS_00630980(LSType_00715ff0 *out, LSType_00715ff0 *text,
                                                  int start, int end, int used, int spaces,
                                                  Type_0065de70 *font, int width);

// The font of a look, its state let go of by a call
static __forceinline Type_0065de70 *font_of(Class_0073c898 *look)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.FUN_004961e0(0, &found.field_0);
    int font = found.field_0->field_8.FUN_00494e60();
    if (font < 0) {
        if (found.field_0)
            found.field_0->FUN_00462c20();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// Set to a part made for it
static __forceinline void move(LSType_00715ff0 &to, const LSType_00715ff0 *made,
                               LSType_00715ff0 &part)
{
    to.ref(made);
    part.destroy();
}

static __forceinline void append_part(LSType_00715ff0 &line, LSType_00715ff0 *text, int start,
                                      int count)
{
    LSType_00715ff0 part;
    line.append(text->LS_00716c10(&part, start, count)->field_0->field_c);
    part.destroy();
}

// The part after what a line starts with, into out
static __forceinline LSType_00715ff0 *started(LSType_00715ff0 *out, LSType_00715ff0 *text,
                                              int start, int count)
{
    LSType_00715ff0 begin;
    LSType_00715ff0 part;
    begin.make(LSDAT_00770cf4);
    LSType_00715ff0 *made = LS_00716de0(out, &begin, text->LS_00716c10(&part, start, count));
    begin.destroy();
    part.destroy();
    return made;
}

// The first line of rest, up to its end, taken off it into line: 0 without one
static __forceinline int take_line(LSType_00715ff0 &rest, LSType_00715ff0 &line, int end)
{
    LSType_00715ff0 part;
    if (end < 0) {
        end = rest.field_0->field_8;
        rest.append(DAT_00745ccc);
    }
    if (end == 0)
        return 0;
    move(line, rest.LS_00716ca0(&part, end + 1), part);
    if ((unsigned)end < rest.field_0->field_8) {
        move(rest, rest.LS_00716c10(&part, end + 1, rest.field_0->field_8 - end - 1), part);
    } else
        rest.assign(LSDAT_0077ae2c);
    return 1;
}

extern "C" void __stdcall FUN_00624ad0(Class_0073b1bc *dialog, LSType_00715ff0 text)
{
    LSType_00715ff0 rest;
    LSType_00715ff0 part;
    int count = 0;
    int end;
    rest.init();
    RECT place = dialog->FUN_0062a140(0x55a)->FUN_006676d0();
    Class_0073b8b0 *list = (Class_0073b8b0 *)dialog->FUN_0062a140(0x55a);
    list->FUN_006350c0();
    int width = place.right - DAT_00a3d2ec[2]->called_font_first(0)->field_5c[' '].field_2 * 2
                - place.left;
    LSType_00715ff0 measured;
    measured.FUN_00624a90(&text);
    if (LS_006305f0(measured, width))
        width -= DAT_00a3d2ec[10]->field_8;
    rest.ref(&text);
    for (;;) {
        while ((end = rest.LS_00716da0('\n', -1)) == 0) {
            Type_006fe590 none;
            LSType_00715ff0 wide;
            LSType_00715ff0 shown;
            none.make(LSDAT_0077ac84);
            none.LS_00717dd0(&wide);
            shown.copy(&wide);
            list->FUN_006326d0(list->field_78.field_8, shown.field_0->field_c, 0);
            shown.release();
            wide.destroy();
            none.destroy();
            count++;
            move(rest, rest.LS_00716c10(&part, 1, rest.field_0->field_8 - 1), part);
        }
        if (!take_line(rest, text, end))
            break;
        if (text.field_0->field_8) {
            int start = 0;
            do {
                LSType_00715ff0 line;
                list->FUN_006326d0(list->field_78.field_8,
                                   LS_006300f0(&line, &text, &start, width, 1)->field_0->field_c,
                                   0);
                line.destroy();
                count++;
            } while (start > 0);
        }
    }
    // The scroll buttons, if there's more than it shows
    ((Class_0073badc *)dialog->FUN_0062a140(0x59b))->FUN_0062b220(0);
    ((Class_0073badc *)dialog->FUN_0062a140(0x59b))->FUN_0062b3e0(count > LSDAT_00a5db00 ? 5 : 0);
    ((Class_0073badc *)dialog->FUN_0062a140(0x59c))->FUN_0062b220(1);
    ((Class_0073badc *)dialog->FUN_0062a140(0x59c))->FUN_0062b3e0(count > LSDAT_00a5db00 ? 5 : 0);
    rest.destroy();
    text.release();
}

extern "C" void __stdcall FUN_006250d0(Class_0073b1bc *window, LSType_00715ff0 text, RECT *rect)
{
    int start = 0;
    int width = rect->right - DAT_00a3d2ec[2]->found_font_first(0)->field_5c[' '].field_2 * 2
                - rect->left;
    do {
        Class_0073b310 *shown = (Class_0073b310 *)FUN_006f32e0(sizeof(Class_0073b310));
        if (shown)
            shown = shown->FUN_0062bab0();
        LSType_00715ff0 line;
        shown->FUN_0062baf0(LS_006300f0(&line, &text, &start, width, 1)->field_0->field_c,
                            0x90000000, rect, window, 0xffff, 0);
        line.destroy();
        rect->bottom = rect->bottom * 2 - rect->top;
        rect->top += (rect->bottom - rect->top) / 2;
    } while (start > 0);
    text.release();
}

extern "C" LSType_00715ff0 *__stdcall LS_006300f0(LSType_00715ff0 *out, LSType_00715ff0 *text,
                                                  int *start, int width, int fill)
{
    Type_0065de70 *font = font_of(DAT_00a3d2ec[2]);
    int used = font->field_5c[' '].field_2 * 2;
    int up_to = 0;                      // how wide it is up to the last space
    int marked = 0;                     // in a mark
    int last = 0;                       // the last space
    int spaces = 0;
    int i;
    for (i = *start; i < (int)text->field_0->field_8; i++) {
        switch (marked) {
        case 0:
            if (text->own_char(i) == '\n')
                break;
            if (text->own_char(i) == '<') {
                marked = 1;
                break;
            }
            used += font->field_5c[text->own_char(i)].field_2;
            if (used >= width) {
                if (text->own_char(i) == ' ') {
                    last = i;
                    up_to = used - font->field_5c[text->own_char(i)].field_2;
                }
                int begin = *start;
                *start = last + 1;
                if (last + 1 >= (int)text->field_0->field_8)
                    *start = -1;
                LSType_00715ff0 line;
                LSType_00715ff0 first;
                LSType_00715ff0 part;
                LSType_00715ff0 *made;
                if (fill)
                    made = LS_00630980(&line, text, begin, last, up_to, spaces, font, width);
                else {
                    first.make(LSDAT_00770cf4);
                    made = LS_00716de0(&line, &first,
                                       text->LS_00716c10(&part, begin, last - begin));
                }
                out->field_0 = 0;
                out->copy(made);
                line.destroy();
                if (!fill) {
                    first.destroy();
                    part.destroy();
                }
                return out;
            }
            if (text->own_char(i) == ' ') {
                last = i;
                up_to = used - font->field_5c[text->own_char(i)].field_2;
                spaces++;
            }
            break;
        case 1:
            switch (text->own_char(i)) {
            case '<':
                if (i + 1 < (int)text->field_0->field_8 && text->own_char(i + 1) == '>')
                    text->own();
                break;
            case '>':
                if (i + 1 < (int)text->field_0->field_8 && text->own_char(i + 1) == '>')
                    text->own();
                else
                    marked = 0;
                break;
            }
            break;
        }
    }
    int begin = *start;
    if (i - begin > 0) {
        *start = -1;
        started(out, text, begin, i - begin);
        return out;
    }
    out->make(LSDAT_0077ae2c);
    return out;
}

extern "C" int __stdcall LS_006305f0(LSType_00715ff0 text, int width)
{
    LSType_00715ff0 rest;
    LSType_00715ff0 part;
    int count = 0;
    int end;
    rest.init();
    rest.ref(&text);
    for (;;) {
        while ((end = rest.LS_00716da0('\n', -1)) == 0) {
            if (++count > LSDAT_00a5db00)
                goto more;
            move(rest, rest.LS_00716c10(&part, 1, rest.field_0->field_8 - 1), part);
        }
        if (!take_line(rest, text, end))
            break;
        if (text.field_0->field_8) {
            int start = 0;
            do {
                LSType_00715ff0 line;
                LS_006300f0(&line, &text, &start, width, 1);
                line.destroy();
                if (++count > LSDAT_00a5db00)
                    goto more;
            } while (start > 0);
        }
    }
    rest.destroy();
    text.release();
    return 0;
more:
    rest.destroy();
    text.release();
    return 1;
}

extern "C" LSType_00715ff0 *__stdcall LS_00630980(LSType_00715ff0 *out, LSType_00715ff0 *text,
                                                  int start, int end, int used, int spaces,
                                                  Type_0065de70 *font, int width)
{
    int missing;
    if (!spaces || (missing = (width - used) / font->field_5c[' '].field_2) <= 0) {
        started(out, text, start, end - start);
        return out;
    }
    LSType_00715ff0 line;
    line.init();
    int every = spaces / missing;       // one more in every so many
    int more = 1;                       // or this many more in each
    if (every == 0) {
        every = 1;
        more = (missing + spaces - 1) / spaces;
    }
    int at = text->LS_00716da0(' ', start);
    LSType_00715ff0 first;
    move(line, started(&first, text, start, at - start + 1), first);
    at++;
    int added = 0;
    while (added < missing) {
        int from = at;
        for (int i = 0; i < every; i++) {
            at = text->LS_00716da0(' ', at);
            if (at < 0 || at >= end) {
                for (int left = missing - added; left > 0; left--)
                    line.append(LSDAT_00763e24);
                append_part(line, text, from, end - from);
                line.give(out);
                return out;
            }
            spaces--;
        }
        for (int left = more; left > 0; left--) {
            line.append(LSDAT_00763e24);
            added++;
        }
        if (missing - added <= (more - 1) * spaces)
            more--;
        append_part(line, text, from, at - from + 1);
        at++;
    }
    if (at < end)
        append_part(line, text, at, end - at);
    line.give(out);
    return out;
}
