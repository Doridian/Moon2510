// The menu's pages for playing over a network. The original's asked DirectPlay
// for its providers (0x84, 0x691370) and the sessions there (0x85, 0x650be0).
// Here one page stands for both: a session is made, or joined by the invite
// that its host was given. The pages of the session itself (0x86 the host's, 0x87 a
// guest's: src/setuppage.cpp) are the original's; the host's has the invite below.
#include <ctype.h>
#include <string.h>
#include <strings.h>
#include <string>
#include <vector>
#include "../platform/clock.h"
#include "../platform/error.h"
#include "../platform/system.h"
#include "../platform/window.h"     // (before windows.h, whose max is a macro)
#include "pages.h"
#include "session.h"
#include "link.h"

#include "../../src/window.h"
#include "../../src/widgets.h"
#include "../../src/gamesetup.h"
#include "../../src/turns.h"
#include "../platform/windows_objects.h"
#include "../runtime/template.h"
#include "../runtime/modspage.h"
#include "../runtime/optionpages.h"
#include "../runtime/savedgame.h"
#include "../runtime/savespage.h"

extern "C" Dialog *g_main_menu_dialog;
extern "C" int g_view_layout;               // the menu is shown from 4 on
extern "C" DWORD g_turn_flags;
extern "C" PlayersArray g_session_players;

enum {
    PLAYERS_PAGE = 0x81,                // where the player was chosen: back to it
    SESSIONS_PAGE = 0x85,               // this one, by its second number
    HOST_PAGE = 0x86,

    REACHABLE = 0x5f0,                  // whether others can reach the session
    REACH_SAID,                         // what that means
    HOST,
    INVITE,                             // the invite to join by
    PASTE,
    JOIN,
    SAID,                               // what's going on, or went wrong
    HOSTS_INVITE = 0x5f8,               // on the host's page: its invite,
    COPY,                               // copied to the clipboard,
    HOSTS_REACH                         // and who can join by it
};

// UDP's port of a session that others can reach: it stays the same, for routers that
// have to be told of it
#define REACHABLE_AT "[::]:2510"
#define THIS_MACHINE_ONLY "127.0.0.1:0"

static const char ONLY_HERE[] = "Only this computer can connect.";
static const char FROM_OUTSIDE[] =
    "Players need your invite. You may have to forward UDP port 2510 on your router.";
static const char COPIED[] = "Invite copied.";
enum { COPIED_SHOWS = 2500 };           // milliseconds

enum { ENTER_PRESSED = 0x501 };         // a text field's message

static bool g_reachable;                // chosen by the player, never by itself

// --- the pages' templates ------------------------------------------------------------------

static void make_network_page(Template &page, const WCHAR *original)
{
    // Its style and place are the original page's, all else is ours
    page.words.assign(original, original + OF_REST);
    page.words[OF_COUNT] = 0;
    page.words[OF_STYLE] &= ~HAS_FONT;     // no font follows
    page.words[OF_HEIGHT - 1] = 312;
    page.words[OF_HEIGHT] = 302;
    page.words.insert(page.words.end(), 3, 0);              // no menu, class or title
    struct {
        int kind;
        unsigned style;
        int id, left, top, width, height;
        const char *text;
    } controls[] = {
        {BUTTON, REACHED_BY_KEYS | CHECK_BOX, REACHABLE, 14, 20, 284, 14, "&Allow players from other computers"},
        {LABEL, 0, REACH_SAID, 14, 36, 284, 24, ONLY_HERE},
        {BUTTON, REACHED_BY_KEYS, HOST, 14, 67, 284, 18, "&Host game"},
        {BUTTON, REACHED_BY_KEYS, MENU_SAVES, 14, 89, 284, 18, "&Continue saved game"},
        {BUTTON, FRAME, -1, 7, 7, 298, 107, "Host game"},
        {LABEL, 0, -1, 14, 134, 284, 12, "Invite:"},
        {EDIT, REACHED_BY_KEYS, INVITE, 14, 147, 284, 63, ""},
        {BUTTON, REACHED_BY_KEYS, PASTE, 14, 215, 139, 18, "&Paste"},
        {BUTTON, REACHED_BY_KEYS | DEFAULT, JOIN, 159, 215, 139, 18, "translateNetwork2Join"},
        {LABEL, 0, SAID, 14, 238, 284, 24, ""},
        {BUTTON, FRAME, -1, 7, 121, 298, 145, "Join game"},
        {BUTTON, REACHED_BY_KEYS, PLAYERS_PAGE, 7, 274, 298, 20, "translateNetworkBack"},
    };
    for (auto &one : controls) {
        page.add_control(one.kind, one.style, one.id, one.left, one.top, one.width, one.height, one.text);
        page.words[OF_COUNT]++;
    }
}

// Where a template's control has its place, in words, or 0 without such a control
static size_t place_in(const std::vector<WCHAR> &words, int id)
{
    size_t at = OF_REST;
    auto skip_text = [&] {
        if (words[at] == 0xffff) {
            at += 2;
            return;
        }
        while (words[at++]) {
        }
    };
    skip_text();                        // the menu, the class, the title
    skip_text();
    skip_text();
    if (words[OF_STYLE] & HAS_FONT) {
        at += 3;
        skip_text();
    }
    for (int i = 0; i < words[OF_COUNT]; i++) {
        at += at & 1;
        size_t place = at + 6;
        at += 12;
        if (words[place + 4] == id)
            return place;
        skip_text();                    // its class and its text,
        skip_text();
        at += 1 + words[at] / 2;        // and what's its own
    }
    return 0;
}

// The original's, with the invite below. The list of what's said gives up some of its height
static void make_host_page(Template &page, const WCHAR *original, unsigned size)
{
    enum { MORE = 38, LOWER = 43, LINES = 0x55c, OWN_LINE = 0x55d };
    page.words.assign(original, original + size / 2);
    int bottom = page.words[OF_HEIGHT];
    page.words[OF_TOP] -= MORE;
    page.words[OF_HEIGHT] += MORE;
    if (size_t place = place_in(page.words, LINES))
        page.words[place + 3] -= LOWER;
    if (size_t place = place_in(page.words, OWN_LINE))
        page.words[place + 1] -= LOWER;
    page.add_control(EDIT, REACHED_BY_KEYS, HOSTS_INVITE, 7, bottom - 3 - LOWER, 298, 18 + LOWER, "");
    page.add_control(BUTTON, REACHED_BY_KEYS, COPY, 314, bottom - 3, 200, 18, "&Copy invite");
    page.add_control(LABEL, 0, HOSTS_REACH, 7, bottom + 18, 507, 12, "");
    page.words[OF_COUNT] += 3;
}

// The original's, with a button for the mods and one for the options, which it has only
// in a game. The one that ends the game goes down for them, and the page is a row longer
static void make_main_menu(Template &page, const WCHAR *original, unsigned size)
{
    enum { END = 0x10a, ROW = 25 };
    page.words.assign(original, original + size / 2);
    moon_menu_left = page.words[OF_TOP - 1];
    moon_menu_top = page.words[OF_TOP];
    size_t place = place_in(page.words, END);
    if (!place)
        return;
    int bottom = page.words[OF_HEIGHT] += ROW;
    int left = page.words[place], width = page.words[place + 2], height = page.words[place + 3];
    page.words[place + 1] = (WCHAR)(bottom - height);
    page.add_control(BUTTON, REACHED_BY_KEYS, MENU_MODS, left, bottom - height - 2 * ROW, width, height, "M&ods");
    page.add_control(BUTTON, REACHED_BY_KEYS, MENU_OPTIONS, left, bottom - height - ROW, width, height,
                     "translateMenuOptions");
    page.words[OF_COUNT] += 2;
}

const void *moon_page_template(const char *name, const void *original, unsigned size)
{
    static Template network, host, menu;
    const WCHAR *words = (const WCHAR *)original;
    if ((uintptr_t)name >> 16 == 0)         // (a number, as a briefing's page has)
        return moon_saves_template((int)(uintptr_t)name, moon_mods_template((int)(uintptr_t)name, moon_option_template((int)(uintptr_t)name, original, size)));
    if (size < 2 * OF_REST || words[1] != 0xffff)
        return original;
    if (!strcasecmp(name, "DIALOG84") || !strcasecmp(name, "DIALOG85")) {
        if (network.words.empty())
            make_network_page(network, words);
        return network.words.data();
    }
    if (!strcasecmp(name, "DIALOG00") && !original_pixels()) {
        if (menu.words.empty())
            make_main_menu(menu, words, size);
        return menu.words.data();
    }
    if (!strcasecmp(name, "DIALOG86")) {
        if (host.words.empty())
            make_host_page(host, words, size);
        return host.words.data();
    }
    return original;
}

// --- what's on them ------------------------------------------------------------------------

static std::string text_of(Dialog *page, int id)
{
    WideText text;
    text.init();
    std::string made;
    if (page->get_wide_text(id, &text))
        made = platform::utf8_of(text.chars());
    text.release();
    return made;
}

// An invite may come with blanks and ends of lines around it, as it was copied
static std::string without_blanks(const std::string &text)
{
    std::string made;
    for (char c : text)
        if (c > ' ' && c < 0x7f && made.size() < LINK_INVITE_MOST)
            made += c;
    return made;
}

struct Explained {
    const char *error, *said;
};

// The connection's own words for the log, without what's quoted and without addresses
static std::string for_the_log(const std::string &error)
{
    std::string made, word;
    bool quoted = false;
    for (char c : error + " ") {
        if (c == '"') {
            quoted = !quoted;
            word += c;
        } else if (c != ' ') {
            word += quoted ? '.' : c;
        } else if (!quoted) {
            bool address = word != platform::os::NET_LIBRARY && (word.find("://") != std::string::npos || word.find('[') != std::string::npos
                || (word.find_first_of(".:") + 1 < word.size() && word.find_first_of("0123456789") != std::string::npos));
            made += (address ? "(address)" : word) + " ";
            word.clear();
        }
    }
    return made;
}

// Why a session couldn't be made or joined, for a player. What the connection says itself
// goes to the log
const char *moon_words_for(const char *error)
{
    static const char EXPIRED[] = "This invite has expired. Ask the host for a new one.";
    static const char NOT_AVAILABLE[] = "Multiplayer is not available in this version.";
    static const Explained words[] = {
        {"no invite", "This is not a valid invite."},
        {"nobody answers", "Could not reach the host."},
        {"certificate", EXPIRED},
        {"isn't for this session", EXPIRED},
        {"another version", "Your version does not match the host's."},
        {"session is full", "This game is full or has ended."},
        {"too many players", "Too many players from this network."},
        {"without playing", NOT_AVAILABLE},
        {"isn't in this build", NOT_AVAILABLE},
        {"address already in use", "UDP port 2510 is already in use."},
        {"no address that others", "No network connection found."},
    };
    platform::log_line("the network: %s", for_the_log(error).c_str());
    for (const Explained &one : words)
        if (strstr(error, one.error))
            return one.said;
    return "Could not connect.";
}

// What the page says, also after it was closed and opened again
static std::string g_said;

static void say(const std::string &text)
{
    g_said = text;
    if (g_main_menu_dialog && g_main_menu_dialog->control(SAID))
        put_text(g_main_menu_dialog, SAID, text.c_str());
}

// --- an invite in a field --------------------------------------------------------------------

// The game breaks a text at blanks only, and an invite has none. So it's shown in lines as wide
// as the field, with a blank before each for a margin; without_blanks takes both out again
static std::string in_lines(EditControl *field, const std::string &text, int *lines)
{
    const GameFont *font = field->look->state_font(0);
    RECT place = field->inner_place();
    int blank = font->glyphs[' '].glyph_width, room = place.right - place.left - 3 * blank, used = 0;
    std::string made;
    *lines = 0;
    for (char c : text) {
        int wide = font->glyphs[(unsigned char)c].glyph_width;
        if (made.empty() || used + wide > room) {
            made += made.empty() ? " " : "\n ";
            used = 0;
            ++*lines;
        }
        made += c;
        used += wide;
    }
    return made;
}

// A field of one line makes blanks of a text's ends of lines, but draws them if it has some. One
// made for several lines would take them, and give the keys away when the mouse moves
static void put_lines(Dialog *page, int id, const std::string &text)
{
    enum { TAKES_LINE_ENDS = 0x8000000 };
    EditControl *field = (EditControl *)page->control(id);
    field->control_flags |= TAKES_LINE_ENDS;
    put_text(page, id, text.c_str());
    field->control_flags &= ~TAKES_LINE_ENDS;
}

// One with more lines than the field has room for is shortened in its middle
static std::string to_show(EditControl *field, const std::string &text)
{
    RECT place = field->inner_place();
    int lines, room = (place.bottom - place.top) / field->look->state_font(0)->line_height;
    std::string made = in_lines(field, text, &lines);
    for (size_t kept = text.size(); lines > room && kept > 8; kept -= 4) {
        size_t start = kept / 2;
        made = in_lines(field, text.substr(0, start) + "..." + text.substr(text.size() - (kept - start)), &lines);
    }
    return made;
}

// The invite to join by: whole, as the field shows it, and where the field's caret was
static std::string g_invite, g_invite_shown;
static int g_invite_caret;

static void show_invite(Dialog *page, const std::string &invite, size_t before_caret)
{
    EditControl *field = (EditControl *)page->control(INVITE);
    if (invite != g_invite && !moon_session_joining())
        say("");                        // (that was about the one before)
    g_invite = invite;
    g_invite_shown = to_show(field, invite);
    put_lines(page, INVITE, g_invite_shown);
    size_t caret = 0;
    for (size_t left = before_caret; caret < g_invite_shown.size() && left; caret++)
        left -= g_invite_shown[caret] > ' ';
    field->caret = g_invite_caret = (int)caret;
    field->update();
}

// The field was changed, or only its caret moved
static void look_at_invite(Dialog *page)
{
    EditControl *field = (EditControl *)page->control(INVITE);
    std::string there = text_of(page, INVITE);
    int caret = field->caret;
    if (there == g_invite_shown) {
        g_invite_caret = caret;
        return;
    }
    std::string now = without_blanks(there), before = without_blanks(g_invite_shown);
    size_t at = 0;                      // the caret's place among the invite's own characters
    for (int i = 0; i < caret && i < (int)there.size(); i++)
        at += there[i] > ' ';
    size_t more = now.size() > before.size() ? now.size() - before.size() : 0;
    if (more > 1 && at >= more && now.substr(0, at - more) + now.substr(at) == before) {
        // Pasted beside the one before: in its place
        now = now.substr(at - more, more);
        at = more;
    } else if (now == before) {
        // Only an end of a line was deleted: the character beside it is meant
        if (there.size() < g_invite_shown.size() && caret < g_invite_caret && at > 0)
            now.erase(--at, 1);
        else if (there.size() < g_invite_shown.size() && at < now.size())
            now.erase(at, 1);
    }
    if (before != g_invite && now.find("...") != std::string::npos) {
        // A shortened one can't be changed, only taken away
        now = now.size() < before.size() ? "" : g_invite;
        at = now.size();
    }
    show_invite(page, now, at);
}

static void paste_invite(Dialog *page)
{
    std::string invite = without_blanks(platform::clipboard_text());
    show_invite(page, invite, invite.size());
}

const char *moon_make_session()
{
    return moon_session_host(g_reachable ? REACHABLE_AT : THIS_MACHINE_ONLY) ? "" : moon_words_for(moon_session_error());
}

static void host_a_game(Dialog *page)
{
    moon_go_on_with(0);
    const char *why = moon_make_session();
    say(why);
    if (*why)
        return;
    page->close(HOST_PAGE);
}

static void join_a_game(Dialog *page)
{
    look_at_invite(page);
    std::string invite = g_invite;
    if (invite.empty()) {
        say("Paste an invite first.");
        return;
    }
    say("Connecting...");
    moon_session_join_begin(invite.c_str());
}

static int network_page(Dialog *page, unsigned message, int id, int param)
{
    if (message == WM_KEYUP && (BYTE)param == VK_ESCAPE) {
        page->message(0, PLAYERS_PAGE, 0);
        return 0;
    }
    if (message == ENTER_PRESSED && id == INVITE && param == 1)
        message = 0, id = JOIN;
    if (message == EN_CHANGE && id == INVITE) {
        look_at_invite(page);
        return 1;
    }
    if (message == 1) {
        g_invite.clear();
        g_invite_shown.clear();
        ((Button *)page->control(REACHABLE))->set_checked(g_reachable);
        put_text(page, REACH_SAID, g_reachable ? FROM_OUTSIDE : ONLY_HERE);
        ((EditControl *)page->control(INVITE))->set_wrapped(1);
        page->set_focus_child(page->control(INVITE), 0);
        put_text(page, SAID, g_said.c_str());
        ((Control *)page->control(MENU_SAVES))->enable(!moon_saved_games().empty());
        return 1;
    }
    if (message != 0)
        return 1;
    switch (id) {
    case REACHABLE:
        g_reachable = ((Button *)page->control(REACHABLE))->is_checked() != 0;
        put_text(page, REACH_SAID, g_reachable ? FROM_OUTSIDE : ONLY_HERE);
        return 0;
    case PASTE:
        paste_invite(page);
        return 0;
    case HOST:
        if (!moon_session_joining())
            host_a_game(page);
        return 0;
    case JOIN:
        if (!moon_session_joining())
            join_a_game(page);
        return 0;
    case MENU_SAVES:
        return !moon_session_joining();
    case PLAYERS_PAGE:
        moon_session_join_give_up();
        g_said.clear();
        return 1;
    }
    return 1;
}

extern "C" int menu_page_4_procedure(Dialog *page, unsigned message, int id, int param)
{
    return network_page(page, message, id, param);
}
extern "C" int menu_page_5_procedure(Dialog *page, unsigned message, int id, int param)
{
    return network_page(page, message, id, param);
}

// --- the question before a session with others in it is closed ---------------------------------

enum { NOT_ANSWERED = -1, CLOSES_WINDOW = 1 };
static int g_answer = NOT_ANSWERED;     // the question's box writes it
static int g_asked_for;                 // what's to be done after a yes: a button's id, or CLOSES_WINDOW
static bool g_answered_yes;

static bool others_would_lose_it()
{
    // (6, not 7: the page goes by itself, because the session is lost)
    return (g_turn_flags & 0xf) == TURNS_NETWORK && !(g_turn_flags & TURNS_RUNNING) && g_view_layout >= 4
        && g_game_setup.session_page && g_game_setup.end_reason == 7 && g_session_players.count > 1;
}

static void ask_whether(int after)
{
    static const char QUESTION[] = "Close the game for all players?";
    std::vector<WCHAR> wide(QUESTION, QUESTION + sizeof QUESTION);
    g_answer = NOT_ANSWERED;
    g_asked_for = after;
    show_message_box(wide.data(), MB_YESNO | MB_DEFBUTTON2, 0, &g_answer, g_looks[58], 0, 0);
}

// A second click closes the window whatever happens
static int ask_before_closing()
{
    if (!others_would_lose_it() || g_asked_for == CLOSES_WINDOW)
        return 0;
    ask_whether(CLOSES_WINDOW);
    return 1;
}

static void look_at_answer()
{
    if (g_answer == NOT_ANSWERED)
        return;
    bool yes = g_answer == IDYES;
    int after = g_asked_for;
    g_answer = NOT_ANSWERED;
    g_asked_for = 0;
    if (!yes)
        return;
    if (after == CLOSES_WINDOW) {
        PostQuitMessage(0);
    } else if (g_main_menu_dialog && g_game_setup.session_page) {
        g_answered_yes = true;
        g_main_menu_dialog->message(0, after, 0);
        g_answered_yes = false;
    }
}

static bool g_copied;
static uint32_t g_copied_at;

int moon_host_page_chosen(int id)
{
    if (id == SESSIONS_PAGE && !g_answered_yes && others_would_lose_it()) {
        if (!g_asked_for)
            ask_whether(id);
        return 1;
    }
    if (id != COPY)
        return 0;
    char invite[LINK_INVITE_MOST + 1];
    if (moon_session_invite(invite, sizeof invite) && platform::set_clipboard_text(invite)) {
        g_copied = true;
        g_copied_at = platform::clock_milliseconds();
    }
    return 1;
}

// The host's page follows the invite: after a player was put out there's another
static void show_invite_there_is(Dialog *page)
{
    if (!page->control(HOSTS_INVITE))
        return;
    char invite[LINK_INVITE_MOST + 1];
    moon_session_invite(invite, sizeof invite);
    std::string shown = to_show((EditControl *)page->control(HOSTS_INVITE), invite);
    if (text_of(page, HOSTS_INVITE) != shown) {
        put_lines(page, HOSTS_INVITE, shown);
        g_copied = false;               // (that was the one before)
    }
    if (g_copied && platform::clock_milliseconds() - g_copied_at > COPIED_SHOWS)
        g_copied = false;
    const char *said = g_copied ? COPIED : moon_session_reachable() ? FROM_OUTSIDE : ONLY_HERE;
    if (text_of(page, HOSTS_REACH) != said)
        put_text(page, HOSTS_REACH, said);
}

// The host has said so itself, on its page, and the guest's page is about to go
void moon_left_because(const char *why) { g_said = why; }
void moon_host_has_left() { moon_left_because("The host has left the game."); }

int moon_pages_session_over(const char *why)
{
    if (g_view_layout < 4 || !g_main_menu_dialog)
        return 0;
    if (!g_main_menu_dialog->control(SAID)) {
        // As if its button to go back were pressed. While the game is being started it can't be left
        if (!g_game_setup.session_page || (g_game_setup.flags & 0x100))
            return 0;
        g_said = why;
        g_answered_yes = true;          // (there's nobody left to ask for)
        g_main_menu_dialog->message(0, SESSIONS_PAGE, 0);
        g_answered_yes = false;
        return 1;
    }
    say(why);
    return 1;
}

void moon_pages_frame()
{
    platform::ask_before_closing = ask_before_closing;
    look_at_answer();
    if (g_view_layout < 4)
        return;
    if (g_main_menu_dialog)
        show_invite_there_is(g_main_menu_dialog);
    const char *why;
    switch (moon_session_join_end(&why)) {
    case JOIN_FAILED:
        say(moon_words_for(why));
        break;
    case JOIN_DONE:
        say("Waiting for the host...");
        break;
    case JOIN_TOO_LATE:
        say("This game has already started.");
        break;
    }
}
