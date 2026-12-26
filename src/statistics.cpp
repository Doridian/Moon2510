// The statistics after a game (src/dialog.h's StatisticsDialog): the picture
// behind them, their tabs, and pages whose numbers and bars grow for two
// seconds when they're shown.
#include <windows.h>
#include <commctrl.h>
#include "dialog.h"
#include "dialogtext.h"
#include "globals.h"
#include "names.h"
#include "progress.h"
#include "port.h"
#include "race.h"
#include "gamestate.h"
#include "windowmessages.h"

// The controls of the window
enum {
    TABS_ID = 0x6040,
    CLOSE_ID = 0x6041,
};

extern "C" int g_game_state;            // the game's state: 4 in the menus
extern "C" int g_has_music;             // the console's setting for play_music_command
extern "C" ByteText g_look_scheme;      // the interface the game had before them
extern "C" int g_screen_width, g_screen_height;  // the screen's size

// The players' numbers as the level left them, copied to the dialog
extern "C" PartStatistics *g_ended_player_records;
extern "C" int g_ended_player_count;
extern "C" int g_statistics_race, g_statistics_lost;  // the player's race, and whether it lost
extern "C" void clear_mission_records();  // and let go of

extern "C" unsigned __int64 game_clock();       // the clock, and its rate measured
extern "C" int measure_clock_rate();

extern "C" void __stdcall play_music_command(int value);
extern "C" void __stdcall play_result_music(int race, int lost);
extern "C" void __stdcall show_panel_tips(int shown);
extern "C" int __stdcall make_game_screen(int width, int height, const char *interface_name, int keep);
extern "C" int __stdcall show_menu_page(int menu);
extern "C" void __stdcall pause_game(int paused);

// A file's hash in the archives, 0 if there's none, and its name, by its
// kind, a text and a number
extern "C" __int64 __cdecl find_file_stamp(int kind, const char *text, int number);

extern "C" ByteText *__cdecl join_path_called(ByteText *out, const char *directory,
                                              const char *name, ...)
{
    TAKE_ARGUMENTS(name)
    join_path(out, directory, name, ARGUMENTS_AFTER(name));
    return out;
}

// --- the picture behind --------------------------------------------------------

__forceinline BackgroundWindow *BackgroundWindow::construct()
{
    Dialog::construct();
    set_vftable(this, &BackgroundWindow::vftable);
    return this;
}

BackgroundWindow *BackgroundWindow::construct_called()
{
    return construct();
}

BackgroundWindow *BackgroundWindow::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &BackgroundWindow::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int BackgroundWindow::own_class_bits()
{
    return 19;
}

extern "C" int __stdcall statistics_dialog_message(Dialog *window, unsigned message, int id, int param)
{
    return default_dialog_procedure(window, message, id, param);
}

// How much of the picture is shown: all that's drawn on, and less on a wide screen in the port
#ifdef PORT
int moon_background_part(int part, const RECT &screen);     // port/runtime/background.cpp
#define SHOWN_PART(part, where) moon_background_part(part, *(where))
#else
#define SHOWN_PART(part, where) part
#endif

int BackgroundWindow::make_background(const RECT *where, int picture, int other, int hides_views)
{
    make_dialog(0x10400001, where, 0);
    set_procedure(statistics_dialog_message, 0, 1, hides_views);
    ImageControl *shown = (ImageControl *)allocate_cleared(sizeof(ImageControl));
    if (shown)
        shown = shown->construct();
    else
        shown = 0;
    if (!find_file_stamp(0x1607, g_empty_text, picture)) {
        if (other != -1 && find_file_stamp(0x1607, g_empty_text, other)) {
            picture = other;
        } else {
            picture &= ~0xe0;
            if (!find_file_stamp(0x1607, g_empty_text, picture))
                picture = 0;
        }
    }
    ByteText file;
    shown->make_image_by_byte_name(resource_name(&file, 0x1607, g_empty_text, picture), 0x90000032,
                                   SHOWN_PART(0xd8f3, where),
                                   where,
                                   this, 0xffff);
    file.release();
    return 1;
}

// --- the dialog ------------------------------------------------------------------

// A part's destructor: its name let go of
struct HeldPlayerName : public WideText {
    void release_called();
};

void HeldPlayerName::release_called()
{
    release();
    buffer = 0;
}

StatisticsDialog *StatisticsDialog::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &StatisticsDialog::vftable);
    set_vftable(&statistics, &PartStatisticsArrayBase::vftable);
    if (statistics.elements) {
        PartStatistics *part = statistics.elements;
        for (int n = statistics.count; n; n--, part++)
            ((HeldPlayerName *)&part->player_name)->release_called();
        deallocate(statistics.elements);
        statistics.elements = 0;
    }
    set_vftable(&statistics, &ArrayRoot::vftable);
    if (background)
        background->give_up();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int StatisticsDialog::own_class_bits()
{
    return 20;
}

// A page left, or come to
static __forceinline void leave(StatisticsPage *page)
{
    page->clear_numbers();
    page->grow_to(0);
    page->restart(0);
}

static __forceinline void enter(StatisticsPage *page)
{
    page->clear_numbers();
    page->restart(1);
}

// A slot set to another window, held before the old one is let go of
static __forceinline void set_held(BackgroundWindow *&slot, BackgroundWindow *window)
{
    BackgroundWindow *old = slot;
    slot = window;
    if (window)
        window->references++;
    if (old)
        old->give_up();
}

// The picture behind, kept once the dialog is gone if another is to follow it
// (g_keeps_briefing_picture); set up at the start, let go of at the end
extern "C" BackgroundWindow *g_statistics_background;
extern "C" BYTE LSDAT_007a1ba1;

extern "C" void release_statistics_background()
{
    if (!(LSDAT_007a1ba1 & 1)) {
        LSDAT_007a1ba1 |= 1;
        if (g_statistics_background)
            g_statistics_background->give_up();
    }
}

extern "C" void clear_statistics_background()
{
    g_statistics_background = 0;
    atexit(release_statistics_background);
}

extern "C" int __stdcall has_higher_score(const PartStatistics *first, const PartStatistics *second);
extern "C" int __stdcall statistics_procedure(Dialog *window, unsigned message, int id, int param);

// The constructor: the level's parts copied, and sorted
__forceinline StatisticsDialog *StatisticsDialog::construct()
{
    Dialog::construct();
    background = 0;
    statistics.construct(has_higher_score);
    set_vftable(&statistics, &SortedStatistics::vftable);
    set_vftable(this, &StatisticsDialog::vftable);
    tabs = 0;
    if (g_statistics_background)
        g_statistics_background->give_up();
    g_statistics_background = 0;
    statistics.set_size(g_ended_player_count, -1, 1);
    PartStatistics *to = statistics.elements;
    const PartStatistics *from = g_ended_player_records;
    for (int count = g_ended_player_count; count; count--, to++, from++)
        to->assign(from);
    statistics.sort_range(0, -1);
    return this;
}

// Opened: over a level that goes on (paused) or after one
extern "C" StatisticsDialog *__stdcall open_statistics(int paused)
{
    if (paused) {
        pause_game(1);
        make_game_screen(g_screen_width, g_screen_height, "Interface", 1);
    }
    int lost = g_statistics_lost;
    int race = g_statistics_race;
    RECT all = { 0, 0, g_screen_width, g_screen_height };
    int picture;
    switch (race) {
    case RACE_UCS:
        picture = lost ? 0x29 : 0x2f;
        break;
    case RACE_LC:
        picture = lost ? 0x69 : 0x6f;
        break;
    default:
        picture = lost ? 0x49 : 0x4f;
        break;
    }
    BackgroundWindow *behind = (BackgroundWindow *)allocate_cleared(sizeof(BackgroundWindow));
    behind = behind ? behind->construct() : 0;
    behind->make_background(&all, picture, -1, paused);
    StatisticsDialog *dialog = (StatisticsDialog *)allocate_cleared(sizeof(StatisticsDialog));
    dialog = dialog ? dialog->construct() : 0;
    RECT where = all;
    set_held(dialog->background, behind);
    g_statistics_open = 1;
    show_panel_tips(0);
    dialog->make_dialog(0x10000001, &where, g_looks[68]);
    dialog->set_procedure(statistics_procedure, 0, 1, 0);
    dialog->make_controls();
    play_result_music(race, lost);
    clear_mission_records();
    if (behind)
        behind->give_up();
    return dialog;
}

// The picture kept let go of, and the interface back
extern "C" void close_briefing_progress()
{
    if (g_statistics_background) {
        g_statistics_background->close(-1);
        if (g_statistics_background)
            g_statistics_background->give_up();
        g_statistics_background = 0;
        g_statistics_open = 0;
        show_panel_tips(1);
        make_game_screen(g_screen_width, g_screen_height, g_look_scheme.buffer->text, 0);
    }
}

// The dialog closed, and the picture behind with it, or kept
static __forceinline void close_with_picture(StatisticsDialog *dialog)
{
    if (keeps_briefing_picture())
        set_held(g_statistics_background, dialog->background);
    else if (dialog->background)
        dialog->background->close(-1);
    dialog->close(-1);
}

extern "C" int __stdcall statistics_procedure(Dialog *window, unsigned message, int id, int param)
{
    StatisticsDialog *dialog = (StatisticsDialog *)window;
    switch (message) {
    case TOLD_OPENED:
        return 1;
    case TOLD_CLOSED:
        if (dialog->tabs) {
            for (int i = 0;; i++) {
                StatisticsPage *page = (StatisticsPage *)dialog->tabs->page(i);
                if (!page)
                    break;
                page->page_told(TOLD_CLOSED, id, param);
            }
        }
        if (g_game_state >= GAME_NONE) {
            show_menu_page(-2);
            g_statistics_open = 0;
            show_panel_tips(1);
            return 1;
        }
        play_music_command(g_has_music);
        pause_game(0);
        if (!keeps_briefing_picture()) {
            g_statistics_open = 0;
            show_panel_tips(1);
            make_game_screen(g_screen_width, g_screen_height, g_look_scheme.buffer->text, 0);
        }
        return 1;
    case TOLD_USED:
        if (id != CLOSE_ID) {
            if (!((StatisticsPage *)dialog->tabs->current())->page_told(TOLD_USED, id, param))
                return default_dialog_procedure(dialog, TOLD_USED, id, param);
            return 1;
        }
        close_with_picture(dialog);
        return 1;
    case WM_KEYUP:
        if ((BYTE)param == 0x1b)
            close_with_picture(dialog);
        else
            default_dialog_procedure(dialog, WM_KEYUP, id, param);
        return 1;
    case TCN_SELCHANGING:
        if (dialog->tabs->page_index != param) {
            leave((StatisticsPage *)dialog->tabs->current());
            if (param < dialog->tabs->pages.count && dialog->tabs->pages.elements[param])
                enter((StatisticsPage *)dialog->tabs->page(param));
        }
        return 1;
    case WM_TIMER:
        ((StatisticsPage *)dialog->tabs->current())->grow_numbers();
        return 1;
    default:
        // Nothing before the tabs are there
        if (dialog->tabs && dialog->tabs->page_index >= 0
            && dialog->tabs->pages.elements[dialog->tabs->page_index]
            && !((StatisticsPage *)dialog->tabs->current())->page_told(message, id, param))
            return default_dialog_procedure(dialog, message, id, param);
        return 1;
    }
}

static __forceinline StatisticsPage *new_page(SortedStatistics *parts)
{
    StatisticsPage *page = (StatisticsPage *)allocate_cleared(sizeof(StatisticsPage));
    return page ? page->construct(parts) : 0;
}

void StatisticsDialog::make_controls()
{
    RECT inside = { 0, 0, 0, 0 };
    inside = inner_place();
    inside.left += (inside.right - inside.left) / 5;
    Look *look = g_looks[45];
    RECT close;
    close.top = inside.top;
    close.bottom = inside.top + look->height;
    close.right = inside.right;
    close.left = inside.right - look->width;
    Button *button = (Button *)allocate_cleared(sizeof(Button));
    button = button ? button->construct() : 0;
    button->make_button(g_empty_text, 0x90000000, &close, this, CLOSE_ID, g_looks[45]);
    TabControl *tabs = (TabControl *)allocate_cleared(sizeof(TabControl));
    this->tabs = tabs ? tabs->construct() : 0;
    this->tabs->make_tabs(0x90000000, &inside, this, TABS_ID, 0);
    StatisticsPage *first = new_page(&statistics);
    first->make_statistics_page(this->tabs, 0, 0);
    StatisticsPage *second = new_page(&statistics);
    if (first)
        first->give_up();
    second->make_statistics_page(this->tabs, 1, 1);
    StatisticsPage *third = new_page(&statistics);
    if (second)
        second->give_up();
    third->make_statistics_page(this->tabs, 2, 2);
    StatisticsPage *fourth = new_page(&statistics);
    if (third)
        third->give_up();
    fourth->make_statistics_page(this->tabs, 3, 3);
    StatisticsPage *fifth = new_page(&statistics);
    if (fourth)
        fourth->give_up();
    fifth->make_statistics_page(this->tabs, 4, 4);
    this->tabs->show_page(0);
    enter((StatisticsPage *)this->tabs->page(0));
    show_player_names();
    if (fifth)
        fifth->give_up();
}

// --- a page ------------------------------------------------------------------------

StatisticsPage *StatisticsPage::construct(SortedStatistics *parts)
{
    construct_called();
    start_empty(graph_lines, &GraphLineArray::vftable);
    start_empty(sums, &NumberArrayBase::vftable);
    start_empty(greatest_numbers, &NumberArrayBase::vftable);
    start_empty(texts, &WordArray::vftable);
    start_empty(bars, &WordArray::vftable);
    statistics = parts;
    set_vftable(this, &StatisticsPage::vftable);
    return this;
}

__forceinline void GraphLine::destruct()
{
    destroy_array(grown_shares, &NumberArrayBase::vftable);
    destroy_array(grown_numbers, &NumberArrayBase::vftable);
    destroy_array(numbers, &NumberArrayBase::vftable);
    text.release();
    text.buffer = 0;
}

void GraphLine::release_called()
{
    destruct();
}

StatisticsPage *StatisticsPage::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &StatisticsPage::vftable);
    destroy_array(bars, &WordArray::vftable);
    destroy_array(texts, &WordArray::vftable);
    destroy_array(greatest_numbers, &NumberArrayBase::vftable);
    destroy_array(sums, &NumberArrayBase::vftable);
    set_vftable(&graph_lines, &GraphLineArray::vftable);
    if (graph_lines.elements) {
        GraphLine *line = graph_lines.elements;
        for (int n = graph_lines.count; n; n--, line++)
            line->release_called();
        deallocate(graph_lines.elements);
        graph_lines.elements = 0;
    }
    set_vftable(&graph_lines, &ArrayRoot::vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int StatisticsPage::own_class_bits()
{
    return 21;
}

// The page after the one shown, the first after the last; -1 if there's none
static __forceinline int next_page(StatisticsPage *page)
{
    int now = page->tabs()->page_index;
    if (now < page->tabs()->labels.count - 1)
        return page->tabs()->page_index + 1;
    if (page->tabs()->labels.count > 0)
        return 0;
    return -1;
}

int StatisticsPage::page_told(unsigned message, int id, int param)
{
    switch (message) {
    case TOLD_USED:
        return 1;
    case WM_RBUTTONUP:
        if (g_right_button_switches_tab) {
            // The next page, or the first after the last
            int next = next_page(this);
            if (next != -1) {
            if (tabs()->page_index != -1 && tabs()->page_index != next) {
                leave((StatisticsPage *)tabs()->current());
                TabControl *shown = tabs();
                if (next < shown->pages.count && shown->pages.elements[next]) {
                    enter((StatisticsPage *)tabs()->page(next));
                    if (tabs())
                        tabs()->outermost_called();
                }
            }
            tabs()->show_page(next);
            }
        }
        return 0;
    default:
        return 0;
    }
}

void StatisticsPage::grow_numbers()
{
    if (!is_growing)
        return;
    __int64 now = game_clock();
    if (!growing_start)
        growing_start = now;
    if (!g_clock_rate)
        measure_clock_rate();
    KeptFloat seconds = (KeptFloat)(now - growing_start) / ((KeptFloat)(unsigned)g_clock_rate * 1000.0f);
    if (seconds >= 2.0f) {
        int percent = 100;
        is_growing = 0;
        grow_to(percent);
    } else
        grow_to((int)(seconds * 50.0f));
}

int StatisticsPage::number_of(int part, int what)
{
    if (what >= 14 && what <= 22)
        return statistics->elements[part].vehicles_by_rank[what - 14];
    if (what >= 23 && what <= 38)
        return statistics->elements[part].buildings_destroyed_by_player[statistics->elements[what - 23].player_number];
    if (what >= 40 && what <= 55)
        return statistics->elements[part].vehicles_destroyed_by_player[statistics->elements[what - 40].player_number];
    switch (what) {
    case 0:
        return statistics->elements[part].money_by_reason[14] + statistics->elements[part].money_by_reason[1];
    case 1:
        return statistics->elements[part].buildings_made;
    case 2:
        return statistics->elements[part].vehicles_made;
    case 3:
        return statistics->elements[part].research_done;
    case 4:
        return statistics->elements[part].score;
    case 5:
        return statistics->elements[part].money_by_reason[0];
    case 6:
        return statistics->elements[part].money_by_reason[4];
    case 7:
        return statistics->elements[part].money_by_reason[10] + statistics->elements[part].money_by_reason[9]
            + statistics->elements[part].money_by_reason[7] + statistics->elements[part].money_by_reason[5];
    case 8:
        return statistics->elements[part].money_by_reason[11] + statistics->elements[part].money_by_reason[6];
    case 9:
        return statistics->elements[part].money_by_reason[8];
    case 10:
        return statistics->elements[part].money_by_reason[12];
    case 11:
        return statistics->elements[part].money_by_reason[13];
    case 12:
        return statistics->elements[part].money_by_reason[14];
    case 13:
        return statistics->elements[part].vehicles_lost;
    case 39:
        return statistics->elements[part].buildings_destroyed;
    case 56:
        return statistics->elements[part].vehicles_destroyed;
    default:
        return 0;
    }
}

STATIC_TEXT(g_grown_number_text, destruct_grown_number_text)
extern "C" BYTE g_grow_to_statics;

void StatisticsPage::grow_to(int percent)
{
    START_STATIC(g_grown_number_text, g_grow_to_statics, 1, destruct_grown_number_text)
    int control = 0;                    // the line's and the player's texts and bars
    int shown = 0;                      // the line, of those shown
    int lines = graph_lines.count;
    for (int i = 0; i < lines; i++) {
        if (!graph_lines.elements[i].is_shown)
            continue;
        int parts = statistics->count;
        for (int j = 0; j < parts; j++, control++) {
            if (!(graph_lines.elements[i].line_bits & 6))
                continue;
            int all = graph_lines.elements[i].numbers.elements[j];
            if (graph_lines.elements[i].grown_numbers.elements[j] >= all)
                continue;
            int most;
            if (graph_lines.elements[i].line_bits & 0x10)
                most = graph_lines.elements[graph_lines.elements[i].whole_line].numbers.elements[j];
            else
                most = greatest_numbers.elements[shown];
            int now = greatest_numbers.elements[shown] * percent / 100;
            if (now > all)
                now = all;
            graph_lines.elements[i].grown_numbers.elements[j] = now;
            if (most > 0 && graph_lines.elements[i].numbers.elements[j] > 0)
                graph_lines.elements[i].grown_shares.elements[j] =
                    now * 100 / graph_lines.elements[i].numbers.elements[j] * now / most;
            else
                graph_lines.elements[i].grown_shares.elements[j] = 0;
            if (graph_lines.elements[i].line_bits & 1 && graph_lines.elements[i].line_bits & 2) {
                ProgressBar *bar = (ProgressBar *)bars.elements[control];
                if (bar)
                    bar->set_value(graph_lines.elements[i].grown_shares.elements[j]);
            }
            if (graph_lines.elements[i].line_bits & 4) {
                Control *text = texts.elements[control];
                format_wide(&g_grown_number_text, L"%d", now);
                if (text)
                    text->set_text(&g_grown_number_text);
            }
        }
        shown++;
    }
}

void StatisticsPage::clear_numbers()
{
    int control = 0;
    int lines = graph_lines.count;
    for (int i = 0; i < lines; i++) {
        if (!graph_lines.elements[i].is_shown)
            continue;
        int parts = statistics->count;
        for (int j = 0; j < parts; j++, control++) {
            if (graph_lines.elements[i].line_bits & 4)
                graph_lines.elements[i].grown_numbers.elements[j] = 0;
            if (graph_lines.elements[i].line_bits & 2)
                graph_lines.elements[i].grown_shares.elements[j] = 0;
        }
    }
}
