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

struct MessageTime {
    int field_0;                        // the message
    int field_4;                        // the ticks until it's said
};

// Messages waiting to be said (vtable 0x733bc4; a part's +0xe0)
class MessageTimeArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004d1bb0(Stream *stream);           // read from a stream
    virtual int FUN_004d1c80(Stream *stream);           // written to one
    virtual MessageTimeArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef MessageTime Element;

    void destruct();                    // the destructor

    void set_size(int size, int grow, int release);         // MFC's SetSize
    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        MessageTime *gone = &elements[index];
        for (int n = 1; n--; gone++)
            ;
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }
    // MFC's Add
    __forceinline void add(int message, int ticks)
    {
        MessageTime waiting = {message, ticks};
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index] = waiting;
    }

    MessageTime *elements;              // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Orders' objects (vtable 0x72b384; a part's +0xf4)
class __declspec(novtable) OrderArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual OrderArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    __forceinline void construct()
    {
        construct_array(this);
    }

    OrderArray *construct_called();     // the constructor: empty
    void destruct();                    // the destructor

    void set_size(int size, int grow, int release);         // ObjectArray's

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

    int kind;                           // 0 a command for objects, 1 a production record
                                        // added (0x46f830), 2 one changed (0x46f870)
    UnitCommand *command;               // the command, held
    OrderArray objects;                 // the objects
    ProductionRecord record;            // the record
};

// The orders given to several objects, waiting (vtable 0x733bb4; a part's
// +0x10c): 0x6c bytes each (0x4c99a0 adds one)
class PendingOrderArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004d1d20(Stream *stream);           // read from a stream
    virtual int FUN_004d2070(Stream *stream);           // written to one
    virtual PendingOrderArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef PendingOrder Element;

    void destruct();                    // the destructor

    void set_size(int size, int grow, int release);         // MFC's SetSize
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
    void let_go_at(int index);          // the element let go of, and the array once it's empty
    int read(Stream *stream);                   // read from a saved game: whether there's one,
    int write(Stream *stream);                  // then the array; and written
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
extern "C" void __stdcall delete_object_array(ObjectArray **slot);

// The vtable of an order from the orbit
class OrbitOrderVtable { public: static const Vftable vftable; };

// A vehicle its player has ordered from the orbit (0x3c bytes; vtable the
// one whose slot 0 takes the flags of a deleting destructor): paid for by a
// part, then waited for (0x472760)
class __declspec(novtable) OrderedVehicle {
public:
    virtual OrderedVehicle *deleting_destructor(unsigned flags);  // the deleting destructor

    OrderedVehicle *construct_empty();  // the constructor: empty
    // The constructor for a command's order; empty: not paid for, or waited for
    OrderedVehicle *construct(UnitCommand *command, PlayerPart *part,
                              CountedObject *orderer, int a, int b, int c, int d, int empty);
    OrderedVehicle *FUN_00474cd0(const OrderedVehicle *from);   // its operator =

    UnitCommand *command;               // the command that ordered it, held
    PlayerPart *paying_part;            // the part that pays
    CountedObject *ordered_by;          // who ordered it, held
    int room_taken;                     // the room it takes: 7 in all, with +0xfc
    int cost;                           // its cost
    int is_paid;                        // whether it's paid
    BYTE payment_reason;                // the reason it's paid by
    BYTE unknown_1d[3];
    int wait_ticks;                     // the ticks left to wait
    int field_24;
    int field_28;
    int field_2c;
    int field_30;
    int travel_ticks;
    int vehicle_count;
};

// Its orders (vtable 0x730a68; the player's +0xd4 and +0xe8)
class OrderedVehicleArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00473bc0(Stream *stream);           // read from a stream
    virtual int FUN_00473d40(Stream *stream);           // written to one
    virtual OrderedVehicleArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef OrderedVehicle Element;

    void destruct();                    // the destructor
    void set_size(int size, int grow, int release);         // MFC's SetSize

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
class MessageTimes {
public:
    static const Vftable vftable;

    virtual unsigned class_bits();
    virtual int FUN_0054f930(Stream *stream);           // read from a stream
    virtual int FUN_0054fa00(Stream *stream);           // written to one
    virtual MessageTimes *deleting_destructor(unsigned flags);    // the deleting destructor

    MessageTimes *construct();          // the constructor
    void destruct();                    // the destructor
    int may_say(int message);           // whether it's long enough since the message was
                                        // said, of the 7 say_unit_message says; then it's now
    int FUN_0054fab0(int message);      // the same for the 24 say_part_message says

    int last_said[7];                   // the ticks each was last said at; -10000 at first
    int field_20[24];
    int *seconds_between;               // the seconds between two of each (the entry 0xd's
    int *field_84;                      // values and the entry 0xe's)
};

// Four words a player keeps at +0x1c, copied whole (0x46de70, 0x46dea0)
struct Type_0046de70 {
    int field_0[4];
};

// Parts, not held (0x14 bytes; vtable 0x739eac): Transport::own_add_script_commands has 0x472a50 fill one
class __declspec(novtable) PlayerPartArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual PlayerPartArray *deleting_destructor(unsigned flags); // the deleting destructor

    static const Vftable vftable;

    __forceinline PlayerPartArray *empty()  // the constructor, inline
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
struct MoneyTransfer {
    int money_left;                     // what's left of it
    int money_each_time;                // how much each time
    int ticks_between;                  // the ticks between two times
    int ticks_to_next;                  // and until the next
};

// The money on its way (vtable 0x730a58; the player's +0xc0)
class MoneyTransferArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004739d0(Stream *stream);           // read from a stream
    virtual int FUN_00473ae0(Stream *stream);           // written to one
    virtual MoneyTransferArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef MoneyTransfer Element;

    void destruct();                    // the destructor
    void set_size_called(int size, int grow, int release);  // MFC's SetSize
    // MFC's Add, inline
    void set_size(int size)
    {
        array_set_size(this, size);
    }
    void add(const MoneyTransfer &money)
    {
        int index = count;
        set_size(index + 1);
        elements[index] = money;
    }
    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        MoneyTransfer *gone = &elements[index];
        for (int n = 1; n--; gone++)
            ;
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    MoneyTransfer *elements;            // the elements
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
    void set_size(int size, int grow, int release);         // MFC's SetSize, MoneyTransferArray's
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
                                        // sent to the base (PlayerPart::receive_money, PlayerPart::refund,
                                        // PlayerPart::pay)
    int field_3c;
    int field_40[3];
    int shields_bought;                 // the shields its units got (0x411b30)
    int research_done;                  // the research done (0x4cd800)
    int vehicles_made;                  // the vehicles added, by PlayerPart::add_vehicle's kinds 0 and 1,
    int vehicles_made_kind_2;           // 2
    int vehicles_made_kind_3;           // and 3
    int vehicles_lost;                  // the vehicles removed, by 0x4cb810's kinds 0,
    int vehicles_lost_kind_1;           // 1
    int vehicles_lost_kind_2;           // and 2
    int buildings_destroyed_by_player[16];  // the buildings its units destroyed, by player's
                                        // number (CActive::count_destroyed), summed in buildings_destroyed
    int vehicles_destroyed_by_player[16];  // and the vehicles, summed in vehicles_destroyed
    int vehicles_by_rank[9];            // the vehicles by their byte at +0xc2
    int score;                          // the score (0x4c9540)
    int buildings_destroyed;
    int vehicles_destroyed;
    WideText player_name;                 // the player's name,
    int field_120;                      // its +0x48,
    int field_124;                      // its +0x50,
    int field_128;                      // its bit,
    int player_number;                  // the part's +0x1c,
    int race;                           // the player's race,
    int field_134;                      // the part's +0x20
    int field_138;                      // and its money
    Type_0046de70 field_13c;            // the player's +0x1c
};

// A record read from a stream and written to one
extern "C" Stream *__stdcall FUN_005267a0(Stream *stream, PartStatistics *record);
extern "C" Stream *__stdcall FUN_00526460(Stream *stream,
                                          const PartStatistics *record);

// The records of the players of a mission that ended (vtable 0x730970)
class PartStatisticsArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_0046a430(Stream *stream);           // read from a stream
    virtual int FUN_0046a550(Stream *stream);           // written to one
    virtual PartStatisticsArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef PartStatistics Element;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    PartStatistics *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

#endif
