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
    UnitCommand *construct_of_type_2();         // the same with type 2
    UnitCommand *construct_copy(const UnitCommand *from);       // a copy, its target held too
    UnitCommand *own_deleting_destructor(unsigned flags);  // the deleting destructor
    int own_read(Stream *stream);               // read
    int own_write(Stream *stream);              // written

    CountedObject *construct_counted();         // the base's constructor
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
    int entry;                          // -1 at first
    int second_entry;                   // -1 at first
    CountedObject *target_object;       // the target, held (an attack's, an escort's, ...);
                                        // the destructor lets go of it
};

// What the game knows of a command's type, by number: an element of the
// sorted array at g_command_types 
class CommandType {
public:
    CommandType *construct();                   // the constructor
    void clear();                               // the same again, on one in use
    int is_before(const CommandType *other) const;          // whether its type is less
    CommandType *copy(const CommandType *from); // an assignment

    int type;                           // the type
    BYTE click_kind;                    // 0 at first
    BYTE layers;                        // 3 at first
    BYTE target_kind;                   // 4 at first
    int cursor;                         // 0 at first
    BYTE mark;                          // 0 at first
};

// An array of them (the shape of MFC's CArray), sorted by type and looked up
// by it. The classes it's built on, one adding to the other, have only their
// vtables here
class UnitCommandArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                       // read
    virtual int write(Stream *stream);                      // written
    virtual UnitCommandArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    UnitCommandArray *construct();      // the constructors, each calling the one below it
    UnitCommandArray *construct_sorted_by_type();
    UnitCommandArray *construct_sorted(int (__stdcall *less)(const CommandType *a,
                                                             const CommandType *b));
    UnitCommandArray *construct_typed();
    UnitCommandArray *construct_empty();
    UnitCommandArray *construct_root();
    void destruct();                    // the destructor
    void destruct_array();
    void FUN_00432270();                // the root's
    UnitCommandArray *delete_sorted_by_type(unsigned flags);  // the deleting destructors of those
    UnitCommandArray *delete_sorted(unsigned flags);  // between
    UnitCommandArray *delete_typed(unsigned flags);
    UnitCommandArray *delete_array(unsigned flags);
    void destruct_sorted_by_type();     // their destructors, each the same jump
    void destruct_sorted();
    void destruct_typed();

    int index_of_type(int type);        // the index of a type, or -1
    int get_count();                    // how many
    CommandType *at(int index);                 // an element
    void remove_all();                  // emptied
    int insert_in_order(const CommandType *element);    // one put in its place: its index
    void set_size(int size, int grow, int release);     // MFC's SetSize
    void insert_at(int index, const CommandType *element, int count);       // InsertAt
    int add(const CommandType *element);                // Add
    void set_at_grow(int index, const CommandType *element);        // SetAtGrow

    CommandType *elements;              // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
    int (__stdcall *is_before)(const CommandType *a, const CommandType *b);     // whether a
                                        // is before b
};

// The array the next derives from, known by the vtable its destructor sets
struct CommandArrayBase {
    static const Vftable vftable;
};

// A unit's commands, in turn (0x14 bytes, CActive's,
// src/unit.h; its first three slots the arrays', src/array.h): the shape of
// the game's arrays, its elements commands
class CommandArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read, and
    virtual int write(Stream *stream);                  // written: 1
    virtual CommandArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // The size, as every array of counted objects sets it; grow, unless -1,
    // the step; release: the elements let go of
    void set_size(int size, int grow, int release);

    UnitCommand **at_called(int index);         // an element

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
        set_vftable(this, &CommandArrayBase::vftable);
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

// A command in a menu (0x28 bytes)
struct MenuCommand {
    int command_type;                   // the command
    int has_second_name;
    int units_differ;
    int is_hidden;                      // these three 0
    int works_by_key;                   // 1
    WideText command_name;              // its name
    int parameter;                      // its parameter: a level's number, for one
    WideText second_name;               // empty
    int key;                            // its key
    WideText description;               // what it does, if there's a text for it

    void destruct();                    // the destructor
    MenuCommand *assign(const MenuCommand *other);              // its operator =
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
        units_differ = 0;
        is_hidden = 0;
        works_by_key = 1;
        look_up_text(&command_name, name);
        this->parameter = parameter;
        key = g_characters_by_key[command_type];
        if (description)
            look_up_text(&this->description, description);
    }
    // One by its texts, construct_with's code inline
    __forceinline MenuCommand(int command, int parameter, int key, const WCHAR *name,
                              const WCHAR *second, const WCHAR *description, int c, int d)
    {
        command_name.init();
        second_name.init();
        this->description.init();
        set(command, parameter, key, name, second, description, c, d);
    }
    // A script's: its number, parameter, key and texts (src/unitcommands.cpp)
    MenuCommand *construct_with(int command, int parameter, int key, const WCHAR *name,
                                const WCHAR *second, const WCHAR *description, int hidden,
                                  int by_key);
    // The same inline
    __forceinline MenuCommand *set(int command, int parameter, int key, const WCHAR *name,
                                   const WCHAR *second, const WCHAR *description, int c, int d)
    {
        command_type = command;
        if (second)
            has_second_name = 1;
        else
            has_second_name = 0;
        units_differ = 0;
        is_hidden = c;
        works_by_key = d;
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
