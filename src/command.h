// The commands: what a unit or a player is told to do, by type (the
// Command* script natives, the interface, the diplomacy natives).
#ifndef E2150_COMMAND_H
#define E2150_COMMAND_H

#include <string.h>
#include "counted.h"
#include "array.h"
#include "string.h"

// A command (0x28 bytes, from the pool allocate_command allocates from;
// constructed by construct, given its type)
class UnitCommand : public CountedObject {
public:
    static const Vftable vftable;

    UnitCommand *construct(int type);          // the constructor: the parameters cleared
    UnitCommand *FUN_00455a60();                // the same with type 2
    UnitCommand *FUN_00455be0(const UnitCommand *from);         // a copy, its target held too
    UnitCommand *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written

    CountedObject *FUN_006ffbe0();              // the base's constructor
    void destruct();                            // the base's destructor

    CountedObject *target()
    {
        return ((HeldCounted *)&target_object)->get();
    }

    WORD type;                          // the type: 7 a move, 0x11d SetEnemy's, ...
    WORD unknown_0e;
    BYTE parameters[6];                 // the parameters, as the type has them: a move's x, y
                                        // and z; the diplomacy natives' two players' numbers
    BYTE field_16[2];                   // not set by the constructor
    DWORD parameter;                    // one more parameter, as the type has it: a research item, a
                                        // shield, a player's number; 0 at first
    int field_1c;                       // -1 at first
    int field_20;                       // -1 at first
    CountedObject *target_object;       // the target, held (an attack's, an escort's, ...);
                                        // the destructor 0x455af0 releases it
};

// What the game knows of a command's type, by number: an element of the
// sorted array at g_command_types (constructor 0x4589d0)
class CommandType {
public:
    CommandType *construct();                   // the constructor
    void FUN_00458a40();                        // the same again, on one in use
    int FUN_004589f0(const CommandType *other) const;       // whether its type is less
    CommandType *FUN_00458a10(const CommandType *from); // an assignment

    int type;                           // the type
    BYTE field_4;                       // 0 at first
    BYTE layers;                        // 3 at first
    BYTE target_kind;                   // 4 at first
    int field_8;                        // 0 at first
    BYTE field_c;                       // 0 at first
};

// An array of them (vtable 0x72ddf0; the shape of MFC's CArray), and the
// sorted ones built on it, each with a vtable of its own: 0x72dde0 (read
// and written), 0x72ddd0 (with a comparison), 0x72ddc0 (by type) and
// UnitCommandArray (looked up by type)
class UnitCommandArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_00458b20(Stream *stream);               // read
    virtual int FUN_00458ba0(Stream *stream);               // written
    virtual UnitCommandArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    UnitCommandArray *FUN_00455fd0();   // the constructors, each calling the one below it
    UnitCommandArray *FUN_00458b00();
    UnitCommandArray *FUN_00458c60(int (__stdcall *less)(const CommandType *a,
                                                         const CommandType *b));
    UnitCommandArray *FUN_00458cb0();
    UnitCommandArray *FUN_00458d00();
    UnitCommandArray *FUN_00458d20();
    void destruct();                    // the destructor, a jump to 0x458ec0
    void FUN_00458ec0();
    void FUN_00431d00();                // the root's
    UnitCommandArray *FUN_00458c10(unsigned flags);  // the deleting destructors of those
    UnitCommandArray *FUN_00458c80(unsigned flags);  // between
    UnitCommandArray *FUN_00458cd0(unsigned flags);
    UnitCommandArray *FUN_004590c0(unsigned flags);
    void FUN_00455ff0();                // their destructors, each the same jump
    void FUN_00456030();
    void FUN_00456040();

    int index_of_type(int type);        // the index of a type, or -1
    int get_count();                    // how many
    CommandType *at(int index);                 // an element
    void FUN_00458e90();                // emptied
    int FUN_00458f00(const CommandType *element);       // one put in its place: its index
    void set_size(int size, int grow, int a);           // MFC's SetSize
    void FUN_00459110(int index, const CommandType *element, int count);    // InsertAt
    int FUN_004590f0(const CommandType *element);       // Add
    void FUN_00459220(int index, const CommandType *element);       // SetAtGrow

    CommandType *elements;              // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
    int (__stdcall *is_before)(const CommandType *a, const CommandType *b);     // whether a
                                        // is before b
};

// The array the next derives from, known by the vtable its destructor sets
struct Class_0072bcb8 {
    static const Vftable vftable;
};

// A unit's commands, in turn (0x14 bytes, a member at the unit's +0xdc,
// src/unit.h; its first three slots the arrays', src/array.h): the shape of
// the game's arrays, its elements commands
class CommandArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004159c0(Stream *stream);           // read, and
    virtual int FUN_00474150(Stream *stream);           // written: 1
    virtual CommandArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // The size (0x56cee0, which the counted arrays share); grow, unless -1,
    // the step; release: the elements let go of
    void set_size(int size, int grow, int release);

    UnitCommand **FUN_004961d0(int index);      // an element

    // The constructor and the destructor, inline
    __forceinline void construct()
    {
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
        set_vftable(this, &vftable);
    }
    __forceinline void destruct()
    {
        set_vftable(this, &Class_0072bcb8::vftable);
        if (elements) {
            destruct_elements(elements, count);
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }
    static __forceinline void destruct_elements(UnitCommand **elements, int count)
    {
        for (; count; count--, elements++)
            ((ArrayElement *)elements)->deleting_destructor(0);
    }

    // MFC's RemoveAll and RemoveAt, inline
    __forceinline void remove_all()
    {
        if (elements) {
            let_go(elements, count);
            deallocate(elements);
            elements = 0;
        }
        count = room = 0;
    }
    __forceinline void remove_at(int index)
    {
        int move = count - (index + 1);
        let_go(&elements[index], 1);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }
    static __forceinline void let_go(UnitCommand **elements, int count)
    {
        for (; count; count--, elements++)
            if (*elements)
                (*elements)->give_up();
    }

    UnitCommand **elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// A counted reference stored: the new one held, the old one released, as
// the game has it inline (UnitCommand::construct, the Command* natives with a target).
inline void hold(CountedObject *&slot, CountedObject *object)
{
    CountedObject *old = slot;
    slot = object;
    if (object)
        ++object->references;
    release(old);
}

// The same for a slot of a class deriving from it
template <class T>
inline void hold(T *&slot, T *object)
{
    T *old = slot;
    slot = object;
    if (object)
        ++object->references;
    release(old);
}

// A block from the commands' pool (allocate_command; __stdcall, ret 4)
extern "C" void *__stdcall allocate_command(unsigned size);

// A new command of the type, as the game makes one inline
inline UnitCommand *make_command(int type)
{
    UnitCommand *command = (UnitCommand *)allocate_command(sizeof(UnitCommand));
    return command ? command->construct(type) : 0;
}

// The key a command has in the interface, by its number
extern "C" WORD g_characters_by_key[];

// A command in a menu (0x28 bytes; destructor 0x47ae00, inline where one is
// made)
struct MenuCommand {
    int command_type;                   // the command
    int has_second_name;
    int field_8;
    int field_c;                        // these three 0
    int field_10;                       // 1
    WideText command_name;              // its name
    int parameter;                      // its parameter: a level's number, for one
    WideText second_name;               // empty
    int key;                            // its key
    WideText description;               // what it does, if there's a text for it

    void destruct();                    // the destructor
    MenuCommand *FUN_0047ad60(const MenuCommand *other);        // its operator =
    __forceinline MenuCommand()         // its texts empty, the rest not set
    {
        command_name.init();
        second_name.init();
        description.init();
    }
    __forceinline MenuCommand(int command, const char *name, const char *description,
                              int parameter)
    {
        command_name.init();
        second_name.init();
        this->description.init();
        command_type = command;
        has_second_name = 0;
        field_8 = 0;
        field_c = 0;
        field_10 = 1;
        look_up_text(&command_name, name);
        this->parameter = parameter;
        key = g_characters_by_key[command_type];
        if (description)
            look_up_text(&this->description, description);
    }
    // One by its texts, FUN_005363b0's code inline
    __forceinline MenuCommand(int command, int parameter, int key, const WCHAR *name,
                              const WCHAR *second, const WCHAR *description, int c, int d)
    {
        command_name.init();
        second_name.init();
        this->description.init();
        set(command, parameter, key, name, second, description, c, d);
    }
    // A script's: its number, parameter, key and texts (src/unitcommands.cpp)
    MenuCommand *FUN_005363b0(int command, int parameter, int key, const WCHAR *name,
                              const WCHAR *second, const WCHAR *description, int c, int d);
    // The same inline
    __forceinline MenuCommand *set(int command, int parameter, int key, const WCHAR *name,
                                   const WCHAR *second, const WCHAR *description, int c, int d)
    {
        command_type = command;
        if (second)
            has_second_name = 1;
        else
            has_second_name = 0;
        field_8 = 0;
        field_c = c;
        field_10 = d;
        if (name)
            command_name.assign(name);
        this->parameter = parameter;
        if (second)
            second_name.assign(second);
        this->key = key;
        if (description)
            this->description.assign(description);
        return this;
    }
    MenuCommand *deleting_destructor(unsigned flags);  // the deleting destructor
    __forceinline ~MenuCommand()
    {
        description.destroy();
        second_name.destroy();
        command_name.destroy();
    }
};

#endif
