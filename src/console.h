// The console's commands and variables: each a name, a help text and either
// a variable's address or a function. Most subsystems add theirs as the program
// starts (ConsoleEntry::add). A line of text runs one, sets it or shows it
// (Console::run_line); a line can also wait for a time (Console::run_later).
//
// To add one: Command().add_int("Name", variable)->add(), or of the other
// constructors of ConsoleEntry the one for the variable's or function's kind.
#ifndef E2150_CONSOLE_H
#define E2150_CONSOLE_H

#include <windows.h>
#include "array.h"
#include "collection.h"
#include "counted.h"
#include "string.h"

// What a command's argument and result can be (ConsoleEntry::entry_flags has
// one in its low four bits and one in the next four)
enum {
    KIND_NONE = 1,
    KIND_INT = 2,
    KIND_UNSIGNED = 3,                  // read with strtoul, shown as an int is
    KIND_FLOAT = 4,
    KIND_TEXT = 5
};

// The other bits of ConsoleEntry::entry_flags
enum {
    COMMAND_NO_ARGUMENT = 0x100,        // an argument is refused
    COMMAND_DEFAULT = 0x200,            // default_argument stands for a missing one
    COMMAND_BIT = 0x400,                // changed_bits of the variable, on or off
    COMMAND_FUNCTION = 0x800            // a function, not a variable
};

// A value of one of the kinds
union ConsoleValue {
    int as_int;
    unsigned as_unsigned;
    float as_float;
    const char *as_text;
};

// One given as a limit, by its constructor: of an int or of a float, which
// have the same code
struct ConsoleLimit {
    ConsoleLimit(int value);
    ConsoleLimit(float value);

    ConsoleValue value;
};

// Where a command goes: a variable, or a function of the argument's kind
// giving the result's, with the object before the argument if there is one
union ConsoleTarget {
    ConsoleValue *variable;
    void (__stdcall *run)(ConsoleValue argument);
    int (__stdcall *run_int)(ConsoleValue argument);
    float (__stdcall *run_float)(ConsoleValue argument);
    int (__stdcall *run_object_int)(void *object, ConsoleValue argument);
    float (__stdcall *run_object_float)(void *object, ConsoleValue argument);
    int (__stdcall *text)(const char *argument);
};

// The kinds' limits when a command gives none: the lowest and the highest, by
// kind - 1
struct DefaultLimits {
    DefaultLimits();
    ~DefaultLimits() {}

    ConsoleValue by_kind[KIND_TEXT][2];
};

// A command or a variable (0x24 bytes)
class ConsoleEntry {
public:
    // The constructors. The name is a format (printf's), but the first
    // three take its arguments from after the variable itself, not from the
    // stack: a va_start of a reference.
    ConsoleEntry *__cdecl add_int(const char *name, int &variable, ...);
    ConsoleEntry *__cdecl set_variable(const char *name, unsigned &variable, ...);
    ConsoleEntry *__cdecl add_float(const char *name, float &variable, ...);
    // Of a function giving nothing: of no argument, an int, an unsigned, a text
    ConsoleEntry *__cdecl set_function(const char *name, void (__stdcall *function)(), ...);
    ConsoleEntry *__cdecl set_int_function(const char *name, void (__stdcall *function)(int), ...);
    ConsoleEntry *__cdecl set_unsigned_function(const char *name, void (__stdcall *function)(unsigned), ...);
    ConsoleEntry *__cdecl set_text_function(const char *name, void (__stdcall *function)(const char *), ...);
    // Of a function giving an int: of no argument, an int, a text
    ConsoleEntry *__cdecl add_int_function(const char *name, int (__stdcall *function)(), ...);
    ConsoleEntry *__cdecl set_int_int_function(const char *name, int (__stdcall *function)(int), ...);
    ConsoleEntry *__cdecl set_int_text_function(const char *name, int (__stdcall *function)(const char *),
                                                ...);
    // The same of a text, called with an object: the first argument after
    // the function, which the name's format starts at too
    ConsoleEntry *__cdecl add_text_function(const char *name, int (__stdcall *function)(ConsoleValue), ...);

    // Set while it's made, each giving itself: the limits, the bits (its
    // values 0 and 1), what stands for a missing argument
    ConsoleEntry *limits(ConsoleLimit lowest, ConsoleLimit highest);
    ConsoleEntry *FUN_006f1430(ConsoleLimit bits);
    ConsoleEntry *FUN_006f1460(ConsoleLimit value);

    void destruct_called();             // the destructor, out of line (src/setup.cpp)

    int add();                          // a copy added to the console's; 0 if the name is taken

    ConsoleEntry *assign(const ConsoleEntry *other);            // the assignment
    ConsoleEntry *construct_called();   // the constructor: no name

    int run(const char *text); // run or set with the argument in the text, and shown
    // The argument read from the text; given: whether there was one. 0,
    // with a message, if it's no such argument.
    int read_argument(const char *text, ConsoleValue *argument, int *given);
    // Its result (or the variable) shown, and the argument; 0 with nowhere to write
    int tell_result(const ConsoleValue *result, const ConsoleValue *argument);
    void tell_use();                    // its kinds, name, limits and help shown

    __forceinline void construct()
    {
        name.buffer = 0;
        name.init();
        help.buffer = 0;
        help.init();
    }
    __forceinline void destruct()
    {
        help.release();
        help.buffer = 0;
        name.release();
        name.buffer = 0;
    }
    __forceinline void copy(const ConsoleEntry *other)
    {
        name.ref(&other->name);
        help.ref(&other->help);
        entry_flags = other->entry_flags;
        lowest = other->lowest;
        highest = other->highest;
        default_argument = other->default_argument;
        changed_bits = other->changed_bits;
        target = other->target;
        target_object = other->target_object;
    }

    ByteText name;
    ByteText help;                      // shown after its description
    int entry_flags;                    // the argument's kind, the result's << 4, and COMMAND_*
    ConsoleValue lowest;                // the argument's limits
    ConsoleValue highest;
    ConsoleValue default_argument;      // for a missing argument
    int changed_bits;                   // the bits COMMAND_BIT changes
    ConsoleTarget target;               // what it runs or sets
    void *target_object;                // the object, 0 for none
};

// A command that is only made to be added: a temporary, which one of the
// constructors fills in
struct Command : public ConsoleEntry {
    __forceinline ~Command() { destruct(); }
};

// A line waiting for its time (0x1c bytes; made inline, Console::run_later)
class WaitingLine : public CountedObject {
public:
    static const Vftable vftable;

    WaitingLine *own_deleting_destructor(unsigned flags);  // the deleting destructor (slot 3)

    unsigned due_time;                  // when it's run, by Console::current_time
    int period;                         // the time until it's run again, 0 for never
    int times_left;                     // how many times more, 0 for ever
    ByteText line;                      // what's run
};

// The waiting lines (0x18 bytes), sorted: the shape of the arrays in
// src/array.h, with what decides an element's place
class WaitingLineArray {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int write(int a);
    virtual WaitingLineArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // The size (shared with src/array.h's ObjectArray)
    void set_size(int size, int grow, int release);

    // Elements first to first + count let go of and the rest moved down
    // (MFC's RemoveAt)
    __forceinline void remove_at(int index, int count)
    {
        int move = this->count - (index + count);
        let_go(&elements[index], count);
        if (move)
            memcpy(&elements[index], &elements[index + count], move * sizeof *elements);
        this->count -= count;
    }

    // MFC's InsertAt, with a count of 1
    __forceinline void insert_at(int index, WaitingLine *item, int count)
    {
        if (index >= this->count) {
            set_size(index + count, -1, 1);
        } else {
            int size = this->count;
            set_size(size + count, -1, 1);
            let_go(&elements[size], count);
            move_bytes(&elements[index + count], &elements[index], (size - index) * sizeof *elements);
            construct_elements((Reference *)&elements[index], count);
        }
        for (; count; count--) {
            WaitingLine **slot = &elements[index++];
            WaitingLine *old = *slot;
            *slot = item;
            if (item)
                item->references++;
            ::release(old);
        }
    }

    // The item put after the last it goes after
    __forceinline void add_sorted(WaitingLine *item)
    {
        int from = 0, to = count;
        while (from < to) {
            int middle = (to + from) / 2;
            if (comes_after(&elements[middle], item))
                from = middle + 1;
            else
                to = middle;
        }
        insert_at(from, item, 1);
    }

    // An element as its constructor leaves it
    struct Reference {
        Reference() : object(0) {}
        WaitingLine *object;
    };

    static __forceinline void let_go(WaitingLine **elements, int count)
    {
        for (; count; count--, elements++)
            ::let_go(*elements);
    }

    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (elements) {
            let_go(elements, count);
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }

    WaitingLine **elements;             // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
    // Whether the item goes after the element
    int (__stdcall *comes_after)(WaitingLine *const *element, const WaitingLine *item);
};

// The vtable a WaitingLineArray has while it lives (the constructor's), the
// same four slots
class LivingLineArray {
public:
    static const Vftable vftable;
};

// The console (0x38 bytes): the array of its commands (the shape of
// NumberArray, whose SetSize it uses), then the rest
class Console {
public:
    virtual unsigned class_bits();
    virtual int read(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Console *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Console *construct();               // the constructor
    void destruct_called();             // the destructor
    // Where it writes, and a line to run first (or 0); 0 without the first
    int start(void (__stdcall *write)(const WCHAR *text), const char *line);
    // A line run: a command with its argument, "@" and a file of lines, or
    // "[+[+]]time[,period[,count]]:" and a line to run then
    int run_line(const char *line);
    // A line to run at a time (from: 0 as given, 1 from now, 2 from the
    // last one's), again after each period, count times
    int run_later(unsigned time, int period, int count, int from, const char *line);
    // The time (one more, if less than 0) and the lines due run; whether
    // any was
    int run_due_lines(int time);
    int add_entry(ConsoleEntry *command);       // added, unless the name is taken
    int find_entry(const char *name); // the name's place, or -1

    // A text written, formatted (__cdecl: a member with ...); 0 with nowhere to write
    int __cdecl write(const char *format, ...);

    void set_size(int size, int grow, int release);         // the size (src/array.h's NumberArray)

    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (elements) {
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }

    // find_entry inline
    __forceinline int find(const char *name)
    {
        int i;
        for (i = count - 1; i >= 0; i--) {
            ConsoleEntry *command = elements[i];
            if (_stricmp(command->name.buffer->text, name) == 0)
                break;
        }
        return i;
    }

    // add_entry inline, where SetSize isn't
    __forceinline int add(ConsoleEntry *command)
    {
        for (int i = count - 1; i >= 0; i--) {
            const char *name = command->name.buffer->text;
            ConsoleEntry *other = elements[i];
            if (_stricmp(other->name.buffer->text, name) == 0)
                return 0;
        }
        int index = count;
        if (index >= count)
            set_size(index + 1, -1, 1);
        elements[index] = command;
        return 1;
    }

    typedef ConsoleEntry *Element;
    ConsoleEntry **elements;            // the commands
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
    WaitingLineArray waiting_lines;     // by their time
    unsigned current_time;              // what run_due_lines was called with last
    unsigned last_time;                 // the time of the last line made to wait
    void (__stdcall *write_function)(const WCHAR *text);  // where it writes
};

extern "C" Console g_console;

// The console's commands about itself: the commands a pattern fits (all,
// without one) shown, the waiting lines of the times shown, or dropped
extern "C" void __stdcall show_commands_command(const char *pattern);
extern "C" int __stdcall show_waiting_lines_command(const char *times);
extern "C" int __stdcall drop_waiting_lines_command(const char *times);

// 0 if a text fits a pattern of "?" and "*", case blind
extern "C" int __stdcall differs_from_pattern(const char *pattern, const char *text);

// Up to count numbers with commas between them read into numbers; where it
// stopped (at the 0, if the text is only that)
extern "C" const char *__stdcall read_numbers_called(const char *text, int count, int *numbers);

#endif
