// The statistics' pages made (src/dialog.h's StatisticsPage and
// Class_00734db4): what each shows, where its texts and its bars go, and the
// players' names beside them. src/statistics.cpp has the rest.
#include <string.h>
#include "dialog.h"
#include "dialogtext.h"
#include "globals.h"
#include "index.h"
#include "names.h"

extern "C" float g_screen_scale;        // the interface's scale, across
extern "C" HINSTANCE g_instance;        // the program's texts

extern "C" void __stdcall FUN_00518410(WideText *name, int race);
// The computer's players' picture, the parameters' own: whether there's one
extern "C" int __stdcall FUN_00494330(ByteText *out);
extern "C" ByteText *__cdecl FUN_0051b160(ByteText *out, const char *directory,
                                          const char *name, ...);
// A text cut into lines of a width: how many
extern "C" int __stdcall wrap_text(WideText *text, int width, Look *look, int a,
                                   int b);

#pragma inline_depth(255)

// The larger of two, as the library's max has it
static __forceinline const int &larger_of(const int &a, const int &b) { return a < b ? b : a; }

// --- the players' names ---------------------------------------------------------

STATIC_TEXT(DAT_00780a08, FUN_0051ab80)
extern "C" BYTE LSDAT_007a1ba0;

void Class_00734db4::FUN_0051a880()
{
    RECT picture = { 0, 0, 0, 0 };
    RECT where = { 0, 0, 0, 0 };
    START_STATIC(DAT_00780a08, LSDAT_007a1ba0, 1, FUN_0051ab80)
    Look *look = g_looks[50];
    RECT inside = inner_place();
    int line = look->found_font_called(0)->line();
    int top, height;
    ((StatisticsPage *)field_94->page(0))->FUN_0051f460(&top, &height);
    Look *strip_look = g_looks[57];
    where.left = inside.left;
    where.right = inside.right;
    where.top = top - scaled(4.0f) - size_of(strip_look->height);
    where.bottom = where.top + size_of(strip_look->height);
    TextControl *strip = (TextControl *)allocate_cleared(sizeof(TextControl));
    strip = strip ? strip->construct() : 0;
    strip->LS_00638770(g_empty_text, 0x90000000, &where, this, 0x6042, strip_look);
    picture.left = inside.left - scaled(0.0f);
    picture.right = picture.left + height;
    where.left = picture.right - scaled(-4.0f);
    where.right = (inside.right - inside.left) / 5 + inside.left;
    for (int i = 0; i < field_98.count; i++) {
        picture.top = (height - scaled(-3.0f)) * i + top;
        picture.bottom = picture.top + height;
        where.top = (height - line) / 2 + picture.top;
        where.bottom = where.top + line;
        FUN_0051abb0(&field_98.elements[i], this, &picture);
        DAT_00780a08.ref(&field_98.elements[i].field_11c);
        FUN_00518410(&DAT_00780a08, field_98.elements[i].field_130);
        TextControl *name = (TextControl *)allocate_cleared(sizeof(TextControl));
        name = name ? name->construct() : 0;
        name->make_text(DAT_00780a08.chars(), 0x9000000c, &where, this, 0x6042, look);
        name->control_flags = (field_98.elements[i].field_134 + 1) << 8 | name->control_flags & ~0x3f00;
        name->update();
    }
}

STATIC_TEXT(DAT_00780a00, FUN_0051b1b0)
STATIC_STRING(DAT_007809fc, FUN_0051b180)
extern "C" BYTE DAT_00780a04;

// A text of the program's
static __forceinline void load(ByteText &text, unsigned id, char *buffer)
{
    unsigned length = LoadStringA(g_instance, id, buffer, 255);
    text.make(buffer, length);
}

// The picture of a race's players
static __forceinline void race_picture(WideText &out, unsigned race)
{
    char directory_buffer[256], name_buffer[256];
    ByteText directory, name, file;
    WideText wide;
    load(directory, 0x1000, directory_buffer);
    load(name, race, name_buffer);
    FUN_0051b160(&file, directory.buffer->text, name.buffer->text);
    name.release();
    name.buffer = 0;
    directory.release();
    directory.buffer = 0;
    file.to_wide(&wide);
    out.ref(&wide);
    wide.release();
    wide.buffer = 0;
    file.release();
}

// A player's picture: the player's own, the one the computer's have, or the
// race's
extern "C" void __stdcall FUN_0051abb0(const PartStatistics *part, Dialog *window,
                                       const RECT *where)
{
    START_STATIC(DAT_00780a00, DAT_00780a04, 1, FUN_0051b1b0)
    DAT_00780a00.assign(L"");
    if (memcmp(&part->field_13c, &g_no_guid, sizeof(GUID)) != 0) {
        ByteText file;
        WideText wide;
        g_index.name_of_id(&file, (const GUID *)&part->field_13c);
        file.to_wide(&wide);
        DAT_00780a00.ref(&wide);
        wide.release();
        wide.buffer = 0;
        file.release();
        file.buffer = 0;
    }
    if (!DAT_00780a00.buffer->length && part->field_124) {
        START_STATIC(DAT_007809fc, DAT_00780a04, 2, FUN_0051b180)
        if (FUN_00494330(&DAT_007809fc)) {
            WideText wide;
            DAT_007809fc.to_wide(&wide);
            DAT_00780a00.ref(&wide);
            wide.release();
        }
    }
    if (!DAT_00780a00.buffer->length) {
        switch (part->field_130) {
        case 1:
            race_picture(DAT_00780a00, 0x1006);
            break;
        case 2:
            race_picture(DAT_00780a00, 0x1005);
            break;
        case 3:
            race_picture(DAT_00780a00, 0x1007);
            break;
        default:
            return;
        }
    }
    ImageControl *picture = (ImageControl *)allocate_cleared(sizeof(ImageControl));
    picture = picture ? picture->construct() : 0;
    if (!picture->FUN_0062bec0(DAT_00780a00.chars(), 0x90000032, 0xffff, where, window, 0xffff)
        && picture)
        picture->deleting_destructor(1);
}

// --- where a page's lines go --------------------------------------------------------

void StatisticsPage::FUN_0051f460(int *top, int *height)
{
    Look *look = g_looks[2];
    Look *strip = g_looks[57];
    RECT inside = inner_place();
    int line = look->called_font_first(0)->line();
    int strip_height = size_of(strip->height);
    int from = (line - scaled(-2.0f)) * 2 - scaled(0.0f) - scaled(-4.0f) + strip_height + inside.top;
    *top = from;
    int room = inside.bottom - scaled(2.0f) - from;
    int parts = field_98->count;
    int gap = scaled(3.0f);
    int each = parts > 0 ? (room - gap) / parts : room - gap;
    int least = larger_of(larger_of(scaled(32.0f), line), g_looks[17]->height);
    int most = least - scaled(-3.0f);
    if (each > most)
        each = most;
    *height = each - gap;
}

STATIC_TEXT(DAT_0078097c, FUN_00520480)
extern "C" BYTE DAT_00780980;

static __forceinline int width_of(const WideText &text, Look *look)
{
    SIZE size = measure_text(text.buffer->text, 0, look->found_font_called(0), -1, 0);
    return size.cx;
}

// The bar of a player's number, or none
static __forceinline void add_bar(StatisticsPage *page, RECT &bar, int i, int control, int j)
{
    if (page->graph_lines.elements[i].field_8 & 1) {
        ProgressBar *made = (ProgressBar *)allocate_cleared(sizeof(ProgressBar));
        made = made ? made->construct() : 0;
        made->FUN_00630a10(0x90800000, &bar, page, control + 0x6e80, 0);
        made->set_range(0, 100);
        made->set_value(page->graph_lines.elements[i].field_44.elements[j]);
        page->field_f0.set_at_grow(page->field_f0.count, made);
    } else {
        int index = page->field_f0.count;
        page->field_f0.FUN_006c5cd0(index + 1, -1, 1);
        page->field_f0.elements[index] = 0;
    }
}

// The number itself, in the player's colour
static __forceinline void add_number(StatisticsPage *page, RECT &place, Look *number_look, int i,
                                     int control, int j)
{
    TextControl *number = (TextControl *)allocate_cleared(sizeof(TextControl));
    number = number ? number->construct() : 0;
    // The number of units of a kind the player never had is a dash
    if (page->graph_lines.elements[i].field_8 & 0x20
        && !page->graph_lines.elements[i].field_1c.elements[j])
        DAT_0078097c.assign(L'-');
    else
        format_wide(&DAT_0078097c, L"%d", page->graph_lines.elements[i].field_30.elements[j]);
    number->make_text(DAT_0078097c.chars(), 0x90000001, &place, page, control + 0x6f00,
                      number_look);
    number->control_flags = (page->field_98->elements[j].field_134 + 1) << 8 | number->control_flags & ~0x3f00;
    number->update();
    int index = page->field_dc.count;
    page->field_dc.set_size(index + 1);
    page->field_dc.elements[index] = number;
}

// The place of a column's picture, square and in the middle
static __forceinline void place_picture(RECT &title, int line_height, int width, int x, int middle)
{
    int side = scaled(32.0f);
    if (side >= line_height)
        side = line_height;
    title.left = (width - side) / 2 + x;
    title.right = title.left + side;
    title.top = (line_height - side) / 2 + middle;
    title.bottom = title.top + side;
}

// The place of a column's name, on two lines where it's too wide
static __forceinline void place_name(StatisticsPage *page, RECT &title, Look *look,
                                     int line_height, int i, int width, int y, int middle,
                                     int &column)
{
    if (wrap_text(&DAT_0078097c, width, look, 2, 0) > 1) {
        title.top = y - scaled(0.0f) / 2;
        title.bottom = title.top + line_height * 2;
        if (page->graph_lines.elements[i].field_8 & 0x40) {
            SIZE size = measure_text(DAT_0078097c.chars(), 0, look->found_font_first(0),
                                     -1, 0);
            if (size.cx > width) {
                title.right = size.cx + title.left;
                column = size.cx;
            }
        }
    } else {
        title.top = middle;
        title.bottom = middle + line_height;
    }
}

// The columns counted, the narrow ones of groups and the others, with the greatest number
// of each
static __forceinline void count_columns(StatisticsPage *page, int &columns, int &narrow,
                                        int &most, int &narrow_most)
{
    int i, in_group = 0, left = 0, shown = 0, count = page->graph_lines.count;
    for (i = 0; i < count; i++) {
        if (!page->graph_lines.elements[i].field_4) {
            left = page->graph_lines.elements[i].field_10;
            in_group = 1;
            continue;
        }
        if (!in_group) {
            columns++;
            if (most < page->field_c4.elements[shown])
                most = page->field_c4.elements[shown];
        } else {
            narrow++;
            if (!--left)
                in_group = 0;
            if (narrow_most < page->field_c4.elements[shown])
                narrow_most = page->field_c4.elements[shown];
        }
        shown++;
    }
}

// The names wider than their columns though they're cut in two get what they need, the
// other columns what's left
static __forceinline void share_width(StatisticsPage *page, Look *look, int room, int columns,
                                      int narrow, int narrow_width, int &width)
{
    int wide_width = 0, wide = 0;
    int count = page->graph_lines.count;
    for (int i = 0; i < count; i++) {
        if (!page->graph_lines.elements[i].field_4
            || !(page->graph_lines.elements[i].field_8 & 0x40))
            continue;
        DAT_0078097c.ref(&page->graph_lines.elements[i].field_0);
        if (wrap_text(&DAT_0078097c, width, look, 2, 0) > 1) {
            int needed = width_of(DAT_0078097c, look);
            if (needed > width) {
                wide_width += needed;
                wide++;
            }
        }
    }
    if (wide > 0) {
        width = columns > 0 && columns > wide
                    ? (room - (narrow - 2 + columns) * scaled(3.0f) - narrow_width * narrow - wide_width)
                          / (columns - wide)
                    : 0;
        if (page->field_d8 && width > scaled(100.0f))
            width = scaled(100.0f);
    }
}

// A column for each line, its name above it, or a player's picture, and the
// players' numbers in it, over their bars. The columns that a line without
// numbers of its own names are as narrow as their numbers
void StatisticsPage::FUN_0051f5f0()
{
    START_STATIC(DAT_0078097c, DAT_00780980, 1, FUN_00520480)
    RECT bar = { 0, 0, 0, 0 };
    RECT place = { 0, 0, 0, 0 };
    RECT title = { 0, 0, 0, 0 };
    Look *look = g_looks[2];
    Look *number_look = g_looks[50];
    RECT inside = inner_place();
    int line_height = look->found_font_called(0)->line();
    int number_height = number_look->found_font_called(0)->line();
    int bar_height = g_looks[17]->height;
    int columns = 0, narrow = 0, narrow_most = 0, most = 0;
    count_columns(this, columns, narrow, most, narrow_most);
    int room = inside.right + scaled(-2.0f) * 2 - inside.left;
    int narrow_width;
    if (narrow > 0) {
        format_wide(&DAT_0078097c, L"%d", narrow_most);
        narrow_width = width_of(DAT_0078097c, number_look) - scaled(-3.0f) * 2;
    } else
        narrow_width = 0;
    int width = columns > 0 ? (room - (narrow - 1 + columns) * scaled(3.0f) - narrow_width * narrow)
                                  / columns
                            : 0;
    if (field_d8 && width > scaled(100.0f))
        width = scaled(100.0f);
    format_wide(&DAT_0078097c, L"%d", most);
    int number_width = width_of(DAT_0078097c, number_look) - scaled(-3.0f) * 2;
    share_width(this, look, room, columns, narrow, narrow_width, width);

    int inset = scaled(-2.0f);
    int x = inside.left - inset;
    int y = inside.top - inset;
    int narrow_top = y - scaled(0.0f) + line_height;
    int middle = (narrow_top - y) / 2 + y;
    int top, each;
    FUN_0051f460(&top, &each);
    int column = 0, wanted = 0, control = 0;
    int in_group = 0, left = 0, shown = 0;
    int count = graph_lines.count;
    for (int i = 0; i < count; i++) {
        DAT_0078097c.ref(&graph_lines.elements[i].field_0);
        if (!graph_lines.elements[i].field_4) {
            title.left = x;
            title.right = (narrow_width - scaled(-3.0f)) * graph_lines.elements[i].field_10 - scaled(3.0f)
                + x;
            title.top = y;
            title.bottom = y + line_height;
            left = graph_lines.elements[i].field_10;
            in_group = 1;
        } else if (!in_group) {
            column = width;
            wanted = number_width;
            if (!(graph_lines.elements[i].field_8 & 8)) {
                title.left = x;
                title.right = x + width;
                place_name(this, title, look, line_height, i, width, y, middle, column);
            } else {
                place_picture(title, line_height, width, x, middle);
            }
        } else {
            column = narrow_width;
            wanted = narrow_width;
            title.left = x;
            title.right = x + narrow_width;
            title.top = narrow_top;
            title.bottom = narrow_top + line_height;
            if (!--left)
                in_group = 0;
        }
        if (!(graph_lines.elements[i].field_8 & 8)) {
            TextControl *name = (TextControl *)allocate_cleared(sizeof(TextControl));
            name = name ? name->construct() : 0;
            name->make_text(DAT_0078097c.chars(), 0x90000001, &title, this, 0x6042, look);
        } else
            FUN_0051abb0(&field_98->elements[graph_lines.elements[i].field_18], this, &title);
        if (!graph_lines.elements[i].field_4)
            continue;
        bar.left = x;
        bar.right = x + column;
        place.left = (column - wanted) / 2 + x;
        place.right = place.left + wanted;
        int parts = field_98->count;
        for (int j = 0; j < parts; j++, control++) {
            int from = (each - scaled(-3.0f)) * j + top;
            bar.top = (each - bar_height) / 2 + from;
            bar.bottom = bar.top + bar_height;
            place.top = (each - number_height) / 2 + from;
            place.bottom = place.top + each;
            graph_lines.elements[i].field_1c.add_sized(FUN_0051f140(j, graph_lines.elements[i].field_c));
            if (graph_lines.elements[i].field_8 & 4)
                graph_lines.elements[i].field_30.add_sized(0);
            else
                graph_lines.elements[i].field_30.add_sized(graph_lines.elements[i].field_1c.elements[j]);
            if (graph_lines.elements[i].field_8 & 2) {
                graph_lines.elements[i].field_44.add_sized(0);
            } else if (graph_lines.elements[i].field_8 & 0x10) {
                int whole = graph_lines.elements[graph_lines.elements[i].field_14].field_1c.elements[j];
                if (whole > 0)
                    graph_lines.elements[i].field_44.add_sized(graph_lines.elements[i].field_1c.elements[j] * 100
                                                               / whole);
                else
                    graph_lines.elements[i].field_44.add_sized(0);
            } else {
                int whole = field_c4.elements[shown];
                if (whole > 0)
                    graph_lines.elements[i].field_44.add_sized(graph_lines.elements[i].field_1c.elements[j] * 100
                                                               / whole);
                else
                    graph_lines.elements[i].field_44.add_sized(0);
            }
            add_bar(this, bar, i, control, j);
            add_number(this, place, number_look, i, control, j);
        }
        x += column - scaled(-3.0f);
        shown++;
    }
}

// --- what the pages show --------------------------------------------------------------

STATIC_TEXT(DAT_007809f4, FUN_0051ee50)
STATIC_TEXT(DAT_007809f0, FUN_0051ee20)
STATIC_TEXT(DAT_007809ec, FUN_0051edf0)
STATIC_TEXT(DAT_007809e8, FUN_0051edc0)
STATIC_TEXT(DAT_007809e4, FUN_0051ed90)
STATIC_TEXT(DAT_007809e0, FUN_0051ed60)
STATIC_TEXT(DAT_007809dc, FUN_0051ed30)
STATIC_TEXT(DAT_007809d8, FUN_0051ed00)
STATIC_TEXT(DAT_007809d0, FUN_0051ecd0)
STATIC_TEXT(DAT_007809cc, FUN_0051eca0)
STATIC_TEXT(DAT_007809c8, FUN_0051ec70)
STATIC_TEXT(DAT_007809c4, FUN_0051ec40)
STATIC_TEXT(DAT_007809c0, FUN_0051ec10)
STATIC_TEXT(DAT_007809bc, FUN_0051ebe0)
STATIC_TEXT(DAT_007809b8, FUN_0051ebb0)
STATIC_TEXT(DAT_007809b4, FUN_0051eb80)
STATIC_TEXT(DAT_007809ac, FUN_0051eb50)
STATIC_TEXT(DAT_007809a8, FUN_0051eb20)
STATIC_TEXT(DAT_007809a4, FUN_0051eaf0)
STATIC_TEXT(DAT_007809a0, FUN_0051eac0)
STATIC_TEXT(DAT_0078099c, FUN_0051ea90)
STATIC_TEXT(DAT_00780998, FUN_0051ea60)
STATIC_TEXT(DAT_00780994, FUN_0051ea30)
STATIC_TEXT(DAT_00780990, FUN_0051ea00)
STATIC_TEXT(LSDAT_007a1b1c, FUN_0051e9d0)
STATIC_TEXT(LSDAT_007a1b18, FUN_0051e9a0)
extern "C" BYTE DAT_007809f8, DAT_007809d4, DAT_007809b0, DAT_0078098c;

// Words copied (MFC's Copy)
static __forceinline void copy_words(NumberArray &to, const NumberArray &from)
{
    to.FUN_006c5cd0(from.count, -1, 1);
    int *word = to.elements;
    const int *other = from.elements;
    for (int count = from.count; count; count--)
        *word++ = *other++;
}

// A line as it's made, let go of once it's been added
struct New_line {
    int field_0[sizeof(Type_00734f00) / sizeof(int)];

    __forceinline Type_00734f00 &line() { return *(Type_00734f00 *)field_0; }
    __forceinline New_line(const WideText *text, int shown, unsigned bits, int what,
                           int names, int whole, int player)
    {
        line().field_0.init();
        start_empty(line().field_1c, &Class_0072b6b0::vftable);
        start_empty(line().field_30, &Class_0072b6b0::vftable);
        start_empty(line().field_44, &Class_0072b6b0::vftable);
        if (text)
            line().field_0.ref(text);
        line().field_4 = shown;
        line().field_8 = bits;
        line().field_c = what;
        line().field_10 = names;
        line().field_14 = whole;
        line().field_18 = player;
    }
    __forceinline ~New_line()
    {
        ((SortedNumberArray *)&line().field_44)->destruct();
        ((SortedNumberArray *)&line().field_30)->destruct();
        ((SortedNumberArray *)&line().field_1c)->destruct();
        line().field_0.release();
        line().field_0.buffer = 0;
    }
};

// A line added at a page's end. Its bars' numbers aren't copied
static __forceinline void add_line(Class_00734f00 &lines, New_line &made)
{
    Type_00734f00 &line = made.line();
    int index = lines.count;
    lines.FUN_00525f80(index + 1, -1, 1);
    Type_00734f00 &added = lines.elements[index];
    added.field_0.ref(&line.field_0);
    added.field_4 = line.field_4;
    added.field_8 = line.field_8;
    added.field_c = line.field_c;
    added.field_10 = line.field_10;
    added.field_14 = line.field_14;
    added.field_18 = line.field_18;
    copy_words(added.field_1c, line.field_1c);
    copy_words(added.field_30, line.field_30);
}
#ifdef PORT
static __forceinline void add_line(Class_00734f00 &lines, New_line &&made) { add_line(lines, made); }
#endif

// The most of a number that a player has
static __forceinline int most_of(StatisticsPage *page, int what)
{
    int most = 0;
    int parts = page->field_98->count;
    for (int i = 0; i < parts; i++) {
        int number = page->FUN_0051f140(i, what);
        if (number > most)
            most = number;
    }
    return most;
}

#define TAB(string, guard, bit, destroyed, key)                                 \
    START_STATIC(string, guard, bit, destroyed)                                 \
    look_up(string, key);                                                       \
    name.ref(&string);

// The units built, destroyed and lost, and those there are by their experience
static __forceinline void add_unit_lines(StatisticsPage *page, unsigned &bits, int &i)
{
    START_STATIC(DAT_007809a0, DAT_007809b0, 8, FUN_0051eac0)
    START_STATIC(DAT_0078099c, DAT_007809b0, 0x10, FUN_0051ea90)
    START_STATIC(DAT_00780998, DAT_007809b0, 0x20, FUN_0051ea60)
    START_STATIC(DAT_00780994, DAT_007809b0, 0x40, FUN_0051ea30)
    START_STATIC(DAT_00780990, DAT_007809b0, 0x80, FUN_0051ea00)
    if (!DAT_007809a0.buffer->length) {
        look_up_text(&DAT_007809a0, "translateStatisticsUnitsBuild");
        look_up_text(&DAT_0078099c, "translateStatisticsUnitsDestroyed");
        look_up_text(&DAT_00780998, "translateStatisticsUnitsLost");
        look_up_text(&DAT_00780994, "translateStatisticsExperience");
    }
    bits |= 4;
    add_line(page->graph_lines, New_line(&DAT_007809a0, 1, bits, 2, 0, -1, -1));
    add_line(page->graph_lines, New_line(&DAT_0078099c, 1, bits, 56, 0, -1, -1));
    add_line(page->graph_lines, New_line(&DAT_00780998, 1, bits, 13, 0, -1, -1));
    // The vehicles by experience: nine columns under one name
    add_line(page->graph_lines, New_line(&DAT_00780994, 0, 0, -1, 9, -1, -1));
    for (i = 14; i < 23; i++) {
        format_wide(&DAT_007809f4, L"%d", i - 14);
        add_line(page->graph_lines, New_line(&DAT_007809f4, 1, 0x24, i, 0, -1, -1));
    }
    page->field_d8 = 0;
}

// The money mined, what it was spent on, and what was given or sent away
static __forceinline void add_money_lines(StatisticsPage *page, unsigned &bits, int &whole)
{
    START_STATIC(DAT_007809c4, DAT_007809d4, 8, FUN_0051ec40)
    START_STATIC(DAT_007809c0, DAT_007809d4, 0x10, FUN_0051ec10)
    START_STATIC(DAT_007809bc, DAT_007809d4, 0x20, FUN_0051ebe0)
    START_STATIC(DAT_007809b8, DAT_007809d4, 0x40, FUN_0051ebb0)
    START_STATIC(DAT_007809b4, DAT_007809d4, 0x80, FUN_0051eb80)
    START_STATIC(DAT_007809ac, DAT_007809b0, 1, FUN_0051eb50)
    START_STATIC(DAT_007809a8, DAT_007809b0, 2, FUN_0051eb20)
    START_STATIC(DAT_007809a4, DAT_007809b0, 4, FUN_0051eaf0)
    if (!DAT_007809c4.buffer->length) {
        look_up_text(&DAT_007809c4, "translateStatisticsMoneyTotal");
        look_up_text(&DAT_007809c0, "translateStatisticsMoneySpent");
        look_up_text(&DAT_007809bc, "translateStatisticsBuildingsCost");
        look_up_text(&DAT_007809b8, "translateStatisticsUnitsCost");
        look_up_text(&DAT_007809b4, "translateStatisticsResearchesCost");
        look_up_text(&DAT_007809ac, "translateStatisticsAmmoCost");
        look_up_text(&DAT_007809a8, "translateStatisticsMoneyGiven");
        look_up_text(&DAT_007809a4, "translateStatisticsMoneySentToBase");
    }
    // The bars of what the money went on are parts of what was spent
    bits |= 4;
    add_line(page->graph_lines, New_line(&DAT_007809c0, 1, bits, 6, 0, -1, -1));
    whole = page->graph_lines.count - 1;
    bits |= 0x10;
    add_line(page->graph_lines, New_line(&DAT_007809bc, 1, bits, 7, 0, whole, -1));
    add_line(page->graph_lines, New_line(&DAT_007809b8, 1, bits, 8, 0, whole, -1));
    add_line(page->graph_lines, New_line(&DAT_007809b4, 1, bits, 9, 0, whole, -1));
    if (most_of(page, 10) > 0)
        add_line(page->graph_lines, New_line(&DAT_007809ac, 1, bits, 10, 0, whole, -1));
    if (most_of(page, 11) > 0)
        add_line(page->graph_lines, New_line(&DAT_007809a8, 1, bits, 11, 0, whole, -1));
    if (most_of(page, 12) > 0)
        add_line(page->graph_lines, New_line(&DAT_007809a4, 1, bits, 12, 0, whole, -1));
    page->field_d8 = 0;
}

// A line summed over the players, and the most of them
static __forceinline void add_up(StatisticsPage *page, int what)
{
    int all = 0, most = 0;
    int parts = page->field_98->count;
    for (int j = 0; j < parts; j++) {
        int number = page->FUN_0051f140(j, what);
        all += number;
        if (number > most)
            most = number;
    }
    page->field_b0.add(all);
    page->field_c4.add(most);
}

int StatisticsPage::FUN_0051b3c0(TabControl *tabs, int index, int kind)
{
    WideText name;
    name.init();
    RECT rect = { 0, 0, 0, 0 };
    START_STATIC(DAT_007809f4, DAT_007809f8, 1, FUN_0051ee50)
    field_94 = kind;
    tabs->place_inside_frame(&rect);
    FUN_0063a510(0x10000001, &rect, 0);
    switch (field_94) {
    case 0:
        TAB(DAT_007809f0, DAT_007809f8, 2, FUN_0051ee20, "translateStatisticsTabSummary")
        break;
    case 1:
        TAB(DAT_007809ec, DAT_007809f8, 4, FUN_0051edf0, "translateStatisticsTabMoney")
        break;
    case 2:
        TAB(DAT_007809e8, DAT_007809f8, 8, FUN_0051edc0, "translateStatisticsTabUnitsStat")
        break;
    case 3:
        TAB(DAT_007809e4, DAT_007809f8, 0x10, FUN_0051ed90, "translateStatisticsTabUnits")
        break;
    case 4:
        TAB(DAT_007809e0, DAT_007809f8, 0x20, FUN_0051ed60, "translateStatisticsTabBuildings")
        break;
    }
    if (!tabs->insert_page(index, this, name.chars(), 0)) {
        name.release();
        return 0;
    }
    // Bars too unless there are too many players
    unsigned bits = field_98->count > 4 ? 0 : 3;
    int i, whole;
    switch (field_94) {
    case 0:
        START_STATIC(DAT_007809dc, DAT_007809f8, 0x40, FUN_0051ed30)
        START_STATIC(DAT_007809d8, DAT_007809f8, 0x80, FUN_0051ed00)
        START_STATIC(DAT_007809d0, DAT_007809d4, 1, FUN_0051ecd0)
        START_STATIC(DAT_007809cc, DAT_007809d4, 2, FUN_0051eca0)
        START_STATIC(DAT_007809c8, DAT_007809d4, 4, FUN_0051ec70)
        if (!DAT_007809dc.buffer->length) {
            look_up_text(&DAT_007809dc, "translateStatisticsHarvestedMoney");
            look_up_text(&DAT_007809d8, "translateStatisticsBuildings");
            look_up_text(&DAT_007809d0, "translateStatisticsUnits");
            look_up_text(&DAT_007809cc, "translateStatisticsResearches");
            look_up_text(&DAT_007809c8, "translateStatisticsTotalScore");
        }
        bits |= 4;
        add_line(graph_lines, New_line(&DAT_007809dc, 1, bits, 0, 0, -1, -1));
        add_line(graph_lines, New_line(&DAT_007809d8, 1, bits, 1, 0, -1, -1));
        add_line(graph_lines, New_line(&DAT_007809d0, 1, bits, 2, 0, -1, -1));
        add_line(graph_lines, New_line(&DAT_007809cc, 1, bits, 3, 0, -1, -1));
        add_line(graph_lines, New_line(&DAT_007809c8, 1, bits, 4, 0, -1, -1));
        field_d8 = 0;
        break;
    case 1:
        add_money_lines(this, bits, whole);
        break;
    case 2:
        add_unit_lines(this, bits, i);
        break;
    case 3:
        for (i = 0; i < field_98->count; i++)
            add_line(graph_lines, New_line(0, 1, 0x2c, i + 40, 0, -1, i));
        START_STATIC(LSDAT_007a1b1c, DAT_0078098c, 1, FUN_0051e9d0)
        look_up(LSDAT_007a1b1c, "translateStatisticsDestroyedTotal");
        add_line(graph_lines, New_line(&LSDAT_007a1b1c, 1, bits | 0x44, 56, 0, -1, -1));
        field_d8 = 1;
        break;
    case 4:
        for (i = 0; i < field_98->count; i++) {
            format_wide(&DAT_007809f4, L"%d", i);
            add_line(graph_lines, New_line(0, 1, 0x2c, i + 23, 0, -1, i));
        }
        START_STATIC(LSDAT_007a1b18, DAT_0078098c, 2, FUN_0051e9a0)
        look_up(LSDAT_007a1b18, "translateStatisticsDestroyedTotal");
        add_line(graph_lines, New_line(&LSDAT_007a1b18, 1, bits | 0x44, 39, 0, -1, -1));
        field_d8 = 1;
        break;
    }
    int lines = graph_lines.count;
    for (i = 0; i < lines; i++) {
        if (!graph_lines.elements[i].field_4)
            continue;
        int what = graph_lines.elements[i].field_c;
        add_up(this, what);
    }
    FUN_0051f5f0();
    name.release();
    return 1;
}
