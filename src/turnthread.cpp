// The thread that receives a network game's messages and sends the turns'
// (src/turnqueue.cpp makes and reads them), and what the players say to each
// other. The console's Network.Info, which shows the queue, is here too.
#include <windows.h>
#include <string.h>
#include "turns.h"
#include "state.h"
#include "game.h"
#include "player.h"
#include "turnlink.h"
#include "turnparts.h"
#ifdef PORT
#include "../port/runtime/received.h"
#include "../port/runtime/worldsum.h"
#endif

extern "C" int g_turn_flags;            // TURNS_* (src/turnflags.h)
extern "C" DWORD g_own_player;          // DirectPlay's number of this machine,
extern "C" DWORD g_deciding_player;     // and of the one that decides
extern "C" WORD g_places_without_machine;  // a bit for each number no machine has
extern "C" Class_0068fbf0 g_session_players;
extern "C" HANDLE g_turns_mutex;        // held while the turns are looked at
extern "C" HANDLE g_lines_mutex;        // and the lines
extern "C" WideTextArray g_others_lines;
extern "C" HANDLE g_sender_end_event;   // set to end the thread
extern "C" HANDLE DAT_00a3e9a8;         // and to wake it
extern "C" unsigned __int64 DAT_00a3e7b8;   // when it began: nothing reads it
extern "C" unsigned __int64 game_clock();
extern "C" int g_ticks_a_turn;          // a turn's length in ticks
extern "C" int g_ticks_to_next_message;  // the ticks until the next message
extern "C" int g_ticks_between_messages;  // and at first
extern "C" int DAT_00a3e79c;            // how many may wait to go before one that needn't arrive isn't sent
extern "C" DWORD DAT_00a3e7ac;          // how long such a one may wait to go, in ms
extern "C" unsigned __int64 g_others_heard_at;  // the others were last heard of
extern "C" unsigned __int64 DAT_00a3e830;   // a message that must arrive was last sent
extern "C" unsigned __int64 g_last_message_time;  // any message was last sent
extern "C" unsigned __int64 DAT_00a3e9c8;   // the most between any two
// What to do, by whether this machine decides (src/turnqueue.cpp has both of
// each). The first puts out who has been silent for too long (0xff), or a machine
// that's gone; where another machine decides it only looks whether that's there
extern "C" int (__stdcall *DAT_00a3e90c)(BYTE machine);
// The next message written; whether it must arrive
extern "C" int (__stdcall *DAT_00a3e91c)(BYTE **message, int *size, int *room);
// One that came read: another machine's, and DirectPlay's own
extern "C" int (__stdcall *DAT_00a3e920)(const BYTE *message, int size, DWORD from);
extern "C" int (__stdcall *DAT_00a3e924)(const BYTE *message, int size);
extern "C" int __stdcall FUN_00697c20();    // src/transfers.cpp
extern "C" void __stdcall send_to_player(DWORD to, BYTE *message, int size, int sure);

static __forceinline bool is_set(HANDLE event) { return WaitForSingleObject(event, 0) == WAIT_OBJECT_0; }

// The thread. Each time it's woken, or a turn's time has passed, it takes all the
// messages there are, looks whether somebody has been waited for too long, and
// sends this machine's next message if it's time. It holds g_turns_mutex
// meanwhile, and ends as g_sender_end_event is set. While the game isn't paused
// the ticks send (src/turns.cpp): then it only acts when it's woken
extern "C" DWORD __stdcall FUN_00697fd0(LPVOID)
{
    BYTE *message = 0;
    DWORD room = 0;
    DWORD size, from, to;
    g_turns_mutex = CreateSemaphoreA(0, 1, 1, 0);
    g_lines_mutex = CreateSemaphoreA(0, 1, 1, 0);
    HANDLE events[2];
    events[0] = DAT_00a3e9a8;
    events[1] = g_sender_end_event;
    DAT_00a3e7b8 = game_clock();
    DAT_00a3e830 = time_now();
    for (;;) {
        DWORD woken = WaitForMultipleObjects(2, events, 0,
                                             (unsigned)(g_ticks_a_turn * 1000) / g_ticks_a_second);
        if (woken != WAIT_OBJECT_0 && woken != WAIT_TIMEOUT && woken != WAIT_FAILED
            || is_set(g_sender_end_event))
            break;
        if (woken == WAIT_TIMEOUT
            && (is_set(g_not_paused_event.handle) || !(g_turn_flags & TURNS_RUNNING)))
            continue;
        message = 0;
        room = 0;
        WaitForSingleObject(g_turns_mutex, INFINITE);
        LONG result;
        do {
            for (;;) {
                size = room;
                result = g_turn_transport->Receive(&from, &to, 1, message, &size);
                if (result != TRANSPORT_TOO_SMALL)
                    break;
                if (message)
                    deallocate(message);
                room = size;
                message = (BYTE *)allocate_cleared(size);
            }
            if (result >= 0) {
                if (g_turn_flags & TURNS_FOLLOWS && !is_set(g_not_paused_event.handle))
                    g_others_heard_at = time_now();
                if (from == 0)
                    DAT_00a3e924(message, size);
#ifdef PORT                                 // mend: checked
                // The original believes what's in a message, whoever sent it
                else if (moon_take_world_sums(message, size, from) || !moon_turn_message_is_good(message, size, from))
                    ;
#endif
                else
                    DAT_00a3e920(message + 4, *(int *)message - 4, from);
                if (is_set(g_sender_end_event))
                    break;
            }
        } while (result != TRANSPORT_NO_MESSAGES);
        if (g_turn_flags & TURNS_NETWORK && !(g_turn_flags & TURNS_RUNNING))
            FUN_00697c20();
        if (g_turn_flags & TURNS_RUNNING && !(g_turn_flags & TURNS_STOPPED)
            && !is_set(g_sender_end_event)
            && (g_ticks_to_next_message <= 0 || time_now() - g_last_message_time >= DAT_00a3e9c8)) {
            int nobody = 1;
            if (g_turn_flags & (TURNS_FOLLOWS | TURNS_WAITING)
                && (!(g_turn_flags & TURNS_FOLLOWS)
                    || !(g_turn_flags & TURNS_PAUSED) && !is_set(g_not_paused_event.handle)))
                nobody = DAT_00a3e90c(0xff);
            if (nobody) {
                size = 8;
                int sure = DAT_00a3e91c(&message, (int *)&size, (int *)&room);
                send_to_player(g_turn_flags & TURNS_FOLLOWS ? g_deciding_player : 0, message, size, sure);
            }
        } else if (g_turn_flags & TURNS_STOPPED) {
            DAT_00a3e90c(0xff);
        }
        ReleaseSemaphore(g_turns_mutex, 1, 0);
        if (message)
            deallocate(message);
        message = 0;
        room = 0;
    }
    if (message)
        deallocate(message);
    message = 0;
    room = 0;
    HANDLE closed = g_lines_mutex;
    if (closed) {
        g_lines_mutex = 0;
        CloseHandle(closed);
    }
    closed = g_turns_mutex;
    if (closed) {
        g_turns_mutex = 0;
        CloseHandle(closed);
    }
    return 0;
}

// A message sent, which has room for eight bytes before its parts. If there are
// several they say so; a single one is sent without them. One that needn't
// arrive isn't sent while many wait
extern "C" void __stdcall send_to_player(DWORD to, BYTE *message, int size, int sure)
{
    if (size == 8)
        return;
    int length = size - 8;
    if (((int *)message)[2] == length) {
        message += 8;
    } else {
        ((int *)message)[0] = size;
        ((int *)message)[1] = PART_SEVERAL;
        length = size;
    }
    int waiting;
    g_turn_transport->GetMessageQueue(g_own_player, to, 1, &waiting, 0);
    if (waiting >= DAT_00a3e79c && !sure)
        return;
    if (sure)
        DAT_00a3e830 = time_now();
    g_ticks_to_next_message = g_ticks_between_messages;
    g_last_message_time = time_now();
    g_turn_transport->SendEx(g_own_player, to, sure ? 0x601 : 0x600, message, length, 0,
                             sure ? 0 : DAT_00a3e7ac, 0, 0);
}

// --- what's said -----------------------------------------------------------

// A line sent to players, a bit for each, and put with those shown here: as it is,
// or as shown says. Whether it went
extern "C" int __stdcall send_line_to_players(const WCHAR *line, const WCHAR *shown, WORD players)
{
    int good = 1;
    ChatText chat;
    memset(&chat, 0, sizeof chat);
    chat.size = sizeof chat;
    chat.text = line;
    if ((WORD)(g_places_without_machine | players) == 0xffff) {
        good = g_turn_transport->SendChatMessage(g_own_player, 0, 0, &chat) == 0;
    } else {
        for (int i = 0; i < g_session_players.count; i++)
            if (1 << g_session_players.elements[i].machine_number & players)
                good &= g_turn_transport->SendChatMessage(g_own_player, g_session_players.elements[i].field_0,
                                                          0, &chat) == 0;
    }
    if (!shown)
        shown = line;
    WaitForSingleObject(g_lines_mutex, INFINITE);
    int index = g_others_lines.count;
    if (index >= g_others_lines.count)
        g_others_lines.set_size(index + 1, -1, 1);
    g_others_lines.elements[index].assign(shown);
    ReleaseSemaphore(g_lines_mutex, 1, 0);
    return good;
}

extern "C" ByteText *__stdcall coded_text(ByteText *out, const char *text, unsigned what);
extern "C" WideText *__stdcall LS_006b0230(WideText *out, const WCHAR *text, unsigned what);
extern "C" void __cdecl format_wide(WideText *out, const WCHAR *format, ...);
extern "C" ByteText g_player_name_bytes;    // the player's name: the lobby's, of bytes
extern "C" WideText g_default_computer_name;  // and the game's
extern "C" const DWORD g_player_name_colours[16];  // the colours the players are named in
extern "C" const WCHAR LSDAT_00772c78[];    // the formats: a name and what it says,
extern "C" const WCHAR DAT_00753af0[];      // and the same with the name in a colour

static __forceinline BYTE own_number()
{
    for (int i = 0; i < g_session_players.count; i++)
        if (g_session_players.elements[i].field_0 == g_own_player)
            return g_session_players.elements[i].machine_number;
    return 0xff;
}

// What this player says with the name before it, for the others or, in the
// player's colour, for here
extern "C" WideText *__stdcall FUN_006985e0(WideText *out, const WCHAR *text, int own)
{
    WideText made, name, line, wide, own_name;
    ByteText bytes, coded;
    made.init();
    name.init();
    line.init();
    own_name.buffer = 0;
    if (g_turn_flags & TURNS_LOBBY) {
        bytes.copy(&g_player_name_bytes);
        name.ref(coded_text(&coded, bytes.buffer->text, 2)->to_wide(&wide));
    } else {
        own_name.copy(&g_default_computer_name);
        own_name.to_bytes(&bytes);
        name.ref(coded_text(&coded, bytes.buffer->text, 2)->to_wide(&wide));
    }
    wide.destroy();
    coded.destroy();
    bytes.destroy();
    own_name.destroy();
    line.ref(LS_006b0230(&wide, text, 2));
    wide.destroy();
    if (!own) {
        format_wide(&made, LSDAT_00772c78, name.buffer->text, line.buffer->text);
    } else {
        int colour = g_players[own_number()] ? g_players[own_number()]->colour : own_number();
        format_wide(&made, DAT_00753af0, g_player_name_colours[colour], name.buffer->text,
                    line.buffer->text);
    }
    out->buffer = made.buffer;
    out->buffer->references++;
    line.release();
    name.release();
    made.release();
    return out;
}

// --- the queue shown (the console's Network.Info) --------------------------

extern "C" void print_console_at(int column, int row, const char *format, ...);
extern "C" int g_next_order_number;         // the next order's number,
extern "C" int g_turn_number;               // the number of the turn being carried out
extern "C" int g_next_turn;                 // and the next to carry out
extern "C" int g_next_order_numbers[16];    // the next order's of each machine
extern "C" TurnOrdersArray g_orders_without_turn;  // the orders in no turn yet
extern "C" TurnOrdersArray g_turns;          // the turns
extern "C" const char DAT_00753b38[];       // the lines' formats: the numbers,
extern "C" const char DAT_00753b28[];       // the turns,
extern "C" const char DAT_00753b1c[];       // the orders
extern "C" const char DAT_00753b14[];       // and one that's missing

// kind 1 shows the turns there are and the orders in none yet too: of each machine
// the numbers that are missing between those that have come
extern "C" int __stdcall FUN_0069f440(int kind)
{
    print_console_at(0, 5, DAT_00753b38, g_next_order_number, g_turn_number, g_next_turn,
                     g_next_order_numbers[0],
                     g_next_order_numbers[1], g_next_order_numbers[2], g_next_order_numbers[3],
                     g_next_order_numbers[4]);
    if (kind == 1) {
        print_console_at(0, 6, DAT_00753b28, g_turns.count,
                         g_turns.count ? g_turns.elements[0].turn : -1);
        print_console_at(0, 7, DAT_00753b1c, g_orders_without_turn.count);
        for (int machine = 0; machine < 16; machine++) {
            int number = g_next_order_numbers[machine];
            int column = 0;
            for (int i = 0; i < g_orders_without_turn.count; i++) {
                if (g_orders_without_turn.elements[i].machine == machine) {
                    for (; number < g_orders_without_turn.elements[i].turn; number++) {
                        print_console_at(column * 7, machine + 7, DAT_00753b14, number);
                        column++;
                    }
                    number = g_orders_without_turn.elements[i].turn + 1;
                }
            }
        }
    }
    return 1;
}
