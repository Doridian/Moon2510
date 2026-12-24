// The commands (UnitCommand, src/command.h): made, copied, read, written
// and let go of; and what the game knows of each type of command, a sorted
// array (DAT_0075e3b0) that 0x456050 fills.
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
static CountedObject *const DAT_0072dd90 = 0;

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
    field_18 = 0;
    field_1c = -1;
    field_20 = -1;
    clear(target_object, DAT_0072dd90);
    return this;
}

UnitCommand *UnitCommand::FUN_00455af0(unsigned flags)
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
    field_18 = 0;
    field_1c = -1;
    field_20 = -1;
    clear(target_object, DAT_0072dd90);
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
    field_18 = from->field_18;
    field_1c = from->field_1c;
    field_20 = from->field_20;
    hold(target_object, from->target_object);
    return this;
}

// A command of type 0x15f is written with its parameters as they are, the
// others field by field
int UnitCommand::FUN_00455c80(Stream *stream)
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
        read_value(stream, field_18);
        read_entry_id(stream, &field_1c);
        read_entry_id(stream, &field_20);
    }
    let_go(target_object);
    target_object = 0;
    stream->read_object(&target_object);
    return 1;
}

int UnitCommand::FUN_00455da0(Stream *stream)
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
        write_value(stream, field_18);
        write_entry_id(stream, field_1c);
        write_entry_id(stream, field_20);
    }
    stream->write_object(target_object);
    return 1;
}

// --- the types' table -------------------------------------------------------

// The table: by type, the element for each (0x456050 fills it)
extern "C" UnitCommandArray DAT_0075e3b0;
extern "C" BYTE DAT_0075e3a8;           // bit 0: it's been destroyed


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

int UnitCommandArray::FUN_00455ec0(int type)
{
    int low = 0;
    int high = FUN_00536cf0();
    while (low < high) {
        int middle = (high + low) / 2;
        if (FUN_00458ea0(middle)->field_0 < type)
            low = middle + 1;
        else
            high = middle;
    }
    if (low >= FUN_00536cf0())
        return -1;
    return type < FUN_00458ea0(low)->field_0 ? -1 : low;
}

extern "C" void __stdcall FUN_00455f50(UnitCommandArray *array, const CommandType *element)
{
    array->FUN_00458f00(element);
}

extern "C" void FUN_00455fa0()
{
    if (!(DAT_0075e3a8 & 1)) {
        DAT_0075e3a8 |= 1;
        DAT_0075e3b0.destruct();
    }
}

extern "C" void FUN_00455f90()
{
    atexit(FUN_00455fa0);
}

// The array made as the program starts
extern "C" void FUN_00455f80()
{
    DAT_0075e3b0.FUN_00455fd0();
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
    field_0 = 0;
    field_4 = 0;
    field_5 = 3;
    field_6 = 4;
    field_8 = 0;
    field_c = 0;
    return this;
}

int CommandType::FUN_004589f0(const CommandType *other) const
{
    return field_0 < other->field_0;
}

CommandType *CommandType::FUN_00458a10(const CommandType *from)
{
    field_0 = from->field_0;
    field_4 = from->field_4;
    field_5 = from->field_5;
    field_6 = from->field_6;
    field_8 = from->field_8;
    field_c = from->field_c;
    return this;
}

void CommandType::FUN_00458a40()
{
    field_0 = 0;
    field_4 = 0;
    field_5 = 3;
    field_6 = 4;
    field_8 = 0;
    field_c = 0;
}

// What's known of a type, or 0
extern "C" CommandType *__stdcall FUN_00458a60(int type)
{
    int index = DAT_0075e3b0.FUN_00455ec0(type);
    if (index == -1)
        return 0;
    return DAT_0075e3b0.FUN_00458ea0(index);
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
    stream->FUN_00458b80(count)->FUN_00458b80(grow);
    FUN_00458d30(0, grow, 1);
    for (int i = 0; i < count; i++)
        FUN_00458f60(stream, this);
    return 1;
}

int UnitCommandArray::FUN_00458ba0(Stream *stream)
{
    stream->FUN_00458bf0(FUN_00536cf0())->FUN_00458bf0(grow_by);
    for (int i = 0; i < FUN_00536cf0(); i++)
        FUN_00459000(stream, this, i);
    return 1;
}

Stream *Stream::FUN_00458b80(int &value)
{
    read(&value, 4);
    return this;
}

Stream *Stream::FUN_00458bf0(int value)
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
    field_14 = less;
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

void UnitCommandArray::FUN_00458d30(int size, int grow, int a)
{
    if (grow != -1)
        grow_by = grow;
    if (size == 0 && a) {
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
    FUN_00458d30(0, -1, 1);
}

CommandType *UnitCommandArray::FUN_00458ea0(int index)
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
    int high = FUN_00536cf0();
    while (low < high) {
        int middle = (high + low) / 2;
        if (field_14(FUN_00458ea0(middle), element))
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
    read_value(stream, element->field_0);
    read_value(stream, element->field_4);
    read_value(stream, element->field_5);
    read_value(stream, element->field_6);
    read_value(stream, element->field_8);
    read_value(stream, element->field_c);
    return stream;
}

extern "C" void __stdcall FUN_00459000(Stream *stream, UnitCommandArray *array, int index)
{
    FUN_00459020(stream, array->FUN_00458ea0(index));
}

extern "C" Stream *__stdcall FUN_00459020(Stream *stream,
                                          const CommandType *element)
{
    write_value(stream, element->field_0);
    write_value(stream, element->field_4);
    write_value(stream, element->field_5);
    write_value(stream, element->field_6);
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
        FUN_00458d30(index + count, -1, 1);
    } else {
        int old_size = this->count;
        FUN_00458d30(this->count + count, -1, 1);
        FUN_005f0340(&elements[old_size], count);
        FUN_0071eb10(&elements[index + count], &elements[index],
                     (old_size - index) * sizeof(CommandType));
        FUN_004591c0(&elements[index], count);
    }
    for (; count; count--)
        elements[index++].FUN_00458a10(element);
}

void UnitCommandArray::FUN_00459220(int index, const CommandType *element)
{
    if (index >= count)
        FUN_00458d30(index + 1, -1, 1);
    elements[index].FUN_00458a10(element);
}

// --- the keys ---------------------------------------------------------------

// The keys by their characters: DAT_00742054 has each scan code's character,
// 0x458a90 makes the other way round, 0xff where there's none
extern "C" const WORD DAT_00742054[0x168];
extern "C" WORD DAT_0075e91c[0x168];

extern "C" void FUN_00458a90()
{
    for (int i = 0; i < 0x168; i++)
        DAT_0075e91c[i] = 0xff;
    for (int code = 0; code < 0x168; code++)
        if (DAT_00742054[code])
            DAT_0075e91c[DAT_00742054[code]] = code;
}

extern "C" void FUN_00458ad0()
{
    for (int i = 0; i < 0x196; i++)
        DAT_0075e3c8[i] = -1;
    int place = 0;
    for (const Type_007422a8 *entry = DAT_007422a8; entry < &DAT_007422a8[210]; entry++, place++)
        DAT_0075e3c8[entry->field_0] = place;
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

extern "C" int FUN_00459290()
{
    int i = 0;
    for (const int *key = DAT_00743028; key < &DAT_00743028[6]; key++, i++)
        if (g_keyboard[*key] & 0x80)
            return DAT_00743028[i];
    return 0;
}

// What a code has in g_key_names, sorted by it, or 0
struct Type_00743040 {
    int field_0;                        // a key's code,
    const char *field_4;                // and its name's in the language table
};
extern "C" const Type_00743040 g_key_names[120];

extern "C" const char *__stdcall key_name(int code)
{
    int low = 0;
    int high = 120;
    while (low < high) {
        int middle = (high + low) / 2;
        if (g_key_names[middle].field_0 < code)
            low = middle + 1;
        else
            high = middle;
    }
    if ((unsigned)low >= 120)
        return 0;
    return code < g_key_names[low].field_0 ? 0 : g_key_names[low].field_4;
}

// The key a command has now, or -1
extern "C" int __stdcall FUN_00459320(int command)
{
    int index = DAT_0075e3c8[command];
    if (index == -1 || !DAT_0075eb70[index].field_0 || !DAT_0075eb70[index].field_4)
        return -1;
    return DAT_0075eb70[index].field_4;
}

extern "C" WORD DAT_0075f368[3];        // a position (0x45bd60 reads it)

extern "C" void FUN_00459360()
{
    DAT_0075f368[0] = 0;
    DAT_0075f368[1] = 0;
    DAT_0075f368[2] = 0;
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
