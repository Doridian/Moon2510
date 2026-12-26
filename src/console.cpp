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
extern "C" const char *g_unknown_command_key;  // a key of the language table: no such command
extern "C" const char *g_no_argument_text;  // an argument is missing
extern "C" const char *g_wrong_argument_text;  // the argument is wrong
extern "C" const char *g_outside_limits_text;  // it's outside the limits
extern "C" const char *g_variable_value_format;  // the format a variable is shown with
extern "C" const char *g_function_result_format;  // and a function's result
extern "C" const char *g_variable_use_format;  // the format a variable is described with
extern "C" const char *g_function_use_format;  // and a function
extern "C" const char *g_uses_heading_text;  // the head above several descriptions
extern "C" const char *g_no_command_file_text;  // a file of lines can't be opened
extern "C" const char *g_command_file_read_text;  // it was read
extern "C" const char *g_line_too_late_text;  // a line's time is past
extern "C" const char *g_console_kind_names[KIND_TEXT + 1];  // the kinds' names
extern "C" const char *g_variable_formats[KIND_TEXT + 1];  // and formats

// Pieces of a description: its last format, without a help text and with one, and
// what stands before a default, round the limits and between them
extern "C" const char g_string_format[];
extern "C" const char g_default_sign_text[];
extern "C" const char g_limits_start_text[];
extern "C" const char g_limits_comma_text[];
extern "C" const char g_limits_end_text[];
extern "C" const char g_help_format[];
extern "C" const char g_waiting_line_format[];  // the format a waiting line is shown with
extern "C" const WCHAR g_line_end[];     // what ends a message

// --- making a command -------------------------------------------------------

inline DefaultLimits::DefaultLimits()
{
    by_kind[KIND_NONE - 1][0].as_int = 0;
    by_kind[KIND_NONE - 1][1].as_int = 0;
    by_kind[KIND_INT - 1][0].as_int = INT_MIN;
    by_kind[KIND_INT - 1][1].as_int = INT_MAX;
    by_kind[KIND_UNSIGNED - 1][0].as_unsigned = 0;
    by_kind[KIND_UNSIGNED - 1][1].as_unsigned = UINT_MAX;
    by_kind[KIND_FLOAT - 1][0].as_float = -FLT_MAX;
    by_kind[KIND_FLOAT - 1][1].as_float = FLT_MAX;
    by_kind[KIND_TEXT - 1][0].as_text = g_empty_text;
    by_kind[KIND_TEXT - 1][1].as_text = g_empty_text;
}

static inline ConsoleValue *limits(int kind)
{
    static DefaultLimits all;
    return all.by_kind[kind - 1];
}

// The functions as they're kept: run calls each with an argument
typedef void (__stdcall *KEPT_run)(ConsoleValue argument);
typedef int (__stdcall *KEPT_run_int)(ConsoleValue argument);

// The rest of a constructor once the name is formatted: the kinds, the
// limits of the argument's, where it goes
#define SET_COMMAND(kind, bits, where, target_)     \
    this->name.assign(name_buffer);                 \
    help.assign(g_empty_text);                      \
    const ConsoleValue *limit = ::limits(kind);     \
    lowest = limit[0];                              \
    highest = limit[1];                             \
    entry_flags = bits;                             \
    target.where = target_;

#define SET_VARIABLE(kind)                          \
    char name_buffer[0x104];                        \
    va_list arguments;                              \
    construct();                                    \
    va_start(arguments, variable);                  \
    if (_vsnprintf(name_buffer, sizeof name_buffer, name, arguments) > 0) { \
        this->name.assign(name_buffer);             \
        help.assign(g_empty_text);                  \
        entry_flags |= COMMAND_NO_ARGUMENT;         \
        const ConsoleValue *limit = ::limits(kind);  \
        lowest = limit[0];                          \
        highest = limit[1];                         \
        entry_flags = kind;                         \
        target.variable = (ConsoleValue *)&variable;    \
    }                                               \
    return this;

#define SET_FUNCTION(kind, bits, where)             \
    char name_buffer[0x104];                        \
    va_list arguments;                              \
    construct();                                    \
    target_object = 0;                              \
    va_start(arguments, function);                  \
    if (_vsnprintf(name_buffer, sizeof name_buffer, name, arguments) > 0) { \
        SET_COMMAND(kind, (bits) | COMMAND_FUNCTION | kind, where, \
                    (KEPT_##where)function)         \
    }                                               \
    return this;

ConsoleEntry *__cdecl ConsoleEntry::add_int(const char *name, int &variable, ...)
{
    SET_VARIABLE(KIND_INT)
}

ConsoleEntry *__cdecl ConsoleEntry::set_variable(const char *name, unsigned &variable, ...)
{
    SET_VARIABLE(KIND_UNSIGNED)
}

ConsoleEntry *__cdecl ConsoleEntry::add_float(const char *name, float &variable, ...)
{
    SET_VARIABLE(KIND_FLOAT)
}

ConsoleEntry *__cdecl ConsoleEntry::set_function(const char *name, void (__stdcall *function)(), ...)
{
    SET_FUNCTION(KIND_NONE, KIND_NONE << 4, run)
}

ConsoleEntry *__cdecl ConsoleEntry::set_int_function(const char *name, void (__stdcall *function)(int), ...)
{
    SET_FUNCTION(KIND_INT, KIND_NONE << 4, run)
}

ConsoleEntry *__cdecl ConsoleEntry::set_unsigned_function(const char *name,
                                                          void (__stdcall *function)(unsigned), ...)
{
    SET_FUNCTION(KIND_UNSIGNED, KIND_NONE << 4, run)
}

ConsoleEntry *__cdecl ConsoleEntry::set_text_function(const char *name, void (__stdcall *function)(const char *), ...)
{
    SET_FUNCTION(KIND_TEXT, KIND_NONE << 4, run)
}

ConsoleEntry *__cdecl ConsoleEntry::add_int_function(const char *name, int (__stdcall *function)(), ...)
{
    SET_FUNCTION(KIND_NONE, KIND_INT << 4, run_int)
}

ConsoleEntry *__cdecl ConsoleEntry::set_int_int_function(const char *name, int (__stdcall *function)(int),
                                                         ...)
{
    SET_FUNCTION(KIND_INT, KIND_INT << 4, run_int)
}

ConsoleEntry *__cdecl ConsoleEntry::set_int_text_function(const char *name, int (__stdcall *function)(const char *), ...)
{
    SET_FUNCTION(KIND_TEXT, KIND_INT << 4, run_int)
}

ConsoleEntry *__cdecl ConsoleEntry::add_text_function(const char *name, int (__stdcall *function)(ConsoleValue), ...)
{
    char name_buffer[0x104];
    va_list arguments;
    construct();
    va_start(arguments, function);
#ifdef PORT
    va_list first;
    va_copy(first, arguments);
    target_object = va_arg(first, void *);
    va_end(first);
#else
    target_object = *(void **)arguments;
#endif
    if (_vsnprintf(name_buffer, sizeof name_buffer, name, arguments) > 0) {
        SET_COMMAND(KIND_TEXT, KIND_INT << 4 | COMMAND_FUNCTION | KIND_TEXT, run_int, function)
    }
    return this;
}

ConsoleEntry *ConsoleEntry::limits(ConsoleLimit lowest, ConsoleLimit highest)
{
    this->lowest = lowest.value;
    this->highest = highest.value;
    return this;
}

ConsoleEntry *ConsoleEntry::set_bits(ConsoleLimit bits)
{
    lowest.as_int = 0;
    highest.as_int = 1;
    entry_flags |= COMMAND_BIT;
    changed_bits = bits.value.as_int;
    return this;
}

ConsoleEntry *ConsoleEntry::set_default(ConsoleLimit value)
{
    default_argument = value.value;
    entry_flags |= COMMAND_DEFAULT;
    return this;
}

ConsoleLimit::ConsoleLimit(int value)
{
    this->value.as_int = value;
}
#ifdef PORT                             // (the original has one for both)
ConsoleLimit::ConsoleLimit(float value)
{
    this->value.as_float = value;
}
#endif

int ConsoleEntry::add()
{
    if (g_console.find(name.buffer->text) >= 0)
        return 0;
    ConsoleEntry *block = (ConsoleEntry *)allocate_cleared(sizeof(ConsoleEntry));
    ConsoleEntry *command;
    if (block) {
        block->construct();
        command = block;
    } else {
        command = 0;
    }
    command->copy(this);
    return g_console.add(command);
}

ConsoleEntry *ConsoleEntry::assign(const ConsoleEntry *other)
{
    copy(other);
    return this;
}

ConsoleEntry *ConsoleEntry::construct_called()
{
    construct();
    return this;
}

// --- running one ------------------------------------------------------------

int ConsoleEntry::run(const char *text)
{
    ConsoleValue argument, result;
    int given;
    if (!read_argument(text, &argument, &given))
        return 0;
    if (!(entry_flags & COMMAND_FUNCTION)) {
        if (entry_flags & COMMAND_BIT) {
            if (given) {
                ConsoleValue *variable = target.variable;
                variable->as_int = argument.as_int ? changed_bits | variable->as_int
                                                     : ~changed_bits & variable->as_int;
            }
            result.as_int = (target.variable->as_int & changed_bits) != 0;
        } else {
            if (given)
                target.variable->as_int = argument.as_int;
            result.as_int = target.variable->as_int;
        }
    } else if (!target_object) {
        switch (entry_flags >> 4 & 0xf) {
        case KIND_NONE:
            target.run(argument);
            break;
        case KIND_INT:
            result.as_int = target.run_int(argument);
            break;
        case KIND_UNSIGNED:
            result.as_int = target.run_int(argument);
            break;
        case KIND_FLOAT:
            result.as_float = target.run_float(argument);
            break;
        case KIND_TEXT:
            result.as_int = target.run_int(argument);
            break;
        }
    } else {
        switch (entry_flags >> 4 & 0xf) {
        case KIND_NONE:
            target.run(argument);       // the original leaves out the object here
            break;
        case KIND_INT:
            result.as_int = target.run_object_int(target_object, argument);
            break;
        case KIND_UNSIGNED:
            result.as_int = target.run_object_int(target_object, argument);
            break;
        case KIND_FLOAT:
            result.as_float = target.run_object_float(target_object, argument);
            break;
        case KIND_TEXT:
            result.as_int = target.run_object_int(target_object, argument);
            break;
        }
    }
    return tell_result(&result, &argument);
}

int ConsoleEntry::read_argument(const char *text, ConsoleValue *argument, int *given)
{
    *given = 1;
    if (!*text) {
        if ((entry_flags & 0xf) == KIND_NONE)
            return 1;
        if (entry_flags & COMMAND_DEFAULT) {
            *argument = default_argument;
            return 1;
        }
        if (entry_flags & COMMAND_FUNCTION) {
            g_console.write(g_no_argument_text);
            return 0;
        }
        *given = 0;
        return 1;
    }
    if (entry_flags & COMMAND_NO_ARGUMENT) {
        g_console.write(g_wrong_argument_text);
        return 0;
    }
    char *end;
    switch (entry_flags & 0xf) {
    case KIND_INT: {
        int value = strtol(text, &end, 0);
        if (*end) {
            g_console.write(g_wrong_argument_text);
            return 0;
        }
        if (value < lowest.as_int || value > highest.as_int) {
            g_console.write(g_outside_limits_text);
            return 0;
        }
        argument->as_int = value;
        break;
    }
    case KIND_UNSIGNED: {
        unsigned value = strtoul(text, &end, 0);
        if (*end) {
            g_console.write(g_wrong_argument_text);
            return 0;
        }
        if (value < lowest.as_unsigned || value > highest.as_unsigned) {
            g_console.write(g_outside_limits_text);
            return 0;
        }
        argument->as_unsigned = value;
        break;
    }
    case KIND_FLOAT: {
        double value = strtod(text, &end);
        if (*end) {
            g_console.write(g_wrong_argument_text);
            return 0;
        }
        if (value < lowest.as_float || value > highest.as_float) {
            g_console.write(g_outside_limits_text);
            return 0;
        }
        argument->as_float = (float)value;
        break;
    }
    case KIND_TEXT:
        argument->as_text = text;
        break;
    }
    return 1;
}

int ConsoleEntry::tell_result(const ConsoleValue *result, const ConsoleValue *argument)
{
    char format[0x104];
    int function = entry_flags & COMMAND_FUNCTION;
    int argument_kind, result_kind;
    if (!function) {
        argument_kind = KIND_NONE;
        result_kind = entry_flags & 0xf;
    } else if (entry_flags & COMMAND_NO_ARGUMENT) {
        argument_kind = KIND_NONE;
        result_kind = entry_flags >> 4 & 0xf;
    } else {
        argument_kind = entry_flags & 0xf;
        result_kind = entry_flags >> 4 & 0xf;
    }
    _snprintf(format, sizeof format, function ? g_function_result_format : g_variable_value_format,
              name.buffer->text, g_variable_formats[argument_kind], g_variable_formats[result_kind]);
#ifdef PORT                             // (a text's address is no int at 64 bits; no command gives a float for one)
    if (argument_kind == KIND_TEXT)
        return g_console.write(format, argument->as_text, result->as_int);
#endif
    if (argument_kind == KIND_FLOAT) {
        if (result_kind == KIND_FLOAT)
            return g_console.write(format, argument->as_float, result->as_float);
        else
            return g_console.write(format, argument->as_float, result->as_int);
    } else {
        if (result_kind == KIND_FLOAT)
            return g_console.write(format, argument->as_int, result->as_float);
        else
            return g_console.write(format, argument->as_int, result->as_int);
    }
}

void ConsoleEntry::tell_use()
{
    char format[0x104];
    int function = entry_flags & COMMAND_FUNCTION;
    int argument_kind, result_kind;
    if (!function) {
        argument_kind = entry_flags & 0xf;
        result_kind = argument_kind;
    } else {
        if (entry_flags & COMMAND_NO_ARGUMENT)
            argument_kind = KIND_NONE;
        else
            argument_kind = entry_flags & 0xf;
        result_kind = entry_flags >> 4 & 0xf;
    }
    int has_default = entry_flags & COMMAND_DEFAULT && !(entry_flags & COMMAND_NO_ARGUMENT);
    // A limit of the kind's own isn't shown
    const ConsoleValue *limit = ::limits(argument_kind);
    int lowest_kind = limit[0].as_int != lowest.as_int ? argument_kind : KIND_NONE;
    int highest_kind = limit[1].as_int != highest.as_int ? argument_kind : KIND_NONE;
    int limited = !(lowest_kind == KIND_NONE && highest_kind == KIND_NONE);
    _snprintf(format, sizeof format, function ? g_function_use_format : g_variable_use_format,
              g_console_kind_names[result_kind], name.buffer->text, g_console_kind_names[argument_kind],
              has_default ? g_default_sign_text : g_empty_text,
              has_default ? g_variable_formats[argument_kind] : g_variable_formats[KIND_NONE],
              limited ? g_limits_start_text : g_empty_text, g_variable_formats[lowest_kind],
              limited ? g_limits_comma_text : g_empty_text, g_variable_formats[highest_kind],
              limited ? g_limits_end_text : g_empty_text,
              help.is_empty() ? g_string_format : g_help_format);
    if (argument_kind == KIND_FLOAT) {
        if (has_default) {
            if (limited)
                g_console.write(format, default_argument.as_float, lowest.as_float,
                                highest.as_float, help.buffer->text);
            else
                g_console.write(format, default_argument.as_float, g_empty_text, g_empty_text,
                                help.buffer->text);
        } else {
            if (limited)
                g_console.write(format, g_empty_text, lowest.as_float,
                                highest.as_float, help.buffer->text);
            else
                g_console.write(format, g_empty_text, g_empty_text, g_empty_text,
                                help.buffer->text);
        }
    } else {
        g_console.write(format, default_argument.as_int, lowest.as_int, highest.as_int,
                        help.buffer->text);
    }
}

// --- the console ------------------------------------------------------------

// WaitingLineArray::comes_after: whether the item's time isn't earlier
extern "C" int __stdcall comes_after_waiting_line(WaitingLine *const *element, const WaitingLine *item)
{
    return (*element)->due_time <= item->due_time;
}

Console *Console::construct()
{
    set_vftable(this, &vftable);
    elements = 0;
    count = room = grow_by = 0;
    waiting_lines.elements = 0;
    waiting_lines.count = waiting_lines.room = waiting_lines.grow_by = 0;
    waiting_lines.comes_after = comes_after_waiting_line;
    set_vftable(&waiting_lines, &LivingLineArray::vftable);
    write_function = 0;
    last_time = 0;
    current_time = 0;
    return this;
}

void Console::destruct_called()
{
    for (int i = 0; i < count; i++) {
        ConsoleEntry *command = elements[i];
        if (command) {
            command->destruct();
            deallocate(command);
        }
    }
    set_size(0, -1, 1);
    waiting_lines.set_size(0, -1, 1);
    write_function = 0;

    waiting_lines.destruct();
    destruct();
}

int Console::start(void (__stdcall *write)(const WCHAR *text), const char *line)
{
    if (!write)
        return 0;
    write_function = write;
    if (line)
        run_line(line);
    return 1;
}

// Whether a line can have the character after a command's name
static __forceinline int ends_name(char c)
{
    // The original compares with a constant of two characters here, a slash
    // and a t: never true
#ifdef PORT
    if (c == '\t')
        return 1;
#endif
    return c == ' ' || c == '/t' || c == '\n' || c == '(' || c == '=' || c == '\0';
}

int Console::run_line(const char *line)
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

    // A file of lines, run one by one
    if (text[0] == '@') {
        IndexedFile file;
        file.construct_opened(text + 1, 0x51);
        if (!file.good()) {
            write(g_no_command_file_text, text + 1);
            file.destruct_called();
            return 0;
        }
        while (file.read_line(text, sizeof text, '\n')->good())
            run_line(text);
        if (!(file.status & STATUS_END)) {
            file.destruct_called();
            return 0;
        }
        write(g_command_file_read_text, start + 1);
        file.destruct_called();
        return 1;
    }

    // A line for later: its time, period and count before a colon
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
            if (*read_numbers_called(text + from, 3, times))
                return 0;
            if (times[0] < 0 || times[1] < 0 || times[2] < 0)
                return 0;
            return run_later(times[0], times[1], times[2], from, colon + 1);
        }
    }

    // A command: the last one added whose name the line begins with
    int length;
    int i;
    for (i = count - 1; i >= 0; i--) {
        ByteText::Buffer *name = elements[i]->name.buffer;
        length = name->length;
        if (_memicmp(name->text, text, length) == 0 && ends_name(text[length]))
            break;
    }
    if (i < 0) {
        WideText message;
        message.init();
        look_up_text(&message, g_unknown_command_key);
        message.append(g_line_end);
        write_function(message.buffer->text);
        message.release();
        return 0;
    }
    for (;; length = 0, inside = 1) {
        // The spaces at both ends taken off, then one "(...)" of a
        // function or "=" of a variable
        while (text[length] == ' ' || text[length] == '\t')
            ++length;
        move_bytes(text, text + length, strlen(text + length) + 1);
        int last = strlen(text);
        do {
            last--;
        } while (text[last] == ' ' || text[last] == '\t');
        text[last + 1] = 0;
        if (text[0] == '(' && text[last] == ')' && !inside && elements[i]->entry_flags & COMMAND_FUNCTION) {
            move_bytes(text, text + 1, last);
            text[last - 1] = 0;
        } else if (text[0] == '=' && !(elements[i]->entry_flags & COMMAND_FUNCTION) && !inside) {
            move_bytes(text, text + 1, last);
            text[last] = 0;
        } else {
            break;
        }
    }
    return elements[i]->run(text);
}

int Console::run_later(unsigned time, int period, int count, int from, const char *line)
{
    if (from == 1)
        time += current_time;
    else if (from == 2)
        time += last_time;
    if (time < current_time) {
        write(g_line_too_late_text);
        return 0;
    }
    WaitingLine *block = (WaitingLine *)allocate_cleared(sizeof(WaitingLine));
    WaitingLine *item;
    if (block) {
        block->construct();
        block->line.buffer = 0;
        block->line.init();
        set_vftable(block, &WaitingLine::vftable);
        item = block;
    } else {
        item = 0;
    }
    last_time = time;
    item->due_time = time;
    item->period = period;
    item->times_left = count;
    item->line.assign(line);
    waiting_lines.add_sorted(item);
    item->give_up();
    return 1;
}

int Console::run_due_lines(int time)
{
    WaitingLine *line = 0;
    if (time < 0)
        time = current_time + 1;
    current_time = time;
    for (int i = 0; i < waiting_lines.count; i++) {
        WaitingLine *next = waiting_lines.elements[i];
        if (next->due_time == current_time) {
            WaitingLine *old = line;
            line = next;
            if (line)
                line->references++;
            release(old);
            if (next->period && next->times_left != 1)
                run_later(next->period + current_time, next->period,
                          next->times_left ? next->times_left - 1 : 0, 0, next->line.buffer->text);
            run_line(next->line.buffer->text);
        } else if (next->due_time > current_time) {
            break;
        }
    }
    int count;
    for (count = 0; count < waiting_lines.count; count++)
        if (waiting_lines.elements[count]->due_time > current_time)
            break;
    waiting_lines.remove_at(0, count);
    int any = count != 0;
    release(line);
    return any;
}

int __cdecl Console::write(const char *format, ...)
{
    if (!write_function)
        return 0;
    char text[0x104];
    va_list arguments;
    va_start(arguments, format);
    _vsnprintf(text, sizeof text - 1, format, arguments);
    ByteText bytes;
    bytes.make(text);
    WideText wide;
    bytes.to_wide(&wide);
    {
        WideText held;
        held.copy(&wide);
        write_function(held.buffer->text);
        held.release();
    }
    wide.destroy();
    bytes.release();
    return 1;
}

int Console::add_entry(ConsoleEntry *command)
{
    for (int i = count - 1; i >= 0; i--) {
        const char *name = command->name.buffer->text;
        ConsoleEntry *other = elements[i];
        if (_stricmp(other->name.buffer->text, name) == 0)
            return 0;
    }
    int index = count;
    array_set_size(this, index + 1);
    elements[index] = command;
    return 1;
}

int Console::find_entry(const char *name)
{
    return find(name);
}

WaitingLine *WaitingLine::own_deleting_destructor(unsigned flags)
{
    line.release();
    line.buffer = 0;
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

WaitingLineArray *WaitingLineArray::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

Console *Console::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- its own commands -------------------------------------------------------

extern "C" void __stdcall show_commands_command(const char *pattern)
{
    int i;
    if (pattern && *pattern) {
        int count = 0;
        for (i = 0; i < g_console.count; i++)
            if (differs_from_pattern(pattern, g_console.elements[i]->name.buffer->text) == 0)
                count++;
        if (count > 1)
            g_console.write(g_uses_heading_text);
        for (i = 0; i < g_console.count; i++)
            if (differs_from_pattern(pattern, g_console.elements[i]->name.buffer->text) == 0)
                g_console.elements[i]->tell_use();
    } else {
        for (i = 0; i < g_console.count; i++)
            g_console.elements[i]->tell_use();
    }
}

extern "C" int __stdcall differs_from_pattern(const char *pattern, const char *text)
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
                if (differs_from_pattern(pattern, text + next) == 0)
                    break;
                at = next + 1;
            }
        }
        return 0;
    }
}

extern "C" int __stdcall show_waiting_lines_command(const char *times)
{
    int range[2];
    range[0] = 0;
    range[1] = INT_MAX;
    if (*read_numbers_called(times, 2, range) || range[0] < 0 || range[1] < range[0])
        return 0;
    for (int i = 0; i < g_console.waiting_lines.count; i++) {
        WaitingLine *line = g_console.waiting_lines.elements[i];
        if (line->due_time >= (unsigned)range[0] && line->due_time <= (unsigned)range[1])
            g_console.write(g_waiting_line_format, line->due_time, line->period, line->times_left,
                            line->line.buffer->text);
    }
    return 1;
}

extern "C" int __stdcall drop_waiting_lines_command(const char *times)
{
    int range[2];
    range[0] = 0;
    range[1] = INT_MAX;
    if (*read_numbers_called(times, 2, range) || range[0] < 0 || range[1] < range[0])
        return 0;
    for (int i = g_console.waiting_lines.count - 1; i >= 0; i--) {
        if (g_console.waiting_lines.elements[i]->due_time >= (unsigned)range[0]
            && g_console.waiting_lines.elements[i]->due_time <= (unsigned)range[1])
            g_console.waiting_lines.remove_at(i, 1);
    }
    return 1;
}

extern "C" const char *__stdcall read_numbers_called(const char *text, int count, int *numbers)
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

extern "C" const char g_console_help_name[];  // their names
extern "C" const char g_console_list_name[];
extern "C" const char g_console_delete_name[];
extern "C" int g_own_commands_added;    // whether they were all added

// One made to be added, "" standing for a missing argument
static __forceinline int add_own(ConsoleEntry *command)
{
    command->default_argument.as_text = g_empty_text;
    command->entry_flags |= COMMAND_DEFAULT;
    if (g_console.find_entry(command->name.buffer->text) >= 0)
        return 0;
    ConsoleEntry *copy = (ConsoleEntry *)allocate_cleared(sizeof(ConsoleEntry));
    if (copy)
        copy = copy->construct_called();
    copy->assign(command);
    return g_console.add_entry(copy);
}

// The help, the list of the lines waiting and the command that drops them, each if
// the one before was added; called as the program starts
extern "C" void __stdcall add_console_commands()
{
    ConsoleEntry help;
    int added = add_own(help.set_text_function(g_console_help_name, show_commands_command));
    if (added) {
        ConsoleEntry list;
        added = add_own(list.set_int_text_function(g_console_list_name, show_waiting_lines_command));
        list.destruct();
        if (added) {
            ConsoleEntry remove;
            added = add_own(remove.set_int_text_function(g_console_delete_name, drop_waiting_lines_command));
            remove.destruct();
        }
    }
    g_own_commands_added = added != 0;
    help.destruct_called();
}
