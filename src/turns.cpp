// What the rest of the game asks of a network game's turns (src/turns.h):
// called in every kind of game, and doing next to nothing in most.
#include <windows.h>
#include <string.h>
#include "turns.h"
#include "setsize.h"
#include "names.h"
#include "state.h"
#include "game.h"

extern "C" int g_turn_flags;            // the game running (src/turns.h)

// The clock (src/clock.cpp) and its rate in kHz, 0 until it's measured
extern "C" int DAT_00a66d74;
extern "C" unsigned __int64 game_clock();
extern "C" int FUN_006f3070();

// The turns' length
extern "C" int DAT_00a3e9d4;            // in ticks
extern "C" unsigned __int64 DAT_00a3e7b0;   // by the clock
extern "C" unsigned __int64 DAT_00a3e7b8;   // when it was last set
extern "C" unsigned __int64 DAT_00a3e818;   // a message's way, in tenths of microseconds
extern "C" int DAT_00a3e754;            // how many turns that takes
extern "C" int DAT_00a3e75c;            // and among how many it's divided
extern "C" int DAT_00a3e844;            // the ticks left of this one
extern "C" int DAT_00a3e7d8;            // the ticks it may be late

// The machines
extern "C" Class_0068fbf0 g_session_players;
extern "C" DWORD g_own_player;          // this one
extern "C" DWORD DAT_00a3ea18;          // the one that decides

// The orders and the turns
extern "C" Class_0064d910 g_sent_orders;    // given here, not yet sent
extern "C" Class_0064d910 g_turns;          // the turns there are
extern "C" int DAT_00a3e848;            // the next order's number

// The threads
extern "C" HANDLE DAT_00a3e9a8;         // set to wake the one that sends
extern "C" HANDLE DAT_00a3e9ac;         // and to end it
extern "C" HANDLE DAT_00a3e9b4;         // held by who uses the turns
extern "C" HANDLE DAT_00a3e9b8;         // the thread that receives
extern "C" DWORD DAT_00a3e9bc;          // and its id
extern "C" int DAT_00759f20;            // the tick's time is taken anew

// When, as FILETIMEs
extern "C" unsigned __int64 DAT_00a3e828;   // the others were last heard of
extern "C" unsigned __int64 DAT_00a3e9a0;   // and at first
extern "C" unsigned __int64 DAT_00a3e838;   // this one last sent
extern "C" __int64 DAT_00a3e770;        // how long an order may wait
extern "C" __int64 DAT_00a3e9c8;        // the least between two sendings
extern "C" int DAT_00a3e840;            // the ticks until the next

// The others' lines
extern "C" HANDLE DAT_00a3e8d8;         // held by who uses them
extern "C" WideTextArray DAT_00a3e8e0;
extern "C" WideText DAT_00a3e8c0;           // the text shown at the turn's end
extern "C" BYTE DAT_00a3e99c;           // the machine waited for, 16 for none
extern "C" BYTE DAT_00a3e820;           // and the one before

// What a turn does, by whether another machine decides
extern "C" int (__stdcall *DAT_00a3e910)();     // each tick
extern "C" int (__stdcall *DAT_00a3e914)();     // the next turn begun
extern "C" int (__stdcall *DAT_00a3e918)();     // this one's orders carried out
extern "C" int (__stdcall *DAT_00a3e91c)(BYTE **message, int *size, int *a);  // what to send

extern "C" void show_waiting_for();     // who is waited for shown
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
    if (!DAT_00a66d74)
        FUN_006f3070();
    return DAT_00a66d74;
}

// The game's number of this machine, 0xff when it isn't there
static __forceinline void own_number(BYTE *number)
{
    for (int i = 0; i < g_session_players.count; i++) {
        if (g_session_players.elements[i].field_0 == g_own_player) {
            *number = g_session_players.elements[i].field_18;
            return;
        }
    }
    *number = 0xff;
}

// The state is about to change to this one: a network game begun, or left
extern "C" void __stdcall FUN_00697de0(int state)
{
    WideTextArray lines;
    lines.LS_00718670();
    DAT_00a3e828 = DAT_00a3e9a0 = time_now();
    if (state == 2) {
        lines.set_size(0, -1, 1);
        WaitForSingleObject(DAT_00a3e8d8, INFINITE);
        for (int i = 0; i < DAT_00a3e8e0.count; i++)
            lines.add(DAT_00a3e8e0.elements[i].buffer->text);
        DAT_00a3e8e0.set_size(0, -1, 1);
        ReleaseSemaphore(DAT_00a3e8d8, 1, 0);
        DAT_00a3e99c = 16;
        DAT_00a3e820 = 0xff;
        show_waiting_for();
        if (g_interface && ~g_turn_flags & TURNS_FOLLOWS)
            g_interface->FUN_00494900(1);
    } else if (g_turn_flags & TURNS_NETWORK) {
        if (DAT_00a3e9ac)
            SetEvent(DAT_00a3e9ac);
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
            if (WaitForSingleObject(DAT_00a3e9b4, INFINITE) != WAIT_OBJECT_0)
                return 0;
        }
    }
    if (g_turn_flags & TURNS_FOLLOWS) {
        Type_0064d910 order;
        order.field_0 = 0x80000000;
        order.grow_by = size;
        order.room = (BYTE *)allocate_cleared(size);
        own_number(&order.count);
        memcpy(order.room, message, size);
        g_sent_orders.add(order);
        if (DAT_00a3e838 > time_now() + (DAT_00a3e770 - DAT_00a3e9c8))
            DAT_00a3e838 = time_now() + (DAT_00a3e770 - DAT_00a3e9c8);
    } else {
        Type_0064d910 order;
        order.field_0 = DAT_00a3e848++;
        order.grow_by = size;
        own_number(&order.count);
        order.room = (BYTE *)allocate_cleared(size);
        memcpy(order.room, message, size);
        g_sent_orders.add(order);
    }
    if (held)
        ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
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
        for (i = g_turns.count - 1; i >= 0; i--)
            if (g_turns.elements[i].field_a != 0xffff)
                break;
        if (!(g_turn_flags & TURNS_WAITING) && i < 0) {
            g_turn_flags &= ~TURNS_WAITED_FOR;
            WaitForSingleObject(DAT_00a3e9ac, DAT_00a3e7d8 * 1000 / (unsigned)g_ticks_a_second);
            DAT_00759f20 = 1;
            SetEvent(DAT_00759f24.field_0);
            if (g_interface)
                g_interface->FUN_0048f4d0(1);
        } else {
            g_turn_flags |= TURNS_GO_ON;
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
    WaitForSingleObject(DAT_00a3e9b4, INFINITE);
    DAT_00a3e910();
    if (--DAT_00a3e844 <= 0) {
        DAT_00a3e918();
        DAT_00a3e914();
        DAT_00a3e844 = DAT_00a3e9d4;
        if (!(g_turn_flags & TURNS_FOLLOWS))
            DAT_00a3e840 = 0;
    }
    if (!(g_turn_flags & TURNS_STOPPED)) {
        if (DAT_00a3e840 >= 1)
            DAT_00a3e840--;
        if (g_turn_flags & TURNS_RUNNING
            && (DAT_00a3e840 <= 0
                || time_now() - DAT_00a3e838 >= (unsigned __int64)DAT_00a3e9c8)) {
            int size = 8;
            int sure = DAT_00a3e91c(&message, &size, &b);
            send_to_player(g_turn_flags & TURNS_FOLLOWS ? DAT_00a3ea18 : 0, message, size, sure);
        }
    }
    if (message)
        deallocate(message);
    ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
    return 0;
}

// The others' lines taken
extern "C" int __stdcall FUN_0069ec00(WideTextArray *out)
{
    out->set_size(0, -1, 1);
    WaitForSingleObject(DAT_00a3e8d8, INFINITE);
    for (int i = 0; i < DAT_00a3e8e0.count; i++)
        out->add(DAT_00a3e8e0.elements[i].buffer->text);
    DAT_00a3e8e0.set_size(0, -1, 1);
    ReleaseSemaphore(DAT_00a3e8d8, 1, 0);
    return 1;
}

// How many turns a message takes, from their length by the clock
#define TURNS_AHEAD(length) \
    ((int)(clock_rate() / 10000 * DAT_00a3e818 / (length)) / DAT_00a3e75c)

// A turn's ticks set, from 2 to 50
extern "C" void __stdcall FUN_0069ed10(int ticks)
{
    ticks = ticks < 2 ? 2 : ticks > 50 ? 50 : ticks;
    DAT_00a3e7b0 /= DAT_00a3e9d4;
    DAT_00a3e9d4 = ticks;
    DAT_00a3e754 = TURNS_AHEAD(DAT_00a3e7b0 = DAT_00a3e9d4 * DAT_00a3e7b0);
}

// The turn's length set, from a tick's by the clock
extern "C" int __stdcall FUN_0069edd0(__int64 interval)
{
    DAT_00a3e7b0 = DAT_00a3e9d4 * interval;
    DAT_00a3e754 = TURNS_AHEAD((unsigned __int64)(DAT_00a3e9d4 * interval));
    if (g_turn_flags & TURNS_RUNNING) {
        DAT_00a3e7b8 = game_clock();
        SetEvent(DAT_00a3e9a8);
    }
    return 1;
}

// --- the result, for the lobby ----------------------------------------------

extern "C" GUID DAT_00a3e938;           // the game's id in the lobby
extern "C" ByteText DAT_00a3e928;       // its name
extern "C" ByteText DAT_00a3e690;       // the player's
extern "C" ByteText DAT_00a3e694;       // and the channel's
extern "C" const char LSDAT_0075ed90[]; // the executable's name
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
            game.ref(FUN_006fcb80(&id, &DAT_00a3e938));
            ByteText name;
            ByteText *names = coded_text(&name, DAT_00a3e928.buffer->text, 4);
            ByteText player;
            ByteText *players = coded_text(&player, DAT_00a3e690.buffer->text, 4);
            ByteText program;
            format_bytes(&line, DAT_00753ac0, letter,
                         FUN_006fcb80(&program, &file_id(LSDAT_0075ed90, true))->buffer->text,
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
                     coded_text(&channel, DAT_00a3e694.buffer->text, 4)->buffer->text);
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

// --- the array --------------------------------------------------------------

static __forceinline void construct_elements(Type_0064d910 *elements, int count)
{
    memset(elements, 0, count * sizeof(Type_0064d910));
}
static __forceinline void destruct_elements(Type_0064d910 *, int) {}

void Class_0064d910::FUN_0064d910(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}
