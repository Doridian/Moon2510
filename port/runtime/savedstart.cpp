// A saved network game gone on with: the session's page, where each player gets their side back, and the
// start (savedplay.h).
#include <algorithm>
#include <string>
#include <vector>
#include "../platform/error.h"
#include <windows.h>
#undef min
#undef max
#include "fixes.h"
#include "savedgame.h"
#include "savedplay.h"
#include "../net/pages.h"
#include "../../src/ai.h"
#include "../../src/game.h"
#include "../../src/gamestate.h"
#include "../../src/network.h"
#include "../../src/player.h"
#include "../../src/playercontrol.h"
#include "../../src/setuppage.h"
#include "../../src/state.h"
#include "../../src/turns.h"
#include "template.h"

extern "C" PlayersArray g_session_players;
extern "C" int load_game_called(const char *file, int takes_copy);
extern "C" int end_game_with_text(const WCHAR *text);
extern "C" int end_session(int all);
extern "C" int show_menu_page(int page);
extern "C" int send_line_to_players(const WCHAR *line, const WCHAR *shown, WORD players);

namespace {

enum { OPEN, CLOSED, FIRST_COMPUTER, A_PLAYER = 0x100 };        // GameSetup::place_owners, the host's
enum { LINE_OPEN, LINE_CLOSED, LINE_PLAYER, LINE_COMPUTER };    // a place's box
enum { SESSIONS_PAGE = 0x85 };

// The sides that the page's places are for, in their order: the map's starting points
std::vector<int> sides_of(const GameSetup *setup)
{
    std::vector<int> sides;
    for (int i = 0; i < GameSetup::PLACES; i++)
        if (setup->chosen_map.header.starting_points[i].start_flags & 1)
            sides.push_back(i);
    return sides;
}

// Whether a side is somebody's to take: a person's, though a computer may play for them now
bool is_persons(const SavedSide &side)
{
    return side.kind == SavedSide::PERSON || (side.kind == SavedSide::COMPUTER && !side.name.empty());
}

std::string name_of(int number)
{
    for (int i = 0; i < g_session_players.count; i++)
        if (g_session_players.elements[i].number == number)
            return g_session_players.elements[i].name.chars();
    return "";
}

int place_of(const GameSetup *setup, int number)
{
    const int *found = std::find(setup->place_numbers, setup->place_numbers + GameSetup::PLACES, number);
    return found == setup->place_numbers + GameSetup::PLACES ? -1 : (int)(found - setup->place_numbers);
}

// The computer that had it, or the first there is
int computer_for(const GameSetup *setup, const SavedSide &side)
{
    for (int i = 0; i < setup->computer_scripts.count; i++)
        if (setup->computer_scripts.elements[i] == side.script)
            return FIRST_COMPUTER + i;
    return FIRST_COMPUTER;
}

int line_of(const IdArray &ids, const GUID &id)
{
    for (int i = 0; i < ids.count; i++)
        if (ids.elements[i] == id)
            return i;
    return -1;
}

std::string waits_for(const SavedSide &side) { return "Waiting for " + side.name; }

void take_choices(GameSetup *setup, Dialog *page, const std::string &choices)
{
    if (!setup->game_script || setup->game_script->script.loaded->variables_size != choices.size())
        return;
    memcpy(setup->game_script->variables(), choices.data(), choices.size());
    int id = CHOICES_ID;
    for (int slot = FIRST_CHOICE; slot < FIRST_CHOICE + CHOICES; slot++)
        if (has_choice(setup->game_script, slot))
            box(page, id++)->select_line(choice(setup->game_script, slot));
}

void end_script(RunningScript *script)
{
    if (script) {
        script->end();
        deallocate(script);
    }
}

// Who plays a side from now on
void give_player(int number, const GameStart *start)
{
    Player *player = g_players[number];
    const int who = start->place_values[number] & 0x1f;
    RunningScript *script = start->place_scripts[number];
    if (!player || who == PLACE_NOBODY)
        return;
    if (who == PLACE_COMPUTER) {
        if (player->control == PLAYER_COMPUTER) {
            end_script(script);         // (it has its own, from the save)
            return;
        }
        player->control = PLAYER_COMPUTER;
        player->set_ai_script(script);
        player->get_research_ai()->choose_all_records();
        platform::log_line("a computer plays side %d from now on", number);
        return;
    }
    if (player->control == PLAYER_COMPUTER) {
        PartAi *ai = player->parts[0] ? player->parts[0]->get_ai() : 0;
        RunningScript *old = ai ? ai->ai_script : 0;
        player->set_ai_script(0);
        end_script(old);
        player->control = PLAYER_PERSON;
        platform::log_line("a person plays side %d again", number);
    }
    player->set_name(start->player_names[number].chars());
}

int own_side(const GameStart *start)
{
    for (int i = 0; i < SIDES; i++)
        if (start->place_values[i] & 0x20 && g_players[i])
            return i;
    return -1;
}

// The interface is the player's whose machine saved it. Another one's is made as at a game's start
void show_side(int number, const GameStart *start)
{
    if (!g_interface || !g_interface->part || g_interface->part->player_number != number) {
        destroy_interface(0);
        make_game(g_players[number], 0);
        g_interface->begin_game();
    }
    g_interface->game_loaded();
    g_interface->is_first_update = 1;   // which sends this player's files to all, as at a game's start
    for (int i = 0; i < SIDES; i++)
        if ((start->place_values[i] & 0x1f) >= PLACE_COMPUTER)
            g_interface->files_by_player[i].is_awaited = 0;
}

}

int moon_start_saved_game(const GameStart *start)
{
    static const char FAILED[] = "The saved game could not be loaded.";
    const SavedGame *game = moon_goes_on_with();
    const bool is_loaded = game && load_game_called(moon_saved_file(game->number).c_str(), 0);
    const int own = is_loaded ? own_side(start) : -1;
    end_script(start->kind_script);     // (the save has it as it was)
    if (own < 0) {
        platform::log_line("the network: the saved game can't be gone on with");
        if (g_game_state < GAME_NONE) {
            end_game_with_text(moon_wide(FAILED).data());
        } else {
            end_session(0);
            moon_left_because(FAILED);
            show_menu_page(SESSIONS_PAGE);
        }
        return 0;
    }
    moon_adopt_mends(game->mends);
    for (int i = 0; i < SIDES; i++)
        give_player(i, start);
    show_side(own, start);
    set_tick_rate(20);
    platform::log_line("the saved game goes on at tick %u, as side %d", g_world_tick, own);
    return 1;
}

// --- the page ---------------------------------------------------------------------------------

bool moon_is_saves_choice(unsigned id)
{
    return moon_goes_on_with() && (id == KINDS_ID || id == MAPS_ID || id == BY_MAP_ID
                                   || (id >= CHOICES_ID && id < CHOICES_ID + CHOICES));
}

void moon_show_saved_game(GameSetup *setup, Dialog *page)
{
    const SavedGame *game = moon_goes_on_with();
    const int kind = line_of(setup->kind_ids, game->kind), map = line_of(setup->map_ids, game->map);
    if (kind < 0 || map < 0) {          // (looked at before the session was made)
        moon_go_on_with(0);
        setup->host_map_changed(page, 0);
        return;
    }
    box(page, KINDS_ID)->select_line(kind);
    setup->choose_kind(page, kind);
    take_choices(setup, page, game->choices);
    ListControl *maps = (ListControl *)page->control(MAPS_ID);
    maps->select_line(map);
    maps->scroll_to_line(map);
    setup->host_map_changed(page, map);
    ((Button *)page->control(BY_MAP_ID))->set_checked(0);
    memset(setup->place_numbers, 0, sizeof setup->place_numbers);
    const std::vector<int> sides = sides_of(setup);
    for (size_t i = 0; i < sides.size(); i++) {
        const SavedSide &side = game->sides[sides[i]];
        ComboBox *who = box(page, GameSetup::PLAYERS_ID + (int)i);
        setup->place_owners[i] = is_persons(side) ? OPEN : side.kind == SavedSide::COMPUTER ? computer_for(setup, side) : CLOSED;
        if (is_persons(side)) {
            who->list->remove_line(LINE_OPEN);
            who->list->insert_called(LINE_OPEN, moon_wide(waits_for(side).c_str()).data(), 0);
        } else {
            who->enable(0);
        }
    }
    moon_seat_players(setup);
    moon_show_sides(setup, page);
    for (int id = CHOICES_ID; id < CHOICES_ID + CHOICES; id++)
        box(page, id)->enable(0);
    for (int id : {(int)KINDS_ID, (int)MAPS_ID, (int)BY_MAP_ID})
        ((Control *)page->control(id))->enable(0);
}

void moon_seat_players(GameSetup *setup)
{
    const SavedGame *game = moon_goes_on_with();
    if (!game)
        return;
    const std::vector<int> sides = sides_of(setup);
    for (int i = 0; i < g_session_players.count; i++) {
        const int number = g_session_players.elements[i].number;
        const std::string name = g_session_players.elements[i].name.chars();
        if (place_of(setup, number) >= 0)
            continue;
        for (size_t place = 0; place < sides.size(); place++) {
            const SavedSide &side = game->sides[sides[place]];
            if (!is_persons(side) || side.name != name
                || (setup->place_numbers[place] && name_of(setup->place_numbers[place]) == name))
                continue;
            setup->place_numbers[place] = number;       // (who had it gets the next that's open)
            setup->place_owners[place] = A_PLAYER;
            break;
        }
    }
}

void moon_show_sides(GameSetup *setup, Dialog *page)
{
    const SavedGame *game = moon_goes_on_with();
    if (!game)
        return;
    const std::vector<int> sides = sides_of(setup);
    for (size_t place = 0; place < sides.size(); place++) {
        ComboBox *race = box(page, GameSetup::RACES_ID + (int)place);
        race->select_line(game->sides[sides[place]].race);
        race->enable(0);
    }
}

void moon_give_side(GameSetup *setup, Dialog *page, int place, int line)
{
    const SavedGame *game = moon_goes_on_with();
    const std::vector<int> sides = sides_of(setup);
    if (place < 0 || place >= (int)sides.size() || !is_persons(game->sides[sides[(size_t)place]]))
        return;
    int &who = setup->place_owners[place], &number = setup->place_numbers[place];
    const int own = place_of(setup, g_own_player);
    if (line == LINE_PLAYER && number != g_own_player) {
        // The host's own, for the one that it has: they change places
        if (own >= 0) {
            setup->place_owners[own] = number ? A_PLAYER : OPEN;
            setup->place_numbers[own] = number;
        }
        who = A_PLAYER;
        number = g_own_player;
    } else if (place != own && (line == LINE_OPEN || line >= LINE_COMPUTER)) {
        who = line == LINE_OPEN ? OPEN : line - 1;
        number = 0;
    }
    moon_show_sides(setup, page);
    setup->show_host_places(page, 1);
}

void moon_fill_sides(GameSetup *setup)
{
    const SavedGame *game = moon_goes_on_with();
    if (!game)
        return;
    const std::vector<int> sides = sides_of(setup);
    for (size_t place = 0; place < sides.size(); place++) {
        const SavedSide &side = game->sides[sides[place]];
        if (setup->place_owners[place] != OPEN || !is_persons(side))
            continue;
        setup->place_owners[place] = computer_for(setup, side);
        const std::string said = side.name + " isn't here. The computer plays instead.";
        send_line_to_players(moon_wide(said.c_str()).data(), 0, 0xffff);
    }
}

const WCHAR *moon_open_side_text(const GameSetup *setup, int place)
{
    static std::vector<WCHAR> text;
    const SavedGame *game = moon_goes_on_with();
    const std::vector<int> sides = sides_of(setup);
    if (!game || place >= (int)sides.size() || !is_persons(game->sides[sides[(size_t)place]]))
        return 0;
    text = moon_wide(waits_for(game->sides[sides[(size_t)place]]).c_str());
    return text.data();
}
