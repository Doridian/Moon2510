// A network game saved by all of its machines (savedplay.h).
#include <algorithm>
#include <string>
#include <vector>
#include "../platform/clock.h"
#include "../platform/files.h"
#include "../platform/error.h"
#include <windows.h>
#include <objbase.h>
#undef min
#undef max
#include "fixes.h"
#include "runtime.h"
#include "savedgame.h"
#include "savedplay.h"
#include "savenote.h"
#include "wholesave.h"
#include "worldsum.h"
#include "../../src/ai.h"
#include "../../src/gamestart.h"
#include "../../src/messages.h"
#include "../../src/mission.h"
#include "../../src/names.h"
#include "../../src/player.h"
#include "../../src/playercontrol.h"
#include "../../src/script.h"
#include "../../src/sessiongame.h"
#include "../../src/turnflags.h"
#include "../../src/turns.h"
#include "../../src/window.h"
#include "template.h"

extern "C" int g_turn_flags;
extern "C" int g_game_state;
extern "C" unsigned g_world_tick;
extern "C" unsigned g_ticks_a_second;
extern "C" int g_saves_itself;          // the player's choice: whether, and
extern "C" int g_minutes_between_saves; // after how many minutes
extern "C" SessionMachineArray g_session_players;
extern "C" const char g_autosave_message_key[];
extern "C" const char g_autosave_name_key[];
extern "C" const char g_quick_save_name_prefix_key[];
extern "C" int save_game_called(const char *file, const WCHAR *title, int keeps_copy);
extern "C" void make_timed_game_title(WideText *out);

namespace {

enum { IN_NETWORK_GAME = 2 };           // g_game_state
enum { TITLE_MOST = 40 };               // characters, as the dialog has room for
enum { TICKS_BETWEEN = 40 };            // two saves, at least
enum { KEPT_OF_GAME = 3, KEPT_OF_ALL = 12 };    // those that a game made by itself, and all games

// As it's sent: these, then the title's characters
struct SaveOrder {
    BYTE kind;                          // ORDER_SAVE
    BYTE how;                           // SavedHow
    WORD length;                        // the title's, in characters
    GUID game;                          // its id, made for the first save
};

SavedGame g_session;                    // what's known of the game that's played
bool g_has_id;
SaveOrder g_ordered;                    // to be done after this tick
std::vector<WCHAR> g_ordered_title;
bool g_is_due;
unsigned g_last_save, g_last_by_itself; // when: the world's tick

std::string hex_of(const WorldSums &sums)
{
    std::string digits;
    char eight[9];
    for (DWORD sum : {sums.tick, sums.levels[0], sums.levels[1], sums.levels[2], sums.levels[3], sums.shared}) {
        snprintf(eight, sizeof eight, "%08x", (unsigned)sum);
        digits += eight;
    }
    return digits;
}

std::string hex_of(const GUID &id)
{
    std::string digits;
    char two[3];
    for (size_t i = 0; i < sizeof id; i++) {
        snprintf(two, sizeof two, "%02x", ((const BYTE *)&id)[i]);
        digits += two;
    }
    return digits;
}

std::string now()
{
    SYSTEMTIME time;
    GetLocalTime(&time);
    char text[80];
    snprintf(text, sizeof text, "%04d-%02d-%02d %02d:%02d", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute);
    return text;
}

// The player whose machine this side's is, or 0 if it has left
const SessionMachine *machine_of(int side)
{
    for (int i = 0; i < g_session_players.count; i++)
        if (g_session_players.elements[i].machine_number == side)
            return &g_session_players.elements[i];
    return 0;
}

void look_at_side(int number, SavedSide *side)
{
    Player *player = g_players[number];
    side->kind = SavedSide::NOBODY;
    if (!player)
        return;
    side->race = player->race;
    if (player->control == PLAYER_COMPUTER) {
        side->kind = SavedSide::COMPUTER;       // (its name is that of whom it plays for)
        PartAi *ai = player->parts[0] ? player->parts[0]->get_ai() : 0;
        side->script = ai && ai->ai_script ? ai->ai_script->get_script_id() : GUID();
        return;
    }
    const SessionMachine *machine = machine_of(number);
    side->kind = machine ? SavedSide::PERSON : SavedSide::GONE;
    if (machine)
        side->name = ((ByteText &)machine->name).chars();
}

// What the note says, once the file has all else
std::string about_game(const char *name)
{
    platform::File file;
    std::string bytes;
    if (file.open(moon_path_of(name).c_str(), platform::File::Read) && file.size() > 0) {
        bytes.resize((size_t)file.size());
        if (file.read(&bytes[0], (int64_t)bytes.size()) != (int64_t)bytes.size())
            bytes.clear();
    }
    char digits[41];
    moon_sha1(bytes.data(), bytes.size(), digits);
    g_session.size = (unsigned)bytes.size();
    g_session.sum = digits;
    return moon_saved_text(g_session);
}

int free_number()
{
    const std::vector<SavedGame> &saves = moon_saved_games();
    for (int number = FIRST_NETWORK_SAVE;; number++)
        if (std::none_of(saves.begin(), saves.end(), [&](const SavedGame &game) { return game.number == number; }))
            return number;
}

// Those that this one takes the place of: with the same title, or the oldest that the game made
void drop_older(const SavedGame &saved)
{
    int of_game = 0, of_all = 0;
    const std::vector<SavedGame> saves = moon_saved_games();    // (the latest first)
    for (const SavedGame &game : saves) {
        if (game.how != saved.how || game.number == saved.number)
            continue;
        const bool is_same = game.id == saved.id;
        of_all++;
        of_game += is_same;
        if (saved.how == SAVED_BY_HAND ? is_same && game.title == saved.title
                                       : of_all >= KEPT_OF_ALL || (is_same && of_game >= KEPT_OF_GAME))
            moon_delete_saved_game(game.number);
    }
}

void tell(const char *key)
{
    WideText text;
    text.init();
    look_up_text(&text, key);
    show_message(text.chars());
    text.release();
}

// The title: the player's, or what it is and the map's name and time, in this machine's language
std::vector<WCHAR> title_for(int how)
{
    if (how == SAVED_BY_HAND)
        return g_ordered_title;
    WideText name, timed;
    name.init();
    timed.init();
    look_up_text(&name, how == SAVED_BY_ITSELF ? g_autosave_name_key : g_quick_save_name_prefix_key);
    make_timed_game_title(&timed);
    std::vector<WCHAR> title(name.chars(), name.chars() + name.buffer->length);
    title.push_back(':');
    title.push_back(' ');
    title.insert(title.end(), timed.chars(), timed.chars() + timed.buffer->length + 1);
    timed.release();
    name.release();
    return title;
}

void save_now()
{
    const uint32_t began = platform::clock_milliseconds();
    const std::vector<WCHAR> title = title_for(g_ordered.how);
    WideText shown;
    shown.make(title.data());
    WorldSums sums;
    moon_sum_world(&sums);
    g_session.id = hex_of(g_ordered.game);
    g_session.tick = g_world_tick;
    g_session.how = g_ordered.how;
    g_session.title = moon_bytes_of(shown);
    g_session.saved = now();
    g_session.seconds = g_levels[0] ? g_levels[0]->mission_ticks / 20 : 0;
    g_session.world = hex_of(sums);
    g_session.mends = moon_mends;
    g_session.are_mends_known = true;
    if (g_levels[0]) {
        WideText name;
        name.init();
        look_up_text(&name, g_levels[0]->name_key.chars());
        g_session.map_name = moon_bytes_of(name);
        name.release();
    }
    for (int i = 0; i < SIDES; i++)
        look_at_side(i, &g_session.sides[i]);
    g_session.number = free_number();
    const std::string file = moon_saved_file(g_session.number);
    moon_saves_whole = true;
    moon_about_game = about_game;
    std::string noted;
    const bool is_saved = save_game_called(file.c_str(), shown.chars(), 0) && moon_read_note(file.c_str(), GAME_NOTE, &noted);
    moon_about_game = 0;
    moon_saves_whole = false;
    shown.release();
    if (is_saved) {
        moon_add_saved_game(g_session);
        drop_older(g_session);
        tell(g_ordered.how == SAVED_BY_ITSELF ? g_autosave_message_key : "translateConsoleSaveMessage");
    } else {
        show_message(moon_wide("The game could not be saved on this computer.").data());
    }
    platform::log_line("the network game %s at tick %u, in %u ms: %s", is_saved ? "was saved" : "couldn't be saved", g_world_tick,
                       platform::clock_milliseconds() - began, g_session.world.c_str());
}

}

bool moon_is_network_game() { return g_turn_flags & TURNS_NETWORK && g_turn_flags & TURNS_RUNNING; }
bool moon_saves_for_all() { return moon_is_network_game() && ~g_turn_flags & TURNS_FOLLOWS; }

const WCHAR *moon_save_by_hand(int index, const char **file)
{
    static std::vector<WCHAR> title;
    static std::string name;
    for (const SavedGame &game : moon_saved_games()) {
        if (game.how != SAVED_BY_HAND || index--)
            continue;
        title = moon_wide(game.title.c_str());
        name = moon_saved_file(game.number);
        *file = name.c_str();
        return title.data();
    }
    return 0;
}

bool moon_may_save()
{
    if (!(g_turn_flags & TURNS_NETWORK) || moon_saves_for_all())
        return true;
    show_message(moon_wide("Only the host can save the game.").data());
    return false;
}

void moon_ask_for_save(int how, const WCHAR *title)
{
    if (!moon_saves_for_all())
        return;
    SaveOrder order = {ORDER_SAVE, (BYTE)how, 0, {}};
    if (g_has_id)
        order.game = g_ordered.game;
    else if (CoCreateGuid(&order.game))
        return;
    std::vector<WCHAR> text;
    for (; title && *title && text.size() < TITLE_MOST; title++)
        text.push_back(*title);
    order.length = (WORD)text.size();
    const BYTE *const from = (const BYTE *)&order, *const characters = (const BYTE *)text.data();
    std::vector<BYTE> message(from, from + sizeof order);
    message.insert(message.end(), characters, characters + text.size() * sizeof(WCHAR));
    queue_order(message.data(), (int)message.size());
}

const char *moon_wrong_in_save_order(const BYTE *bytes, int size)
{
    SaveOrder order;
    if (size < (int)sizeof order)
        return "too short";
    memcpy(&order, bytes, sizeof order);
    if (order.how > SAVED_QUICKLY)
        return "saved in no way that there is";
    if (order.length > TITLE_MOST || size != (int)(sizeof order + order.length * sizeof(WCHAR)))
        return "its title isn't as long as it says";
    return 0;
}

// (one more in the same moment is left out, on all machines)
void moon_save_ordered(const BYTE *bytes, int size)
{
    if (g_is_due || g_game_state != IN_NETWORK_GAME || g_world_tick - g_last_save < TICKS_BETWEEN)
        return;
    SaveOrder order;
    memcpy(&order, bytes, sizeof order);
    if (g_has_id)
        order.game = g_ordered.game;
    g_ordered = order;
    g_has_id = true;
    g_ordered_title.assign(order.length + 1u, 0);
    memcpy(g_ordered_title.data(), bytes + sizeof order, (size_t)size - sizeof order);
    for (WCHAR &c : g_ordered_title)
        if (&c != &g_ordered_title.back() && (c < ' ' || c == '<' || c == '>'))
            c = '?';
    g_is_due = true;
}

void moon_tick_over()
{
    if (!moon_is_network_game() || g_game_state != IN_NETWORK_GAME)
        return;
    if (g_is_due) {
        g_is_due = false;
        g_last_save = g_world_tick;
        if (g_ordered.how == SAVED_BY_ITSELF)
            g_last_by_itself = g_world_tick;
        save_now();
        return;
    }
    if (g_saves_itself && g_minutes_between_saves > 0 && ~g_turn_flags & TURNS_FOLLOWS
        && g_world_tick - g_last_by_itself >= g_ticks_a_second * 60 * (unsigned)g_minutes_between_saves) {
        g_last_by_itself = g_world_tick;
        moon_ask_for_save(SAVED_BY_ITSELF, 0);
    }
}

// --- the game's start ------------------------------------------------------------------------

void moon_note_session(const SessionSettings &game)
{
    g_session = SavedGame();
    if (game.file_ids.count < FIRST_FILE_COMPUTER + game.computer_script_count)
        return;
    const GUID *ids = game.file_ids.elements;
    g_session.kind = ids[FILE_KIND];
    g_session.map = ids[FILE_MAP];
    g_session.land = ids[FILE_LAND];
    g_session.computers.assign(ids + FIRST_FILE_COMPUTER, ids + FIRST_FILE_COMPUTER + game.computer_script_count);
    if (game.choices)
        g_session.choices.assign((const char *)game.choices, (size_t)game.choices_size);
}

// (before the first tick) A computer that plays for somebody goes on doing so by their name
void moon_note_start(const GameStart *start)
{
    const SavedGame *before = moon_goes_on_with();
    g_has_id = before != 0;
    g_is_due = false;
    g_last_save = g_last_by_itself = g_world_tick;
    if (before)
        for (size_t i = 0; i < sizeof g_ordered.game; i++)
            ((BYTE *)&g_ordered.game)[i] = (BYTE)strtol(before->id.substr(2 * i, 2).c_str(), 0, 16);
    for (int i = 0; i < SIDES; i++) {
        const int who = start->place_values[i] & 0x1f;
        g_session.sides[i].name = before && who == PLACE_COMPUTER ? before->sides[i].name : "";
    }
    moon_saved_games();                 // (read now: not in the middle of the game)
}
