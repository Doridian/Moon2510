// The options' page of keys with a field to search in (src/optionkeys.cpp has the
// rest of it). The lists show the commands whose name has what's typed in it, or
// that have the key of that name: "F5" finds what F5 does, "shift + f5" what it
// does with Shift. While the field has the keyboard, keys only write into it. A key
// that another command has already is said below the lists, with that command.
#include <string>
#include <vector>
#include <windows.h>
#include "../../src/window.h"
#include "../../src/widgets.h"
#include "../../src/windowmessages.h"
#include "../../src/script.h"
#include "../../src/keys.h"
#include "../../src/state.h"
#include "../../src/gamestate.h"
#include "optionpages.h"
#include "template.h"

enum { OPTIONS_TABS = 0x4ee, NAMES = 0x537, KEYS = 0x51b, FIRST_KEYS = 0x538 };     // the original's
enum { ENTER_PRESSED = 0x501 };             // a text field's message
enum { COMMANDS = 210 };
enum { ANY_HELD = 8, KEEPS_KEY = 4 };       // of command_bits: whatever is held with its key;
                                            // it takes a key from others, and none takes its

extern "C" int g_game_state;
extern "C" Options *g_options;              // the options the window has
extern "C" int g_waiting_for_key;           // a line's key is waited for,
extern "C" int g_key_command_place;         // for this command
extern "C" BYTE g_window_key;               // the key pressed or released
extern "C" const char *__stdcall key_name(int code);
extern "C" int __stdcall is_key_without_command(int code);
extern "C" void __stdcall fill_key_lists(Dialog *window, Options *options);
extern "C" void __stdcall assign_pressed_key(Dialog *window, Options *options, int key);
extern "C" void __stdcall format_command_keys(int place, int key, int shift, WideText *out, int named);

typedef std::vector<WCHAR> Letters;

static Letters g_searched;                  // in small letters, without blanks at its ends
static bool g_key_named;                    // it's the whole name of a key some command has
static bool g_in_game[COMMANDS];            // the commands there are in this kind of game,
static bool g_shown[COMMANDS];              // and of them those shown

void moon_make_keys_page(Template &page)
{
    enum { NAMES_STYLE = 0x810531, KEYS_STYLE = 0xa10521 };     // the original's lists'
    page.start_page(434, 290);
    page.put(LABEL, 0, -1, 5, 8, 60, 12, "Search:");
    page.put(EDIT, REACHED_BY_KEYS, KEY_SEARCH, 68, 5, 357, 16, "");
    page.put(LIST, NAMES_STYLE, NAMES, 5, 27, 285, 224, "");
    page.put(LIST, KEYS_STYLE, KEYS, 295, 27, 130, 224, "");
    page.put(LABEL, 0, KEYS_SAID, 5, 257, 310, 28, "");
    page.put(BUTTON, REACHED_BY_KEYS, FIRST_KEYS, 326, 265, 99, 16, "translateResetOptions");
}

// --- what's searched ------------------------------------------------------------------------------

// Small letters of the languages that the game's code pages have
static WCHAR small(WCHAR c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7) || (c >= 0x410 && c <= 0x42f))
        return (WCHAR)(c + 0x20);
    if (c >= 0x400 && c <= 0x40f)
        return (WCHAR)(c + 0x50);
    if (c >= 0x100 && c <= 0x17f && c != 0x130 && c != 0x138 && c != 0x149 && c != 0x178 && c != 0x17f) {
        bool odd_is_large = (c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17e);
        return (WCHAR)((c & 1) == odd_is_large ? c + 1 : c);
    }
    return c;
}

static Letters searchable(const WCHAR *text)
{
    Letters made;
    for (; *text; text++)
        if (*text != ' ' || (!made.empty() && made.back() != ' '))
            made.push_back(small(*text));
    if (!made.empty() && made.back() == ' ')
        made.pop_back();
    return made;
}

static bool holds(const Letters &text, const Letters &part)
{
    for (size_t at = 0; at + part.size() <= text.size(); at++) {
        if (!std::equal(part.begin(), part.end(), text.begin() + at))
            continue;
        // One letter alone would be nearly everywhere: only at a word's start
        if (part.size() > 1 || !at || text[at - 1] == ' ')
            return true;
    }
    return false;
}

static Letters name_of(int place)
{
    WideText text;
    text.init();
    look_up_text(&text, g_command_table[place].name_key);
    Letters name = searchable(text.chars());
    text.release();
    return name;
}

static Letters keys_of(int place, const CommandKey &given, bool with_held)
{
    WideText text;
    text.init();
    format_command_keys(place, given.key, with_held ? given.held_key : 0, &text, 0);
    Letters keys = searchable(text.chars());
    text.release();
    return keys;
}

static bool has_key_named(int place, const Options *options)
{
    const CommandKey &given = options->keys[place];
    return given.key && (keys_of(place, given, false) == g_searched || keys_of(place, given, true) == g_searched);
}

// A whole name, "F1", isn't meant for F10 and its like as well
static bool is_found(int place, const Options *options)
{
    if (g_searched.empty() || holds(name_of(place), g_searched))
        return true;
    if (g_key_named)
        return has_key_named(place, options);
    return options->keys[place].key && holds(keys_of(place, options->keys[place], true), g_searched);
}

// Asked for each command there is in this kind of game, as the lists are filled
bool moon_shows_command(int place, const Options *options)
{
    g_in_game[place] = true;
    return g_shown[place] = is_found(place, options);
}

void moon_forget_key_search()
{
    g_searched.clear();
    g_key_named = false;
}

static void say(Dialog *window, const Letters &text)
{
    Letters ended = text;
    ended.push_back(0);
    window->set_text(KEYS_SAID, ended.data());
}

static void say(Dialog *window, const char *text)
{
    Letters wide(text, text + strlen(text));
    say(window, wide);
}

static void search(Dialog *window)
{
    WideText text;
    text.init();
    window->get_wide_text(KEY_SEARCH, &text);
    Letters searched = searchable(text.chars());
    text.release();
    if (searched == g_searched)
        return;                         // (only the caret moved)
    g_searched = searched;
    g_key_named = false;
    for (int i = 0; i < COMMANDS && !searched.empty() && !g_key_named; i++)
        g_key_named = g_in_game[i] && has_key_named(i, g_options);
    fill_key_lists(window, g_options);
    bool any = false;
    for (int i = 0; i < COMMANDS; i++)
        any = any || (g_in_game[i] && g_shown[i]);
    say(window, any ? "" : "No commands found.");
}

// --- a key given --------------------------------------------------------------------------------

static bool is_same_key(int place, const CommandKey &given, int key, int held)
{
    return given.key == key && (g_command_table[place].command_bits & ANY_HELD || given.held_key == held);
}

// "F5 ... Name": the key as the lists have it, the words between and a command's name
static Letters key_and_command(int place, int key, int held, const char *between, int other)
{
    WideText text;
    text.init();
    format_command_keys(place, key, held, &text, 0);
    const WCHAR *chars = text.chars();
    Letters said(chars, chars + wcslen(chars));
    said.insert(said.end(), between, between + strlen(between));
    look_up_text(&text, g_command_table[other].name_key);
    chars = text.chars();
    said.insert(said.end(), chars, chars + wcslen(chars));
    text.release();
    return said;
}

static void give_key(Dialog *window, int pressed)
{
    int place = g_key_command_place, key = g_window_key, held = dialog_command_key();
    bool is_key = pressed != VK_ESCAPE && pressed != VK_BACK;
    if (is_key && is_key_without_command(key))
        return;                         // Shift alone, for one: it goes on waiting
    int other = -1;                     // the command that has it
    for (int i = 0; is_key && i < COMMANDS; i++) {
        CommandKey &given = g_options->keys[i];
        if (i == place || !g_in_game[i] || !is_same_key(i, given, key, held))
            continue;
        if (other < 0)
            other = i;
        // The original takes it from those in the lists only
        if (!g_shown[i] && g_command_table[place].command_bits & KEEPS_KEY)
            given.key = given.held_key = 0;
    }
    assign_pressed_key(window, g_options, pressed);
    if (other < 0) {
        say(window, "");
    } else if (!is_same_key(place, g_options->keys[place], key, held)) {
        say(window, key_and_command(place, key, held, " is already used by: ", other));
    } else if (g_options->keys[other].key != key) {
        say(window, key_and_command(place, key, held, " was removed from: ", other));
    } else {
        say(window, key_and_command(place, key, held, " is also used by: ", other));
    }
}

// --- the window's messages -----------------------------------------------------------------------

static Dialog *shown_keys_page(Dialog *window)
{
    TabControl *tabs = (TabControl *)window->control(OPTIONS_TABS);
    int page = g_game_state == GAME_EDITOR ? 2 : 3;
    return tabs && tabs->page_index == page ? tabs->page(page) : 0;
}

static bool is_writing(Dialog *page) { return page->focus && page->focus == page->control(KEY_SEARCH); }

// Return in the field: on to the first command found
static void go_to_first(Dialog *window, Dialog *page)
{
    ListControl *names = (ListControl *)window->control(NAMES), *keys = (ListControl *)window->control(KEYS);
    if (!names->texts.count)
        return;
    names->select_line(0);
    keys->select_line(0);
    page->set_focus_child(names, 0);
}

int moon_keys_message(Dialog *window, unsigned message, int id, int param)
{
    Dialog *page = g_options ? shown_keys_page(window) : 0;
    if (!page)
        return 0;
    switch (message) {
    case EN_CHANGE:
        if (id == KEY_SEARCH)
            search(window);
        return id == KEY_SEARCH;
    case ENTER_PRESSED:
        if (id == KEY_SEARCH && param == 1)
            go_to_first(window, page);
        return id == KEY_SEARCH;
    case WM_LBUTTONDBLCLK:              // a key will be waited for: it's not to be written
        if (id == NAMES || id == KEYS)
            page->set_focus_child(page->control(NAMES), 0);
        return 0;
    case WM_KEYUP:
        if (is_writing(page))
            return 1;
        if (g_waiting_for_key) {
            give_key(window, param & 0xff);
            return 1;
        }
        return 0;
    }
    return 0;
}
