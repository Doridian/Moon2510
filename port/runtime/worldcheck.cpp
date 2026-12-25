// The sums of the machines' worlds sent and compared (worldsum.h).
#include <string.h>
#include "received_bytes.h"
#include "pacelog.h"
#include "worldsum.h"
#include "../../src/turnflags.h"
#include "../../src/turnlink.h"
#include "../../src/turnparts.h"
#include "../../src/turns.h"

extern "C" int g_turn_flags;
extern "C" DWORD g_own_player;
extern "C" DWORD g_deciding_player;
extern "C" SessionMachineArray g_session_players;

// (the turns' test plays several machines in one program: tools/turns_check.py)
#ifndef KEPT
#define KEPT
#endif

namespace {

enum { TURNS_BETWEEN = 8, PLACES = 32, MACHINES = 16 };
const DWORD NEED_NOT_ARRIVE = 0x600;    // the transport's, as send_to_player has it: the next sums tell the same

struct SumsAtTurn {
    int turn;                           // 0: none
    WorldSums sums;
};

// The last ones of this machine and of the others, each at its turn's place:
// whoever is ahead waits there for the other
KEPT SumsAtTurn g_own_sums[PLACES];
KEPT SumsAtTurn g_other_sums[MACHINES][PLACES];
KEPT bool g_is_told[MACHINES];          // that its world isn't this one's
KEPT int g_last_turn;

int place_of(int turn) { return turn / TURNS_BETWEEN % PLACES; }

void send_sums(const SumsAtTurn &own, DWORD to)
{
    BYTE message[8 + sizeof own];
    int size = sizeof message, code = PART_SUMS;
    memcpy(message, &size, 4);
    memcpy(message + 4, &code, 4);
    memcpy(message + 8, &own, sizeof own);
    g_turn_transport->SendEx(g_own_player, to, NEED_NOT_ARRIVE, message, size, 0, 0, 0, 0);
}

void compare_with(int index)
{
    int machine = g_session_players.elements[index].machine_number;
    if (machine >= MACHINES || g_is_told[machine])
        return;
    for (int i = 0; i < PLACES; i++) {
        const SumsAtTurn &own = g_own_sums[i], &other = g_other_sums[machine][i];
        if (!own.turn || own.turn != other.turn || !memcmp(&own.sums, &other.sums, sizeof own.sums))
            continue;
        g_is_told[machine] = true;
        moon_tell_worlds_differ(index, own.turn, own.sums, other.sums);
        if (!(g_turn_flags & TURNS_FOLLOWS))
            send_sums(own, g_session_players.elements[index].number);
        return;
    }
}

}

void moon_turn_carried_out(int turn)
{
    if (turn < g_last_turn) {           // another game
        memset(g_own_sums, 0, sizeof g_own_sums);
        memset(g_other_sums, 0, sizeof g_other_sums);
        memset(g_is_told, 0, sizeof g_is_told);
    }
    bool is_next = turn != g_last_turn;
    g_last_turn = turn;
    if (is_next)
        moon_pace_turn();
    if (!(g_turn_flags & TURNS_NETWORK) || g_session_players.count < 2 || !is_next || turn % TURNS_BETWEEN)
        return;
    SumsAtTurn &own = g_own_sums[place_of(turn)];
    own.turn = turn;
    moon_sum_world(&own.sums);
    if (g_turn_flags & TURNS_FOLLOWS) {
        send_sums(own, g_deciding_player);
        return;
    }
    for (int i = 0; i < g_session_players.count; i++)
        if (g_session_players.elements[i].number != g_own_player)
            compare_with(i);
}

bool moon_take_world_sums(const BYTE *message, DWORD size, DWORD from)
{
    int length, code;
    SumsAtTurn sums;
    Bytes all(message, (int)size);
    if (size > sizeof sums + 8 || !all.take(&length) || !all.take(&code) || code != PART_SUMS)
        return false;
    bool follows = g_turn_flags & TURNS_FOLLOWS;
    if (!all.take_whole(&sums) || all.left || sums.turn <= 0 || follows && from != g_deciding_player)
        return true;                    // for nobody: sent before a takeover, or made up
    for (int i = 0; i < g_session_players.count; i++) {
        if (g_session_players.elements[i].number == from && g_session_players.elements[i].machine_number < MACHINES) {
            g_other_sums[g_session_players.elements[i].machine_number][place_of(sums.turn)] = sums;
            if (follows)
                compare_with(i);
        }
    }
    return true;
}
