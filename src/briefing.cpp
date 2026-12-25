// The briefing's window (0x624250 to 0x624590; docs/HOOK.md, "The windows
// and the simple controls"): the console's ShowBriefing opens it, over the
// current mission's briefings and goals, and the credits' window (0x625580 to
// 0x626d5f), of which only what ends it and what reads a line are here.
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

// --- the briefing -----------------------------------------------------------

enum {
    BRIEFING_OPEN = 1,
    BRIEFING_CHANGED = 2,               // asked for again while it's open
    BRIEFING_PAUSED = 4                 // it paused the game, which goes on as it closes
};

extern "C" int DAT_00a3c950;            // whether the command was registered
extern "C" int DAT_00a3c954;            // the briefing shown, by number
extern "C" int DAT_00a3c958;            // the bits above
extern "C" const char DAT_00751d20[];   // ShowBriefing
extern "C" const WCHAR DAT_00747eac[];   // the format of a number out of a count

// A string passed by value: a copy, which who gets it lets go of
struct Passed_briefing : public WideText {
    __forceinline Passed_briefing(const WideText &text)
    {
        *(Buffer *volatile *)&buffer = 0;
        buffer = text.buffer;
        buffer->references++;
    }
};

// The same by the copy constructor (0x624a90, below)
struct Type_00624a90 : public WideText {
    Type_00624a90(const WideText &text);
};

extern "C" int DAT_00a3c95c;            // how many goals are shown
extern "C" int LSDAT_00a5db00;          // how many of a briefing's lines
extern "C" const char DAT_00751d48[];   // the keys of the tabs' names: the briefings'
extern "C" const char DAT_00751d30[];   // and the goals'

extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);
// The window filled, for a text of its own or (0 and 1) the mission's
extern "C" int __stdcall FUN_00624590(Dialog *dialog, int text);
extern "C" void __stdcall FUN_00624ad0(Dialog *dialog, Passed_briefing text);
extern "C" void __stdcall FUN_006253a0(Dialog *dialog);             // the goals shown again
// A goal's text put in a window in lines as wide as the rectangle, which
// ends up under them
extern "C" void __stdcall FUN_006250d0(Dialog *window, Type_00624a90 text, RECT *rect);
extern "C" int __stdcall open_briefing(const char *text);
extern "C" int __stdcall FUN_00624360(Dialog *dialog, unsigned message, int a, int b);

extern "C" void FUN_00624250()
{
    DAT_00a3c950 = Command().FUN_006f1080(DAT_00751d20, open_briefing)->add();
}

// The briefing opened. The natives that add one pass 0, the panel 1
extern "C" int __stdcall open_briefing(const char *text)
{
    if (DAT_00a3c958 & BRIEFING_OPEN) {
        DAT_00a3c958 |= BRIEFING_CHANGED;
        return 1;
    }
    DAT_00a3c954 = -1;
    Dialog *dialog = (Dialog *)allocate_cleared(sizeof(Dialog));
    dialog = dialog ? dialog->FUN_00626db0(MAKEINTRESOURCE(0x88), 0) : 0;
    dialog->set_procedure(FUN_00624360, ADDRESS_WORD(text), 1, 0);
    dialog->give_up();
    return 1;
}

extern "C" void FUN_00624350()
{
    DAT_00a3c958 = 0;
}

// Which briefing of how many
static __forceinline void show_number(Dialog *dialog, WideText &text, int count)
{
    format_wide(&text, DAT_00747eac, DAT_00a3c954 + 1, count);
    dialog->FUN_0062afc0(0x55b, &text);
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
        found.FUN_006cde90();
        return 0;
    }
    GameFont *made = DAT_00a3d304[font];
    found.FUN_006cde90();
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
    mark->control_flags = mark->control_flags & ~0x3f00 | state << 8;
}

// A goal's text shown, beside its mark
static __forceinline void show_text(Dialog *page, Mission *mission, int index,
                                    const RECT &tab, RECT &rect, int size)
{
    rect.left += size + size / 2;
    rect.right = tab.right - size;
    FUN_006250d0(page, *mission->FUN_00624ab0(index), &rect);
}

// The window filled: a tab of the briefings, with the buttons to go through
// them, or of one text by its key; and for the mission's (0, or 1 to start
// at the goals) a tab of the goals
extern "C" int __stdcall FUN_00624590(Dialog *dialog, int text)
{
    RECT tab = {0, 0, 0, 0};
    RECT rect = {0, 0, 0, 0};
    WideText words;
    words.init();
    Mission *mission = g_current_level->mission;
    TabControl *tabs = (TabControl *)dialog->control(0x557);
    tabs->place_inside_frame(&tab);
    Class_0073c5d0 *page = made(&Class_0073c5d0::FUN_0063a450);
    page->FUN_0063a510(0x10000001, &tab, 0);
    look_up_text(&words, DAT_00751d48);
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
    list->FUN_006323a0(0x90804c45, &rect, page, 0x55a, 0);
    RECT inside = list->inner_place();
    LSDAT_00a5db00 = (inside.bottom - inside.top)
        / g_looks[LOOK_FONT]->found_font_first(0)->line();
    int half = size / 2;
    rect.top = rect.bottom + half;
    rect.bottom = rect.top + size;
    rect.left = tab.left + size;
    rect.right = rect.left + size * 2;
    made(&TextControl::construct)->LS_00638770(g_empty_text, 0x90000000, &rect, page,
                                                      0x55b, 0);
    rect.left = rect.right + size;
    rect.right = rect.left + size;
    made(&Button::construct)->make_button(g_empty_text, 0x90000000, &rect, page,
                                          0x559, g_looks[LOOK_BEFORE]);
    rect.left = rect.right + half;
    rect.right = rect.left + size;
    made(&Button::construct)->make_button(g_empty_text, 0x90000000, &rect, page,
                                          0x558, g_looks[LOOK_NEXT]);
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
                                          0x59b, g_looks[LOOK_UP]);
    rect.right -= wide;
    rect.left -= wide;
    made(&Button::construct)->make_button(g_empty_text, 0x90000000, &rect, page,
                                          0x59c, g_looks[LOOK_DOWN]);
    if ((unsigned)text > 1) {
        WideText own;
        own.init();
        look_up_text(&own, WORD_ADDRESS(const char *, text));
        FUN_00624ad0(page, own);
        own.destroy();
        words.release();
        return 1;
    }
    if (DAT_00a3c954 < 0 || DAT_00a3c954 >= mission->briefings.count)
        DAT_00a3c954 = mission->briefings.count - 1;
    show_number(dialog, words, mission->briefings.count);
    if (DAT_00a3c954 >= 0)
        FUN_00624ad0(page, *mission->FUN_00624580(DAT_00a3c954));
    Class_0073c5d0 *goals = made(&Class_0073c5d0::FUN_0063a450);
    goals->FUN_0063a510(0x10000001, &tab, 0);
    look_up_text(&words, DAT_00751d30);
    if (!tabs->insert_page(1, goals, words.buffer->text, 0)) {
        words.release();
        return 0;
    }
    goals->give_up();
    height = g_looks[LOOK_GOAL]->width;
    rect.top = tab.top + height;
    rect.bottom = rect.top + height;
    DAT_00a3c95c = 0;
    for (int i = 0; i < mission->field_50.count; i++) {
        if (mission->field_50.elements[i].field_8) {
            TextControl *mark = made(&TextControl::construct);
            rect.left = tab.left + height;
            rect.right = rect.left + height;
            mark->LS_00638770(g_empty_text, 0x90000000, &rect, goals, 0,
                               g_looks[LOOK_GOAL]);
            int state = mission->field_50.elements[i].field_4;
            if (state & GOAL_1) {
                set_look(mark, GOAL_1);
                mark->update();
            } else if (state & GOAL_2) {
                set_look(mark, GOAL_2);
                mark->update();
            }
            show_text(goals, mission, i, tab, rect, height);
            DAT_00a3c95c++;
        }
    }
    tabs->FUN_00639e80(text != 0);
    words.release();
    return 1;
}

extern "C" int __stdcall FUN_00624360(Dialog *dialog, unsigned message, int a, int b)
{
    WideText text;
    text.init();
    switch (message) {
    case 1:
        FUN_00624590(dialog, b);
        DAT_00a3c958 |= BRIEFING_OPEN;
        if (!is_paused()) {
            DAT_00a3c958 |= BRIEFING_PAUSED;
            pause_game(!is_paused());
        }
        break;
    case 0:
        switch ((unsigned)a) {
        case IDOK:
            dialog->close(-1);
            DAT_00a3c958 &= ~BRIEFING_OPEN;
            break;
        case 0x558: {
            Mission *mission = g_current_level->mission;
            if (DAT_00a3c954 < mission->briefings.count - 1) {
                DAT_00a3c954++;
                show_number(dialog, text, mission->briefings.count);
            }
            if (DAT_00a3c954 >= 0)
                FUN_00624ad0(dialog, *mission->FUN_00624580(DAT_00a3c954));
            break;
        }
        case 0x559: {
            Mission *mission = g_current_level->mission;
            if (DAT_00a3c954 > 0) {
                DAT_00a3c954--;
                show_number(dialog, text, mission->briefings.count);
            }
            if (DAT_00a3c954 >= 0)
                FUN_00624ad0(dialog, *mission->FUN_00624580(DAT_00a3c954));
            break;
        }
        case 0x59b: {
            ListControl *list = (ListControl *)dialog->control(0x55a);
            int line = list->first_line - LSDAT_00a5db00;
            if (line <= 0) {
                line = 0;
                enable(dialog, 0x59b, 0);
            }
            enable(dialog, 0x59c, 1);
            list->scroll_to(line);
            break;
        }
        case 0x59c: {
            ListControl *list = (ListControl *)dialog->control(0x55a);
            int line = list->first_line + LSDAT_00a5db00;
            if (list->texts.count - line <= LSDAT_00a5db00) {
                line = list->texts.count - LSDAT_00a5db00;
                enable(dialog, 0x59c, 0);
            }
            enable(dialog, 0x59b, 1);
            list->scroll_to(line);
            break;
        }
        }
        // and what the bars do
    case WM_HSCROLL:
    case WM_VSCROLL: {
        ListControl *list = (ListControl *)dialog->control(0x55a);
        int first = list->first_line;
        enable(dialog, 0x59b, first > 0);
        int lines = list->texts.count;
        Control *next = (Control *)dialog->control(0x59c);
        next->enable(lines - first > LSDAT_00a5db00);
        break;
    }
    case WM_TIMER:
        if (DAT_00a3c958 & BRIEFING_CHANGED) {
            DAT_00a3c958 &= ~BRIEFING_CHANGED;
            show_number(dialog, text, g_current_level->mission->briefings.count);
            FUN_006253a0(dialog);
        }
        break;
    case 2:
        DAT_00a3c958 &= ~BRIEFING_OPEN;
        if (DAT_00a3c958 & BRIEFING_PAUSED) {
            pause_game(!is_paused());
            DAT_00a3c958 &= ~BRIEFING_PAUSED;
        }
        break;
    case WM_KEYDOWN:
        switch (b & 0xff) {
        case VK_RETURN:
        case VK_ESCAPE:
            dialog->close(-1);
            DAT_00a3c958 &= ~BRIEFING_OPEN;
        }
        break;
    }
    int result = default_dialog_procedure(dialog, message, a, b);
    text.release();
    return result;
}

WideText *Mission::FUN_00624580(int index)
{
    return &briefings.elements[index];
}

WideText *Mission::FUN_00624ab0(int index)
{
    return &field_50.elements[index].field_0;
}

// The copy constructor, out of line
WideText *WideText::FUN_00624a90(const WideText *other)
{
    const WideText *text = *(const WideText *volatile *)&other;
    *(Buffer *volatile *)&buffer = 0;
    buffer = text->buffer;
    buffer->references++;
    return this;
}

extern "C" void __stdcall FUN_006253a0(Dialog *dialog)
{
    TabControl *tabs = (TabControl *)dialog->control(0x557);
    RECT tab = {0, 0, 0, 0};
    RECT rect = {0, 0, 0, 0};
    Mission *mission = g_current_level->mission;
    tabs->place_inside_frame(&tab);
    Dialog *page = tabs->page(1);
    int size = g_looks[LOOK_GOAL]->width;
    rect.top = tab.top + size;
    rect.bottom = rect.top + size;
    int shown = 0;
    for (int i = 0; i < mission->field_50.count; i++) {
        if (mission->field_50.elements[i].field_8) {
            if (shown < DAT_00a3c95c) {
                next_line(rect);
            } else {
                rect.left = tab.left + size;
                rect.right = rect.left + size;
                TextControl *mark = made(&TextControl::construct);
                mark->LS_00638770(g_empty_text, 0x90000000, &rect, page, 0,
                                   g_looks[LOOK_GOAL]);
                int state = mission->field_50.elements[i].field_4;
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
    DAT_00a3c95c = shown;
}

// --- the credits ------------------------------------------------------------

static Dialog *const DAT_0073b0e4 = 0;          // none


extern "C" void FUN_006255a0()
{
    if (DAT_00a3c968)
        DAT_00a3c968->give_up();
}

extern "C" void FUN_00625580()
{
    DAT_00a3c968 = 0;
    atexit(FUN_006255a0);
}

extern "C" void FUN_006255e0()
{
    if (!(DAT_00a3c960 & 1)) {
        DAT_00a3c960 |= 1;
        if (DAT_00a3c964)
            DAT_00a3c964->give_up();
    }
}

// The next of a text's lines this wide, into out; at: where it starts, then
// where the next does, or 0 after the last
extern "C" WideText *__stdcall LS_006300f0(WideText *out, const WideText *text,
                                           int *at, int width, int whole);

extern "C" void __stdcall FUN_006250d0(Dialog *window, Type_00624a90 text, RECT *rect)
{
    int at = 0;
    GameFont *font = first_font(g_looks[LOOK_TEXT]);
    int width = rect->right - font->glyphs[' '].glyph_width * 2 - rect->left;
    do {
        WideText line;
        TextControl *shown = made(&TextControl::construct);
        shown->make_text(LS_006300f0(&line, &text, &at, width, 1)->buffer->text, 0x90000000,
                         rect, window, 0xffff, 0);
        line.destroy();
        next_line(*rect);
    } while (at > 0);
    text.release();
}

extern "C" void FUN_006255c0()
{
    DAT_00a3c964 = 0;
    atexit(FUN_006255e0);
}

// The credits' window's procedure: Escape or a click ends them
extern "C" int __stdcall FUN_00625900(Dialog *dialog, unsigned message, int a, int b)
{
    if ((message == WM_KEYDOWN || message == WM_LBUTTONUP)
        && ((BYTE)b == VK_ESCAPE || message == WM_LBUTTONUP) && DAT_00a3c96c & 1) {
        dialog->close(-1);
        if (DAT_00a3c968 && DAT_00a3c968->FUN_00546c50_s3())
            DAT_00a3c968->close(-1);
        Dialog *none = DAT_0073b0e4;
        if (DAT_00a3c968)
            DAT_00a3c968->give_up();
        DAT_00a3c968 = none;
        DAT_00a3c96c &= ~1;
        WideText *text = DAT_00a3c97c;
        if (text) {
            text->destroy();
            deallocate(text);
            DAT_00a3c97c = 0;
        }
    }
    return default_dialog_procedure(dialog, message, a, b);
}

Class_0073b100 *Class_0073b100::FUN_00626560(unsigned flags)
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
extern "C" WCHAR *__stdcall FUN_00626cd0(Stream *file, WCHAR *line)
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
