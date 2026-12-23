// The arrays of a building (src/building.h): how they're read and written,
// resized and let go of
#include <windows.h>
#include <string.h>
#include "arrays.h"
#include "building.h"
#include "research.h"

#pragma inline_depth(255)

// Their bases, by their vtables, which the destructors store
class Class_0072cd30 { public: static const Vftable vftable; };
class Class_0072cd40 { public: static const Vftable vftable; };
class Class_0072cd90 { public: static const Vftable vftable; };
class Class_0072cda0 { public: static const Vftable vftable; };
class Class_0072cdb0 { public: static const Vftable vftable; };

// --- the elements -------------------------------------------------------------

__forceinline void Type_00437b30::construct()
{
    field_0 = 0;
    field_10.field_4 = 0;
    field_10.field_10 = 0;
    field_10.field_c = 0;
    field_10.field_8 = 0;
    field_10.field_14 = FUN_004389c0;
    set_vftable(&field_10, &Class_0072cd70::vftable);
    field_4 = 0;
    field_8 = 0;
    field_c = 0;
}

__forceinline void Type_00437b30::destroy()
{
    destruct_array(&field_10, &Class_0072b6b0::vftable, field_10.field_4);
    ::let_go(field_0);
}

__forceinline void Type_00437b30::let_go()
{
    set_vftable(&field_10, &Class_0072b6b0::vftable);
    if (field_10.field_4) {
        FUN_005f0340(field_10.field_4, field_10.field_8);
        FUN_0071e2bc(field_10.field_4);
        field_10.field_4 = 0;
    }
    ((Class_0072b6b0 *)&field_10)->FUN_00431d00();
    ::let_go(field_0);
}

// The elements as those the out of line functions let go of
struct LetGo_00437b30 {
    Type_00437b30 element;
};

static __forceinline void destruct_elements(LetGo_00437b30 *elements, int count)
{
    for (; count; count--, elements++)
        elements->element.let_go();
}

static __forceinline void construct_elements(Type_00437b30 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}

static __forceinline void destruct_elements(Type_00437b30 *elements, int count)
{
    for (; count; count--, elements++)
        elements->destroy();
}

static __forceinline void destruct_elements(Type_00438150 *elements, int count)
{
    for (; count; count--, elements++) {
        ::let_go(elements->field_4);
        ::let_go(elements->field_0);
    }
}

Type_00437b30 *Type_00437b30::FUN_00439380(unsigned flags)
{
    destroy();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Type_00437b30::FUN_00431570()
{
    destroy();
}

void Class_0072b6b0::FUN_00431d00()
{
    set_vftable(this, &Class_0072b394::vftable);
}

Type_00437b30 *Type_00437b30::FUN_00437b60(const Type_00437b30 *from)
{
    field_0 = 0;
    field_10.field_4 = 0;
    field_10.field_10 = 0;
    field_10.field_c = 0;
    field_10.field_8 = 0;
    field_10.field_14 = FUN_004389c0;
    set_vftable(&field_10, &Class_0072cd70::vftable);
    hold(field_0, from->field_0);
    field_4 = from->field_4;
    field_8 = from->field_8;
    field_c = from->field_c;
    field_10.set_size(from->field_10.field_8);
    Class_0072cd70::copy_elements(field_10.field_4, from->field_10.field_4,
                                  from->field_10.field_8);
    return this;
}

// --- the destructors ------------------------------------------------------------

void Class_0072cd70::FUN_00438a50()
{
    destruct_array(this, &Class_0072b6b0::vftable, field_4);
}

// An array of points' (its last user the grid's: 0x54c590)
void Type_00438a80::FUN_00438a80()
{
    destruct_array(this, &Class_0072cd80::vftable, field_4);
}

void Class_0072cd00::FUN_00438df0()
{
    destruct_array(this, &Class_0072cd30::vftable, field_4);
}

void Class_0072ccf0::FUN_00438ec0()
{
    destruct_array(this, &Class_0072cd40::vftable, field_4);
}

void Class_0072bcd4::FUN_00438f80()
{
    destruct_array(this, &Class_0072bce4::vftable, (Class_0073d150 **)0);
}

Class_0072cd00 *Class_0072cd00::FUN_00439010(unsigned flags)
{
    return delete_array(this, &Class_0072cd30::vftable, (LetGo_00437b30 *)0, flags);
}

Class_0072cd00 *Class_0072cd00::FUN_00417680(unsigned flags)
{
    set_vftable(this, &Class_0072cd30::vftable);
    if (field_4) {
        Type_00437b30 *element = field_4;
        for (int count = field_8; count; count--, element++) {
            element->field_10.FUN_00438a50();
            ::let_go(element->field_0);
        }
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0072ccf0 *Class_0072ccf0::FUN_00417730(unsigned flags)
{
    return delete_array(this, &Class_0072cd40::vftable, field_4, flags);
}

Class_0072cd10 *Class_0072cd10::FUN_00417640(unsigned flags)
{
    return delete_array(this, &Class_0072cd20::vftable, field_4, flags);
}

Class_0072cd50 *Class_0072cd50::FUN_00438930(unsigned flags)
{
    return delete_array(this, &Class_0072cd90::vftable, (Class_0073d150 **)0, flags);
}

Class_0072cd60 *Class_0072cd60::FUN_00439280(unsigned flags)
{
    return delete_array(this, &Class_0072cda0::vftable, (Class_0073d150 **)0, flags);
}

// --- sizes ------------------------------------------------------------------------

Class_0072cd70 *Class_0072cd70::FUN_004389e0(int (__stdcall *order)(const int *element, int value))
{
    field_4 = 0;
    field_10 = 0;
    field_c = 0;
    field_8 = 0;
    set_vftable(this, &Class_0072cdb0::vftable);
    field_14 = order;
    return this;
}

void Class_0072cd00::FUN_00438ab0(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

// One added: after those that go first, being flagged (+4) while it isn't, or
// asked for sooner (+0xc) with 300 ticks less for each step of urgency
// (+8) that it has more. MFC's InsertAt.
void Class_0072cd00::FUN_00437d20(const Type_00437b30 *element)
{
    int count = field_8;
    int index;
    for (index = 0; index < count; index++) {
        if (element->field_4 && !field_4[index].field_4)
            break;
        int more = element->field_8 - field_4[index].field_8;
        if (more > 0
            && (unsigned)element->field_c <= (unsigned)(field_4[index].field_c + more * 300))
            break;
    }
    if (index < count) {
        FUN_00438ab0(count + 1, -1, 1);
        Type_00437b30 *gone = &field_4[count];
        for (int n = 1; n; n--, gone++) {
            gone->field_10.FUN_00438a50();
            ::let_go(gone->field_0);
        }
        FUN_0071eb10(&field_4[index + 1], &field_4[index], (count - index) * sizeof *field_4);
        construct_elements(&field_4[index], 1);
    } else {
        array_set_size(this, index + 1, -1, 1);
    }
    Type_00437b30 *to = &field_4[index];
    hold(to->field_0, element->field_0);
    to->field_4 = element->field_4;
    to->field_8 = element->field_8;
    to->field_c = element->field_c;
    to->field_10.copy(element->field_10);
}

// --- saved games ------------------------------------------------------------------

int Class_0072cd00::FUN_004381d0(Class_0073d078 *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        Type_00437b30 *gone = field_4;
        for (int count = field_8; count; count--, gone++)
            gone->FUN_00439380(0);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_8 = field_c = 0;
    for (int i = 0; i < size; i++) {
        Room<Type_00437b30> element;
        element->field_0 = 0;
        element->field_10.FUN_004389e0(FUN_004389c0);
        set_vftable(&element->field_10, &Class_0072cd70::vftable);
        element->field_4 = 0;
        element->field_8 = 0;
        element->field_c = 0;
        clear(element->field_0, 0);
        stream->FUN_006ef240(&element->field_0);
        read_value(stream, element->field_4);
        read_value(stream, element->field_8);
        read_value(stream, element->field_c);
        if (!element->field_10.FUN_00409470(stream))
            stream->field_8 = 2;
        int index = field_8;
        FUN_00438ab0(index + 1, -1, 1);
        Type_00437b30 *to = &field_4[index];
        hold(to->field_0, element->field_0);
        to->field_4 = element->field_4;
        to->field_8 = element->field_8;
        to->field_c = element->field_c;
        to->field_10.copy(element->field_10);
        element->destroy();
    }
    return 1;
}

int Class_0072cd00::FUN_00438420(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++) {
        Type_00437b30 *element = &field_4[i];
        stream->FUN_006ef0b0(element->field_0);
        write_value(stream, element->field_4);
        write_value(stream, element->field_8);
        write_value(stream, element->field_c);
        if (!element->field_10.FUN_00409530(stream))
            stream->field_8 = 2;
    }
    return 1;
}

int Class_0072cd10::FUN_00438790(Class_0073d078 *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_8 = field_c = 0;
    for (int i = 0; i < size; i++) {
        Type_004127b0 position(0, 0, 0);
        if (!position.FUN_006ff8e0(stream))
            stream->field_8 = 2;
        int index = field_8;
        FUN_00416040(index + 1, -1, 1);
        field_4[index].copy(position);
    }
    return 1;
}

int Class_0072cd10::FUN_00438870(Class_0073d078 *stream)
{
    write_value(stream, field_8);
    write_value(stream, field_10);
    for (int i = 0; i < field_8; i++)
        if (!field_4[i].FUN_006ff930(stream))
            stream->field_8 = 2;
    return 1;
}

int Type_00455890::FUN_00439310(Class_0073d078 *stream)
{
    BYTE there;
    read_value(stream, there);
    if (there) {
        Class_0072bcd4 *array = (Class_0072bcd4 *)FUN_006f32e0(sizeof(Class_0072bcd4));
        if (array) {
            array->field_4 = 0;
            array->field_10 = 0;
            array->field_c = 0;
            array->field_8 = 0;
            set_vftable(array, &Class_0072bcd4::vftable);
        } else {
            array = 0;
        }
        field_0 = array;
        array->FUN_004159c0(stream);
    }
    return 1;
}
