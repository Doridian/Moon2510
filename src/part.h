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
    int message;                        // the message
    int ticks_left;                     // the ticks until it's said
};

// Messages waiting to be said (a part's)
class MessageTimeArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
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

// Orders' objects; a part has one of its own, too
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
    PendingOrder *assign(const PendingOrder *from);             // its operator =
    void destruct();                    // the destructor
    PendingOrder *deleting_destructor(unsigned flags);  // the deleting destructor

    int kind;                           // 0 a command for objects, 1 a production record
                                        // added, 2 one changed
    UnitCommand *command;               // the command, held
    OrderArray objects;                 // the objects
    ProductionRecord record;            // the record
};

// The orders given to several objects, waiting for the part's next tick
class PendingOrderArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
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
    void drop_dead();                   // the elements before the first live one let go of, and
                                        // the array if none is left
    void let_go_at(int index);          // the element let go of, and the array once it's empty
    int read(Stream *stream);                   // read from a saved game: whether there's one,
    int write(Stream *stream);                  // then the array; and written
    int read_orders(Stream *stream);            // read, the array an order's 
};

// A list read from a saved game, of the two other arrays: the pointer to one
struct SavedUnitListList {
    int read(Stream *stream);

    UnitListArray *list;
};

struct SavedVehicleList {
    int read(Stream *stream);

    VehicleArray *list;
};

// A list's array let go of, and the slot set to 0
extern "C" void __stdcall delete_object_array(ObjectArray **slot);

// The vtable of an order from the orbit
class OrbitOrderVtable { public: static const Vftable vftable; };

// A vehicle its player has ordered from the orbit (0x3c bytes): paid
// for by a part, then waited for
class __declspec(novtable) OrderedVehicle {
public:
    virtual OrderedVehicle *deleting_destructor(unsigned flags);  // the deleting destructor

    OrderedVehicle *construct_empty();  // the constructor: empty
    // The constructor for a command's order; empty: not paid for, or waited for
    OrderedVehicle *construct(UnitCommand *command, PlayerPart *part,
                              CountedObject *orderer, int a, int b, int c, int d, int empty);
    OrderedVehicle *assign(const OrderedVehicle *from);         // its operator =

    UnitCommand *command;               // the command that ordered it, held
    PlayerPart *paying_part;            // the part that pays
    CountedObject *ordered_by;          // who ordered it, held
    int room_taken;                     // the room it takes: 7 in all, with those there already
    int cost;                           // its cost
    int is_paid;                        // whether it's paid
    BYTE payment_reason;                // the reason it's paid by
    BYTE unknown_1d[3];
    int wait_ticks;                     // the ticks left to wait
    int joined_wall_x;
    int joined_wall_y;
    int other_wall_x;
    int other_wall_y;
    int travel_ticks;
    int vehicle_count;
};

// Its orders; a player has two of these
class OrderedVehicleArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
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

// How long since a part said each message (0x88 bytes; one
// for each part)
class MessageTimes {
public:
    static const Vftable vftable;

    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual MessageTimes *deleting_destructor(unsigned flags);    // the deleting destructor

    MessageTimes *construct();          // the constructor
    void destruct();                    // the destructor
    int may_say(int message);           // whether it's long enough since the message was
                                        // said, of the 7 say_unit_message says; then it's now
    int may_say_message(int message);   // the same for the 24 say_part_message says

    int last_said[7];                   // the ticks each was last said at; -10000 at first
    int part_last_said[24];
    int *seconds_between;               // the seconds between two of each (the entry 0xd's
    int *part_seconds_between;          // values and the entry 0xe's)
};

// Four words a player keeps, copied whole
struct PlayerPictureId {
    int field_0[4];
};

// Parts, not held (0x14 bytes): those of a player, for the transport's commands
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

// Money on its way (0x10 bytes): one is made as a mission ends
struct MoneyTransfer {
    int money_left;                     // what's left of it
    int money_each_time;                // how much each time
    int ticks_between;                  // the ticks between two times
    int ticks_to_next;                  // and until the next
};

// The money on its way to a player
class MoneyTransferArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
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

// Files' ids, scripts' and players' (0x14 bytes), read and
// written whole
class __declspec(novtable) IdArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual IdArray *deleting_destructor(unsigned flags);  // the deleting destructor

    typedef GUID Element;

    static const Vftable vftable;

    IdArray *construct();               // the constructor, out of line
    void set_size(int size, int grow, int release);         // MFC's SetSize, MoneyTransferArray's
    void destruct();                    // the destructor
    GUID *at(int index);                // an element, out of line

    GUID *elements;                     // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// What a part has made of its days so far (0x14c bytes; one for each part,
// which PlayerPart::bring_statistics_up_to_date brings up to date)
struct PartStatistics {
    PartStatistics *construct();        // the constructor: nothing yet
    PartStatistics *assign(const PartStatistics *from);         // its operator =
    PartStatistics *deleting_destructor(unsigned flags);  // the deleting destructor

    int money_by_reason[15];            // money by reason: 0 all that came in, 2 the scripts'
                                        // (AddMoney, SetMoney) and other players', 4 all that
                                        // went out, 8 research, 13 given to other players, 14
                                        // sent to the base (PlayerPart::receive_money, PlayerPart::refund,
                                        // PlayerPart::pay)
    int buildings_made;
    int building_counts[3];
    int shields_bought;                 // the shields its units got
    int research_done;                  // the research done
    int vehicles_made;                  // the vehicles added, by PlayerPart::add_vehicle's kinds 0 and 1,
    int vehicles_captured;              // 2
    int vehicles_received;              // and 3
    int vehicles_lost;                  // the vehicles removed, by how they went: 0,
    int vehicles_lost_to_capture;       // 1
    int vehicles_given_away;            // and 2
    int buildings_destroyed_by_player[16];  // the buildings its units destroyed, by player's
                                        // number (CActive::count_destroyed), summed in buildings_destroyed
    int vehicles_destroyed_by_player[16];  // and the vehicles, summed in vehicles_destroyed
    int vehicles_by_rank[9];            // the vehicles by rank
    int score;                          // the score
    int buildings_destroyed;
    int vehicles_destroyed;
    WideText player_name;                 // the player's name,
    int player_control;                 // its control,
    int player_is_shown;                // whether it's the one shown,
    int player_bit;                     // its bit,
    int player_number;                  // the part's number,
    int race;                           // the player's race,
    int player_colour;                  // the player's colour
    int money;                          // and its money
    PlayerPictureId picture;            // and four words of the player's
};

// A record read from a stream and written to one
extern "C" Stream *__stdcall read_part_statistics(Stream *stream, PartStatistics *record);
extern "C" Stream *__stdcall write_part_statistics(Stream *stream,
                                                   const PartStatistics *record);

// The records of the players of a mission that ended 
class PartStatisticsArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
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
