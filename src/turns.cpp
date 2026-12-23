// What the rest of the game asks of a network game's turns (src/turns.h):
// called in every kind of game, and doing next to nothing in most.
#include <windows.h>
#include <string.h>
#include "turns.h"
#include "setsize.h"
#include "names.h"
#include "state.h"
#include "game.h"

extern "C" int DAT_00a3ea10;            // the game running (src/turns.h)

// The clock (src/clock.cpp) and its rate in kHz, 0 until it's measured
extern "C" int DAT_00a66d74;
extern "C" unsigned __int64 FUN_006f3060();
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
extern "C" Class_0068fbf0 DAT_00a3e9e8;
extern "C" DWORD DAT_00a3ea14;          // this one
extern "C" DWORD DAT_00a3ea18;          // the one that decides

// The orders and the turns
extern "C" Class_0064d910 DAT_00a3e898;     // given here, not yet sent
extern "C" Class_0064d910 DAT_00a3e8ac;     // the turns there are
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
extern "C" LSClass_00751158 DAT_00a3e8e0;
extern "C" LSType_00715ff0 DAT_00a3e8c0;    // the text shown at the turn's end
extern "C" BYTE DAT_00a3e99c;           // the machine waited for, 16 for none
extern "C" BYTE DAT_00a3e820;           // and the one before

// What a turn does, by whether another machine decides
extern "C" int (__stdcall *DAT_00a3e910)();     // each tick
extern "C" int (__stdcall *DAT_00a3e914)();     // the next turn begun
extern "C" int (__stdcall *DAT_00a3e918)();     // this one's orders carried out
extern "C" int (__stdcall *DAT_00a3e91c)(BYTE **message, int *size, int *a);  // what to send

extern "C" void FUN_0068e3c0();         // who is waited for shown
// Sent through DirectPlay: to (0 for all), and whether it must arrive
extern "C" void __stdcall FUN_00698330(DWORD to, BYTE *message, int size, int sure);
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
    for (int i = 0; i < DAT_00a3e9e8.field_8; i++) {
        if (DAT_00a3e9e8.field_4[i].field_0 == DAT_00a3ea14) {
            *number = DAT_00a3e9e8.field_4[i].field_18;
            return;
        }
    }
    *number = 0xff;
}

// The state is about to change to this one: a network game begun, or left
extern "C" void __stdcall FUN_00697de0(int state)
{
    LSClass_00751158 lines;
    lines.LS_00718670();
    DAT_00a3e828 = DAT_00a3e9a0 = time_now();
    if (state == 2) {
        lines.FUN_004095a0(0, -1, 1);
        WaitForSingleObject(DAT_00a3e8d8, INFINITE);
        for (int i = 0; i < DAT_00a3e8e0.field_8; i++)
            lines.add(DAT_00a3e8e0.field_4[i].field_0->field_c);
        DAT_00a3e8e0.FUN_004095a0(0, -1, 1);
        ReleaseSemaphore(DAT_00a3e8d8, 1, 0);
        DAT_00a3e99c = 16;
        DAT_00a3e820 = 0xff;
        FUN_0068e3c0();
        if (DAT_00767a68 && ~DAT_00a3ea10 & TURNS_FOLLOWS)
            DAT_00767a68->FUN_00494900(1);
    } else if (DAT_00a3ea10 & TURNS_NETWORK) {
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
    if (DAT_00a3ea10 & TURNS_FOLLOWS) {
        Type_0064d910 order;
        order.field_0 = 0x80000000;
        order.field_10 = size;
        order.field_c = (BYTE *)FUN_006f32e0(size);
        own_number(&order.field_8);
        memcpy(order.field_c, message, size);
        DAT_00a3e898.add(order);
        if (DAT_00a3e838 > time_now() + (DAT_00a3e770 - DAT_00a3e9c8))
            DAT_00a3e838 = time_now() + (DAT_00a3e770 - DAT_00a3e9c8);
    } else {
        Type_0064d910 order;
        order.field_0 = DAT_00a3e848++;
        order.field_10 = size;
        own_number(&order.field_8);
        order.field_c = (BYTE *)FUN_006f32e0(size);
        memcpy(order.field_c, message, size);
        DAT_00a3e898.add(order);
    }
    if (held)
        ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
    return 1;
}

// The game paused, or going on: that waits until all the others are there
extern "C" int __stdcall FUN_00699880(int pause)
{
    if (pause) {
        DAT_00a3ea10 |= TURNS_PAUSED | TURNS_PAUSE_ASKED;
        return 1;
    }
    if (!(DAT_00a3ea10 & TURNS_FOLLOWS)) {
        DAT_00a3ea10 &= ~TURNS_PAUSED;
        int i;
        for (i = DAT_00a3e8ac.field_8 - 1; i >= 0; i--)
            if (DAT_00a3e8ac.field_4[i].field_a != 0xffff)
                break;
        if (!(DAT_00a3ea10 & TURNS_WAITING) && i < 0) {
            DAT_00a3ea10 &= ~TURNS_WAITED_FOR;
            WaitForSingleObject(DAT_00a3e9ac, DAT_00a3e7d8 * 1000 / (unsigned)DAT_00740f20);
            DAT_00759f20 = 1;
            SetEvent(DAT_00759f24.field_0);
            if (DAT_00767a68)
                DAT_00767a68->FUN_0048f4d0(1);
        } else {
            DAT_00a3ea10 |= TURNS_GO_ON;
        }
    }
    DAT_00a3ea10 &= ~TURNS_PAUSE_ASKED;
    return 1;
}

// A text shown: at the turn's end, where this machine decides for others
extern "C" int __stdcall FUN_00699970(const WCHAR *text)
{
    if (~DAT_00a3ea10 & TURNS_FOLLOWS && DAT_00a3e9e8.field_8 > 1) {
        DAT_00a3e8c0.assign(text);
        DAT_00a3ea10 |= TURNS_TEXT;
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
    if (!(DAT_00a3ea10 & TURNS_RUNNING))
        return 0;
    WaitForSingleObject(DAT_00a3e9b4, INFINITE);
    DAT_00a3e910();
    if (--DAT_00a3e844 <= 0) {
        DAT_00a3e918();
        DAT_00a3e914();
        DAT_00a3e844 = DAT_00a3e9d4;
        if (!(DAT_00a3ea10 & TURNS_FOLLOWS))
            DAT_00a3e840 = 0;
    }
    if (!(DAT_00a3ea10 & TURNS_STOPPED)) {
        if (DAT_00a3e840 >= 1)
            DAT_00a3e840--;
        if (DAT_00a3ea10 & TURNS_RUNNING
            && (DAT_00a3e840 <= 0
                || time_now() - DAT_00a3e838 >= (unsigned __int64)DAT_00a3e9c8)) {
            int size = 8;
            int sure = DAT_00a3e91c(&message, &size, &b);
            FUN_00698330(DAT_00a3ea10 & TURNS_FOLLOWS ? DAT_00a3ea18 : 0, message, size, sure);
        }
    }
    if (message)
        FUN_0071e2bc(message);
    ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
    return 0;
}

// The others' lines taken
extern "C" int __stdcall FUN_0069ec00(LSClass_00751158 *out)
{
    out->FUN_004095a0(0, -1, 1);
    WaitForSingleObject(DAT_00a3e8d8, INFINITE);
    for (int i = 0; i < DAT_00a3e8e0.field_8; i++)
        out->add(DAT_00a3e8e0.field_4[i].field_0->field_c);
    DAT_00a3e8e0.FUN_004095a0(0, -1, 1);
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
    if (DAT_00a3ea10 & TURNS_RUNNING) {
        DAT_00a3e7b8 = FUN_006f3060();
        SetEvent(DAT_00a3e9a8);
    }
    return 1;
}

// --- the result, for the lobby ----------------------------------------------

extern "C" GUID DAT_00a3e938;           // the game's id in the lobby
extern "C" Type_006fe590 DAT_00a3e928;  // its name
extern "C" Type_006fe590 DAT_00a3e690;  // the player's
extern "C" Type_006fe590 DAT_00a3e694;  // and the channel's
extern "C" const char LSDAT_0075ed90[]; // the executable's name
extern "C" const char DAT_00753ac0[];   // the result as the lobby reads it
extern "C" const char DAT_00751f84[];   // and going back to the channel
extern "C" void __cdecl FUN_00408c50(Type_006fe590 *out, const char *format, ...);
// A text's characters written so that they pass the lobby, into out
extern "C" Type_006fe590 *__stdcall FUN_00698820(Type_006fe590 *out, const char *text, int a);
extern "C" int __stdcall FUN_00685330(const char *line);    // a line sent to the lobby

// The result of a game started from the lobby told to it: 0 lost, 1 not
// decided, 2 won, and -1 for left without one; then back to its channel
extern "C" int __stdcall FUN_006958c0(int result)
{
    Type_006fe590 line;
    line.init();
    Type_006fe590 game;
    game.init();
    if (DAT_00745420 == 2
        && ((DAT_00a3ea10 & 0xf) == 0xc || (DAT_00a3ea10 & 0xf) == 0xd)
        && DAT_00a3ea10 & TURNS_LOBBY) {
        if (result >= 0) {
            char letter = result == 2 ? '0' : result ? 'v' : 'd';
            Type_006fe590 id;
            game.ref(FUN_006fcb80(&id, &DAT_00a3e938));
            Type_006fe590 name;
            Type_006fe590 *names = FUN_00698820(&name, DAT_00a3e928.field_0->field_c, 4);
            Type_006fe590 player;
            Type_006fe590 *players = FUN_00698820(&player, DAT_00a3e690.field_0->field_c, 4);
            Type_006fe590 program;
            FUN_00408c50(&line, DAT_00753ac0, letter,
                         FUN_006fcb80(&program, &file_id(LSDAT_0075ed90, true))->field_0->field_c,
                         players->field_0->field_c, names->field_0->field_c,
                         game.field_0->field_c);
            program.destroy();
            player.destroy();
            name.destroy();
            id.destroy();
            if (!FUN_00685330(line.field_0->field_c)) {
                game.release();
                line.release();
                return 0;
            }
        }
        Type_006fe590 channel;
        FUN_00408c50(&line, DAT_00751f84,
                     FUN_00698820(&channel, DAT_00a3e694.field_0->field_c, 4)->field_0->field_c);
        channel.release();
        int sent = FUN_00685330(line.field_0->field_c);
        game.release();
        line.release();
        return sent;
    }
    game.release();
    line.release();
    return 0;
}

// --- a machine's name ---------------------------------------------------------

void Type_0068fbf0::FUN_0064cec0()
{
    field_4.field_0 = 0;
    field_4.init();
}

void Type_0068fbf0::FUN_0064da80(unsigned flags)
{
    field_4.destroy();
    if (flags & 1)
        FUN_0071e2bc(this);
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
