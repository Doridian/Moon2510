// The messages of a game's setup, looked through before its pages read them
// (src/setupnetwork.cpp; docs/NETPLAY.md, "Before a game"). The original reads
// as many players, ids and characters as a message says it has, and puts a file
// wherever its name says.
#include <string.h>
#include <vector>
#include <windows.h>
#include <zlib.h>
#include "received.h"
#include "received_bytes.h"
#include "samegame.h"

namespace {

enum { PLACES = 15, PLAYERS = 15, SCRIPTS_MOST = 0xfd, FILES_MOST = 0x1000, NAME_MOST = 255 };
enum { CHOICES_MOST = 0x100000 };       // the variables of a kind of game's script
enum { UNPACKED_MOST = 0x200000 };      // a whole message

// Both are sent packed by zlib, as the game's files are (MemoryStream, src/setupnetwork.cpp).
// All of it unpacked, or nothing if it isn't whole or grows too large
std::vector<BYTE> unpacked(const BYTE *bytes, int size)
{
    std::vector<BYTE> out;
    z_stream stream = {};
    if (size <= 0 || inflateInit(&stream) != Z_OK)
        return out;
    stream.next_in = const_cast<BYTE *>(bytes);
    stream.avail_in = size;
    int result = Z_OK;
    while (result == Z_OK && out.size() < UNPACKED_MOST) {
        size_t before = out.size();
        out.resize(before + 0x1000);
        stream.next_out = &out[before];
        stream.avail_out = 0x1000;
        result = inflate(&stream, Z_NO_FLUSH);
        out.resize(out.size() - stream.avail_out);
    }
    inflateEnd(&stream);
    if (result != Z_STREAM_END || stream.avail_in)
        out.clear();
    return out;
}

// What a guest says
enum { SAYS_CHOICE = 1, SAYS_TRANSFER = 2, SAYS_NUMBER = 4, SAYS_STOP = 8, SAYS_NUMBER_10 = 0x10, SAYS_ALIVE = 0x20,
       SAYS_FILES = 0x40 };
// What the host says to a player
enum { TELLS_COMES = 1, TELLS_SEND = 2, TELLS_STOP = 3, TELLS_COMES_AGAIN = 4, TELLS_FILES = 5 };
enum { STATE_STARTS = 2, STATE_CANCELLED = 4 };     // the game's state: with the first the start's numbers follow
enum { FIRST_SCRIPT = 2, FIRST_PLAYER = 0x100 };    // who's in a place, from these on

bool guest_message_is_good(Bytes message, int player)
{
    int sender, kind, number;
    if (!message.take(&sender) || !message.take(&kind) || sender != player)
        return false;
    switch (kind) {
    case SAYS_CHOICE:
        return message.left == 2 && (signed char)message.at[0] < PLACES;    // (less than 0: none)
    case SAYS_TRANSFER:
        return message.left == sizeof(GUID) + 4;
    case SAYS_NUMBER:
    case SAYS_NUMBER_10:
    case SAYS_ALIVE:
        return message.left == 4;
    case SAYS_STOP:
        return message.left == 0;
    case SAYS_FILES:
        return message.take(&number) && number >= 0 && number <= FILES_MOST
               && message.left == number * (int)sizeof(GUID);
    }
    return false;
}

bool take_text(Bytes *from, Bytes *text)
{
    int length;
    if (!from->take(&length) || length < 0 || length > NAME_MOST || length > from->left)
        return false;
    *text = Bytes(from->at, length);
    from->skip(length);
    return true;
}

// A file's name as it's sent: without its directory and what follows a point
bool is_file_name(const Bytes &name)
{
    for (int i = 0; i < name.left; i++)
        if (name.at[i] < ' ' || strchr("\\/:.*?\"<>|", name.at[i]))
            return false;
    return true;
}

// A name in a line of the page's: without ends of lines, or marks of a colour
bool can_be_shown(const Bytes &name)
{
    for (int i = 0; i < name.left; i++)
        if (name.at[i] < ' ' || name.at[i] == '<' || name.at[i] == '>')
            return false;
    return true;
}

bool told_is_good(Bytes *state)
{
    int player, told;
    GUID id;
    Bytes transfer(state->at, 0), name(state->at, 0);
    if (!state->take(&player))
        return false;
    while (player) {
        if (!state->take(&told))
            return false;
        switch (told) {
        case TELLS_COMES:
        case TELLS_COMES_AGAIN: {
            int number, bits;
            if (!state->take(&number) || !state->take(&bits) || told == TELLS_COMES_AGAIN && !state->take_whole(&id)
                || !take_text(state, &name) || !is_file_name(name))
                return false;
            break;
        }
        case TELLS_SEND:
            if (!state->take_whole(&id))
                return false;
            break;
        case TELLS_STOP: {
            int number;
            if (!state->take(&number))
                return false;
            break;
        }
        case TELLS_FILES:
            break;
        default:
            return false;
        }
        if (!state->take(&player))
            return false;
    }
    return !state->left;
}

bool host_state_is_good(Bytes state, int first_scripts)
{
    GUID program;
    int times_sent, game_state, places[PLACES], choices, scripts, files;
    BYTE races[PLACES];
    GameSums sums;
    Bytes map(state.at, 0), kind(state.at, 0), mods(state.at, 0), saved(state.at, 0);
    if (!state.take_whole(&sums) || !take_text(&state, &map) || !can_be_shown(map) || !take_text(&state, &kind)
        || !can_be_shown(kind) || !take_text(&state, &mods) || !can_be_shown(mods)
        || !take_text(&state, &saved) || !can_be_shown(saved))
        return false;
    if (!state.take_whole(&program) || !state.take(&times_sent) || !state.take(&game_state)
        || !state.take_whole(&places) || !state.take_whole(&races)
        || !state.take(&choices) || choices < 0 || choices > CHOICES_MOST || choices > state.left)
        return false;
    state.skip(choices);
    if ((game_state & ~1) == STATE_CANCELLED)
        // Nothing more is read, unless it's the first state a guest has
        return first_scripts >= 0 && state.take(&scripts) && state.take(&files) && files == 0
               && state.take(&files) && !files;
    // The kind of game, the map and its land come before the scripts
    if (!state.take(&scripts) || !state.take(&files) || scripts < 0 || scripts > SCRIPTS_MOST
        || files < 3 + scripts || files > FILES_MOST || state.left < files * (int)sizeof(GUID)
        || first_scripts >= 0 && scripts != first_scripts)
        return false;
    state.skip(files * sizeof(GUID));

    int players[PLAYERS], count = 0, player;
    Bytes name(state.at, 0);
    if (!state.take(&player))
        return false;
    for (; player; count++) {
        if (count == PLAYERS || !take_text(&state, &name))
            return false;
        for (int i = 0; i < count; i++)
            if (players[i] == player)
                return false;
        players[count] = player;
        if (!state.take(&player))
            return false;
    }
    if (!count)
        return false;

    bool starts = (game_state & ~1) == STATE_STARTS;
    int placed[PLAYERS] = {};
    for (int who : places) {
        if (who < -1 || who >= FIRST_SCRIPT + scripts && who < FIRST_PLAYER || who >= FIRST_PLAYER + count)
            return false;
        if (who >= FIRST_PLAYER && placed[who - FIRST_PLAYER]++)
            return false;
    }
    if (!starts)
        return told_is_good(&state);
    for (int i = 0; i < count; i++)
        if (!placed[i])
            return false;
    // The ticks between two messages, a turn's and a second's
    int between, turn, second;
    return state.take(&between) && state.take(&turn) && state.take(&second) && between >= 0 && between <= 1000
           && turn >= 1 && turn <= 1000 && second >= 1 && second <= 1000;
}

}

bool moon_guest_message_is_good(const BYTE *message, int size, int player)
{
    std::vector<BYTE> said = unpacked(message, size);
    if (guest_message_is_good(Bytes(said.data(), (int)said.size()), player))
        return true;
    moon_refused("what player %d says in the setup makes no sense: %d bytes", player, size);
    return false;
}

bool moon_host_state_is_good(const BYTE *state, int size, int scripts)
{
    std::vector<BYTE> said = unpacked(state, size);
    // Another version can have the rest otherwise
    if (said.size() >= PROGRAM_SUM && memcmp(said.data(), moon_program_sum, PROGRAM_SUM)) {
        moon_tell_other_program(said.data());
        return false;
    }
    if (host_state_is_good(Bytes(said.data(), (int)said.size()), scripts))
        return true;
    moon_refused("the host's state makes no sense: %d bytes", size);
    return false;
}

bool moon_path_stays_inside(const char *path)
{
    if (*path == '\\' || *path == '/' || strchr(path, ':'))
        return false;
    for (const char *part = path; *part;) {
        size_t length = strcspn(part, "\\/");
        // (Windows takes points and blanks at a name's end away)
        if (length && strspn(part, ". ") >= length)
            return false;
        part += length + (part[length] != 0);
    }
    return true;
}
