// The turns of a network game (src/turns.h). One machine decides: the others
// send it their orders, it puts them in the turns and sends those to all, and
// each machine carries out a turn's orders at the same tick. Whatever is
// missing is asked for again. What's in a message comes after a size, the
// parts of one with several too: a turn's or an order's number, or one of the
// codes below, then its own.
#include <windows.h>
#include <string.h>
#include <limits.h>
#include "turns.h"
#include "array.h"
#include "state.h"
#include "game.h"
#include "player.h"
#include "collection.h"
#include "building.h"
#include "setsize.h"
#include "stream.h"

// What a message, or a part of one, is, where it isn't orders
enum {
    PART_SEVERAL = -1,              // parts, each after its size
    PART_AGAIN = -2,                // numbers whose orders or turns are missing
    PART_FILE = -3,                 // a part of a file
    PART_HAVE = -4,                 // all before a number have come
    PART_STATE = -5,                // one of the next
};
enum {
    STATE_WAITS = 2,                // the sender waits, at a turn
    STATE_PAUSE = 3,                // the pause, asked for or over
    STATE_NEW = 4,                  // the sender decides from now on, from a turn
    STATE_HAS = 5,                  // the turns and orders a machine has, for a new one that decides
    STATE_ALL = 6,                  // all have sent them, and the game goes on
};

extern "C" int DAT_00a3ea10;            // the game running (TURNS_FOLLOWS and so on)

// DirectPlay's interface, by the slots used (docs/ROADMAP.md, "Multiplayer")
class TurnTransport {
public:
    virtual long __stdcall QueryInterface(const GUID &id, void **out) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    virtual long __stdcall slot_3() = 0;
    virtual long __stdcall slot_4() = 0;
    virtual long __stdcall slot_5() = 0;
    virtual long __stdcall slot_6() = 0;
    virtual long __stdcall slot_7() = 0;
    virtual long __stdcall slot_8() = 0;
    virtual long __stdcall DestroyPlayer(DWORD id) = 0;
    virtual long __stdcall slot_10() = 0;
    virtual long __stdcall slot_11() = 0;
    virtual long __stdcall slot_12() = 0;
    virtual long __stdcall slot_13() = 0;
    virtual long __stdcall slot_14() = 0;
    virtual long __stdcall slot_15() = 0;
    virtual long __stdcall slot_16() = 0;
    virtual long __stdcall slot_17() = 0;
    virtual long __stdcall slot_18() = 0;
    virtual long __stdcall slot_19() = 0;
    virtual long __stdcall GetPlayerData(DWORD id, BYTE *data, DWORD *size, DWORD flags) = 0;
    virtual long __stdcall slot_21() = 0;
    virtual long __stdcall slot_22() = 0;
    virtual long __stdcall slot_23() = 0;
    virtual long __stdcall slot_24() = 0;
    virtual long __stdcall slot_25() = 0;
    virtual long __stdcall Send(DWORD from, DWORD to, DWORD flags, const BYTE *data, DWORD size) = 0;
};
extern "C" TurnTransport *DAT_00a3ea00;

// The clock (src/clock.cpp)
extern "C" unsigned __int64 FUN_006f3060();
extern "C" unsigned __int64 DAT_00759f18;   // when the next tick is due
extern "C" unsigned __int64 DAT_00759f10;   // and how long one is
extern "C" int DAT_00759f20;            // the tick's time is taken anew
extern "C" HANDLE DAT_00a3e9ac;         // set to end the thread that sends
extern "C" HANDLE DAT_00a3e9a8;         // and to wake it
extern "C" int DAT_00752e5c;            // how much shorter a tick gets, to catch up
extern "C" int DAT_00752e64;            // and at most
extern "C" int DAT_00752e60;            // the same for longer ones
extern "C" int DAT_00752e68;
extern "C" __int64 __stdcall FUN_0040b3a0(int change, int limit);

// The turns
extern "C" int DAT_00a3e9d4;            // a turn's length in ticks
extern "C" int DAT_00a3e844;            // the ticks left of this one
extern "C" int DAT_00a3e84c;            // this one's number
extern "C" int DAT_00a3e850;            // the next to carry out: its place, or its number for the one that decides
extern "C" int DAT_00a3e754;            // how many are given out ahead
extern "C" int DAT_00a3e758;            // the most to ask for ahead, in turns
extern "C" int DAT_00a3e9c0;            // and in seconds
extern "C" int DAT_00a3e7d8;            // the ticks one may be late
extern "C" int DAT_00a3e848;            // the next order's number
// The next order's number of each machine, INT_MIN for one not heard yet; of
// one that follows the first is the turn at which the others wait
extern "C" int DAT_00a3e854[16];
extern "C" Class_0064d910 DAT_00a3e898;     // the orders
extern "C" Class_0064d910 DAT_00a3e8ac;     // the turns
extern "C" int DAT_00a3e7cc;            // the ticks after which the lobby is told that it goes on
extern "C" int __stdcall FUN_006954b0(int a);

// The machines
extern "C" Class_0068fbf0 DAT_00a3e9e8;
extern "C" int DAT_00a3e9dc;            // whether they've changed
extern "C" DWORD DAT_00a3ea14;          // this one
extern "C" DWORD DAT_00a3ea18;          // the one that decides
extern "C" WORD DAT_00a3ea1c;           // a bit for each that isn't there
extern "C" BYTE DAT_00a3e99c;           // the one waited for, 0xff for none, 0xfe not known, 16 at the start
extern "C" BYTE DAT_00a3e820;           // the one that decided until now, 0xff for none

// When, as FILETIMEs, and how long
extern "C" unsigned __int64 DAT_00a3e828;   // the others were last heard of
extern "C" unsigned __int64 DAT_00a3e9a0;   // and at first
extern "C" unsigned __int64 DAT_00a3e830;   // a message that must arrive was last sent
extern "C" unsigned __int64 DAT_00a3e838;   // and any
extern "C" int DAT_00a3e840;            // the ticks until the next
extern "C" __int64 DAT_00a3e760;        // how long a turn asked for again may wait
extern "C" __int64 DAT_00a3e768;        // an order
extern "C" __int64 DAT_00a3e770;        // and a new one
extern "C" unsigned __int64 DAT_00a3e778;   // the least between two messages that must arrive
extern "C" __int64 DAT_00a3e9c8;        // and between any
extern "C" unsigned __int64 DAT_00a3e808;   // how long a new one to decide is waited for
extern "C" unsigned __int64 DAT_00a3e810;   // the first turn
extern "C" unsigned __int64 DAT_00a3e818;   // and any other

extern "C" LSType_00715ff0 DAT_00a3e8c0;    // the text shown at the turn's end
extern "C" int __stdcall FUN_00657b80(const WCHAR *text);   // a text that ends the game, 0 for none
extern "C" int __stdcall FUN_00657c20(const WCHAR *text, int lasting);
extern "C" int __stdcall FUN_0067d650(int a);

// A file sent among the machines (0x2c bytes, counted)
class Class_0075a82c {
public:
    virtual Class_0075a82c *FUN_00697220(unsigned flags);    // the deleting destructor

    int field_4;                    // the references
    LSType_00715ff0 field_8;
    LSType_00715ff0 field_c;
    FILETIME field_10;              // when it last went on
    int field_18;                   // its number
    int field_1c;                   // the message on its way, -1 when it's received
    int field_20;
    int field_24;                   // the parts so far, -1 when it's done
    DWORD field_28;                 // the machine
    __forceinline void less()
    {
        if (--field_4 == 0)
            FUN_00697220(1);
    }
};
extern "C" Class_0075a82c **DAT_00a3e78c;
extern "C" int DAT_00a3e790;            // how many
// A part of one received; and one told of as over, whether it's all there
extern "C" int __stdcall FUN_006978a0(Class_0075a82c *file, const BYTE *part, int size);
extern "C" int __stdcall FUN_00640f10(int number, DWORD machine, int done);

// A machine's orders kept aside (src/turns.h has the queue): only its SetSize here
class Class_006a0cc0 {
public:
    void FUN_006a0cc0(int size, int grow, int release);

    const Vftable *field_0;
};
extern "C" Class_006a0cc0 DAT_00a3e7e0;

// DirectPlay's own messages, as it documents them
struct Message {
    DWORD type;
};
enum {
    MESSAGE_CREATED = 3,
    MESSAGE_DESTROYED = 5,
    MESSAGE_HOST = 0x101,           // this machine is the session's host from now on
    MESSAGE_DATA = 0x102,           // a machine's data was set
    MESSAGE_CHAT = 0x109,
    MESSAGE_SENT = 0x10d,           // one of the messages sent went, or failed
};
struct MachineMessage : Message {
    DWORD kind;                     // 1: a player, not a group
    DWORD id;
    int field_c[5];
    const WCHAR *name;              // when it's created
    int field_24[3];
    DWORD flags;                    // when it's destroyed: 0x100 for the server's player
};
struct DataMessage : Message {
    DWORD kind;
    DWORD id;
};
struct ChatText {
    DWORD size;
    DWORD flags;
    const WCHAR *text;
};
struct ChatMessage : Message {
    int field_4[4];
    const ChatText *chat;
};
struct SentMessage : Message {
    DWORD from;
    DWORD to;
    int field_c[4];
    int number;
    long result;
};

extern "C" unsigned __int64 DAT_00a3e9e0;   // when the data was last set
extern "C" HANDLE DAT_00a3e8d8;         // held by who uses the others' lines
extern "C" LSClass_00751158 DAT_00a3e8e0;
// The next file to go on with, or 0; its next part sent: 0 nothing more, 1 sent, less when it failed
extern "C" Class_0075a82c *__stdcall FUN_006973a0();
extern "C" int __stdcall FUN_006976e0(Class_0075a82c *file);
extern "C" void __stdcall FUN_005e4480(int machine, int value);  // does nothing

// What a turn does, set by whether this machine decides
extern "C" int (__stdcall *DAT_00a3e924)(const Message *message, int size);  // DirectPlay's own messages
extern "C" int (__stdcall *DAT_00a3e920)(const BYTE *message, int size, DWORD from);
extern "C" int (__stdcall *DAT_00a3e91c)(BYTE **message, int *size, int *room);
extern "C" int (__stdcall *DAT_00a3e918)();
extern "C" int (__stdcall *DAT_00a3e914)();
extern "C" int (__stdcall *DAT_00a3e910)();
extern "C" int (__stdcall *DAT_00a3e90c)(BYTE machine);
extern "C" int __stdcall FUN_0069b640(const Message *message, int size);

// --- what all of it uses -----------------------------------------------------

static __forceinline unsigned __int64 time_now()
{
    SYSTEMTIME time;
    unsigned __int64 now;
    GetSystemTime(&time);
    SystemTimeToFileTime(&time, (FILETIME *)&now);
    return now;
}

static __forceinline int read_int(const BYTE *from) { return *(const int *)from; }
static __forceinline void write_int(BYTE *to, int value) { *(int *)to = value; }

// A number is kept as -1 less it while the orders are to be sent
static __forceinline int number_of(int number) { return number < 0 ? -1 - number : number; }

// How many ticks the game is behind
static __forceinline int ticks_late()
{
    if (FUN_006f3060() > DAT_00759f18)
        return (int)((FUN_006f3060() - DAT_00759f18) / DAT_00759f10);
    return 0;
}

static __forceinline BYTE machine_number(DWORD id)
{
    for (int i = 0; i < DAT_00a3e9e8.field_8; i++)
        if (DAT_00a3e9e8.field_4[i].field_0 == id)
            return DAT_00a3e9e8.field_4[i].field_18;
    return 0xff;
}
static __forceinline BYTE own_number() { return machine_number(DAT_00a3ea14); }

// The next message no later than so long after the last
#define SEND_WITHIN(wait)                                       \
    if (DAT_00a3e838 > time_now() - DAT_00a3e9c8 + (wait))         \
        DAT_00a3e838 = time_now() - DAT_00a3e9c8 + (wait);

static __forceinline void heard_now() { DAT_00a3e9a0 = DAT_00a3e828 = time_now(); }

static __forceinline bool goes_on() { return WaitForSingleObject(DAT_00759f24.field_0, 0) == WAIT_OBJECT_0; }
static __forceinline void go_on() { SetEvent(DAT_00759f24.field_0); }

// MFC's RemoveAt and InsertAt
static __forceinline void remove_at(Class_0064d910 *array, int index, int count)
{
    int moved = array->field_8 - (index + count);
    if (moved)
        memcpy(&array->field_4[index], &array->field_4[index + count], moved * sizeof(Type_0064d910));
    array->field_8 -= count;
}
static __forceinline void insert_at(Class_0064d910 *array, int index, const Type_0064d910 &one)
{
    if (index < array->field_8) {
        int size = array->field_8;
        array->FUN_0064d910(size + 1, -1, 1);
        FUN_0071eb10(&array->field_4[index + 1], &array->field_4[index],
                (size - index) * sizeof(Type_0064d910));
        memset(&array->field_4[index], 0, sizeof(Type_0064d910));
    } else {
        array->FUN_0064d910(index + 1, -1, 1);
    }
    array->field_4[index] = one;
}
static __forceinline void make_sizes(Class_0072b6a0 *sizes)
{
    construct_array(sizes);
    set_vftable(sizes, &Class_0072b6b0::vftable);
}
static __forceinline void free_sizes(Class_0072b6a0 *sizes)
{
    set_vftable(sizes, &Class_0072b6b0::vftable);
    if (sizes->field_4)
        FUN_0071e2bc(sizes->field_4);
}
static __forceinline void remove_file(int index)
{
    int moved = DAT_00a3e790 - (index + 1);
    if (DAT_00a3e78c[index])
        DAT_00a3e78c[index]->less();
    if (moved)
        memcpy(&DAT_00a3e78c[index], &DAT_00a3e78c[index + 1], moved * sizeof(Class_0075a82c *));
    DAT_00a3e790--;
}

static __forceinline void remove_machine(int index)
{
    int moved = DAT_00a3e9e8.field_8 - (index + 1);
    DAT_00a3e9e8.field_4[index].field_4.destroy();
    if (moved)
        memcpy(&DAT_00a3e9e8.field_4[index], &DAT_00a3e9e8.field_4[index + 1], moved * sizeof(Type_0068fbf0));
    DAT_00a3e9e8.field_8--;
    DAT_00a3e9dc = 1;
}

static __forceinline BYTE *copy_of(const BYTE *data, int size)
{
    BYTE *copy = (BYTE *)FUN_006f32e0(size);
    memcpy(copy, data, size);
    return copy;
}

// The last turn that not all machines have, or -1
static __forceinline int last_missing()
{
    int i;
    for (i = DAT_00a3e8ac.field_8 - 1; i >= 0; i--)
        if (DAT_00a3e8ac.field_4[i].field_a != 0xffff)
            break;
    return i;
}

// The text at the turn's end shown
static __forceinline void show_text()
{
    if (DAT_00a3ea10 & TURNS_TEXT) {
        DAT_00a3ea10 &= ~TURNS_TEXT;
        FUN_00657b80(DAT_00a3e8c0.field_0->field_c);
    }
}

// Room for so many bytes more in a message; where they go
static __forceinline int make_room(BYTE **message, int *size, int *room, int more)
{
    if ((unsigned)*room < (unsigned)(*size + more)) {
        BYTE *larger = (BYTE *)FUN_006f32e0(*size + more);
        if (*message) {
            memcpy(larger, *message, *size);
            FUN_0071e2bc(*message);
        }
        *room = *size + more;
        *message = larger;
    }
    int at = *size;
    *size += more;
    return at;
}

// Orders and turns are sent in groups with one number: their sizes, less 0
// for those that were sent before
static __forceinline void group_sizes(Class_0064d910 *array, int each, Class_0072b6a0 *sizes,
                                      unsigned *total)
{
    int size = 0;
    int number = INT_MAX;
    for (int i = 0; i < array->field_8; i++) {
        if (array->field_4[i].field_0 != number) {
            if (size)
                sizes->add_sized(number < 0 ? size : -size);
            if (number < 0)
                *total += size;
            number = array->field_4[i].field_0;
            size = 8;
        }
        size += each + array->field_4[i].field_10;
    }
    if (size) {
        sizes->add_sized(number < 0 ? size : -size);
        if (number < 0)
            *total += size;
    }
}

// While a message is small, the last of them are sent again with it
static __forceinline void send_again(Class_0064d910 *array, Class_0072b6a0 *sizes, unsigned *total)
{
    int group;
    if (*total > 8 && (int)*total < 0x200) {
        int i = array->field_8 - 1;
        for (group = sizes->field_8 - 1; group >= 0; group--) {
            int again = sizes->field_4[group] < 0 && (int)(*total - sizes->field_4[group]) < 0x200;
            int number = array->field_4[i].field_0;
            for (; i >= 0 && number == array->field_4[i].field_0; i--)
                if (again)
                    array->field_4[i].field_0 = -1 - array->field_4[i].field_0;
            if (again) {
                sizes->field_4[group] = -sizes->field_4[group];
                *total += sizes->field_4[group];
            }
        }
    }
    for (group = sizes->field_8 - 1; group >= 0; group--)
        if (sizes->field_4[group] < 0)
            sizes->remove_at(group);
}

// The state's message with a number sent to all or one, and sure to arrive
static __forceinline void send_state(DWORD to, int state, int number)
{
    int message[4];
    message[0] = sizeof(message);
    message[1] = PART_STATE;
    message[2] = state;
    message[3] = number;
    DAT_00a3ea00->Send(DAT_00a3ea14, to, 1, (const BYTE *)message, sizeof(message));
}

// A part of a file, from a machine
static __forceinline void take_file(const BYTE *part, int size, DWORD from)
{
    int i;
    for (i = DAT_00a3e790 - 1; i >= 0; i--)
        if (DAT_00a3e78c[i]->field_18 == read_int(part) && DAT_00a3e78c[i]->field_28 == from
            && DAT_00a3e78c[i]->field_1c == -1)
            break;
    if (i >= 0) {
        int more = FUN_006978a0(DAT_00a3e78c[i], part + 4, size - 4);
        if (!more || DAT_00a3e78c[i]->field_24 == -1) {
            FUN_00640f10(DAT_00a3e78c[i]->field_18, from, DAT_00a3e78c[i]->field_24 == -1);
            remove_file(i);
        }
    }
}

// --- who is waited for --------------------------------------------------------

extern "C" const DWORD LSDAT_00771068[16];  // the colours the players are named in
extern "C" const char DAT_007536ac[];   // the texts' keys
extern "C" const char DAT_007536c4[];
extern "C" const char DAT_007536e4[];
extern "C" void __cdecl FUN_00407fa0(LSType_00715ff0 *out, const char *key, ...);

// The seconds left of a wait
static __forceinline int seconds_left(unsigned __int64 since, unsigned __int64 wait)
{
    if (time_now() >= since + wait)
        return 0;
    return (int)((since - time_now() + wait) / 10000000);
}

// Who is waited for, and how long yet, shown
extern "C" void FUN_0068e3c0()
{
    LSType_00715ff0 text;
    text.init();
    if (DAT_00a3ea10 & TURNS_STOPPED || DAT_00a3e99c == 0xfe) {
        look_up_text(&text, DAT_007536ac);
    } else if (DAT_00a3e99c == 0xff) {
        text.assign(LSDAT_0077ae2c);
    } else if (DAT_00a3e99c < 16) {
        if (DAT_00767a6c[DAT_00a3e99c]) {
            int left = seconds_left(DAT_00a3e9a0, DAT_00a3e818);
            FUN_00407fa0(&text, DAT_007536c4, LSDAT_00771068[DAT_00a3e99c],
                         DAT_00767a6c[DAT_00a3e99c]->FUN_0046de30(), left);
        }
    } else {
        FUN_00407fa0(&text, DAT_007536e4, seconds_left(DAT_00a3e9a0, DAT_00a3e810));
    }
    FUN_00657c20(text.field_0->field_c, 0);
    text.release();
}

// --- a machine that follows ----------------------------------------------------

extern "C" int __stdcall FUN_0069e210(int turn);
extern "C" int __stdcall FUN_0069dca0();

// A message, or a part of one, received from a machine
extern "C" int __stdcall FUN_0069a0d0(const BYTE *message, int size, DWORD from)
{
    int code = read_int(message);
    message += 4;
    size -= 4;
    if (from != DAT_00a3ea18 && DAT_00a3ea10 & TURNS_STOPPED) {
        DAT_00a3ea10 |= TURNS_WAITING;
        DAT_00a3ea18 = from;
        heard_now();
    }
    if (code >= 0) {
        // A turn's orders
        int i;
        for (i = 0; i < DAT_00a3e8ac.field_8; i++)
            if (code <= DAT_00a3e8ac.field_4[i].field_0)
                break;
        if ((i == DAT_00a3e8ac.field_8 && code >= DAT_00a3e84c
             || i < DAT_00a3e8ac.field_8 && code < DAT_00a3e8ac.field_4[i].field_0)
            && size > 0) {
            Type_0064d910 orders;
            orders.field_0 = code;
            for (int at = 0; at < size; i++) {
                orders.field_10 = read_int(message + at) - 9;
                orders.field_4 = read_int(message + at + 4);
                orders.field_8 = message[at + 8];
                if (!(DAT_00a3ea10 & (TURNS_PAUSED | TURNS_WAITING)))
                    ticks_late();
                orders.field_8 &= 0xf;
                orders.field_c = orders.field_10
                                     ? copy_of(message + at + 9, orders.field_10) : 0;
                insert_at(&DAT_00a3e8ac, i, orders);
                at += 9 + orders.field_10;
                if (orders.field_8 == own_number()) {
                    // Its own have come back
                    int own;
                    for (own = 0; own < DAT_00a3e898.field_8; own++)
                        if (number_of(DAT_00a3e898.field_4[own].field_0) == orders.field_4)
                            break;
                    if (own < DAT_00a3e898.field_8) {
                        if (DAT_00a3e898.field_4[own].field_10)
                            FUN_0071e2bc(DAT_00a3e898.field_4[own].field_c);
                        remove_at(&DAT_00a3e898, own, 1);
                    }
                }
            }
        }
        if (!goes_on() && DAT_00a3e850 < DAT_00a3e8ac.field_8
            && DAT_00a3e8ac.field_4[DAT_00a3e850].field_0 == DAT_00a3e84c) {
            go_on();
            ticks_late();
            FUN_0040b3a0(DAT_00752e5c, DAT_00752e64);
        }
    } else if (code == PART_HAVE) {
        // The turns before one aren't needed any more
        int count;
        for (count = 0; count < DAT_00a3e8ac.field_8; count++) {
            if (read_int(message) < DAT_00a3e8ac.field_4[count].field_0)
                break;
            if (DAT_00a3e8ac.field_4[count].field_10)
                FUN_0071e2bc(DAT_00a3e8ac.field_4[count].field_c);
        }
        DAT_00a3e850 -= count;
        remove_at(&DAT_00a3e8ac, 0, count);
        DAT_00a3e99c = message[4];
        FUN_0068e3c0();
    } else if (code == PART_FILE) {
        take_file(message, size, from);
    } else if (code == PART_STATE) {
        switch (read_int(message)) {
        case STATE_NEW:
            DAT_00a3ea10 |= TURNS_STOPPED | TURNS_WAITING;
            DAT_00a3ea18 = from;
            heard_now();
            FUN_0069e210(read_int(message + 4));
            break;
        case STATE_ALL:
            DAT_00a3e99c = 0xff;
            DAT_00a3ea10 &= ~(TURNS_STOPPED | TURNS_WAITS);
            FUN_0068e3c0();
        case STATE_WAITS:
            if (!(DAT_00a3ea10 & TURNS_WAITING) || DAT_00a3ea10 & TURNS_WAITED_FOR
                || DAT_00a3e854[0] != read_int(message + 4)) {
                DAT_00a3e854[0] = read_int(message + 4);
                DAT_00a3ea10 &= ~(TURNS_WAITS | TURNS_WAITED_FOR);
                if (!(DAT_00a3ea10 & TURNS_WAITING))
                    heard_now();
                DAT_00a3ea10 |= TURNS_WAITING;
            }
            break;
        }
    } else if (code == PART_AGAIN) {
        // Orders of its own
        if (message[0] == own_number()) {
            const BYTE *wanted = message + 1;
            for (unsigned count = (unsigned)size >> 2; count; count--, wanted += 4) {
                for (int i = 0; i < DAT_00a3e898.field_8; i++) {
                    if (read_int(wanted) <= DAT_00a3e898.field_4[i].field_0) {
                        if (DAT_00a3e898.field_4[i].field_0 != read_int(wanted))
                            break;
                        DAT_00a3e898.field_4[i].field_0 = -1 - DAT_00a3e898.field_4[i].field_0;
                        SEND_WITHIN(DAT_00a3e768)
                    }
                }
            }
        }
    } else if (code == PART_SEVERAL) {
        while (size) {
            int part = read_int(message);
            FUN_0069a0d0(message + 4, part - 4, from);
            message += part;
            size -= part;
        }
    }
    return 1;
}

// The next message to the one that decides, put after what's in one; whether
// it must arrive
extern "C" int __stdcall FUN_0069a900(BYTE **message, int *size, int *room)
{
    int sure = 0;
    unsigned more = 0;
    Class_0072b6a0 sizes;
    make_sizes(&sizes);
    group_sizes(&DAT_00a3e898, 4, &sizes, &more);
    if (DAT_00a3ea10 & TURNS_WAITED_FOR)
        more += 12;
    if (DAT_00a3ea10 & TURNS_PAUSE_ASKED && !(DAT_00a3ea10 & TURNS_PAUSED)
        || !(DAT_00a3ea10 & TURNS_PAUSE_ASKED) && DAT_00a3ea10 & TURNS_PAUSED)
        more += 13;
    // The turns that should have come
    int ahead = ticks_late() - 2 + DAT_00a3e844;
    if (DAT_00a3e7d8 > DAT_00a3e9d4)
        ahead += DAT_00a3e7d8 / 2;
    int most = DAT_00740f20 * DAT_00a3e9c0;
    if (most < DAT_00a3e758 * DAT_00a3e9d4)
        most = DAT_00a3e758 * DAT_00a3e9d4;
    if (ahead > most)
        ahead = most;
    ahead += DAT_00a3e84c * DAT_00a3e9d4;
    if (DAT_00a3ea10 & (TURNS_PAUSED | TURNS_WAITING) && ahead >= DAT_00a3e854[0] * DAT_00a3e9d4)
        ahead = (DAT_00a3e854[0] + 1) * DAT_00a3e9d4;
    int missing = 0;
    int turn = DAT_00a3e84c;
    int i;
    for (i = DAT_00a3e850; turn < ahead / DAT_00a3e9d4 && i < DAT_00a3e8ac.field_8; turn++, i++) {
        if (DAT_00a3e8ac.field_4[i].field_0 != turn) {
            missing++;
            i--;
        }
    }
    if (ahead / DAT_00a3e9d4 - turn > 0)
        missing += ahead / DAT_00a3e9d4 - turn;
    if (missing > 0)
        more += 8 + missing * 4;
    send_again(&DAT_00a3e898, &sizes, &more);
    more += 16;
    if (more == 8 + 16 && time_now() < DAT_00a3e838 + DAT_00a3e9c8) {
        free_sizes(&sizes);
        return 0;
    }
    int at = make_room(message, size, room, more);
    int number = 0;
    for (i = 0; i < DAT_00a3e898.field_8; i++) {
        if (DAT_00a3e898.field_4[i].field_0 < 0) {
            if (DAT_00a3e898.field_4[i].field_0 != number) {
                write_int(*message + at, sizes.field_4[0]);
                write_int(*message + at + 4,
                          DAT_00a3e898.field_4[i].field_0 == INT_MIN
                              ? DAT_00a3e848++ : -1 - DAT_00a3e898.field_4[i].field_0);
                at += 8;
                sizes.remove_at(0);
                number = DAT_00a3e898.field_4[i].field_0;
            }
            write_int(*message + at, DAT_00a3e898.field_4[i].field_10 + 4);
            memcpy(*message + at + 4, DAT_00a3e898.field_4[i].field_c, DAT_00a3e898.field_4[i].field_10);
            at += 4 + DAT_00a3e898.field_4[i].field_10;
            DAT_00a3e898.field_4[i].field_0 = DAT_00a3e898.field_4[i].field_0 == INT_MIN
                                              ? DAT_00a3e848 - 1 : -1 - DAT_00a3e898.field_4[i].field_0;
        }
    }
    if (DAT_00a3ea10 & TURNS_WAITED_FOR) {
        write_int(*message + at, 12);
        write_int(*message + at + 4, PART_STATE);
        write_int(*message + at + 8, STATE_WAITS);
        at += 12;
    }
    if (DAT_00a3ea10 & TURNS_PAUSE_ASKED && !(DAT_00a3ea10 & TURNS_PAUSED)
        || !(DAT_00a3ea10 & TURNS_PAUSE_ASKED) && DAT_00a3ea10 & TURNS_PAUSED) {
        write_int(*message + at, 13);
        write_int(*message + at + 4, PART_STATE);
        write_int(*message + at + 8, STATE_PAUSE);
        (*message)[at + 12] = (DAT_00a3ea10 & TURNS_PAUSE_ASKED) != 0;
        at += 13;
    }
    write_int(*message + at, 16);
    write_int(*message + at + 4, PART_HAVE);
    write_int(*message + at + 8, DAT_00a3e84c - 1);
    write_int(*message + at + 12, DAT_00a3e848 - 1);
    at += 16;
    if (DAT_00a3ea10 & TURNS_WAITING && DAT_00a3e84c == DAT_00a3e854[0]) {
        sure = 1;
        DAT_00a3ea10 |= TURNS_WAITS;
    }
    if (at != *size) {
        write_int(*message + at, *size - at);
        write_int(*message + at + 4, PART_AGAIN);
        at += 8;
        turn = DAT_00a3e84c;
        for (i = DAT_00a3e850; turn < ahead / DAT_00a3e9d4 && i < DAT_00a3e8ac.field_8; turn++, i++) {
            if (DAT_00a3e8ac.field_4[i].field_0 != turn) {
                write_int(*message + at, turn);
                at += 4;
                i--;
            }
        }
        for (; turn < ahead / DAT_00a3e9d4; turn++) {
            write_int(*message + at, turn);
            at += 4;
        }
    }
    if ((sure || DAT_00a3e99c != 0xff || DAT_00a3ea10 & (TURNS_PAUSED | TURNS_PAUSE_ASKED))
        && time_now() - DAT_00a3e830 > DAT_00a3e778) {
        free_sizes(&sizes);
        return 1;
    }
    free_sizes(&sizes);
    return 0;
}

// The next turn's orders carried out
extern "C" int __stdcall FUN_0069b030()
{
    if (DAT_00a3ea10 & TURNS_PAUSED) {
        if (DAT_00767a68)
            DAT_00767a68->FUN_0048f4d0(1);
        DAT_00a3e854[0] = DAT_00a3e84c;
        DAT_00a3ea10 &= ~(TURNS_PAUSED | TURNS_PAUSE_ASKED);
        if (!(DAT_00a3ea10 & TURNS_WAITING))
            heard_now();
        DAT_00a3ea10 |= TURNS_WAITING;
        DAT_00a3e7e0.FUN_006a0cc0(0, -1, 1);
    }
    if (DAT_00a3e99c != 0xff) {
        DAT_00a3e99c = 0xff;
        FUN_0068e3c0();
    }
    for (; DAT_00a3e850 < DAT_00a3e8ac.field_8; DAT_00a3e850++) {
        Type_0064d910 *orders = &DAT_00a3e8ac.field_4[DAT_00a3e850];
        if (orders->field_0 != DAT_00a3e84c)
            break;
        if (orders->field_10 && DAT_00767a68)
            DAT_00767a68->FUN_004925a0(orders->field_c, orders->field_10, orders->field_8 & 0xf);
    }
    if (DAT_00a3ea10 & TURNS_WAITING && DAT_00a3e84c == DAT_00a3e854[0] - 1) {
        if (DAT_00a3e838 > time_now() + (DAT_00a3e770 - DAT_00a3e9c8))
            DAT_00a3e838 = time_now() + (DAT_00a3e770 - DAT_00a3e9c8);
    }
    if (DAT_00a3ea10 & TURNS_WAITING && DAT_00a3e84c == DAT_00a3e854[0]) {
        DAT_00a3ea10 &= ~TURNS_WAITING;
        WaitForSingleObject(DAT_00a3e9ac, DAT_00a3e7d8);
        DAT_00759f20 = 1;
    }
    DAT_00a3e84c++;
    return 1;
}

// A tick: the game stopped before a turn that hasn't come
extern "C" int __stdcall FUN_0069b280()
{
    int turn = DAT_00a3e84c;
    int i;
    for (i = DAT_00a3e850; i < DAT_00a3e8ac.field_8; i++) {
        if (DAT_00a3e8ac.field_4[i].field_0 == turn)
            turn++;
        else if (DAT_00a3e8ac.field_4[i].field_0 >= turn)
            break;
    }
    if (turn > DAT_00a3e84c
        && (turn - DAT_00a3e84c - 1) * DAT_00a3e9d4 + DAT_00a3e844 > DAT_00a3e7d8 + 2)
        FUN_0040b3a0(DAT_00752e60, DAT_00752e68);
    // How many should have come, which nothing uses
    int ahead = ticks_late() - 2 + (DAT_00a3e9d4 * DAT_00a3e84c - DAT_00a3e844);
    if (DAT_00a3e7d8 > DAT_00a3e9d4)
        ahead += DAT_00a3e7d8 / 2;
    if (DAT_00a3ea10 & (TURNS_PAUSED | TURNS_WAITING) && ahead >= DAT_00a3e854[0] * DAT_00a3e9d4)
        ahead = (DAT_00a3e854[0] + 1) * DAT_00a3e9d4;
    for (turn = DAT_00a3e84c, i = DAT_00a3e850;
         turn < ahead / DAT_00a3e9d4 && i < DAT_00a3e8ac.field_8; turn++, i++)
        if (DAT_00a3e8ac.field_4[i].field_0 != turn)
            i--;
    if (DAT_00a3e844 == 2
        && (DAT_00a3e850 >= DAT_00a3e8ac.field_8
            || DAT_00a3e8ac.field_4[DAT_00a3e850].field_0 != DAT_00a3e84c)) {
        ResetEvent(DAT_00759f24.field_0);
        heard_now();
        DAT_00a3e840 = 0;
        SetEvent(DAT_00a3e9a8);
    }
    return 1;
}

// Whether the one that decides is still there: the game ends without it
extern "C" int __stdcall FUN_0069b450(int a)
{
    Type_006fe590 unused;
    unused.init();
    if ((DAT_00a3ea10 & 0xf) == 0xd) {
        unsigned __int64 wait = DAT_00a3e84c == 1 ? DAT_00a3e810 : DAT_00a3e818;
        if (time_now() - DAT_00a3e828 > wait / 100 && !(DAT_00a3ea10 & TURNS_PAUSED) && !goes_on()
            && DAT_00a3e99c == 0xff) {
            DAT_00a3e99c = machine_number(DAT_00a3ea18);
            if (DAT_00a3e99c == 0xff)
                DAT_00a3e99c = 0xfe;
        }
        FUN_0068e3c0();
        wait = DAT_00a3ea10 & TURNS_STOPPED ? DAT_00a3e808 : DAT_00a3e84c == 1 ? DAT_00a3e810 : DAT_00a3e818;
        if (time_now() - DAT_00a3e828 > wait && !(DAT_00a3ea10 & TURNS_PAUSED) && !goes_on()) {
            FUN_00657b80(0);
            unused.release();
            return 0;
        }
    }
    unused.release();
    return 1;
}

// A line from another machine kept until the console takes it
static __forceinline void take_line(const ChatMessage *message)
{
    const WCHAR *text = message->chat->text;
    WaitForSingleObject(DAT_00a3e8d8, INFINITE);
    int index = DAT_00a3e8e0.field_8;
    if (index >= DAT_00a3e8e0.field_8)
        DAT_00a3e8e0.FUN_004095a0(index + 1, -1, 1);
    DAT_00a3e8e0.field_4[index].assign(text);
    ReleaseSemaphore(DAT_00a3e8d8, 1, 0);
}

// A part of a file went: the next one is sent, or another file's
static __forceinline void part_sent(const SentMessage *message)
{
    int i;
    for (i = DAT_00a3e790 - 1; i >= 0; i--)
        if (message->number == DAT_00a3e78c[i]->field_1c && DAT_00a3e78c[i]->field_28 == message->to)
            break;
    if (i < 0)
        return;
    if (message->result) {
        FUN_00640f10(DAT_00a3e78c[i]->field_18, DAT_00a3ea14, 0);
    } else {
        int more = FUN_006976e0(DAT_00a3e78c[i]);
        if (more < 0)
            FUN_00640f10(DAT_00a3e78c[i]->field_18, DAT_00a3ea14, 0);
        else if (more == 0)
            FUN_00640f10(DAT_00a3e78c[i]->field_18, DAT_00a3ea14, 1);
        if (more > 0)
            return;
    }
    if (i < DAT_00a3e790)
        remove_file(i);
    while (Class_0075a82c *file = FUN_006973a0()) {
        if (FUN_006976e0(file) < 0) {
            FUN_00640f10(file->field_18, DAT_00a3ea14, 0);
            for (i = 0; i < DAT_00a3e790; i++) {
                if (DAT_00a3e78c[i] == file) {
                    if (i < DAT_00a3e790)
                        remove_file(i);
                    break;
                }
            }
        }
    }
}

// A machine's data, into 0x104 bytes; how many there are, or 0
static __forceinline DWORD machine_data(DWORD id, BYTE *data)
{
    DWORD size = 0x104;
    long result = DAT_00a3ea00->GetPlayerData(id, data, &size, 0);
    time_now();
    return result == 0 || result == (long)0x8877001e ? size : 0;
}

// The data read: two numbers, and after 0x80 a third
static __forceinline Class_0073d0a0 *memory_stream(BYTE *data, int size)
{
    Class_0073d0a0 *memory = (Class_0073d0a0 *)FUN_006f32e0(sizeof(Class_0073d0a0));
    if (memory)
        memory = memory->FUN_006f5250(&data, &size, 0x6001, -1, 0);
    return memory;
}

// One of DirectPlay's own messages, to a machine that follows
extern "C" int __stdcall FUN_00699b70(const Message *message, int size)
{
    Type_006fe590 unused;
    unused.init();
    int i;
    switch (message->type) {
    case MESSAGE_HOST:
        if (DAT_00a3ea10 & TURNS_RUNNING) {
            int result = FUN_0069dca0();
            unused.release();
            return result;
        }
        break;
    case MESSAGE_DESTROYED: {
        const MachineMessage *gone = (const MachineMessage *)message;
        if (gone->kind != 1)
            break;
        if (DAT_00a3ea10 & TURNS_RUNNING && machine_number(gone->id) != 0xff) {
            DAT_00a3ea1c |= 1 << machine_number(gone->id);
            if (gone->id == DAT_00a3ea18
                || gone->flags == 0x100 && machine_number(gone->id) != 0xff) {
                DAT_00a3ea10 |= TURNS_STOPPED;
                FUN_0068e3c0();
            }
            for (i = DAT_00a3e9e8.field_8 - 1; i >= 0; i--)
                if (DAT_00a3e9e8.field_4[i].field_0 == gone->id)
                    break;
            if (i >= 0) {
                if (gone->id == DAT_00a3ea18)
                    DAT_00a3e820 = DAT_00a3e9e8.field_4[i].field_18;
                remove_machine(i);
            }
        }
        if (DAT_00a3ea14 == gone->id)
            FUN_00657b80(0);
        break;
    }
    case MESSAGE_DATA: {
        DWORD id = ((const DataMessage *)message)->id;
        BYTE data[0x104];
        int kind;
        int number;
        if (id != 1 && machine_number(id) != 0xff) {
            if (id == DAT_00a3ea14)
                break;
            for (i = 0; i < DAT_00a3e9e8.field_8; i++) {
                if (DAT_00a3e9e8.field_4[i].field_0 == ((const DataMessage *)message)->id) {
                    DWORD count = machine_data(DAT_00a3e9e8.field_4[i].field_0, data);
                    if (count) {
                        Class_0073cfb0 stream;
                        stream.FUN_006eee00(memory_stream(data, count));
                        stream.FUN_006f4590(&number, sizeof number);
                        stream.FUN_006f4590(&kind, sizeof kind);
                        if (kind == 0x80) {
                            int value = 0;
                            stream.FUN_006f4590(&value, sizeof value);
                            FUN_005e4480(i, value);
                        }
                        stream.FUN_006eeed0();
                        break;
                    }
                }
            }
            break;
        }
        if (id == 1) {
            // The session's own, read and not used
            DWORD count = 0x104;
            if (DAT_00a3ea00->GetPlayerData(1, data, &count, 0) == 0) {
                kind = -1;
                number = -1;
                Class_0073cfb0 stream;
                stream.FUN_006eee00(memory_stream(data, count));
                stream.FUN_006f4590(&number, sizeof number);
                stream.FUN_006f4590(&kind, sizeof kind);
                stream.FUN_006eeed0();
            }
        }
        DAT_00a3e9dc = 1;
        DAT_00a3e9e0 = time_now();
        time_now();
        break;
    }
    case MESSAGE_CHAT:
        take_line((const ChatMessage *)message);
        break;
    case MESSAGE_SENT:
        part_sent((const SentMessage *)message);
        break;
    }
    unused.release();
    return 1;
}

// --- the machine that decides ---------------------------------------------------

// The game goes on for all, once every machine has told what it has
static __forceinline int all_heard()
{
    int i;
    for (i = 0; i < 16; i++)
        if (DAT_00a3e854[i] == INT_MIN)
            break;
    return i == 16;
}

// A turn that all machines have thrown away; the game may go on after the last
static __forceinline void turn_done(int index)
{
    if (DAT_00a3e8ac.field_4[index].field_c)
        FUN_0071e2bc(DAT_00a3e8ac.field_4[index].field_c);
    remove_at(&DAT_00a3e8ac, index, 1);
    if (DAT_00a3ea10 & TURNS_WAITING) {
        int last = last_missing();
        if (last < 0) {
            show_text();
            if (!(DAT_00a3ea10 & TURNS_PAUSED)) {
                DAT_00a3ea10 &= ~TURNS_WAITED_FOR;
                go_on();
            }
        }
    }
}

// What a machine that followed another tells this one, which decides now: the
// turns it has, and its orders
extern "C" int __stdcall FUN_0069e7f0(const BYTE *message, int size, BYTE machine)
{
    Type_0064d910 orders;
    int part = read_int(message);
    int number = read_int(message + 4);
    size -= part;
    part -= 8;
    message += 8;
    while (number != -1) {
        int i;
        for (i = 0; i < DAT_00a3e8ac.field_8; i++)
            if (number <= DAT_00a3e8ac.field_4[i].field_0)
                break;
        if ((i == DAT_00a3e8ac.field_8 && number >= DAT_00a3e84c
             || i < DAT_00a3e8ac.field_8 && number < DAT_00a3e8ac.field_4[i].field_0)
            && part > 0) {
            Type_0064d910 turn;
            turn.field_0 = number;
            for (int at = 0; at < part;) {
                turn.field_10 = read_int(message + at) - 9;
                turn.field_4 = read_int(message + at + 4);
                turn.field_8 = message[at + 8] & 0xf;
                turn.field_c = turn.field_10 ? copy_of(message + at + 9, turn.field_10) : 0;
                insert_at(&DAT_00a3e8ac, i, turn);
                i++;
                int *next = &DAT_00a3e854[turn.field_8];
                if (*next != INT_MIN && *next != 0) {
                    int j;
                    for (j = 0; j < DAT_00a3e898.field_8; j++)
                        if (DAT_00a3e898.field_4[j].field_8 == turn.field_8)
                            break;
                    if (DAT_00a3e898.field_4[j].field_c)
                        FUN_0071e2bc(DAT_00a3e898.field_4[j].field_c);
                    remove_at(&DAT_00a3e898, j, 1);
                    (*next)++;
                }
                at += 9 + turn.field_10;
                DAT_00a3e84c = number + 1;
            }
        }
        message += part;
        part = read_int(message);
        number = read_int(message + 4);
        size -= part;
        part -= 8;
        message += 8;
    }
    number = read_int(message);
    size -= 4;
    int at = 4;
    DAT_00a3e854[machine] = number;
    orders.field_8 = machine;
    while (size) {
        orders.field_0 = number++;
        orders.field_10 = read_int(message + at) - 4;
        if (orders.field_10)
            orders.field_c = copy_of(message + at + 4, orders.field_10);
        DAT_00a3e898.add(orders);
        size -= 4 + orders.field_10;
        at += 4 + orders.field_10;
    }
    if (all_heard()) {
        DAT_00a3ea10 &= ~(TURNS_STOPPED | TURNS_NEW);
        DAT_00a3e828 = time_now();
        send_state(0, STATE_ALL, DAT_00a3e84c);
        DAT_00a3e99c = 0xff;
        FUN_0068e3c0();
        if (!(DAT_00a3ea10 & TURNS_PAUSED))
            go_on();
    }
    return 1;
}

// A message, or a part of one, received from a machine
extern "C" int __stdcall FUN_0069be20(const BYTE *message, int size, DWORD from)
{
    Type_0064d910 orders;
    int code = read_int(message);
    BYTE machine = machine_number(from);
    if (machine == 0xff)
        return 0;
    orders.field_8 = machine;
    message += 4;
    size -= 4;
    if (code >= 0) {
        // Its orders
        if (code >= DAT_00a3e854[machine]) {
            int i;
            int at = 0;
            for (i = 0; i < DAT_00a3e898.field_8; i++)
                if (code <= DAT_00a3e898.field_4[i].field_0 && DAT_00a3e898.field_4[i].field_8 == machine)
                    break;
            orders.field_0 = code;
            if (i != DAT_00a3e898.field_8 && code >= DAT_00a3e898.field_4[i].field_0) {
                // Known to be missing
                if (i >= DAT_00a3e898.field_8 || code != DAT_00a3e898.field_4[i].field_0
                    || DAT_00a3e898.field_4[i].field_10)
                    return 1;
                DAT_00a3e898.field_4[i].field_10 = read_int(message) - 4;
                DAT_00a3e898.field_4[i].field_c = (BYTE *)FUN_006f32e0(DAT_00a3e898.field_4[i].field_10);
                memcpy(DAT_00a3e898.field_4[i].field_c, message + 4, DAT_00a3e898.field_4[i].field_10);
                at = DAT_00a3e898.field_4[i].field_10 + 4;
                i++;
            }
            for (; at < size; i++) {
                orders.field_10 = read_int(message + at) - 4;
                orders.field_c = copy_of(message + at + 4, orders.field_10);
                insert_at(&DAT_00a3e898, i, orders);
                at += 4 + orders.field_10;
            }
        }
    } else if (code == PART_HAVE) {
        // The turns it has, and the orders it has sent
        for (int i = 0; i < DAT_00a3e8ac.field_8; i++) {
            if (read_int(message) < number_of(DAT_00a3e8ac.field_4[i].field_0))
                break;
            DAT_00a3e8ac.field_4[i].field_a |= 1 << machine;
            if (DAT_00a3e8ac.field_4[i].field_a == 0xffff) {
                turn_done(i);
                i--;
            }
        }
        if (!DAT_00a3e8ac.field_8 && !(DAT_00a3ea10 & TURNS_PAUSED) && !goes_on())
            go_on();
        orders.field_0 = read_int(message + 4);
        if (orders.field_0 >= DAT_00a3e854[machine]) {
            int j;
            for (j = 0; j < DAT_00a3e898.field_8; j++)
                if (DAT_00a3e898.field_4[j].field_8 == machine
                    && orders.field_0 <= DAT_00a3e898.field_4[j].field_0)
                    break;
            if (j == DAT_00a3e898.field_8) {
                orders.field_10 = 0;
                orders.field_c = 0;
                DAT_00a3e898.FUN_0064d910(j + 1, -1, 1);
                DAT_00a3e898.field_4[j] = orders;
                SEND_WITHIN(DAT_00a3e768)
            }
        }
    } else if (code == PART_FILE) {
        take_file(message, size, from);
    } else if (code == PART_STATE) {
        switch (read_int(message)) {
        case STATE_WAITS:
            DAT_00a3ea10 |= TURNS_WAITED_FOR;
            break;
        case STATE_PAUSE:
            // The state's own second byte, always 0, where what's sent is at 4
            if (message[1]) {
                DAT_00a3ea10 |= TURNS_PAUSED;
            } else if (DAT_00a3ea10 & TURNS_PAUSED) {
                DAT_00a3ea10 &= ~(TURNS_PAUSED | TURNS_PAUSE_ASKED);
                int last = last_missing();
                if (last < 0)
                    show_text();
                if (DAT_00a3ea10 & TURNS_WAITING || last >= 0) {
                    DAT_00a3ea10 |= TURNS_GO_ON;
                } else {
                    DAT_00a3ea10 &= ~TURNS_WAITED_FOR;
                    DAT_00759f20 = 1;
                    go_on();
                    if (DAT_00767a68)
                        DAT_00767a68->FUN_0048f4d0(1);
                }
            }
            break;
        case STATE_HAS:
            FUN_0069e7f0(message + 4, size - 4, machine);
            break;
        }
    } else if (code == PART_AGAIN) {
        int i = 0;
        for (unsigned count = (unsigned)size >> 2; count; count--, message += 4) {
            for (; i < DAT_00a3e8ac.field_8; i++) {
                if (number_of(DAT_00a3e8ac.field_4[i].field_0) >= read_int(message)) {
                    if (number_of(DAT_00a3e8ac.field_4[i].field_0) != read_int(message))
                        break;
                    if (DAT_00a3e8ac.field_4[i].field_0 >= 0)
                        DAT_00a3e8ac.field_4[i].field_0 = -1 - DAT_00a3e8ac.field_4[i].field_0;
                    SEND_WITHIN(DAT_00a3e760)
                }
            }
        }
    } else if (code == PART_SEVERAL) {
        while (size) {
            int part = read_int(message);
            FUN_0069be20(message + 4, part - 4, from);
            message += part;
            size -= part;
        }
    }
    return 1;
}

// The next message to all the others, put after what's in one; whether it
// must arrive
extern "C" int __stdcall FUN_0069c8b0(BYTE **message, int *size, int *room)
{
    unsigned more = 0;
    Class_0072b6a0 sizes;
    make_sizes(&sizes);
    group_sizes(&DAT_00a3e8ac, 9, &sizes, &more);
    if (DAT_00a3ea10 & TURNS_WAITING)
        more += 16;
    // The orders that haven't come, by machine
    int missing[16];
    int next[16];
    memset(missing, 0, sizeof(missing));
    memcpy(next, DAT_00a3e854, sizeof(next));
    int i;
    for (i = 0; i < DAT_00a3e898.field_8; i++) {
        int machine = DAT_00a3e898.field_4[i].field_8 & 0xf;
        if (number_of(DAT_00a3e898.field_4[i].field_0) > next[machine]) {
            i--;
            missing[machine]++;
            next[machine]++;
        } else {
            if (!DAT_00a3e898.field_4[i].field_10)
                missing[machine]++;
            next[machine] = number_of(DAT_00a3e898.field_4[i].field_0) + 1;
        }
    }
    for (i = 0; i < 16; i++)
        if (missing[i])
            more += 9 + missing[i] * 4;
    send_again(&DAT_00a3e8ac, &sizes, &more);
    if (more > 8
        && (DAT_00a3e8ac.field_8 ? number_of(DAT_00a3e8ac.field_4[0].field_0) : DAT_00a3e84c) != 0)
        more += 13;
    int at = make_room(message, size, room, more);
    int number = 0;
    for (i = 0; i < DAT_00a3e8ac.field_8; i++) {
        if (DAT_00a3e8ac.field_4[i].field_0 < 0) {
            if (DAT_00a3e8ac.field_4[i].field_0 != number) {
                write_int(*message + at, sizes.field_4[0]);
                write_int(*message + at + 4, number_of(DAT_00a3e8ac.field_4[i].field_0));
                at += 8;
                sizes.remove_at(0);
                number = DAT_00a3e8ac.field_4[i].field_0;
            }
            write_int(*message + at, DAT_00a3e8ac.field_4[i].field_10 + 9);
            write_int(*message + at + 4, DAT_00a3e8ac.field_4[i].field_4);
            (*message)[at + 8] = DAT_00a3e8ac.field_4[i].field_8;
            memcpy(*message + at + 9, DAT_00a3e8ac.field_4[i].field_c, DAT_00a3e8ac.field_4[i].field_10);
            DAT_00a3e8ac.field_4[i].field_0 = number_of(DAT_00a3e8ac.field_4[i].field_0);
            DAT_00a3e8ac.field_4[i].field_8 += 0x10;
            at += 9 + DAT_00a3e8ac.field_4[i].field_10;
        }
    }
    if (DAT_00a3ea10 & TURNS_WAITING) {
        write_int(*message + at, 16);
        write_int(*message + at + 4, PART_STATE);
        write_int(*message + at + 8, STATE_WAITS);
        write_int(*message + at + 12, DAT_00a3e84c);
        at += 16;
    }
    for (int machine = 0; machine < 16; machine++) {
        if (missing[machine]) {
            write_int(*message + at, 9 + missing[machine] * 4);
            write_int(*message + at + 4, PART_AGAIN);
            (*message)[at + 8] = machine;
            next[machine] = DAT_00a3e854[machine];
            at += 9;
            for (i = 0; i < DAT_00a3e898.field_8; i++) {
                if ((DAT_00a3e898.field_4[i].field_8 & 0xf) == machine) {
                    if (number_of(DAT_00a3e898.field_4[i].field_0)
                        > next[DAT_00a3e898.field_4[i].field_8 & 0xf]) {
                        write_int(*message + at, next[DAT_00a3e898.field_4[i].field_8 & 0xf]);
                        next[DAT_00a3e898.field_4[i].field_8 & 0xf]++;
                        i--;
                        at += 4;
                    } else if (!DAT_00a3e898.field_4[i].field_10) {
                        write_int(*message + at, number_of(DAT_00a3e898.field_4[i].field_0));
                        next[DAT_00a3e898.field_4[i].field_8 & 0xf]
                            = number_of(DAT_00a3e898.field_4[i].field_0) + 1;
                        at += 4;
                    } else {
                        next[DAT_00a3e898.field_4[i].field_8 & 0xf]
                            = number_of(DAT_00a3e898.field_4[i].field_0) + 1;
                    }
                }
            }
        }
    }
    if ((unsigned)at > 8
        && (DAT_00a3e8ac.field_8 ? number_of(DAT_00a3e8ac.field_4[0].field_0) : DAT_00a3e84c) - 1 != -1) {
        write_int(*message + at, 13);
        write_int(*message + at + 4, PART_HAVE);
        write_int(*message + at + 8,
                  (DAT_00a3e8ac.field_8 ? number_of(DAT_00a3e8ac.field_4[0].field_0) : DAT_00a3e84c) - 1);
        (*message)[at + 12] = DAT_00a3e99c;
    }
    if (DAT_00a3ea10 & (TURNS_PAUSED | TURNS_PAUSE_ASKED) && time_now() - DAT_00a3e830 > DAT_00a3e778) {
        free_sizes(&sizes);
        return 1;
    }
    free_sizes(&sizes);
    return 0;
}

// The next turn made of the orders that have come
extern "C" int __stdcall FUN_0069cff0()
{
    int i;
    for (i = 0; i < DAT_00a3e8ac.field_8; i++) {
        if (number_of(DAT_00a3e8ac.field_4[i].field_0) == DAT_00a3e84c) {
            DAT_00a3e84c++;
            return 1;
        }
    }
    int before = DAT_00a3e8ac.field_8;
    Type_0064d910 orders;
    for (i = 0; i < DAT_00a3e898.field_8; i++) {
        if (DAT_00a3e898.field_4[i].field_0 <= DAT_00a3e854[DAT_00a3e898.field_4[i].field_8 & 0xf]
            && DAT_00a3e898.field_4[i].field_10) {
            orders = DAT_00a3e898.field_4[i];
            orders.field_4 = orders.field_0;
            orders.field_8 &= 0xf;
            orders.field_a = DAT_00a3ea1c;
            orders.field_0 = -1 - DAT_00a3e84c;
            DAT_00a3e8ac.add(orders);
            DAT_00a3e854[DAT_00a3e898.field_4[i].field_8] = orders.field_4 + 1;
            remove_at(&DAT_00a3e898, i, 1);
            i--;
        }
    }
    if (DAT_00a3e8ac.field_8 == before) {
        // None: an empty one of its own
        orders.field_0 = -1 - DAT_00a3e84c;
        orders.field_a = DAT_00a3ea1c;
        orders.field_4 = DAT_00a3e854[own_number()]++;
        orders.field_8 = own_number();
        orders.field_10 = 0;
        orders.field_c = 0;
        DAT_00a3e8ac.add(orders);
        DAT_00a3e848++;
    }
    if (DAT_00a3ea10 & TURNS_WAITING && !(DAT_00a3ea10 & TURNS_WAITED_FOR)
        && number_of(DAT_00a3e8ac.field_4[0].field_0) >= DAT_00a3e84c - DAT_00a3e754) {
        DAT_00a3ea10 &= ~TURNS_WAITING;
        DAT_00759f20 = 1;
    }
    DAT_00a3e84c++;
    if (DAT_00a3ea10 & TURNS_GO_ON) {
        DAT_00a3ea10 &= ~TURNS_GO_ON;
        if (DAT_00767a68)
            DAT_00767a68->FUN_0048f4d0(1);
    }
    if (DAT_00a3ea10 & TURNS_TEXT) {
        DAT_00a3ea10 |= TURNS_WAITING;
        heard_now();
    }
    return 1;
}

// The next turn's orders carried out
extern "C" int __stdcall FUN_0069d320()
{
    if (DAT_00a3e99c != 0xff && !(DAT_00a3ea10 & TURNS_WAITING)) {
        DAT_00a3e99c = 0xff;
        FUN_0068e3c0();
    }
    int i;
    for (i = 0; i < DAT_00a3e8ac.field_8; i++)
        if (number_of(DAT_00a3e8ac.field_4[i].field_0) >= DAT_00a3e850)
            break;
    for (; i < DAT_00a3e8ac.field_8; i++) {
        if (number_of(DAT_00a3e8ac.field_4[i].field_0) != DAT_00a3e850)
            break;
        if (DAT_00a3e8ac.field_4[i].field_10 && DAT_00767a68)
            DAT_00767a68->FUN_004925a0(DAT_00a3e8ac.field_4[i].field_c,
                                       DAT_00a3e8ac.field_4[i].field_10,
                                       DAT_00a3e8ac.field_4[i].field_8);
        DAT_00a3e8ac.field_4[i].field_a |= 1 << own_number();
        if (DAT_00a3e8ac.field_4[i].field_a == 0xffff) {
            turn_done(i);
            i--;
        }
    }
    DAT_00a3e850++;
    if (!(DAT_00a3ea10 & TURNS_TOLD) && DAT_00a3e850 > DAT_00a3e7cc / DAT_00a3e9d4) {
        DAT_00a3ea10 |= TURNS_TOLD;
        FUN_006954b0(1);
    }
    return 1;
}

// A tick: the game stopped while a machine is too far behind
extern "C" int __stdcall FUN_0069d590()
{
    Type_006fe590 unused;
    unused.init();
    int i;
    if (DAT_00a3e844 <= 1
        && (DAT_00a3ea10 & TURNS_WAITED_FOR
            || DAT_00a3e8ac.field_8
                   && number_of(DAT_00a3e8ac.field_4[0].field_0) < DAT_00a3e84c - DAT_00a3e754)) {
        if (!(DAT_00a3ea10 & TURNS_WAITING)) {
            if (!(DAT_00a3ea10 & TURNS_WAITED_FOR)) {
                for (i = 0; i < 16; i++) {
                    if (!(1 << i & DAT_00a3e8ac.field_4[0].field_a)) {
                        DAT_00a3e99c = i;
                        FUN_0068e3c0();
                    }
                }
            }
            DAT_00a3ea10 |= TURNS_WAITING;
            heard_now();
            DAT_00a3e840 = 0;
            SetEvent(DAT_00a3e9a8);
        }
    }
    if (DAT_00a3e844 == 2) {
        if (DAT_00a3ea10 & (TURNS_PAUSED | TURNS_WAITING)) {
            int last = last_missing();
            if (last >= 0 || DAT_00a3ea10 & TURNS_PAUSED) {
                ResetEvent(DAT_00759f24.field_0);
                heard_now();
            } else {
                DAT_00a3ea10 &= ~TURNS_WAITED_FOR;
            }
            if (last < 0)
                show_text();
        }
        if (DAT_00a3e844 == 2 && DAT_00a3ea10 & TURNS_STOPPED && goes_on()) {
            for (i = 0; i < DAT_00a3e8ac.field_8; i++) {
                // Less the number, not -1 less it, as everywhere else
                int number = DAT_00a3e8ac.field_4[i].field_0;
                if ((number < 0 ? -number : number) == DAT_00a3e84c)
                    break;
            }
            if (i == DAT_00a3e8ac.field_8)
                ResetEvent(DAT_00759f24.field_0);
        }
    }
    unused.release();
    return 1;
}

// A machine is gone, or with 0xff those that have been waited for too long;
// whether none is
extern "C" int __stdcall FUN_0069d7e0(BYTE machine)
{
    int removed = 0;
    BYTE gone = 0xff;
    int i;
    if ((DAT_00a3ea10 & 0xf) != 0xc)
        return 1;
    do {
        if (machine == 0xff) {
            if (DAT_00a3ea10 & TURNS_STOPPED) {
                if (time_now() - DAT_00a3e828 <= DAT_00a3e818)
                    break;
                for (i = 0; i < 16; i++)
                    if (DAT_00a3e854[i] == INT_MIN)
                        break;
                if (i == 16)
                    break;
                gone = i;
            } else {
                if (DAT_00a3e8ac.field_8) {
                    for (i = 0; i < 16; i++) {
                        if (!(DAT_00a3e8ac.field_4[0].field_a & 1 << i)) {
                            gone = i;
                            if (DAT_00a3e84c != 1 && DAT_00a3ea10 & TURNS_WAITING)
                                DAT_00a3e99c = i;
                            break;
                        }
                    }
                }
                FUN_0068e3c0();
                if (!(DAT_00a3ea10 & TURNS_WAITING) || !DAT_00a3e8ac.field_8)
                    break;
                unsigned __int64 wait = DAT_00a3e84c == 1 ? DAT_00a3e810 : DAT_00a3e818;
                if (time_now() - DAT_00a3e828 <= wait)
                    break;
            }
        } else {
            gone = machine;
        }
        if (gone == 0xff)
            break;
        for (i = 0; i < DAT_00a3e8ac.field_8; i++) {
            DAT_00a3e8ac.field_4[i].field_a |= 1 << gone;
            if (DAT_00a3e8ac.field_4[i].field_a == 0xffff) {
                if (DAT_00a3e8ac.field_4[i].field_c)
                    FUN_0071e2bc(DAT_00a3e8ac.field_4[i].field_c);
                remove_at(&DAT_00a3e8ac, i, 1);
                i--;
            }
        }
        if (!DAT_00a3e8ac.field_8 && DAT_00a3ea10 & TURNS_WAITING && !(DAT_00a3ea10 & TURNS_PAUSED)) {
            DAT_00a3ea10 &= ~TURNS_WAITED_FOR;
            go_on();
        }
        if (DAT_00a3ea10 & TURNS_NEW)
            DAT_00a3e854[gone] = 0;
        DAT_00a3ea1c |= 1 << gone;
        if (DAT_00767a68)
            DAT_00767a68->FUN_004866b0(gone);
        for (i = 0; i < DAT_00a3e9e8.field_8; i++)
            if (DAT_00a3e9e8.field_4[i].field_18 == gone)
                break;
        if (i < DAT_00a3e9e8.field_8) {
            DWORD id = DAT_00a3e9e8.field_4[i].field_0;
            if (DAT_00a3ea14 == id) {
                FUN_0067d650(0);
            } else {
                remove_machine(i);
                DAT_00a3ea00->DestroyPlayer(id);
            }
        }
        removed = 1;
    } while (machine == 0xff);
    if (DAT_00a3ea10 & TURNS_NEW && all_heard()) {
        DAT_00a3ea10 &= ~TURNS_STOPPED;
        DAT_00a3e828 = time_now();
        send_state(0, STATE_ALL, DAT_00a3e84c);
        DAT_00a3e99c = 0xff;
        FUN_0068e3c0();
        go_on();
    }
    if (DAT_00a3ea10 & TURNS_TEXT && last_missing() < 0) {
        DAT_00a3ea10 &= ~TURNS_TEXT;
        FUN_00657b80(DAT_00a3e8c0.field_0->field_c);
    }
    return !removed;
}

// --- another machine decides from now on ------------------------------------------

// The first turn that hasn't been carried out, and its place
static __forceinline void first_turn(int *turn, int *place)
{
    if (DAT_00a3e844 <= 1 && goes_on()) {
        *turn = DAT_00a3e84c + 1;
        for (*place = DAT_00a3e850; *place < DAT_00a3e8ac.field_8; (*place)++)
            if (number_of(DAT_00a3e8ac.field_4[*place].field_0) != *turn)
                break;
    } else {
        *turn = DAT_00a3e84c;
        *place = DAT_00a3e850;
    }
}

// An order of its own taken back from a turn; its place among them
static __forceinline int take_back(int turn)
{
    Type_0064d910 orders;           // whose it is isn't set
    orders.field_0 = DAT_00a3e8ac.field_4[turn].field_4;
    orders.field_c = DAT_00a3e8ac.field_4[turn].field_c;
    orders.field_10 = DAT_00a3e8ac.field_4[turn].field_10;
    int i;
    for (i = 0; i < DAT_00a3e898.field_8; i++)
        if (DAT_00a3e898.field_4[i].field_0 > orders.field_0)
            break;
    insert_at(&DAT_00a3e898, i, orders);
    return i;
}

// This machine decides from now on
extern "C" int __stdcall FUN_0069dca0()
{
    DAT_00a3e924 = FUN_0069b640;
    DAT_00a3e920 = FUN_0069be20;
    DAT_00a3e91c = FUN_0069c8b0;
    DAT_00a3e918 = FUN_0069cff0;
    DAT_00a3e914 = FUN_0069d320;
    DAT_00a3e910 = FUN_0069d590;
    DAT_00a3e90c = FUN_0069d7e0;
    DAT_00a3ea10 = DAT_00a3ea10 & ~3 | TURNS_STOPPED | TURNS_RUNNING | TURNS_NETWORK;
    FUN_0068e3c0();
    if (DAT_00767a68)
        DAT_00767a68->FUN_00494900(1);
    DAT_00a3e828 = time_now();
    if (DAT_00a3e820 != 0xff)
        FUN_0069d7e0(DAT_00a3e820);
    DAT_00a3e820 = 0xff;
    int turn;
    int i;
    first_turn(&turn, &i);
    int own = 0;
    for (; i < DAT_00a3e8ac.field_8; i++) {
        if (number_of(DAT_00a3e8ac.field_4[i].field_0) >= turn) {
            if (DAT_00a3e8ac.field_4[i].field_8 == own_number())
                own = take_back(i);
            else if (DAT_00a3e8ac.field_4[i].field_c)
                FUN_0071e2bc(DAT_00a3e8ac.field_4[i].field_c);
            remove_at(&DAT_00a3e8ac, i, 1);
            i--;
        }
    }
    for (i = 0; i < DAT_00a3e8ac.field_8; i++)
        DAT_00a3e8ac.field_4[i].field_a = 1 << own_number() | DAT_00a3ea1c;
    for (; own < DAT_00a3e898.field_8; own++)
        DAT_00a3e898.field_4[own].field_0 = DAT_00a3e848++;
    for (i = 0; i < 16; i++)
        DAT_00a3e854[i] = 1 << i & DAT_00a3ea1c ? 0 : INT_MIN;
    DAT_00a3e854[own_number()] = DAT_00a3e898.field_8 ? DAT_00a3e898.field_4[0].field_0 : DAT_00a3e848;
    DAT_00a3e850 = DAT_00a3e84c;
    if ((1 << own_number() | DAT_00a3ea1c) != 0xffff) {
        DAT_00a3ea10 |= TURNS_NEW;
        DAT_00a3ea18 = DAT_00a3ea14;
        send_state(0, STATE_NEW, turn);
        return 1;
    }
    DAT_00a3e99c = 0xff;
    DAT_00a3ea10 &= ~TURNS_STOPPED;
    FUN_0068e3c0();
    go_on();
    show_text();
    return 1;
}

// Another does: it's told the turns from one on that this one has, and its orders
extern "C" int __stdcall FUN_0069e210(int from)
{
    Class_0072b6a0 sizes;
    make_sizes(&sizes);
    DAT_00a3e828 = time_now();
    int turn;
    int place;
    first_turn(&turn, &place);
    int i;
    for (i = place; i < DAT_00a3e8ac.field_8;) {
        if (DAT_00a3e8ac.field_4[i].field_8 == own_number())
            take_back(i);
        else if (DAT_00a3e8ac.field_4[i].field_10)
            FUN_0071e2bc(DAT_00a3e8ac.field_4[i].field_c);
        remove_at(&DAT_00a3e8ac, i, 1);
    }
    for (i = 0; i < DAT_00a3e898.field_8; i++) {
        if (DAT_00a3e898.field_4[i].field_0 == INT_MIN) {
            for (; i < DAT_00a3e898.field_8; i++)
                DAT_00a3e898.field_4[i].field_0 = DAT_00a3e848++;
            break;
        }
        DAT_00a3e898.field_4[i].field_0 = number_of(DAT_00a3e898.field_4[i].field_0);
    }
    int size = 12;
    for (i = 0; i < DAT_00a3e898.field_8; i++)
        size += 4 + DAT_00a3e898.field_4[i].field_10;
    int number;
    if (from < turn) {
        for (i = 0; i < DAT_00a3e8ac.field_8; i++)
            if (DAT_00a3e8ac.field_4[i].field_0 == from)
                break;
        int group = 0;
        number = -1;
        for (; i < place; i++) {
            if (DAT_00a3e8ac.field_4[i].field_0 != number) {
                if (group)
                    sizes.add_sized(group);
                number = DAT_00a3e8ac.field_4[i].field_0;
                size += group;
                group = 8;
            }
            group += 9 + DAT_00a3e8ac.field_4[i].field_10;
        }
        if (group) {
            sizes.add_sized(group);
            size += group;
        }
    }
    size += 12;
    BYTE *message = (BYTE *)FUN_006f32e0(size);
    write_int(message, size);
    write_int(message + 4, PART_STATE);
    write_int(message + 8, STATE_HAS);
    int at = 12;
    if (from < turn) {
        for (i = 0; i < DAT_00a3e8ac.field_8; i++)
            if (DAT_00a3e8ac.field_4[i].field_0 == from)
                break;
        number = -1;
        for (; i < DAT_00a3e850; i++) {
            if (DAT_00a3e8ac.field_4[i].field_0 != number) {
                write_int(message + at, sizes.field_4[0]);
                write_int(message + at + 4, DAT_00a3e8ac.field_4[i].field_0);
                at += 8;
                sizes.remove_at(0);
                number = DAT_00a3e8ac.field_4[i].field_0;
            }
            write_int(message + at, DAT_00a3e8ac.field_4[i].field_10 + 9);
            write_int(message + at + 4, DAT_00a3e8ac.field_4[i].field_4);
            message[at + 8] = DAT_00a3e8ac.field_4[i].field_8 & 0xf;
            memcpy(message + at + 9, DAT_00a3e8ac.field_4[i].field_c, DAT_00a3e8ac.field_4[i].field_10);
            at += 9 + DAT_00a3e8ac.field_4[i].field_10;
        }
    }
    write_int(message + at, 8);
    write_int(message + at + 4, -1);
    write_int(message + at + 8, DAT_00a3e898.field_8 ? DAT_00a3e898.field_4[0].field_0 : DAT_00a3e848);
    at += 12;
    for (i = 0; i < DAT_00a3e898.field_8; i++) {
        write_int(message + at, DAT_00a3e898.field_4[i].field_10 + 4);
        memcpy(message + at + 4, DAT_00a3e898.field_4[i].field_c, DAT_00a3e898.field_4[i].field_10);
        at += 4 + DAT_00a3e898.field_4[i].field_10;
    }
    DAT_00a3ea00->Send(DAT_00a3ea14, DAT_00a3ea18, 1, message, at);
    FUN_0071e2bc(message);
    free_sizes(&sizes);
    return 1;
}

// --- the machines -----------------------------------------------------------------

static __forceinline void construct_elements(Type_0068fbf0 *elements, int count)
{
    memset(elements, 0, count * sizeof(Type_0068fbf0));
    for (; count; count--, elements++)
        if (elements)
            elements->FUN_0064cec0();
}
static __forceinline void destruct_elements(Type_0068fbf0 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_0064da80(0);
}

// One of DirectPlay's own messages, to the machine that decides
extern "C" int __stdcall FUN_0069b640(const Message *message, int size)
{
    Type_006fe590 unused;
    unused.init();
    int i;
    switch (message->type) {
    case MESSAGE_CREATED: {
        const MachineMessage *made = (const MachineMessage *)message;
        if (made->kind != 1)
            break;
        for (i = DAT_00a3e9e8.field_8 - 1; i >= 0; i--)
            if (made->id == DAT_00a3e9e8.field_4[i].field_0)
                break;
        if (i >= 0)
            break;
        array_set_size(&DAT_00a3e9e8, DAT_00a3e9e8.field_8 + 1, -1, 1);
        LSType_00715ff0 wide;
        wide.make(made->name);
        Type_006fe590 name;
        wide.LS_00717cd0(&name);
        DAT_00a3e9e8.field_4[DAT_00a3e9e8.field_8 - 1].field_4.ref(&name);
        name.destroy();
        wide.destroy();
        DAT_00a3e9e8.field_4[DAT_00a3e9e8.field_8 - 1].field_0 = made->id;
        DAT_00a3e9e8.field_4[DAT_00a3e9e8.field_8 - 1].field_10 = time_now();
        DAT_00a3e9e8.field_4[DAT_00a3e9e8.field_8 - 1].field_8 = 1;
        break;
    }
    case MESSAGE_DESTROYED: {
        const MachineMessage *gone = (const MachineMessage *)message;
        if (gone->kind != 1)
            break;
        BYTE number = machine_number(gone->id);
        for (i = DAT_00a3e9e8.field_8 - 1; i >= 0; i--)
            if (DAT_00a3e9e8.field_4[i].field_0 == gone->id)
                break;
        if (i >= 0)
            remove_machine(i);
        if (DAT_00a3ea10 & TURNS_RUNNING && gone->kind == 1 && number != 0xff)
            FUN_0069d7e0(number);
        if (DAT_00a3ea14 == gone->id)
            FUN_00657b80(0);
        break;
    }
    case MESSAGE_DATA: {
        const DataMessage *data = (const DataMessage *)message;
        if (data->id == DAT_00a3ea14)
            break;
        for (i = DAT_00a3e9e8.field_8 - 1; i >= 0; i--)
            if (DAT_00a3e9e8.field_4[i].field_0 == data->id)
                break;
        if (i >= 0) {
            DAT_00a3e9e8.field_4[i].field_8 = 1;
            DAT_00a3e9e8.field_4[i].field_10 = time_now();
            time_now();
        }
        break;
    }
    case MESSAGE_CHAT:
        take_line((const ChatMessage *)message);
        break;
    case MESSAGE_SENT:
        part_sent((const SentMessage *)message);
        break;
    }
    unused.release();
    return 1;
}
