// The turns' messages (port/runtime/turncheck.cpp) by the hundred thousand, in every
// state a machine can be in: good ones, which have to be let through, the same with
// things changed, and noise. Those only have to be looked at without harm: each is in a
// block of its own size, for the sanitizers (tools/setup_check.py; docs/NETPLAY.md,
// "What's checked"). Whole games are tools/turns_check.py's.
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <windows.h>
#undef min
#undef max
#include "../turns/random.h"
#include "../../runtime/received.h"
#include "../../runtime/savedplay.h"
#include "../../../src/network.h"
#include "../../../src/turnflags.h"
#include "../../../src/turnlink.h"
#include "../../../src/turnparts.h"
#include "../../../src/turns.h"

typedef std::string Bytes;

enum { MACHINES = 16, FIRST_PLAYER = 100 };

extern "C" {
int g_turn_flags;
DWORD g_deciding_player;
SessionMachineArray g_session_players;
int g_turn_number;
int g_next_order_numbers[MACHINES];
TurnTransport *g_turn_transport;
}
void moon_refused(const char *, ...) {}

static DWORD g_host;

#define SLOT(n) LONG slot_##n() override { return 0; }
class Transport : public TurnTransport {
public:
    LONG QueryInterface(const GUID &, void **) override { return 0; }
    DWORD AddRef() override { return 0; }
    DWORD Release() override { return 0; }
    SLOT(3) SLOT(4) SLOT(5) SLOT(6) SLOT(7) SLOT(8)
    LONG DestroyPlayer(DWORD) override { return 0; }
    SLOT(10) SLOT(11) SLOT(12) SLOT(13) SLOT(14) SLOT(15) SLOT(16) SLOT(17) SLOT(18) SLOT(19)
    LONG GetPlayerData(DWORD, BYTE *, DWORD *, DWORD) override { return 0; }
    SLOT(21) SLOT(22) SLOT(23) SLOT(24)
    LONG Receive(DWORD *, DWORD *, DWORD, BYTE *, DWORD *) override { return 0; }
    LONG Send(DWORD, DWORD, DWORD, const BYTE *, DWORD) override { return 0; }
    SLOT(27) SLOT(28) SLOT(29) SLOT(30) SLOT(31) SLOT(32) SLOT(33) SLOT(34) SLOT(35) SLOT(36) SLOT(37) SLOT(38) SLOT(39)
    LONG SendChatMessage(DWORD, DWORD, DWORD, ChatText *) override { return 0; }
    SLOT(41) SLOT(42) SLOT(43) SLOT(44) SLOT(45)
    LONG GetPlayerFlags(DWORD id, DWORD *flags) override
    {
        *flags = id == g_host ? NETWORK_HOST : 0;
        return 0;
    }
    SLOT(47) SLOT(48)
    LONG SendEx(DWORD, DWORD, DWORD, const BYTE *, DWORD, DWORD, DWORD, int *, int *) override { return 0; }
    LONG GetMessageQueue(DWORD, DWORD, DWORD, int *, DWORD *) override { return 0; }
    LONG CancelMessage(int, DWORD) override { return 0; }
};

static int below(Random &random, int count) { return (int)random.below((unsigned)count); }

// --- good ones --------------------------------------------------------------------

static Bytes number(int value) { return Bytes((const char *)&value, 4); }
static Bytes sized(const Bytes &bytes) { return number((int)bytes.size() + 4) + bytes; }

static Bytes noise(Random &random, int size)
{
    Bytes bytes;
    while (size--)
        bytes += (char)below(random, 256);
    return bytes;
}

// So many orders: a turn's, each with its number, or a player's own
static Bytes orders(Random &random, int count, bool numbered)
{
    Bytes all;
    while (count--) {
        Bytes order = noise(random, 1 + below(random, 20));
        if (!numbered && order[0] == ORDER_SAVE)        // (only the machine that decides gives it)
            order[0]++;
        all += sized((numbered ? number(below(random, 1000)) : Bytes()) + order);
    }
    return all;
}

// A part, its code before it
static Bytes good_part(Random &random, bool follows, int next_order)
{
    switch (below(random, 5)) {
    case 0:
        return number(PART_FILE) + noise(random, 12 + below(random, 40));
    case 1:
        return number(PART_AGAIN) + noise(random, 4 * below(random, 6) + follows);
    case 2:
        return number(PART_HAVE) + (follows ? number(g_turn_number - 1 - below(random, 9)) + noise(random, 1)
                                            : number(below(random, 99)) + number(next_order - below(random, 9)));
    case 3:
        if (follows)
            return number(PART_STATE) + number(random.one_of({STATE_WAITS, STATE_ALL}))
                   + number(g_turn_number + below(random, 9));
        return number(PART_STATE) + (below(random, 2) ? number(STATE_WAITS) : number(STATE_PAUSE) + noise(random, 1));
    }
    if (follows)
        return number(g_turn_number + below(random, 9)) + orders(random, 1 + below(random, 4), true);
    return number(next_order + below(random, 9)) + orders(random, 1 + below(random, 4), false);
}

static Bytes good_message(Random &random, bool follows, bool awaited, int next_order)
{
    if (awaited) {                      // what a machine has, for this one that decides from now on
        Bytes has = number(PART_STATE) + number(STATE_HAS);
        for (int count = below(random, 4); count > 0; count--)
            has += sized(number(g_turn_number + below(random, 9)) + orders(random, 1 + below(random, 3), true));
        return sized(has + sized(number(-1)) + number(below(random, 5000)) + orders(random, below(random, 3), false));
    }
    if (below(random, 3))
        return sized(good_part(random, follows, next_order));
    Bytes all = number(PART_SEVERAL);
    for (int count = below(random, 5); count > 0; count--)
        all += sized(good_part(random, follows, next_order));
    return sized(all);
}

// --- and others -------------------------------------------------------------------

static int odd_number(Random &random)
{
    return random.one_of({0, 1, -1, INT_MIN, INT_MAX, INT_MAX / 2, INT_MAX / 2 + 1, 0x4000, 0x4001, 3, 4, 7, 8, 9});
}

static Bytes changed(Bytes bytes, Random &random)
{
    for (int count = 1 + below(random, 3); count > 0 && bytes.size() >= 8; count--) {
        size_t at = below(random, (int)bytes.size() - 3);
        int value;
        switch (below(random, 5)) {
        case 0:
            bytes[at] = (char)below(random, 256);
            break;
        case 1:
            value = odd_number(random);
            memcpy(&bytes[at & ~3u], &value, 4);
            break;
        case 2:
            memcpy(&value, &bytes[at], 4);
            value = (int)((unsigned)value + (unsigned)below(random, 9) - 4);
            memcpy(&bytes[at], &value, 4);
            break;
        case 3:
            bytes.resize(at);
            break;
        case 4:
            bytes += noise(random, below(random, 10));
        }
    }
    if (bytes.size() >= 4 && below(random, 4)) {     // else its own size is wrong, which is seen at once
        int size = (int)bytes.size();
        memcpy(&bytes[0], &size, 4);
    }
    return bytes;
}

static bool is_let_through(const Bytes &bytes, DWORD from)
{
    BYTE *block = (BYTE *)malloc(bytes.size());
    memcpy(block, bytes.data(), bytes.size());
    bool good = moon_turn_message_is_good(block, (DWORD)bytes.size(), from);
    free(block);
    return good;
}

// The order to save: taken in a turn from the machine that decides, and from no other's orders
static int save_faults()
{
    const Bytes save(1, (char)ORDER_SAVE);
    const DWORD other = FIRST_PLAYER + 1;
    g_session_players.count = 2;
    g_next_order_numbers[1] = g_turn_number = 10;
    g_deciding_player = other;
    g_turn_flags = TURNS_NETWORK | TURNS_RUNNING | TURNS_FOLLOWS;
    const bool from_host = is_let_through(sized(number(g_turn_number) + sized(number(0) + save)), other);
    g_deciding_player = FIRST_PLAYER;
    g_turn_flags = TURNS_NETWORK | TURNS_RUNNING;
    const bool from_guest = is_let_through(sized(number(10) + sized(save)), other);
    const bool others = is_let_through(sized(number(10) + sized(Bytes(1, (char)(ORDER_SAVE + 1)))), other);
    if (!from_host || from_guest || !others)
        printf("the order to save: from the host %d, from a guest %d, another of a guest's %d\n", from_host, from_guest, others);
    return !from_host + from_guest + !others;
}

int main(int argc, char **argv)
{
    int first = argc > 2 ? atoi(argv[1]) : 0, runs = argc > 2 ? atoi(argv[2]) : 20000;
    static Transport transport;
    g_turn_transport = &transport;
    // (its entries by the block, as the sanitizers want them; none is ever given back)
    SessionMachine *machines = (SessionMachine *)calloc(MACHINES, sizeof(SessionMachine));
    g_session_players.elements = machines;
    for (int i = 0; i < MACHINES; i++) {
        machines[i].number = FIRST_PLAYER + i;
        machines[i].machine_number = (BYTE)i;
    }
    int bad = save_faults(), let = 0;
    for (int seed = first; seed < first + runs; seed++) {
        Random random(seed);
        bool follows = below(random, 2), takes_over = !follows && !below(random, 3);
        g_turn_flags = TURNS_NETWORK | TURNS_RUNNING | (follows ? TURNS_FOLLOWS : 0) | (takes_over ? TURNS_NEW : 0);
        g_turn_number = 10 + below(random, 30000);
        g_session_players.count = 1 + below(random, MACHINES);
        for (int i = 0; i < MACHINES; i++) {
            machines[i].number = FIRST_PLAYER + i;
            machines[i].machine_number = (BYTE)i;
            g_next_order_numbers[i] = 10 + below(random, 20000);
        }
        int sender = below(random, g_session_players.count);
        DWORD from = FIRST_PLAYER + sender;
        bool awaited = takes_over && below(random, 2);
        if (awaited)
            g_next_order_numbers[sender] = INT_MIN;
        g_deciding_player = follows ? from : FIRST_PLAYER + below(random, MACHINES);
        g_host = FIRST_PLAYER + below(random, MACHINES);
        Bytes message = good_message(random, follows, awaited, g_next_order_numbers[sender]);
        if (!is_let_through(message, from) && bad++ < 10)
            printf("%d: a good one refused\n", seed);
        for (int i = 0; i < 10; i++) {
            // From others too, from nobody in the session, and from one without a number of the game
            DWORD other = below(random, 3) ? from : FIRST_PLAYER + below(random, MACHINES + 4);
            machines[sender].machine_number = (BYTE)(below(random, 5) ? sender : below(random, 256));
            if (!below(random, 10))
                g_turn_flags ^= TURNS_RUNNING;
            let += is_let_through(below(random, 10) ? changed(message, random) : noise(random, 1 + below(random, 60)), other);
        }
        // A file's part from one that has no number yet
        machines[sender].machine_number = 0xff;
        g_turn_flags = TURNS_NETWORK;
        if (!is_let_through(sized(number(PART_FILE) + noise(random, 12)), from) && bad++ < 10)
            printf("%d: a file's part refused\n", seed);
    }
    printf("turns' messages: %d good ones and %d others, %d of these let through: %d faults\n", runs, runs * 10, let, bad);
    return bad != 0;
}
