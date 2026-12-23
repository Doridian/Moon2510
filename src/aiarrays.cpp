// The arrays of what the computer player has ordered in a level (src/ai.h):
// their streams, destructors and the elements' own functions.
#include <windows.h>
#include <string.h>
#include "ai.h"
#include "part.h"
#include "unit.h"
#include "serial.h"
#include "arrays.h"

// --- the elements -------------------------------------------------------------

template <class T>
static __forceinline void destroy_elements(T *elements, int count)
{
    for (; count; count--, elements++)
        elements->~T();
}

// A slot's object read from a stream: the one it held let go of first
static __forceinline void read_held(Class_0073d078 *stream, Class_0073d150 *&slot)
{
    if (slot)
        slot->give_up();
    slot = 0;
    stream->FUN_006ef240(&slot);
}

// One added at an array's end
template <class A, class E>
static __forceinline void add_element(A *array, const E &entry)
{
    int index = array->field_8;
    array->resize(index + 1);
    array->field_4[index] = entry;
}

// The deleting destructors, out of line
template <class T>
static __forceinline T *delete_element(T *element, unsigned flags)
{
    element->~T();
    if (flags & 1)
        FUN_0071e2bc(element);
    return element;
}

Type_0058f070 *Type_0058f070::FUN_00590080(unsigned flags)
{
    return delete_element(this, flags);
}

Type_0058f470 *Type_0058f470::FUN_00590100(unsigned flags)
{
    return delete_element(this, flags);
}

Type_0058f7a0 *Type_0058f7a0::FUN_004393f0(unsigned flags)
{
    return delete_element(this, flags);
}

void Type_0058f7a0::FUN_0058ff90()
{
    this->~Type_0058f7a0();
}

Type_0058f070 &Type_0058f070::FUN_0058fff0(const Type_0058f070 &other)
{
    *this = other;
    return *this;
}

Type_0058f470 &Type_0058f470::FUN_0058fda0(const Type_0058f470 &other)
{
    *this = other;
    return *this;
}

// --- the arrays' destructors ----------------------------------------------------

template <class A, class Template>
static __forceinline void destruct_held(A *array, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->field_4) {
        destroy_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

void Class_0073ab80::FUN_0058f6f0()
{
    destruct_held(this, (Class_0073abd0 *)0);
}

void Class_0073ab60::FUN_0058fa70()
{
    destruct_held(this, (Class_0073abf0 *)0);
}

template <class A, class Template>
static __forceinline void destruct_plain(A *array, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->field_4) {
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

void Class_0073ab70::FUN_0058f770()
{
    destruct_plain(this, (Class_0073abe0 *)0);
}

// The same for arrays of references
template <class A, class Template>
static __forceinline void destruct_references(A *array, const Template *)
{
    set_vftable(array, &Template::vftable);
    if (array->field_4) {
        give_up_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

void Class_0073ab50::FUN_0058ed40()
{
    destruct_references(this, (Class_0073ac00 *)0);
}

void Class_00733c50::FUN_0058f350()
{
    destruct_references(this, (Class_00733ca0 *)0);
}

void Class_00733c60::FUN_0058f3e0()
{
    destruct_references(this, (Class_00733c90 *)0);
}

// The array template's own deleting destructors, by its element
template <class A>
static __forceinline A *delete_if(A *array, unsigned flags)
{
    if (flags & 1)
        FUN_0071e2bc(array);
    return array;
}

Class_0073ab50 *Class_0073ab50::FUN_0058fb30(unsigned flags)
{
    destruct_references(this, (Class_0073ac00 *)0);
    return delete_if(this, flags);
}

Class_0073aba0 *Class_0073aba0::FUN_0058fbc0(unsigned flags)
{
    destruct_held(this, (Class_0073abb0 *)0);
    return delete_if(this, flags);
}

Class_0073ab90 *Class_0073ab90::FUN_0058fc50(unsigned flags)
{
    destruct_held(this, (Class_0073abc0 *)0);
    return delete_if(this, flags);
}

Class_0073ab80 *Class_0073ab80::FUN_0058fd10(unsigned flags)
{
    destruct_held(this, (Class_0073abd0 *)0);
    return delete_if(this, flags);
}

Class_0073ab70 *Class_0073ab70::FUN_0058fe10(unsigned flags)
{
    destruct_plain(this, (Class_0073abe0 *)0);
    return delete_if(this, flags);
}

Class_0073ab60 *Class_0073ab60::FUN_0058fe50(unsigned flags)
{
    destruct_held(this, (Class_0073abf0 *)0);
    return delete_if(this, flags);
}

// --- the arrays' streams --------------------------------------------------------

// An element destroyed by its deleting destructor, its flags 0
static __forceinline void delete_out_of_line(Type_0058f7a0 *element)
{
    element->FUN_004393f0(0);
}
static __forceinline void delete_out_of_line(Type_0058edd0 *element)
{
    ((Type_00404820 *)element)->FUN_00404820(0);
}
static __forceinline void delete_out_of_line(Type_0058f070 *element)
{
    element->FUN_00590080(0);
}
static __forceinline void delete_out_of_line(Type_0058f470 *element)
{
    element->FUN_00590100(0);
}

template <class T>
static __forceinline void delete_elements(T *elements, int count)
{
    for (; count; count--, elements++)
        delete_out_of_line(elements);
}

// How many there are, and the step, read; what the array held is given back
template <class A>
static __forceinline void read_start(A *array, Class_0073d078 *stream, int &count, int &grow)
{
    count = 0;
    grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    if (grow != -1)
        array->field_10 = grow;
    if (array->field_4) {
        delete_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    array->field_8 = array->field_c = 0;
}

int Class_0073aba0::FUN_0058e2d0(Class_0073d078 *stream)
{
    int count, grow;
    read_start(this, stream, count, grow);
    for (int i = 0; i < count; i++) {
        Type_0058edd0 entry;
        read_held(stream, entry.field_0);
        if (!((Type_004127b0 *)&entry.field_4)->FUN_006ff8e0(stream))
            stream->field_8 = STATUS_MISUSE;
        read_value(stream, entry.field_c);
        add_element(this, entry);
    }
    return 1;
}

int Class_0073aba0::FUN_0058e470(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        const Element &entry = field_4[i];
        stream->FUN_006ef0b0(entry.field_0);
        if (!((Type_004127b0 *)&entry.field_4)->FUN_006ff930(stream))
            stream->field_8 = STATUS_MISUSE;
        write_value(stream, entry.field_c);
    }
    return 1;
}

int Class_0073ab90::FUN_0058e530(Class_0073d078 *stream)
{
    int count, grow;
    read_start(this, stream, count, grow);
    for (int i = 0; i < count; i++) {
        Type_0058f070 entry;
        read_held(stream, entry.field_0);
        read_value(stream, entry.field_4);
        read_value(stream, entry.field_8);
        read_value(stream, entry.field_c);
        read_held(stream, entry.field_10);
        read_value(stream, entry.field_14);
        add_element(this, entry);
    }
    return 1;
}

int Class_0073ab90::FUN_0058e780(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        const Element &entry = field_4[i];
        stream->FUN_006ef0b0(entry.field_0);
        write_value(stream, entry.field_4);
        write_value(stream, entry.field_8);
        write_value(stream, entry.field_c);
        stream->FUN_006ef0b0(entry.field_10);
        write_value(stream, entry.field_14);
    }
    return 1;
}

int Class_0073ab80::FUN_0058e880(Class_0073d078 *stream)
{
    int count, grow;
    read_start(this, stream, count, grow);
    for (int i = 0; i < count; i++) {
        Type_0058f470 entry;
        read_value(stream, entry.field_0);
        read_value(stream, entry.field_4);
        read_value(stream, entry.field_8);
        read_held(stream, entry.field_c);
        read_value(stream, entry.field_10);
        read_value(stream, entry.field_14);
        read_value(stream, entry.field_18);
        read_value(stream, entry.field_1c);
        add_element(this, entry);
    }
    return 1;
}

int Class_0073ab80::FUN_0058eaa0(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        const Element &entry = field_4[i];
        write_value(stream, entry.field_0);
        write_value(stream, entry.field_4);
        write_value(stream, entry.field_8);
        stream->FUN_006ef0b0(entry.field_c);
        write_value(stream, entry.field_10);
        write_value(stream, entry.field_14);
        write_value(stream, entry.field_18);
        write_value(stream, entry.field_1c);
    }
    return 1;
}

int Class_0073ab70::FUN_0058eca0(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        const Element &entry = field_4[i];
        write_value(stream, entry.field_4);
        write_value(stream, entry.field_0);
    }
    return 1;
}

int Class_0073ab60::FUN_00438510(Class_0073d078 *stream)
{
    int count, grow;
    read_start(this, stream, count, grow);
    for (int i = 0; i < count; i++) {
        Type_0058f7a0 entry;
        read_held(stream, entry.field_0);
        read_held(stream, entry.field_4);
        add_element(this, entry);
    }
    return 1;
}

int Class_0073ab60::FUN_00438710(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        const Element &entry = field_4[i];
        stream->FUN_006ef0b0(entry.field_0);
        stream->FUN_006ef0b0(entry.field_4);
    }
    return 1;
}
