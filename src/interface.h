// What the interface keeps in the game object (Class_00730f90, src/game.h):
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

class Class_0073a940;
class Class_00733b90;
class Class_00730aec;

// A group (0x18 bytes): a level's objects
struct Type_004957c0 {
    __forceinline Type_004957c0()
    {
        field_4.construct();
        field_0 = -1;
    }

    int field_0;                        // the level's index
    Class_0072b384 field_4;             // its objects

    Type_004957c0 *FUN_00497350(unsigned flags);    // the deleting destructor
};

// The groups, by number (vtable 0x731044; the game's +0x24)
class Class_00731044 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004957c0(Class_0073d078 *stream);
    virtual int FUN_004959b0(Class_0073d078 *stream);
    virtual Class_00731044 *FUN_0047ba50(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_004957c0 Element;
    void FUN_004964a0(int size, int grow, int release);     // MFC's SetSize
    void FUN_004967b0();                // the destructor

    Type_004957c0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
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
    virtual unsigned FUN_00404110();
    virtual int FUN_004956d0(Class_0073d078 *stream);
    virtual int FUN_004d1c80(Class_0073d078 *stream);
    virtual Class_00731138 *FUN_00490720(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_00490d20 Element;

    Class_00731138 *FUN_00490700();     // the constructor: empty
    void FUN_00496470();                // the destructor
    void FUN_00496290(int size, int grow, int release);     // MFC's SetSize

    __forceinline void destroy()        // its destructor, CArray's and then its base's
    {
        set_vftable(this, &Class_00731064::vftable);
        if (field_4) {
            for (int count = field_8; count--;)
                ;                       // plain elements: nothing to let go of
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }

    Type_00490d20 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A building and the groups its vehicles go to (0x18 bytes)
struct Type_00490760 {
    __forceinline Type_00490760()
    {
        field_0 = 0;
        construct_array(&field_4);
    }

    Class_0073d150 *field_0;            // the building, held
    Class_00731138 field_4;             // by group

    void FUN_00490760();                // the destructor
    Type_00490760 *FUN_004973f0(unsigned flags);    // the deleting destructor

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
    virtual unsigned FUN_00404110();
    virtual int FUN_00495a60(Class_0073d078 *stream);
    virtual int FUN_00495c30(Class_0073d078 *stream);
    virtual Class_00731034 *FUN_0047bb00(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00496850(int size, int grow, int release);     // MFC's SetSize
    void FUN_00496b70();                // the destructor

    // MFC's RemoveAt with a count of one, inline
    void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        let_go(&field_4[index], 1);
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }
    // The same with the destructor out of line
    void remove_at_out(int index)
    {
        int move = field_8 - (index + 1);
        Type_00490760 *gone = &field_4[index];
        for (int count = 1; count; count--, gone++)
            gone->FUN_00490760();
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }
    static void let_go(Type_00490760 *elements, int count)
    {
        for (; count; count--, elements++)
            elements->destroy();
    }

    Type_00490760 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// What the game's +0x258 keeps by number (0x488a20 adds one)
struct LSType_00488a20 {
    int field_0;                        // whether it's kept
    Type_004127b0 field_4;              // the tile, and 1 for the tunnels
    float field_c;                      // the camera's distance,
    float field_10;                     // angle
    float field_14;                     // and slope
};

class LSClass_0074c954 {
public:
    virtual unsigned FUN_00404110();
    virtual int LS_004973b0(Class_0073d078 *stream);
    virtual int LS_004974e0(Class_0073d078 *stream);
    virtual LSClass_0074c954 *LS_0047ce30(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef LSType_00488a20 Element;
    void LS_004981c0(int size, int grow, int release);      // MFC's SetSize
    void LS_004983b0();                 // the destructor

    LSType_00488a20 *field_4;
    int field_8;
    int field_c;
    int field_10;
};

// The commands what's selected can be given, sorted (vtable 0x731024; its
// function to compare two follows the array)
class Class_00731024 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004951f0(Class_0073d078 *stream);
    virtual int FUN_004954a0(Class_0073d078 *stream);
    virtual Class_00731024 *FUN_00496c60(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_0047ae00 Element;
    typedef int (__stdcall *Order)(const Type_0047ae00 *a, const Type_0047ae00 *b);

    Class_00731024 *FUN_00495e50(Order order);  // the constructor
    void FUN_00495fe0();                // the destructor
    void FUN_0047a580(int size, int grow, int release);     // MFC's SetSize
    int FUN_00477e00(int command);      // a command's index, or -1
    void FUN_00478340();                // none
    void FUN_00477e30(const Type_0047ae00 &command);    // one added; if it's there already, the two
                                        // made one
    void FUN_004783d0();                // sorted
    void FUN_0047a940(int first, int last);     // and a part of it; to the end if last is -1

    Type_0047ae00 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
    Order field_14;
};

// The order the interface keeps them in: by key, then parameter
extern "C" int __stdcall FUN_00495e00(const Type_0047ae00 *a, const Type_0047ae00 *b);

// A voice held
struct Type_00497460 {
    __forceinline Type_00497460() : field_0(0) {}

    Type_00497460 *FUN_00497460(unsigned flags);    // the deleting destructor

    Type_00675a30 *field_0;
};

// An array of them (vtable 0x731014; the game's +0x344)
class Class_00731014 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00731014 *FUN_00496ea0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_004970f0(int size, int grow, int release);     // MFC's SetSize

    Type_00497460 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A command and the objects it's for (0x18 bytes): commands that differ by
// their targets alone are put together before they're sent (0x491810)
struct Type_00497490 {
    __forceinline Type_00497490()
    {
        field_0 = 0;
        construct_array(&field_4);
    }

    Type_00497490 *FUN_00497490(unsigned flags);    // the deleting destructor

    Class_0072dd94 *field_0;            // held
    Class_0072bcd4 field_4;
};

// An array of them (vtable 0x731148)
class Class_00731148 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00731148 *FUN_00496f10(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00497550(int size, int grow, int release);     // MFC's SetSize
    Type_00497490 *FUN_00496c40(int index);     // an element

    Type_00497490 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The orders kept for later (0x28 bytes; vtable 0x735100; constructor
// 0x5269f0; the game's +0x250)
class Class_00735100 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00526b00(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_00526e50(Class_0073d078 *stream);   // written to one
    virtual Class_00735100 *FUN_00526a20(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    Class_00735100 *FUN_005269f0();     // the constructor
    void FUN_00526aa0();                // the destructor
    Class_0073a940 *FUN_004c82b0();     // its +0xc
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
    Class_00735110 field_14;            // the records, as DAT_00789d54 has the race's
};

// Objects by their numbers (a unit's +0x6c), as the commands sent name them:
// a block that grows (0xc bytes)
class Type_00491420 {
public:
    void FUN_00491410();                // the destructor
    Type_00491420 *FUN_00491420(const Type_00491420 *from);     // an assignment
    void FUN_004914b0(const int *from, int count);  // the numbers set
    void FUN_00491530(const int *from, int count);  // more added
    void FUN_004915c0(const int *gone, int count);  // some taken out
    void FUN_004916e0(int number);      // one added (add(), out of line)

    int count() const { return field_4; }
    __forceinline void add(int number)
    {
        if (field_4 < field_0) {
            field_8[field_4] = number;
            field_4++;
        } else {
            int *old = field_8;
            field_0 += 10;
            field_8 = (int *)FUN_006f32e0(field_0 * sizeof(int));
            if (old) {
                memcpy(field_8, old, field_4 * sizeof(int));
                FUN_0071e2bc(old);
            }
            field_8[field_4] = number;
            field_4++;
        }
    }

    int field_0;                        // room for how many
    int field_4;                        // how many
    int *field_8;                       // the numbers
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
    BYTE field_24;                      // the objects it's for: what 0x492340 returns of
                                        // what's selected, or 4, those given
    BYTE unknown_25;
    WORD field_26;                      // how many numbers follow,
    int field_28[1];                    // their low words before their high ones
};
#pragma pack(pop)

// What the command 0x123 carries, over its parameters (16 bytes)
struct Type_0048e120 {
    int field_0[4];
};

class Class_0072dd94;

// A command handed over by value, held while it lasts
struct Type_00491cb0_a {
    __forceinline Type_00491cb0_a(Class_0072dd94 *command) : field_0(command)
    {
        if (field_0)
            ++field_0->field_8;
    }
    __forceinline Type_00491cb0_a(const Type_00491cb0_a &other) : field_0(other.field_0)
    {
        if (field_0)
            ++field_0->field_8;
    }
    __forceinline ~Type_00491cb0_a() { release(field_0); }

    Class_0072dd94 *field_0;
};

// A slot that holds a command
struct Type_00491cb0 {
    Class_0072dd94 *field_0;

    int FUN_00491cb0(Type_00491cb0_a command);  // whether the command is the same but for its
                                        // type and target; it's let go of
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
    struct {
        int field_0;
        int field_4;
    } field_34[4];
    int field_54;                       // how many characters its name has
    WCHAR field_58[1];
};

// By player, at the game's +0x458 (0x3c bytes): its files' ids, as its
// machine sends them (0x4939c0) and the others read them (0x493d70)
struct Type_00493d70 {
    int field_0;
    int field_4;                        // whether they've come
    Class_007309d0 field_8;             // the files 0x475e30 finds,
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

#define STATIC_STRING(string, destroyed) STATIC_STRING_OF(Type_006fe590, string, destroyed)
#define STATIC_TEXT(string, destroyed) STATIC_STRING_OF(LSType_00715ff0, string, destroyed)
#define STATIC_STRING_OF(type, string, destroyed)                               \
    extern "C" type string;                                                     \
    extern "C" void destroyed()                                                 \
    {                                                                           \
        type::Buffer *buffer = string.field_0;                                  \
        if (buffer) {                                                           \
            buffer->field_0--;                                                  \
            if (!*(volatile unsigned *)&buffer->field_0)                        \
                FUN_0071e2bc(buffer);                                           \
        }                                                                       \
        string.field_0 = 0;                                                     \
    }
// Made, unless its bit in the function's guard is set
#define START_STATIC(string, guard, bit, destroyed)                             \
    if (!(guard & bit)) {                                                       \
        guard |= bit;                                                           \
        string.init();                                                          \
        atexit(destroyed);                                                      \
    }

#endif
