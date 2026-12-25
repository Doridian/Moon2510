// The game object's arrays (src/interface.h): the groups, the buildings and
// the groups their vehicles go to, the commands what's selected can be given.
// How each is made, resized, saved, read and let go of, out of line; and what
// the linker left here of the functions every file shares: the arrays of
// words, a held object let go of, a look's states.
#include <windows.h>
#include <string.h>
#include "found.h"
#include "game.h"
#include "window.h"
#include "production.h"
#include "resize.h"
#include "setsize.h"
#include "script.h"
#include "pages.h"
#include "player.h"
#include "unit.h"
#include "building.h"
#include "objectkind.h"

#pragma inline_depth(255)

// The arrays' bases, by their vtables, which their destructors store
class __declspec(novtable) Class_00731054 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00731054 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Type_004957c0 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
class __declspec(novtable) Class_00731074 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00731074 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Type_00490760 *elements;            // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};
class Class_00731158 { public: static const Vftable vftable; };
class Class_00731168 { public: static const Vftable vftable; };

template <class A, class T>
static __forceinline A *delete_array(A *array, const Vftable *base, T *elements, unsigned flags)
{
    destruct_array(array, base, elements);
    if (flags & 1)
        deallocate(array);
    return array;
}

// Objects held as their holders let go of them: by 0x40bb50, and by the
// holder's destructor, 0x497010
struct ReleasedOutside {
    CountedObject *field_0;
};
struct Destructed {
    CountedObject *field_0;
};

static __forceinline void destruct_elements(ReleasedOutside *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->field_0)
            elements->field_0->release_reference();
}

static __forceinline void destruct_elements(Destructed *elements, int count)
{
    for (; count; count--, elements++)
        FUN_00497010(&elements->field_0);
}

// What the elements are let go of by
static __forceinline void destruct_elements(Type_004957c0 *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void destruct_elements(Type_00490760 *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void destruct_elements(MenuCommand *elements, int count)
{
    for (; count; count--, elements++)
        elements->~MenuCommand();
}

// The same inline
struct InlineEntry : Type_00490760 {
};

// And with the array's destructor alone out of line
struct OutsideEntry : Type_00490760 {
    __forceinline void destroy()
    {
        field_4.destruct();
        if (field_0)
            field_0->give_up();
    }
};

static __forceinline void destruct_elements(OutsideEntry *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(InlineEntry *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

// An element added as MFC's CArray::Add does
static __forceinline void add(Class_00731138 *array, Type_00490d20 pair)
{
    int index = array->count;
    array->FUN_00496290(index + 1, -1, 1);
    array->elements[index] = pair;
}

// An array read by its slot; where it can't be, the stream's status says so
static __forceinline void read_array(Stream *stream, Class_00731138 &array)
{
    Class_00731138 *slots = &array;
    if (!slots->FUN_004956d0(stream))
        stream->status = STATUS_MISUSE;
}

static __forceinline void read_array(Stream *stream, OrderArray &array)
{
    OrderArray *slots = &array;
    if (!slots->FUN_004045d0(stream))
        stream->status = STATUS_MISUSE;
}

// An object held in place of another, asked for again once it's stored
static __forceinline void hold_from(CountedObject *&slot, CountedObject *const &object)
{
    CountedObject *old = slot;
    slot = object;
    if (object)
        ++object->references;
    release(old);
}

// MFC's CopyElements, and the same of objects, which are held
static __forceinline void copy_elements(Type_00490d20 *to, const Type_00490d20 *from, int count)
{
    for (; count; count--, to++, from++)
        *to = *from;
}

static __forceinline void hold_elements(CountedObject **to, CountedObject **from, int count)
{
    for (; count; count--)
        hold(*to++, *from++);
}

// An array set to another's elements
static __forceinline void copy_array(Class_00731138 *to, const Class_00731138 *from)
{
    to->FUN_00496290(from->count, -1, 1);
    copy_elements(to->elements, from->elements, from->count);
}

static __forceinline void copy_array(OrderArray *to, const OrderArray *from)
{
    to->FUN_0056cee0(from->count, -1, 1);
    hold_elements(to->elements, from->elements, from->count);
}

// --- a building's groups --------------------------------------------------------

Class_00731138 *Class_00731138::construct()
{
    construct_array(this);
    return this;
}

void Class_00731138::destruct()
{
    destroy();
}

Class_00731138 *Class_00731138::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00731064::vftable, elements, flags);
}

void Class_00731138::FUN_00496290(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

int Class_00731138::FUN_004956d0(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all(this, elements);
    for (int i = 0; i < count; i++) {
        Type_00490d20 pair;
        read_value(stream, pair.field_0);
        read_value(stream, pair.field_4);
        add(this, pair);
    }
    return 1;
}

// --- the buildings and their groups ---------------------------------------------

void Type_00490760::destruct()
{
    destroy();
}

Type_00490760 *Type_00490760::deleting_destructor(unsigned flags)
{
    destroy();
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_00731034 *Class_00731034::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00731074::vftable, (InlineEntry *)0, flags);
}

Class_00731074 *Class_00731074::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, (InlineEntry *)0, flags);
}

void Class_00731034::destruct()
{
    destruct_array(this, &Class_00731074::vftable, (InlineEntry *)0);
}

void Class_00731034::FUN_00496850(int size, int grow, int release)
{
    if (grow != -1)
        grow_by = grow;
    if (size == 0 && release) {
        remove_all(this, *(OutsideEntry **)&elements);
        return;
    }
    resize(this, *(InlineEntry **)&elements, size, -1, 0);
}

int Class_00731034::FUN_00495a60(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all(this, elements);
    for (int i = 0; i < count; i++) {
        Type_00490760 entry;
        stream->read_object(&entry.field_0);
        read_array(stream, entry.field_4);
        int index = this->count;
        FUN_00496850(index + 1, -1, 1);
        Type_00490760 *to = &elements[index];
        hold_from(to->field_0, entry.field_0);
        copy_array(&to->field_4, &entry.field_4);
        entry.destroy();
    }
    return 1;
}

int Class_00731034::FUN_00495c30(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        Type_00490760 *entry = &elements[i];
        stream->write_object(entry->field_0);
        if (!entry->field_4.FUN_004d1c80(stream))
            stream->status = STATUS_MISUSE;
    }
    return 1;
}

// --- the groups -----------------------------------------------------------------

Type_004957c0 *Type_004957c0::deleting_destructor(unsigned flags)
{
    destruct_array(&objects, &Class_0072b374::vftable, objects.elements);
    if (flags & 1)
        deallocate(this);
    return this;
}

// A group let go of, its objects by their holders' deleting destructor, by
// the release out of line, and by the holders' destructor
struct GroupByDeleting : Type_004957c0 {
    __forceinline void destroy()
    {
        destruct_array(&objects, &Class_0072b374::vftable, (Type_00404820 *)0);
    }
};
struct GroupByRelease : Type_004957c0 {
    __forceinline void destroy()
    {
        destruct_array(&objects, &Class_0072b374::vftable, (ReleasedOutside *)0);
    }
};
struct GroupByDestructor : Type_004957c0 {
    __forceinline void destroy()
    {
        destruct_array(&objects, &Class_0072b374::vftable, (Destructed *)0);
    }
};

static __forceinline void destruct_elements(GroupByDeleting *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(GroupByRelease *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(GroupByDestructor *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

Class_00731044 *Class_00731044::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00731054::vftable, (GroupByDeleting *)0, flags);
}

void Class_00731044::destruct()
{
    destruct_array(this, &Class_00731054::vftable, (GroupByRelease *)0);
}

Class_00731054 *Class_00731054::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, (GroupByDestructor *)0, flags);
}

void Class_00731044::FUN_004964a0(int size, int grow, int release)
{
    if (grow != -1)
        grow_by = grow;
    if (size == 0 && release) {
        remove_all(this, *(GroupByDeleting **)&elements);
        return;
    }
    resize(this, *(GroupByRelease **)&elements, size, -1, 0);
}

int Class_00731044::FUN_004957c0(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all(this, elements);
    for (int i = 0; i < count; i++) {
        Type_004957c0 group;
        read_value(stream, group.field_0);
        read_array(stream, group.objects);
        int index = this->count;
        FUN_004964a0(index + 1, -1, 1);
        Type_004957c0 *to = &elements[index];
        to->field_0 = group.field_0;
        copy_array(&to->objects, &group.objects);
        destruct_array(&group.objects, &Class_0072b374::vftable, group.objects.elements);
    }
    return 1;
}

int Class_00731044::FUN_004959b0(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        const Type_004957c0 &group = elements[i];
        write_value(stream, group.field_0);
        if (!((OrderArray &)group.objects).FUN_00404720(stream))
            stream->status = STATUS_MISUSE;
    }
    return 1;
}

// Whether an object is of a kind
static __forceinline int is_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

// The level a vehicle's part is in
static __forceinline int level_of(CActive *vehicle)
{
    return vehicle->player_part()->get_level_index();
}

// A group emptied: its objects let go of, its room kept
template <class Release>
static __forceinline void forget(OrderArray *objects, Release *)
{
    if (objects->count > 0) {
        CountedObject **gone = (CountedObject **)objects->elements;
        for (int count = objects->count; count; count--, gone++)
            Release::let_go(gone);
        objects->count = 0;
    }
}

// A group as this function has it made and let go of: by calls
struct GroupByCalls {
    __forceinline GroupByCalls()
    {
        field_4.FUN_00486b20();
        field_0 = -1;
    }

    int field_0;
    OrderArray field_4;
};

static __forceinline void destruct_elements(GroupByCalls *elements, int count)
{
    for (; count; count--, elements++)
        ((Type_004957c0 *)elements)->deleting_destructor(0);
}

// A vehicle a building made put in the group its kind goes to; a group in
// another level or of buildings starts again
void GameInterface::FUN_004907c0(CActive *vehicle, Building *building)
{
    if (!vehicle || !building)
        return;
    int kind = vehicle->FUN_004769d0();
    int place = FUN_00490cf0(building);
    if (place == -1)
        return;
    int entry = FUN_00490d20(kind, &field_e8.elements[place]);
    if (entry == -1)
        return;
    int group = field_e8.elements[place].field_4.elements[entry].field_4;
    if (group == -1)
        return;
    if (group >= groups.count) {
        resize(&groups, *(GroupByCalls **)&groups.elements, group + 1, -1, 1);
        int &level = groups.elements[group].field_0;
        level = level_of(vehicle);
    }
    Type_004957c0 *now = &groups.elements[group];
    if (now->field_0 != level_of(vehicle)) {
        forget(&now->objects, (ByDeleting *)0);
        int &level = groups.elements[group].field_0;
        level = level_of(vehicle);
        if ((field_38 & 0xffff) == group)
            field_38 = -1;
    }
    if (groups.elements[group].objects.count > 0
        && (is_kind(groups.elements[group].objects.elements[0], OBJECT_BUILDING)
            || is_kind(groups.elements[group].objects.elements[0], 0x40101))) {
        forget(&groups.elements[group].objects, (ByDestructor *)0);
        if ((field_38 & 0xffff) == group)
            field_38 = -1;
    }
    add(&groups.elements[group].objects, vehicle);
    if ((field_38 & 0xffff) == group && groups.elements[group].objects.count > 1
        && ((CActive *)groups.elements[group].objects.elements[0])->FUN_0049bd90_s295()) {
        if (level_of(vehicle) == level_index) {
            FUN_00489e10(0);
            PlayerPart *own = part;
            if (vehicle->player_part() == own)
                FUN_0047fed0(vehicle, 1, level_index);
            FUN_00489f80(1, 0, 0);
            field_38 = group - 0x10000;
        } else
            FUN_0047fed0(vehicle, 0, level_of(vehicle));
    }
}

// --- the commands ---------------------------------------------------------------

MenuCommand *MenuCommand::deleting_destructor(unsigned flags)
{
    this->~MenuCommand();
    if (flags & 1)
        deallocate(this);
    return this;
}

SelectionCommandArray *SelectionCommandArray::construct(Order order)
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &Class_00731168::vftable);
    field_14 = order;
    return this;
}

void SelectionCommandArray::destruct()
{
    destruct_array(this, &Class_00731158::vftable, elements);
}

SelectionCommandArray *SelectionCommandArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &Class_00731158::vftable, elements, flags);
}

int SelectionCommandArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    if (elements) {
        MenuCommand *gone = elements;
        for (int left = this->count; left; left--, gone++)
            gone->deleting_destructor(0);
        deallocate(elements);
        elements = 0;
    }
    this->count = room = 0;
    for (int i = 0; i < count; i++) {
        MenuCommand command;
        command.command_type = 2;
        command.field_4 = 0;
        command.field_8 = 0;
        command.field_c = 0;
        command.field_10 = 0;
        command.field_18 = 0;
        command.field_20 = -1;
        read_value(stream, command.command_type);
        read_value(stream, command.field_4);
        read_value(stream, command.field_8);
        read_value(stream, command.field_c);
        read_value(stream, command.field_10);
        read_wide_string(stream, &command.command_name);
        read_value(stream, command.field_18);
        read_wide_string(stream, &command.field_1c);
        read_value(stream, command.field_20);
        read_wide_string(stream, &command.field_24);
        int index = this->count;
        FUN_0047a580(index + 1, -1, 1);
        MenuCommand *to = &elements[index];
        to->command_type = command.command_type;
        to->field_4 = command.field_4;
        to->field_8 = command.field_8;
        to->field_c = command.field_c;
        to->field_10 = command.field_10;
        share(to->command_name, command.command_name);
        to->field_18 = command.field_18;
        share(to->field_1c, command.field_1c);
        to->field_20 = command.field_20;
        share(to->field_24, command.field_24);
    }
    return 1;
}

// A text written: its length and its characters, 0 without any
static __forceinline void write_name(Stream *stream, const WCHAR *text)
{
    if (text) {
        int length = wcslen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length * sizeof(WCHAR));
    } else
        write_value(stream, 0);
}

int SelectionCommandArray::FUN_004954a0(Stream *stream)
{
    write_size(this, stream);
    for (int i = 0; i < count; i++) {
        const MenuCommand &command = elements[i];
        write_value(stream, command.command_type);
        write_value(stream, command.field_4);
        write_value(stream, command.field_8);
        write_value(stream, command.field_c);
        write_value(stream, command.field_10);
        write_name(stream, command.command_name.buffer->text);
        write_value(stream, command.field_18);
        write_name(stream, command.field_1c.buffer->text);
        write_value(stream, command.field_20);
        write_name(stream, command.field_24.buffer->text);
    }
    return 1;
}

extern "C" int __stdcall FUN_00495e00(const MenuCommand *a, const MenuCommand *b)
{
    if (a->command_type == b->command_type && a->field_20 == b->field_20)
        return a->field_18 < b->field_18;
    return a->field_20 < b->field_20;
}

// --- the voices -----------------------------------------------------------------

struct VoiceInline : Type_00497460 {
};

static __forceinline void destruct_elements(VoiceInline *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->field_0)
            elements->field_0->release_reference();
}

Type_00497460 *Type_00497460::deleting_destructor(unsigned flags)
{
    if (field_0)
        field_0->release_reference();
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_00731014 *Class_00731014::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, (VoiceInline *)0, flags);
}

void Class_00731014::FUN_004970f0(int size, int grow, int release)
{
    resize(this, *(VoiceInline **)&elements, size, grow, release);
}

// --- the commands put together --------------------------------------------------

// Let go of: the array's destructor out of line, and its objects by their
// holders' deleting destructor, their destructor or inline
struct SentOutside : Type_00497490 {
    __forceinline void destroy()
    {
        field_4.destruct();
        if (field_0)
            field_0->give_up();
    }
};
struct SentByDeleting : Type_00497490 {
    __forceinline void destroy()
    {
        destruct_array(&field_4, &Class_0072bce4::vftable, (Type_00404820 *)0);
        if (field_0)
            field_0->give_up();
    }
};
struct SentByDestructor : Type_00497490 {
    __forceinline void destroy()
    {
        destruct_array(&field_4, &Class_0072bce4::vftable, (Destructed *)0);
        if (field_0)
            field_0->give_up();
    }
};

static __forceinline void destruct_elements(SentOutside *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(SentByDeleting *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(SentByDestructor *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

Type_00497490 *Type_00497490::deleting_destructor(unsigned flags)
{
    destruct_array(&field_4, &Class_0072bce4::vftable, field_4.elements);
    let_go(field_0);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_00731148 *Class_00731148::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, (SentByDeleting *)0, flags);
}

Type_00497490 *Class_00731148::FUN_00496c40(int index)
{
    return &elements[index];
}

void Class_00731148::FUN_00497550(int size, int grow, int release)
{
    if (grow != -1)
        grow_by = grow;
    if (size == 0 && release) {
        remove_all(this, *(SentOutside **)&elements);
        return;
    }
    resize(this, *(SentByDestructor **)&elements, size, -1, 0);
}

// The commands themselves: an element, as every array of pointers has it
UnitCommand **CommandArray::FUN_004961d0(int index)
{
    return &elements[index];
}

// --- an object's panel (src/pages.h) --------------------------------------------

Type_00780ee4 *Type_00780ee4::deleting_destructor(unsigned flags)
{
    destruct_array(&field_8, &Class_0072b6b0::vftable, field_8.elements);
    let_go(field_0);
    if (flags & 1)
        deallocate(this);
    return this;
}

// --- words ----------------------------------------------------------------------

WordArray *WordArray::deleting_destructor(unsigned flags)
{
    return delete_array(this, &vftable, elements, flags);
}

void WordArray::FUN_00496090(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

static __forceinline void add(Class_00732674 *array, int word)
{
    int index = array->count;
    array->FUN_00496090(index + 1, -1, 1);
    array->elements[index] = word;
}

Class_00732674 *Class_00732674::construct()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_00732674 *Class_00732674::deleting_destructor(unsigned flags)
{
    return delete_array(this, &WordArray::vftable, elements, flags);
}

int Class_00732674::FUN_00495cd0(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        grow_by = grow;
    remove_all(this, elements);
    for (int i = 0; i < count; i++) {
        int word;
        read_value(stream, word);
        add(this, word);
    }
    return 1;
}

int Class_00732674::FUN_00495d90(Stream *stream)
{
    write_word(stream, count);
    write_word(stream, grow_by);
    for (int i = 0; i < count; i++)
        write_word(stream, elements[i]);
    return 1;
}

// --- a list's slot --------------------------------------------------------------

int ListSlot::FUN_00497040(Stream *stream)
{
    BYTE there;
    read_value(stream, there);
    if (there) {
        OrderArray *made = new_array((OrderArray *)0);
        array = (ObjectArray *)made;
        made->FUN_004045d0(stream);
    }
    return 1;
}

int ListSlot::FUN_004970b0(Stream *stream)
{
    write_value(stream, (BYTE)(array != 0));
    if (array)
        array->FUN_00474150(stream);
    return 1;
}

// --- a held object ----------------------------------------------------------------

extern "C" void __fastcall FUN_00497010(CountedObject **element)
{
    let_go(*element);
}

// --- a look's states (src/window.h) ------------------------------------------------

int Class_0073c890::FUN_00494e60()
{
    if (!field_4)
        return -1;
    return *field_4;
}

int Class_0073c89c::FUN_004961e0(WORD state, Class_0073c894 **out)
{
    Entry *entry = this->entry(state);
    if (!entry)
        return 0;
    Class_0073c894 *old = *out;
    *out = entry->field_c;
    if (*out)
        (*out)->more();
    if (old)
        old->less();
    return 1;
}

// A command as the array has it made: of the type 2, without a key
static __forceinline void construct_elements(MenuCommand *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements) {
            elements->command_name.buffer = 0;
            elements->command_name.init();
            elements->field_1c.buffer = 0;
            elements->field_1c.init();
            elements->field_24.buffer = 0;
            elements->field_24.init();
            elements->command_type = 2;
            elements->field_4 = 0;
            elements->field_8 = 0;
            elements->field_c = 0;
            elements->field_10 = 0;
            elements->field_18 = 0;
            elements->field_20 = -1;
        }
}

void SelectionCommandArray::FUN_0047a580(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}
