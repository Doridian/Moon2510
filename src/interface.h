// What the interface keeps in the game object (GameInterface, src/game.h):
// what's selected in each level, the groups, the object that draws the
// orders, the messages, and the buffers its commands are encoded in.
// src/interface.cpp has its functions.
#ifndef E2150_INTERFACE_H
#define E2150_INTERFACE_H

#include <stdlib.h>
#include <windows.h>
#include "research.h"
#include "array.h"
#include "ai.h"
#include "command.h"
#include "part.h"
#include "string.h"
#include "position.h"
#include "marks.h"

class Level;
class PlayerPart;
class MapObject;

// A group (0x18 bytes): a level's objects
struct UnitGroup {
    __forceinline UnitGroup()
    {
        objects.construct();
        level_index = -1;
    }

    int level_index;                    // the level's index
    OrderArray objects;                 // its objects

    UnitGroup *deleting_destructor(unsigned flags);      // the deleting destructor
};

// The groups, by number (vtable 0x731044; the game's +0x24)
class UnitGroupArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual UnitGroupArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef UnitGroup Element;
    void set_size(int size, int grow, int release);         // MFC's SetSize
    void destruct();                    // the destructor

    UnitGroup *elements;                // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Two words of a group's button (0x495a60 reads them from a saved game)
struct GroupButton {
    __forceinline GroupButton() : group(-1), field_4(-1) {}

    int group;                          // a group's number
    int field_4;
};

// The base of the array below, by its vtable, which its destructor stores
class GroupButtonArrayBase {
public:
    static const Vftable vftable;
};

// The words (0x14 bytes; vtable 0x731138)
class __declspec(novtable) GroupButtonArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual GroupButtonArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef GroupButton Element;

    GroupButtonArray *construct();      // the constructor: empty
    void destruct();                    // the destructor
    void set_size(int size, int grow, int release);         // MFC's SetSize

    __forceinline void destroy()        // its destructor, CArray's and then its base's
    {
        set_vftable(this, &GroupButtonArrayBase::vftable);
        if (elements) {
            for (int count = this->count; count--;)
                ;                       // plain elements: nothing to let go of
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }

    GroupButton *elements;              // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A building and the groups its vehicles go to (0x18 bytes)
struct BuildingGroups {
    __forceinline BuildingGroups()
    {
        building = 0;
        construct_array(&group_buttons);
    }

    CountedObject *building;            // the building, held
    GroupButtonArray group_buttons;     // by group

    void destruct();                    // the destructor
    BuildingGroups *deleting_destructor(unsigned flags);  // the deleting destructor

    __forceinline void destroy()        // and inline
    {
        group_buttons.destroy();
        if (building)
            building->give_up();
    }
};

// Them all (vtable 0x731034; the game's +0xe8)
class BuildingGroupsArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual BuildingGroupsArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize
    void destruct();                    // the destructor

    // MFC's RemoveAt with a count of one, inline
    void remove_at(int index)
    {
        int move = count - (index + 1);
        let_go(&elements[index], 1);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }
    // The same with the destructor out of line
    void remove_at_out(int index)
    {
        int move = count - (index + 1);
        BuildingGroups *gone = &elements[index];
        for (int count = 1; count; count--, gone++)
            gone->destruct();
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        this->count--;
    }
    static void let_go(BuildingGroups *elements, int count)
    {
        for (; count; count--, elements++)
            elements->destroy();
    }

    BuildingGroups *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// What the game's +0x258 keeps by number (0x488a20 adds one)
struct KeptView {
    int is_kept;                        // whether it's kept
    Position tile;                      // the tile, and 1 for the tunnels
    float distance;                     // the camera's distance,
    float angle;                        // angle
    float slope;                        // and slope
};

class KeptViewArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual KeptViewArray *deleting_destructor(unsigned flags);     // the deleting destructor

    static const Vftable vftable;

    typedef KeptView Element;
    void set_size(int size, int grow, int release);         // MFC's SetSize
    void destruct();                    // the destructor

    KeptView *elements;
    int count;
    int room;
    int grow_by;
};

// The commands what's selected can be given, sorted (vtable 0x731024; its
// function to compare two follows the array)
class SelectionCommandArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int read_commands(Stream *stream);
    virtual SelectionCommandArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef MenuCommand Element;
    typedef int (__stdcall *Order)(const MenuCommand *a, const MenuCommand *b);

    SelectionCommandArray *construct(Order order);  // the constructor
    void destruct();                    // the destructor
    void set_size(int size, int grow, int release);         // MFC's SetSize
    int index_of(int command);          // a command's index, or -1
    void remove_all();                  // none
    void add(const MenuCommand &command);               // one added; if it's there already, the two
                                        // made one
    void sort();                        // sorted
    void sort_part(int first, int last);        // and a part of it; to the end if last is -1

    MenuCommand *elements;              // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
    Order order;
};

// The order the interface keeps them in: by key, then parameter
extern "C" int __stdcall is_command_before(const MenuCommand *a, const MenuCommand *b);

// A voice held
struct WaitingVoice {
    __forceinline WaitingVoice() : voice(0) {}

    WaitingVoice *deleting_destructor(unsigned flags);   // the deleting destructor

    MessageSoundArray *voice;
};

// An array of them (vtable 0x731014; the game's +0x344)
class VoiceArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual VoiceArray *deleting_destructor(unsigned flags);      // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    WaitingVoice *elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A command and the objects it's for (0x18 bytes): commands that differ by
// their targets alone are put together before they're sent (GameInterface::give_commands)
struct QueuedCommand {
    __forceinline QueuedCommand()
    {
        command = 0;
        objects.construct();
    }

    QueuedCommand *deleting_destructor(unsigned flags);  // the deleting destructor

    UnitCommand *command;               // held
    ObjectArray objects;
};

// An array of them (vtable 0x731148)
class QueuedCommandArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual QueuedCommandArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize
    QueuedCommand *at_called(int index);        // an element

    QueuedCommand *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The orders kept for later (0x28 bytes; vtable 0x735100; constructor
// 0x5269f0; the game's +0x250)
class LaterOrders {
public:
    virtual unsigned class_bits();
    virtual int read_orders(Stream *stream);            // read from a stream
    virtual int write_orders(Stream *stream);           // written to one
    virtual LaterOrders *deleting_destructor(unsigned flags);     // the deleting destructor

    static const Vftable vftable;

    LaterOrders *construct();           // the constructor
    void destruct();                    // the destructor
    Level *get_level();                 // its +0xc
    void take_records(int race, int a); // the race's records taken
    void order_possible();              // those the player can make by now ordered
    void start()                        // begun, once, inline
    {
        if (!field_8) {
            field_8 = 1;
            if (field_c)
                order_possible();
        }
    }
    void research_done(int item);       // a research item done

    int field_4;
    int field_8;
    int field_c;
    int race;                           // the race
    ProductionRecordArray records;      // the records, as g_kept_records has the race's
};

// Objects by their numbers (a unit's +0x6c), as the commands sent name them:
// a block that grows (0xc bytes)
class NumberBlock {
public:
    void destruct();                    // the destructor
    NumberBlock *assign(const NumberBlock *from);               // an assignment
    void set_numbers(const int *from, int count);   // the numbers set
    void add_numbers(const int *from, int count);   // more added
    void remove_numbers(const int *gone, int count);  // some taken out
    void add_called(int number);        // one added (add(), out of line)

    int count() const { return number_count; }
    __forceinline void add(int number)
    {
        if (number_count < room) {
            numbers[number_count] = number;
            number_count++;
        } else {
            int *old = numbers;
            room += 10;
            numbers = (int *)allocate_cleared(room * sizeof(int));
            if (old) {
                memcpy(numbers, old, number_count * sizeof(int));
                deallocate(old);
            }
            numbers[number_count] = number;
            number_count++;
        }
    }

    int room;                           // room for how many
    int number_count;                   // how many
    int *numbers;                       // the numbers
};

// A command as it's sent (0x28 bytes and the numbers after them); all of it
// is of a fixed width
#pragma pack(push, 1)
struct CommandMessage {
    BYTE kind;                          // 0: a command
    BYTE unknown_01[3];
    int size;                           // how many bytes in all
    BYTE player;                        // the player's number
    BYTE unknown_09[3];
    WORD command_type;                  // its type (src/command.h),
    BYTE parameters[6];                 // its parameters,
    int field_14;                       // its +0x18 to +0x20
    int field_18;
    int field_1c;
    int target_number;                  // its target's number, or 0
    BYTE objects_change;                // how its objects change the player's last ones: 0 set,
                                        // 1 the same again, 2 added, 3 taken away
                                        // (GameInterface::compare_with_last_command's for what's selected), 4
                                        // others, for this order only
    BYTE unknown_25;
    WORD number_count;                  // how many numbers follow,
    int numbers[1];                     // their low words before their high ones
};
#pragma pack(pop)

// What the command 0x123 carries, over its parameters (16 bytes)
struct TransportOrder {
    int field_0[4];
};

class UnitCommand;

// A command handed over by value, held while it lasts
struct CommandArgument {
    __forceinline CommandArgument(UnitCommand *command) : command(command)
    {
        if (this->command)
            ++this->command->references;
    }
    __forceinline CommandArgument(const CommandArgument &other) : command(other.command)
    {
        if (command)
            ++command->references;
    }
    __forceinline ~CommandArgument() { release(command); }

    UnitCommand *command;
};

// A slot that holds a command
struct HeldCommand {
    UnitCommand *command;

    // Whether the command is the same but for its type and target; it's let
    // go of. Inline (src/received.cpp)
    int same_command(CommandArgument command);
};

// A production record added (1) or changed (2) as it's sent (0x58 bytes and
// its name's characters after them)
struct RecordMessage {
    BYTE kind;
    BYTE unknown_01[3];
    int size;                           // how many bytes in all
    BYTE player;                        // the player's number
    BYTE unknown_09[3];
    int field_c;                        // the record's +0x4 to +0x18
    int field_10;
    int field_14;
    int field_18;
    int field_1c;
    int field_20;
    GUID field_24;
    struct Place {                      // the record's places:
        int equipment;                  // the equipment,
        int entry_in_equipment;         // and what's in its own place
    } places[4];
    int name_length;                    // how many characters its name has
    WCHAR name[1];
};

// By player, at the game's +0x458 (0x3c bytes): its files' ids, as its
// machine sends them (GameInterface::send_player_files) and the others read them
// (GameInterface::player_files_received)
struct FilesOfPlayer {
    int is_awaited;
    int has_come;                       // whether they've come
    IdArray file_ids;                   // the files list_object_ids finds,
    GUID first_id;                      // the first of the player's two (read_player_file_names),
    GUID second_id;                     // and the second (0x494330)
};

// The message with them: the same, all of it of a fixed width
struct PlayerFilesMessage {
    BYTE kind;                          // 3: a player's files
    BYTE unknown_01[3];
    int size;                           // how many bytes in all
    BYTE player;                        // the player's number
    BYTE unknown_09[3];
    GUID first_id;
    GUID second_id;
    int id_count;                       // how many ids follow
    GUID ids[1];
};

// A function's own static string: made when it's first reached, its
// destructor left with atexit (an unnamed function each, as the compiler
// makes them). The count is read again after it's written, which volatile
// is for.

#define STATIC_STRING(string, destroyed) STATIC_STRING_OF(ByteText, string, destroyed)
#define STATIC_TEXT(string, destroyed) STATIC_STRING_OF(WideText, string, destroyed)
#define STATIC_STRING_OF(type, string, destroyed)                               \
    extern "C" type string;                                                     \
    extern "C" void destroyed()                                                 \
    {                                                                           \
        type::Buffer *buffer = string.buffer;                                   \
        if (buffer) {                                                           \
            buffer->references--;                                               \
            if (!*(volatile unsigned *)&buffer->references)                     \
                deallocate(buffer);                                             \
        }                                                                       \
        string.buffer = 0;                                                      \
    }
// Made, unless its bit in the function's guard is set
#define START_STATIC(string, guard, bit, destroyed)                             \
    if (!(guard & bit)) {                                                       \
        guard |= bit;                                                           \
        string.init();                                                          \
        atexit(destroyed);                                                      \
    }

#endif
