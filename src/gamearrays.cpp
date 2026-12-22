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

#pragma inline_depth(255)

// The arrays' bases, by their vtables, which their destructors store
class __declspec(novtable) Class_00731054 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00731054 *FUN_00496d20(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Type_004957c0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};
class __declspec(novtable) Class_00731074 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00731074 *FUN_00496dd0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Type_00490760 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};
class Class_00731158 { public: static const Vftable vftable; };
class Class_00731168 { public: static const Vftable vftable; };

template <class A, class T>
static __forceinline A *delete_array(A *array, const Vftable *base, T *elements, unsigned flags)
{
    destruct_array(array, base, elements);
    if (flags & 1)
        FUN_0071e2bc(array);
    return array;
}

// Objects held as their holders let go of them: by 0x40bb50, and by the
// holder's destructor, 0x497010
struct ReleasedOutside {
    Class_0073d150 *field_0;
};
struct Destructed {
    Class_0073d150 *field_0;
};

static __forceinline void destruct_elements(ReleasedOutside *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->field_0)
            elements->field_0->FUN_0040bb50();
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
        elements->FUN_00497350(0);
}

static __forceinline void destruct_elements(Type_00490760 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_004973f0(0);
}

static __forceinline void destruct_elements(Type_0047ae00 *elements, int count)
{
    for (; count; count--, elements++)
        elements->~Type_0047ae00();
}

// The same inline
struct InlineEntry : Type_00490760 {
};

// And with the array's destructor alone out of line
struct OutsideEntry : Type_00490760 {
    __forceinline void destroy()
    {
        field_4.FUN_00496470();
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
    int index = array->field_8;
    array->FUN_00496290(index + 1, -1, 1);
    array->field_4[index] = pair;
}

// An array read by its slot; where it can't be, the stream's status says so
static __forceinline void read_array(Class_0073d078 *stream, Class_00731138 &array)
{
    Class_00731138 *slots = &array;
    if (!slots->FUN_004956d0(stream))
        stream->field_8 = STATUS_MISUSE;
}

static __forceinline void read_array(Class_0073d078 *stream, Class_0072b384 &array)
{
    Class_0072b384 *slots = &array;
    if (!slots->FUN_004045d0(stream))
        stream->field_8 = STATUS_MISUSE;
}

// An object held in place of another, asked for again once it's stored
static __forceinline void hold_from(Class_0073d150 *&slot, Class_0073d150 *const &object)
{
    Class_0073d150 *old = slot;
    slot = object;
    if (object)
        ++object->field_8;
    release(old);
}

// MFC's CopyElements, and the same of objects, which are held
static __forceinline void copy_elements(Type_00490d20 *to, const Type_00490d20 *from, int count)
{
    for (; count; count--, to++, from++)
        *to = *from;
}

static __forceinline void hold_elements(Class_0073d150 **to, Class_0073d150 **from, int count)
{
    for (; count; count--)
        hold(*to++, *from++);
}

// An array set to another's elements
static __forceinline void copy_array(Class_00731138 *to, const Class_00731138 *from)
{
    to->FUN_00496290(from->field_8, -1, 1);
    copy_elements(to->field_4, from->field_4, from->field_8);
}

static __forceinline void copy_array(Class_0072b384 *to, const Class_0072b384 *from)
{
    to->FUN_0056cee0(from->field_8, -1, 1);
    hold_elements(to->field_4, from->field_4, from->field_8);
}

// --- a building's groups --------------------------------------------------------

Class_00731138 *Class_00731138::FUN_00490700()
{
    construct_array(this);
    return this;
}

void Class_00731138::FUN_00496470()
{
    destroy();
}

Class_00731138 *Class_00731138::FUN_00490720(unsigned flags)
{
    return delete_array(this, &Class_00731064::vftable, field_4, flags);
}

void Class_00731138::FUN_00496290(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

int Class_00731138::FUN_004956d0(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    remove_all(this, field_4);
    for (int i = 0; i < count; i++) {
        Type_00490d20 pair;
        read_value(stream, pair.field_0);
        read_value(stream, pair.field_4);
        add(this, pair);
    }
    return 1;
}

// --- the buildings and their groups ---------------------------------------------

void Type_00490760::FUN_00490760()
{
    destroy();
}

Type_00490760 *Type_00490760::FUN_004973f0(unsigned flags)
{
    destroy();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00731034 *Class_00731034::FUN_0047bb00(unsigned flags)
{
    return delete_array(this, &Class_00731074::vftable, (InlineEntry *)0, flags);
}

Class_00731074 *Class_00731074::FUN_00496dd0(unsigned flags)
{
    return delete_array(this, &vftable, (InlineEntry *)0, flags);
}

void Class_00731034::FUN_00496b70()
{
    destruct_array(this, &Class_00731074::vftable, (InlineEntry *)0);
}

void Class_00731034::FUN_00496850(int size, int grow, int release)
{
    if (grow != -1)
        field_10 = grow;
    if (size == 0 && release) {
        remove_all(this, *(OutsideEntry **)&field_4);
        return;
    }
    resize(this, *(InlineEntry **)&field_4, size, -1, 0);
}

int Class_00731034::FUN_00495a60(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    remove_all(this, field_4);
    for (int i = 0; i < count; i++) {
        Type_00490760 entry;
        stream->FUN_006ef240(&entry.field_0);
        read_array(stream, entry.field_4);
        int index = field_8;
        FUN_00496850(index + 1, -1, 1);
        Type_00490760 *to = &field_4[index];
        hold_from(to->field_0, entry.field_0);
        copy_array(&to->field_4, &entry.field_4);
        entry.destroy();
    }
    return 1;
}

int Class_00731034::FUN_00495c30(Class_0073d078 *stream)
{
    write_size(this, stream);
    for (int i = 0; i < field_8; i++) {
        Type_00490760 *entry = &field_4[i];
        stream->FUN_006ef0b0(entry->field_0);
        if (!entry->field_4.FUN_004d1c80(stream))
            stream->field_8 = STATUS_MISUSE;
    }
    return 1;
}

// --- the groups -----------------------------------------------------------------

Type_004957c0 *Type_004957c0::FUN_00497350(unsigned flags)
{
    destruct_array(&field_4, &Class_0072b374::vftable, field_4.field_4);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// A group let go of, its objects by their holders' deleting destructor, by
// the release out of line, and by the holders' destructor
struct GroupByDeleting : Type_004957c0 {
    __forceinline void destroy()
    {
        destruct_array(&field_4, &Class_0072b374::vftable, (Type_00404820 *)0);
    }
};
struct GroupByRelease : Type_004957c0 {
    __forceinline void destroy()
    {
        destruct_array(&field_4, &Class_0072b374::vftable, (ReleasedOutside *)0);
    }
};
struct GroupByDestructor : Type_004957c0 {
    __forceinline void destroy()
    {
        destruct_array(&field_4, &Class_0072b374::vftable, (Destructed *)0);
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

Class_00731044 *Class_00731044::FUN_0047ba50(unsigned flags)
{
    return delete_array(this, &Class_00731054::vftable, (GroupByDeleting *)0, flags);
}

void Class_00731044::FUN_004967b0()
{
    destruct_array(this, &Class_00731054::vftable, (GroupByRelease *)0);
}

Class_00731054 *Class_00731054::FUN_00496d20(unsigned flags)
{
    return delete_array(this, &vftable, (GroupByDestructor *)0, flags);
}

void Class_00731044::FUN_004964a0(int size, int grow, int release)
{
    if (grow != -1)
        field_10 = grow;
    if (size == 0 && release) {
        remove_all(this, *(GroupByDeleting **)&field_4);
        return;
    }
    resize(this, *(GroupByRelease **)&field_4, size, -1, 0);
}

int Class_00731044::FUN_004957c0(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    remove_all(this, field_4);
    for (int i = 0; i < count; i++) {
        Type_004957c0 group;
        read_value(stream, group.field_0);
        read_array(stream, group.field_4);
        int index = field_8;
        FUN_004964a0(index + 1, -1, 1);
        Type_004957c0 *to = &field_4[index];
        to->field_0 = group.field_0;
        copy_array(&to->field_4, &group.field_4);
        destruct_array(&group.field_4, &Class_0072b374::vftable, group.field_4.field_4);
    }
    return 1;
}

int Class_00731044::FUN_004959b0(Class_0073d078 *stream)
{
    write_size(this, stream);
    for (int i = 0; i < field_8; i++) {
        const Type_004957c0 &group = field_4[i];
        write_value(stream, group.field_0);
        if (!((Class_0072b384 &)group.field_4).FUN_00404720(stream))
            stream->field_8 = STATUS_MISUSE;
    }
    return 1;
}

// Whether an object is of a kind
static __forceinline int is_kind(Class_0073d150 *object, unsigned kind)
{
    return (object->FUN_00404110() & kind) == kind;
}

// The level a vehicle's part is in
static __forceinline int level_of(Class_0072b6fc *vehicle)
{
    return vehicle->FUN_00477690()->FUN_004c82c0();
}

// A group emptied: its objects let go of, its room kept
template <class Release>
static __forceinline void forget(Class_0072b384 *objects, Release *)
{
    if (objects->field_8 > 0) {
        Class_0073d150 **gone = (Class_0073d150 **)objects->field_4;
        for (int count = objects->field_8; count; count--, gone++)
            Release::let_go(gone);
        objects->field_8 = 0;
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
    Class_0072b384 field_4;
};

static __forceinline void destruct_elements(GroupByCalls *elements, int count)
{
    for (; count; count--, elements++)
        ((Type_004957c0 *)elements)->FUN_00497350(0);
}

// A vehicle a building made put in the group its kind goes to; a group in
// another level or of buildings starts again
void Class_00730f90::FUN_004907c0(Class_0072b6fc *vehicle, Class_0072c744 *building)
{
    if (!vehicle || !building)
        return;
    int kind = vehicle->FUN_004769d0();
    int place = FUN_00490cf0(building);
    if (place == -1)
        return;
    int entry = FUN_00490d20(kind, &field_e8.field_4[place]);
    if (entry == -1)
        return;
    int group = field_e8.field_4[place].field_4.field_4[entry].field_4;
    if (group == -1)
        return;
    if (group >= field_24.field_8) {
        resize(&field_24, *(GroupByCalls **)&field_24.field_4, group + 1, -1, 1);
        int &level = field_24.field_4[group].field_0;
        level = level_of(vehicle);
    }
    Type_004957c0 *now = &field_24.field_4[group];
    if (now->field_0 != level_of(vehicle)) {
        forget(&now->field_4, (ByDeleting *)0);
        int &level = field_24.field_4[group].field_0;
        level = level_of(vehicle);
        if ((field_38 & 0xffff) == group)
            field_38 = -1;
    }
    if (field_24.field_4[group].field_4.field_8 > 0
        && (is_kind(field_24.field_4[group].field_4.field_4[0], 0x10101)
            || is_kind(field_24.field_4[group].field_4.field_4[0], 0x40101))) {
        forget(&field_24.field_4[group].field_4, (ByDestructor *)0);
        if ((field_38 & 0xffff) == group)
            field_38 = -1;
    }
    add(&field_24.field_4[group].field_4, vehicle);
    if ((field_38 & 0xffff) == group && field_24.field_4[group].field_4.field_8 > 1
        && ((Class_0072b6fc *)field_24.field_4[group].field_4.field_4[0])->FUN_0049bd90_s295()) {
        if (level_of(vehicle) == field_1c) {
            FUN_00489e10(0);
            if (field_8 == vehicle->FUN_00477690())
                FUN_0047fed0(vehicle, 1, field_1c);
            FUN_00489f80(1, 0, 0);
            field_38 = group - 0x10000;
        } else
            FUN_0047fed0(vehicle, 0, level_of(vehicle));
    }
}

// --- the commands ---------------------------------------------------------------

Type_0047ae00 *Type_0047ae00::FUN_0047ae00(unsigned flags)
{
    this->~Type_0047ae00();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00731024 *Class_00731024::FUN_00495e50(Order order)
{
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    set_vftable(this, &Class_00731168::vftable);
    field_14 = order;
    return this;
}

void Class_00731024::FUN_00495fe0()
{
    destruct_array(this, &Class_00731158::vftable, field_4);
}

Class_00731024 *Class_00731024::FUN_00496c60(unsigned flags)
{
    return delete_array(this, &Class_00731158::vftable, field_4, flags);
}

int Class_00731024::FUN_004951f0(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        Type_0047ae00 *gone = field_4;
        for (int left = field_8; left; left--, gone++)
            gone->FUN_0047ae00(0);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_8 = field_c = 0;
    for (int i = 0; i < count; i++) {
        Type_0047ae00 command;
        command.field_0 = 2;
        command.field_4 = 0;
        command.field_8 = 0;
        command.field_c = 0;
        command.field_10 = 0;
        command.field_18 = 0;
        command.field_20 = -1;
        read_value(stream, command.field_0);
        read_value(stream, command.field_4);
        read_value(stream, command.field_8);
        read_value(stream, command.field_c);
        read_value(stream, command.field_10);
        LS_00716a40(stream, &command.field_14);
        read_value(stream, command.field_18);
        LS_00716a40(stream, &command.field_1c);
        read_value(stream, command.field_20);
        LS_00716a40(stream, &command.field_24);
        int index = field_8;
        FUN_0047a580(index + 1, -1, 1);
        Type_0047ae00 *to = &field_4[index];
        to->field_0 = command.field_0;
        to->field_4 = command.field_4;
        to->field_8 = command.field_8;
        to->field_c = command.field_c;
        to->field_10 = command.field_10;
        share(to->field_14, command.field_14);
        to->field_18 = command.field_18;
        share(to->field_1c, command.field_1c);
        to->field_20 = command.field_20;
        share(to->field_24, command.field_24);
    }
    return 1;
}

// A text written: its length and its characters, 0 without any
static __forceinline void write_name(Class_0073d078 *stream, const WCHAR *text)
{
    if (text) {
        int length = wcslen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length * sizeof(WCHAR));
    } else
        write_value(stream, 0);
}

int Class_00731024::FUN_004954a0(Class_0073d078 *stream)
{
    write_size(this, stream);
    for (int i = 0; i < field_8; i++) {
        const Type_0047ae00 &command = field_4[i];
        write_value(stream, command.field_0);
        write_value(stream, command.field_4);
        write_value(stream, command.field_8);
        write_value(stream, command.field_c);
        write_value(stream, command.field_10);
        write_name(stream, command.field_14.field_0->field_c);
        write_value(stream, command.field_18);
        write_name(stream, command.field_1c.field_0->field_c);
        write_value(stream, command.field_20);
        write_name(stream, command.field_24.field_0->field_c);
    }
    return 1;
}

extern "C" int __stdcall FUN_00495e00(const Type_0047ae00 *a, const Type_0047ae00 *b)
{
    if (a->field_0 == b->field_0 && a->field_20 == b->field_20)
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
            elements->field_0->FUN_00675910();
}

Type_00497460 *Type_00497460::FUN_00497460(unsigned flags)
{
    if (field_0)
        field_0->FUN_00675910();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00731014 *Class_00731014::FUN_00496ea0(unsigned flags)
{
    return delete_array(this, &vftable, (VoiceInline *)0, flags);
}

void Class_00731014::FUN_004970f0(int size, int grow, int release)
{
    resize(this, *(VoiceInline **)&field_4, size, grow, release);
}

// --- the commands put together --------------------------------------------------

// Let go of: the array's destructor out of line, and its objects by their
// holders' deleting destructor, their destructor or inline
struct SentOutside : Type_00497490 {
    __forceinline void destroy()
    {
        field_4.FUN_00438f80();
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

Type_00497490 *Type_00497490::FUN_00497490(unsigned flags)
{
    destruct_array(&field_4, &Class_0072bce4::vftable, field_4.field_4);
    let_go(field_0);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00731148 *Class_00731148::FUN_00496f10(unsigned flags)
{
    return delete_array(this, &vftable, (SentByDeleting *)0, flags);
}

Type_00497490 *Class_00731148::FUN_00496c40(int index)
{
    return &field_4[index];
}

void Class_00731148::FUN_00497550(int size, int grow, int release)
{
    if (grow != -1)
        field_10 = grow;
    if (size == 0 && release) {
        remove_all(this, *(SentOutside **)&field_4);
        return;
    }
    resize(this, *(SentByDestructor **)&field_4, size, -1, 0);
}

// The commands themselves: an element, as every array of pointers has it
Class_0072dd94 **Class_0072bca8::FUN_004961d0(int index)
{
    return &field_4[index];
}

// --- an object's panel (src/pages.h) --------------------------------------------

Type_00780ee4 *Type_00780ee4::FUN_004972e0(unsigned flags)
{
    destruct_array(&field_8, &Class_0072b6b0::vftable, field_8.field_4);
    let_go(field_0);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- words ----------------------------------------------------------------------

Class_00731084 *Class_00731084::FUN_00495fa0(unsigned flags)
{
    return delete_array(this, &vftable, field_4, flags);
}

void Class_00731084::FUN_00496090(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

static __forceinline void add(Class_00732674 *array, int word)
{
    int index = array->field_8;
    array->FUN_00496090(index + 1, -1, 1);
    array->field_4[index] = word;
}

Class_00732674 *Class_00732674::FUN_004a5340()
{
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_00732674 *Class_00732674::FUN_004a5360(unsigned flags)
{
    return delete_array(this, &Class_00731084::vftable, field_4, flags);
}

int Class_00732674::FUN_00495cd0(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    remove_all(this, field_4);
    for (int i = 0; i < count; i++) {
        int word;
        read_value(stream, word);
        add(this, word);
    }
    return 1;
}

int Class_00732674::FUN_00495d90(Class_0073d078 *stream)
{
    write_word(stream, field_8);
    write_word(stream, field_10);
    for (int i = 0; i < field_8; i++)
        write_word(stream, field_4[i]);
    return 1;
}

// --- a list's slot --------------------------------------------------------------

int Type_00455890::FUN_00497040(Class_0073d078 *stream)
{
    BYTE there;
    read_value(stream, there);
    if (there) {
        Class_0072b384 *made = new_array((Class_0072b384 *)0);
        field_0 = (Class_0072bcd4 *)made;
        made->FUN_004045d0(stream);
    }
    return 1;
}

int Type_00455890::FUN_004970b0(Class_0073d078 *stream)
{
    write_value(stream, (BYTE)(field_0 != 0));
    if (field_0)
        field_0->FUN_00474150(stream);
    return 1;
}

// --- a held object ----------------------------------------------------------------

extern "C" void __fastcall FUN_00497010(Class_0073d150 **element)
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
static __forceinline void construct_elements(Type_0047ae00 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements) {
            elements->field_14.field_0 = 0;
            elements->field_14.init();
            elements->field_1c.field_0 = 0;
            elements->field_1c.init();
            elements->field_24.field_0 = 0;
            elements->field_24.init();
            elements->field_0 = 2;
            elements->field_4 = 0;
            elements->field_8 = 0;
            elements->field_c = 0;
            elements->field_10 = 0;
            elements->field_18 = 0;
            elements->field_20 = -1;
        }
}

void Class_00731024::FUN_0047a580(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}
