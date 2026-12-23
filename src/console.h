// The console's commands and variables: each a name, a help text and either
// a variable's address or a function, given by most subsystems in static
// initializers (311 calls of 0x6f1480). A line of text runs one, sets it or
// shows it (0x6f1f00); a line can also wait for a time (0x6f2320).
#ifndef E2150_CONSOLE_H
#define E2150_CONSOLE_H

#include <windows.h>
#include "array.h"
#include "collection.h"
#include "counted.h"
#include "string.h"

// What a command's argument and result can be (Type_006f0090::field_8 has
// one in its low four bits and one in the next four)
enum {
    KIND_NONE = 1,
    KIND_INT = 2,
    KIND_UNSIGNED = 3,                  // read with strtoul, shown as an int is
    KIND_FLOAT = 4,
    KIND_TEXT = 5
};

// The other bits of Type_006f0090::field_8
enum {
    COMMAND_NO_ARGUMENT = 0x100,        // an argument is refused
    COMMAND_DEFAULT = 0x200,            // field_14 stands for a missing argument
    COMMAND_BIT = 0x400,                // the variable's bits field_18, on or off
    COMMAND_FUNCTION = 0x800            // a function, not a variable
};

// A value of one of the kinds
union Type_006f1910 {
    int field_0;
    unsigned field_0_unsigned;
    float field_0_float;
    const char *field_0_text;
};

// One given as a limit, by its constructor: of an int or of a float, which
// have the same code
struct Type_006f0080 {
    Type_006f0080(int value);
    Type_006f0080(float value);

    Type_006f1910 field_0;
};

// Where a command goes: a variable, or a function of the argument's kind
// giving the result's, with the object before the argument if there is one
union Type_006f1650 {
    Type_006f1910 *variable;
    void (__stdcall *run)(Type_006f1910 argument);
    int (__stdcall *run_int)(Type_006f1910 argument);
    float (__stdcall *run_float)(Type_006f1910 argument);
    int (__stdcall *run_object_int)(void *object, Type_006f1910 argument);
    float (__stdcall *run_object_float)(void *object, Type_006f1910 argument);
    int (__stdcall *text)(const char *argument);
};

// The kinds' limits when a command gives none (a static in an inline
// function, at 0xa66d44): the lowest and the highest, by kind - 1
struct Type_00a66d44 {
    Type_00a66d44();
    ~Type_00a66d44() {}

    Type_006f1910 field_0[KIND_TEXT][2];
};

// A command or a variable (0x24 bytes)
class Type_006f0090 {
public:
    // The constructors. The name is a format (printf's), but the first
    // three take its arguments from after the variable itself, not from the
    // stack: a va_start of a reference.
    Type_006f0090 *__cdecl FUN_006f0090(const char *name, int &variable, ...);
    Type_006f0090 *__cdecl FUN_006f0260(const char *name, unsigned &variable, ...);
    Type_006f0090 *__cdecl FUN_006f0430(const char *name, float &variable, ...);
    // Of a function giving nothing: of no argument, an int, an unsigned, a text
    Type_006f0090 *__cdecl FUN_006f0600(const char *name, void (__stdcall *function)(), ...);
    Type_006f0090 *__cdecl FUN_006f07c0(const char *name, void (__stdcall *function)(int), ...);
    Type_006f0090 *__cdecl FUN_006f0980(const char *name, void (__stdcall *function)(unsigned), ...);
    Type_006f0090 *__cdecl FUN_006f0b40(const char *name, void (__stdcall *function)(const char *), ...);
    // Of a function giving an int: of no argument, an int, a text
    Type_006f0090 *__cdecl FUN_006f0d00(const char *name, int (__stdcall *function)(), ...);
    Type_006f0090 *__cdecl FUN_006f0ec0(const char *name, int (__stdcall *function)(int), ...);
    Type_006f0090 *__cdecl FUN_006f1080(const char *name, int (__stdcall *function)(const char *), ...);
    // The same of a text, called with an object: the first argument after
    // the function, which the name's format starts at too
    Type_006f0090 *__cdecl FUN_006f1240(const char *name, int (__stdcall *function)(Type_006f1910), ...);

    // Set while it's made, each giving itself: the limits, the bits (its
    // values 0 and 1), what stands for a missing argument
    Type_006f0090 *FUN_006f1410(Type_006f0080 lowest, Type_006f0080 highest);
    Type_006f0090 *FUN_006f1430(Type_006f0080 bits);
    Type_006f0090 *FUN_006f1460(Type_006f0080 value);

    void FUN_004630c0();                // the destructor, out of line (src/setup.cpp)

    int FUN_006f1480();                 // a copy added to the console's; 0 if the name is taken

    Type_006f0090 *FUN_006f15d0(const Type_006f0090 *other);    // the assignment
    Type_006f0090 *FUN_006f2800();      // the constructor: no name

    int FUN_006f1650(const char *text); // run or set with the argument in the text, and shown
    // The argument read from the text; given: whether there was one. 0,
    // with a message, if it's no such argument.
    int FUN_006f1790(const char *text, Type_006f1910 *argument, int *given);
    // Its result (or the variable) shown, and the argument; 0 with nowhere to write
    int FUN_006f1910(const Type_006f1910 *result, const Type_006f1910 *argument);
    void FUN_006f1a60();                // its kinds, name, limits and help shown

    __forceinline void construct()
    {
        field_0.field_0 = 0;
        field_0.init();
        field_4.field_0 = 0;
        field_4.init();
    }
    __forceinline void destruct()
    {
        field_4.release();
        field_4.field_0 = 0;
        field_0.release();
        field_0.field_0 = 0;
    }
    __forceinline void copy(const Type_006f0090 *other)
    {
        field_0.ref(&other->field_0);
        field_4.ref(&other->field_4);
        field_8 = other->field_8;
        field_c = other->field_c;
        field_10 = other->field_10;
        field_14 = other->field_14;
        field_18 = other->field_18;
        field_1c = other->field_1c;
        field_20 = other->field_20;
    }

    Type_006fe590 field_0;              // its name
    Type_006fe590 field_4;              // its help
    int field_8;                        // bits: the kinds, COMMAND_*
    Type_006f1910 field_c;              // the lowest
    Type_006f1910 field_10;             // the highest
    Type_006f1910 field_14;             // for a missing argument
    int field_18;                       // the bits COMMAND_BIT changes
    Type_006f1650 field_1c;             // what it runs or sets
    void *field_20;                     // the object, 0 for none
};

// A command that is only made to be added: a temporary, which one of the
// constructors fills in
struct Command : public Type_006f0090 {
    __forceinline ~Command() { destruct(); }
};

// A line waiting for its time (0x1c bytes; made inline, 0x6f2320)
class Class_0073d044 : public Class_0073d150 {
public:
    static const Vftable vftable;

    Class_0073d044 *FUN_006f25b0(unsigned flags);   // the deleting destructor (slot 3)

    unsigned field_c;                   // the time
    int field_10;                       // the time until it's run again, 0 for never
    int field_14;                       // how many times more, 0 for ever
    Type_006fe590 field_18;             // the line
};

// The waiting lines (0x18 bytes), sorted: the shape of the arrays in
// src/array.h, with what decides an element's place
class Class_0073d034 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073d034 *FUN_006f2e60(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // The size (shared with src/array.h's Class_0072bcd4)
    void FUN_0056cee0(int size, int grow, int release);

    // Elements first to first + count let go of and the rest moved down
    // (MFC's RemoveAt)
    __forceinline void remove_at(int index, int count)
    {
        int move = field_8 - (index + count);
        let_go(&field_4[index], count);
        if (move)
            memcpy(&field_4[index], &field_4[index + count], move * sizeof *field_4);
        field_8 -= count;
    }

    // MFC's InsertAt, with a count of 1
    __forceinline void insert_at(int index, Class_0073d044 *item, int count)
    {
        if (index >= field_8) {
            FUN_0056cee0(index + count, -1, 1);
        } else {
            int size = field_8;
            FUN_0056cee0(size + count, -1, 1);
            let_go(&field_4[size], count);
            FUN_0071eb10(&field_4[index + count], &field_4[index], (size - index) * sizeof *field_4);
            construct_elements((Reference *)&field_4[index], count);
        }
        for (; count; count--) {
            Class_0073d044 **slot = &field_4[index++];
            Class_0073d044 *old = *slot;
            *slot = item;
            if (item)
                item->field_8++;
            ::release(old);
        }
    }

    // The item put after the last it goes after
    __forceinline void add_sorted(Class_0073d044 *item)
    {
        int from = 0, to = field_8;
        while (from < to) {
            int middle = (to + from) / 2;
            if (field_14(&field_4[middle], item))
                from = middle + 1;
            else
                to = middle;
        }
        insert_at(from, item, 1);
    }

    // An element as its constructor leaves it
    struct Reference {
        Reference() : object(0) {}
        Class_0073d044 *object;
    };

    static __forceinline void let_go(Class_0073d044 **elements, int count)
    {
        for (; count; count--, elements++)
            ::let_go(*elements);
    }

    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (field_4) {
            let_go(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }

    Class_0073d044 **field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
    // Whether the item goes after the element
    int (__stdcall *field_14)(Class_0073d044 *const *element, const Class_0073d044 *item);
};

// The vtable a Class_0073d034 has while it lives (the constructor's), the
// same four slots
class Class_0073d014 {
public:
    static const Vftable vftable;
};

// The console (0x38 bytes): the array of its commands (the shape of
// Class_0072b6a0, whose SetSize it uses), then the rest
class Class_0073d024 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_0073d024 *FUN_006f2ef0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Class_0073d024 *FUN_006f1d70();     // the constructor
    void FUN_006f1db0();                // the destructor
    // Where it writes, and a line to run first (or 0); 0 without the first
    int FUN_006f1ed0(void (__stdcall *write)(const WCHAR *text), const char *line);
    // A line run: a command with its argument, "@" and a file of lines, or
    // "[+[+]]time[,period[,count]]:" and a line to run then
    int FUN_006f1f00(const char *line);
    // A line to run at a time (from: 0 as given, 1 from now, 2 from the
    // last one's), again after each period, count times
    int FUN_006f2320(unsigned time, int period, int count, int from, const char *line);
    // The time (one more, if less than 0) and the lines due run; whether
    // any was
    int FUN_006f2600(int time);
    int FUN_006f2830(Type_006f0090 *command);   // added, unless the name is taken
    int FUN_006f29a0(const char *name); // the name's place, or -1

    // A text written, formatted (__cdecl: a member with ...); 0 with nowhere to write
    int __cdecl FUN_006f27b0(const char *format, ...);

    void FUN_006c5cd0(int size, int grow, int release);     // the size (src/array.h's Class_0072b6a0)

    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (field_4) {
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }

    // 0x6f29a0 inline
    __forceinline int find(const char *name)
    {
        int i;
        for (i = field_8 - 1; i >= 0; i--) {
            Type_006f0090 *command = field_4[i];
            if (_stricmp(command->field_0.field_0->field_c, name) == 0)
                break;
        }
        return i;
    }

    // 0x6f2830 inline, where SetSize isn't
    __forceinline int add(Type_006f0090 *command)
    {
        for (int i = field_8 - 1; i >= 0; i--) {
            const char *name = command->field_0.field_0->field_c;
            Type_006f0090 *other = field_4[i];
            if (_stricmp(other->field_0.field_0->field_c, name) == 0)
                return 0;
        }
        int index = field_8;
        if (index >= field_8)
            FUN_006c5cd0(index + 1, -1, 1);
        field_4[index] = command;
        return 1;
    }

    typedef Type_006f0090 *Element;
    Type_006f0090 **field_4;            // the commands
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step
    Class_0073d034 field_14;            // the waiting lines
    unsigned field_2c;                  // the time
    unsigned field_30;                  // the time of the last line made to wait
    void (__stdcall *field_34)(const WCHAR *text);   // where it writes
};

extern "C" Class_0073d024 DAT_00759fe0;

// The console's commands about itself: the commands a pattern fits (all,
// without one) shown, the waiting lines of the times shown, or dropped
extern "C" void __stdcall FUN_006f29e0(const char *pattern);
extern "C" int __stdcall FUN_006f2c00(const char *times);
extern "C" int __stdcall FUN_006f2ca0(const char *times);

// 0 if a text fits a pattern of "?" and "*", case blind
extern "C" int __stdcall FUN_006f2ab0(const char *pattern, const char *text);

// Up to count numbers with commas between them read into numbers; where it
// stopped (at the 0, if the text is only that)
extern "C" const char *__stdcall FUN_006f2da0(const char *text, int count, int *numbers);

#endif
