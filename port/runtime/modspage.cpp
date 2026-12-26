// The page for the player's mods (mods.h): a list of what there is in their directory, each
// switched on or off, those that are on in their order. The game reads its files as it starts, so
// what's chosen counts from the next start on.
#include <algorithm>
#include <string>
#include <vector>
#include "../platform/windows_objects.h"
#include "mods.h"
#include <windows.h>
#undef min
#undef max
#include "../../src/window.h"
#include "../../src/widgets.h"
#include "../../src/state.h"
#include "../../src/gamestate.h"
#include "../../src/views.h"
#include "../../src/windowmessages.h"
#include "modspage.h"
#include "template.h"

extern "C" int __stdcall default_dialog_procedure(Dialog *window, unsigned message, int id, int param);

extern "C" Dialog *g_main_menu_dialog;

int moon_menu_left, moon_menu_top;

static std::vector<Mod> g_shown;        // the list's, in its order
static std::vector<std::string> g_before;       // those that were on

const void *moon_mods_template(int number, const void *original)
{
    enum { WIDTH = 380, LEFT = 14, INNER = WIDTH - 2 * LEFT, THIRD = 112 };
    static Template page;
    if (number != MODS_WINDOW)
        return original;
    if (!page.words.empty())
        return page.words.data();
    page.start_page(WIDTH, 300);
    page.words[OF_TOP - 1] = (WCHAR)moon_menu_left;
    page.words[OF_TOP] = (WCHAR)moon_menu_top;
    page.put(LIST, REACHED_BY_KEYS, MODS_LIST, LEFT, 20, INNER, 112, "");
    page.put(BUTTON, REACHED_BY_KEYS, MODS_SWITCH, LEFT, 138, THIRD, 18, "&Turn on");
    page.put(BUTTON, REACHED_BY_KEYS, MODS_UP, LEFT + THIRD + 8, 138, THIRD, 18, "Move &up");
    page.put(BUTTON, REACHED_BY_KEYS, MODS_DOWN, LEFT + 2 * (THIRD + 8), 138, THIRD, 18, "Move &down");
    page.put(LABEL, 0, MODS_SAID, LEFT, 162, INNER, 48, "");
    page.put(LABEL, 0, MODS_PLACE, LEFT, 214, INNER, 48, "");
    page.put(BUTTON, FRAME, -1, 7, 7, WIDTH - 14, 261, "Mods");
    page.put(BUTTON, REACHED_BY_KEYS | DEFAULT, IDOK, 7, 275, 179, 18, "&OK");
    page.put(BUTTON, REACHED_BY_KEYS, IDCANCEL, 194, 275, 179, 18, "&Cancel");
    return page.words.data();
}

// --- what's said --------------------------------------------------------------------------------

static std::string listed(const std::vector<std::string> &names)
{
    std::string all;
    for (size_t i = 0; i < names.size(); i++)
        all += (!i ? "" : i + 1 < names.size() ? ", " : " and ") + names[i];
    return all;
}

static std::string size_of(int64_t bytes)
{
    const int64_t KB = 1024, MB = KB * KB;
    return bytes >= MB ? std::to_string((bytes + MB / 2) / MB) + " MB" : std::to_string((bytes + KB - 1) / KB) + " KB";
}

// The mods that are on and have the same parameters: the last one's are used
static std::string clash_of(const Mod &chosen)
{
    if (!chosen.is_on)
        return "";
    const Mod *last = &chosen;
    std::vector<std::string> names;
    for (const Mod &mod : g_shown) {
        bool shares = mod.is_on && !mod.is_fixed
            && std::any_of(mod.units.begin(), mod.units.end(), [&](const std::string &unit) {
                   return std::find(chosen.units.begin(), chosen.units.end(), unit) != chosen.units.end();
               });
        if (shares || &mod == &chosen) {
            names.push_back(mod.name);
            last = &mod;
        }
    }
    return names.size() < 2 ? "" : " " + listed(names) + " change the same units: those of " + last->name + " are used.";
}

static std::string said_of(const Mod &mod)
{
    if (mod.fault)
        return std::string("This mod can't be used: ") + mod.fault + ".";
    static const struct { unsigned kind; const char *name; } kinds[] = {
        {MOD_SCRIPTS, "scripts"}, {MOD_UNITS, "units"}, {MOD_MODELS, "models"}, {MOD_MAPS, "maps"},
        {MOD_PICTURES, "graphics"}, {MOD_SOUNDS, "sounds"}, {MOD_TEXTS, "texts"},
    };
    std::vector<std::string> names;
    for (const auto &one : kinds)
        if (mod.files & one.kind)
            names.push_back(one.name);
    std::string said = names.empty() ? "Nothing in it can be used." : "Contains " + listed(names) + ".";
    if (mod.is_fixed)
        return said + " It is in the folder CustomWDFiles and always on.";
    return said + clash_of(mod);
}

// A text in lines as wide as the label. The game breaks them at blanks only, and a directory's name can
// be longer than that
static void put_wrapped(Dialog *page, int id, const std::string &text)
{
    Window *label = page->control(id);
    const GameFont *font = ((Control *)label)->look->state_font(0);
    int room = label->screen_place.right - label->screen_place.left - 8, used = 0;
    std::string made;
    size_t blank = std::string::npos;
    for (char c : text) {
        int wide = font->glyphs[(unsigned char)c].glyph_width;
        if (c == ' ')
            blank = made.size();
        if (used + wide > room) {
            if (blank != std::string::npos) {
                made[blank] = '\n';
                used = 0;
                for (size_t i = blank + 1; i < made.size(); i++)
                    used += font->glyphs[(unsigned char)made[i]].glyph_width;
            } else {
                made += '\n';
                used = 0;
            }
            blank = std::string::npos;
            if (c == ' ' && !used)
                continue;
        }
        made += c;
        used += wide;
    }
    put_text(page, id, made.c_str());
}

// --- the page ---------------------------------------------------------------------------------------

static ListControl *list_of(Dialog *window) { return (ListControl *)window->control(MODS_LIST); }

static void show_chosen(Dialog *window)
{
    int line = list_of(window)->selection();
    bool there = line >= 0 && line < (int)g_shown.size();
    const Mod *mod = there ? &g_shown[(size_t)line] : 0;
    auto is_on = [](int at) { return at >= 0 && at < (int)g_shown.size() && g_shown[(size_t)at].is_on && !g_shown[(size_t)at].is_fixed; };
    put_text(window, MODS_SWITCH, mod && mod->is_on ? "&Turn off" : "&Turn on");
    ((Control *)window->control(MODS_SWITCH))->enable(mod && !mod->is_fixed && !mod->fault);
    ((Control *)window->control(MODS_UP))->enable(is_on(line) && is_on(line - 1));
    ((Control *)window->control(MODS_DOWN))->enable(is_on(line) && is_on(line + 1));
    put_wrapped(window, MODS_SAID, mod ? said_of(*mod) : g_shown.empty() ? "No mods found." : "");
}

static void fill_list(Dialog *window, int line)
{
    ListControl *list = list_of(window);
    list->clear();
    for (const Mod &mod : g_shown)
        list->add_last(moon_wide(((mod.fault ? "Can't be used - " : mod.is_on ? "On - " : "Off - ") + mod.name + " (" + size_of(mod.size) + ")").c_str()).data());
    if (line >= 0 && line < (int)g_shown.size()) {
        list->select_line(line);
        list->scroll_to_line(line);
    }
    show_chosen(window);
}

static std::vector<std::string> names_on()
{
    std::vector<std::string> names;
    for (const Mod &mod : g_shown)
        if (mod.is_on && !mod.is_fixed)
            names.push_back(mod.name);
    return names;
}

// Those that are on come first, one that has just been switched on as the last of them
static void switch_chosen(Dialog *window)
{
    int line = list_of(window)->selection();
    if (line < 0 || line >= (int)g_shown.size() || g_shown[(size_t)line].is_fixed || g_shown[(size_t)line].fault)
        return;
    Mod mod = g_shown[(size_t)line];
    mod.is_on = !mod.is_on;
    g_shown.erase(g_shown.begin() + line);
    size_t place = names_on().size();
    g_shown.insert(g_shown.begin() + (long)place, mod);
    fill_list(window, (int)place);
}

static void move_chosen(Dialog *window, int by)
{
    int line = list_of(window)->selection(), other = line + by;
    int on = (int)names_on().size();
    if (line < 0 || other < 0 || line >= on || other >= on)
        return;
    std::swap(g_shown[(size_t)line], g_shown[(size_t)other]);
    fill_list(window, other);
}

// The menu's buttons would show through this page
static void show_menu(int shown)
{
    if (g_main_menu_dialog)
        g_main_menu_dialog->show_window(shown);
}

static void take(Dialog *window)
{
    std::vector<std::string> on = names_on();
    if (on == g_before)
        return;
    moon_choose_mods(on);
    if (!moon_mods_are_as_chosen())
        show_message_box(moon_wide("Restart Moon2510 for the changes to take effect.").data(), 0, 0, 0, g_looks[58], 0, 0);
}

static int __stdcall mods_message(Dialog *window, unsigned message, int id, int param)
{
    if (message == TOLD_OPENED) {
        g_shown = moon_mods();
        g_before = names_on();
        fill_list(window, g_shown.empty() ? -1 : 0);
        std::string place = "Copy mods (.wd files or folders) to " + moon_mods_directory()
            + ". A mod lower in the list replaces files of those above it. Only use mods from sources you trust.";
        put_wrapped(window, MODS_PLACE, place);
        return 1;
    }
    if (message == TOLD_CLOSED)
        show_menu(1);
    else if (message == TOLD_USED) {
        if (id == MODS_SWITCH)
            switch_chosen(window);
        else if (id == MODS_UP || id == MODS_DOWN)
            move_chosen(window, id == MODS_UP ? -1 : 1);
        else if (id == IDOK || id == IDCANCEL) {
            if (id == IDOK)
                take(window);
            window->close(-1);
        }
    } else if (message == TOLD_LINE_CHOSEN && id == MODS_LIST)
        show_chosen(window);
    else if (message == WM_LBUTTONDBLCLK && id == MODS_LIST)
        switch_chosen(window);
    else if (message == WM_KEYUP && (BYTE)param == VK_ESCAPE)
        window->close(-1);
    return default_dialog_procedure(window, message, id, param);
}

// A button of the port's in the main menu: 1 if it was one
int moon_menu_button(int id)
{
    if (id != MENU_MODS)
        return 0;
    Dialog *window = (Dialog *)allocate_cleared(sizeof(Dialog));
    window = window->construct_from_resource(MAKEINTRESOURCE(MODS_WINDOW), 0);
    show_menu(0);
    window->set_procedure(mods_message, 0, 1, 0);
    window->give_up();
    return 1;
}

// --- a saved game -----------------------------------------------------------------------------------

// A message box is as wide as its longest line, however long that is
static std::string in_lines(const std::string &text)
{
    const size_t WIDEST = 60;
    std::string made;
    size_t start = 0;                   // of the line
    for (char c : text) {
        size_t blank = made.rfind(' ');
        if (made.size() - start >= WIDEST && c != ' ') {
            if (blank != std::string::npos && blank >= start)
                made[start = blank] = '\n';
            else
                made += '\n', start = made.size() - 1;
            start++;
        }
        made += c;
    }
    return made;
}

int moon_ask_about_mods(const char *file, int is_wrong, int *answer)
{
    std::string said;
    ModsOfSave mods = moon_mods_of_save(file, &said);
    // (what else is wrong with it is said by the game, but for what a mod that isn't on has)
    if (mods == MODS_SAME || (is_wrong && mods != MODS_MISSING))
        return 0;
    bool is_question = mods != MODS_MISSING;
    show_message_box(moon_wide(in_lines(said).c_str()).data(), is_question ? MB_YESNO : MB_OK, 0, is_question ? answer : 0,
                     g_game_state == GAME_NONE ? g_looks[58] : 0, 0, 0);
    return is_question ? 2 : 1;
}
