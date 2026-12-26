// The briefing's window (docs/GAME.md, "The windows and the simple controls"):
// the console's ShowBriefing opens it, over the current mission's briefings and
// goals. And of the credits' window what ends it and what reads a line.
#include <windows.h>
#include <stdlib.h>
#include "address.h"
#include "console.h"
#include "credits.h"
#include "dialog.h"
#include "dialogtext.h"
#include "globals.h"
#include "levels.h"
#include "looks.h"
#include "mission.h"
#include "stream.h"
#include "string.h"
#include "view.h"
#include "widgets.h"
#include "window.h"
#include "controlflags.h"
#include "windowmessages.h"

// --- the briefing -----------------------------------------------------------

// The controls of the briefing's window
enum {
    TABS_ID = 0x557,                    // the tabs: the briefings, the goals
    NEXT_ID = 0x558,                    // the next briefing, and the one before
    BEFORE_ID = 0x559,
    TEXT_ID = 0x55a,                    // the list with the briefing's lines
    NUMBER_ID = 0x55b,                  // which of how many it is
    UP_ID = 0x59b,                      // the list scrolled by a page
    DOWN_ID = 0x59c,
};

enum {
    BRIEFING_OPEN = 1,
    BRIEFING_CHANGED = 2,               // asked for again while it's open
    BRIEFING_PAUSED = 4                 // it paused the game, which goes on as it closes
};

extern "C" int g_show_briefing_command_added;  // whether the command was registered
extern "C" int g_shown_briefing;        // the briefing shown, by number
extern "C" int g_shown_briefing_bits;   // the bits above
extern "C" const char g_show_briefing_name[];  // ShowBriefing
extern "C" const WCHAR g_number_of_count_format[];  // the format of a number out of a count

// A string passed by value: a copy, which who gets it lets go of
struct Passed_briefing : public WideText {
    __forceinline Passed_briefing(const WideText &text)
    {
        *(Buffer *volatile *)&buffer = 0;
        buffer = text.buffer;
        buffer->references++;
    }
};

// The same by the copy constructor (below)
struct GoalText : public WideText {
    GoalText(const WideText &text);
};

extern "C" int g_shown_goal_count;      // how many goals are shown
extern "C" int g_briefing_lines_shown;  // how many of a briefing's lines
extern "C" const char g_dialog_briefings_key[];  // the keys of the tabs' names: the briefings'
extern "C" const char g_dialog_goals_key[];  // and the goals'

extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);
// The window filled, for a text of its own or (0 and 1) the mission's
extern "C" int __stdcall fill_briefing(Dialog *dialog, int text);
extern "C" void __stdcall show_briefing_text(Dialog *dialog, Passed_briefing text);
extern "C" void __stdcall show_goals_again(Dialog *dialog);         // the goals shown again
// A goal's text put in a window in lines as wide as the rectangle, which
// ends up under them
extern "C" void __stdcall show_goal_text(Dialog *window, GoalText text, RECT *rect);
extern "C" int __stdcall open_briefing(const char *text);
extern "C" int __stdcall briefing_procedure(Dialog *dialog, unsigned message, int id, int param);

extern "C" void add_show_briefing_command()
{
    g_show_briefing_command_added = Command().set_int_text_function(g_show_briefing_name,
                                                                    open_briefing)->add();
}

// The briefing opened. The natives that add one pass 0, the panel 1
extern "C" int __stdcall open_briefing(const char *text)
{
    if (g_shown_briefing_bits & BRIEFING_OPEN) {
        g_shown_briefing_bits |= BRIEFING_CHANGED;
        return 1;
    }
    g_shown_briefing = -1;
    Dialog *dialog = (Dialog *)allocate_cleared(sizeof(Dialog));
    dialog = dialog ? dialog->construct_from_resource(MAKEINTRESOURCE(0x88), 0) : 0;
    dialog->set_procedure(briefing_procedure, ADDRESS_WORD(text), 1, 0);
    dialog->give_up();
    return 1;
}

extern "C" void forget_shown_briefing()
{
    g_shown_briefing_bits = 0;
}

// Which briefing of how many
static __forceinline void show_number(Dialog *dialog, WideText &text, int count)
{
    format_wide(&text, g_number_of_count_format, g_shown_briefing + 1, count);
    dialog->set_wide_text(NUMBER_ID, &text);
}

// A window made
template <class T>
static __forceinline T *made(T *(T::*construct)())
{
    T *window = (T *)allocate_cleared(sizeof(T));
    return window ? (window->*construct)() : 0;
}

// The two looks the texts and the goals' marks have, by their number
enum {
    LOOK_TEXT = 2,
    LOOK_LIST = 10,
    LOOK_FONT = 6,
    LOOK_DOWN = 43,
    LOOK_UP = 44,
    LOOK_NEXT = 53,
    LOOK_BEFORE = 55,
    LOOK_GOAL = 60
};

// How wide a look is: with a negative width, that beside its first piece
static __forceinline int look_width(Look *look)
{
    int width = look->width;
    if (width < 0) {
        const RECT *piece = state_piece(look, 0, 0);
        width = -width + (piece->right - piece->left);
    }
    return width;
}

// The font of a look's first state, its number read inline, or 0
static __forceinline GameFont *first_font(Look *look)
{
    HeldReference found;
    found.held = 0;
    look->states.find(0, found);
    int font = found.held->values.first();
    if (font < 0) {
        found.let_go_called();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
    return made;
}

// The buttons that scroll the briefing's lines as they can be pressed
static __forceinline void enable(Dialog *dialog, int id, int on)
{
    ((Control *)dialog->control(id))->enable(on);
}

// A line further down: as high, under the last
static __forceinline void next_line(RECT &rect)
{
    rect.bottom = rect.bottom * 2 - rect.top;
    rect.top += (rect.bottom - rect.top) / 2;
}

// How a goal's mark looks: as the state it stands in has it
enum { GOAL_1 = 1, GOAL_2 = 2 };
static __forceinline void set_look(TextControl *mark, unsigned state)
{
    mark->control_flags = mark->control_flags & ~CONTROL_VARIANT | state << 8;
}

// A goal's text shown, beside its mark
static __forceinline void show_text(Dialog *page, Mission *mission, int index,
                                    const RECT &tab, RECT &rect, int size)
{
    rect.left += size + size / 2;
    rect.right = tab.right - size;
    show_goal_text(page, *mission->goal_text_of(index), &rect);
}

// The window filled: a tab of the briefings, with the buttons to go through
// them, or of one text by its key; and for the mission's (0, or 1 to start
// at the goals) a tab of the goals
extern "C" int __stdcall fill_briefing(Dialog *dialog, int text)
{
    RECT tab = {0, 0, 0, 0};
    RECT rect = {0, 0, 0, 0};
    WideText words;
    words.init();
    Mission *mission = g_current_level->mission;
    TabControl *tabs = (TabControl *)dialog->control(TABS_ID);
    tabs->place_inside_frame(&tab);
    InnerDialog *page = made(&InnerDialog::construct_called);
    page->make_inner_dialog(0x10000001, &tab, 0);
    look_up_text(&words, g_dialog_briefings_key);
    if (!tabs->insert_page(0, page, words.buffer->text, 0)) {
        words.release();
        return 0;
    }
    page->give_up();
    int height = g_looks[LOOK_NEXT]->height;
    int size = look_width(g_looks[LOOK_NEXT]);
    rect = tab;
    rect.bottom -= height * 2;
    ListControl *list = made(&ListControl::construct);
    list->make_list(0x90804c45, &rect, page, TEXT_ID, 0);
    RECT inside = list->inner_place();
    g_briefing_lines_shown = (inside.bottom - inside.top)
        / g_looks[LOOK_FONT]->found_font_first(0)->line();
    int half = size / 2;
    rect.top = rect.bottom + half;
    rect.bottom = rect.top + size;
    rect.left = tab.left + size;
    rect.right = rect.left + size * 2;
    made(&TextControl::construct)->make_byte_text(g_empty_text, 0x90000000, &rect, page,
                                                      NUMBER_ID, 0);
    rect.left = rect.right + size;
    rect.right = rect.left + size;
    made(&Button::construct)->make_button(g_empty_text, 0x90000000, &rect, page,
                                          BEFORE_ID, g_looks[LOOK_BEFORE]);
    rect.left = rect.right + half;
    rect.right = rect.left + size;
    made(&Button::construct)->make_button(g_empty_text, 0x90000000, &rect, page,
                                          NEXT_ID, g_looks[LOOK_NEXT]);
    // The buttons that scroll it, from the right
    rect.right = tab.right - size;
    Look *up = g_looks[LOOK_UP];
    int beside = up->width;
    if (beside < 0) {
        state_piece(up, 0, 0);
        beside = -beside;
    }
    const RECT *piece = state_piece(up, 0, 0);
    int wide = beside + (piece->right - piece->left) * 3;
    rect.left = rect.right - wide;
    made(&Button::construct)->make_button(g_empty_text, 0x90000000, &rect, page,
                                          UP_ID, g_looks[LOOK_UP]);
    rect.right -= wide;
    rect.left -= wide;
    made(&Button::construct)->make_button(g_empty_text, 0x90000000, &rect, page,
                                          DOWN_ID, g_looks[LOOK_DOWN]);
    if ((unsigned)text > 1) {
        WideText own;
        own.init();
        look_up_text(&own, WORD_ADDRESS(const char *, text));
        show_briefing_text(page, own);
        own.destroy();
        words.release();
        return 1;
    }
    if (g_shown_briefing < 0 || g_shown_briefing >= mission->briefings.count)
        g_shown_briefing = mission->briefings.count - 1;
    show_number(dialog, words, mission->briefings.count);
    if (g_shown_briefing >= 0)
        show_briefing_text(page, *mission->briefing_text(g_shown_briefing));
    InnerDialog *goals = made(&InnerDialog::construct_called);
    goals->make_inner_dialog(0x10000001, &tab, 0);
    look_up_text(&words, g_dialog_goals_key);
    if (!tabs->insert_page(1, goals, words.buffer->text, 0)) {
        words.release();
        return 0;
    }
    goals->give_up();
    height = g_looks[LOOK_GOAL]->width;
    rect.top = tab.top + height;
    rect.bottom = rect.top + height;
    g_shown_goal_count = 0;
    for (int i = 0; i < mission->goals.count; i++) {
        if (mission->goals.elements[i].is_enabled) {
            TextControl *mark = made(&TextControl::construct);
            rect.left = tab.left + height;
            rect.right = rect.left + height;
            mark->make_byte_text(g_empty_text, 0x90000000, &rect, goals, 0,
                               g_looks[LOOK_GOAL]);
            int state = mission->goals.elements[i].state;
            if (state & GOAL_1) {
                set_look(mark, GOAL_1);
                mark->update();
            } else if (state & GOAL_2) {
                set_look(mark, GOAL_2);
                mark->update();
            }
            show_text(goals, mission, i, tab, rect, height);
            g_shown_goal_count++;
        }
    }
    tabs->show_page(text != 0);
    words.release();
    return 1;
}

extern "C" int __stdcall briefing_procedure(Dialog *dialog, unsigned message, int id, int param)
{
    WideText text;
    text.init();
    switch (message) {
    case TOLD_OPENED:
        fill_briefing(dialog, param);
        g_shown_briefing_bits |= BRIEFING_OPEN;
        if (!is_paused()) {
            g_shown_briefing_bits |= BRIEFING_PAUSED;
            pause_game(!is_paused());
        }
        break;
    case TOLD_USED:
        switch ((unsigned)id) {
        case IDOK:
            dialog->close(-1);
            g_shown_briefing_bits &= ~BRIEFING_OPEN;
            break;
        case NEXT_ID: {
            Mission *mission = g_current_level->mission;
            if (g_shown_briefing < mission->briefings.count - 1) {
                g_shown_briefing++;
                show_number(dialog, text, mission->briefings.count);
            }
            if (g_shown_briefing >= 0)
                show_briefing_text(dialog, *mission->briefing_text(g_shown_briefing));
            break;
        }
        case BEFORE_ID: {
            Mission *mission = g_current_level->mission;
            if (g_shown_briefing > 0) {
                g_shown_briefing--;
                show_number(dialog, text, mission->briefings.count);
            }
            if (g_shown_briefing >= 0)
                show_briefing_text(dialog, *mission->briefing_text(g_shown_briefing));
            break;
        }
        case UP_ID: {
            ListControl *list = (ListControl *)dialog->control(TEXT_ID);
            int line = list->first_line - g_briefing_lines_shown;
            if (line <= 0) {
                line = 0;
                enable(dialog, UP_ID, 0);
            }
            enable(dialog, DOWN_ID, 1);
            list->scroll_to(line);
            break;
        }
        case DOWN_ID: {
            ListControl *list = (ListControl *)dialog->control(TEXT_ID);
            int line = list->first_line + g_briefing_lines_shown;
            if (list->texts.count - line <= g_briefing_lines_shown) {
                line = list->texts.count - g_briefing_lines_shown;
                enable(dialog, DOWN_ID, 0);
            }
            enable(dialog, UP_ID, 1);
            list->scroll_to(line);
            break;
        }
        }
        // and what the bars do
    case WM_HSCROLL:
    case WM_VSCROLL: {
        ListControl *list = (ListControl *)dialog->control(TEXT_ID);
        int first = list->first_line;
        enable(dialog, UP_ID, first > 0);
        int lines = list->texts.count;
        Control *next = (Control *)dialog->control(DOWN_ID);
        next->enable(lines - first > g_briefing_lines_shown);
        break;
    }
    case WM_TIMER:
        if (g_shown_briefing_bits & BRIEFING_CHANGED) {
            g_shown_briefing_bits &= ~BRIEFING_CHANGED;
            show_number(dialog, text, g_current_level->mission->briefings.count);
            show_goals_again(dialog);
        }
        break;
    case TOLD_CLOSED:
        g_shown_briefing_bits &= ~BRIEFING_OPEN;
        if (g_shown_briefing_bits & BRIEFING_PAUSED) {
            pause_game(!is_paused());
            g_shown_briefing_bits &= ~BRIEFING_PAUSED;
        }
        break;
    case WM_KEYDOWN:
        switch (param & 0xff) {
        case VK_RETURN:
        case VK_ESCAPE:
            dialog->close(-1);
            g_shown_briefing_bits &= ~BRIEFING_OPEN;
        }
        break;
    }
    int result = default_dialog_procedure(dialog, message, id, param);
    text.release();
    return result;
}

WideText *Mission::briefing_text(int index)
{
    return &briefings.elements[index];
}

WideText *Mission::goal_text_of(int index)
{
    return &goals.elements[index].goal_text;
}

// The copy constructor, out of line
WideText *WideText::copy_construct(const WideText *other)
{
    const WideText *text = *(const WideText *volatile *)&other;
    *(Buffer *volatile *)&buffer = 0;
    buffer = text->buffer;
    buffer->references++;
    return this;
}

extern "C" void __stdcall show_goals_again(Dialog *dialog)
{
    TabControl *tabs = (TabControl *)dialog->control(TABS_ID);
    RECT tab = {0, 0, 0, 0};
    RECT rect = {0, 0, 0, 0};
    Mission *mission = g_current_level->mission;
    tabs->place_inside_frame(&tab);
    Dialog *page = tabs->page(1);
    int size = g_looks[LOOK_GOAL]->width;
    rect.top = tab.top + size;
    rect.bottom = rect.top + size;
    int shown = 0;
    for (int i = 0; i < mission->goals.count; i++) {
        if (mission->goals.elements[i].is_enabled) {
            if (shown < g_shown_goal_count) {
                next_line(rect);
            } else {
                rect.left = tab.left + size;
                rect.right = rect.left + size;
                TextControl *mark = made(&TextControl::construct);
                mark->make_byte_text(g_empty_text, 0x90000000, &rect, page, 0,
                                   g_looks[LOOK_GOAL]);
                int state = mission->goals.elements[i].state;
                if (state & GOAL_1) {
                    set_look(mark, GOAL_1);
                    mark->update();
                } else if (state & GOAL_2) {
                    set_look(mark, GOAL_2);
                    mark->update();
                }
                show_text(page, mission, i, tab, rect, size);
                shown++;
            }
        }
    }
    g_shown_goal_count = shown;
}

// --- the credits ------------------------------------------------------------

static Dialog *const g_null_dialog_briefing = 0;  // none


extern "C" void release_credits_background()
{
    if (g_credits_background)
        g_credits_background->give_up();
}

extern "C" void clear_credits_background()
{
    g_credits_background = 0;
    atexit(release_credits_background);
}

extern "C" void release_credits_window()
{
    if (!(g_credits_window_released & 1)) {
        g_credits_window_released |= 1;
        if (g_credits_window)
            g_credits_window->give_up();
    }
}

// The next of a text's lines this wide, into out; at: where it starts, then
// where the next does, or 0 after the last
extern "C" WideText *__stdcall take_line_called(WideText *out, const WideText *text,
                                                int *at, int width, int whole);

extern "C" void __stdcall show_goal_text(Dialog *window, GoalText text, RECT *rect)
{
    int at = 0;
    GameFont *font = first_font(g_looks[LOOK_TEXT]);
    int width = rect->right - font->glyphs[' '].glyph_width * 2 - rect->left;
    do {
        WideText line;
        TextControl *shown = made(&TextControl::construct);
        shown->make_text(take_line_called(&line, &text, &at, width, 1)->buffer->text, 0x90000000,
                         rect, window, 0xffff, 0);
        line.destroy();
        next_line(*rect);
    } while (at > 0);
    text.release();
}

extern "C" void clear_credits_window()
{
    g_credits_window = 0;
    atexit(release_credits_window);
}

// The credits' window's procedure: Escape or a click ends them
extern "C" int __stdcall credits_background_procedure(Dialog *dialog, unsigned message, int id, int param)
{
    if ((message == WM_KEYDOWN || message == WM_LBUTTONUP)
        && ((BYTE)param == VK_ESCAPE || message == WM_LBUTTONUP) && g_credits_flags & 1) {
        dialog->close(-1);
        if (g_credits_background && g_credits_background->is_window_open())
            g_credits_background->close(-1);
        Dialog *none = g_null_dialog_briefing;
        if (g_credits_background)
            g_credits_background->give_up();
        g_credits_background = none;
        g_credits_flags &= ~1;
        WideText *text = g_credits_text;
        if (text) {
            text->destroy();
            deallocate(text);
            g_credits_text = 0;
        }
    }
    return default_dialog_procedure(dialog, message, id, param);
}

CreditsText *CreditsText::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The next line of the credits' file that says something: without the spaces
// before it and the control characters after it, "//" comments passed over;
// 0 at the end
extern "C" WCHAR *__stdcall next_credits_line(Stream *file, WCHAR *line)
{
    while (!(file->status & 1)) {
        Stream *read = file->read_wide_line(line, 0x104, '\n');
        if (!(read->mode & 3) || read->status)
            break;
        WCHAR *start = line;
        while (*start == ' ' || *start == '\t')
            start++;
        for (int length = wcslen(line); length; length--) {
            if (line[length - 1] >= ' ' || line[length - 1] == 0)
                break;
            line[length - 1] = 0;
        }
        if ((*start != '/' || start[1] != '/') && *start)
            return start;
    }
    return 0;
}
