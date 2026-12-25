// The commands (UnitCommand, src/command.h): made, copied, read, written
// and let go of; and what the game knows of each type of command, a sorted
// array (g_command_types) that src/commandtypes.cpp fills.
#include <stdlib.h>
#include <windows.h>
#include <string.h>
#include "command.h"
#include "array.h"
#include "stream.h"
#include "serial.h"
#include "collection.h"
#include "keys.h"
#include "params.h"

// A command's room given back to its pool (src/pool.cpp)
extern "C" void __stdcall free_command(void *object);

// The null reference, in .rdata
static CountedObject *const g_null_object_command = 0;

// --- the commands -----------------------------------------------------------

UnitCommand *UnitCommand::construct_of_type_2()
{
    construct_counted();
    start(target_object, 0);
    set_vftable(this, &vftable);
    type = 2;
    parameters[2] = 0;
    parameters[1] = 0;
    parameters[0] = 0;
    parameters[5] = 0;
    parameters[4] = 0;
    parameters[3] = 0;
    parameter = 0;
    entry = -1;
    second_entry = -1;
    clear(target_object, g_null_object_command);
    return this;
}

UnitCommand *UnitCommand::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(target_object);
    destruct();
    if (flags & 1)
        free_command(this);
    return this;
}

UnitCommand *UnitCommand::construct(int type)
{
    construct_counted();
    start(target_object, 0);
    set_vftable(this, &vftable);
    this->type = (WORD)type;
    parameters[2] = 0;
    parameters[1] = 0;
    parameters[0] = 0;
    parameters[5] = 0;
    parameters[4] = 0;
    parameters[3] = 0;
    parameter = 0;
    entry = -1;
    second_entry = -1;
    clear(target_object, g_null_object_command);
    return this;
}

UnitCommand *UnitCommand::construct_copy(const UnitCommand *from)
{
    construct_counted();
    start(target_object, 0);
    set_vftable(this, &vftable);
    type = from->type;
    parameters[0] = from->parameters[0];
    parameters[1] = from->parameters[1];
    parameters[2] = from->parameters[2];
    parameters[3] = from->parameters[3];
    parameters[4] = from->parameters[4];
    parameters[5] = from->parameters[5];
    parameter = from->parameter;
    entry = from->entry;
    second_entry = from->second_entry;
    hold(target_object, from->target_object);
    return this;
}

// A command of type 0x15f is written with its parameters as they are, the
// others field by field
int UnitCommand::own_read(Stream *stream)
{
    if (!CountedObject::read(stream))
        return 0;
    read_value(stream, type);
    if (type == 0x15f) {
        stream->read(parameters, 0x10);
    } else {
        read_value(stream, parameters[0]);
        read_value(stream, parameters[1]);
        read_value(stream, parameters[2]);
        read_value(stream, parameters[3]);
        read_value(stream, parameters[4]);
        read_value(stream, parameters[5]);
        read_value(stream, parameter);
        read_entry_id(stream, &entry);
        read_entry_id(stream, &second_entry);
    }
    let_go(target_object);
    target_object = 0;
    stream->read_object(&target_object);
    return 1;
}

int UnitCommand::own_write(Stream *stream)
{
    if (!CountedObject::write(stream))
        return 0;
    write_value(stream, type);
    if (type == 0x15f) {
        stream->write(parameters, 0x10);
    } else {
        write_value(stream, parameters[0]);
        write_value(stream, parameters[1]);
        write_value(stream, parameters[2]);
        write_value(stream, parameters[3]);
        write_value(stream, parameters[4]);
        write_value(stream, parameters[5]);
        write_value(stream, parameter);
        write_entry_id(stream, entry);
        write_entry_id(stream, second_entry);
    }
    stream->write_object(target_object);
    return 1;
}

// --- the types' table -------------------------------------------------------

// The table: by type, the element for each (src/commandtypes.cpp fills it)
extern "C" UnitCommandArray g_command_types;
extern "C" BYTE g_command_types_gone;   // bit 0: it's been destroyed


extern "C" void __stdcall destruct_words_called(CommandType *elements, int count); // DestructElements:
                                                                            // nothing
extern "C" void __stdcall read_command_type_into(Stream *stream, UnitCommandArray *array);
extern "C" Stream *__stdcall read_command_type(Stream *stream, CommandType *element);
extern "C" void __stdcall write_command_type_at(Stream *stream, UnitCommandArray *array, int index);
extern "C" Stream *__stdcall write_command_type(Stream *stream,
                                                const CommandType *element);
extern "C" int __stdcall is_type_before(const CommandType *a, const CommandType *b);

struct CommandTypeArrayByType { static const Vftable vftable; };
struct CommandTypeArraySorted { static const Vftable vftable; };
struct CommandTypeArrayStored { static const Vftable vftable; };
struct CommandTypeArrayBase { static const Vftable vftable; };

int UnitCommandArray::index_of_type(int type)
{
    int low = 0;
    int high = get_count();
    while (low < high) {
        int middle = (high + low) / 2;
        if (at(middle)->type < type)
            low = middle + 1;
        else
            high = middle;
    }
    if (low >= get_count())
        return -1;
    return type < at(low)->type ? -1 : low;
}

extern "C" void __stdcall add_command_type(UnitCommandArray *array, const CommandType *element)
{
    array->insert_in_order(element);
}

extern "C" void destruct_command_types()
{
    if (!(g_command_types_gone & 1)) {
        g_command_types_gone |= 1;
        g_command_types.destruct();
    }
}

extern "C" void register_command_types_end()
{
    atexit(destruct_command_types);
}

// The array made as the program starts
extern "C" void construct_command_types()
{
    g_command_types.construct();
}

extern "C" void make_command_types()
{
    construct_command_types();
    register_command_types_end();
}

UnitCommandArray *UnitCommandArray::construct()
{
    construct_sorted_by_type();
    set_vftable(this, &vftable);
    return this;
}

UnitCommandArray *UnitCommandArray::deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

CommandType *CommandType::construct()
{
    type = 0;
    click_kind = 0;
    layers = 3;
    target_kind = 4;
    cursor = 0;
    mark = 0;
    return this;
}

int CommandType::is_before(const CommandType *other) const
{
    return type < other->type;
}

CommandType *CommandType::copy(const CommandType *from)
{
    type = from->type;
    click_kind = from->click_kind;
    layers = from->layers;
    target_kind = from->target_kind;
    cursor = from->cursor;
    mark = from->mark;
    return this;
}

void CommandType::clear()
{
    type = 0;
    click_kind = 0;
    layers = 3;
    target_kind = 4;
    cursor = 0;
    mark = 0;
}

// What's known of a type, or 0
extern "C" CommandType *__stdcall command_type_of(int type)
{
    int index = g_command_types.index_of_type(type);
    if (index == -1)
        return 0;
    return g_command_types.at(index);
}

UnitCommandArray *UnitCommandArray::construct_sorted_by_type()
{
    construct_sorted(is_type_before);
    set_vftable(this, &CommandTypeArrayByType::vftable);
    return this;
}

int UnitCommandArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    stream->read_number(count)->read_number(grow);
    set_size(0, grow, 1);
    for (int i = 0; i < count; i++)
        read_command_type_into(stream, this);
    return 1;
}

int UnitCommandArray::write(Stream *stream)
{
    stream->write_number(get_count())->write_number(grow_by);
    for (int i = 0; i < get_count(); i++)
        write_command_type_at(stream, this, i);
    return 1;
}

Stream *Stream::read_number(int &value)
{
    read(&value, 4);
    return this;
}

Stream *Stream::write_number(int value)
{
    write(&value, 4);
    return this;
}

UnitCommandArray *UnitCommandArray::delete_sorted_by_type(unsigned flags)
{
    destruct_sorted_by_type();
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" int __stdcall is_type_before(const CommandType *a, const CommandType *b)
{
    return a->is_before(b);
}

UnitCommandArray *UnitCommandArray::construct_sorted(int (__stdcall *less)(const CommandType *a,
                                                                           const CommandType *b))
{
    construct_typed();
    set_vftable(this, &CommandTypeArraySorted::vftable);
    is_before = less;
    return this;
}

UnitCommandArray *UnitCommandArray::delete_sorted(unsigned flags)
{
    destruct_sorted();
    if (flags & 1)
        deallocate(this);
    return this;
}

UnitCommandArray *UnitCommandArray::construct_typed()
{
    construct_empty();
    set_vftable(this, &CommandTypeArrayStored::vftable);
    return this;
}

UnitCommandArray *UnitCommandArray::delete_typed(unsigned flags)
{
    destruct_typed();
    if (flags & 1)
        deallocate(this);
    return this;
}

UnitCommandArray *UnitCommandArray::construct_empty()
{
    construct_root();
    set_vftable(this, &CommandTypeArrayBase::vftable);
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    return this;
}

UnitCommandArray *UnitCommandArray::construct_root()
{
    set_vftable(this, &ArrayRoot::vftable);
    return this;
}

// The elements' construction (MFC's ConstructElements)
extern "C" CommandType *__stdcall command_type_place(unsigned size, CommandType *place)
{
    return place;
}

extern "C" void __stdcall construct_command_types_at(CommandType *elements, int count)
{
    memset(elements, 0, count * sizeof(CommandType));
    for (; count; count--, elements++) {
        CommandType *element = command_type_place(sizeof(CommandType), elements);
        if (element)
            element->construct();
    }
}

void UnitCommandArray::set_size(int size, int grow, int release)
{
    if (grow != -1)
        grow_by = grow;
    if (size == 0 && release) {
        if (elements) {
            destruct_words_called(elements, count);
            deallocate(elements);
            elements = 0;
        }
        count = room = 0;
    } else if (!elements) {
        elements = (CommandType *)allocate_cleared(size * sizeof(CommandType));
        construct_command_types_at(elements, size);
        count = room = size;
    } else if (size <= room) {
        if (size > count)
            construct_command_types_at(&elements[count], size - count);
        else if (count > size)
            destruct_words_called(&elements[size], count - size);
        count = size;
    } else {
        int step = grow_by;
        if (step == 0) {
            step = count / 8;
            step = step < 4 ? 4 : step > 1024 ? 1024 : step;
        }
        int room = size < this->room + step ? this->room + step : size;
        CommandType *data = (CommandType *)allocate_cleared(room * sizeof(CommandType));
        memcpy(data, elements, count * sizeof(CommandType));
        construct_command_types_at(&data[count], size - count);
        deallocate(elements);
        elements = data;
        count = size;
        this->room = room;
    }
}

void UnitCommandArray::remove_all()
{
    set_size(0, -1, 1);
}

CommandType *UnitCommandArray::at(int index)
{
    return &elements[index];
}

void UnitCommandArray::destruct_array()
{
    set_vftable(this, &CommandTypeArrayBase::vftable);
    if (elements) {
        destruct_words_called(elements, count);
        deallocate(elements);
        elements = 0;
    }
    FUN_00431d00();
}

int UnitCommandArray::insert_in_order(const CommandType *element)
{
    int low = 0;
    int high = get_count();
    while (low < high) {
        int middle = (high + low) / 2;
        if (is_before(at(middle), element))
            low = middle + 1;
        else
            high = middle;
    }
    insert_at(low, element, 1);
    return low;
}

extern "C" void __stdcall read_command_type_into(Stream *stream, UnitCommandArray *array)
{
    CommandType element;
    element.construct();
    read_command_type(stream, &element);
    array->add(&element);
}

extern "C" Stream *__stdcall read_command_type(Stream *stream, CommandType *element)
{
    read_value(stream, element->type);
    read_value(stream, element->click_kind);
    read_value(stream, element->layers);
    read_value(stream, element->target_kind);
    read_value(stream, element->cursor);
    read_value(stream, element->mark);
    return stream;
}

extern "C" void __stdcall write_command_type_at(Stream *stream, UnitCommandArray *array, int index)
{
    write_command_type(stream, array->at(index));
}

extern "C" Stream *__stdcall write_command_type(Stream *stream,
                                                const CommandType *element)
{
    write_value(stream, element->type);
    write_value(stream, element->click_kind);
    write_value(stream, element->layers);
    write_value(stream, element->target_kind);
    write_value(stream, element->cursor);
    write_value(stream, element->mark);
    return stream;
}

UnitCommandArray *UnitCommandArray::delete_array(unsigned flags)
{
    destruct_array();
    if (flags & 1)
        deallocate(this);
    return this;
}

int UnitCommandArray::add(const CommandType *element)
{
    int index = count;
    set_at_grow(index, element);
    return index;
}

void UnitCommandArray::insert_at(int index, const CommandType *element, int count)
{
    if (index >= this->count) {
        set_size(index + count, -1, 1);
    } else {
        int old_size = this->count;
        set_size(this->count + count, -1, 1);
        destruct_words_called(&elements[old_size], count);
        move_bytes(&elements[index + count], &elements[index],
                   (old_size - index) * sizeof(CommandType));
        construct_command_types_at(&elements[index], count);
    }
    for (; count; count--)
        elements[index++].copy(element);
}

void UnitCommandArray::set_at_grow(int index, const CommandType *element)
{
    if (index >= count)
        set_size(index + 1, -1, 1);
    elements[index].copy(element);
}

// --- the keys ---------------------------------------------------------------

// The keys by their characters: g_keys_by_character has each scan code's character,
// fill_characters_by_key makes the other way round, 0xff where there's none
extern "C" const WORD g_keys_by_character[0x168];
extern "C" WORD g_characters_by_key[0x168];

extern "C" void fill_characters_by_key()
{
    for (int i = 0; i < 0x168; i++)
        g_characters_by_key[i] = 0xff;
    for (int code = 0; code < 0x168; code++)
        if (g_keys_by_character[code])
            g_characters_by_key[g_keys_by_character[code]] = code;
}

extern "C" void fill_command_places()
{
    for (int i = 0; i < 0x196; i++)
        g_command_places[i] = -1;
    int place = 0;
    for (const CommandKeyEntry *entry = g_command_table; entry < &g_command_table[210]; entry++, place++)
        g_command_places[entry->command_number] = place;
}

// Whether a code is one of the 14 of g_reserved_keys
extern "C" const int g_reserved_keys[14];

extern "C" int __stdcall is_key_without_command(int code)
{
    for (const int *key = g_reserved_keys; key < &g_reserved_keys[14]; key++)
        if (*key == code)
            return 1;
    return 0;
}

// The first of the six keys of g_dialog_keys that's down, or 0
extern "C" const int g_dialog_keys[6];

extern "C" int dialog_command_key()
{
    int i = 0;
    for (const int *key = g_dialog_keys; key < &g_dialog_keys[6]; key++, i++)
        if (g_keyboard[*key] & 0x80)
            return g_dialog_keys[i];
    return 0;
}

// What a code has in g_key_names, sorted by it, or 0
struct KeyName {
    int code;                           // a key's code,
    const char *name_text;              // and its name's in the language table
};
extern "C" const KeyName g_key_names[120];

extern "C" const char *__stdcall key_name(int code)
{
    int low = 0;
    int high = 120;
    while (low < high) {
        int middle = (high + low) / 2;
        if (g_key_names[middle].code < code)
            low = middle + 1;
        else
            high = middle;
    }
    if ((unsigned)low >= 120)
        return 0;
    return code < g_key_names[low].code ? 0 : g_key_names[low].name_text;
}

// The key a command has now, or -1
extern "C" int __stdcall key_of_command(int command)
{
    int index = g_command_places[command];
    if (index == -1 || !g_command_keys[index].command_number || !g_command_keys[index].key)
        return -1;
    return g_command_keys[index].key;
}

extern "C" WORD g_place_to_go[3];       // a position

extern "C" void clear_place_to_go()
{
    g_place_to_go[0] = 0;
    g_place_to_go[1] = 0;
    g_place_to_go[2] = 0;
}

// --- its destructor, and those of its bases ------------------------------------

void UnitCommandArray::destruct()
{
    destruct_sorted_by_type();
}

void UnitCommandArray::destruct_sorted_by_type()
{
    destruct_sorted();
}

void UnitCommandArray::destruct_sorted()
{
    destruct_typed();
}

void UnitCommandArray::destruct_typed()
{
    destruct_array();
}
