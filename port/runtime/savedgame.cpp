// The network games that were saved on this machine (savedgame.h).
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include "../platform/files.h"
#include "../platform/error.h"
#include <windows.h>
#undef min
#undef max
#include "fixes.h"
#include "runtime.h"
#include "savedgame.h"
#include "savenote.h"
#include "../../src/index.h"

extern "C" void saved_game_path(ByteText *out, int number);
extern "C" ByteText g_player_directory;

namespace {

std::string hex(const void *data, size_t size)
{
    std::string digits;
    char two[3];
    for (size_t i = 0; i < size; i++) {
        snprintf(two, sizeof two, "%02x", ((const BYTE *)data)[i]);
        digits += two;
    }
    return digits;
}

bool from_hex(const std::string &digits, std::string *bytes)
{
    bytes->clear();
    if (digits.size() % 2 || digits.find_first_not_of("0123456789abcdef") != std::string::npos)
        return false;
    for (size_t i = 0; i < digits.size(); i += 2)
        *bytes += (char)strtol(digits.substr(i, 2).c_str(), 0, 16);
    return true;
}

bool from_hex(const std::string &digits, GUID *id)
{
    std::string bytes;
    if (!from_hex(digits, &bytes) || bytes.size() != sizeof *id)
        return false;
    memcpy(id, bytes.data(), sizeof *id);
    return true;
}

bool number_from(const std::string &text, int least, int most, int *number)
{
    char *end;
    const long found = strtol(text.c_str(), &end, 10);
    if (text.empty() || *end || found < least || found > most)
        return false;
    *number = (int)found;
    return true;
}

// Without what separates the note's parts, or colours a line
std::string plain(const std::string &text)
{
    std::string made = text.substr(0, 100);
    for (char &c : made)
        if ((unsigned char)c < ' ' || c == '<' || c == '>')
            c = '?';
    return made;
}

std::vector<std::string> split(const std::string &text, char by)
{
    std::vector<std::string> parts(1);
    for (char c : text)
        if (c == by)
            parts.emplace_back();
        else
            parts.back() += c;
    return parts;
}

const char *const KINDS[] = {"nobody", "person", "computer", "gone"};

bool read_side(const std::string &text, SavedGame *game)
{
    const std::vector<std::string> parts = split(text, ' ');
    int index, race;
    if (parts.size() < 4 || !number_from(parts[0], 0, SIDES - 1, &index) || !number_from(parts[2], 0, 3, &race))
        return false;
    SavedSide &side = game->sides[index];
    const auto kind = std::find(std::begin(KINDS), std::end(KINDS), parts[1]);
    if (kind == std::end(KINDS) || !from_hex(parts[3], &side.script))
        return false;
    side.kind = (SavedSide::Kind)(kind - std::begin(KINDS));
    side.race = race;
    size_t name = 0;
    for (int i = 0; i < 4; i++)
        name = text.find(' ', name) + 1;
    side.name = name ? plain(text.substr(name)) : "";
    return true;
}

bool read_line(const std::string &what, const std::string &value, SavedGame *game)
{
    int number = 0;
    GUID id;
    if (what == "game")
        return (game->id = value).size() == 2 * sizeof(GUID) && from_hex(value, &id);
    if (what == "tick")
        return number_from(value, 1, 0x7fffffff, &number) && (game->tick = (unsigned)number, true);
    if (what == "how")
        return number_from(value, 0, SAVED_QUICKLY, &game->how);
    if (what == "title")
        return game->title = plain(value), true;
    if (what == "map name")
        return game->map_name = plain(value), true;
    if (what == "saved")
        return game->saved = plain(value), true;
    if (what == "seconds")
        return number_from(value, 0, 0x7fffffff, &game->seconds);
    if (what == "kind")
        return from_hex(value, &game->kind);
    if (what == "map")
        return from_hex(value, &game->map);
    if (what == "land")
        return from_hex(value, &game->land);
    if (what == "computer")
        return from_hex(value, &id) && (game->computers.push_back(id), true);
    if (what == "choices")
        return from_hex(value, &game->choices);
    if (what == "mends")
        return game->are_mends_known = moon_mends_named(value.c_str(), &game->mends), true;
    if (what == "world")
        return (game->world = value).find_first_not_of("0123456789abcdef") == std::string::npos;
    if (what == "size")
        return number_from(value, 1, 0x7fffffff, &number) && (game->size = (unsigned)number, true);
    if (what == "sum")
        return !(game->sum = value).empty();
    if (what == "side")
        return read_side(value, game);
    return true;                        // (a later version's)
}

std::vector<SavedGame> g_saves;
std::string g_saves_of;                 // the player's directory that they're from
bool g_goes_on;
std::string g_said_before;              // the host's text that was looked for last
SavedGame g_goes_on_with;

bool is_later(const SavedGame &a, const SavedGame &b)
{
    return a.saved != b.saved ? a.saved > b.saved : a.number > b.number;
}

}

std::string moon_bytes_of(const WideText &text)
{
    ByteText bytes;
    ((WideText &)text).to_bytes(&bytes);
    std::string made = bytes.chars();
    bytes.release();
    return made;
}

std::string moon_saved_text(const SavedGame &game)
{
    std::string text;
    auto line = [&text](const char *what, const std::string &value) { text += what + ("\t" + value) + "\n"; };
    line("game", game.id);
    line("tick", std::to_string(game.tick));
    line("how", std::to_string(game.how));
    line("title", plain(game.title));
    line("map name", plain(game.map_name));
    line("saved", game.saved);
    line("seconds", std::to_string(game.seconds));
    line("kind", hex(&game.kind, sizeof game.kind));
    line("map", hex(&game.map, sizeof game.map));
    line("land", hex(&game.land, sizeof game.land));
    for (const GUID &computer : game.computers)
        line("computer", hex(&computer, sizeof computer));
    line("choices", hex(game.choices.data(), game.choices.size()));
    line("mends", moon_names_of_mends(game.mends));
    line("world", game.world);
    line("size", std::to_string(game.size));
    line("sum", game.sum);
    for (int i = 0; i < SIDES; i++) {
        const SavedSide &side = game.sides[i];
        if (side.kind != SavedSide::NOBODY)
            line("side", std::to_string(i) + ' ' + KINDS[side.kind] + ' ' + std::to_string(side.race) + ' '
                 + hex(&side.script, sizeof side.script) + ' ' + plain(side.name));
    }
    return text;
}

bool moon_read_saved_text(const std::string &text, SavedGame *game)
{
    *game = SavedGame();
    for (const std::string &line : split(text, '\n')) {
        const size_t tab = line.find('\t');
        if (tab != std::string::npos && !read_line(line.substr(0, tab), line.substr(tab + 1), game))
            return false;
    }
    return !game->id.empty() && game->tick && game->size && !game->sum.empty() && !game->world.empty();
}

// --- those there are ----------------------------------------------------------------------

std::string moon_saved_file(int number)
{
    ByteText path;
    path.init();
    saved_game_path(&path, number);
    std::string file = path.chars();
    path.release();
    return file;
}

const std::vector<SavedGame> &moon_saved_games(bool again)
{
    if (!again && g_saves_of == g_player_directory.chars())
        return g_saves;
    g_saves.clear();
    g_saves_of = g_player_directory.chars();
    std::string pattern = moon_saved_file(FIRST_NETWORK_SAVE);
    const size_t name = pattern.rfind('\\') + 1;
    pattern.replace(name, pattern.rfind('.') - name, "*");
    ByteText found;
    found.init();
    int search = g_index.find_first(pattern.c_str(), &found);
    if (search >= 0) {
        do {
            const char *file = strrchr(found.chars(), '\\');
            const int number = atoi(file ? file + 1 : found.chars());
            SavedGame game;
            std::string text;
            if (number < FIRST_NETWORK_SAVE || number > LAST_NETWORK_SAVE
                || !moon_read_note(found.chars(), GAME_NOTE, &text) || !moon_read_saved_text(text, &game))
                continue;
            game.number = number;
            g_saves.push_back(game);
        } while (!g_index.find_next(search, &found));
        g_index.find_close(search);
    }
    found.release();
    std::sort(g_saves.begin(), g_saves.end(), is_later);
    return g_saves;
}

void moon_add_saved_game(const SavedGame &game)
{
    moon_saved_games();
    g_saves.erase(std::remove_if(g_saves.begin(), g_saves.end(),
                                 [&](const SavedGame &other) { return other.number == game.number; }), g_saves.end());
    g_saves.insert(std::upper_bound(g_saves.begin(), g_saves.end(), game, is_later), game);
}

bool moon_delete_saved_game(int number)
{
    if (!delete_file_called(moon_saved_file(number).c_str()))
        return false;
    g_saves.erase(std::remove_if(g_saves.begin(), g_saves.end(),
                                 [&](const SavedGame &other) { return other.number == number; }), g_saves.end());
    return true;
}

bool moon_save_is_sound(const SavedGame &game)
{
    platform::File file;
    if (!file.open(moon_path_of(moon_saved_file(game.number).c_str()).c_str(), platform::File::Read)
        || file.size() < (int64_t)game.size)
        return false;
    std::string bytes(game.size, 0);
    if (file.read(&bytes[0], game.size) != (int64_t)game.size)
        return false;
    char digits[41];
    moon_sha1(bytes.data(), bytes.size(), digits);
    return game.sum == digits;
}

// --- the one gone on with -------------------------------------------------------------------

const SavedGame *moon_goes_on_with() { return g_goes_on ? &g_goes_on_with : 0; }

void moon_go_on_with(const SavedGame *game)
{
    g_goes_on = game != 0;
    if (game && game != &g_goes_on_with)
        g_goes_on_with = *game;
}

// A name for people, and what the game, its tick and its world are
std::string moon_saved_for_guests(const SavedGame &game)
{
    return game.id + ' ' + std::to_string(game.tick) + ' ' + game.world + ' ' + plain(game.title);
}

void moon_forget_hosts_save() { g_said_before.clear(); }

std::string moon_find_hosts_save(const std::string &said)
{
    static std::string why;
    static bool found;
    if (said == g_said_before && !said.empty() && (!found || g_goes_on))
        return why;
    g_said_before = said;
    why.clear();
    found = false;
    moon_go_on_with(0);
    const std::vector<std::string> parts = split(said, ' ');
    if (said.empty() || parts.size() < 4)
        return why;
    const std::string title = said.substr(parts[0].size() + parts[1].size() + parts[2].size() + 3);
    why = "The saved game \"" + title + "\" isn't on this computer.";
    for (const SavedGame &game : moon_saved_games(true)) {
        if (game.id != parts[0] || std::to_string(game.tick) != parts[1])
            continue;
        if (game.world != parts[2]) {
            why = "The saved game \"" + title + "\" on this computer isn't the same as the host's.";
        } else if (!game.are_mends_known) {
            why = "The saved game \"" + title + "\" was saved by another version of Moon2510.";
        } else if (!moon_save_is_sound(game)) {
            why = "The saved game \"" + title + "\" on this computer is damaged.";
        } else {
            why.clear();
            found = true;
            moon_go_on_with(&game);
            break;
        }
    }
    platform::log_line("the session goes on with a saved game, tick %s: %s", parts[1].c_str(),
                       found ? "it's here" : why.c_str());
    return why;
}
