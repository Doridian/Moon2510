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
struct Type_004957c0 {
    __forceinline Type_004957c0()
    {
        objects.construct();
        field_0 = -1;
    }

    int field_0;                        // the level's index
    OrderArray objects;                 // its objects

    Type_004957c0 *deleting_destructor(unsigned flags);  // the deleting destructor
};

// The groups, by number (vtable 0x731044; the game's +0x24)
class Class_00731044 {
public:
    virtual unsigned class_bits();
    virtual int FUN_004957c0(Stream *stream);
    virtual int FUN_004959b0(Stream *stream);
    virtual Class_00731044 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_004957c0 Element;
    void FUN_004964a0(int size, int grow, int release);     // MFC's SetSize
    void destruct();                    // the destructor

    Type_004957c0 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// Two words of a group's button (0x495a60 reads them from a saved game)
struct Type_00490d20 {
    __forceinline Type_00490d20() : field_0(-1), field_4(-1) {}

    int field_0;                        // a group's number
    int field_4;
};

// The base of the array below, by its vtable, which its destructor stores
class Class_00731064 {
public:
    static const Vftable vftable;
};

// The words (0x14 bytes; vtable 0x731138)
class __declspec(novtable) Class_00731138 {
public:
    virtual unsigned class_bits();
    virtual int FUN_004956d0(Stream *stream);
    virtual int FUN_004d1c80(Stream *stream);
    virtual Class_00731138 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_00490d20 Element;

    Class_00731138 *construct();        // the constructor: empty
    void destruct();                    // the destructor
    void FUN_00496290(int size, int grow, int release);     // MFC's SetSize

    __forceinline void destroy()        // its destructor, CArray's and then its base's
    {
        set_vftable(this, &Class_00731064::vftable);
        if (elements) {
            for (int count = this->count; count--;)
                ;                       // plain elements: nothing to let go of
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }

    Type_00490d20 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A building and the groups its vehicles go to (0x18 bytes)
struct Type_00490760 {
    __forceinline Type_00490760()
    {
        field_0 = 0;
        construct_array(&field_4);
    }

    CountedObject *field_0;             // the building, held
    Class_00731138 field_4;             // by group

    void destruct();                    // the destructor
    Type_00490760 *deleting_destructor(unsigned flags);  // the deleting destructor

    __forceinline void destroy()        // and inline
    {
        field_4.destroy();
        if (field_0)
            field_0->give_up();
    }
};

// Them all (vtable 0x731034; the game's +0xe8)
class Class_00731034 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00495a60(Stream *stream);
    virtual int FUN_00495c30(Stream *stream);
    virtual Class_00731034 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00496850(int size, int grow, int release);     // MFC's SetSize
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
        Type_00490760 *gone = &elements[index];
        for (int count = 1; count; count--, gone++)
            gone->destruct();
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        this->count--;
    }
    static void let_go(Type_00490760 *elements, int count)
    {
        for (; count; count--, elements++)
            elements->destroy();
    }

    Type_00490760 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// What the game's +0x258 keeps by number (0x488a20 adds one)
struct LSType_00488a20 {
    int field_0;                        // whether it's kept
    Position field_4;                   // the tile, and 1 for the tunnels
    float field_c;                      // the camera's distance,
    float field_10;                     // angle
    float field_14;                     // and slope
};

class LSClass_0074c954 {
public:
    virtual unsigned class_bits();
    virtual int LS_004973b0(Stream *stream);
    virtual int LS_004974e0(Stream *stream);
    virtual LSClass_0074c954 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef LSType_00488a20 Element;
    void LS_004981c0(int size, int grow, int release);      // MFC's SetSize
    void destruct();                    // the destructor

    LSType_00488a20 *elements;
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
    virtual int FUN_004954a0(Stream *stream);
    virtual SelectionCommandArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef MenuCommand Element;
    typedef int (__stdcall *Order)(const MenuCommand *a, const MenuCommand *b);

    SelectionCommandArray *construct(Order order);  // the constructor
    void destruct();                    // the destructor
    void FUN_0047a580(int size, int grow, int release);     // MFC's SetSize
    int FUN_00477e00(int command);      // a command's index, or -1
    void FUN_00478340();                // none
    void add(const MenuCommand &command);               // one added; if it's there already, the two
                                        // made one
    void FUN_004783d0();                // sorted
    void FUN_0047a940(int first, int last);     // and a part of it; to the end if last is -1

    MenuCommand *elements;              // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
    Order field_14;
};

// The order the interface keeps them in: by key, then parameter
extern "C" int __stdcall FUN_00495e00(const MenuCommand *a, const MenuCommand *b);

// A voice held
struct Type_00497460 {
    __forceinline Type_00497460() : field_0(0) {}

    Type_00497460 *deleting_destructor(unsigned flags);  // the deleting destructor

    MessageSoundArray *field_0;
};

// An array of them (vtable 0x731014; the game's +0x344)
class Class_00731014 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00731014 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_004970f0(int size, int grow, int release);     // MFC's SetSize

    Type_00497460 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A command and the objects it's for (0x18 bytes): commands that differ by
// their targets alone are put together before they're sent (0x491810)
struct Type_00497490 {
    __forceinline Type_00497490()
    {
        field_0 = 0;
        field_4.construct();
    }

    Type_00497490 *deleting_destructor(unsigned flags);  // the deleting destructor

    UnitCommand *field_0;               // held
    ObjectArray field_4;
};

// An array of them (vtable 0x731148)
class Class_00731148 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00731148 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00497550(int size, int grow, int release);     // MFC's SetSize
    Type_00497490 *FUN_00496c40(int index);     // an element

    Type_00497490 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The orders kept for later (0x28 bytes; vtable 0x735100; constructor
// 0x5269f0; the game's +0x250)
class Class_00735100 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00526b00(Stream *stream);           // read from a stream
    virtual int FUN_00526e50(Stream *stream);           // written to one
    virtual Class_00735100 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Class_00735100 *construct();        // the constructor
    void destruct();                    // the destructor
    Level *FUN_004c82b0();              // its +0xc
    void FUN_00526ec0(int race, int a); // the race's records taken
    void FUN_00527560();                // those the player can make by now ordered
    void start()                        // begun, once, inline
    {
        if (!field_8) {
            field_8 = 1;
            if (field_c)
                FUN_00527560();
        }
    }
    void FUN_00527a80(int item);        // a research item done

    int field_4;
    int field_8;
    int field_c;
    int field_10;                       // the race
    ProductionRecordArray field_14;     // the records, as DAT_00789d54 has the race's
};

// Objects by their numbers (a unit's +0x6c), as the commands sent name them:
// a block that grows (0xc bytes)
class NumberBlock {
public:
    void destruct();                    // the destructor
    NumberBlock *FUN_00491420(const NumberBlock *from);         // an assignment
    void FUN_004914b0(const int *from, int count);  // the numbers set
    void FUN_00491530(const int *from, int count);  // more added
    void FUN_004915c0(const int *gone, int count);  // some taken out
    void FUN_004916e0(int number);      // one added (add(), out of line)

    int count() const { return field_4; }
    __forceinline void add(int number)
    {
        if (field_4 < field_0) {
            numbers[field_4] = number;
            field_4++;
        } else {
            int *old = numbers;
            field_0 += 10;
            numbers = (int *)allocate_cleared(field_0 * sizeof(int));
            if (old) {
                memcpy(numbers, old, field_4 * sizeof(int));
                deallocate(old);
            }
            numbers[field_4] = number;
            field_4++;
        }
    }

    int field_0;                        // room for how many
    int field_4;                        // how many
    int *numbers;                       // the numbers
};

// A command as it's sent (0x28 bytes and the numbers after them); all of it
// is of a fixed width
#pragma pack(push, 1)
struct Type_00491f80 {
    BYTE field_0;                       // 0: a command
    BYTE unknown_01[3];
    int field_4;                        // how many bytes in all
    BYTE field_8;                       // the player's number
    BYTE unknown_09[3];
    WORD field_c;                       // its type (src/command.h),
    BYTE field_e[6];                    // its parameters,
    int field_14;                       // its +0x18 to +0x20
    int field_18;
    int field_1c;
    int field_20;                       // its target's number, or 0
    BYTE field_24;                      // how its objects change the player's last ones: 0 set,
                                        // 1 the same again, 2 added, 3 taken away (0x492340's
                                        // for what's selected), 4 others, for this order only
    BYTE unknown_25;
    WORD field_26;                      // how many numbers follow,
    int field_28[1];                    // their low words before their high ones
};
#pragma pack(pop)

// What the command 0x123 carries, over its parameters (16 bytes)
struct Type_0048e120 {
    int field_0[4];
};

class UnitCommand;

// A command handed over by value, held while it lasts
struct Type_00491cb0_a {
    __forceinline Type_00491cb0_a(UnitCommand *command) : field_0(command)
    {
        if (field_0)
            ++field_0->references;
    }
    __forceinline Type_00491cb0_a(const Type_00491cb0_a &other) : field_0(other.field_0)
    {
        if (field_0)
            ++field_0->references;
    }
    __forceinline ~Type_00491cb0_a() { release(field_0); }

    UnitCommand *field_0;
};

// A slot that holds a command
struct Type_00491cb0 {
    UnitCommand *field_0;

    // Whether the command is the same but for its type and target; it's let
    // go of. Inline (src/received.cpp)
    int same_command(Type_00491cb0_a command);
};

// A production record added (1) or changed (2) as it's sent (0x58 bytes and
// its name's characters after them)
struct Type_00492230 {
    BYTE field_0;
    BYTE unknown_01[3];
    int field_4;                        // how many bytes in all
    BYTE field_8;                       // the player's number
    BYTE unknown_09[3];
    int field_c;                        // the record's +0x4 to +0x18
    int field_10;
    int field_14;
    int field_18;
    int field_1c;
    int field_20;
    GUID field_24;
    struct Place {                      // the record's places:
        int field_0;                    // the equipment,
        int field_4;                    // and what's in its own place
    } field_34[4];
    int field_54;                       // how many characters its name has
    WCHAR field_58[1];
};

// By player, at the game's +0x458 (0x3c bytes): its files' ids, as its
// machine sends them (0x4939c0) and the others read them (0x493d70)
struct Type_00493d70 {
    int field_0;
    int field_4;                        // whether they've come
    IdArray field_8;                    // the files 0x475e30 finds,
    GUID field_1c;                      // the first of the player's two (0x494040),
    GUID field_2c;                      // and the second (0x494330)
};

// The message with them: the same, all of it of a fixed width
struct Type_004939c0 {
    BYTE field_0;                       // 3: a player's files
    BYTE unknown_01[3];
    int field_4;                        // how many bytes in all
    BYTE field_8;                       // the player's number
    BYTE unknown_09[3];
    GUID field_c;
    GUID field_1c;
    int field_2c;                       // how many ids follow
    GUID field_30[1];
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
