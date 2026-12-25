// The menu's pages for playing over a network. The original's asked DirectPlay
// for its providers (0x84, 0x67d8a0) and the sessions there (0x85, 0x640f60).
// Here one page stands for both: a session is made, or joined by the invite
// that its host was given. The pages of the session itself (0x86 the host's, 0x87 a
// guest's: src/setuppage.cpp) are the original's; the host's has the invite below.
#include <ctype.h>
#include <string.h>
#include <strings.h>
#include <string>
#include <vector>
#include "../platform/clock.h"
#include "../platform/window.h"     // (before windows.h, whose max is a macro)
#include "pages.h"
#include "session.h"
#include "link.h"

#include "../../src/window.h"
#include "../../src/widgets.h"
#include "../../src/gamesetup.h"
#include "../../src/turns.h"
#include "../platform/windows_objects.h"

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

static const char ONLY_HERE[] = "Only programs on this computer can join.";
static const char FROM_OUTSIDE[] =
    "People with the invite can join over the network. Your router may have to let UDP port 2510 in.";
static const char COPIED[] = "Copied.";
enum { COPIED_SHOWS = 2500 };           // milliseconds

enum { ENTER_PRESSED = 0x501 };         // a text field's message

static bool g_reachable;                // chosen by the player, never by itself

// --- the pages' templates ------------------------------------------------------------------

// A dialog's resource as Windows' DLGTEMPLATEEX has it (Dialog::make_from_resource reads it)
enum { BUTTON = 0x80, EDIT = 0x81, LABEL = 0x82 };
enum { SHOWN = 0x50000000, REACHED_BY_KEYS = 0x10000, DEFAULT = 1, CHECK_BOX = 3, SCROLLS_ACROSS = 0x80 };

struct Template {
    std::vector<WCHAR> words;

    void add(unsigned value)
    {
        words.push_back((WCHAR)value);
        words.push_back((WCHAR)(value >> 16));
    }
    void align()
    {
        if (words.size() & 1)
            words.push_back(0);
    }
    // A text the language has none for stays as it is (look_up_text)
    void add_control(int kind, unsigned style, int id, int left, int top, int width, int height, const char *text)
    {
        align();
        add(0);                         // the help's number,
        add(0);                         // the extended style
        add(SHOWN | style);
        for (int place : {left, top, width, height})
            words.push_back((WCHAR)place);
        add(id);
        words.push_back(0xffff);
        words.push_back((WCHAR)kind);
        for (; *text; text++)
            words.push_back((WCHAR)(unsigned char)*text);
        words.push_back(0);
        words.push_back(0);             // nothing of its own follows
    }
};

// Where the numbers of a template are, in words
enum { OF_STYLE = 6, OF_COUNT = 8, OF_TOP = 10, OF_HEIGHT = 12, OF_REST = 13 };
enum { HAS_FONT = 0x40 };              // of the style

static void make_network_page(Template &page, const WCHAR *original)
{
    // Its style and place are the original page's, all else is ours
    page.words.assign(original, original + OF_REST);
    page.words[OF_COUNT] = 0;
    page.words[OF_STYLE] &= ~HAS_FONT;     // no font follows
    page.words[OF_HEIGHT - 1] = 312;
    page.words[OF_HEIGHT] = 238;
    page.words.insert(page.words.end(), 3, 0);              // no menu, class or title
    struct {
        int kind;
        unsigned style;
        int id, left, top, width, height;
        const char *text;
    } controls[] = {
        {LABEL, 0, -1, 7, 7, 298, 12, "A new game"},
        {BUTTON, REACHED_BY_KEYS | CHECK_BOX, REACHABLE, 7, 22, 298, 14, "&Others can reach it over the network"},
        {LABEL, 0, REACH_SAID, 7, 39, 298, 24, ONLY_HERE},
        {BUTTON, REACHED_BY_KEYS, HOST, 7, 67, 298, 20, "&Host a game"},
        {LABEL, 0, -1, 7, 100, 298, 12, "A game that somebody hosts: its invite"},
        {EDIT, REACHED_BY_KEYS | SCROLLS_ACROSS, INVITE, 7, 115, 214, 18, ""},
        {BUTTON, REACHED_BY_KEYS, PASTE, 227, 115, 78, 18, "&Paste"},
        {BUTTON, REACHED_BY_KEYS | DEFAULT, JOIN, 7, 139, 298, 20, "&Join"},
        {LABEL, 0, SAID, 7, 168, 298, 36, ""},
        {BUTTON, REACHED_BY_KEYS, PLAYERS_PAGE, 7, 210, 298, 20, "translateNetworkBack"},
    };
    for (auto &one : controls) {
        page.add_control(one.kind, one.style, one.id, one.left, one.top, one.width, one.height, one.text);
        page.words[OF_COUNT]++;
    }
}

// The original's, with a line more below
static void make_host_page(Template &page, const WCHAR *original, unsigned size)
{
    enum { MORE = 38 };
    page.words.assign(original, original + size / 2);
    int bottom = page.words[OF_HEIGHT];
    page.words[OF_TOP] -= MORE;
    page.words[OF_HEIGHT] += MORE;
    page.add_control(EDIT, REACHED_BY_KEYS | SCROLLS_ACROSS, HOSTS_INVITE, 7, bottom - 3, 298, 18, "");
    page.add_control(BUTTON, REACHED_BY_KEYS, COPY, 314, bottom - 3, 200, 18, "&Copy the invite");
    page.add_control(LABEL, 0, HOSTS_REACH, 7, bottom + 18, 507, 12, "");
    page.words[OF_COUNT] += 3;
}

const void *moon_page_template(const char *name, const void *original, unsigned size)
{
    static Template network, host;
    const WCHAR *words = (const WCHAR *)original;
    if ((uintptr_t)name >> 16 == 0)         // (a number, as a briefing's page has)
        return original;
    if (size < 2 * OF_REST || words[1] != 0xffff)
        return original;
    if (!strcasecmp(name, "DIALOG84") || !strcasecmp(name, "DIALOG85")) {
        if (network.words.empty())
            make_network_page(network, words);
        return network.words.data();
    }
    if (!strcasecmp(name, "DIALOG86")) {
        if (host.words.empty())
            make_host_page(host, words, size);
        return host.words.data();
    }
    return original;
}

// --- what's on them ------------------------------------------------------------------------

static void put_text(Dialog *page, int id, const char *text)
{
    std::vector<WCHAR> wide(strlen(text) + 1);
    MultiByteToWideChar(CP_ACP, 0, text, -1, wide.data(), (int)wide.size());
    page->set_text(id, wide.data());
}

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

// Why a session couldn't be joined, for somebody who knows nothing of hubs. The
// connection's own words do for the rest: the versions differ, the game is full, too many
// from one address. They can have an address before them, so they're shown and not logged
static std::string words_for(const char *error)
{
    static const Explained words[] = {
        {"no invite", "That's no invite. Copy the whole line that the host's page shows."},
        {"nobody answers", "Nobody answers. The host may have left, or this computer can't reach it."},
        {"certificate", "This invite is of a game that's over. Ask the host for the one its page shows now."},
        {"isn't for this session", "This invite is no good any more. Ask the host for the one its page shows now."},
        {"without playing", "This program was built without playing over a network."},
        {"isn't in this build", "This program was built without playing over a network."},
        {"address already in use", "UDP port 2510 is taken: another game may be hosted on this computer."},
        {"no address that others", "This computer has no address that others could reach."},
    };
    for (const Explained &one : words)
        if (strstr(error, one.error))
            return one.said;
    std::string own = error;
    if (own.empty())
        return "It didn't work, and the connection doesn't say why.";
    own[0] = (char)toupper((unsigned char)own[0]);
    return own.back() == '.' ? own : own + ".";
}

// What the page says, also after it was closed and opened again
static std::string g_said;

static void say(const std::string &text)
{
    g_said = text;
    if (g_main_menu_dialog && g_main_menu_dialog->control(SAID))
        put_text(g_main_menu_dialog, SAID, text.c_str());
}

// What stands in the field for the invite, as it was last looked at
static std::string g_invite_there;

// How many characters came in between what has stayed the same
static size_t put_in(const std::string &before, const std::string &now)
{
    size_t start = 0, end = 0, shorter = before.size() < now.size() ? before.size() : now.size();
    while (start < shorter && before[start] == now[start])
        start++;
    while (end < shorter - start && before[before.size() - 1 - end] == now[now.size() - 1 - end])
        end++;
    return now.size() - start - end;
}

// What was said of the invite before no longer holds for another one. One that's pasted, by
// the button or by the keys, shows from its start: by the keys the field would show its end,
// where the caret is
static void look_at_invite(Dialog *page)
{
    std::string there = text_of(page, INVITE);
    if (there == g_invite_there)
        return;
    if (put_in(g_invite_there, there) > 1) {
        there = without_blanks(there);
        put_text(page, INVITE, there.c_str());
    }
    g_invite_there = there;
    if (!moon_session_joining())
        say("");
}

static void host_a_game(Dialog *page)
{
    if (!moon_session_host(g_reachable ? REACHABLE_AT : THIS_MACHINE_ONLY)) {
        say(words_for(moon_session_error()));
        return;
    }
    say("");
    page->close(HOST_PAGE);
}

static void join_a_game(Dialog *page)
{
    std::string invite = without_blanks(text_of(page, INVITE));
    if (invite.empty()) {
        say("Paste the invite that the host has sent you, then join.");
        return;
    }
    say("Connecting to the host...");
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
        g_invite_there.clear();
        ((Button *)page->control(REACHABLE))->set_checked(g_reachable);
        put_text(page, REACH_SAID, g_reachable ? FROM_OUTSIDE : ONLY_HERE);
        ((EditControl *)page->control(INVITE))->set_wrapped(1);
        page->set_focus_child(page->control(INVITE), 0);
        put_text(page, SAID, g_said.c_str());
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
        put_text(page, INVITE, without_blanks(platform::clipboard_text()).c_str());
        look_at_invite(page);
        return 0;
    case HOST:
        if (!moon_session_joining())
            host_a_game(page);
        return 0;
    case JOIN:
        if (!moon_session_joining())
            join_a_game(page);
        return 0;
    case PLAYERS_PAGE:
        moon_session_join_give_up();
        g_said.clear();
        return 1;
    }
    return 1;
}

extern "C" int __stdcall FUN_0067d8a0(Dialog *page, unsigned message, int id, int param)
{
    return network_page(page, message, id, param);
}
extern "C" int __stdcall FUN_00640f60(Dialog *page, unsigned message, int id, int param)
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
    static const char QUESTION[] = "Others have joined this game. Close it for everybody?";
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
    if (text_of(page, HOSTS_INVITE) != invite) {
        put_text(page, HOSTS_INVITE, invite);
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
void moon_host_has_left() { moon_left_because("The host has left, and the game is over with it."); }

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
        say(words_for(why));
        break;
    case JOIN_DONE:
        say("Joined. The host hasn't opened the game yet...");
        break;
    case JOIN_TOO_LATE:
        say("That game has begun already.");
        break;
    }
}
