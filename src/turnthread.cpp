// The thread that receives a network game's messages and sends the turns'
// (src/turnqueue.cpp makes them), and what the players say to each other.
#include <windows.h>
#include <string.h>
#include "turns.h"
#include "state.h"
#include "game.h"
#include "player.h"
#include "turnlink.h"

extern "C" int DAT_00a3ea10;            // the game running (TURNS_*)
extern "C" DWORD DAT_00a3ea14;          // this machine
extern "C" DWORD DAT_00a3ea18;          // the one that decides
extern "C" WORD DAT_00a3ea1c;           // a bit for each that isn't there
extern "C" Class_0068fbf0 DAT_00a3e9e8; // all of them
extern "C" HANDLE DAT_00a3e9b4;         // held while the turns are looked at
extern "C" HANDLE DAT_00a3e8d8;         // and the lines
extern "C" LSClass_00751158 DAT_00a3e8e0;
extern "C" HANDLE DAT_00a3e9ac;         // set to end the thread
extern "C" HANDLE DAT_00a3e9a8;         // and to wake it
extern "C" unsigned __int64 DAT_00a3e7b8;   // when it began
extern "C" unsigned __int64 FUN_006f3060();
extern "C" int DAT_00a3e9d4;            // a turn's length in ticks
extern "C" int DAT_00a3e840;            // the ticks until the next message
extern "C" int DAT_00a3e9d0;            // and at first
extern "C" int DAT_00a3e79c;            // how many may wait to go before one that needn't arrive isn't sent
extern "C" DWORD DAT_00a3e7ac;          // how long one that needn't arrive may wait to go
extern "C" unsigned __int64 DAT_00a3e828;   // the others were last heard of
extern "C" unsigned __int64 DAT_00a3e830;   // a message that must arrive was last sent
extern "C" unsigned __int64 DAT_00a3e838;   // and any
extern "C" unsigned __int64 DAT_00a3e9c8;   // the most between any two
// What to do, by whether this machine decides (src/turnqueue.cpp)
extern "C" int (__stdcall *DAT_00a3e90c)(BYTE machine);
extern "C" int (__stdcall *DAT_00a3e91c)(BYTE **message, int *size, int *room);
extern "C" int (__stdcall *DAT_00a3e920)(const BYTE *message, int size, DWORD from);
extern "C" int (__stdcall *DAT_00a3e924)(const BYTE *message, int size);
extern "C" int __stdcall FUN_00697c20();
extern "C" void __stdcall FUN_00698330(DWORD to, BYTE *message, int size, int sure);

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
    DAT_00a3e7b8 = FUN_006f3060();
    DAT_00a3e830 = time_now();
    for (;;) {
        DWORD woken = WaitForMultipleObjects(2, events, 0,
                                             (unsigned)(DAT_00a3e9d4 * 1000) / DAT_00740f20);
        if (woken != WAIT_OBJECT_0 && woken != WAIT_TIMEOUT && woken != WAIT_FAILED
            || is_set(DAT_00a3e9ac))
            break;
        if (woken == WAIT_TIMEOUT
            && (is_set(DAT_00759f24.field_0) || !(DAT_00a3ea10 & TURNS_RUNNING)))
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
                    FUN_0071e2bc(message);
                room = size;
                message = (BYTE *)FUN_006f32e0(size);
            }
            if (result >= 0) {
                if (DAT_00a3ea10 & TURNS_FOLLOWS && !is_set(DAT_00759f24.field_0))
                    DAT_00a3e828 = time_now();
                if (from == 0)
                    DAT_00a3e924(message, size);
                else
                    DAT_00a3e920(message + 4, *(int *)message - 4, from);
                if (is_set(DAT_00a3e9ac))
                    break;
            }
        } while (result != TRANSPORT_NO_MESSAGES);
        if (DAT_00a3ea10 & TURNS_NETWORK && !(DAT_00a3ea10 & TURNS_RUNNING))
            FUN_00697c20();
        if (DAT_00a3ea10 & TURNS_RUNNING && !(DAT_00a3ea10 & TURNS_STOPPED)
            && !is_set(DAT_00a3e9ac)
            && (DAT_00a3e840 <= 0 || time_now() - DAT_00a3e838 >= DAT_00a3e9c8)) {
            int nobody = 1;
            if (DAT_00a3ea10 & (TURNS_FOLLOWS | TURNS_WAITING)
                && (!(DAT_00a3ea10 & TURNS_FOLLOWS)
                    || !(DAT_00a3ea10 & TURNS_PAUSED) && !is_set(DAT_00759f24.field_0)))
                nobody = DAT_00a3e90c(0xff);
            if (nobody) {
                size = 8;
                int sure = DAT_00a3e91c(&message, (int *)&size, (int *)&room);
                FUN_00698330(DAT_00a3ea10 & TURNS_FOLLOWS ? DAT_00a3ea18 : 0, message, size, sure);
            }
        } else if (DAT_00a3ea10 & TURNS_STOPPED) {
            DAT_00a3e90c(0xff);
        }
        ReleaseSemaphore(DAT_00a3e9b4, 1, 0);
        if (message)
            FUN_0071e2bc(message);
        message = 0;
        room = 0;
    }
    if (message)
        FUN_0071e2bc(message);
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
extern "C" void __stdcall FUN_00698330(DWORD to, BYTE *message, int size, int sure)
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
    DAT_00a3ea00->GetMessageQueue(DAT_00a3ea14, to, 1, &waiting, 0);
    if (waiting >= DAT_00a3e79c && !sure)
        return;
    if (sure)
        DAT_00a3e830 = time_now();
    DAT_00a3e840 = DAT_00a3e9d0;
    DAT_00a3e838 = time_now();
    DAT_00a3ea00->SendEx(DAT_00a3ea14, to, sure ? 0x601 : 0x600, message, length, 0,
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
        good = DAT_00a3ea00->SendChatMessage(DAT_00a3ea14, 0, 0, &chat) == 0;
    } else {
        for (int i = 0; i < DAT_00a3e9e8.field_8; i++)
            if (1 << DAT_00a3e9e8.field_4[i].field_18 & players)
                good &= DAT_00a3ea00->SendChatMessage(DAT_00a3ea14, DAT_00a3e9e8.field_4[i].field_0,
                                                      0, &chat) == 0;
    }
    if (!shown)
        shown = line;
    WaitForSingleObject(DAT_00a3e8d8, INFINITE);
    int index = DAT_00a3e8e0.field_8;
    if (index >= DAT_00a3e8e0.field_8)
        DAT_00a3e8e0.FUN_004095a0(index + 1, -1, 1);
    DAT_00a3e8e0.field_4[index].assign(shown);
    ReleaseSemaphore(DAT_00a3e8d8, 1, 0);
    return good;
}

extern "C" Type_006fe590 *__stdcall FUN_00698820(Type_006fe590 *out, const char *text, unsigned what);
extern "C" LSType_00715ff0 *__stdcall LS_006b0230(LSType_00715ff0 *out, const WCHAR *text, unsigned what);
extern "C" void __cdecl LS_00408f00(LSType_00715ff0 *out, const WCHAR *format, ...);
extern "C" Type_006fe590 DAT_00789da8;      // the player's name: the lobby's, of bytes
extern "C" LSType_00715ff0 DAT_00789db4;    // and the game's
extern "C" const DWORD LSDAT_00771068[16];  // the colours the players are named in
extern "C" const WCHAR LSDAT_00772c78[];    // the formats: a name and what it says,
extern "C" const WCHAR DAT_00753af0[];      // and the same with the name in a colour

static __forceinline BYTE own_number()
{
    for (int i = 0; i < DAT_00a3e9e8.field_8; i++)
        if (DAT_00a3e9e8.field_4[i].field_0 == DAT_00a3ea14)
            return DAT_00a3e9e8.field_4[i].field_18;
    return 0xff;
}

// What this player says with the name before it, for the others or, in the
// player's colour, for here
extern "C" LSType_00715ff0 *__stdcall FUN_006985e0(LSType_00715ff0 *out, const WCHAR *text, int own)
{
    LSType_00715ff0 made, name, line, wide;
    Type_006fe590 bytes, coded;
    made.init();
    name.init();
    line.init();
    if (DAT_00a3ea10 & TURNS_LOBBY) {
        bytes.copy(&DAT_00789da8);
        name.ref(FUN_00698820(&coded, bytes.field_0->field_c, 2)->LS_00717dd0(&wide));
    } else {
        LSType_00715ff0 own;
        own.copy(&DAT_00789db4);
        own.LS_00717cd0(&bytes);
        name.ref(FUN_00698820(&coded, bytes.field_0->field_c, 2)->LS_00717dd0(&wide));
        own.release();
    }
    wide.destroy();
    coded.destroy();
    bytes.destroy();
    line.ref(LS_006b0230(&wide, text, 2));
    wide.destroy();
    if (!own) {
        LS_00408f00(&made, LSDAT_00772c78, name.field_0->field_c, line.field_0->field_c);
    } else {
        int colour = DAT_00767a6c[own_number()] ? DAT_00767a6c[own_number()]->field_38 : own_number();
        LS_00408f00(&made, DAT_00753af0, LSDAT_00771068[colour], name.field_0->field_c,
                    line.field_0->field_c);
    }
    out->field_0 = made.field_0;
    out->field_0->field_0++;
    line.release();
    name.release();
    made.release();
    return out;
}

// --- the queue shown (the console's Network.Info) --------------------------

extern "C" void FUN_00619810(int column, int row, const char *format, ...);
extern "C" int DAT_00a3e848;                // the next order's number,
extern "C" int DAT_00a3e84c;                // the turn's
extern "C" int DAT_00a3e850;                // and the next to carry out
extern "C" int DAT_00a3e854[16];            // the next order's of each machine
extern "C" Class_0064d910 DAT_00a3e898;     // the orders
extern "C" Class_0064d910 DAT_00a3e8ac;     // the turns
extern "C" const char DAT_00753b38[];       // the lines' formats: the numbers,
extern "C" const char DAT_00753b28[];       // the turns,
extern "C" const char DAT_00753b1c[];       // the orders
extern "C" const char DAT_00753b14[];       // and one that's missing

extern "C" int __stdcall FUN_0069f440(int on)
{
    FUN_00619810(0, 5, DAT_00753b38, DAT_00a3e848, DAT_00a3e84c, DAT_00a3e850, DAT_00a3e854[0],
                 DAT_00a3e854[1], DAT_00a3e854[2], DAT_00a3e854[3], DAT_00a3e854[4]);
    if (on == 1) {
        FUN_00619810(0, 6, DAT_00753b28, DAT_00a3e8ac.field_8,
                     DAT_00a3e8ac.field_8 ? DAT_00a3e8ac.field_4[0].field_0 : -1);
        FUN_00619810(0, 7, DAT_00753b1c, DAT_00a3e898.field_8);
        for (int machine = 0; machine < 16; machine++) {
            int number = DAT_00a3e854[machine];
            int column = 0;
            for (int i = 0; i < DAT_00a3e898.field_8; i++) {
                if (DAT_00a3e898.field_4[i].field_8 == machine) {
                    for (; number < DAT_00a3e898.field_4[i].field_0; number++) {
                        FUN_00619810(column * 7, machine + 7, DAT_00753b14, number);
                        column++;
                    }
                    number = DAT_00a3e898.field_4[i].field_0 + 1;
                }
            }
        }
    }
    return 1;
}
