// What the rest of the game asks of a network game's turns (src/turns.h): an
// order queued, a tick of the turns, the pause, a text all are to see, the
// turns' length, and at the end the result for the lobby. Called in every kind
// of game, and doing next to nothing in most.
//
// Times "by the clock" are in game_clock()'s ticks; all others here are
// FILETIMEs, tenths of microseconds.
#include <windows.h>
#include <string.h>
#include "turnstate.h"
#include "setsize.h"
#include "names.h"
#include "state.h"
#include "game.h"
#ifdef PORT
#include "../port/runtime/worldsum.h"
#endif

// The clock (src/clock.cpp) and its rate in kHz, 0 until it's measured
extern "C" int g_clock_rate;
extern "C" int measure_clock_rate();

// How far ahead
extern "C" int g_turns_ahead_limit;     // how many turns the one that decides goes on ahead
                                        // of the slowest: as many as that time has,
extern "C" int g_turns_ahead_divisor;   // divided by this

extern "C" WideText g_turn_end_text;        // the text shown at the turn's end

// What a turn does, by whether this machine decides or another
// (src/turnqueue.cpp has both of each)
extern "C" int (__stdcall *g_check_turn_tick)();  // each tick: whether it must wait for others
extern "C" int (__stdcall *g_carry_out_turn)();  // the due turn's orders carried out
extern "C" int (__stdcall *g_make_turn)();      // before that the next turn made, where it decides

extern "C" void show_waiting_for();     // who is waited for shown
#ifdef PORT                                 // mend: waited
extern "C" void wait_for_others();
#endif
extern "C" int __stdcall end_session(int all);    // the session left; with 1 the lobby too
extern "C" int __stdcall end_game_with_text(const WCHAR *text);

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
        if (g_session_players.elements[i].number == g_own_player) {
            *number = g_session_players.elements[i].machine_number;
            return;
        }
    }
    *number = 0xff;
}

// g_game_state is about to change to this one: a game of several machines may
// begin (2), or the one there is ends, and the thread with it
extern "C" void __stdcall state_changes(int state)
{
    WideTextArray lines;
    lines.construct_empty();
    g_others_heard_at = g_wait_start_time = time_now();
    if (state == 2) {
        lines.set_size(0, -1, 1);
        WaitForSingleObject(g_lines_mutex, INFINITE);
        for (int i = 0; i < g_others_lines.count; i++)
            lines.add(g_others_lines.elements[i].buffer->text);
        g_others_lines.set_size(0, -1, 1);
        ReleaseSemaphore(g_lines_mutex, 1, 0);
        g_waited_player = 16;
        g_lost_deciding_machine = 0xff;
        show_waiting_for();
        if (g_interface && ~g_turn_flags & TURNS_FOLLOWS)
            g_interface->show_pause_if_paused(1);
    } else if (g_turn_flags & TURNS_NETWORK) {
        if (g_sender_end_event)
            SetEvent(g_sender_end_event);
        if (g_turn_thread) {
            DWORD thread = g_turn_thread_id;
            if (GetCurrentThreadId() != thread) {
                WaitForSingleObject(g_turn_thread, INFINITE);
                g_turn_thread = 0;
                g_turn_thread_id = 0;
            }
        }
        end_session(0);
    }
    lines.destruct();
}

// An order given here put with those to send. Where another machine decides it's
// sent soon; where this one does it waits for the turn that's made next
extern "C" int __stdcall queue_order(BYTE *message, int size)
{
    int held = 0;
    if (g_turn_thread) {
        DWORD thread = g_turn_thread_id;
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
        if (g_last_message_time > time_now() + (g_new_order_wait_limit - g_message_interval))
            g_last_message_time = time_now() + (g_new_order_wait_limit - g_message_interval);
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

// The game paused, or going on. Where this machine decides, that waits until all
// the others have every turn there is
extern "C" int __stdcall pause_network_game(int pause)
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
            if ((WORD)(g_turns.elements[i].reached | (own < 16 ? 1 << own : 0)) != 0xffff)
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
extern "C" int __stdcall show_text_at_turn_end(const WCHAR *text)
{
    if (~g_turn_flags & TURNS_FOLLOWS && g_session_players.count > 1) {
        g_turn_end_text.assign(text);
        g_turn_flags |= TURNS_TEXT;
        return 1;
    }
    end_game_with_text(text);
    return 1;
}

// A tick of the game, before the world's own. At a turn's end the next is made and
// the due one carried out; then a message is sent, if it's time
extern "C" int __stdcall tick_turns(int)
{
    int room = 0;
    BYTE *message = 0;
    if (!(g_turn_flags & TURNS_RUNNING))
        return 0;
    WaitForSingleObject(g_turns_mutex, INFINITE);
    g_check_turn_tick();
    if (--g_ticks_left_in_turn <= 0) {
        g_make_turn();
        g_carry_out_turn();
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
                || time_now() - g_last_message_time >= (unsigned __int64)g_message_interval)) {
            int size = 8;
            int sure = g_write_turn_message(&message, &size, &room);
            send_to_player(g_turn_flags & TURNS_FOLLOWS ? g_deciding_player : 0, message, size, sure);
        }
    }
    if (message)
        deallocate(message);
    ReleaseSemaphore(g_turns_mutex, 1, 0);
    return 0;
}

// What the other players have said since the last time, taken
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

// g_turns_ahead_limit, from a turn's length by the clock
#define TURNS_AHEAD(length) \
    ((int)(clock_rate() / 10000 * g_wait_limit / (length)) / g_turns_ahead_divisor)

// A turn's ticks set, from 2 to 50
extern "C" void __stdcall set_ticks_a_turn(int ticks)
{
    ticks = ticks < 2 ? 2 : ticks > 50 ? 50 : ticks;
    g_turn_length /= g_ticks_a_turn;
    g_ticks_a_turn = ticks;
    g_turns_ahead_limit = TURNS_AHEAD(g_turn_length = g_ticks_a_turn * g_turn_length);
}

// The turns' length set, from a tick's by the clock
extern "C" int __stdcall set_turn_length(__int64 interval)
{
    g_turn_length = g_ticks_a_turn * interval;
    g_turns_ahead_limit = TURNS_AHEAD((unsigned __int64)(g_ticks_a_turn * interval));
    if (g_turn_flags & TURNS_RUNNING) {
        g_turn_length_set_time = game_clock();
        SetEvent(g_turn_thread_wake_event);
    }
    return 1;
}

// --- the result, for the lobby ----------------------------------------------

extern "C" GUID g_session_id;           // the session's id
extern "C" ByteText g_lobby_game_name;  // its name
extern "C" ByteText g_session_player_name;  // the player's
extern "C" ByteText g_session_room_name;  // and the channel's
extern "C" const char g_lost_souls_exe_name[]; // the executable's name
extern "C" const char g_lobby_result_format[];  // the result as the lobby reads it
extern "C" const char g_matchmaker_join_format[];  // and going back to the channel
extern "C" void __cdecl format_bytes(ByteText *out, const char *format, ...);
// A text's characters written so that they pass the lobby, into out
extern "C" int __stdcall send_lobby_line(const char *line);  // a line sent to the lobby

// The result of a game started from the lobby told to it: 0 lost, 1 not
// decided, 2 won, and below 0 none; then back to its channel
extern "C" int __stdcall send_game_line(int result)
{
    ByteText line;
    line.init();
    ByteText game;
    game.init();
    if (g_game_state == 2
        && ((g_turn_flags & 0xf) == (TURNS_NETWORK | TURNS_RUNNING)
            || (g_turn_flags & 0xf) == (TURNS_NETWORK | TURNS_RUNNING | TURNS_FOLLOWS))
        && g_turn_flags & TURNS_LOBBY) {
        if (result >= 0) {
            char letter = result == 2 ? '0' : result ? 'v' : 'd';
            ByteText id;
            game.ref(guid_to_text(&id, &g_session_id));
            ByteText name;
            ByteText *names = coded_text(&name, g_lobby_game_name.buffer->text, 4);
            ByteText player;
            ByteText *players = coded_text(&player, g_session_player_name.buffer->text, 4);
            ByteText program;
            format_bytes(&line, g_lobby_result_format, letter,
                         guid_to_text(&program, &file_id(g_lost_souls_exe_name, true))->buffer->text,
                         players->buffer->text, names->buffer->text,
                         game.buffer->text);
            program.destroy();
            player.destroy();
            name.destroy();
            id.destroy();
            if (!send_lobby_line(line.buffer->text)) {
                game.release();
                line.release();
                return 0;
            }
        }
        ByteText channel;
        format_bytes(&line, g_matchmaker_join_format,
                     coded_text(&channel, g_session_room_name.buffer->text, 4)->buffer->text);
        channel.release();
        int sent = send_lobby_line(line.buffer->text);
        game.release();
        line.release();
        return sent;
    }
    game.release();
    line.release();
    return 0;
}

// --- a machine's name ---------------------------------------------------------

void SessionMachine::construct()
{
    name.buffer = 0;
    name.init();
}

void SessionMachine::deleting_destructor(unsigned flags)
{
    name.destroy();
    if (flags & 1)
        deallocate(this);
}
