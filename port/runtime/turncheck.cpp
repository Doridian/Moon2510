// What the other machines send the turns' queue, looked through before it reads
// it (src/turnthread.cpp). The original believes every size, count and number
// (docs/NETPLAY.md, "What's checked"): here a message is read by
// src/turnqueue.cpp only if it's one that src/turnqueue.cpp writes, in the
// state that this machine and the sender are in. One that isn't is dropped,
// whole.
#include <limits.h>
#include <string.h>
#include "received.h"
#include "received_bytes.h"
#include "savedplay.h"
#include "../../src/network.h"
#include "../../src/turnflags.h"
#include "../../src/turnlink.h"
#include "../../src/turnparts.h"
#include "../../src/turns.h"

extern "C" int g_turn_flags;
extern "C" DWORD g_deciding_player;
extern "C" SessionMachineArray g_session_players;
extern "C" int g_turn_number;
extern "C" int g_next_order_numbers[16];

namespace {

// Far more than a game comes to, few enough for the queue, which goes through
// its lists for each one and names those that are missing one by one
const int TURNS_MOST = 0x4000;          // that a turn's number is from this machine's
const int ORDERS_MOST = 0x4000;         // the same for a player's order, and in one message
const int LAST_NUMBER = INT_MAX / 2;

bool within(int number, int from, int most) { return number >= from && number - most <= from; }
bool is_turn(int number) { return number >= 0 && number <= LAST_NUMBER && number - TURNS_MOST <= g_turn_number; }

// The orders of a turn: at least one
bool turn_is_good(Bytes orders)
{
    int count = 0;
    while (orders.left) {
        Bytes order(0, 0);
        int number;
        if (++count > ORDERS_MOST || !orders.take_sized(9, &order) || !order.take(&number)
            || number < 0 || number > LAST_NUMBER)
            return false;
    }
    return count > 0;
}

// Orders one after the other, each as its size and its bytes: from `least` bytes on. None that
// only the machine that decides may give
bool orders_are_good(Bytes orders, int least)
{
    Bytes order(0, 0);
    for (int count = 0; orders.left; count++)
        if (count == ORDERS_MOST || !orders.take_sized(4 + least, &order) || (order.left && *order.at == ORDER_SAVE))
            return false;
    return true;
}

// From the machine that decides
bool part_for_follower(int code, Bytes part)
{
    int number;
    if (code >= 0)
        return is_turn(code) && turn_is_good(part);
    switch (code) {
    case PART_HAVE:
        // (what isn't carried out yet can't have been by all)
        return part.take(&number) && number < g_turn_number && part.left == 1;
    case PART_STATE:
        return part.take(&number) && (number == STATE_WAITS || number == STATE_ALL || number == STATE_NEW)
               && part.take(&number) && is_turn(number) && !part.left;
    case PART_AGAIN:
        return part.left % 4 == 1;
    }
    return false;
}

// What a machine has when another decides: turns, then the number of its first
// order that's in none, and those orders
bool has_is_good(Bytes part)
{
    for (;;) {
        Bytes turn(0, 0);
        int number;
        if (!part.take_sized(8, &turn) || !turn.take(&number))
            return false;
        if (number == -1)
            return !turn.left && part.take(&number) && number >= 0 && number <= LAST_NUMBER
                   && orders_are_good(part, 0);
        if (!is_turn(number) || !turn_is_good(turn))
            return false;
    }
}

// From one that follows, to the one that decides
bool part_for_decider(int code, Bytes part, int next_order)
{
    int number;
    if (code >= 0)
        // One without bytes counts as missing (and none is ever given)
        return part.left && code <= LAST_NUMBER && code - ORDERS_MOST <= next_order && orders_are_good(part, 1);
    switch (code) {
    case PART_HAVE:
        return part.take(&number) && part.take(&number) && within(number, -1, LAST_NUMBER)
               && number - ORDERS_MOST <= next_order && !part.left;
    case PART_STATE:
        return part.take(&number)
               && (number == STATE_WAITS && !part.left || number == STATE_PAUSE && part.left == 1);
    case PART_AGAIN:
        return part.left % 4 == 0;
    }
    return false;
}

// The part of a file: whose transfer it is, how many parts before it and with it
bool file_is_good(const Bytes &part) { return part.left >= 12; }

bool is_host(DWORD player)
{
    DWORD flags = 0;
    return network_player_flags(player, &flags) == 0 && flags & NETWORK_HOST;
}

// Which it is, or -1
int machine_of(DWORD player)
{
    for (int i = 0; i < g_session_players.count; i++)
        if (g_session_players.elements[i].number == player)
            return g_session_players.elements[i].machine_number;
    return -1;
}

// Whether this machine listens to the sender now. If it doesn't that's no
// mistake: what was sent before a takeover may come after it
bool is_heard(int code, int state, DWORD from)
{
    if (code == PART_FILE)
        return true;
    if (!(g_turn_flags & TURNS_RUNNING))
        return false;                   // the start throws away what came before it
    if (g_turn_flags & TURNS_FOLLOWS)
        // Only to the one that decides; the session's host may take over. The
        // original believes whoever says so, and once it's stopped whoever
        // says anything
        return state == STATE_NEW ? is_host(from) : from == g_deciding_player;
    int machine = machine_of(from);
    if (machine < 0 || machine >= 16)
        return false;
    // While this one takes over, each tells once what it has, and nothing else
    bool is_awaited = g_turn_flags & TURNS_NEW && g_next_order_numbers[machine] == INT_MIN;
    return is_awaited == (state == STATE_HAS);
}

bool part_is_good(int code, const Bytes &part, int next_order)
{
    if (code == PART_FILE)
        return file_is_good(part);
    if (g_turn_flags & TURNS_FOLLOWS)
        return part_for_follower(code, part);
    return part_for_decider(code, part, next_order);
}

bool is_good(int code, int state, Bytes all, DWORD from)
{
    if (state == STATE_HAS) {
        all.skip(4);
        return has_is_good(all);
    }
    // (a part of a file is heard from whoever is in the session, with a number of the game or without)
    int machine = machine_of(from);
    int next_order = g_turn_flags & TURNS_FOLLOWS || machine < 0 || machine >= 16 ? 0 : g_next_order_numbers[machine];
    if (code != PART_SEVERAL)
        return part_is_good(code, all, next_order);
    while (all.left) {
        Bytes part(0, 0);
        if (!all.take_sized(8, &part) || !part.take(&code) || !part_is_good(code, part, next_order))
            return false;
    }
    return true;
}

}

bool moon_turn_message_is_good(const BYTE *message, DWORD size, DWORD from)
{
    int length, code = 0, state = 0;
    Bytes all(message, size > INT_MAX ? 0 : (int)size);
    bool has_head = all.take(&length) && length == (int)size && all.take(&code);
    if (has_head && code == PART_STATE && all.left >= 4)
        memcpy(&state, all.at, 4);
    if (has_head && !is_heard(code, state, from))
        return false;
    if (has_head && is_good(code, state, all, from))
        return true;
    moon_refused("a message of player %u's makes no sense: %u bytes, %d", from, size, code);
    return false;
}
