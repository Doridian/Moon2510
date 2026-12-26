// The briefings' and the goals' texts cut into lines as wide as their window,
// as Lost Souls does it: each line filled up with spaces between its words,
// and what's in <> not counted (it's a mark, drawn as a picture or a colour).
#include <windows.h>
#include "dialog.h"
#include "string.h"
#include "widgets.h"
#include "window.h"

extern "C" const WCHAR g_briefing_line_start[];  // what every line starts with
extern "C" const WCHAR LSDAT_00763e24[];        // what fills it up
extern "C" const char g_empty_line[];           // the empty line, in bytes
extern "C" const WCHAR g_line_end[];            // the end of a line
extern "C" int g_briefing_lines_shown;          // how many lines the briefings' list shows

// The next line of a text from *start on, which is set to where the one after
// it starts, or -1: as much as is less than width pixels wide; fill: with
// spaces up to that
extern "C" WideText *__stdcall take_line_called(WideText *out, WideText *text,
                                                int *start, int width, int fill);
// Whether a text has more lines than the list shows
extern "C" int __stdcall briefing_is_too_long(WideText text, int width);
// The characters from start to end, which are used pixels wide, with their
// spaces made more until that's nearly width
extern "C" WideText *__stdcall justify_line(WideText *out, WideText *text,
                                            int start, int end, int used, int spaces,
                                            GameFont *font, int width);

// The font of a look, its state let go of by a call
static __forceinline GameFont *font_of(Look *look)
{
    HeldReference found;
    found.held = 0;
    look->states.find_state(0, &found.held);
    int font = found.held->values.first_called();
    if (font < 0) {
        if (found.held)
            found.held->release_reference();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
    return made;
}

// Set to a part made for it
static __forceinline void move(WideText &to, const WideText *made,
                               WideText &part)
{
    to.ref(made);
    part.destroy();
}

static __forceinline void append_part(WideText &line, WideText *text, int start,
                                      int count)
{
    WideText part;
    line.append(text->middle(&part, start, count)->buffer->text);
    part.destroy();
}

// The part after what a line starts with, into out
static __forceinline WideText *started(WideText *out, WideText *text,
                                       int start, int count)
{
    WideText begin;
    WideText part;
    begin.make(g_briefing_line_start);
    WideText *made = join_wide_texts(out, &begin, text->middle(&part, start, count));
    begin.destroy();
    part.destroy();
    return made;
}

// The first line of rest, up to its end, taken off it into line: 0 without one
static __forceinline int take_line(WideText &rest, WideText &line, int end)
{
    WideText part;
    if (end < 0) {
        end = rest.buffer->length;
        rest.append(g_line_end);
    }
    if (end == 0)
        return 0;
    move(line, rest.left(&part, end + 1), part);
    if ((unsigned)end < rest.buffer->length) {
        move(rest, rest.middle(&part, end + 1, rest.buffer->length - end - 1), part);
    } else
        rest.assign(g_empty_wide_text);
    return 1;
}

extern "C" void __stdcall show_briefing_text(Dialog *dialog, WideText text)
{
    WideText rest;
    WideText part;
    int count = 0;
    int end;
    rest.init();
    RECT place = dialog->control(0x55a)->inner_place();
    ListControl *list = (ListControl *)dialog->control(0x55a);
    list->clear();
    int width = place.right - g_looks[2]->called_font_first(0)->glyphs[' '].glyph_width * 2
                - place.left;
    WideText measured;
    measured.copy_construct(&text);
    if (briefing_is_too_long(measured, width))
        width -= g_looks[10]->width;
    rest.ref(&text);
    for (;;) {
        while ((end = rest.find('\n', -1)) == 0) {
            ByteText none;
            WideText wide;
            WideText shown;
            none.make(g_empty_line);
            none.to_wide(&wide);
            shown.copy(&wide);
            list->add_line(list->texts.count, shown.buffer->text, 0);
            shown.release();
            wide.destroy();
            none.destroy();
            count++;
            move(rest, rest.middle(&part, 1, rest.buffer->length - 1), part);
        }
        if (!take_line(rest, text, end))
            break;
        if (text.buffer->length) {
            int start = 0;
            do {
                WideText line;
                list->add_line(list->texts.count,
                               take_line_called(&line, &text, &start, width, 1)->buffer->text,
                               0);
                line.destroy();
                count++;
            } while (start > 0);
        }
    }
    // The scroll buttons, if there's more than it shows
    ((Control *)dialog->control(0x59b))->enable(0);
    ((Control *)dialog->control(0x59b))->set_shown(count > g_briefing_lines_shown ? 5 : 0);
    ((Control *)dialog->control(0x59c))->enable(1);
    ((Control *)dialog->control(0x59c))->set_shown(count > g_briefing_lines_shown ? 5 : 0);
    rest.destroy();
    text.release();
}

extern "C" WideText *__stdcall take_line_called(WideText *out, WideText *text,
                                                int *start, int width, int fill)
{
    GameFont *font = font_of(g_looks[2]);
    int used = font->glyphs[' '].glyph_width * 2;
    int up_to = 0;                      // how wide it is up to the last space
    int marked = 0;                     // in a mark
    int last = 0;                       // the last space
    int spaces = 0;
    int i;
    for (i = *start; i < (int)text->buffer->length; i++) {
        switch (marked) {
        case 0:
            if (text->own_char(i) == '\n')
                break;
            if (text->own_char(i) == '<') {
                marked = 1;
                break;
            }
            used += font->glyphs[text->own_char(i)].glyph_width;
            if (used >= width) {
                if (text->own_char(i) == ' ') {
                    last = i;
                    up_to = used - font->glyphs[text->own_char(i)].glyph_width;
                }
                int begin = *start;
                *start = last + 1;
                if (last + 1 >= (int)text->buffer->length)
                    *start = -1;
                WideText line;
                WideText first;
                WideText part;
                WideText *made;
                if (fill)
                    made = justify_line(&line, text, begin, last, up_to, spaces, font, width);
                else {
                    first.make(g_briefing_line_start);
                    made = join_wide_texts(&line, &first,
                                           text->middle(&part, begin, last - begin));
                }
                out->buffer = 0;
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
                up_to = used - font->glyphs[text->own_char(i)].glyph_width;
                spaces++;
            }
            break;
        case 1:
            switch (text->own_char(i)) {
            case '<':
                if (i + 1 < (int)text->buffer->length && text->own_char(i + 1) == '>')
                    text->own();
                break;
            case '>':
                if (i + 1 < (int)text->buffer->length && text->own_char(i + 1) == '>')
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
    out->make(g_empty_wide_text);
    return out;
}

extern "C" int __stdcall briefing_is_too_long(WideText text, int width)
{
    WideText rest;
    WideText part;
    int count = 0;
    int end;
    rest.init();
    rest.ref(&text);
    for (;;) {
        while ((end = rest.find('\n', -1)) == 0) {
            if (++count > g_briefing_lines_shown)
                goto more;
            move(rest, rest.middle(&part, 1, rest.buffer->length - 1), part);
        }
        if (!take_line(rest, text, end))
            break;
        if (text.buffer->length) {
            int start = 0;
            do {
                WideText line;
                take_line_called(&line, &text, &start, width, 1);
                line.destroy();
                if (++count > g_briefing_lines_shown)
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

extern "C" WideText *__stdcall justify_line(WideText *out, WideText *text,
                                            int start, int end, int used, int spaces,
                                            GameFont *font, int width)
{
    int missing;
    if (!spaces || (missing = (width - used) / font->glyphs[' '].glyph_width) <= 0) {
        started(out, text, start, end - start);
        return out;
    }
    WideText line;
    line.init();
    int every = spaces / missing;       // one more in every so many
    int more = 1;                       // or this many more in each
    if (every == 0) {
        every = 1;
        more = (missing + spaces - 1) / spaces;
    }
    int at = text->find(' ', start);
    WideText made, first, part;
    first.make(g_briefing_line_start);
    line.ref(join_wide_texts(&made, &first, text->middle(&part, start, at - start + 1)));
    made.destroy();
    first.destroy();
    part.destroy();
    at++;
    int added = 0;
    while (added < missing) {
        int from = at;
        for (int i = 0; i < every; i++) {
            at = text->find(' ', at);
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
