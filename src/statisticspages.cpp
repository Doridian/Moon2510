// The statistics' pages made (src/dialog.h's StatisticsPage and
// StatisticsDialog): what each shows, where its texts and its bars go, and the
// players' names beside them. src/statistics.cpp has the rest.
#include <string.h>
#include "dialog.h"
#include "dialogtext.h"
#include "globals.h"
#include "index.h"
#include "names.h"
#include "controlflags.h"

extern "C" HINSTANCE g_instance;        // the program's texts

extern "C" void __stdcall name_by_race(WideText *name, int race);
// The computer's players' picture, the parameters' own: whether there's one
extern "C" int __stdcall find_picture_file(ByteText *out);
extern "C" ByteText *__cdecl join_path_called(ByteText *out, const char *directory,
                                              const char *name, ...);
// A text cut into lines of a width: how many
extern "C" int __stdcall wrap_text(WideText *text, int width, Look *look, int most,
                                   int b);

#pragma inline_depth(255)

// The larger of two, as the library's max has it
static __forceinline const int &larger_of(const int &first,
                                          const int &second) { return first < second ? second : first; }

// --- the players' names ---------------------------------------------------------

STATIC_TEXT(g_player_name_text, destruct_player_name_text)
extern "C" BYTE g_show_player_names_statics;

void StatisticsDialog::show_player_names()
{
    RECT picture = { 0, 0, 0, 0 };
    RECT where = { 0, 0, 0, 0 };
    START_STATIC(g_player_name_text, g_show_player_names_statics, 1, destruct_player_name_text)
    Look *look = g_looks[50];
    RECT inside = inner_place();
    int line = look->found_font_called(0)->line();
    int top, height;
    ((StatisticsPage *)tabs->page(0))->find_line_places(&top, &height);
    Look *strip_look = g_looks[57];
    where.left = inside.left;
    where.right = inside.right;
    where.top = top - scaled(4.0f) - size_of(strip_look->height);
    where.bottom = where.top + size_of(strip_look->height);
    TextControl *strip = (TextControl *)allocate_cleared(sizeof(TextControl));
    strip = strip ? strip->construct() : 0;
    strip->make_byte_text(g_empty_text, 0x90000000, &where, this, 0x6042, strip_look);
    picture.left = inside.left - scaled(0.0f);
    picture.right = picture.left + height;
    where.left = picture.right - scaled(-4.0f);
    where.right = (inside.right - inside.left) / 5 + inside.left;
    for (int i = 0; i < statistics.count; i++) {
        picture.top = (height - scaled(-3.0f)) * i + top;
        picture.bottom = picture.top + height;
        where.top = (height - line) / 2 + picture.top;
        where.bottom = where.top + line;
        show_player_picture(&statistics.elements[i], this, &picture);
        g_player_name_text.ref(&statistics.elements[i].player_name);
        name_by_race(&g_player_name_text, statistics.elements[i].race);
        TextControl *name = (TextControl *)allocate_cleared(sizeof(TextControl));
        name = name ? name->construct() : 0;
        name->make_text(g_player_name_text.chars(), 0x9000000c, &where, this, 0x6042, look);
        name->control_flags = (statistics.elements[i].player_colour + 1) << 8
                              | name->control_flags & ~CONTROL_VARIANT;
        name->update();
    }
}

STATIC_TEXT(g_player_picture_name_text, destruct_player_picture_name_text)
STATIC_STRING(g_player_picture_name, destruct_player_picture_name)
extern "C" BYTE g_show_player_picture_statics;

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
    join_path_called(&file, directory.buffer->text, name.buffer->text);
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
extern "C" void __stdcall show_player_picture(const PartStatistics *part, Dialog *window,
                                              const RECT *where)
{
    START_STATIC(g_player_picture_name_text, g_show_player_picture_statics, 1,
                 destruct_player_picture_name_text)
    g_player_picture_name_text.assign(L"");
    if (memcmp(&part->picture, &g_no_guid, sizeof(GUID)) != 0) {
        ByteText file;
        WideText wide;
        g_index.name_of_id(&file, (const GUID *)&part->picture);
        file.to_wide(&wide);
        g_player_picture_name_text.ref(&wide);
        wide.release();
        wide.buffer = 0;
        file.release();
        file.buffer = 0;
    }
    if (!g_player_picture_name_text.buffer->length && part->player_is_shown) {
        START_STATIC(g_player_picture_name, g_show_player_picture_statics, 2, destruct_player_picture_name)
        if (find_picture_file(&g_player_picture_name)) {
            WideText wide;
            g_player_picture_name.to_wide(&wide);
            g_player_picture_name_text.ref(&wide);
            wide.release();
        }
    }
    if (!g_player_picture_name_text.buffer->length) {
        switch (part->race) {
        case 1:
            race_picture(g_player_picture_name_text, 0x1006);
            break;
        case 2:
            race_picture(g_player_picture_name_text, 0x1005);
            break;
        case 3:
            race_picture(g_player_picture_name_text, 0x1007);
            break;
        default:
            return;
        }
    }
    ImageControl *picture = (ImageControl *)allocate_cleared(sizeof(ImageControl));
    picture = picture ? picture->construct() : 0;
    if (!picture->make_image_by_name(g_player_picture_name_text.chars(), 0x90000032, 0xffff, where, window,
                                     0xffff)
        && picture)
        picture->deleting_destructor(1);
}

// --- where a page's lines go --------------------------------------------------------

void StatisticsPage::find_line_places(int *top, int *height)
{
    Look *look = g_looks[2];
    Look *strip = g_looks[57];
    RECT inside = inner_place();
    int line = look->called_font_first(0)->line();
    int strip_height = size_of(strip->height);
    int from = (line - scaled(-2.0f)) * 2 - scaled(0.0f) - scaled(-4.0f) + strip_height + inside.top;
    *top = from;
    int room = inside.bottom - scaled(2.0f) - from;
    int parts = statistics->count;
    int gap = scaled(3.0f);
    int each = parts > 0 ? (room - gap) / parts : room - gap;
    int least = larger_of(larger_of(scaled(32.0f), line), g_looks[17]->height);
    int most = least - scaled(-3.0f);
    if (each > most)
        each = most;
    *height = each - gap;
}

STATIC_TEXT(g_widest_number_text, destruct_widest_number_text)
extern "C" BYTE g_make_lines_statics;

static __forceinline int width_of(const WideText &text, Look *look)
{
    SIZE size = measure_text(text.buffer->text, 0, look->found_font_called(0), -1, 0);
    return size.cx;
}

// The bar of a player's number, or none
static __forceinline void add_bar(StatisticsPage *page, RECT &bar, int line, int control, int player)
{
    if (page->graph_lines.elements[line].line_bits & 1) {
        ProgressBar *made = (ProgressBar *)allocate_cleared(sizeof(ProgressBar));
        made = made ? made->construct() : 0;
        made->make_progress_bar(0x90800000, &bar, page, control + 0x6e80, 0);
        made->set_range(0, 100);
        made->set_value(page->graph_lines.elements[line].grown_shares.elements[player]);
        page->bars.set_at_grow(page->bars.count, made);
    } else {
        int index = page->bars.count;
        page->bars.set_size_called(index + 1, -1, 1);
        page->bars.elements[index] = 0;
    }
}

// The number itself, in the player's colour
static __forceinline void add_number(StatisticsPage *page, RECT &place, Look *number_look, int line,
                                     int control, int player)
{
    TextControl *number = (TextControl *)allocate_cleared(sizeof(TextControl));
    number = number ? number->construct() : 0;
    // The number of units of a kind the player never had is a dash
    if (page->graph_lines.elements[line].line_bits & 0x20
        && !page->graph_lines.elements[line].numbers.elements[player])
        g_widest_number_text.assign(L'-');
    else
        format_wide(&g_widest_number_text, L"%d",
                    page->graph_lines.elements[line].grown_numbers.elements[player]);
    number->make_text(g_widest_number_text.chars(), 0x90000001, &place, page, control + 0x6f00,
                      number_look);
    number->control_flags = (page->statistics->elements[player].player_colour + 1) << 8
                            | number->control_flags & ~CONTROL_VARIANT;
    number->update();
    int index = page->texts.count;
    page->texts.set_size(index + 1);
    page->texts.elements[index] = number;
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
                                     int line_height, int line, int width, int y, int middle,
                                     int &column)
{
    if (wrap_text(&g_widest_number_text, width, look, 2, 0) > 1) {
        title.top = y - scaled(0.0f) / 2;
        title.bottom = title.top + line_height * 2;
        if (page->graph_lines.elements[line].line_bits & 0x40) {
            SIZE size = measure_text(g_widest_number_text.chars(), 0, look->found_font_first(0),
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
        if (!page->graph_lines.elements[i].is_shown) {
            left = page->graph_lines.elements[i].group_columns;
            in_group = 1;
            continue;
        }
        if (!in_group) {
            columns++;
            if (most < page->greatest_numbers.elements[shown])
                most = page->greatest_numbers.elements[shown];
        } else {
            narrow++;
            if (!--left)
                in_group = 0;
            if (narrow_most < page->greatest_numbers.elements[shown])
                narrow_most = page->greatest_numbers.elements[shown];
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
        if (!page->graph_lines.elements[i].is_shown
            || !(page->graph_lines.elements[i].line_bits & 0x40))
            continue;
        g_widest_number_text.ref(&page->graph_lines.elements[i].text);
        if (wrap_text(&g_widest_number_text, width, look, 2, 0) > 1) {
            int needed = width_of(g_widest_number_text, look);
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
        if (page->narrow_columns && width > scaled(100.0f))
            width = scaled(100.0f);
    }
}

// A column for each line, its name above it, or a player's picture, and the
// players' numbers in it, over their bars. The columns that a line without
// numbers of its own names are as narrow as their numbers
void StatisticsPage::make_lines()
{
    START_STATIC(g_widest_number_text, g_make_lines_statics, 1, destruct_widest_number_text)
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
        format_wide(&g_widest_number_text, L"%d", narrow_most);
        narrow_width = width_of(g_widest_number_text, number_look) - scaled(-3.0f) * 2;
    } else
        narrow_width = 0;
    int width = columns > 0 ? (room - (narrow - 1 + columns) * scaled(3.0f) - narrow_width * narrow)
                                  / columns
                            : 0;
    if (narrow_columns && width > scaled(100.0f))
        width = scaled(100.0f);
    format_wide(&g_widest_number_text, L"%d", most);
    int number_width = width_of(g_widest_number_text, number_look) - scaled(-3.0f) * 2;
    share_width(this, look, room, columns, narrow, narrow_width, width);

    int inset = scaled(-2.0f);
    int x = inside.left - inset;
    int y = inside.top - inset;
    int narrow_top = y - scaled(0.0f) + line_height;
    int middle = (narrow_top - y) / 2 + y;
    int top, each;
    find_line_places(&top, &each);
    int column = 0, wanted = 0, control = 0;
    int in_group = 0, left = 0, shown = 0;
    int count = graph_lines.count;
    for (int i = 0; i < count; i++) {
        g_widest_number_text.ref(&graph_lines.elements[i].text);
        if (!graph_lines.elements[i].is_shown) {
            title.left = x;
            title.right = (narrow_width - scaled(-3.0f)) * graph_lines.elements[i].group_columns
                - scaled(3.0f)
                + x;
            title.top = y;
            title.bottom = y + line_height;
            left = graph_lines.elements[i].group_columns;
            in_group = 1;
        } else if (!in_group) {
            column = width;
            wanted = number_width;
            if (!(graph_lines.elements[i].line_bits & 8)) {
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
        if (!(graph_lines.elements[i].line_bits & 8)) {
            TextControl *name = (TextControl *)allocate_cleared(sizeof(TextControl));
            name = name ? name->construct() : 0;
            name->make_text(g_widest_number_text.chars(), 0x90000001, &title, this, 0x6042, look);
        } else
            show_player_picture(&statistics->elements[graph_lines.elements[i].statistics_index], this,
                                &title);
        if (!graph_lines.elements[i].is_shown)
            continue;
        bar.left = x;
        bar.right = x + column;
        place.left = (column - wanted) / 2 + x;
        place.right = place.left + wanted;
        int parts = statistics->count;
        for (int j = 0; j < parts; j++, control++) {
            int from = (each - scaled(-3.0f)) * j + top;
            bar.top = (each - bar_height) / 2 + from;
            bar.bottom = bar.top + bar_height;
            place.top = (each - number_height) / 2 + from;
            place.bottom = place.top + each;
            graph_lines.elements[i].numbers.add_sized(number_of(j, graph_lines.elements[i].number_kind));
            if (graph_lines.elements[i].line_bits & 4)
                graph_lines.elements[i].grown_numbers.add_sized(0);
            else
                graph_lines.elements[i].grown_numbers.add_sized(graph_lines.elements[i].numbers.elements[j]);
            if (graph_lines.elements[i].line_bits & 2) {
                graph_lines.elements[i].grown_shares.add_sized(0);
            } else if (graph_lines.elements[i].line_bits & 0x10) {
                int whole = graph_lines.elements[graph_lines.elements[i].whole_line].numbers.elements[j];
                if (whole > 0)
                    graph_lines.elements[i].grown_shares.add_sized(graph_lines.elements[i].numbers.elements[j] * 100
                                                                   / whole);
                else
                    graph_lines.elements[i].grown_shares.add_sized(0);
            } else {
                int whole = greatest_numbers.elements[shown];
                if (whole > 0)
                    graph_lines.elements[i].grown_shares.add_sized(graph_lines.elements[i].numbers.elements[j] * 100
                                                                   / whole);
                else
                    graph_lines.elements[i].grown_shares.add_sized(0);
            }
            add_bar(this, bar, i, control, j);
            add_number(this, place, number_look, i, control, j);
        }
        x += column - scaled(-3.0f);
        shown++;
    }
}

// --- what the pages show --------------------------------------------------------------

STATIC_TEXT(g_statistics_column_number_text, destruct_statistics_column_number_text)
STATIC_TEXT(g_statistics_tab_summary_text, destruct_statistics_tab_summary_text)
STATIC_TEXT(g_statistics_tab_money_text, destruct_statistics_tab_money_text)
STATIC_TEXT(g_statistics_tab_units_stat_text, destruct_statistics_tab_units_stat_text)
STATIC_TEXT(g_statistics_tab_units_text, destruct_statistics_tab_units_text)
STATIC_TEXT(g_statistics_tab_buildings_text, destruct_statistics_tab_buildings_text)
STATIC_TEXT(g_statistics_harvested_money_text, destruct_statistics_harvested_money_text)
STATIC_TEXT(g_statistics_buildings_text, destruct_statistics_buildings_text)
STATIC_TEXT(g_statistics_units_text, destruct_statistics_units_text)
STATIC_TEXT(g_statistics_researches_text, destruct_statistics_researches_text)
STATIC_TEXT(g_statistics_total_score_text, destruct_statistics_total_score_text)
STATIC_TEXT(g_statistics_money_total_text, destruct_statistics_money_total_text)
STATIC_TEXT(g_statistics_money_spent_text, destruct_statistics_money_spent_text)
STATIC_TEXT(g_statistics_buildings_cost_text, destruct_statistics_buildings_cost_text)
STATIC_TEXT(g_statistics_units_cost_text, destruct_statistics_units_cost_text)
STATIC_TEXT(g_statistics_researches_cost_text, destruct_statistics_researches_cost_text)
STATIC_TEXT(g_statistics_ammo_cost_text, destruct_statistics_ammo_cost_text)
STATIC_TEXT(g_statistics_money_given_text, destruct_statistics_money_given_text)
STATIC_TEXT(g_statistics_money_sent_to_base_text, destruct_statistics_money_sent_to_base_text)
STATIC_TEXT(g_statistics_units_build_text, destruct_statistics_units_build_text)
STATIC_TEXT(g_statistics_units_destroyed_text, destruct_statistics_units_destroyed_text)
STATIC_TEXT(g_statistics_units_lost_text, destruct_statistics_units_lost_text)
STATIC_TEXT(g_statistics_experience_text, destruct_statistics_experience_text)
STATIC_TEXT(g_statistics_unfilled_text, destruct_statistics_unfilled_text)
STATIC_TEXT(g_statistics_destroyed_total_in_statisticspages_1_text,
            destruct_statistics_destroyed_total_in_statisticspages_1_text)
STATIC_TEXT(g_statistics_destroyed_total_in_statisticspages_2_text,
            destruct_statistics_destroyed_total_in_statisticspages_2_text)
extern "C" BYTE g_make_statistics_page_statics, g_make_statistics_page_statics_2,
g_make_statistics_page_statics_3, g_make_statistics_page_statics_4;

// Words copied (MFC's Copy)
static __forceinline void copy_words(NumberArray &to, const NumberArray &from)
{
    to.set_size_called(from.count, -1, 1);
    int *word = to.elements;
    const int *other = from.elements;
    for (int count = from.count; count; count--)
        *word++ = *other++;
}

// A line as it's made, let go of once it's been added
struct New_line {
    int field_0[sizeof(GraphLine) / sizeof(int)];

    __forceinline GraphLine &line() { return *(GraphLine *)field_0; }
    __forceinline New_line(const WideText *text, int shown, unsigned bits, int what,
                           int names, int whole, int player)
    {
        line().text.init();
        start_empty(line().numbers, &NumberArrayBase::vftable);
        start_empty(line().grown_numbers, &NumberArrayBase::vftable);
        start_empty(line().grown_shares, &NumberArrayBase::vftable);
        if (text)
            line().text.ref(text);
        line().is_shown = shown;
        line().line_bits = bits;
        line().number_kind = what;
        line().group_columns = names;
        line().whole_line = whole;
        line().statistics_index = player;
    }
    __forceinline ~New_line()
    {
        ((SortedNumberArray *)&line().grown_shares)->destruct();
        ((SortedNumberArray *)&line().grown_numbers)->destruct();
        ((SortedNumberArray *)&line().numbers)->destruct();
        line().text.release();
        line().text.buffer = 0;
    }
};

// A line added at a page's end. Its bars' numbers aren't copied
static __forceinline void add_line(GraphLineArray &lines, New_line &made)
{
    GraphLine &line = made.line();
    int index = lines.count;
    lines.set_size(index + 1, -1, 1);
    GraphLine &added = lines.elements[index];
    added.text.ref(&line.text);
    added.is_shown = line.is_shown;
    added.line_bits = line.line_bits;
    added.number_kind = line.number_kind;
    added.group_columns = line.group_columns;
    added.whole_line = line.whole_line;
    added.statistics_index = line.statistics_index;
    copy_words(added.numbers, line.numbers);
    copy_words(added.grown_numbers, line.grown_numbers);
}
#ifdef PORT
static __forceinline void add_line(GraphLineArray &lines, New_line &&made) { add_line(lines, made); }
#endif

// The most of a number that a player has
static __forceinline int most_of(StatisticsPage *page, int what)
{
    int most = 0;
    int parts = page->statistics->count;
    for (int i = 0; i < parts; i++) {
        int number = page->number_of(i, what);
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
    START_STATIC(g_statistics_units_build_text, g_make_statistics_page_statics_3, 8,
                 destruct_statistics_units_build_text)
    START_STATIC(g_statistics_units_destroyed_text, g_make_statistics_page_statics_3, 0x10,
                 destruct_statistics_units_destroyed_text)
    START_STATIC(g_statistics_units_lost_text, g_make_statistics_page_statics_3, 0x20,
                 destruct_statistics_units_lost_text)
    START_STATIC(g_statistics_experience_text, g_make_statistics_page_statics_3, 0x40,
                 destruct_statistics_experience_text)
    START_STATIC(g_statistics_unfilled_text, g_make_statistics_page_statics_3, 0x80,
                 destruct_statistics_unfilled_text)
    if (!g_statistics_units_build_text.buffer->length) {
        look_up_text(&g_statistics_units_build_text, "translateStatisticsUnitsBuild");
        look_up_text(&g_statistics_units_destroyed_text, "translateStatisticsUnitsDestroyed");
        look_up_text(&g_statistics_units_lost_text, "translateStatisticsUnitsLost");
        look_up_text(&g_statistics_experience_text, "translateStatisticsExperience");
    }
    bits |= 4;
    add_line(page->graph_lines, New_line(&g_statistics_units_build_text, 1, bits, 2, 0, -1, -1));
    add_line(page->graph_lines, New_line(&g_statistics_units_destroyed_text, 1, bits, 56, 0, -1, -1));
    add_line(page->graph_lines, New_line(&g_statistics_units_lost_text, 1, bits, 13, 0, -1, -1));
    // The vehicles by experience: nine columns under one name
    add_line(page->graph_lines, New_line(&g_statistics_experience_text, 0, 0, -1, 9, -1, -1));
    for (i = 14; i < 23; i++) {
        format_wide(&g_statistics_column_number_text, L"%d", i - 14);
        add_line(page->graph_lines, New_line(&g_statistics_column_number_text, 1, 0x24, i, 0, -1, -1));
    }
    page->narrow_columns = 0;
}

// The money mined, what it was spent on, and what was given or sent away
static __forceinline void add_money_lines(StatisticsPage *page, unsigned &bits, int &whole)
{
    START_STATIC(g_statistics_money_total_text, g_make_statistics_page_statics_2, 8,
                 destruct_statistics_money_total_text)
    START_STATIC(g_statistics_money_spent_text, g_make_statistics_page_statics_2, 0x10,
                 destruct_statistics_money_spent_text)
    START_STATIC(g_statistics_buildings_cost_text, g_make_statistics_page_statics_2, 0x20,
                 destruct_statistics_buildings_cost_text)
    START_STATIC(g_statistics_units_cost_text, g_make_statistics_page_statics_2, 0x40,
                 destruct_statistics_units_cost_text)
    START_STATIC(g_statistics_researches_cost_text, g_make_statistics_page_statics_2, 0x80,
                 destruct_statistics_researches_cost_text)
    START_STATIC(g_statistics_ammo_cost_text, g_make_statistics_page_statics_3, 1,
                 destruct_statistics_ammo_cost_text)
    START_STATIC(g_statistics_money_given_text, g_make_statistics_page_statics_3, 2,
                 destruct_statistics_money_given_text)
    START_STATIC(g_statistics_money_sent_to_base_text, g_make_statistics_page_statics_3, 4,
                 destruct_statistics_money_sent_to_base_text)
    if (!g_statistics_money_total_text.buffer->length) {
        look_up_text(&g_statistics_money_total_text, "translateStatisticsMoneyTotal");
        look_up_text(&g_statistics_money_spent_text, "translateStatisticsMoneySpent");
        look_up_text(&g_statistics_buildings_cost_text, "translateStatisticsBuildingsCost");
        look_up_text(&g_statistics_units_cost_text, "translateStatisticsUnitsCost");
        look_up_text(&g_statistics_researches_cost_text, "translateStatisticsResearchesCost");
        look_up_text(&g_statistics_ammo_cost_text, "translateStatisticsAmmoCost");
        look_up_text(&g_statistics_money_given_text, "translateStatisticsMoneyGiven");
        look_up_text(&g_statistics_money_sent_to_base_text, "translateStatisticsMoneySentToBase");
    }
    // The bars of what the money went on are parts of what was spent
    bits |= 4;
    add_line(page->graph_lines, New_line(&g_statistics_money_spent_text, 1, bits, 6, 0, -1, -1));
    whole = page->graph_lines.count - 1;
    bits |= 0x10;
    add_line(page->graph_lines, New_line(&g_statistics_buildings_cost_text, 1, bits, 7, 0, whole, -1));
    add_line(page->graph_lines, New_line(&g_statistics_units_cost_text, 1, bits, 8, 0, whole, -1));
    add_line(page->graph_lines, New_line(&g_statistics_researches_cost_text, 1, bits, 9, 0, whole, -1));
    if (most_of(page, 10) > 0)
        add_line(page->graph_lines, New_line(&g_statistics_ammo_cost_text, 1, bits, 10, 0, whole, -1));
    if (most_of(page, 11) > 0)
        add_line(page->graph_lines, New_line(&g_statistics_money_given_text, 1, bits, 11, 0, whole, -1));
    if (most_of(page, 12) > 0)
        add_line(page->graph_lines,
                 New_line(&g_statistics_money_sent_to_base_text, 1, bits, 12, 0, whole, -1));
    page->narrow_columns = 0;
}

// A line summed over the players, and the most of them
static __forceinline void add_up(StatisticsPage *page, int what)
{
    int all = 0, most = 0;
    int parts = page->statistics->count;
    for (int j = 0; j < parts; j++) {
        int number = page->number_of(j, what);
        all += number;
        if (number > most)
            most = number;
    }
    page->sums.add(all);
    page->greatest_numbers.add(most);
}

int StatisticsPage::make_statistics_page(TabControl *tabs, int index, int kind)
{
    WideText name;
    name.init();
    RECT rect = { 0, 0, 0, 0 };
    START_STATIC(g_statistics_column_number_text, g_make_statistics_page_statics, 1,
                 destruct_statistics_column_number_text)
    page_kind = kind;
    tabs->place_inside_frame(&rect);
    make_inner_dialog(0x10000001, &rect, 0);
    switch (page_kind) {
    case 0:
        TAB(g_statistics_tab_summary_text, g_make_statistics_page_statics, 2,
            destruct_statistics_tab_summary_text, "translateStatisticsTabSummary")
        break;
    case 1:
        TAB(g_statistics_tab_money_text, g_make_statistics_page_statics, 4,
            destruct_statistics_tab_money_text, "translateStatisticsTabMoney")
        break;
    case 2:
        TAB(g_statistics_tab_units_stat_text, g_make_statistics_page_statics, 8,
            destruct_statistics_tab_units_stat_text, "translateStatisticsTabUnitsStat")
        break;
    case 3:
        TAB(g_statistics_tab_units_text, g_make_statistics_page_statics, 0x10,
            destruct_statistics_tab_units_text, "translateStatisticsTabUnits")
        break;
    case 4:
        TAB(g_statistics_tab_buildings_text, g_make_statistics_page_statics, 0x20,
            destruct_statistics_tab_buildings_text, "translateStatisticsTabBuildings")
        break;
    }
    if (!tabs->insert_page(index, this, name.chars(), 0)) {
        name.release();
        return 0;
    }
    // Bars too unless there are too many players
    unsigned bits = statistics->count > 4 ? 0 : 3;
    int i, whole;
    switch (page_kind) {
    case 0:
        START_STATIC(g_statistics_harvested_money_text, g_make_statistics_page_statics, 0x40,
                     destruct_statistics_harvested_money_text)
        START_STATIC(g_statistics_buildings_text, g_make_statistics_page_statics, 0x80,
                     destruct_statistics_buildings_text)
        START_STATIC(g_statistics_units_text, g_make_statistics_page_statics_2, 1,
                     destruct_statistics_units_text)
        START_STATIC(g_statistics_researches_text, g_make_statistics_page_statics_2, 2,
                     destruct_statistics_researches_text)
        START_STATIC(g_statistics_total_score_text, g_make_statistics_page_statics_2, 4,
                     destruct_statistics_total_score_text)
        if (!g_statistics_harvested_money_text.buffer->length) {
            look_up_text(&g_statistics_harvested_money_text, "translateStatisticsHarvestedMoney");
            look_up_text(&g_statistics_buildings_text, "translateStatisticsBuildings");
            look_up_text(&g_statistics_units_text, "translateStatisticsUnits");
            look_up_text(&g_statistics_researches_text, "translateStatisticsResearches");
            look_up_text(&g_statistics_total_score_text, "translateStatisticsTotalScore");
        }
        bits |= 4;
        add_line(graph_lines, New_line(&g_statistics_harvested_money_text, 1, bits, 0, 0, -1, -1));
        add_line(graph_lines, New_line(&g_statistics_buildings_text, 1, bits, 1, 0, -1, -1));
        add_line(graph_lines, New_line(&g_statistics_units_text, 1, bits, 2, 0, -1, -1));
        add_line(graph_lines, New_line(&g_statistics_researches_text, 1, bits, 3, 0, -1, -1));
        add_line(graph_lines, New_line(&g_statistics_total_score_text, 1, bits, 4, 0, -1, -1));
        narrow_columns = 0;
        break;
    case 1:
        add_money_lines(this, bits, whole);
        break;
    case 2:
        add_unit_lines(this, bits, i);
        break;
    case 3:
        for (i = 0; i < statistics->count; i++)
            add_line(graph_lines, New_line(0, 1, 0x2c, i + 40, 0, -1, i));
        START_STATIC(g_statistics_destroyed_total_in_statisticspages_1_text, g_make_statistics_page_statics_4,
                     1, destruct_statistics_destroyed_total_in_statisticspages_1_text)
        look_up(g_statistics_destroyed_total_in_statisticspages_1_text, "translateStatisticsDestroyedTotal");
        add_line(graph_lines,
                 New_line(&g_statistics_destroyed_total_in_statisticspages_1_text, 1, bits | 0x44, 56, 0, -1,
                          -1));
        narrow_columns = 1;
        break;
    case 4:
        for (i = 0; i < statistics->count; i++) {
            format_wide(&g_statistics_column_number_text, L"%d", i);
            add_line(graph_lines, New_line(0, 1, 0x2c, i + 23, 0, -1, i));
        }
        START_STATIC(g_statistics_destroyed_total_in_statisticspages_2_text, g_make_statistics_page_statics_4,
                     2, destruct_statistics_destroyed_total_in_statisticspages_2_text)
        look_up(g_statistics_destroyed_total_in_statisticspages_2_text, "translateStatisticsDestroyedTotal");
        add_line(graph_lines,
                 New_line(&g_statistics_destroyed_total_in_statisticspages_2_text, 1, bits | 0x44, 39, 0, -1,
                          -1));
        narrow_columns = 1;
        break;
    }
    int lines = graph_lines.count;
    for (i = 0; i < lines; i++) {
        if (!graph_lines.elements[i].is_shown)
            continue;
        int what = graph_lines.elements[i].number_kind;
        add_up(this, what);
    }
    make_lines();
    name.release();
    return 1;
}
