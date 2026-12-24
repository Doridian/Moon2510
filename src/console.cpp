// The console (src/console.h): commands and variables by name, run from a
// line of text, a file of lines, or a line waiting for its time.
#include <windows.h>
#include <ctype.h>
#include <limits.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include "console.h"
#include "array.h"
#include "stream.h"


// The console's messages and formats, each a pointer to its text
extern "C" const char *DAT_00756948;    // a key of the language table: no such command
extern "C" const char *DAT_0075694c;    // an argument is missing
extern "C" const char *DAT_00756950;    // the argument is wrong
extern "C" const char *DAT_00756954;    // it's outside the limits
extern "C" const char *DAT_00756958;    // the format a variable is shown with
extern "C" const char *DAT_0075695c;    // and a function's result
extern "C" const char *DAT_00756960;    // the format a variable is described with
extern "C" const char *DAT_00756964;    // and a function
extern "C" const char *DAT_00756968;    // the head above several descriptions
extern "C" const char *DAT_0075696c;    // a file of lines can't be opened
extern "C" const char *DAT_00756970;    // it was read
extern "C" const char *DAT_00756974;    // a line's time is past
extern "C" const char *DAT_00756978[KIND_TEXT + 1];     // the kinds' names
extern "C" const char *DAT_0075698c[KIND_TEXT + 1];     // and formats

// Pieces of the description's format
extern "C" const char DAT_00754e48[];
extern "C" const char DAT_00756b10[];
extern "C" const char DAT_00756b14[];
extern "C" const char DAT_00756b18[];
extern "C" const char DAT_00756b1c[];
extern "C" const char DAT_00756b20[];
extern "C" const char DAT_00756b28[];   // the format a waiting line is shown with
extern "C" const WCHAR DAT_00745ccc[];   // what ends a message

// --- making a command -------------------------------------------------------

inline Type_00a66d44::Type_00a66d44()
{
    field_0[KIND_NONE - 1][0].field_0 = 0;
    field_0[KIND_NONE - 1][1].field_0 = 0;
    field_0[KIND_INT - 1][0].field_0 = INT_MIN;
    field_0[KIND_INT - 1][1].field_0 = INT_MAX;
    field_0[KIND_UNSIGNED - 1][0].field_0_unsigned = 0;
    field_0[KIND_UNSIGNED - 1][1].field_0_unsigned = UINT_MAX;
    field_0[KIND_FLOAT - 1][0].field_0_float = -FLT_MAX;
    field_0[KIND_FLOAT - 1][1].field_0_float = FLT_MAX;
    field_0[KIND_TEXT - 1][0].field_0_text = DAT_00759e7c;
    field_0[KIND_TEXT - 1][1].field_0_text = DAT_00759e7c;
}

static inline Type_006f1910 *limits(int kind)
{
    static Type_00a66d44 all;
    return all.field_0[kind - 1];
}

// The functions as they're kept: 0x6f1650 calls each with an argument
typedef void (__stdcall *KEPT_run)(Type_006f1910 argument);
typedef int (__stdcall *KEPT_run_int)(Type_006f1910 argument);

// The rest of a constructor once the name is formatted: the kinds, the
// limits of the argument's, where it goes
#define SET_COMMAND(kind, bits, where, target)      \
    field_0.assign(name_buffer);                    \
    field_4.assign(DAT_00759e7c);                   \
    const Type_006f1910 *limit = limits(kind);      \
    field_c = limit[0];                             \
    field_10 = limit[1];                            \
    field_8 = bits;                                 \
    field_1c.where = target;

#define SET_VARIABLE(kind)                          \
    char name_buffer[0x104];                        \
    va_list arguments;                              \
    construct();                                    \
    va_start(arguments, variable);                  \
    if (_vsnprintf(name_buffer, sizeof name_buffer, name, arguments) > 0) { \
        field_0.assign(name_buffer);                \
        field_4.assign(DAT_00759e7c);               \
        field_8 |= COMMAND_NO_ARGUMENT;             \
        const Type_006f1910 *limit = limits(kind);  \
        field_c = limit[0];                         \
        field_10 = limit[1];                        \
        field_8 = kind;                             \
        field_1c.variable = (Type_006f1910 *)&variable; \
    }                                               \
    return this;

#define SET_FUNCTION(kind, bits, where)             \
    char name_buffer[0x104];                        \
    va_list arguments;                              \
    construct();                                    \
    field_20 = 0;                                   \
    va_start(arguments, function);                  \
    if (_vsnprintf(name_buffer, sizeof name_buffer, name, arguments) > 0) { \
        SET_COMMAND(kind, (bits) | COMMAND_FUNCTION | kind, where, \
                    (KEPT_##where)function)         \
    }                                               \
    return this;

Type_006f0090 *__cdecl Type_006f0090::FUN_006f0090(const char *name, int &variable, ...)
{
    SET_VARIABLE(KIND_INT)
}

Type_006f0090 *__cdecl Type_006f0090::FUN_006f0260(const char *name, unsigned &variable, ...)
{
    SET_VARIABLE(KIND_UNSIGNED)
}

Type_006f0090 *__cdecl Type_006f0090::FUN_006f0430(const char *name, float &variable, ...)
{
    SET_VARIABLE(KIND_FLOAT)
}

Type_006f0090 *__cdecl Type_006f0090::FUN_006f0600(const char *name, void (__stdcall *function)(), ...)
{
    SET_FUNCTION(KIND_NONE, KIND_NONE << 4, run)
}

Type_006f0090 *__cdecl Type_006f0090::FUN_006f07c0(const char *name, void (__stdcall *function)(int), ...)
{
    SET_FUNCTION(KIND_INT, KIND_NONE << 4, run)
}

Type_006f0090 *__cdecl Type_006f0090::FUN_006f0980(const char *name, void (__stdcall *function)(unsigned), ...)
{
    SET_FUNCTION(KIND_UNSIGNED, KIND_NONE << 4, run)
}

Type_006f0090 *__cdecl Type_006f0090::FUN_006f0b40(const char *name, void (__stdcall *function)(const char *), ...)
{
    SET_FUNCTION(KIND_TEXT, KIND_NONE << 4, run)
}

Type_006f0090 *__cdecl Type_006f0090::FUN_006f0d00(const char *name, int (__stdcall *function)(), ...)
{
    SET_FUNCTION(KIND_NONE, KIND_INT << 4, run_int)
}

Type_006f0090 *__cdecl Type_006f0090::FUN_006f0ec0(const char *name, int (__stdcall *function)(int), ...)
{
    SET_FUNCTION(KIND_INT, KIND_INT << 4, run_int)
}

Type_006f0090 *__cdecl Type_006f0090::FUN_006f1080(const char *name, int (__stdcall *function)(const char *), ...)
{
    SET_FUNCTION(KIND_TEXT, KIND_INT << 4, run_int)
}

Type_006f0090 *__cdecl Type_006f0090::FUN_006f1240(const char *name, int (__stdcall *function)(Type_006f1910), ...)
{
    char name_buffer[0x104];
    va_list arguments;
    construct();
    va_start(arguments, function);
#ifdef PORT
    va_list first;
    va_copy(first, arguments);
    field_20 = va_arg(first, void *);
    va_end(first);
#else
    field_20 = *(void **)arguments;
#endif
    if (_vsnprintf(name_buffer, sizeof name_buffer, name, arguments) > 0) {
        SET_COMMAND(KIND_TEXT, KIND_INT << 4 | COMMAND_FUNCTION | KIND_TEXT, run_int, function)
    }
    return this;
}

Type_006f0090 *Type_006f0090::FUN_006f1410(Type_006f0080 lowest, Type_006f0080 highest)
{
    field_c = lowest.field_0;
    field_10 = highest.field_0;
    return this;
}

Type_006f0090 *Type_006f0090::FUN_006f1430(Type_006f0080 bits)
{
    field_c.field_0 = 0;
    field_10.field_0 = 1;
    field_8 |= COMMAND_BIT;
    field_18 = bits.field_0.field_0;
    return this;
}

Type_006f0090 *Type_006f0090::FUN_006f1460(Type_006f0080 value)
{
    field_14 = value.field_0;
    field_8 |= COMMAND_DEFAULT;
    return this;
}

Type_006f0080::Type_006f0080(int value)
{
    field_0.field_0 = value;
}
#ifdef PORT                             // (the original has one for both)
Type_006f0080::Type_006f0080(float value)
{
    field_0.field_0_float = value;
}
#endif

int Type_006f0090::FUN_006f1480()
{
    if (DAT_00759fe0.find(field_0.field_0->field_c) >= 0)
        return 0;
    Type_006f0090 *block = (Type_006f0090 *)FUN_006f32e0(sizeof(Type_006f0090));
    Type_006f0090 *command;
    if (block) {
        block->construct();
        command = block;
    } else {
        command = 0;
    }
    command->copy(this);
    return DAT_00759fe0.add(command);
}

Type_006f0090 *Type_006f0090::FUN_006f15d0(const Type_006f0090 *other)
{
    copy(other);
    return this;
}

Type_006f0090 *Type_006f0090::FUN_006f2800()
{
    construct();
    return this;
}

// --- running one ------------------------------------------------------------

int Type_006f0090::FUN_006f1650(const char *text)
{
    Type_006f1910 argument, result;
    int given;
    if (!FUN_006f1790(text, &argument, &given))
        return 0;
    if (!(field_8 & COMMAND_FUNCTION)) {
        if (field_8 & COMMAND_BIT) {
            if (given) {
                Type_006f1910 *variable = field_1c.variable;
                variable->field_0 = argument.field_0 ? field_18 | variable->field_0
                                                     : ~field_18 & variable->field_0;
            }
            result.field_0 = (field_1c.variable->field_0 & field_18) != 0;
        } else {
            if (given)
                field_1c.variable->field_0 = argument.field_0;
            result.field_0 = field_1c.variable->field_0;
        }
    } else if (!field_20) {
        switch (field_8 >> 4 & 0xf) {
        case KIND_NONE:
            field_1c.run(argument);
            break;
        case KIND_INT:
            result.field_0 = field_1c.run_int(argument);
            break;
        case KIND_UNSIGNED:
            result.field_0 = field_1c.run_int(argument);
            break;
        case KIND_FLOAT:
            result.field_0_float = field_1c.run_float(argument);
            break;
        case KIND_TEXT:
            result.field_0 = field_1c.run_int(argument);
            break;
        }
    } else {
        switch (field_8 >> 4 & 0xf) {
        case KIND_NONE:
            field_1c.run(argument);     // the original leaves out the object here
            break;
        case KIND_INT:
            result.field_0 = field_1c.run_object_int(field_20, argument);
            break;
        case KIND_UNSIGNED:
            result.field_0 = field_1c.run_object_int(field_20, argument);
            break;
        case KIND_FLOAT:
            result.field_0_float = field_1c.run_object_float(field_20, argument);
            break;
        case KIND_TEXT:
            result.field_0 = field_1c.run_object_int(field_20, argument);
            break;
        }
    }
    return FUN_006f1910(&result, &argument);
}

int Type_006f0090::FUN_006f1790(const char *text, Type_006f1910 *argument, int *given)
{
    *given = 1;
    if (!*text) {
        if ((field_8 & 0xf) == KIND_NONE)
            return 1;
        if (field_8 & COMMAND_DEFAULT) {
            *argument = field_14;
            return 1;
        }
        if (field_8 & COMMAND_FUNCTION) {
            DAT_00759fe0.FUN_006f27b0(DAT_0075694c);
            return 0;
        }
        *given = 0;
        return 1;
    }
    if (field_8 & COMMAND_NO_ARGUMENT) {
        DAT_00759fe0.FUN_006f27b0(DAT_00756950);
        return 0;
    }
    char *end;
    switch (field_8 & 0xf) {
    case KIND_INT: {
        int value = strtol(text, &end, 0);
        if (*end) {
            DAT_00759fe0.FUN_006f27b0(DAT_00756950);
            return 0;
        }
        if (value < field_c.field_0 || value > field_10.field_0) {
            DAT_00759fe0.FUN_006f27b0(DAT_00756954);
            return 0;
        }
        argument->field_0 = value;
        break;
    }
    case KIND_UNSIGNED: {
        unsigned value = strtoul(text, &end, 0);
        if (*end) {
            DAT_00759fe0.FUN_006f27b0(DAT_00756950);
            return 0;
        }
        if (value < field_c.field_0_unsigned || value > field_10.field_0_unsigned) {
            DAT_00759fe0.FUN_006f27b0(DAT_00756954);
            return 0;
        }
        argument->field_0_unsigned = value;
        break;
    }
    case KIND_FLOAT: {
        double value = strtod(text, &end);
        if (*end) {
            DAT_00759fe0.FUN_006f27b0(DAT_00756950);
            return 0;
        }
        if (value < field_c.field_0_float || value > field_10.field_0_float) {
            DAT_00759fe0.FUN_006f27b0(DAT_00756954);
            return 0;
        }
        argument->field_0_float = (float)value;
        break;
    }
    case KIND_TEXT:
        argument->field_0_text = text;
        break;
    }
    return 1;
}

int Type_006f0090::FUN_006f1910(const Type_006f1910 *result, const Type_006f1910 *argument)
{
    char format[0x104];
    int function = field_8 & COMMAND_FUNCTION;
    int argument_kind, result_kind;
    if (!function) {
        argument_kind = KIND_NONE;
        result_kind = field_8 & 0xf;
    } else if (field_8 & COMMAND_NO_ARGUMENT) {
        argument_kind = KIND_NONE;
        result_kind = field_8 >> 4 & 0xf;
    } else {
        argument_kind = field_8 & 0xf;
        result_kind = field_8 >> 4 & 0xf;
    }
    _snprintf(format, sizeof format, function ? DAT_0075695c : DAT_00756958,
              field_0.field_0->field_c, DAT_0075698c[argument_kind], DAT_0075698c[result_kind]);
#ifdef PORT                             // (a text's address is no int at 64 bits; no command gives a float for one)
    if (argument_kind == KIND_TEXT)
        return DAT_00759fe0.FUN_006f27b0(format, argument->field_0_text, result->field_0);
#endif
    if (argument_kind == KIND_FLOAT) {
        if (result_kind == KIND_FLOAT)
            return DAT_00759fe0.FUN_006f27b0(format, argument->field_0_float, result->field_0_float);
        else
            return DAT_00759fe0.FUN_006f27b0(format, argument->field_0_float, result->field_0);
    } else {
        if (result_kind == KIND_FLOAT)
            return DAT_00759fe0.FUN_006f27b0(format, argument->field_0, result->field_0_float);
        else
            return DAT_00759fe0.FUN_006f27b0(format, argument->field_0, result->field_0);
    }
}

void Type_006f0090::FUN_006f1a60()
{
    char format[0x104];
    int function = field_8 & COMMAND_FUNCTION;
    int argument_kind, result_kind;
    if (!function) {
        argument_kind = field_8 & 0xf;
        result_kind = argument_kind;
    } else {
        if (field_8 & COMMAND_NO_ARGUMENT)
            argument_kind = KIND_NONE;
        else
            argument_kind = field_8 & 0xf;
        result_kind = field_8 >> 4 & 0xf;
    }
    int has_default = field_8 & COMMAND_DEFAULT && !(field_8 & COMMAND_NO_ARGUMENT);
    // A limit of the kind's own isn't shown
    const Type_006f1910 *limit = limits(argument_kind);
    int lowest_kind = limit[0].field_0 != field_c.field_0 ? argument_kind : KIND_NONE;
    int highest_kind = limit[1].field_0 != field_10.field_0 ? argument_kind : KIND_NONE;
    int limited = !(lowest_kind == KIND_NONE && highest_kind == KIND_NONE);
    _snprintf(format, sizeof format, function ? DAT_00756964 : DAT_00756960,
              DAT_00756978[result_kind], field_0.field_0->field_c, DAT_00756978[argument_kind],
              has_default ? DAT_00756b10 : DAT_00759e7c,
              has_default ? DAT_0075698c[argument_kind] : DAT_0075698c[KIND_NONE],
              limited ? DAT_00756b14 : DAT_00759e7c, DAT_0075698c[lowest_kind],
              limited ? DAT_00756b18 : DAT_00759e7c, DAT_0075698c[highest_kind],
              limited ? DAT_00756b1c : DAT_00759e7c,
              field_4.is_empty() ? DAT_00754e48 : DAT_00756b20);
    if (argument_kind == KIND_FLOAT) {
        if (has_default) {
            if (limited)
                DAT_00759fe0.FUN_006f27b0(format, field_14.field_0_float, field_c.field_0_float,
                                          field_10.field_0_float, field_4.field_0->field_c);
            else
                DAT_00759fe0.FUN_006f27b0(format, field_14.field_0_float, DAT_00759e7c, DAT_00759e7c,
                                          field_4.field_0->field_c);
        } else {
            if (limited)
                DAT_00759fe0.FUN_006f27b0(format, DAT_00759e7c, field_c.field_0_float,
                                          field_10.field_0_float, field_4.field_0->field_c);
            else
                DAT_00759fe0.FUN_006f27b0(format, DAT_00759e7c, DAT_00759e7c, DAT_00759e7c,
                                          field_4.field_0->field_c);
        }
    } else {
        DAT_00759fe0.FUN_006f27b0(format, field_14.field_0, field_c.field_0, field_10.field_0,
                                  field_4.field_0->field_c);
    }
}

// --- the console ------------------------------------------------------------

// Whether the item goes after the element: its time isn't earlier
extern "C" int __stdcall FUN_006f2790(Class_0073d044 *const *element, const Class_0073d044 *item)
{
    return (*element)->field_c <= item->field_c;
}

Class_0073d024 *Class_0073d024::FUN_006f1d70()
{
    set_vftable(this, &vftable);
    field_4 = 0;
    field_8 = field_c = field_10 = 0;
    field_14.field_4 = 0;
    field_14.field_8 = field_14.field_c = field_14.field_10 = 0;
    field_14.field_14 = FUN_006f2790;
    set_vftable(&field_14, &Class_0073d014::vftable);
    field_34 = 0;
    field_30 = 0;
    field_2c = 0;
    return this;
}

void Class_0073d024::FUN_006f1db0()
{
    for (int i = 0; i < field_8; i++) {
        Type_006f0090 *command = field_4[i];
        if (command) {
            command->destruct();
            FUN_0071e2bc(command);
        }
    }
    FUN_006c5cd0(0, -1, 1);
    field_14.FUN_0056cee0(0, -1, 1);
    field_34 = 0;

    field_14.destruct();
    destruct();
}

int Class_0073d024::FUN_006f1ed0(void (__stdcall *write)(const WCHAR *text), const char *line)
{
    if (!write)
        return 0;
    field_34 = write;
    if (line)
        FUN_006f1f00(line);
    return 1;
}

// Whether a line can have the character after a command's name
static __forceinline int ends_name(char c)
{
    // The original compares with a constant of two characters here, a slash
    // and a t: never true
    return c == ' ' || c == '/t' || c == '\n' || c == '(' || c == '=' || c == '\0';
}

int Class_0073d024::FUN_006f1f00(const char *line)
{
    char text[0x104];
    int times[3];
    times[0] = -1;
    times[1] = 0;
    times[2] = 0;
    int inside = 0;                     // whether a "(" or "=" was taken off
    int at = 0;
    while (line[at] == ' ' || line[at] == '\t')
        at++;
    const char *start = line + at;
    if (!*start)
        return 1;
    strcpy(text, start);

    if (text[0] == '@') {
        Class_0073d0b4 file;
        file.FUN_006f5730(text + 1, 0x51);
        if (!file.good()) {
            FUN_006f27b0(DAT_0075696c, text + 1);
            file.FUN_006f5910();
            return 0;
        }
        while (file.FUN_006f4200(text, sizeof text, '\n')->good())
            FUN_006f1f00(text);
        if (!(file.field_8 & 1)) {
            file.FUN_006f5910();
            return 0;
        }
        FUN_006f27b0(DAT_00756970, start + 1);
        file.FUN_006f5910();
        return 1;
    }

    if (text[0] >= '0' && text[0] <= '9' || text[0] == '+') {
        int from = 0;
        if (text[0] == '+') {
            from = 1;
            if (text[1] == '+')
                from = 2;
        }
        char *colon = strchr(text + from, ':');
        if (colon) {
            *colon = 0;
            if (*FUN_006f2da0(text + from, 3, times))
                return 0;
            if (times[0] < 0 || times[1] < 0 || times[2] < 0)
                return 0;
            return FUN_006f2320(times[0], times[1], times[2], from, colon + 1);
        }
    }

    int length;
    int i;
    for (i = field_8 - 1; i >= 0; i--) {
        Type_006fe590::Buffer *name = field_4[i]->field_0.field_0;
        length = name->field_8;
        if (_memicmp(name->field_c, text, length) == 0 && ends_name(text[length]))
            break;
    }
    if (i < 0) {
        LSType_00715ff0 message;
        message.init();
        look_up_text(&message, DAT_00756948);
        message.append(DAT_00745ccc);
        field_34(message.field_0->field_c);
        message.release();
        return 0;
    }
    for (;; length = 0, inside = 1) {
        // The spaces at both ends taken off, then one "(...)" of a
        // function or "=" of a variable
        while (text[length] == ' ' || text[length] == '\t')
            ++length;
        FUN_0071eb10(text, text + length, strlen(text + length) + 1);
        int last = strlen(text);
        do {
            last--;
        } while (text[last] == ' ' || text[last] == '\t');
        text[last + 1] = 0;
        if (text[0] == '(' && text[last] == ')' && !inside && field_4[i]->field_8 & COMMAND_FUNCTION) {
            FUN_0071eb10(text, text + 1, last);
            text[last - 1] = 0;
        } else if (text[0] == '=' && !(field_4[i]->field_8 & COMMAND_FUNCTION) && !inside) {
            FUN_0071eb10(text, text + 1, last);
            text[last] = 0;
        } else {
            break;
        }
    }
    return field_4[i]->FUN_006f1650(text);
}

int Class_0073d024::FUN_006f2320(unsigned time, int period, int count, int from, const char *line)
{
    if (from == 1)
        time += field_2c;
    else if (from == 2)
        time += field_30;
    if (time < field_2c) {
        FUN_006f27b0(DAT_00756974);
        return 0;
    }
    Class_0073d044 *block = (Class_0073d044 *)FUN_006f32e0(sizeof(Class_0073d044));
    Class_0073d044 *item;
    if (block) {
        block->FUN_006ffbe0();
        block->field_18.field_0 = 0;
        block->field_18.init();
        set_vftable(block, &Class_0073d044::vftable);
        item = block;
    } else {
        item = 0;
    }
    field_30 = time;
    item->field_c = time;
    item->field_10 = period;
    item->field_14 = count;
    item->field_18.assign(line);
    field_14.add_sorted(item);
    item->give_up();
    return 1;
}

int Class_0073d024::FUN_006f2600(int time)
{
    Class_0073d044 *line = 0;
    if (time < 0)
        time = field_2c + 1;
    field_2c = time;
    for (int i = 0; i < field_14.field_8; i++) {
        Class_0073d044 *next = field_14.field_4[i];
        if (next->field_c == field_2c) {
            Class_0073d044 *old = line;
            line = next;
            if (line)
                line->field_8++;
            release(old);
            if (next->field_10 && next->field_14 != 1)
                FUN_006f2320(next->field_10 + field_2c, next->field_10,
                             next->field_14 ? next->field_14 - 1 : 0, 0, next->field_18.field_0->field_c);
            FUN_006f1f00(next->field_18.field_0->field_c);
        } else if (next->field_c > field_2c) {
            break;
        }
    }
    int count;
    for (count = 0; count < field_14.field_8; count++)
        if (field_14.field_4[count]->field_c > field_2c)
            break;
    field_14.remove_at(0, count);
    int any = count != 0;
    release(line);
    return any;
}

int __cdecl Class_0073d024::FUN_006f27b0(const char *format, ...)
{
    if (!field_34)
        return 0;
    char text[0x104];
    va_list arguments;
    va_start(arguments, format);
    _vsnprintf(text, sizeof text - 1, format, arguments);
    Type_006fe590 bytes;
    bytes.make(text);
    LSType_00715ff0 wide;
    bytes.LS_00717dd0(&wide);
    {
        LSType_00715ff0 held;
        held.copy(&wide);
        field_34(held.field_0->field_c);
        held.release();
    }
    wide.destroy();
    bytes.release();
    return 1;
}

int Class_0073d024::FUN_006f2830(Type_006f0090 *command)
{
    for (int i = field_8 - 1; i >= 0; i--) {
        const char *name = command->field_0.field_0->field_c;
        Type_006f0090 *other = field_4[i];
        if (_stricmp(other->field_0.field_0->field_c, name) == 0)
            return 0;
    }
    int index = field_8;
    array_set_size(this, index + 1);
    field_4[index] = command;
    return 1;
}

int Class_0073d024::FUN_006f29a0(const char *name)
{
    return find(name);
}

Class_0073d044 *Class_0073d044::FUN_006f25b0(unsigned flags)
{
    field_18.release();
    field_18.field_0 = 0;
    FUN_0054f920();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073d034 *Class_0073d034::FUN_006f2e60(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073d024 *Class_0073d024::FUN_006f2ef0(unsigned flags)
{
    destruct();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- its own commands -------------------------------------------------------

extern "C" void __stdcall FUN_006f29e0(const char *pattern)
{
    int i;
    if (pattern && *pattern) {
        int count = 0;
        for (i = 0; i < DAT_00759fe0.field_8; i++)
            if (FUN_006f2ab0(pattern, DAT_00759fe0.field_4[i]->field_0.field_0->field_c) == 0)
                count++;
        if (count > 1)
            DAT_00759fe0.FUN_006f27b0(DAT_00756968);
        for (i = 0; i < DAT_00759fe0.field_8; i++)
            if (FUN_006f2ab0(pattern, DAT_00759fe0.field_4[i]->field_0.field_0->field_c) == 0)
                DAT_00759fe0.field_4[i]->FUN_006f1a60();
    } else {
        for (i = 0; i < DAT_00759fe0.field_8; i++)
            DAT_00759fe0.field_4[i]->FUN_006f1a60();
    }
}

extern "C" int __stdcall FUN_006f2ab0(const char *pattern, const char *text)
{
    int at = 0, start = 0;              // where they've been compared up to
    for (;;) {
        const char *rest = pattern + start;
        const char *found = strchr(rest, '?');
        int wild;
        if (!found)
            wild = -1;
        else
            wild = found - pattern;
        found = strchr(rest, '*');
        if (found) {
            int star = found - pattern;
            if (star < wild || wild == -1)
                wild = star;
        }
        if (wild == -1)
            return _stricmp(pattern + start, text + at);
        if (_strnicmp(rest, text + at, wild - start) != 0)
            return -1;
        at += wild - start;
        if (pattern[wild] == '?' && text[at]) {
            start = wild + 1;
            at++;
            continue;
        }

        // A "*": the rest of the pattern tried from each place its first
        // character, in either case, is at
        pattern = &pattern[wild + 1];
        if (*pattern) {
            for (;;) {
                int next = -1;
                const char *rest = text + at;
                const char *found = strchr(rest, *pattern);
                if (found)
                    next = found - text;
                if (isalpha(*pattern)) {
                    found = strchr(rest, *pattern ^ 0x20);
                    if (found) {
                        int other = found - text;
                        if (other < next || next == -1)
                            next = other;
                    }
                }
                if (next == -1)
                    return -1;
                if (FUN_006f2ab0(pattern, text + next) == 0)
                    break;
                at = next + 1;
            }
        }
        return 0;
    }
}

extern "C" int __stdcall FUN_006f2c00(const char *times)
{
    int range[2];
    range[0] = 0;
    range[1] = INT_MAX;
    if (*FUN_006f2da0(times, 2, range) || range[0] < 0 || range[1] < range[0])
        return 0;
    for (int i = 0; i < DAT_00759fe0.field_14.field_8; i++) {
        Class_0073d044 *line = DAT_00759fe0.field_14.field_4[i];
        if (line->field_c >= (unsigned)range[0] && line->field_c <= (unsigned)range[1])
            DAT_00759fe0.FUN_006f27b0(DAT_00756b28, line->field_c, line->field_10, line->field_14,
                                      line->field_18.field_0->field_c);
    }
    return 1;
}

extern "C" int __stdcall FUN_006f2ca0(const char *times)
{
    int range[2];
    range[0] = 0;
    range[1] = INT_MAX;
    if (*FUN_006f2da0(times, 2, range) || range[0] < 0 || range[1] < range[0])
        return 0;
    for (int i = DAT_00759fe0.field_14.field_8 - 1; i >= 0; i--) {
        if (DAT_00759fe0.field_14.field_4[i]->field_c >= (unsigned)range[0]
            && DAT_00759fe0.field_14.field_4[i]->field_c <= (unsigned)range[1])
            DAT_00759fe0.field_14.remove_at(i, 1);
    }
    return 1;
}

extern "C" const char *__stdcall FUN_006f2da0(const char *text, int count, int *numbers)
{
    int i = 0, at = 0;
    for (; i != count; i++) {
        const char *start = text + at;
        if (!*start || (*start < '0' || *start > '9') && *start != ',')
            break;
        if (*start != ',') {
            char *end;
            int number = strtol(start, &end, 0);
            at = end - text;
            if (text[at] && text[at] != ' ' && text[at] != '\t' && text[at] != ',')
                return start;
            while (text[at] == ' ' || text[at] == '\t')
                at++;
            numbers[i] = number;
        }
        if (text[at++] != ',')
            return text + at - 1;
        while (text[at] == ' ' || text[at] == '\t')
            at++;
    }
    return text + at;
}

// --- the console's own commands ------------------------------------------------------

extern "C" const char DAT_00756b00[];   // their names
extern "C" const char DAT_00756af0[];
extern "C" const char DAT_00756ae0[];
extern "C" int DAT_00a66d70;            // whether they were all added

// One made to be added, "" standing for a missing argument
static __forceinline int add_own(Type_006f0090 *command)
{
    command->field_14.field_0_text = DAT_00759e7c;
    command->field_8 |= COMMAND_DEFAULT;
    if (DAT_00759fe0.FUN_006f29a0(command->field_0.field_0->field_c) >= 0)
        return 0;
    Type_006f0090 *copy = (Type_006f0090 *)FUN_006f32e0(sizeof(Type_006f0090));
    if (copy)
        copy = copy->FUN_006f2800();
    copy->FUN_006f15d0(command);
    return DAT_00759fe0.FUN_006f2830(copy);
}

// The help, the lines waiting and one of those deleted: a static's start
extern "C" void __stdcall FUN_006efe20()
{
    Type_006f0090 help;
    int added = add_own(help.FUN_006f0b40(DAT_00756b00, FUN_006f29e0));
    if (added) {
        Type_006f0090 list;
        added = add_own(list.FUN_006f1080(DAT_00756af0, FUN_006f2c00));
        list.destruct();
        if (added) {
            Type_006f0090 remove;
            added = add_own(remove.FUN_006f1080(DAT_00756ae0, FUN_006f2ca0));
            remove.destruct();
        }
    }
    DAT_00a66d70 = added != 0;
    help.FUN_004630c0();
}
