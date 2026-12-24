// The thread that receives a network game's messages and sends the turns'
// (src/turnqueue.cpp makes them), and what the players say to each other.
#include <windows.h>
#include <string.h>
#include "turns.h"
#include "state.h"
#include "game.h"
#include "player.h"
#include "turnlink.h"

extern "C" int g_turn_flags;            // the game running (TURNS_*)
extern "C" DWORD g_own_player;          // this machine
extern "C" DWORD DAT_00a3ea18;          // the one that decides
extern "C" WORD DAT_00a3ea1c;           // a bit for each that isn't there
extern "C" Class_0068fbf0 g_session_players; // all of them
extern "C" HANDLE DAT_00a3e9b4;         // held while the turns are looked at
extern "C" HANDLE DAT_00a3e8d8;         // and the lines
extern "C" WideTextArray DAT_00a3e8e0;
extern "C" HANDLE DAT_00a3e9ac;         // set to end the thread
extern "C" HANDLE DAT_00a3e9a8;         // and to wake it
extern "C" unsigned __int64 DAT_00a3e7b8;   // when it began
extern "C" unsigned __int64 game_clock();
extern "C" int DAT_00a3e9d4;            // a turn's length in ticks
extern "C" int DAT_00a3e840;            // the ticks until the next message
extern "C" int DAT_00a3e9d0;            // and at first
extern "C" int DAT_00a3e79c;            // how many may wait to go before one that needn't arrive isn't sent
extern "C" DWORD DAT_00a3e7ac;          // how long one that needn't arrive may wait to go
extern "C" unsigned __int64 DAT_00a3e828;   // the others were last heard of
extern "C" unsigned __int64 DAT_00a3e830;   // a message that must arrive was last sent
extern "C" unsigned __int64 DAT_00a3e838;   // any message was last sent
extern "C" unsigned __int64 DAT_00a3e9c8;   // the most between any two
// What to do, by whether this machine decides (src/turnqueue.cpp)
extern "C" int (__stdcall *DAT_00a3e90c)(BYTE machine);
extern "C" int (__stdcall *DAT_00a3e91c)(BYTE **message, int *size, int *room);
extern "C" int (__stdcall *DAT_00a3e920)(const BYTE *message, int size, DWORD from);
extern "C" int (__stdcall *DAT_00a3e924)(const BYTE *message, int size);
extern "C" int __stdcall FUN_00697c20();
extern "C" void __stdcall send_to_player(DWORD to, BYTE *message, int size, int sure);

static __forceinline bool is_set(HANDLE event) { return WaitForSingleObject(event, 0) == WAIT_OBJECT_0; }

extern "C" DWORD __stdcall FUN_00697fd0(LPVOID)
{
    BYTE *message = 0;
    DWORD room = 0;
    DWORD size, from, to;
    DAT_00a3e9b4 = CreateSemaphoreA(0, 1, 1, 0);
    DAT_00a3e8d8 = CreateSemaphoreA(0, 1, 1, 0);
    HANDLE events[2];
    events[0] = DAT_00a3e9a8;
    events[1] = DAT_00a3e9ac;
    DAT_00a3e7b8 = game_clock();
    DAT_00a3e830 = time_now();
    for (;;) {
        DWORD woken = WaitForMultipleObjects(2, events, 0,
                                             (unsigned)(DAT_00a3e9d4 * 1000) / g_ticks_a_second);
        if (woken != WAIT_OBJECT_0 && woken != WAIT_TIMEOUT && woken != WAIT_FAILED
            || is_set(DAT_00a3e9ac))
            break;
        if (woken == WAIT_TIMEOUT
            && (is_set(DAT_00759f24.field_0) || !(g_turn_flags & TURNS_RUNNING)))
            continue;
        message = 0;
        room = 0;
        WaitForSingleObject(DAT_00a3e9b4, INFINITE);
        LONG result;
        do {
            for (;;) {
                size = room;
                result = DAT_00a3ea00->Receive(&from, &to, 1, message, &size);
                if (result != TRANSPORT_TOO_SMALL)
                    break;
                if (message)
                    deallocate(message);
                room = size;
                message = (BYTE *)allocate_cleared(size);
            }
            if (result >= 0) {
                if (g_turn_flags & TURNS_FOLLOWS && !is_set(DAT_00759f24.field_0))
                    DAT_00a3e828 = time_now();
                if (from == 0)
                    DAT_00a3e924(message, size);
                else
                    DAT_00a3e920(message + 4, *(int *)message - 4, from);
                if (is_set(DAT_00a3e9ac))
                    break;
            }
        } while (result != TRANSPORT_NO_MESSAGES);
        if (g_turn_flags & TURNS_NETWORK && !(g_turn_flags & TURNS_RUNNING))
            FUN_00697c20();
        if (g_turn_flags & TURNS_RUNNING && !(g_turn_flags & TURNS_STOPPED)
            && !is_set(DAT_00a3e9ac)
            && (DAT_00a3e840 <= 0 || time_now() - DAT_00a3e838 >= DAT_00a3e9c8)) {
            int nobody = 1;
            if (g_turn_flags & (TURNS_FOLLOWS | TURNS_WAITING)
                && (!(g_turn_flags & TURNS_FOLLOWS)
                    || !(g_turn_flags & TURNS_PAUSED) && !is_set(DAT_00759f24.field_0)))
                nobody = DAT_00a3e90c(0xff);
            if (nobody) {
                size = 8;
                int sure = DAT_00a3e91c(&message, (int *)&size, (int *)&room);
                send_to_player(g_turn_flags & TURNS_FOLLOWS ? DAT_00a3ea18 : 0, message, size, sure);
            }
        } else if (g_turn_flags & TURNS_STOPPED) {
            DAT_00a3e90c(0xff);
        }
        ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
        if (message)
            deallocate(message);
        message = 0;
        room = 0;
    }
    if (message)
        deallocate(message);
    message = 0;
    room = 0;
    HANDLE closed = DAT_00a3e8d8;
    if (closed) {
        DAT_00a3e8d8 = 0;
        CloseHandle(closed);
    }
    closed = DAT_00a3e9b4;
    if (closed) {
        DAT_00a3e9b4 = 0;
        CloseHandle(closed);
    }
    return 0;
}

// A message sent, room for eight bytes before its parts: they tell that there
// are several. One that needn't arrive isn't while many wait
extern "C" void __stdcall send_to_player(DWORD to, BYTE *message, int size, int sure)
{
    if (size == 8)
        return;
    int length = size - 8;
    if (((int *)message)[2] == length) {
        message += 8;
    } else {
        ((int *)message)[0] = size;
        ((int *)message)[1] = -1;
        length = size;
    }
    int waiting;
    DAT_00a3ea00->GetMessageQueue(g_own_player, to, 1, &waiting, 0);
    if (waiting >= DAT_00a3e79c && !sure)
        return;
    if (sure)
        DAT_00a3e830 = time_now();
    DAT_00a3e840 = DAT_00a3e9d0;
    DAT_00a3e838 = time_now();
    DAT_00a3ea00->SendEx(g_own_player, to, sure ? 0x601 : 0x600, message, length, 0,
                         sure ? 0 : DAT_00a3e7ac, 0, 0);
}

// --- what's said -----------------------------------------------------------

// A line sent to players, a bit for each, and shown here, as it is or as
// another; whether it went
extern "C" int __stdcall FUN_00698450(const WCHAR *line, const WCHAR *shown, WORD players)
{
    int good = 1;
    ChatText chat;
    memset(&chat, 0, sizeof chat);
    chat.size = sizeof chat;
    chat.text = line;
    if ((WORD)(DAT_00a3ea1c | players) == 0xffff) {
        good = DAT_00a3ea00->SendChatMessage(g_own_player, 0, 0, &chat) == 0;
    } else {
        for (int i = 0; i < g_session_players.count; i++)
            if (1 << g_session_players.elements[i].field_18 & players)
                good &= DAT_00a3ea00->SendChatMessage(g_own_player, g_session_players.elements[i].field_0,
                                                      0, &chat) == 0;
    }
    if (!shown)
        shown = line;
    WaitForSingleObject(DAT_00a3e8d8, INFINITE);
    int index = DAT_00a3e8e0.count;
    if (index >= DAT_00a3e8e0.count)
        DAT_00a3e8e0.set_size(index + 1, -1, 1);
    DAT_00a3e8e0.elements[index].assign(shown);
    ReleaseSemaphore(DAT_00a3e8d8, 1, 0);
    return good;
}

extern "C" ByteText *__stdcall coded_text(ByteText *out, const char *text, unsigned what);
extern "C" WideText *__stdcall LS_006b0230(WideText *out, const WCHAR *text, unsigned what);
extern "C" void __cdecl format_wide(WideText *out, const WCHAR *format, ...);
extern "C" ByteText DAT_00789da8;           // the player's name: the lobby's, of bytes
extern "C" WideText DAT_00789db4;           // and the game's
extern "C" const DWORD LSDAT_00771068[16];  // the colours the players are named in
extern "C" const WCHAR LSDAT_00772c78[];    // the formats: a name and what it says,
extern "C" const WCHAR DAT_00753af0[];      // and the same with the name in a colour

static __forceinline BYTE own_number()
{
    for (int i = 0; i < g_session_players.count; i++)
        if (g_session_players.elements[i].field_0 == g_own_player)
            return g_session_players.elements[i].field_18;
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
        bytes.copy(&DAT_00789da8);
        name.ref(coded_text(&coded, bytes.buffer->text, 2)->to_wide(&wide));
    } else {
        own_name.copy(&DAT_00789db4);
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
        format_wide(&made, DAT_00753af0, LSDAT_00771068[colour], name.buffer->text,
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
extern "C" int DAT_00a3e848;                // the next order's number,
extern "C" int DAT_00a3e84c;                // the number of the turn being carried out
extern "C" int DAT_00a3e850;                // and the next to carry out
extern "C" int DAT_00a3e854[16];            // the next order's of each machine
extern "C" Class_0064d910 g_sent_orders;    // the orders in no turn yet
extern "C" Class_0064d910 g_turns;          // the turns
extern "C" const char DAT_00753b38[];       // the lines' formats: the numbers,
extern "C" const char DAT_00753b28[];       // the turns,
extern "C" const char DAT_00753b1c[];       // the orders
extern "C" const char DAT_00753b14[];       // and one that's missing

extern "C" int __stdcall FUN_0069f440(int on)
{
    print_console_at(0, 5, DAT_00753b38, DAT_00a3e848, DAT_00a3e84c, DAT_00a3e850, DAT_00a3e854[0],
                     DAT_00a3e854[1], DAT_00a3e854[2], DAT_00a3e854[3], DAT_00a3e854[4]);
    if (on == 1) {
        print_console_at(0, 6, DAT_00753b28, g_turns.count,
                         g_turns.count ? g_turns.elements[0].field_0 : -1);
        print_console_at(0, 7, DAT_00753b1c, g_sent_orders.count);
        for (int machine = 0; machine < 16; machine++) {
            int number = DAT_00a3e854[machine];
            int column = 0;
            for (int i = 0; i < g_sent_orders.count; i++) {
                if (g_sent_orders.elements[i].field_8 == machine) {
                    for (; number < g_sent_orders.elements[i].field_0; number++) {
                        print_console_at(column * 7, machine + 7, DAT_00753b14, number);
                        column++;
                    }
                    number = g_sent_orders.elements[i].field_0 + 1;
                }
            }
        }
    }
    return 1;
}
