// The menu's pages driven from outside: with MOON_PAGES=FILE the harness takes
// commands from FILE as it grows, a line each, one each frame, and answers each with a line in
// the pipe FILE.said (tools/net_pages.py makes both, and clicks with the display's mouse).
// (A program in Wine can write into a pipe of the file system, but not read from one)
//
//   page            the page's number, or - without one
//   text ID         a control's text, or - if it isn't there
//   place ID        the middle of a control on the screen, or - if it can't be seen
//   box ID          the same of the topmost dialog, such as a question's box or the options
//   box text ID     a control's text there
//   box tab I       the middle of a tab's label there
//   box line ID I   a list's line, or that of a box's list, scrolled to where it shows: its middle
//   box line text ID I  its text
//   box chosen ID   the number of the line that's chosen there, and its text; or of a check box
//                   whether it's on, 1 or 0
//   box lines ID    how many lines there are
//   display         the picture's size, the window's, whether it's over the whole screen, and what draws
//   options         the options of a game opened, as its bar's button does
//   menu ID         the middle of an item of the game's menu, or - if it isn't open; 0: of the menu on the bar
//   ticks           the world's ticks so far, and whether it's paused, 1 or 0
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
#include <chrono>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <thread>
#include "../platform/system.h"
#include "../platform/window.h"     // (before windows.h, whose max is a macro)

#include <windows.h>
#include "../../src/window.h"
#include "../../src/widgets.h"
#include "../../src/dialog.h"
#include "../../src/network.h"
#include "../../src/gamesetup.h"
#include "../../src/looks.h"
#include "../../src/state.h"
#include "../../src/game.h"
#include "../../src/menu.h"
#include "../platform/windows_objects.h"
#include "../net/session.h"

extern "C" Dialog *g_main_menu_dialog;
extern "C" int g_view_layout;
extern "C" int g_mouse_position, g_mouse_position_y;     // the pointer, in eighths
extern "C" PlayersArray g_session_players;
extern "C" ScreenState g_panels_shown;
extern "C" int g_screen_width, g_screen_height;
extern "C" void open_options_window();
extern "C" unsigned g_world_tick;
extern "C" int is_paused();

enum { OPTIONS_TABS = 0x4ee };

static std::string text_of(Dialog *window, int id)
{
    WideText text;
    text.init();
    std::string made = "-";
    if (window && window->control(id) && window->get_wide_text(id, &text))
        made = platform::utf8_of(text.chars());
    text.release();
    for (char &c : made)
        if (c == '\n')
            c = ' ';                    // (an answer is one line)
    return made;
}

static std::string middle_of(Window *control)
{
    if (!control || (control->window_flags & 0x80))
        return "-";
    const RECT &place = control->screen_place;
    return std::to_string((place.left + place.right) / 2) + " " + std::to_string((place.top + place.bottom) / 2);
}


// (over a game's dialogs there can be windows that are none, such as a building's tip)
static Dialog *topmost()
{
    for (int i = g_shown_windows.count - 1; i >= 0; i--) {
        const Vftable *kind = *(const Vftable **)g_shown_windows.elements[i];
        if (kind == &Dialog::vftable || kind == &FilesDialog::vftable)
            return (Dialog *)g_shown_windows.elements[i];
    }
    return 0;
}

static ComboBox *dynamic_box(Window *control)
{
    return *(const Vftable **)control == &ComboBox::vftable ? (ComboBox *)control : 0;
}

// (a box that drops down: its button's)
static std::string place_of(Dialog *window, int id)
{
    Window *control = window ? window->control(id) : 0;
    ComboBox *box = control ? dynamic_box(control) : 0;
    return middle_of(box ? box->open_button : control);
}

static ListControl *list_of(Window *control)
{
    if (ComboBox *box = dynamic_box(control))
        return box->list;
    return (ListControl *)control;
}

// The topmost window's: "text 0x5d1", "line 0x5d1 3" and so on, or only a control's number
static std::string answer_of_box(const std::string &asked)
{
    char what[16] = "";
    int id = 0, line = 0;
    Dialog *window = topmost();
    if (sscanf(asked.c_str(), "line text %i %d", &id, &line) == 2)
        strcpy(what, "says");
    else if (sscanf(asked.c_str(), "%15[a-z] %i %d", what, &id, &line) < 2)
        return place_of(window, (int)strtol(asked.c_str(), 0, 0));
    if (!strcmp(what, "text"))
        return text_of(window, id);
    if (!strcmp(what, "tab")) {
        TabControl *tabs = window ? (TabControl *)window->control(OPTIONS_TABS) : 0;
        return tabs && id < tabs->labels.count ? middle_of(tabs->labels.elements[id]) : "-";
    }
    Window *control = window ? window->control(id) : 0;
    if (!control)
        return "-";
    if (*(const Vftable **)control == &Button::vftable)
        return ((Button *)control)->is_checked() ? "1" : "0";
    ListControl *list = list_of(control);
    if (!strcmp(what, "lines"))
        return std::to_string(list->texts.count);
    if (!strcmp(what, "chosen")) {
        int chosen = list->selection();
        return std::to_string(chosen) + (chosen < 0 ? "" : " " + platform::utf8_of(list->texts.elements[chosen].chars()));
    }
    if (!strcmp(what, "says") && line < list->texts.count)
        return platform::utf8_of(list->texts.elements[line].chars());
    if (!strcmp(what, "line") && line < list->texts.count) {
        list->scroll_to_line(line);
        return list->is_shown(line) ? middle_of(list->shown_lines.elements[line - list->first_line]) : "-";
    }
    return "-";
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

static std::string place_in_menu(int id)
{
    MenuWindow *menu = g_interface ? g_interface->menu_window : 0;
    if (!menu || !menu->items.count)
        return "-";
    MenuWindow *main = (MenuWindow *)menu->items.elements[0];
    if (!id)
        return middle_of(main);
    for (int i = 0; i < main->items.count; i++)
        if (main->items.elements[i]->id == id && main->items.elements[i]->is_window_open())
            return middle_of(main->items.elements[i]);
    return "-";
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
        return text_of(g_main_menu_dialog, (int)strtol(rest.c_str(), 0, 0));
    if (what == "place")
        return place_of(g_main_menu_dialog, (int)strtol(rest.c_str(), 0, 0));
    if (what == "box")
        return answer_of_box(rest);
    if (what == "display") {
        platform::WindowSize inside = platform::window_inside();
        return std::to_string(g_screen_width) + "x" + std::to_string(g_screen_height) + " "
            + std::to_string(inside.width) + "x" + std::to_string(inside.height)
            + (platform::fills_screen() ? " whole" : " window");
    }
    if (what == "options") {
        open_options_window();
        return "opened";
    }
    if (what == "menu")
        return place_in_menu((int)strtol(rest.c_str(), 0, 0));
    if (what == "ticks")
        return std::to_string(g_world_tick) + (is_paused() ? " 1" : " 0");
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
    static const char *const asked_in = platform::os::environment("MOON_PAGES");
    static FILE *asks, *says;
    static std::string came;
    if (!asked_in)
        return;
    if (!asks) {
        // No test is for other machines, also where the page says that they can join.
        // (A session that netgame.cpp starts has an address given to it)
        if (!getenv("MOON_NET_START"))
            moon_session_listens_only_at = "127.0.0.1:0";
        asks = platform::os::open_stream(asked_in, "rb");
        says = asks ? platform::os::open_stream(std::string(asked_in) + ".said", "wb") : nullptr;
        if (!says) {
            fprintf(stderr, "harness: MOON_PAGES: %s\n", strerror(errno));
            platform::os::end_at_once(1);
        }
    }
    if (g_page_to_escape >= 0 && shown_page() == g_page_to_escape) {
        g_page_to_escape = -1;
        g_main_menu_dialog->message(WM_KEYUP, 0, VK_ESCAPE);
    }
    if (g_stands) {
        std::this_thread::sleep_for(std::chrono::seconds(g_stands));
        g_stands = 0;
    }
    char some[4096];
    for (size_t size; (size = fread(some, 1, sizeof some, asks)) > 0;)
        came.append(some, size);
    fseek(asks, 0, SEEK_CUR);           // more may come after what was the end
    size_t end = came.find('\n');
    if (end == std::string::npos)
        return;
    std::string line = came.substr(0, end);
    came.erase(0, end + 1);
    fprintf(says, "%s\n", answer(line).c_str());
    fflush(says);
}
