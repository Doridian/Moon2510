// The page of the network games that were saved here (savespage.h): what each is, and a session
// made that goes on with one.
#include <algorithm>
#include <string>
#include <vector>
#include "../platform/error.h"
#include "../platform/windows_objects.h"
#include <windows.h>
#undef min
#undef max
#include "../../src/index.h"
#include "../../src/state.h"
#include "../../src/views.h"
#include "../../src/widgets.h"
#include "../../src/window.h"
#include "../../src/windowmessages.h"
#include "../net/pages.h"
#include "mods.h"
#include "modspage.h"
#include "savedgame.h"
#include "savespage.h"
#include "template.h"

extern "C" int default_dialog_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int show_menu_page(int page);
extern "C" BYTE check_saved_game(const char *file, ByteText *land);
extern "C" ScreenState g_panels_shown;

namespace {

enum { SESSIONS_PAGE = 0x85, HOST_PAGE = 0x86 };        // where it goes on to, by the menu's numbers
enum { NOT_ANSWERED = -1, OTHER_LAND = 1 };

int g_next_page;
int g_answer = NOT_ANSWERED;            // whether to delete one: the question's box writes it
int g_asked_number;                     // and that save's number

// --- what's said ------------------------------------------------------------------------------

std::string players_of(const SavedGame &game)
{
    std::vector<std::string> names;
    int computers = 0;
    for (const SavedSide &side : game.sides) {
        if (side.kind == SavedSide::PERSON)
            names.push_back(side.name);
        else if (side.kind == SavedSide::COMPUTER && !side.name.empty())
            names.push_back(side.name + " (computer)");
        else if (side.kind == SavedSide::COMPUTER)
            computers++;
    }
    if (computers)
        names.push_back(computers == 1 ? "1 computer" : std::to_string(computers) + " computers");
    std::string all;
    for (size_t i = 0; i < names.size(); i++)
        all += (i ? ", " : "") + names[i];
    return all;
}

std::string time_of(int seconds)
{
    char text[32];
    snprintf(text, sizeof text, "%d:%02d:%02d", seconds / 3600, seconds / 60 % 60, seconds % 60);
    return text;
}

bool has_file(const GUID &id)
{
    ByteText name;
    const __int64 found = g_index.stamp_of(g_index.name_of_id(&name, &id)->buffer->text);
    name.release();
    return found != 0;
}

// "" or why the session can't go on with it, in words for the player
std::string what_is_wrong(const SavedGame &game)
{
    const std::string file = moon_saved_file(game.number);
    if (!moon_save_is_sound(game))
        return "This saved game is damaged.";
    if (!game.are_mends_known)
        return "This game was saved by another version of Moon2510.";
    std::string said;
    const ModsOfSave mods = moon_mods_of_save(file.c_str(), &said);
    if (mods == MODS_MISSING)
        return said;
    if (mods != MODS_SAME)
        return "This game was saved with other mods or versions of them. Use the same mods to continue it.";
    ByteText land;
    land.init();
    const int wrong = check_saved_game(file.c_str(), &land);
    land.release();
    if (wrong == OTHER_LAND)
        return "The map has been changed since this game was saved.";
    if (wrong || !has_file(game.kind) || !has_file(game.map))
        return "The map or another file of this saved game is missing, or it was saved by another version.";
    return "";
}

// --- the page ---------------------------------------------------------------------------------

ListControl *list_of(Dialog *window) { return (ListControl *)window->control(SAVES_LIST); }

const SavedGame *chosen(Dialog *window)
{
    const int line = list_of(window)->selection();
    const std::vector<SavedGame> &saves = moon_saved_games();
    return line >= 0 && line < (int)saves.size() ? &saves[(size_t)line] : 0;
}

void show_chosen(Dialog *window)
{
    const SavedGame *game = chosen(window);
    moon_put_wrapped(window, SAVES_ABOUT, !game ? "No saved games found."
                     : "Map: " + game->map_name + "\nPlayers: " + players_of(*game)
                           + "\nTime played: " + time_of(game->seconds) + "\nSaved: " + game->saved);
    put_text(window, SAVES_SAID, "");
    ((Control *)window->control(SAVES_HOST))->enable(game != 0);
    ((Control *)window->control(SAVES_DELETE))->enable(game != 0);
}

void fill_list(Dialog *window, int line)
{
    ListControl *list = list_of(window);
    const std::vector<SavedGame> &saves = moon_saved_games();
    list->clear();
    for (const SavedGame &game : saves)
        list->add_last(moon_wide((game.title + " (" + game.saved + ")").c_str()).data());
    line = std::min(line, (int)saves.size() - 1);
    if (line >= 0) {
        list->select_line(line);
        list->scroll_to_line(line);
    }
    show_chosen(window);
}

void host_chosen(Dialog *window)
{
    const SavedGame *game = chosen(window);
    if (!game)
        return;
    std::string wrong = what_is_wrong(*game);
    if (wrong.empty()) {
        moon_go_on_with(game);
        wrong = moon_make_session();
    }
    if (!wrong.empty()) {
        moon_go_on_with(0);
        platform::log_line("the saved game can't be hosted: %s", wrong.c_str());
        moon_put_wrapped(window, SAVES_SAID, wrong);
        return;
    }
    g_next_page = HOST_PAGE;
    window->close(-1);
}

void ask_to_delete(Dialog *window)
{
    const SavedGame *game = chosen(window);
    if (!game)
        return;
    g_answer = NOT_ANSWERED;
    g_asked_number = game->number;
    show_message_box(moon_wide(("Delete \"" + game->title + "\"?").c_str()).data(), MB_YESNO | MB_DEFBUTTON2, 0,
                     &g_answer, g_looks[58], 0, 0);
}

void look_at_answer(Dialog *window)
{
    if (g_answer == NOT_ANSWERED)
        return;
    const bool yes = g_answer == IDYES;
    g_answer = NOT_ANSWERED;
    if (!yes)
        return;
    const int line = list_of(window)->selection();
    moon_delete_saved_game(g_asked_number);
    fill_list(window, line);
}

int saves_message(Dialog *window, unsigned message, int id, int param)
{
    if (message == TOLD_OPENED) {
        g_next_page = SESSIONS_PAGE;
        moon_saved_games(true);
        fill_list(window, 0);
        return 1;
    }
    if (message == TOLD_CLOSED) {
        g_panels_shown.bits = (g_panels_shown.bits & 0xffff00ff) | (unsigned)g_next_page << 8;
        show_menu_page(g_next_page);
    } else if (message == TOLD_USED) {
        if (id == SAVES_HOST)
            host_chosen(window);
        else if (id == SAVES_DELETE)
            ask_to_delete(window);
        else if (id == IDCANCEL)
            window->close(-1);
    } else if (message == TOLD_LINE_CHOSEN && id == SAVES_LIST)
        show_chosen(window);
    else if (message == WM_LBUTTONDBLCLK && id == SAVES_LIST)
        host_chosen(window);
    else if (message == WM_TIMER)
        look_at_answer(window);
    else if (message == WM_KEYUP && (BYTE)param == VK_ESCAPE)
        window->close(-1);
    return default_dialog_procedure(window, message, id, param);
}

}

const void *moon_saves_template(int number, const void *original)
{
    enum { WIDTH = 380, LEFT = 14, INNER = WIDTH - 2 * LEFT, HALF = 172 };
    static Template page;
    if (number != SAVES_WINDOW)
        return original;
    if (!page.words.empty())
        return page.words.data();
    page.start_page(WIDTH, 300);
    page.words[OF_TOP - 1] = (WCHAR)moon_menu_left;
    page.words[OF_TOP] = (WCHAR)moon_menu_top;
    page.put(LIST, REACHED_BY_KEYS, SAVES_LIST, LEFT, 20, INNER, 104, "");
    page.put(LABEL, 0, SAVES_ABOUT, LEFT, 130, INNER, 72, "");
    page.put(LABEL, 0, SAVES_SAID, LEFT, 206, INNER, 36, "");
    page.put(BUTTON, REACHED_BY_KEYS | DEFAULT, SAVES_HOST, LEFT, 245, HALF, 18, "&Host game");
    page.put(BUTTON, REACHED_BY_KEYS, SAVES_DELETE, LEFT + INNER - HALF, 245, HALF, 18, "&Delete");
    page.put(BUTTON, FRAME, -1, 7, 7, WIDTH - 14, 261, "Saved games");
    page.put(BUTTON, REACHED_BY_KEYS, IDCANCEL, 7, 275, WIDTH - 14, 18, "translateNetworkBack");
    return page.words.data();
}

void moon_open_saves()
{
    Dialog *window = (Dialog *)allocate_cleared(sizeof(Dialog));
    window = window->construct_from_resource(MAKEINTRESOURCE(SAVES_WINDOW), 0);
    window->set_procedure(saves_message, 0, 1, 0);
    window->give_up();
}
