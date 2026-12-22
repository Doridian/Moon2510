// The briefing's window (0x624250 to 0x624590; docs/HOOK.md, "The windows
// and the simple controls"): the console's ShowBriefing opens it, over the
// current mission's briefings and goals, and the credits' window (0x625580 to
// 0x626d5f), of which only what ends it and what reads a line are here.
#include <windows.h>
#include <stdlib.h>
#include "console.h"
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
struct Passed_briefing : public LSType_00715ff0 {
    __forceinline Passed_briefing(const LSType_00715ff0 &text)
    {
        *(Buffer *volatile *)&field_0 = 0;
        field_0 = text.field_0;
        field_0->field_0++;
    }
};

// The same by the copy constructor (0x624a90, below)
struct Type_00624a90 : public LSType_00715ff0 {
    Type_00624a90(const LSType_00715ff0 &text);
};

extern "C" int DAT_00a3c95c;            // how many goals are shown
extern "C" int LSDAT_00a5db00;          // how many of a briefing's lines
extern "C" const char DAT_00751d48[];   // the keys of the tabs' names: the briefings'
extern "C" const char DAT_00751d30[];   // and the goals'

extern "C" int FUN_0040b030();          // whether the game is paused
extern "C" void __stdcall FUN_00652db0(int paused);
// The window filled, for a text of its own or (0 and 1) the mission's
extern "C" int __stdcall FUN_00624590(Class_0073b1bc *dialog, int text);
extern "C" void __stdcall FUN_00624ad0(Class_0073b1bc *dialog, Passed_briefing text);
extern "C" void __stdcall FUN_006253a0(Class_0073b1bc *dialog);     // the goals shown again
// A goal's text put in a window in lines as wide as the rectangle, which
// ends up under them
extern "C" void __stdcall FUN_006250d0(Class_0073b1bc *window, Type_00624a90 text, RECT *rect);
extern "C" int __stdcall FUN_006242c0(const char *text);
extern "C" int __stdcall FUN_00624360(Class_0073b1bc *dialog, unsigned message, int a, int b);

extern "C" void FUN_00624250()
{
    DAT_00a3c950 = Command().FUN_006f1080(DAT_00751d20, FUN_006242c0)->FUN_006f1480();
}

// The briefing opened. The natives that add one pass 0, the panel 1
extern "C" int __stdcall FUN_006242c0(const char *text)
{
    if (DAT_00a3c958 & BRIEFING_OPEN) {
        DAT_00a3c958 |= BRIEFING_CHANGED;
        return 1;
    }
    DAT_00a3c954 = -1;
    Class_0073b1bc *dialog = (Class_0073b1bc *)FUN_006f32e0(sizeof(Class_0073b1bc));
    dialog = dialog ? dialog->FUN_00626db0(MAKEINTRESOURCE(0x88), 0) : 0;
    dialog->FUN_00629420(FUN_00624360, (int)text, 1, 0);
    dialog->give_up();
    return 1;
}

extern "C" void FUN_00624350()
{
    DAT_00a3c958 = 0;
}

// Which briefing of how many
static __forceinline void show_number(Class_0073b1bc *dialog, LSType_00715ff0 &text, int count)
{
    LS_00408f00(&text, DAT_00747eac, DAT_00a3c954 + 1, count);
    dialog->FUN_0062afc0(0x55b, &text);
}

// A window made
template <class T>
static __forceinline T *made(T *(T::*construct)())
{
    T *window = (T *)FUN_006f32e0(sizeof(T));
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
static __forceinline int look_width(Class_0073c898 *look)
{
    int width = look->field_8;
    if (width < 0) {
        const RECT *piece = state_piece(look, 0, 0);
        width = -width + (piece->right - piece->left);
    }
    return width;
}

// The font of a look's first state, its number read inline, or 0
static __forceinline Type_0065de70 *first_font(Class_0073c898 *look)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.find(0, found);
    int font = found.field_0->field_8.first();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// The buttons that scroll the briefing's lines as they can be pressed
static __forceinline void enable(Class_0073b1bc *dialog, int id, int on)
{
    ((Class_0073badc *)dialog->FUN_0062a140(id))->FUN_0062b220(on);
}

// A line further down: as high, under the last
static __forceinline void next_line(RECT &rect)
{
    rect.bottom = rect.bottom * 2 - rect.top;
    rect.top += (rect.bottom - rect.top) / 2;
}

// How a goal's mark looks: as the state it stands in has it
enum { GOAL_1 = 1, GOAL_2 = 2 };
static __forceinline void set_look(Class_0073b310 *mark, unsigned state)
{
    mark->field_64 = mark->field_64 & ~0x3f00 | state << 8;
}

// A goal's text shown, beside its mark
static __forceinline void show_text(Class_0073b1bc *page, Class_0073ac24 *mission, int index,
                                    const RECT &tab, RECT &rect, int size)
{
    rect.left += size + size / 2;
    rect.right = tab.right - size;
    FUN_006250d0(page, *mission->FUN_00624ab0(index), &rect);
}

// The window filled: a tab of the briefings, with the buttons to go through
// them, or of one text by its key; and for the mission's (0, or 1 to start
// at the goals) a tab of the goals
extern "C" int __stdcall FUN_00624590(Class_0073b1bc *dialog, int text)
{
    RECT tab = {0, 0, 0, 0};
    RECT rect = {0, 0, 0, 0};
    LSType_00715ff0 words;
    words.init();
    Class_0073ac24 *mission = DAT_00767abc->field_20;
    Class_0073b520 *tabs = (Class_0073b520 *)dialog->FUN_0062a140(0x557);
    tabs->FUN_00667850(&tab);
    Class_0073c5d0 *page = made(&Class_0073c5d0::FUN_0063a450);
    page->FUN_0063a510(0x10000001, &tab, 0);
    look_up_text(&words, DAT_00751d48);
    if (!tabs->FUN_00639730(0, page, words.field_0->field_c, 0)) {
        words.release();
        return 0;
    }
    page->give_up();
    int height = DAT_00a3d2ec[LOOK_NEXT]->field_c;
    int size = look_width(DAT_00a3d2ec[LOOK_NEXT]);
    rect = tab;
    rect.bottom -= height * 2;
    Class_0073b8b0 *list = made(&Class_0073b8b0::FUN_006321b0);
    list->FUN_006323a0(0x90804c45, &rect, page, 0x55a, 0);
    RECT inside = list->FUN_006676d0();
    LSDAT_00a5db00 = (inside.bottom - inside.top)
        / DAT_00a3d2ec[LOOK_FONT]->found_font_first(0)->line();
    int half = size / 2;
    rect.top = rect.bottom + half;
    rect.bottom = rect.top + size;
    rect.left = tab.left + size;
    rect.right = rect.left + size * 2;
    made(&Class_0073b310::FUN_0062bab0)->LS_00638770(DAT_00759e7c, 0x90000000, &rect, page,
                                                      0x55b, 0);
    rect.left = rect.right + size;
    rect.right = rect.left + size;
    made(&Class_0073b264::FUN_0062c570)->FUN_0062c660(DAT_00759e7c, 0x90000000, &rect, page,
                                                      0x559, DAT_00a3d2ec[LOOK_BEFORE]);
    rect.left = rect.right + half;
    rect.right = rect.left + size;
    made(&Class_0073b264::FUN_0062c570)->FUN_0062c660(DAT_00759e7c, 0x90000000, &rect, page,
                                                      0x558, DAT_00a3d2ec[LOOK_NEXT]);
    // The buttons that scroll it, from the right
    rect.right = tab.right - size;
    Class_0073c898 *up = DAT_00a3d2ec[LOOK_UP];
    int beside = up->field_8;
    if (beside < 0) {
        state_piece(up, 0, 0);
        beside = -beside;
    }
    const RECT *piece = state_piece(up, 0, 0);
    int wide = beside + (piece->right - piece->left) * 3;
    rect.left = rect.right - wide;
    made(&Class_0073b264::FUN_0062c570)->FUN_0062c660(DAT_00759e7c, 0x90000000, &rect, page,
                                                      0x59b, DAT_00a3d2ec[LOOK_UP]);
    rect.right -= wide;
    rect.left -= wide;
    made(&Class_0073b264::FUN_0062c570)->FUN_0062c660(DAT_00759e7c, 0x90000000, &rect, page,
                                                      0x59c, DAT_00a3d2ec[LOOK_DOWN]);
    if ((unsigned)text > 1) {
        LSType_00715ff0 own;
        own.init();
        look_up_text(&own, (const char *)text);
        FUN_00624ad0(page, own);
        own.destroy();
        words.release();
        return 1;
    }
    if (DAT_00a3c954 < 0 || DAT_00a3c954 >= mission->field_64.field_8)
        DAT_00a3c954 = mission->field_64.field_8 - 1;
    show_number(dialog, words, mission->field_64.field_8);
    if (DAT_00a3c954 >= 0)
        FUN_00624ad0(page, *mission->FUN_00624580(DAT_00a3c954));
    Class_0073c5d0 *goals = made(&Class_0073c5d0::FUN_0063a450);
    goals->FUN_0063a510(0x10000001, &tab, 0);
    look_up_text(&words, DAT_00751d30);
    if (!tabs->FUN_00639730(1, goals, words.field_0->field_c, 0)) {
        words.release();
        return 0;
    }
    goals->give_up();
    height = DAT_00a3d2ec[LOOK_GOAL]->field_8;
    rect.top = tab.top + height;
    rect.bottom = rect.top + height;
    DAT_00a3c95c = 0;
    for (int i = 0; i < mission->field_50.field_8; i++) {
        if (mission->field_50.field_4[i].field_8) {
            Class_0073b310 *mark = made(&Class_0073b310::FUN_0062bab0);
            rect.left = tab.left + height;
            rect.right = rect.left + height;
            mark->LS_00638770(DAT_00759e7c, 0x90000000, &rect, goals, 0,
                               DAT_00a3d2ec[LOOK_GOAL]);
            int state = mission->field_50.field_4[i].field_4;
            if (state & GOAL_1) {
                set_look(mark, GOAL_1);
                mark->FUN_0065f2c0();
            } else if (state & GOAL_2) {
                set_look(mark, GOAL_2);
                mark->FUN_0065f2c0();
            }
            show_text(goals, mission, i, tab, rect, height);
            DAT_00a3c95c++;
        }
    }
    tabs->FUN_00639e80(text != 0);
    words.release();
    return 1;
}

extern "C" int __stdcall FUN_00624360(Class_0073b1bc *dialog, unsigned message, int a, int b)
{
    LSType_00715ff0 text;
    text.init();
    switch (message) {
    case 1:
        FUN_00624590(dialog, b);
        DAT_00a3c958 |= BRIEFING_OPEN;
        if (!FUN_0040b030()) {
            DAT_00a3c958 |= BRIEFING_PAUSED;
            FUN_00652db0(!FUN_0040b030());
        }
        break;
    case 0:
        switch (a) {
        case IDOK:
            dialog->FUN_006278e0(-1);
            DAT_00a3c958 &= ~BRIEFING_OPEN;
            break;
        case 0x558: {
            Class_0073ac24 *mission = DAT_00767abc->field_20;
            if (DAT_00a3c954 < mission->field_64.field_8 - 1) {
                DAT_00a3c954++;
                show_number(dialog, text, mission->field_64.field_8);
            }
            if (DAT_00a3c954 >= 0)
                FUN_00624ad0(dialog, *mission->FUN_00624580(DAT_00a3c954));
            break;
        }
        case 0x559: {
            Class_0073ac24 *mission = DAT_00767abc->field_20;
            if (DAT_00a3c954 > 0) {
                DAT_00a3c954--;
                show_number(dialog, text, mission->field_64.field_8);
            }
            if (DAT_00a3c954 >= 0)
                FUN_00624ad0(dialog, *mission->FUN_00624580(DAT_00a3c954));
            break;
        }
        case 0x59b: {
            Class_0073b8b0 *list = (Class_0073b8b0 *)dialog->FUN_0062a140(0x55a);
            int line = list->field_e0 - LSDAT_00a5db00;
            if (line <= 0) {
                line = 0;
                enable(dialog, 0x59b, 0);
            }
            enable(dialog, 0x59c, 1);
            list->FUN_00635320(line);
            break;
        }
        case 0x59c: {
            Class_0073b8b0 *list = (Class_0073b8b0 *)dialog->FUN_0062a140(0x55a);
            int line = list->field_e0 + LSDAT_00a5db00;
            if (list->field_78.field_8 - line <= LSDAT_00a5db00) {
                line = list->field_78.field_8 - LSDAT_00a5db00;
                enable(dialog, 0x59c, 0);
            }
            enable(dialog, 0x59b, 1);
            list->FUN_00635320(line);
            break;
        }
        }
        // and what the bars do
    case WM_HSCROLL:
    case WM_VSCROLL: {
        Class_0073b8b0 *list = (Class_0073b8b0 *)dialog->FUN_0062a140(0x55a);
        int first = list->field_e0;
        enable(dialog, 0x59b, first > 0);
        enable(dialog, 0x59c, list->field_78.field_8 - first > LSDAT_00a5db00);
        break;
    }
    case WM_TIMER:
        if (DAT_00a3c958 & BRIEFING_CHANGED) {
            DAT_00a3c958 &= ~BRIEFING_CHANGED;
            show_number(dialog, text, DAT_00767abc->field_20->field_64.field_8);
            FUN_006253a0(dialog);
        }
        break;
    case 2:
        DAT_00a3c958 &= ~BRIEFING_OPEN;
        if (DAT_00a3c958 & BRIEFING_PAUSED) {
            FUN_00652db0(!FUN_0040b030());
            DAT_00a3c958 &= ~BRIEFING_PAUSED;
        }
        break;
    case WM_KEYDOWN:
        switch (b & 0xff) {
        case VK_RETURN:
        case VK_ESCAPE:
            dialog->FUN_006278e0(-1);
            DAT_00a3c958 &= ~BRIEFING_OPEN;
        }
        break;
    }
    int result = FUN_00629760(dialog, message, a, b);
    text.release();
    return result;
}

LSType_00715ff0 *Class_0073ac24::FUN_00624580(int index)
{
    return &field_64.field_4[index];
}

LSType_00715ff0 *Class_0073ac24::FUN_00624ab0(int index)
{
    return &field_50.field_4[index].field_0;
}

// The copy constructor, out of line
LSType_00715ff0 *LSType_00715ff0::FUN_00624a90(const LSType_00715ff0 *other)
{
    const LSType_00715ff0 *text = *(const LSType_00715ff0 *volatile *)&other;
    *(Buffer *volatile *)&field_0 = 0;
    field_0 = text->field_0;
    field_0->field_0++;
    return this;
}

extern "C" void __stdcall FUN_006253a0(Class_0073b1bc *dialog)
{
    Class_0073b520 *tabs = (Class_0073b520 *)dialog->FUN_0062a140(0x557);
    RECT tab = {0, 0, 0, 0};
    RECT rect = {0, 0, 0, 0};
    Class_0073ac24 *mission = DAT_00767abc->field_20;
    tabs->FUN_00667850(&tab);
    Class_0073b1bc *page = tabs->page(1);
    int size = DAT_00a3d2ec[LOOK_GOAL]->field_8;
    rect.top = tab.top + size;
    rect.bottom = rect.top + size;
    int shown = 0;
    for (int i = 0; i < mission->field_50.field_8; i++) {
        if (mission->field_50.field_4[i].field_8) {
            if (shown < DAT_00a3c95c) {
                next_line(rect);
            } else {
                rect.left = tab.left + size;
                rect.right = rect.left + size;
                Class_0073b310 *mark = made(&Class_0073b310::FUN_0062bab0);
                mark->LS_00638770(DAT_00759e7c, 0x90000000, &rect, page, 0,
                                   DAT_00a3d2ec[LOOK_GOAL]);
                int state = mission->field_50.field_4[i].field_4;
                if (state & GOAL_1) {
                    set_look(mark, GOAL_1);
                    mark->FUN_0065f2c0();
                } else if (state & GOAL_2) {
                    set_look(mark, GOAL_2);
                    mark->FUN_0065f2c0();
                }
                show_text(page, mission, i, tab, rect, size);
                shown++;
            }
        }
    }
    DAT_00a3c95c = shown;
}

// --- the credits ------------------------------------------------------------

extern "C" BYTE DAT_00a3c960;           // bit 0: the window behind is let go of
extern "C" Class_0073b1bc *DAT_00a3c964;    // the window
extern "C" Class_0073b1bc *DAT_00a3c968;    // the one behind it
extern "C" int DAT_00a3c96c;            // bit 0: they're shown
extern "C" LSType_00715ff0 *DAT_00a3c97c; // the text
static Class_0073b1bc *const DAT_0073b0e4 = 0;  // none


// The credits' text on their window
class Class_0073b100 : public Class_0073b97c {
public:
    Class_0073b100 *FUN_00626560(unsigned flags);   // slot 0: the deleting destructor

    static const Vftable vftable;
};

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
extern "C" LSType_00715ff0 *__stdcall LS_006300f0(LSType_00715ff0 *out, const LSType_00715ff0 *text,
                                                  int *at, int width, int whole);

extern "C" void __stdcall FUN_006250d0(Class_0073b1bc *window, Type_00624a90 text, RECT *rect)
{
    int at = 0;
    Type_0065de70 *font = first_font(DAT_00a3d2ec[LOOK_TEXT]);
    int width = rect->right - font->field_5c[' '].field_2 * 2 - rect->left;
    do {
        LSType_00715ff0 line;
        Class_0073b310 *shown = made(&Class_0073b310::FUN_0062bab0);
        shown->FUN_0062baf0(LS_006300f0(&line, &text, &at, width, 1)->field_0->field_c, 0x90000000,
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
extern "C" int __stdcall FUN_00625900(Class_0073b1bc *dialog, unsigned message, int a, int b)
{
    if ((message == WM_KEYDOWN || message == WM_LBUTTONUP)
        && ((BYTE)b == VK_ESCAPE || message == WM_LBUTTONUP) && DAT_00a3c96c & 1) {
        dialog->FUN_006278e0(-1);
        if (DAT_00a3c968 && DAT_00a3c968->FUN_00546c50_s3())
            DAT_00a3c968->FUN_006278e0(-1);
        Class_0073b1bc *none = DAT_0073b0e4;
        if (DAT_00a3c968)
            DAT_00a3c968->give_up();
        DAT_00a3c968 = none;
        DAT_00a3c96c &= ~1;
        LSType_00715ff0 *text = DAT_00a3c97c;
        if (text) {
            text->destroy();
            FUN_0071e2bc(text);
            DAT_00a3c97c = 0;
        }
    }
    return FUN_00629760(dialog, message, a, b);
}

Class_0073b100 *Class_0073b100::FUN_00626560(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_00635700();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// The next line of the credits' file that says something: without the spaces
// before it and the control characters after it, "//" comments passed over;
// 0 at the end
extern "C" WCHAR *__stdcall FUN_00626cd0(Class_0073d078 *file, WCHAR *line)
{
    while (!(file->field_8 & 1)) {
        Class_0073d078 *read = file->LS_0070bc40(line, 0x104, '\n');
        if (!(read->field_4 & 3) || read->field_8)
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
