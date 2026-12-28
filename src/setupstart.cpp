// A session begun by its host, and its game started from the setup
// (src/gamesetup.h).
#include <windows.h>
#include <string.h>
#include "gamesetup.h"
#include "sessionstream.h"
#include "network.h"
#include "turns.h"
#include "../port/runtime/savedplay.h"

extern "C" DWORD g_turn_flags;          // bits: 0-3 what the machine is: 0xc the host's game, 0xd
                                        // a guest's
extern "C" PlayersArray g_session_players;  // the session's players
extern "C" ByteText g_player_name_bytes;  // the player's name, of bytes
extern "C" WideText g_player_name;            // and of UTF-16
extern "C" int g_deciding_player;       // the host's number
extern "C" WORD g_places_without_machine;  // the places without a machine, in bits
extern "C" void restart_object_numbers();  // the levels are of several machines
extern "C" void forget_objects_by_number();
extern "C" int start_game(const GameStart *settings);

// The random numbers, the same on every machine
extern "C" int g_second_random_state;
extern "C" int DAT_00775eb0;
extern "C" int g_land_random_state;
extern "C" int DAT_00775eb8;
extern "C" int DAT_00775ebc;
extern "C" int DAT_00775ec0;

// The machines' ticks and what they send each other for them: a run of globals
// (src/turnqueue.cpp has them one by one), cleared here together
struct NetworkTurnState {
    int last_message_time_low;
    int last_message_time_high;
    int ticks_to_next_message;
    int ticks_left_in_turn;
    int next_order_number;
    int turn_number;
    int next_turn;
    int next_order_numbers[16];         // by place
    TurnOrdersArray orders_without_turn;  // the orders in no turn yet (g_sent_orders),
    TurnOrdersArray turns;               // and the turns (g_turns)
};

extern "C" NetworkTurnState g_last_message_time;

// The place of a player, by its number
static inline BYTE place_of(int player)
{
    for (int i = 0; i < g_session_players.count; i++)
        if (g_session_players.elements[i].number == player)
            return g_session_players.elements[i].player_flags;
    return 0xff;
}

// An empty one put after the players, for which the array grows (MFC's SetAtGrow)
static inline void add_player()
{
    int index = g_session_players.count;
    SessionPlayer player;
    SessionPlayer copy(player);
    if (index >= g_session_players.count)
        g_session_players.set_size(index + 1, -1, 1);
    g_session_players.elements[index].assign(copy);
}

// A text of bytes, let go of at the end
struct OwnName : public ByteText {
    inline OwnName() { init(); }
    inline ~OwnName() { release(); }
};

// The host's own player, the first of the session, and the empty game sent.
// Not the host's: nothing but its name read
extern "C" int make_host_player(int host)
{
    OwnName name;
    if (g_turn_flags & TURNS_LOBBY) {
        ByteText bytes;
        bytes.copy(&g_player_name_bytes);
        name.ref(&bytes);
        bytes.release();
    } else {
        ByteText bytes;
        WideText own;
        own.copy(&g_player_name);
        name.ref(own.to_bytes(&bytes));
        bytes.release();
        own.release();
    }
    if (host) {
        add_player();
        g_session_players.elements->name.ref(&name);
        g_session_players.elements->data_changed = 0;
        g_session_players.elements->number = g_own_player;
        SYSTEMTIME system;
        union {
            FILETIME file;
            __int64 value;
        } time;
        GetSystemTime(&system);
        SystemTimeToFileTime(&system, &time.file);
        g_session_players.elements->last_heard = time.value;
        g_session_players.elements->player_flags = 7;
        g_players_changed = 1;

        unsigned char *bytes = 0;
        int size = 0;
        MemoryStream stream(&bytes, &size, WRITE_BYTES);
        SessionGame game;
        game.write_settings(&stream);
        for (int i = 0; i < g_session_players.count; i++) {
            write_number(&stream, g_session_players.elements[i].number);
            write_text(&stream, g_session_players.elements[i].name.buffer->text);
        }
        write_number(&stream, 0);
        write_number(&stream, 0);
        if (!stream.own_finish())
            return 0;
        if (bytes) {
            if (!send_to_others(bytes, size))
                return 0;
            deallocate(bytes);
        }
    }
    return 1;
}

extern "C" int start_network_game(GameStart *start, int host)
{
    restart_object_numbers();
    forget_objects_by_number();
    g_random_state = 1;
    g_second_random_state = 1;
    DAT_00775eb0 = 1;
    g_land_random_state = 1;
    DAT_00775eb8 = 1;
    DAT_00775ebc = 1;
    DAT_00775ec0 = 1;
    int i;
    for (i = 0; i < 15; i++) {
        int kind = start->place_values[i] & 0x1f;
        if (kind != 0x10 && kind != 0x11)
            g_session_players.elements[kind].player_flags = (BYTE)i;
    }
    g_places_without_machine = 0;
    for (i = 0; i < g_session_players.count; i++) {
        int attempt;
        for (attempt = 1; attempt <= 4; attempt++) {
            DWORD flags = 0;
            if (network_player_flags(g_session_players.elements[i].number, &flags) == 0) {
                g_places_without_machine |= 1 << g_session_players.elements[i].player_flags;
                if (flags == NETWORK_HOST)
                    g_deciding_player = g_session_players.elements[i].number;
                break;
            }
        }
        if (attempt > 4) {
            g_places_without_machine |= 1 << g_session_players.elements[i].player_flags;
            if (i == 0)
                g_deciding_player = g_session_players.elements[0].number;
        }
    }
    g_places_without_machine = ~g_places_without_machine;
    g_turn_flags = (g_turn_flags & ~0xf) | (host ? 0xc : 0xd) | 0x200;
    g_last_message_time.ticks_to_next_message = 0;
    memset(&g_last_message_time.next_order_number, 0, 19 * sizeof(int));
    g_last_message_time.last_message_time_low = 0;
    g_last_message_time.last_message_time_high = 0;
    g_last_message_time.next_turn = 1;
    g_last_message_time.turn_number = 1;
    g_last_message_time.next_order_number = 1;
    g_last_message_time.ticks_left_in_turn = 2;
    if (host) {
        for (i = 0; i < 16; i++)
            g_last_message_time.next_order_numbers[i] = 1;
    } else {
        g_last_message_time.next_order_numbers[0] = 1;
    }
    g_last_message_time.orders_without_turn.set_size(0, -1, 1);
    g_last_message_time.turns.set_size(0, -1, 1);
    TurnOrders first;
    first.turn = 0;
    first.size = 0;
    first.bytes = 0;
    first.machine = 0;
    first.reached = (WORD)(1 << place_of(g_own_player)) | g_places_without_machine;
    int index = g_last_message_time.turns.count;
    array_set_size(&g_last_message_time.turns, index + 1);
    g_last_message_time.turns.elements[index] = first;
    if (moon_goes_on_with())
        moon_start_saved_game(start);
    else
        start_game(start);
    moon_note_start(start);
    return 1;
}
