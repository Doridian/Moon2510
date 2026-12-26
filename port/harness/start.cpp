// A game started from the menus without a hand on the mouse (tools/port_replay.py):
// MOON_START=skirmish, ucs, ed, lc or tutorial (Lunar Corporation's). The pages are the
// menu's own, one after the other, each told what a click on its button tells it: a new
// player "replay", and for a skirmish the first map with its own starting conditions.
// A briefing that pauses the game is closed as Return does it, unless the game has input
// by frame, which does that itself (play/input.cpp).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <windows.h>
#include "play/trace.h"
#include "../../src/dialogflags.h"
#include "../../src/window.h"
#include "../../src/widgets.h"
#include "../../src/gamesetup.h"
#include "../../src/setuppage.h"
#include "../../src/windowmessages.h"
#include "../../src/state.h"

void choose_skirmish(Dialog *page);     // netgame.cpp
extern "C" Dialog *g_main_menu_dialog;  // the page's own, over the menu's window, if it has one
extern "C" Dialog *g_main_menu_window;
extern "C" int g_view_layout;
extern "C" ScreenState g_panels_shown;
extern "C" int g_mouse_position, g_mouse_position_y;    // the pointer, in eighths
extern "C" WindowArrayInUse g_shown_windows;
extern "C" int g_shown_briefing_bits;   // 1: a briefing is open (src/briefing.cpp)
extern "C" int briefing_procedure(Dialog *dialog, unsigned message, int id, int param);

// The menu's pages, by the low bits of their number; the others say whose they are
enum { PAGE_FIRST = 0, PAGE_PLAYERS = 1, PAGE_CAMPAIGN = 2, PAGE_SKIRMISH = 3 };

enum {
    NAME_ID = 0x4d9,                    // the players' page: a new one's name (src/profiles.cpp)
    START_ID = 0x109,                   // the skirmish's button that starts it (src/setuppage.cpp)
    CONDITIONS_ID = 0x461               // and its box of starting conditions, the map's own first
};

static const struct Way {
    const char *name;
    int whose;                          // the pages' upper bits
    int begins;                         // what the campaign's page is told: src/panels.cpp's MENU_CAMPAIGNS on
    int mouse_x, mouse_y;               // where the last button is: a hand's click leaves the pointer there, and
                                        // the first frame of the map finds what's under it
} WAYS[] = {
    { "skirmish", 0xa0, 0, 517, 549 }, { "ucs", 0x20, 0x101, 299, 94 }, { "ed", 0x40, 0x102, 299, 94 },
    { "lc", 0x60, 0x103, 299, 94 }, { "tutorial", 0x60, 0x106, 299, 200 },
};

static const Way *way()
{
    const char *asked = getenv("MOON_START");
    for (const Way &one : WAYS)
        if (asked && !strcmp(asked, one.name))
            return &one;
    if (asked) {
        say("MOON_START: no such game\n");
        _exit(1);
    }
    return 0;
}

static void on_page(const Way &to, Dialog *page, int number)
{
    switch (number) {
    case PAGE_FIRST:
        page->message(TOLD_USED, to.whose | PAGE_PLAYERS, 0);
        break;
    case PAGE_PLAYERS: {
        WideText name;
        name.make(L"replay");
        page->set_wide_text(NAME_ID, &name);
        name.release();
        page->message(TOLD_USED, to.begins ? PAGE_CAMPAIGN : PAGE_SKIRMISH, NAME_ID);
        break;
    }
    case PAGE_CAMPAIGN:
        page->message(TOLD_USED, to.begins, 0);
        break;
    case PAGE_SKIRMISH:
        box(page, CONDITIONS_ID)->select_line(0);
        page->message(TOLD_COMBO_CHOSEN, CONDITIONS_ID, 0);
        if (getenv("MOON_COMPUTERS"))
            choose_skirmish(page);
        page->message(TOLD_USED, START_ID, 0);
        break;
    }
}

// Each frame, on the main thread
void start_frame()
{
    static const Way *const to = way();
    static const bool has_input = getenv("E2150_INPUT_IN") != 0;
    static int done = -1;               // the page that has been told
    static bool plays;                  // the game has begun: the menus after it are its input's
    if (!to)
        return;
    if (g_view_layout < 4) {
        plays = true;
        for (int i = g_shown_windows.count - 1; !has_input && g_shown_briefing_bits & 1 && i >= 0; i--) {
            Dialog *shown = (Dialog *)g_shown_windows.elements[i];
            if (shown->procedure == briefing_procedure)
                shown->message(WM_KEYDOWN, 0, VK_RETURN);
        }
        return;
    }
    if (plays)
        return;
    // Once it stands: a page slides in
    static DWORD flags;
    static int still;
    Dialog *page = g_main_menu_dialog ? g_main_menu_dialog : g_main_menu_window;
    int number = (int)(g_panels_shown.bits >> 8 & 0xff);
    if (!page || number == done || !(page->dialog_flags & DIALOG_OPEN))
        return;
    still = page->dialog_flags == flags ? still + 1 : 0;
    flags = page->dialog_flags;
    if (still < 5)
        return;
    still = 0;
    done = number;
    g_mouse_position = to->mouse_x * 8;
    g_mouse_position_y = to->mouse_y * 8;
    char line[40];
    snprintf(line, sizeof line, "start: page %#x\n", number);
    say(line);
    if (number & 0x1f)
        on_page(*to, page, number & 0x1f);
    else
        on_page(*to, page, PAGE_FIRST);
}
