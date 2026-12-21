// What a player's part in a level holds (Class_00733b90, src/player.h): its
// arrays, its messages' times and its voice. src/part.cpp has its functions.
#ifndef E2150_PART_H
#define E2150_PART_H

#include <windows.h>
#include "array.h"

class Class_00733b90;
class Class_0072dd94;

// The vehicles' array (0x14 bytes; vtable 0x733c50, its first three slots
// Class_0072bcd4's): a part's +0x40, which 0x4cb670 adds one to
class Class_00733c50 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(int a);
    virtual int FUN_00474150(int a);
    virtual Class_00733c50 *FUN_004d2710(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_0056cee0(int size, int grow, int release);     // Class_0072bcd4's

    Class_0073d150 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

struct Type_0046ae60 {
    int field_0;                        // the message
    int field_4;                        // the ticks until it's said
};

// Messages waiting to be said (vtable 0x733bc4; a part's +0xe0)
class Class_00733bc4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004d1bb0(int a);
    virtual int FUN_004d1c80(int a);
    virtual Class_00733bc4 *FUN_004c7530(unsigned flags);  // the deleting destructor

    void FUN_0046ae60(int size, int grow, int release);     // MFC's SetSize
    // MFC's Add
    __forceinline void add(int message, int ticks)
    {
        Type_0046ae60 waiting = {message, ticks};
        int index = field_8;
        FUN_0046ae60(index + 1, -1, 1);
        field_4[index] = waiting;
    }

    Type_0046ae60 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Orders' objects (vtable 0x72b384; a part's +0xf4)
class Class_0072b384 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(int a);
    virtual int FUN_00474150(int a);
    virtual Class_0072b384 *FUN_00404790(unsigned flags);  // the deleting destructor

    void FUN_0056cee0(int size, int grow, int release);     // Class_0072bcd4's

    Class_0073d150 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

struct Type_004c99a0;

// The orders given to several objects, waiting (vtable 0x733bb4; a part's
// +0x10c): 0x6c bytes each (0x4c99a0 adds one)
class Class_00733bb4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004d1d20(int a);
    virtual int FUN_004d2070(int a);
    virtual Class_00733bb4 *FUN_004c7570(unsigned flags);  // the deleting destructor

    void FUN_004d22b0(int size, int grow, int release);     // MFC's SetSize

    Type_004c99a0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// An element of the lists as its deleting destructor takes it (__thiscall on
// the element; flags 0, so only the object is let go of)
struct Type_00404820 {
    Class_0073d150 *field_0;

    Type_00404820 *FUN_00404820(unsigned flags);
};

// A list's slot as the functions out of line take it (__thiscall on the
// slot): the arrays differ by their elements' types alone
struct Type_00455890 {
    Class_0072bcd4 *field_0;

    int FUN_00455890(int *index);       // the next live element (as src/array.h has it inline)
    void FUN_0056cbf0(int index);       // the element let go of, and the array once it's empty
};

// A vehicle its player has ordered from the orbit (0x34 bytes; vtable the
// one whose slot 0 takes the flags of a deleting destructor): paid for by a
// part, then waited for (0x472760)
class Type_0046b560 {
public:
    virtual Type_0046b560 *slot_0(unsigned flags);  // the deleting destructor

    Class_0072dd94 *field_4;            // the command that ordered it, held
    Class_00733b90 *field_8;            // the part that pays
    Class_0073d150 *field_c;            // who ordered it, held
    int field_10;                       // the room it takes: 7 in all, with +0xfc
    int field_14;                       // its cost
    int field_18;                       // whether it's paid
    BYTE field_1c;                      // the reason it's paid by
    BYTE unknown_1d[3];
    int field_20;                       // the ticks left to wait
    int field_24;
    int field_28;
    int field_2c;
    int field_30;
};

// Its orders (vtable 0x730a68; the player's +0xd4 and +0xe8)
class Class_00730a68 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00473a80(int a);
    virtual int FUN_00473b90(int a);
    virtual Class_00730a68 *FUN_0046bd00(unsigned flags);  // the deleting destructor

    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        Type_0046b560 *gone = &field_4[index];
        for (int n = 1; n--; gone++)
            gone->slot_0(0);
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    Type_0046b560 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// How long since a part said each message (0x88 bytes; vtable 0x737de4,
// constructor 0x54f880; a part's +0x50)
class Class_00737de4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0054f930(int a);
    virtual int FUN_0054fa00(int a);
    virtual Class_00737de4 *FUN_006ef080(unsigned flags);  // the deleting destructor

    int FUN_0054fa70(int message);      // whether it's long enough since the message was
                                        // said, of the 7 0x675530 says; then it's now
    int FUN_0054fab0(int message);      // the same for the 24 0x6755b0 says

    int field_4[7];                     // the ticks each was last said at; -10000 at first
    int field_20[24];
    int *field_80;                      // the seconds between two of each (the entry 0xd's
    int *field_84;                      // values and the entry 0xe's)
};

// What a part's messages are said with (0x675a30 finds or makes one by its
// entry): counted elsewhere, only passed on here
class Type_00675a30 {
public:
    int FUN_00675910();                 // a reference given up: how many are left
};

extern "C" Type_00675a30 *__stdcall FUN_00675a30(int entry);
// The message said by a unit's voice, and by a part's
extern "C" int __stdcall FUN_00675530(int a, Type_00675a30 *voice, int message, int b);
extern "C" int __stdcall FUN_006755b0(Type_00675a30 *voice, int message);

// Four words a player keeps at +0x1c, copied whole (0x46de70, 0x46dea0)
struct Type_0046de70 {
    int field_0[4];
};

// What a part has made of its days so far (0x14c bytes; a part's +0x134,
// which 0x526460 writes and 0x4c93a0 brings up to date)
struct Type_004c93a0 {
    int field_0[15];                    // money by reason: 0 all that came in, 2 the scripts'
                                        // (AddMoney, SetMoney) and other players', 4 all that
                                        // went out, 8 research, 13 given to other players, 14
                                        // sent to the base (0x4c9090, 0x4c90d0, 0x4c9110)
    int field_3c;
    BYTE unknown_40[0x4c - 0x40];
    int field_4c;                       // the shields its units got (0x411b30)
    int field_50;                       // the research done (0x4cd800)
    int field_54;                       // the vehicles added, by 0x4cb670's kinds 0 and 1,
    int field_58;                       // 2
    int field_5c;                       // and 3
    int field_60;                       // the vehicles removed, by 0x4cb810's kinds 0,
    int field_64;                       // 1
    int field_68;                       // and 2
    int field_6c[16];                   // the buildings its units destroyed, by player's
                                        // number (0x4109a0), summed in field_114
    int field_ac[16];                   // and the vehicles, summed in field_118
    int field_ec[9];                    // the vehicles by their byte at +0xc2
    int field_110;                      // the score (0x4c9540)
    int field_114;
    int field_118;
    Type_006fe590 field_11c;            // the player's name,
    int field_120;                      // its +0x48,
    int field_124;                      // its +0x50,
    int field_128;                      // its bit,
    int field_12c;                      // the part's +0x1c,
    int field_130;                      // the player's race,
    int field_134;                      // the part's +0x20
    int field_138;                      // and its money
    Type_0046de70 field_13c;            // the player's +0x1c
};

#endif
