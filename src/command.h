// The commands: what a unit or a player is told to do, by type (the
// Command* script natives, the interface, the diplomacy natives).
#ifndef E2150_COMMAND_H
#define E2150_COMMAND_H

#include <string.h>
#include "counted.h"
#include "array.h"
#include "string.h"

// A command (0x28 bytes, from the pool FUN_004614b0 allocates from;
// constructed by FUN_00455b50, given its type)
class Class_0072dd94 : public Class_0073d150 {
public:
    static const Vftable vftable;

    Class_0072dd94 *FUN_00455b50(int type);    // the constructor: the parameters cleared
    Class_0072dd94 *FUN_00455a60();             // the same with type 2
    Class_0072dd94 *FUN_00455be0(const Class_0072dd94 *from);   // a copy, its target held too
    Class_0072dd94 *FUN_00455af0(unsigned flags);   // slot 3, the deleting destructor
    int FUN_00455c80(Class_0073d078 *stream);   // slot 1: read
    int FUN_00455da0(Class_0073d078 *stream);   // slot 2: written

    Class_0073d150 *FUN_006ffbe0();             // the base's constructor
    void FUN_0054f920();                        // the base's destructor

    Class_0073d150 *target()
    {
        return ((Type_00537590 *)&field_24)->FUN_004a5110();
    }

    WORD field_c;                       // the type: 7 a move, 0x11d SetEnemy's, ...
    WORD unknown_0e;
    BYTE field_10[6];                   // the parameters, as the type has them: a move's x, y
                                        // and z; the diplomacy natives' two players' numbers
    BYTE field_16[2];                   // not set by the constructor
    DWORD field_18;                     // 0 at first
    int field_1c;                       // -1 at first
    int field_20;                       // -1 at first
    Class_0073d150 *field_24;           // the target, held (an attack's, an escort's, ...);
                                        // the destructor 0x455af0 releases it
};

// What the game knows of a command's type, by number: an element of the
// sorted array at DAT_0075e3b0 (constructor 0x4589d0)
class Type_004589d0 {
public:
    Type_004589d0 *FUN_004589d0();              // the constructor
    void FUN_00458a40();                        // the same again, on one in use
    int FUN_004589f0(const Type_004589d0 *other) const;     // whether its type is less
    Type_004589d0 *FUN_00458a10(const Type_004589d0 *from); // an assignment

    int field_0;                        // the type
    BYTE field_4;                       // 0 at first
    BYTE field_5;                       // 3 at first
    BYTE field_6;                       // 4 at first
    int field_8;                        // 0 at first
    BYTE field_c;                       // 0 at first
};

// An array of them (vtable 0x72ddf0; the shape of MFC's CArray), and the
// sorted ones built on it, each with a vtable of its own: 0x72dde0 (read
// and written), 0x72ddd0 (with a comparison), 0x72ddc0 (by type) and
// 0x72ddb0 (looked up by type)
class Class_0072ddb0 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00458b20(Class_0073d078 *stream);       // read
    virtual int FUN_00458ba0(Class_0073d078 *stream);       // written
    virtual Class_0072ddb0 *FUN_00456000(unsigned flags);   // the deleting destructor

    static const Vftable vftable;

    Class_0072ddb0 *FUN_00455fd0();     // the constructors, each calling the one below it
    Class_0072ddb0 *FUN_00458b00();
    Class_0072ddb0 *FUN_00458c60(int (__stdcall *less)(const Type_004589d0 *a,
                                                       const Type_004589d0 *b));
    Class_0072ddb0 *FUN_00458cb0();
    Class_0072ddb0 *FUN_00458d00();
    Class_0072ddb0 *FUN_00458d20();
    void FUN_00455fc0();                // the destructor, a jump to 0x458ec0
    void FUN_00458ec0();
    void FUN_00431d00();                // the root's
    Class_0072ddb0 *FUN_00458c10(unsigned flags);   // the deleting destructors of those
    Class_0072ddb0 *FUN_00458c80(unsigned flags);   // between
    Class_0072ddb0 *FUN_00458cd0(unsigned flags);
    Class_0072ddb0 *FUN_004590c0(unsigned flags);
    void FUN_00455ff0();                // their destructors, each the same jump
    void FUN_00456030();
    void FUN_00456040();

    int FUN_00455ec0(int type);         // the index of a type, or -1
    int FUN_00536cf0();                 // how many
    Type_004589d0 *FUN_00458ea0(int index);     // an element
    void FUN_00458e90();                // emptied
    int FUN_00458f00(const Type_004589d0 *element);     // one put in its place: its index
    void FUN_00458d30(int size, int grow, int a);       // MFC's SetSize
    void FUN_00459110(int index, const Type_004589d0 *element, int count);  // InsertAt
    int FUN_004590f0(const Type_004589d0 *element);     // Add
    void FUN_00459220(int index, const Type_004589d0 *element);     // SetAtGrow

    Type_004589d0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
    int (__stdcall *field_14)(const Type_004589d0 *a, const Type_004589d0 *b);  // whether a
                                        // is before b
};

// The array the next derives from, known by the vtable its destructor sets
struct Class_0072bcb8 {
    static const Vftable vftable;
};

// A unit's commands, in turn (0x14 bytes, a member at the unit's +0xdc,
// src/unit.h; its first three slots the arrays', src/array.h): the shape of
// the game's arrays, its elements commands
class Class_0072bca8 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_004159c0(Class_0073d078 *stream);   // read, and
    virtual int FUN_00474150(Class_0073d078 *stream);   // written: 1
    virtual Class_0072bca8 *FUN_00416220(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // The size (0x56cee0, which the counted arrays share); grow, unless -1,
    // the step; release: the elements let go of
    void FUN_0056cee0(int size, int grow, int release);

    Class_0072dd94 **FUN_004961d0(int index);   // an element

    // The constructor and the destructor, inline
    __forceinline void construct()
    {
        field_4 = 0;
        field_10 = 0;
        field_c = 0;
        field_8 = 0;
        set_vftable(this, &vftable);
    }
    __forceinline void destruct()
    {
        set_vftable(this, &Class_0072bcb8::vftable);
        if (field_4) {
            destruct_elements(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }
    static __forceinline void destruct_elements(Class_0072dd94 **elements, int count)
    {
        for (; count; count--, elements++)
            ((Type_00404820 *)elements)->FUN_00404820(0);
    }

    // MFC's RemoveAll and RemoveAt, inline
    __forceinline void remove_all()
    {
        if (field_4) {
            let_go(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        field_8 = field_c = 0;
    }
    __forceinline void remove_at(int index)
    {
        int move = field_8 - (index + 1);
        let_go(&field_4[index], 1);
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }
    static __forceinline void let_go(Class_0072dd94 **elements, int count)
    {
        for (; count; count--, elements++)
            if (*elements)
                (*elements)->give_up();
    }

    Class_0072dd94 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A counted reference stored: the new one held, the old one released, as
// the game has it inline (0x455b50, the Command* natives with a target).
inline void hold(Class_0073d150 *&slot, Class_0073d150 *object)
{
    Class_0073d150 *old = slot;
    slot = object;
    if (object)
        ++object->field_8;
    release(old);
}

// The same for a slot of a class deriving from it
template <class T>
inline void hold(T *&slot, T *object)
{
    T *old = slot;
    slot = object;
    if (object)
        ++object->field_8;
    release(old);
}

// A block from the commands' pool (0x4614b0; __stdcall, ret 4)
extern "C" void *__stdcall FUN_004614b0(unsigned size);

// A new command of the type, as the game makes one inline
inline Class_0072dd94 *make_command(int type)
{
    Class_0072dd94 *command = (Class_0072dd94 *)FUN_004614b0(sizeof(Class_0072dd94));
    return command ? command->FUN_00455b50(type) : 0;
}

// The key a command has in the interface, by its number
extern "C" WORD DAT_0075e91c[];

// A command in a menu (0x28 bytes; destructor 0x47ae00, inline where one is
// made)
struct Type_0047ae00 {
    int field_0;                        // the command
    int field_4;
    int field_8;
    int field_c;                        // these three 0
    int field_10;                       // 1
    LSType_00715ff0 field_14;           // its name
    int field_18;                       // its parameter: a level's number, for one
    LSType_00715ff0 field_1c;           // empty
    int field_20;                       // its key
    LSType_00715ff0 field_24;           // what it does, if there's a text for it

    void FUN_0047ad00();                // the destructor
    Type_0047ae00 *FUN_0047ad60(const Type_0047ae00 *other);    // its operator =
    __forceinline Type_0047ae00()       // its texts empty, the rest not set
    {
        field_14.init();
        field_1c.init();
        field_24.init();
    }
    __forceinline Type_0047ae00(int command, const char *name, const char *description,
                                int parameter)
    {
        field_14.init();
        field_1c.init();
        field_24.init();
        field_0 = command;
        field_4 = 0;
        field_8 = 0;
        field_c = 0;
        field_10 = 1;
        look_up_text(&field_14, name);
        field_18 = parameter;
        field_20 = DAT_0075e91c[field_0];
        if (description)
            look_up_text(&field_24, description);
    }
    // One by its texts, FUN_005363b0's code inline
    __forceinline Type_0047ae00(int command, int parameter, int key, const WCHAR *name,
                                const WCHAR *second, const WCHAR *description, int c, int d)
    {
        field_14.init();
        field_1c.init();
        field_24.init();
        set(command, parameter, key, name, second, description, c, d);
    }
    // A script's: its number, parameter, key and texts (src/unitcommands.cpp)
    Type_0047ae00 *FUN_005363b0(int command, int parameter, int key, const WCHAR *name,
                                const WCHAR *second, const WCHAR *description, int c, int d);
    // The same inline
    __forceinline Type_0047ae00 *set(int command, int parameter, int key, const WCHAR *name,
                                     const WCHAR *second, const WCHAR *description, int c, int d)
    {
        field_0 = command;
        if (second)
            field_4 = 1;
        else
            field_4 = 0;
        field_8 = 0;
        field_c = c;
        field_10 = d;
        if (name)
            field_14.assign(name);
        field_18 = parameter;
        if (second)
            field_1c.assign(second);
        field_20 = key;
        if (description)
            field_24.assign(description);
        return this;
    }
    Type_0047ae00 *FUN_0047ae00(unsigned flags);    // the deleting destructor
    __forceinline ~Type_0047ae00()
    {
        field_24.destroy();
        field_1c.destroy();
        field_14.destroy();
    }
};

#endif
