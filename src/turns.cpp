// What the rest of the game asks of a network game's turns (src/turns.h):
// called in every kind of game, and doing next to nothing in most.
#include <windows.h>
#include <string.h>
#include "turns.h"
#include "setsize.h"
#include "names.h"
#include "state.h"
#include "game.h"
#ifdef PORT
#include "../port/runtime/worldsum.h"
extern "C" int g_turn_number;           // the next to carry out, of one that follows
extern "C" int g_next_turn;             // and of the one that decides
#endif

extern "C" int g_turn_flags;            // the game running (src/turns.h)

// The clock (src/clock.cpp) and its rate in kHz, 0 until it's measured
extern "C" int g_clock_rate;
extern "C" unsigned __int64 game_clock();
extern "C" int measure_clock_rate();

// The turns' length
extern "C" int g_ticks_a_turn;          // in ticks
extern "C" unsigned __int64 DAT_00a3e7b0;   // by the clock
extern "C" unsigned __int64 DAT_00a3e7b8;   // when it was last set
extern "C" unsigned __int64 DAT_00a3e818;   // a message's way, in tenths of microseconds
extern "C" int DAT_00a3e754;            // how many turns that takes
extern "C" int DAT_00a3e75c;            // and among how many it's divided
extern "C" int g_ticks_left_in_turn;    // the ticks left of this one
extern "C" int g_ticks_allowed_late;    // the ticks it may be late

// The machines
extern "C" Class_0068fbf0 g_session_players;
extern "C" DWORD g_own_player;          // this one
extern "C" DWORD g_deciding_player;     // the one that decides

// The orders and the turns
extern "C" TurnOrdersArray g_orders_without_turn;  // given, and in no turn yet
extern "C" TurnOrdersArray g_turns;          // the turns there are
extern "C" int g_next_order_number;     // the next order's number

// The threads
extern "C" HANDLE DAT_00a3e9a8;         // set to wake the one that sends
extern "C" HANDLE g_sender_end_event;   // and to end it
extern "C" HANDLE g_turns_mutex;        // held by who uses the turns
extern "C" HANDLE DAT_00a3e9b8;         // the thread that receives
extern "C" DWORD DAT_00a3e9bc;          // and its id
extern "C" int g_ticks_start_now;       // the tick's time is taken anew

// When, as FILETIMEs
extern "C" unsigned __int64 g_others_heard_at;  // the others were last heard of
extern "C" unsigned __int64 DAT_00a3e9a0;   // and at first
extern "C" unsigned __int64 g_last_message_time;  // this machine last sent any message
extern "C" __int64 DAT_00a3e770;        // how long an order may wait
extern "C" __int64 DAT_00a3e9c8;        // the least between two sendings
extern "C" int g_ticks_to_next_message;  // the ticks until the next

// The others' lines
extern "C" HANDLE g_lines_mutex;        // held by who uses them
extern "C" WideTextArray g_others_lines;
extern "C" WideText DAT_00a3e8c0;           // the text shown at the turn's end
extern "C" BYTE g_waited_player;        // the machine waited for, 16 for none
extern "C" BYTE DAT_00a3e820;           // and the one before

// What a turn does, by whether another machine decides
extern "C" int (__stdcall *DAT_00a3e910)();     // each tick
extern "C" int (__stdcall *DAT_00a3e914)();     // the next turn begun
extern "C" int (__stdcall *DAT_00a3e918)();     // this one's orders carried out
extern "C" int (__stdcall *DAT_00a3e91c)(BYTE **message, int *size, int *a);  // what to send

extern "C" void show_waiting_for();     // who is waited for shown
#ifdef PORT                                 // mend: waited
extern "C" void wait_for_others();
#endif
// Sent through DirectPlay: to (0 for all), and whether it must arrive
extern "C" void __stdcall send_to_player(DWORD to, BYTE *message, int size, int sure);
extern "C" int __stdcall FUN_0067d650(int a);
extern "C" int __stdcall FUN_00657b80(const WCHAR *text);

static __forceinline unsigned __int64 time_now()
{
    SYSTEMTIME time;
    unsigned __int64 now;
    GetSystemTime(&time);
    SystemTimeToFileTime(&time, (FILETIME *)&now);
    return now;
}

static __forceinline unsigned clock_rate()
{
    if (!g_clock_rate)
        measure_clock_rate();
    return g_clock_rate;
}

// The game's number of this machine, 0xff when it isn't there
static __forceinline void own_number(BYTE *number)
{
    for (int i = 0; i < g_session_players.count; i++) {
        if (g_session_players.elements[i].field_0 == g_own_player) {
            *number = g_session_players.elements[i].machine_number;
            return;
        }
    }
    *number = 0xff;
}

// The state is about to change to this one: a network game begun, or left
extern "C" void __stdcall state_changes(int state)
{
    WideTextArray lines;
    lines.construct_empty();
    g_others_heard_at = DAT_00a3e9a0 = time_now();
    if (state == 2) {
        lines.set_size(0, -1, 1);
        WaitForSingleObject(g_lines_mutex, INFINITE);
        for (int i = 0; i < g_others_lines.count; i++)
            lines.add(g_others_lines.elements[i].buffer->text);
        g_others_lines.set_size(0, -1, 1);
        ReleaseSemaphore(g_lines_mutex, 1, 0);
        g_waited_player = 16;
        DAT_00a3e820 = 0xff;
        show_waiting_for();
        if (g_interface && ~g_turn_flags & TURNS_FOLLOWS)
            g_interface->show_pause_if_paused(1);
    } else if (g_turn_flags & TURNS_NETWORK) {
        if (g_sender_end_event)
            SetEvent(g_sender_end_event);
        if (DAT_00a3e9b8) {
            DWORD thread = DAT_00a3e9bc;
            if (GetCurrentThreadId() != thread) {
                WaitForSingleObject(DAT_00a3e9b8, INFINITE);
                DAT_00a3e9b8 = 0;
                DAT_00a3e9bc = 0;
            }
        }
        FUN_0067d650(0);
    }
    lines.destruct();
}

// An order given here put with those to send
extern "C" int __stdcall FUN_00699610(BYTE *message, int size)
{
    int held = 0;
    if (DAT_00a3e9b8) {
        DWORD thread = DAT_00a3e9bc;
        if (GetCurrentThreadId() != thread) {
            held = 1;
            if (WaitForSingleObject(g_turns_mutex, INFINITE) != WAIT_OBJECT_0)
                return 0;
        }
    }
    if (g_turn_flags & TURNS_FOLLOWS) {
        TurnOrders order;
#ifdef PORT                                 // mend: numbers
        // Its number, to be sent, for as long as it's there. The original
        // gives it one as it's sent, and one to all of a message: a machine
        // that decides from then on counts them, and is off by the rest
        order.turn = -1 - g_next_order_number++;
#else
        order.turn = 0x80000000;
#endif
        order.size = size;
        order.bytes = (BYTE *)allocate_cleared(size);
        own_number(&order.machine);
        memcpy(order.bytes, message, size);
        g_orders_without_turn.add(order);
        if (g_last_message_time > time_now() + (DAT_00a3e770 - DAT_00a3e9c8))
            g_last_message_time = time_now() + (DAT_00a3e770 - DAT_00a3e9c8);
    } else {
        TurnOrders order;
        order.turn = g_next_order_number++;
        order.size = size;
        own_number(&order.machine);
        order.bytes = (BYTE *)allocate_cleared(size);
        memcpy(order.bytes, message, size);
        g_orders_without_turn.add(order);
    }
    if (held)
        ReleaseSemaphore(g_turns_mutex, 1, 0);
    return 1;
}

// The game paused, or going on: that waits until all the others are there
extern "C" int __stdcall FUN_00699880(int pause)
{
    if (pause) {
        g_turn_flags |= TURNS_PAUSED | TURNS_PAUSE_ASKED;
        return 1;
    }
    if (!(g_turn_flags & TURNS_FOLLOWS)) {
        g_turn_flags &= ~TURNS_PAUSED;
        int i;
#ifdef PORT                                 // mend: behind
        BYTE own;                           // which needn't wait for itself
        own_number(&own);
        for (i = g_turns.count - 1; i >= 0; i--)
            if ((WORD)(g_turns.elements[i].reached | 1 << own) != 0xffff)
                break;
#else
        for (i = g_turns.count - 1; i >= 0; i--)
            if (g_turns.elements[i].reached != 0xffff)
                break;
#endif
#ifdef PORT                                 // mend: alone
        // Where the original waits for others though all have every turn, a
        // message of theirs lets it go on: none comes when they've all left
        if (i < 0) {
#else
        if (!(g_turn_flags & TURNS_WAITING) && i < 0) {
#endif
            g_turn_flags &= ~TURNS_WAITED_FOR;
            WaitForSingleObject(g_sender_end_event, g_ticks_allowed_late * 1000 / (unsigned)g_ticks_a_second);
            g_ticks_start_now = 1;
            SetEvent(g_not_paused_event.handle);
            if (g_interface)
                g_interface->resume_or_refresh(1);
        } else {
            g_turn_flags |= TURNS_GO_ON;
#ifdef PORT                                 // mend: waited
            wait_for_others();              // src/turnqueue.cpp
#endif
        }
    }
    g_turn_flags &= ~TURNS_PAUSE_ASKED;
    return 1;
}

// A text shown: at the turn's end, where this machine decides for others
extern "C" int __stdcall FUN_00699970(const WCHAR *text)
{
    if (~g_turn_flags & TURNS_FOLLOWS && g_session_players.count > 1) {
        DAT_00a3e8c0.assign(text);
        g_turn_flags |= TURNS_TEXT;
        return 1;
    }
    FUN_00657b80(text);
    return 1;
}

// A tick of the game
extern "C" int __stdcall FUN_00699a20(int a)
{
    int b = 0;
    BYTE *message = 0;
    if (!(g_turn_flags & TURNS_RUNNING))
        return 0;
    WaitForSingleObject(g_turns_mutex, INFINITE);
    DAT_00a3e910();
    if (--g_ticks_left_in_turn <= 0) {
        DAT_00a3e918();
        DAT_00a3e914();
#ifdef PORT
        moon_turn_carried_out(g_turn_flags & TURNS_FOLLOWS ? g_turn_number : g_next_turn);
#endif
        g_ticks_left_in_turn = g_ticks_a_turn;
        if (!(g_turn_flags & TURNS_FOLLOWS))
            g_ticks_to_next_message = 0;
    }
    if (!(g_turn_flags & TURNS_STOPPED)) {
        if (g_ticks_to_next_message >= 1)
            g_ticks_to_next_message--;
        if (g_turn_flags & TURNS_RUNNING
            && (g_ticks_to_next_message <= 0
                || time_now() - g_last_message_time >= (unsigned __int64)DAT_00a3e9c8)) {
            int size = 8;
            int sure = DAT_00a3e91c(&message, &size, &b);
            send_to_player(g_turn_flags & TURNS_FOLLOWS ? g_deciding_player : 0, message, size, sure);
        }
    }
    if (message)
        deallocate(message);
    ReleaseSemaphore(g_turns_mutex, 1, 0);
    return 0;
}

// The others' lines taken
extern "C" int __stdcall take_other_lines(WideTextArray *out)
{
    out->set_size(0, -1, 1);
    WaitForSingleObject(g_lines_mutex, INFINITE);
    for (int i = 0; i < g_others_lines.count; i++)
        out->add(g_others_lines.elements[i].buffer->text);
    g_others_lines.set_size(0, -1, 1);
    ReleaseSemaphore(g_lines_mutex, 1, 0);
    return 1;
}

// How many turns a message takes, from their length by the clock
#define TURNS_AHEAD(length) \
    ((int)(clock_rate() / 10000 * DAT_00a3e818 / (length)) / DAT_00a3e75c)

// A turn's ticks set, from 2 to 50
extern "C" void __stdcall set_ticks_a_turn(int ticks)
{
    ticks = ticks < 2 ? 2 : ticks > 50 ? 50 : ticks;
    DAT_00a3e7b0 /= g_ticks_a_turn;
    g_ticks_a_turn = ticks;
    DAT_00a3e754 = TURNS_AHEAD(DAT_00a3e7b0 = g_ticks_a_turn * DAT_00a3e7b0);
}

// The turn's length set, from a tick's by the clock
extern "C" int __stdcall set_turn_length(__int64 interval)
{
    DAT_00a3e7b0 = g_ticks_a_turn * interval;
    DAT_00a3e754 = TURNS_AHEAD((unsigned __int64)(g_ticks_a_turn * interval));
    if (g_turn_flags & TURNS_RUNNING) {
        DAT_00a3e7b8 = game_clock();
        SetEvent(DAT_00a3e9a8);
    }
    return 1;
}

// --- the result, for the lobby ----------------------------------------------

extern "C" GUID DAT_00a3e938;           // the game's id in the lobby
extern "C" ByteText DAT_00a3e928;       // its name
extern "C" ByteText g_session_player_name;  // the player's
extern "C" ByteText g_session_room_name;  // and the channel's
extern "C" const char g_lost_souls_exe_name[]; // the executable's name
extern "C" const char DAT_00753ac0[];   // the result as the lobby reads it
extern "C" const char DAT_00751f84[];   // and going back to the channel
extern "C" void __cdecl format_bytes(ByteText *out, const char *format, ...);
// A text's characters written so that they pass the lobby, into out
extern "C" ByteText *__stdcall coded_text(ByteText *out, const char *text, int a);
extern "C" int __stdcall FUN_00685330(const char *line);    // a line sent to the lobby

// The result of a game started from the lobby told to it: 0 lost, 1 not
// decided, 2 won, and below 0 none; then back to its channel
extern "C" int __stdcall send_game_line(int result)
{
    ByteText line;
    line.init();
    ByteText game;
    game.init();
    if (g_game_state == 2
        && ((g_turn_flags & 0xf) == 0xc || (g_turn_flags & 0xf) == 0xd)
        && g_turn_flags & TURNS_LOBBY) {
        if (result >= 0) {
            char letter = result == 2 ? '0' : result ? 'v' : 'd';
            ByteText id;
            game.ref(guid_to_text(&id, &DAT_00a3e938));
            ByteText name;
            ByteText *names = coded_text(&name, DAT_00a3e928.buffer->text, 4);
            ByteText player;
            ByteText *players = coded_text(&player, g_session_player_name.buffer->text, 4);
            ByteText program;
            format_bytes(&line, DAT_00753ac0, letter,
                         guid_to_text(&program, &file_id(g_lost_souls_exe_name, true))->buffer->text,
                         players->buffer->text, names->buffer->text,
                         game.buffer->text);
            program.destroy();
            player.destroy();
            name.destroy();
            id.destroy();
            if (!FUN_00685330(line.buffer->text)) {
                game.release();
                line.release();
                return 0;
            }
        }
        ByteText channel;
        format_bytes(&line, DAT_00751f84,
                     coded_text(&channel, g_session_room_name.buffer->text, 4)->buffer->text);
        channel.release();
        int sent = FUN_00685330(line.buffer->text);
        game.release();
        line.release();
        return sent;
    }
    game.release();
    line.release();
    return 0;
}

// --- a machine's name ---------------------------------------------------------

void Type_0068fbf0::construct()
{
    field_4.buffer = 0;
    field_4.init();
}

void Type_0068fbf0::deleting_destructor(unsigned flags)
{
    field_4.destroy();
    if (flags & 1)
        deallocate(this);
}
