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
extern "C" void __stdcall FUN_004615e0(void *object);

// The null reference, in .rdata
static CountedObject *const g_null_object_command = 0;

// --- the commands -----------------------------------------------------------

UnitCommand *UnitCommand::FUN_00455a60()
{
    FUN_006ffbe0();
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
    field_1c = -1;
    field_20 = -1;
    clear(target_object, g_null_object_command);
    return this;
}

UnitCommand *UnitCommand::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(target_object);
    destruct();
    if (flags & 1)
        FUN_004615e0(this);
    return this;
}

UnitCommand *UnitCommand::construct(int type)
{
    FUN_006ffbe0();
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
    field_1c = -1;
    field_20 = -1;
    clear(target_object, g_null_object_command);
    return this;
}

UnitCommand *UnitCommand::FUN_00455be0(const UnitCommand *from)
{
    FUN_006ffbe0();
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
    field_1c = from->field_1c;
    field_20 = from->field_20;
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
        read_entry_id(stream, &field_1c);
        read_entry_id(stream, &field_20);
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
        write_entry_id(stream, field_1c);
        write_entry_id(stream, field_20);
    }
    stream->write_object(target_object);
    return 1;
}

// --- the types' table -------------------------------------------------------

// The table: by type, the element for each (src/commandtypes.cpp fills it)
extern "C" UnitCommandArray g_command_types;
extern "C" BYTE g_command_types_gone;   // bit 0: it's been destroyed


extern "C" void __stdcall FUN_005f0340(CommandType *elements, int count); // DestructElements:
                                                                            // nothing
extern "C" void __stdcall FUN_00458f60(Stream *stream, UnitCommandArray *array);
extern "C" Stream *__stdcall FUN_00458f90(Stream *stream, CommandType *element);
extern "C" void __stdcall FUN_00459000(Stream *stream, UnitCommandArray *array, int index);
extern "C" Stream *__stdcall FUN_00459020(Stream *stream,
                                          const CommandType *element);
extern "C" int __stdcall FUN_00458c40(const CommandType *a, const CommandType *b);

struct Class_0072ddc0 { static const Vftable vftable; };
struct Class_0072ddd0 { static const Vftable vftable; };
struct Class_0072dde0 { static const Vftable vftable; };
struct Class_0072ddf0 { static const Vftable vftable; };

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

extern "C" void __stdcall FUN_00455f50(UnitCommandArray *array, const CommandType *element)
{
    array->FUN_00458f00(element);
}

extern "C" void FUN_00455fa0()
{
    if (!(g_command_types_gone & 1)) {
        g_command_types_gone |= 1;
        g_command_types.destruct();
    }
}

extern "C" void FUN_00455f90()
{
    atexit(FUN_00455fa0);
}

// The array made as the program starts
extern "C" void FUN_00455f80()
{
    g_command_types.FUN_00455fd0();
}

extern "C" void FUN_00455f70()
{
    FUN_00455f80();
    FUN_00455f90();
}

UnitCommandArray *UnitCommandArray::FUN_00455fd0()
{
    FUN_00458b00();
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
    field_4 = 0;
    layers = 3;
    target_kind = 4;
    field_8 = 0;
    field_c = 0;
    return this;
}

int CommandType::FUN_004589f0(const CommandType *other) const
{
    return type < other->type;
}

CommandType *CommandType::FUN_00458a10(const CommandType *from)
{
    type = from->type;
    field_4 = from->field_4;
    layers = from->layers;
    target_kind = from->target_kind;
    field_8 = from->field_8;
    field_c = from->field_c;
    return this;
}

void CommandType::FUN_00458a40()
{
    type = 0;
    field_4 = 0;
    layers = 3;
    target_kind = 4;
    field_8 = 0;
    field_c = 0;
}

// What's known of a type, or 0
extern "C" CommandType *__stdcall command_type_of(int type)
{
    int index = g_command_types.index_of_type(type);
    if (index == -1)
        return 0;
    return g_command_types.at(index);
}

UnitCommandArray *UnitCommandArray::FUN_00458b00()
{
    FUN_00458c60(FUN_00458c40);
    set_vftable(this, &Class_0072ddc0::vftable);
    return this;
}

int UnitCommandArray::FUN_00458b20(Stream *stream)
{
    int count = 0;
    int grow = 0;
    stream->read_number(count)->read_number(grow);
    set_size(0, grow, 1);
    for (int i = 0; i < count; i++)
        FUN_00458f60(stream, this);
    return 1;
}

int UnitCommandArray::FUN_00458ba0(Stream *stream)
{
    stream->write_number(get_count())->write_number(grow_by);
    for (int i = 0; i < get_count(); i++)
        FUN_00459000(stream, this, i);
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

UnitCommandArray *UnitCommandArray::FUN_00458c10(unsigned flags)
{
    FUN_00455ff0();
    if (flags & 1)
        deallocate(this);
    return this;
}

extern "C" int __stdcall FUN_00458c40(const CommandType *a, const CommandType *b)
{
    return a->FUN_004589f0(b);
}

UnitCommandArray *UnitCommandArray::FUN_00458c60(int (__stdcall *less)(const CommandType *a,
                                                                       const CommandType *b))
{
    FUN_00458cb0();
    set_vftable(this, &Class_0072ddd0::vftable);
    is_before = less;
    return this;
}

UnitCommandArray *UnitCommandArray::FUN_00458c80(unsigned flags)
{
    FUN_00456030();
    if (flags & 1)
        deallocate(this);
    return this;
}

UnitCommandArray *UnitCommandArray::FUN_00458cb0()
{
    FUN_00458d00();
    set_vftable(this, &Class_0072dde0::vftable);
    return this;
}

UnitCommandArray *UnitCommandArray::FUN_00458cd0(unsigned flags)
{
    FUN_00456040();
    if (flags & 1)
        deallocate(this);
    return this;
}

UnitCommandArray *UnitCommandArray::FUN_00458d00()
{
    FUN_00458d20();
    set_vftable(this, &Class_0072ddf0::vftable);
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    return this;
}

UnitCommandArray *UnitCommandArray::FUN_00458d20()
{
    set_vftable(this, &ArrayRoot::vftable);
    return this;
}

// The elements' construction (MFC's ConstructElements)
extern "C" CommandType *__stdcall FUN_00459210(unsigned size, CommandType *place)
{
    return place;
}

extern "C" void __stdcall FUN_004591c0(CommandType *elements, int count)
{
    memset(elements, 0, count * sizeof(CommandType));
    for (; count; count--, elements++) {
        CommandType *element = FUN_00459210(sizeof(CommandType), elements);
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
            FUN_005f0340(elements, count);
            deallocate(elements);
            elements = 0;
        }
        count = room = 0;
    } else if (!elements) {
        elements = (CommandType *)allocate_cleared(size * sizeof(CommandType));
        FUN_004591c0(elements, size);
        count = room = size;
    } else if (size <= room) {
        if (size > count)
            FUN_004591c0(&elements[count], size - count);
        else if (count > size)
            FUN_005f0340(&elements[size], count - size);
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
        FUN_004591c0(&data[count], size - count);
        deallocate(elements);
        elements = data;
        count = size;
        this->room = room;
    }
}

void UnitCommandArray::FUN_00458e90()
{
    set_size(0, -1, 1);
}

CommandType *UnitCommandArray::at(int index)
{
    return &elements[index];
}

void UnitCommandArray::FUN_00458ec0()
{
    set_vftable(this, &Class_0072ddf0::vftable);
    if (elements) {
        FUN_005f0340(elements, count);
        deallocate(elements);
        elements = 0;
    }
    FUN_00431d00();
}

int UnitCommandArray::FUN_00458f00(const CommandType *element)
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
    FUN_00459110(low, element, 1);
    return low;
}

extern "C" void __stdcall FUN_00458f60(Stream *stream, UnitCommandArray *array)
{
    CommandType element;
    element.construct();
    FUN_00458f90(stream, &element);
    array->FUN_004590f0(&element);
}

extern "C" Stream *__stdcall FUN_00458f90(Stream *stream, CommandType *element)
{
    read_value(stream, element->type);
    read_value(stream, element->field_4);
    read_value(stream, element->layers);
    read_value(stream, element->target_kind);
    read_value(stream, element->field_8);
    read_value(stream, element->field_c);
    return stream;
}

extern "C" void __stdcall FUN_00459000(Stream *stream, UnitCommandArray *array, int index)
{
    FUN_00459020(stream, array->at(index));
}

extern "C" Stream *__stdcall FUN_00459020(Stream *stream,
                                          const CommandType *element)
{
    write_value(stream, element->type);
    write_value(stream, element->field_4);
    write_value(stream, element->layers);
    write_value(stream, element->target_kind);
    write_value(stream, element->field_8);
    write_value(stream, element->field_c);
    return stream;
}

UnitCommandArray *UnitCommandArray::FUN_004590c0(unsigned flags)
{
    FUN_00458ec0();
    if (flags & 1)
        deallocate(this);
    return this;
}

int UnitCommandArray::FUN_004590f0(const CommandType *element)
{
    int index = count;
    FUN_00459220(index, element);
    return index;
}

void UnitCommandArray::FUN_00459110(int index, const CommandType *element, int count)
{
    if (index >= this->count) {
        set_size(index + count, -1, 1);
    } else {
        int old_size = this->count;
        set_size(this->count + count, -1, 1);
        FUN_005f0340(&elements[old_size], count);
        move_bytes(&elements[index + count], &elements[index],
                   (old_size - index) * sizeof(CommandType));
        FUN_004591c0(&elements[index], count);
    }
    for (; count; count--)
        elements[index++].FUN_00458a10(element);
}

void UnitCommandArray::FUN_00459220(int index, const CommandType *element)
{
    if (index >= count)
        set_size(index + 1, -1, 1);
    elements[index].FUN_00458a10(element);
}

// --- the keys ---------------------------------------------------------------

// The keys by their characters: g_keys_by_character has each scan code's character,
// FUN_00458a90 makes the other way round, 0xff where there's none
extern "C" const WORD g_keys_by_character[0x168];
extern "C" WORD g_characters_by_key[0x168];

extern "C" void FUN_00458a90()
{
    for (int i = 0; i < 0x168; i++)
        g_characters_by_key[i] = 0xff;
    for (int code = 0; code < 0x168; code++)
        if (g_keys_by_character[code])
            g_characters_by_key[g_keys_by_character[code]] = code;
}

extern "C" void FUN_00458ad0()
{
    for (int i = 0; i < 0x196; i++)
        g_command_places[i] = -1;
    int place = 0;
    for (const Type_007422a8 *entry = g_command_table; entry < &g_command_table[210]; entry++, place++)
        g_command_places[entry->command_number] = place;
}

// Whether a code is one of the 14 of DAT_00742ff0
extern "C" const int DAT_00742ff0[14];

extern "C" int __stdcall FUN_00459260(int code)
{
    for (const int *key = DAT_00742ff0; key < &DAT_00742ff0[14]; key++)
        if (*key == code)
            return 1;
    return 0;
}

// The first of the six keys of DAT_00743028 that's down, or 0
extern "C" const int DAT_00743028[6];

extern "C" int dialog_command_key()
{
    int i = 0;
    for (const int *key = DAT_00743028; key < &DAT_00743028[6]; key++, i++)
        if (g_keyboard[*key] & 0x80)
            return DAT_00743028[i];
    return 0;
}

// What a code has in g_key_names, sorted by it, or 0
struct Type_00743040 {
    int code;                           // a key's code,
    const char *field_4;                // and its name's in the language table
};
extern "C" const Type_00743040 g_key_names[120];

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
    return code < g_key_names[low].code ? 0 : g_key_names[low].field_4;
}

// The key a command has now, or -1
extern "C" int __stdcall FUN_00459320(int command)
{
    int index = g_command_places[command];
    if (index == -1 || !g_command_keys[index].command_number || !g_command_keys[index].key)
        return -1;
    return g_command_keys[index].key;
}

extern "C" WORD g_place_to_go[3];       // a position

extern "C" void FUN_00459360()
{
    g_place_to_go[0] = 0;
    g_place_to_go[1] = 0;
    g_place_to_go[2] = 0;
}

// --- its destructor, and those of its bases ------------------------------------

void UnitCommandArray::destruct()
{
    FUN_00455ff0();
}

void UnitCommandArray::FUN_00455ff0()
{
    FUN_00456030();
}

void UnitCommandArray::FUN_00456030()
{
    FUN_00456040();
}

void UnitCommandArray::FUN_00456040()
{
    FUN_00458ec0();
}
