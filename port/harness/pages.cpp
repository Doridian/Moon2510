// The menu's pages driven from outside: with MOON_PAGES=FILE the harness takes
// commands from the pipe FILE, a line each, one each frame, and answers each with a line in
// FILE.said (tools/net_pages.py makes both, and clicks with the display's mouse).
//
//   page            the page's number, or - without one
//   text ID         a control's text, or - if it isn't there
//   place ID        the middle of a control on the screen, or - if it can't be seen
//   box ID          the same of the topmost window, such as a question's box
//   mouse           where the game's own pointer is
//   clipboard       what's in the clipboard
//   copy TEXT       the clipboard filled
//   invite TEXT     the host's page has this for the session's invite; without TEXT the
//                   session's again
//   close           the window's close button, as if it were clicked once
//   player I        the number of the session's player at place I, or -
//   put out I       that player put out of the session, by the host's program
//   escape at PAGE  Escape as soon as that page shows, before its first tick: a slow machine's player
//                   can be as quick
//   stand SECONDS   the program's frames stand still for so long; its connection doesn't
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <time.h>
#include <unistd.h>
#include "../platform/window.h"     // (before windows.h, whose max is a macro)

#include <windows.h>
#include "../../src/window.h"
#include "../../src/widgets.h"
#include "../../src/network.h"
#include "../../src/gamesetup.h"
#include "../../src/looks.h"
#include "../../src/state.h"
#include "../platform/windows_objects.h"
#include "../net/session.h"

extern "C" Dialog *g_main_menu_dialog;
extern "C" int g_view_layout;
extern "C" int g_mouse_position, g_mouse_position_y;     // the pointer, in eighths
extern "C" PlayersArray g_session_players;
extern "C" ScreenState g_panels_shown;

static std::string text_of(int id)
{
    WideText text;
    text.init();
    std::string made = "-";
    if (g_main_menu_dialog && g_main_menu_dialog->control(id) && g_main_menu_dialog->get_wide_text(id, &text))
        made = platform::utf8_of(text.chars());
    text.release();
    for (char &c : made)
        if (c == '\n')
            c = ' ';                    // (an answer is one line)
    return made;
}

static std::string place_of(Dialog *window, int id)
{
    Window *control = window ? window->control(id) : 0;
    if (!control || (control->window_flags & 0x80))
        return "-";
    const RECT &place = control->screen_place;
    return std::to_string((place.left + place.right) / 2) + " " + std::to_string((place.top + place.bottom) / 2);
}

// What the page has of the session's players
static std::string player_at(int index, bool put_out)
{
    std::string name = "-";
    WaitForSingleObject(g_turns_mutex, INFINITE);
    if (index < g_session_players.count) {
        const SessionPlayer &player = g_session_players.elements[index];
        name = std::to_string(player.number);
        if (put_out)
            name = put_player_out(index) ? "put out" : "refused";
    }
    ReleaseSemaphore(g_turns_mutex, 1, 0);
    return name;
}

static int g_page_to_escape = -1;
static int g_stands;                    // seconds

static int shown_page() { return g_view_layout < 4 || !g_main_menu_dialog ? -1 : g_panels_shown.bits >> 8 & 0xff; }

static std::string answer(const std::string &asked)
{
    size_t space = asked.find(' ');
    std::string what = asked.substr(0, space), rest = space == std::string::npos ? "" : asked.substr(space + 1);
    if (what == "page") {
        if (shown_page() < 0)
            return "-";
        char number[16];
        sprintf(number, "%#x", shown_page());
        return number;
    }
    if (what == "text")
        return text_of((int)strtol(rest.c_str(), 0, 0));
    if (what == "place")
        return place_of(g_main_menu_dialog, (int)strtol(rest.c_str(), 0, 0));
    if (what == "box")
        return place_of(g_shown_windows.count ? (Dialog *)g_shown_windows.elements[g_shown_windows.count - 1] : 0,
                        (int)strtol(rest.c_str(), 0, 0));
    if (what == "mouse")
        return std::to_string(g_mouse_position / 8) + " " + std::to_string(g_mouse_position_y / 8);
    if (what == "player")
        return player_at(atoi(rest.c_str()), false);
    if (what == "put" && !rest.compare(0, 4, "out "))
        return player_at(atoi(rest.c_str() + 4), true);
    if (what == "escape" && !rest.compare(0, 3, "at ")) {
        g_page_to_escape = (int)strtol(rest.c_str() + 3, 0, 0);
        return "will";
    }
    if (what == "stand") {
        g_stands = atoi(rest.c_str());
        return "will";
    }
    if (what == "close") {
        platform::Event event = {};
        event.kind = platform::Event::Close;
        platform::push_event(event);
        return "asked";
    }
    if (what == "invite") {
        // The host's page shows this one, or the session's again
        static std::string instead;
        instead = rest;
        moon_session_invite_instead = instead.empty() ? 0 : instead.c_str();
        return "shown";
    }
    if (what == "clipboard")
        return platform::clipboard_text();
    if (what == "copy")
        return platform::set_clipboard_text(rest) ? "copied" : "-";
    return "?";
}

// Each frame, on the main thread
void pages_frame()
{
    static const char *const asked_in = getenv("MOON_PAGES");
    static int asks = -1, says = -1;
    static std::string came;
    if (!asked_in)
        return;
    if (asks < 0) {
        // No test is for other machines, also where the page says that they can join
        moon_session_listens_only_at = "127.0.0.1:0";
        // (both ways, so that neither end's closing shows)
        asks = open(asked_in, O_RDWR | O_NONBLOCK | O_CLOEXEC);
        says = open((std::string(asked_in) + ".said").c_str(), O_RDWR | O_CLOEXEC);
        if (asks < 0 || says < 0) {
            fprintf(stderr, "harness: MOON_PAGES: %s\n", strerror(errno));
            _exit(1);
        }
    }
    if (g_page_to_escape >= 0 && shown_page() == g_page_to_escape) {
        g_page_to_escape = -1;
        g_main_menu_dialog->message(WM_KEYUP, 0, VK_ESCAPE);
    }
    if (g_stands) {
        // (sleep can be cut short by a signal of the hub's library)
        for (time_t end = time(0) + g_stands; time(0) < end;)
            sleep(1);
        g_stands = 0;
    }
    char some[4096];
    for (ssize_t size; (size = read(asks, some, sizeof some)) > 0;)
        came.append(some, size);
    size_t end = came.find('\n');
    if (end == std::string::npos)
        return;
    std::string line = came.substr(0, end);
    came.erase(0, end + 1);
    dprintf(says, "%s\n", answer(line).c_str());
}
