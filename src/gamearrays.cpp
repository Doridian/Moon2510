// The game object's arrays (src/interface.h): the groups, the buildings and
// the groups their vehicles go to, the commands what's selected can be given.
// How each is made, resized, saved, read and let go of, out of line; and what
// the linker left here of the functions every file shares: the arrays of
// words, a held object let go of, a look's states.
#include <windows.h>
#include <string.h>
#include "game.h"
#include "window.h"
#include "production.h"
#include "resize.h"
#include "setsize.h"
#include "script.h"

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
class Class_00731074 { public: static const Vftable vftable; };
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
    for (; count--; elements++)
        if (elements->field_0)
            elements->field_0->FUN_0040bb50();
}

static __forceinline void destruct_elements(Destructed *elements, int count)
{
    for (; count--; elements++)
        FUN_00497010(&elements->field_0);
}

// Words (vtable 0x732674, 0x14 bytes; its base 0x731084), saved as they are
class __declspec(novtable) Class_00732674 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00495cd0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_00495d90(Class_0073d078 *stream);   // written to one
    virtual Class_00732674 *FUN_004a5360(unsigned flags);  // the deleting destructor

    void FUN_00496090(int size, int grow, int release);     // Class_00731084's

    int *field_4;                       // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// What the elements are let go of by
static __forceinline void destruct_elements(Type_004957c0 *elements, int count)
{
    for (; count--; elements++)
        elements->FUN_00497350(0);
}

static __forceinline void destruct_elements(Type_00490760 *elements, int count)
{
    for (; count--; elements++)
        elements->FUN_004973f0(0);
}

static __forceinline void destruct_elements(Type_0047ae00 *elements, int count)
{
    for (; count--; elements++)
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
    for (; count--; elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(InlineEntry *elements, int count)
{
    for (; count--; elements++)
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
    for (; count--; to++, from++)
        *to = *from;
}

static __forceinline void hold_elements(Class_0073d150 **to, Class_0073d150 **from, int count)
{
    while (count--)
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
    read_word(stream, &count);
    read_word(stream, &grow);
    if (grow != -1)
        field_10 = grow;
    remove_all(this, field_4);
    for (int i = 0; i < count; i++) {
        Type_00490d20 pair;
        read_word(stream, &pair.field_0);
        read_word(stream, &pair.field_4);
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
    for (; count--; elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(GroupByRelease *elements, int count)
{
    for (; count--; elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(GroupByDestructor *elements, int count)
{
    for (; count--; elements++)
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
        for (int left = field_8; left--; gone++)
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
        FUN_006ff0e0(stream, &command.field_14);
        read_value(stream, command.field_18);
        FUN_006ff0e0(stream, &command.field_1c);
        read_value(stream, command.field_20);
        FUN_006ff0e0(stream, &command.field_24);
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
static __forceinline void write_name(Class_0073d078 *stream, const char *text)
{
    if (text) {
        int length = strlen(text);
        write_value(stream, length);
        if (length)
            write_bytes(stream, text, length);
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

int Class_00732674::FUN_00495cd0(Class_0073d078 *stream)
{
    int count = 0;
    int grow = 0;
    read_word(stream, &count);
    read_word(stream, &grow);
    if (grow != -1)
        field_10 = grow;
    remove_all(this, field_4);
    for (int i = 0; i < count; i++) {
        int word;
        read_word(stream, &word);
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
