// What a player's part in a level holds (PlayerPart, src/player.h): its
// arrays, its messages' times and its voice. src/part.cpp has its functions.
#ifndef E2150_PART_H
#define E2150_PART_H

#include <windows.h>
#include "sound.h"
#include "array.h"
#include "production.h"

class PlayerPart;
class UnitCommand;
class VehicleArray;

struct Type_0046ae60 {
    int field_0;                        // the message
    int field_4;                        // the ticks until it's said
};

// Messages waiting to be said (vtable 0x733bc4; a part's +0xe0)
class Class_00733bc4 {
public:
    virtual unsigned class_bits();
    virtual int FUN_004d1bb0(Stream *stream);           // read from a stream
    virtual int FUN_004d1c80(Stream *stream);           // written to one
    virtual Class_00733bc4 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_0046ae60 Element;

    void destruct();                    // the destructor

    void FUN_0046ae60(int size, int grow, int release);     // MFC's SetSize
    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        Type_0046ae60 *gone = &elements[index];
        for (int n = 1; n--; gone++)
            ;
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }
    // MFC's Add
    __forceinline void add(int message, int ticks)
    {
        Type_0046ae60 waiting = {message, ticks};
        int index = count;
        FUN_0046ae60(index + 1, -1, 1);
        elements[index] = waiting;
    }

    Type_0046ae60 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Orders' objects (vtable 0x72b384; a part's +0xf4)
class __declspec(novtable) OrderArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004045d0(Stream *stream);           // read from a stream
    virtual int FUN_00404720(Stream *stream);           // written to one
    virtual OrderArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    OrderArray *FUN_00486b20();         // the constructor: empty
    void destruct();                    // the destructor

    void FUN_0056cee0(int size, int grow, int release);     // ObjectArray's

    typedef CountedObject *Element;
    CountedObject **elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// An order given to a part, waiting for its tick (0x6c bytes)
struct PendingOrder {
    PendingOrder *FUN_004c7260(const PendingOrder *from);       // its operator =
    void destruct();                    // the destructor
    PendingOrder *deleting_destructor(unsigned flags);  // the deleting destructor

    int field_0;                        // 0 a command for objects, 1 a production record
                                        // added (0x46f830), 2 one changed (0x46f870)
    UnitCommand *field_4;               // the command, held
    OrderArray field_8;                 // the objects
    ProductionRecord field_1c;          // the record
};

// The orders given to several objects, waiting (vtable 0x733bb4; a part's
// +0x10c): 0x6c bytes each (0x4c99a0 adds one)
class Class_00733bb4 {
public:
    virtual unsigned class_bits();
    virtual int FUN_004d1d20(Stream *stream);           // read from a stream
    virtual int FUN_004d2070(Stream *stream);           // written to one
    virtual Class_00733bb4 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef PendingOrder Element;

    void destruct();                    // the destructor

    void FUN_004d22b0(int size, int grow, int release);     // MFC's SetSize
    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        PendingOrder *gone = &elements[index];
        for (int n = 1; n; n--, gone++)
            gone->destruct();
        if (move)
            memcpy((void *)&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    PendingOrder *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A list's slot as the functions out of line take it (__thiscall on the
// slot): the arrays differ by their elements' types alone
struct ListSlot {
    ObjectArray *array;

    int next(int *index);               // the next live element (as src/array.h has it inline)
    void FUN_00495e80();                // the elements before the first live one let go of, and
                                        // the array if none is left
    void FUN_0056cbf0(int index);       // the element let go of, and the array once it's empty
    int FUN_00439310(Stream *stream);           // read from a saved game: whether there's one,
    int FUN_004970b0(Stream *stream);           // then the array; and written
    int FUN_00497040(Stream *stream);           // read, the array an order's (vtable 0x72b384)
};

// A list read from a saved game, of the two other arrays: the pointer to one
struct Type_004d29f0 {
    int FUN_004d29f0(Stream *stream);

    UnitListArray *field_0;
};

struct Type_004d2a60 {
    int FUN_004d2a60(Stream *stream);

    VehicleArray *field_0;
};

// A list's array let go of, and the slot set to 0
extern "C" void __stdcall FUN_0056d130(ObjectArray **slot);

// The vtable of an order from the orbit
class Class_00730a18 { public: static const Vftable vftable; };

// A vehicle its player has ordered from the orbit (0x3c bytes; vtable the
// one whose slot 0 takes the flags of a deleting destructor): paid for by a
// part, then waited for (0x472760)
class __declspec(novtable) OrderedVehicle {
public:
    virtual OrderedVehicle *deleting_destructor(unsigned flags);  // the deleting destructor

    OrderedVehicle *FUN_0046b430();     // the constructor: empty
    // The constructor for a command's order; empty: not paid for, or waited for
    OrderedVehicle *construct(UnitCommand *command, PlayerPart *part,
                              CountedObject *orderer, int a, int b, int c, int d, int empty);
    OrderedVehicle *FUN_00474cd0(const OrderedVehicle *from);   // its operator =

    UnitCommand *command;               // the command that ordered it, held
    PlayerPart *field_8;                // the part that pays
    CountedObject *field_c;             // who ordered it, held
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
    virtual unsigned class_bits();
    virtual int FUN_00473bc0(Stream *stream);           // read from a stream
    virtual int FUN_00473d40(Stream *stream);           // written to one
    virtual Class_00730a68 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef OrderedVehicle Element;

    void destruct();                    // the destructor
    void FUN_00474350(int size, int grow, int release);     // MFC's SetSize

    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        OrderedVehicle *gone = &elements[index];
        for (int n = 1; n; n--, gone++)
            gone->deleting_destructor(0);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    OrderedVehicle *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// How long since a part said each message (0x88 bytes; vtable 0x737de4,
// constructor 0x54f880; a part's +0x50)
class Class_00737de4 {
public:
    static const Vftable vftable;

    virtual unsigned class_bits();
    virtual int FUN_0054f930(Stream *stream);           // read from a stream
    virtual int FUN_0054fa00(Stream *stream);           // written to one
    virtual Class_00737de4 *deleting_destructor(unsigned flags);  // the deleting destructor

    Class_00737de4 *construct();        // the constructor
    void destruct();                    // the destructor
    int FUN_0054fa70(int message);      // whether it's long enough since the message was
                                        // said, of the 7 0x675530 says; then it's now
    int FUN_0054fab0(int message);      // the same for the 24 0x6755b0 says

    int field_4[7];                     // the ticks each was last said at; -10000 at first
    int field_20[24];
    int *field_80;                      // the seconds between two of each (the entry 0xd's
    int *field_84;                      // values and the entry 0xe's)
};

// Four words a player keeps at +0x1c, copied whole (0x46de70, 0x46dea0)
struct Type_0046de70 {
    int field_0[4];
};

// Parts, not held (0x14 bytes; vtable 0x739eac): 0x558ef0 has 0x472a50 fill one
class __declspec(novtable) Class_00739eac {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(Stream *stream);
    virtual int FUN_00404120_s2(Stream *stream);
    virtual Class_00739eac *deleting_destructor(unsigned flags); // the deleting destructor

    static const Vftable vftable;

    __forceinline Class_00739eac *empty()   // the constructor, inline
    {
        set_vftable(this, &vftable);
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
        return this;
    }

    typedef PlayerPart *Element;

    PlayerPart **elements;              // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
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
    virtual unsigned class_bits();
    virtual int FUN_004739d0(Stream *stream);           // read from a stream
    virtual int FUN_00473ae0(Stream *stream);           // written to one
    virtual Class_00730a58 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_00473630 Element;

    void destruct();                    // the destructor
    void FUN_004741c0(int size, int grow, int release);     // MFC's SetSize
    // MFC's Add, inline
    void set_size(int size)
    {
        array_set_size(this, size);
    }
    void add(const Type_00473630 &money)
    {
        int index = count;
        set_size(index + 1);
        elements[index] = money;
    }
    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        Type_00473630 *gone = &elements[index];
        for (int n = 1; n--; gone++)
            ;
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    Type_00473630 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Files' ids, scripts' and players' (0x14 bytes; vtable 0x7309d0), read and
// written whole
class __declspec(novtable) IdArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_0046a5d0(Stream *stream);           // read from a stream
    virtual int FUN_0046a6a0(Stream *stream);           // written to one
    virtual IdArray *deleting_destructor(unsigned flags);  // the deleting destructor

    typedef GUID Element;

    static const Vftable vftable;

    IdArray *construct();               // the constructor, out of line
    void FUN_004741c0(int size, int grow, int release);     // MFC's SetSize, Class_00730a58's
    void destruct();                    // the destructor
    GUID *FUN_00458ea0(int index);      // an element, out of line

    GUID *elements;                     // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// What a part has made of its days so far (0x14c bytes; a part's +0x134,
// which 0x526460 writes and 0x4c93a0 brings up to date)
struct PartStatistics {
    PartStatistics *construct();        // the constructor: nothing yet
    PartStatistics *FUN_0046b270(const PartStatistics *from);   // its operator =
    PartStatistics *deleting_destructor(unsigned flags);  // the deleting destructor

    int money_by_reason[15];            // money by reason: 0 all that came in, 2 the scripts'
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
    WideText field_11c;                   // the player's name,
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
extern "C" Stream *__stdcall FUN_005267a0(Stream *stream, PartStatistics *record);
extern "C" Stream *__stdcall FUN_00526460(Stream *stream,
                                          const PartStatistics *record);

// The records of the players of a mission that ended (vtable 0x730970)
class Class_00730970 {
public:
    virtual unsigned class_bits();
    virtual int FUN_0046a430(Stream *stream);           // read from a stream
    virtual int FUN_0046a550(Stream *stream);           // written to one
    virtual Class_00730970 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef PartStatistics Element;

    void FUN_0046abb0(int size, int grow, int release);     // MFC's SetSize

    PartStatistics *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

#endif
