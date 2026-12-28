// The sums of the game's files, sent with the host's state and compared (samegame.h)
#include <algorithm>
#include <map>
#include <string>
#include <vector>
#include "mods.h"
#include <windows.h>
#include "fixes.h"
#include "runtime.h"
#include "samegame.h"
#include "savedgame.h"
#include "../net/pages.h"
#include "../platform/error.h"
#include "../../src/index.h"
#include "../../src/params.h"
#include "../../src/gamesetup.h"
#include "../../src/network.h"
#include "../../src/sessiongame.h"
#include "../../src/stream.h"
#include "../../src/turnlink.h"
#undef min
#undef max

extern "C" void list_script_ids(IdArray *ids);                  // the units' scripts
extern "C" int send_line_to_players(const WCHAR *line, const WCHAR *shown, WORD players);
extern "C" int read_map_header(const GUID *id, FullMissionHeader *header, unsigned version);
extern "C" ParameterDatabase g_parameters;
extern "C" HINSTANCE g_instance;
extern "C" int g_turn_flags;

bool moon_sends_files = false;

#ifndef MOON_PROGRAM_SUM                // tools/port.py, which makes the programs, says it
#define MOON_PROGRAM_SUM 0
#endif
BYTE moon_program_sum[PROGRAM_SUM] = {MOON_PROGRAM_SUM};

namespace {

GameSums g_hosts;                       // the host's, as they were read last,
std::string g_hosts_map, g_hosts_kind;  // and what its map and its kind of game are called,
std::string g_hosts_mods;               // and its mods
std::string g_hosts_save;               // what it goes on with, or ""
std::string g_lack;                     // what was said last of what this machine lacks, or ""

// --- the sums ----------------------------------------------------------------------

std::string sum_of(const std::string &bytes)
{
    char digits[41];
    moon_sha1(bytes.data(), bytes.size(), digits);
    return digits;
}

void put(BYTE *sum, const std::string &bytes)
{
    std::string digits = sum_of(bytes);
    for (int i = 0; i < SUM; i++)
        sum[i] = (BYTE)strtol(digits.substr(2 * i, 2).c_str(), 0, 16);
}

std::string shown(const BYTE *sum, int size = SUM)
{
    std::string digits;
    char two[3];
    for (int i = 0; i < size; i++) {
        sprintf(two, "%02x", sum[i]);
        digits += two;
    }
    return digits;
}

// A file as the game reads it, wherever the index has it
std::string content_of(const char *name)
{
    std::string all;
    IndexedFile file;
    file.construct_called();
    char first;
    if (file.open(name, MODE_READ))
        while (file.read_byte(&first)->good()) {
            all += first;
            all.append((const char *)file.buffer + file.buffer_position, file.buffer_end - file.buffer_position);
            file.buffer_position = file.buffer_end;
        }
    file.destruct_called();
    if (all.empty() && *name)
        platform::log_line("nothing is read of %s", name);
    return all;
}

std::string name_of(const GUID &id)
{
    ByteText text;
    text.init();
    g_index.name_of_id(&text, &id);
    std::string name = text.buffer->text;
    text.release();
    return name;
}

// Files' names and what's in them, in an order that the index's doesn't change
std::string all_of(std::vector<std::string> names)
{
    std::map<std::string, std::string> sums;
    for (const std::string &name : names) {
        std::string lower;
        for (char c : name)
            lower += c == '/' ? '\\' : (char)tolower((unsigned char)c);
        sums[lower] = sum_of(content_of(name.c_str()));
    }
    std::string all;
    for (const auto &one : sums)
        all += one.first + ' ' + one.second + '\n';
    return all;
}

std::vector<std::string> matching(const char *pattern)
{
    std::vector<std::string> names;
    ByteText name;
    name.init();
    int search = g_index.find_first(pattern, &name);
    if (search >= 0) {
        do
            names.push_back(name.buffer->text);
        while (!g_index.find_next(search, &name));
        g_index.find_close(search);
    }
    name.release();
    return names;
}

std::string content_of_ids(const GUID *ids, int count)
{
    std::string all;
    for (int i = 0; i < count; i++)
        all += ids[i] == g_no_guid ? "none" : sum_of(content_of(name_of(ids[i]).c_str()));
    return all;
}

// The game keeps the file's name alone, and opens it in this directory
// (IndexedFile::construct_by_resource, src/index.cpp)
std::string path_of_parameters(const ByteText &file)
{
    char directory[256] = "";
    LoadStringA(g_instance, 0x1400, directory, 255);
    ByteText name;
    std::string path = join_path_called(&name, directory, file.buffer->text)->buffer->text;
    name.release();
    return path;
}

// What's the same for every map, looked at once: the program has read most of it by then.
// The models count, as a shot starts where a model's muzzle is. Players' own scripts for
// units do, too: with one that others haven't got, their units would do something else
const GameSums &of_the_files()
{
    static GameSums sums;
    static bool is_known;
    if (is_known)
        return sums;
    is_known = true;
    memcpy(sums.program, moon_program_sum, sizeof sums.program);
    std::vector<std::string> names;
    for (int i = 0; i < g_parameters.loaded_files.count; i++)
        names.push_back(path_of_parameters(g_parameters.loaded_files.elements[i]));
    put(sums.parameters, all_of(names));
    IdArray scripts;
    scripts.elements = 0;
    scripts.count = scripts.room = scripts.grow_by = 0;
    set_vftable(&scripts, &IdArray::vftable);
    list_script_ids(&scripts);
    names.clear();
    for (int i = 0; i < scripts.count; i++)
        names.push_back(name_of(scripts.elements[i]));
    destruct_ids(&scripts);
    put(sums.unit_scripts, all_of(names));
    put(sums.models, all_of(matching(">.msh")));
    names = matching("Terrains\\*.dat");
    for (const std::string &name : matching("Terrains\\*.atd"))
        names.push_back(name);
    put(sums.terrains, all_of(names));
    if (!moon_mods_in_use().empty())
        put(sums.mods, moon_mods_in_use());
    platform::log_line("the game's files: parameters %s, units' scripts %s, models %s, terrains %s; the program %s",
                       shown(sums.parameters).c_str(), shown(sums.unit_scripts).c_str(), shown(sums.models).c_str(),
                       shown(sums.terrains).c_str(), shown(sums.program, 4).c_str());
    return sums;
}

enum { KIND, MAP, GROUND, FIRST_COMPUTER };     // the places of a game's ids

GameSums sums_of(const SessionSettings *game)
{
    GameSums sums = of_the_files();
    sums.mends = moon_goes_on_with() ? moon_goes_on_with()->mends : moon_own_mends();
    if (game->file_ids.count < FIRST_COMPUTER + game->computer_script_count)
        return sums;                    // (nothing is chosen yet)
    const GUID *ids = game->file_ids.elements;
    put(sums.kind, content_of_ids(ids + KIND, 1));
    put(sums.map, content_of_ids(ids + MAP, 2));
    put(sums.computers, content_of_ids(ids + FIRST_COMPUTER, game->computer_script_count));
    return sums;
}

// What the page's list calls the map or the kind, and its file: "Title" (File), without
// directory and ending
std::string shown_name(const std::string &title, const GUID &id)
{
    std::string name = name_of(id);
    name.erase(0, name.rfind('\\') + 1);
    name.erase(std::min(name.rfind('.'), name.size()));
    std::string shown = title.empty() || title == name ? '"' + name + '"' : '"' + title + "\" (" + name + ')';
    for (char &c : shown)
        if ((unsigned char)c < ' ' || c == '<' || c == '>')     // (marks of colours, in a line)
            c = '?';
    return shown.substr(0, 250);
}

// A title in this machine's language, from what a file has for it
std::string title_of(const char *key)
{
    WideText wide;
    wide.init();
    look_up_text(&wide, key);
    ByteText bytes;
    wide.to_bytes(&bytes);
    std::string title = bytes.buffer->text;
    bytes.release();
    wide.release();
    return title;
}

std::string map_name(const GUID &id)
{
    FullMissionHeader header;
    header.construct();
    std::string title = read_map_header(&id, &header, 0) ? title_of(header.land_name.buffer->text) : "";
    header.tile_set_file.release();
    header.land_name.release();
    header.header.mission_name.release();
    return shown_name(title, id);
}

std::string kind_name(const GUID &id)
{
    IndexRecord entry;
    entry.init();
    std::string title = g_index.find_file(name_of(id).c_str(), &entry) ? title_of(entry.entry_name.buffer->text) : "";
    entry.destruct();
    return shown_name(title, id);
}

void write_text(Stream *stream, const std::string &text)
{
    int length = (int)text.size();
    stream->write(&length, sizeof length);
    stream->write(text.data(), length);
}

std::string read_text(Stream *stream)
{
    int length = 0;
    stream->read(&length, sizeof length);
    std::string text(length, 0);        // (looked at by setupcheck.cpp)
    stream->read(&text[0], length);
    return text;
}

// --- what's said --------------------------------------------------------------------

enum { LINE_MOST = 48 };                // characters that the page's list has room for, wide ones, too

struct Said {
    std::string what;                   // on this machine,
    std::string then;                   // and what to do
    std::vector<std::string> others;    // lines to the others, after this player's name
};

Said said_of(int missing)
{
    const std::string by_hand = "It has to be copied to my computer by hand.";
    bool differs = missing & DIFFERS;
    if (missing & 1)
        return {"The kind of game " + g_hosts_kind + (differs ? " on this computer isn't the host's." : " isn't on this computer."),
                "Copy its script here, then restart the game.",
                {differs ? "I have another file of the kind of game" : "I don't have the kind of game", g_hosts_kind + ".", by_hand}};
    if (missing & (2 | 4))
        return {"The map " + g_hosts_map + (differs ? " on this computer isn't the host's." : " isn't on this computer."),
                "Copy its .mis and .lnd files into the folder Levels, then restart the game.",
                {differs ? "I have another file of the map" : "I don't have the map", g_hosts_map + ".", by_hand}};
    return {std::string("The scripts of the host's computer players ") + (differs ? "aren't the ones here." : "aren't on this computer."),
            "Copy them here, then restart the game.",
            {std::string("I have ") + (differs ? "other" : "no") + " scripts for your computer players.",
             "They have to be copied to my computer by hand."}};
}

struct Wide : WideText {
    explicit Wide(const std::string &bytes)
    {
        ByteText text;
        text.make(bytes.c_str());
        text.to_wide(this);
        text.release();
    }
    ~Wide() { release(); }
};

void say(const Said &said)
{
    std::string left = said.what + (said.then.empty() ? "" : " " + said.then);
    platform::log_line("the session: %s", left.c_str());
    // The list doesn't wrap its lines
    while (!left.empty()) {
        size_t end = left.size() <= LINE_MOST ? left.size() : left.rfind(' ', LINE_MOST);
        if (end == std::string::npos || !end)
            end = LINE_MOST;
        send_line_to_players(Wide(left.substr(0, end)).buffer->text, 0, 0);     // (to nobody: it's shown here)
        left.erase(0, left[end] == ' ' ? end + 1 : end);
    }
    for (const std::string &line : said.others) {
        Wide text(line);
        ChatText chat = {sizeof chat};
        chat.text = text.buffer->text;
        g_turn_transport->SendChatMessage(g_own_player, 0, 0, &chat);
    }
}

// This machine's mods, for a line in the list
std::string shown_mods()
{
    std::string names = moon_names_of_mods(moon_mods_in_use());
    for (char &c : names)
        if ((unsigned char)c < ' ' || c == '<' || c == '>')
            c = '?';
    return names.size() > 200 ? names.substr(0, 200) + "..." : names;
}

// What of the files that all games have isn't the host's, in words
std::string files_that_differ(const GameSums &own)
{
    static const struct {
        BYTE (GameSums::*sum)[SUM];
        const char *name;
    } all[] = {{&GameSums::parameters, "parameters"}, {&GameSums::unit_scripts, "units' scripts"},
               {&GameSums::models, "models"}, {&GameSums::terrains, "terrains"}};
    std::string names;
    for (const auto &one : all)
        if (memcmp(own.*one.sum, g_hosts.*one.sum, SUM))
            names += (names.empty() ? "" : ", ") + std::string(one.name);
    return names;
}

}

// --- the host's state ------------------------------------------------------------------

void moon_write_sums(Stream *stream, const SessionSettings *game)
{
    GameSums sums = sums_of(game);
    bool is_chosen = game->file_ids.count >= FIRST_COMPUTER;
    stream->write(&sums, sizeof sums);
    write_text(stream, is_chosen ? map_name(game->file_ids.elements[MAP]) : "");
    write_text(stream, is_chosen ? kind_name(game->file_ids.elements[KIND]) : "");
    write_text(stream, shown_mods());
    write_text(stream, moon_goes_on_with() ? moon_saved_for_guests(*moon_goes_on_with()) : "");
}

void moon_read_sums(Stream *stream)
{
    stream->read(&g_hosts, sizeof g_hosts);
    g_hosts_map = read_text(stream);
    g_hosts_kind = read_text(stream);
    g_hosts_mods = read_text(stream);
    g_hosts_save = read_text(stream);
}

int moon_what_is_missing(const SessionSettings *game, int missing)
{
    GameSums own = sums_of(game);
    if (memcmp(own.mods, g_hosts.mods, SUM)) {
        std::string mine = shown_mods();
        std::string why = g_hosts_mods.empty() ? "The host plays without mods. Turn yours off in Mods to join."
            : g_hosts_mods == mine ? "Your " + mine + " is not the same version as the host's."
            : "The host uses these mods: " + g_hosts_mods + ". Turn on the same ones in Mods to join.";
        g_lack.clear();
        say({why, "", {"I can't join, I have " + (mine.empty() ? std::string("no mods.") : "other mods: " + mine + ".")}});
        moon_left_because(why.c_str());
        return DIFFERS | LEAVES;
    }
    std::string files = files_that_differ(own);
    if (!files.empty()) {
        std::string why = "Your game files differ from the host's: " + files + ".";
        g_lack.clear();
        say({why, "", {"I can't join, my game files differ from yours:", files + "."}});
        moon_left_because((why + " All players need the same files.").c_str());
        return DIFFERS | LEAVES;
    }
    // (a save that's gone on with brings its own, so it's looked for first)
    const std::string save = moon_find_hosts_save(g_hosts_save);
    if (save.empty() && sums_of(game).mends != g_hosts.mends) {
        platform::log_line("not the same as the host's: %s", moon_mends_that_differ(g_hosts.mends));
        std::string why = "The host plays by other rules (MOON_MENDS).";
        g_lack.clear();
        say({why, "", {"I can't join, I play by other rules (MOON_MENDS)."}});
        moon_left_because((why + " All players need the same.").c_str());
        return DIFFERS | LEAVES;
    }
    if (!missing)
        missing = memcmp(own.kind, g_hosts.kind, SUM) ? 1 | DIFFERS : memcmp(own.map, g_hosts.map, SUM) ? 2 | DIFFERS
            : memcmp(own.computers, g_hosts.computers, SUM) ? 8 | DIFFERS : 0;
    Said said = missing ? said_of(missing) : Said();
    if (!missing && !save.empty()) {
        missing = LACKS_SAVE;
        said = {save, "Copy it here from another player's computer, then restart the game.",
                {"I don't have the same saved game.", "It has to be copied to my computer by hand."}};
    }
    if (missing && said.what != g_lack)
        say(said);
    g_lack = said.what;
    return missing;
}

const WCHAR *moon_version_shown(const WCHAR *before)
{
    static WCHAR text[12];
    if (original_pixels())
        return text;
    // (what the original shows may end in a blank)
    size_t length = wcslen(before);
    std::string ours = (length && before[length - 1] == ' ' ? "- " : " - ") + shown(moon_program_sum, 4);
    for (size_t i = 0; i <= ours.size(); i++)
        text[i] = (WCHAR)ours[i];
    return text;
}

void moon_joined_session()
{
    g_lack.clear();
    g_hosts_save.clear();
    moon_forget_hosts_save();
}

bool moon_host_goes_on() { return (g_turn_flags & 0xf) == 5 && !g_hosts_save.empty(); }

const char *moon_what_was_missing()
{
    static std::string words;
    words = g_lack.empty() ? "" : g_lack + " It has to be copied by hand.";
    return words.c_str();
}

void moon_tell_other_program(const BYTE *program)
{
    std::string why = "The host has another version of Moon2510: " + shown(program, 4) + ", yours is "
        + shown(moon_program_sum, 4) + ".";
    say({why, "", {"I can't join, I have another version of Moon2510:", shown(moon_program_sum, 4) + "."}});
    moon_left_because((why + " All players need the same version.").c_str());
}
