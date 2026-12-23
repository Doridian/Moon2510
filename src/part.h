// What a player's part in a level holds (Class_00733b90, src/player.h): its
// arrays, its messages' times and its voice. src/part.cpp has its functions.
#ifndef E2150_PART_H
#define E2150_PART_H

#include <windows.h>
#include "array.h"
#include "production.h"

class Class_00733b90;
class Class_0072dd94;
class Class_00733c50;

struct Type_0046ae60 {
    int field_0;                        // the message
    int field_4;                        // the ticks until it's said
};

// Messages waiting to be said (vtable 0x733bc4; a part's +0xe0)
class Class_00733bc4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004d1bb0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_004d1c80(Class_0073d078 *stream);   // written to one
    virtual Class_00733bc4 *FUN_004c7530(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_0046ae60 Element;

    void FUN_004d2280();                // the destructor

    void FUN_0046ae60(int size, int grow, int release);     // MFC's SetSize
    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        Type_0046ae60 *gone = &field_4[index];
        for (int n = 1; n--; gone++)
            ;
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }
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
class __declspec(novtable) Class_0072b384 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004045d0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_00404720(Class_0073d078 *stream);   // written to one
    virtual Class_0072b384 *FUN_00404790(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    Class_0072b384 *FUN_00486b20();     // the constructor: empty
    void FUN_004d21f0();                // the destructor

    void FUN_0056cee0(int size, int grow, int release);     // Class_0072bcd4's

    typedef Class_0073d150 *Element;
    Class_0073d150 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// An order given to a part, waiting for its tick (0x6c bytes)
struct Type_004c99a0 {
    Type_004c99a0 *FUN_004c7260(const Type_004c99a0 *from);     // its operator =
    void FUN_004c9c50();                // the destructor
    Type_004c99a0 *FUN_004d2ad0(unsigned flags);    // the deleting destructor

    int field_0;                        // 0 a command for objects, 1 a production record
                                        // added (0x46f830), 2 one changed (0x46f870)
    Class_0072dd94 *field_4;            // the command, held
    Class_0072b384 field_8;             // the objects
    Class_00732cc0 field_1c;            // the record
};

// The orders given to several objects, waiting (vtable 0x733bb4; a part's
// +0x10c): 0x6c bytes each (0x4c99a0 adds one)
class Class_00733bb4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004d1d20(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_004d2070(Class_0073d078 *stream);   // written to one
    virtual Class_00733bb4 *FUN_004c7570(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_004c99a0 Element;

    void FUN_004d2630();                // the destructor

    void FUN_004d22b0(int size, int grow, int release);     // MFC's SetSize
    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        Type_004c99a0 *gone = &field_4[index];
        for (int n = 1; n; n--, gone++)
            gone->FUN_004c9c50();
        if (move)
            memcpy((void *)&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    Type_004c99a0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A list's slot as the functions out of line take it (__thiscall on the
// slot): the arrays differ by their elements' types alone
struct Type_00455890 {
    Class_0072bcd4 *field_0;

    int FUN_00455890(int *index);       // the next live element (as src/array.h has it inline)
    void FUN_00495e80();                // the elements before the first live one let go of, and
                                        // the array if none is left
    void FUN_0056cbf0(int index);       // the element let go of, and the array once it's empty
    int FUN_00439310(Class_0073d078 *stream);   // read from a saved game: whether there's one,
    int FUN_004970b0(Class_0073d078 *stream);   // then the array; and written
    int FUN_00497040(Class_0073d078 *stream);   // read, the array an order's (vtable 0x72b384)
};

// A list read from a saved game, of the two other arrays: the pointer to one
struct Type_004d29f0 {
    int FUN_004d29f0(Class_0073d078 *stream);

    Class_00733c60 *field_0;
};

struct Type_004d2a60 {
    int FUN_004d2a60(Class_0073d078 *stream);

    Class_00733c50 *field_0;
};

// A list's array let go of, and the slot set to 0
extern "C" void __stdcall FUN_0056d130(Class_0072bcd4 **slot);

// The vtable of an order from the orbit
class Class_00730a18 { public: static const Vftable vftable; };

// A vehicle its player has ordered from the orbit (0x3c bytes; vtable the
// one whose slot 0 takes the flags of a deleting destructor): paid for by a
// part, then waited for (0x472760)
class __declspec(novtable) Type_0046b560 {
public:
    virtual Type_0046b560 *FUN_0046b4e0(unsigned flags);    // the deleting destructor

    Type_0046b560 *FUN_0046b430();      // the constructor: empty
    // The constructor for a command's order; empty: not paid for, or waited for
    Type_0046b560 *FUN_0046b560(Class_0072dd94 *command, Class_00733b90 *part,
                                Class_0073d150 *orderer, int a, int b, int c, int d, int empty);
    Type_0046b560 *FUN_00474cd0(const Type_0046b560 *from);     // its operator =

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
    int field_34;
    int field_38;
};

// Its orders (vtable 0x730a68; the player's +0xd4 and +0xe8)
class Class_00730a68 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00473bc0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_00473d40(Class_0073d078 *stream);   // written to one
    virtual Class_00730a68 *FUN_0046bd00(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_0046b560 Element;

    void FUN_004747b0();                // the destructor
    void FUN_00474350(int size, int grow, int release);     // MFC's SetSize

    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        Type_0046b560 *gone = &field_4[index];
        for (int n = 1; n; n--, gone++)
            gone->FUN_0046b4e0(0);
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
    static const Vftable vftable;

    virtual unsigned FUN_00404110();
    virtual int FUN_0054f930(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_0054fa00(Class_0073d078 *stream);   // written to one
    virtual Class_00737de4 *FUN_006ef080(unsigned flags);  // the deleting destructor

    Class_00737de4 *FUN_0054f880();     // the constructor
    void FUN_0054f920();                // the destructor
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

    BYTE unknown_00[0x14];
    int field_14;                       // the references
};

extern "C" Type_00675a30 *__stdcall FUN_00675a30(int entry);
// The message said by a unit's voice, and by a part's
extern "C" int __stdcall FUN_00675530(int a, Type_00675a30 *voice, int message, int b);
extern "C" int __stdcall FUN_006755b0(Type_00675a30 *voice, int message);

// Four words a player keeps at +0x1c, copied whole (0x46de70, 0x46dea0)
struct Type_0046de70 {
    int field_0[4];
};

// Parts, not held (0x14 bytes; vtable 0x739eac): 0x558ef0 has 0x472a50 fill one
class __declspec(novtable) Class_00739eac {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(Class_0073d078 *stream);
    virtual int FUN_00404120_s2(Class_0073d078 *stream);
    virtual Class_00739eac *FUN_0055ae10(unsigned flags); // the deleting destructor

    static const Vftable vftable;

    __forceinline Class_00739eac *empty()   // the constructor, inline
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
        return this;
    }

    typedef Class_00733b90 *Element;

    Class_00733b90 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Money on its way (0x10 bytes; 0x473630 makes one as a mission ends)
struct Type_00473630 {
    int field_0;                        // what's left of it
    int field_4;                        // how much each time
    int field_8;                        // the ticks between two times
    int field_c;                        // and until the next
};

// The money on its way (vtable 0x730a58; the player's +0xc0)
class Class_00730a58 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004739d0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_00473ae0(Class_0073d078 *stream);   // written to one
    virtual Class_00730a58 *FUN_0046bcc0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_00473630 Element;

    void FUN_00474320();                // the destructor
    void FUN_004741c0(int size, int grow, int release);     // MFC's SetSize
    // MFC's Add, inline
    void set_size(int size)
    {
        array_set_size(this, size);
    }
    void add(const Type_00473630 &money)
    {
        int index = field_8;
        set_size(index + 1);
        field_4[index] = money;
    }
    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        Type_00473630 *gone = &field_4[index];
        for (int n = 1; n--; gone++)
            ;
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }

    Type_00473630 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// Files' ids, scripts' and players' (0x14 bytes; vtable 0x7309d0), read and
// written whole
class __declspec(novtable) Class_007309d0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0046a5d0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_0046a6a0(Class_0073d078 *stream);   // written to one
    virtual Class_007309d0 *FUN_00466aa0(unsigned flags);  // the deleting destructor

    typedef GUID Element;

    static const Vftable vftable;

    Class_007309d0 *FUN_006431b0();     // the constructor, out of line
    void FUN_004741c0(int size, int grow, int release);     // MFC's SetSize, Class_00730a58's
    void FUN_00496260();                // the destructor

    GUID *field_4;                      // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// What a part has made of its days so far (0x14c bytes; a part's +0x134,
// which 0x526460 writes and 0x4c93a0 brings up to date)
struct Type_004c93a0 {
    Type_004c93a0 *FUN_005263c0();      // the constructor: nothing yet
    Type_004c93a0 *FUN_0046b270(const Type_004c93a0 *from);     // its operator =
    Type_004c93a0 *FUN_0046b3e0(unsigned flags);    // the deleting destructor

    int field_0[15];                    // money by reason: 0 all that came in, 2 the scripts'
                                        // (AddMoney, SetMoney) and other players', 4 all that
                                        // went out, 8 research, 13 given to other players, 14
                                        // sent to the base (0x4c9090, 0x4c90d0, 0x4c9110)
    int field_3c;
    int field_40[3];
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
    LSType_00715ff0 field_11c;            // the player's name,
    int field_120;                      // its +0x48,
    int field_124;                      // its +0x50,
    int field_128;                      // its bit,
    int field_12c;                      // the part's +0x1c,
    int field_130;                      // the player's race,
    int field_134;                      // the part's +0x20
    int field_138;                      // and its money
    Type_0046de70 field_13c;            // the player's +0x1c
};

// A record read from a stream and written to one
extern "C" Class_0073d078 *__stdcall FUN_005267a0(Class_0073d078 *stream, Type_004c93a0 *record);
extern "C" Class_0073d078 *__stdcall FUN_00526460(Class_0073d078 *stream,
                                                  const Type_004c93a0 *record);

// The records of the players of a mission that ended (vtable 0x730970)
class Class_00730970 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_0046a430(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_0046a550(Class_0073d078 *stream);   // written to one
    virtual Class_00730970 *FUN_00524aa0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_004c93a0 Element;

    void FUN_0046abb0(int size, int grow, int release);     // MFC's SetSize

    Type_004c93a0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

#endif
