// The arrays of a player and of its part in a level (src/part.h): how
// they're resized, let go of and saved, and their elements copied.
#include <windows.h>
#include <string.h>
#include "arrays.h"
#include "research.h"
#include "player.h"
#include "command.h"
#include "transport.h"

#pragma inline_depth(255)

// Their bases' vtables, which the destructors store
class __declspec(novtable) Class_00733be4 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(int a);
    virtual int FUN_00404120_s2(int a);
    virtual Class_00733be4 *FUN_004d2870(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Type_004c99a0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// --- the elements -------------------------------------------------------------

static __forceinline void destruct_elements(Type_0046b560 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_0046b4e0(0);
}

static __forceinline void destruct_elements(Type_004c93a0 *elements, int count)
{
    for (; count; count--, elements++) {
        elements->field_11c.release();
        elements->field_11c.field_0 = 0;
    }
}

static __forceinline void construct_elements(Type_004c93a0 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->FUN_005263c0();
}

// --- the destructors ------------------------------------------------------------

Class_00733bc4 *Class_00733bc4::FUN_004c7530(unsigned flags)
{
    return delete_array(this, &Class_00733bd4::vftable, field_4, flags);
}

void Class_00733bc4::FUN_004d2280()
{
    destruct_array(this, &Class_00733bd4::vftable, field_4);
}

void Class_0072b384::FUN_004d21f0()
{
    destruct_array(this, &Class_0072b374::vftable, (Class_0073d150 **)0);
}

Class_00733c70 *Class_00733c70::FUN_004d0e60(unsigned flags)
{
    return delete_array(this, &Class_00733c80::vftable, (Class_0073d150 **)0, flags);
}

Class_00733c60 *Class_00733c60::FUN_004d2160(unsigned flags)
{
    return delete_array(this, &Class_00733c90::vftable, (Class_0073d150 **)0, flags);
}

Class_00733c50 *Class_00733c50::FUN_004d2710(unsigned flags)
{
    return delete_array(this, &Class_00733ca0::vftable, (Class_0073d150 **)0, flags);
}

Class_00730a58 *Class_00730a58::FUN_0046bcc0(unsigned flags)
{
    return delete_array(this, &Class_00730a78::vftable, field_4, flags);
}

void Class_00730a58::FUN_00474320()
{
    destruct_array(this, &Class_00730a78::vftable, field_4);
}

Class_00730a68 *Class_00730a68::FUN_0046bd00(unsigned flags)
{
    return delete_array(this, &Class_00730a88::vftable, field_4, flags);
}

void Class_00730a68::FUN_004747b0()
{
    destruct_array(this, &Class_00730a88::vftable, field_4);
}

Class_00730a48 *Class_00730a48::FUN_0046bd70(unsigned flags)
{
    return delete_array(this, &Class_00730a98::vftable, field_4, flags);
}

void Class_00730a48::FUN_00474a60()
{
    destruct_array(this, &Class_00730a98::vftable, field_4);
}

// --- the vehicles' orders ---------------------------------------------------------

Type_0046b560 *Type_0046b560::FUN_0046b4e0(unsigned flags)
{
    *(const Vftable *volatile *)this = &Class_00730a18::vftable;
    let_go(field_c);
    let_go(field_4);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

static Class_0073d150 *const DAT_00730a14 = 0;     // no object

Type_0046b560 *Type_0046b560::FUN_0046b430()
{
    field_4 = 0;
    field_c = 0;
    *(const Vftable *volatile *)this = &Class_00730a18::vftable;
    clear(field_4, DAT_00730a14);
    field_8 = 0;
    clear(field_c, DAT_00730a14);
    field_10 = 0;
    field_14 = 0;
    field_18 = 0;
    field_1c = 0;
    field_20 = 0;
    field_30 = 0;
    field_2c = 0;
    field_28 = 0;
    field_24 = 0;
    field_34 = 0;
    field_38 = 0;
    return this;
}

// One written to a stream, and read
extern "C" Class_0073d078 *__stdcall FUN_0046b730(Class_0073d078 *stream,
                                                  const Type_0046b560 *order)
{
    stream->FUN_006ef0b0(order->field_4);
    stream->FUN_006ef0b0((Class_0073d150 *)order->field_8);
    stream->FUN_006ef0b0(order->field_c);
    write_value(stream, order->field_10);
    write_value(stream, order->field_14);
    write_value(stream, order->field_18);
    write_value(stream, order->field_1c);
    write_value(stream, order->field_20);
    write_value(stream, order->field_24);
    write_value(stream, order->field_28);
    write_value(stream, order->field_2c);
    write_value(stream, order->field_30);
    write_value(stream, order->field_34);
    write_value(stream, order->field_38);
    return stream;
}

extern "C" Class_0073d078 *__stdcall FUN_0046b830(Class_0073d078 *stream, Type_0046b560 *order)
{
    clear(order->field_4, 0);
    stream->FUN_006ef240((Class_0073d150 **)&order->field_4);
    stream->FUN_006ef240((Class_0073d150 **)&order->field_8);
    clear(order->field_c, 0);
    stream->FUN_006ef240(&order->field_c);
    read_value(stream, order->field_10);
    read_value(stream, order->field_14);
    read_value(stream, order->field_18);
    read_value(stream, order->field_1c);
    read_value(stream, order->field_20);
    read_value(stream, order->field_24);
    read_value(stream, order->field_28);
    read_value(stream, order->field_2c);
    read_value(stream, order->field_30);
    if (FUN_00464ae0(10, 1)) {
        read_value(stream, order->field_34);
        read_value(stream, order->field_38);
    } else {
        order->field_34 = 0;
        order->field_38 = 0;
    }
    return stream;
}

// --- a part's record ----------------------------------------------------------------

__forceinline void assign(Type_004c93a0 &to, const Type_004c93a0 &from)
{
    int i;
    for (i = 0; i < 15; i++)
        to.field_0[i] = from.field_0[i];
    to.field_3c = from.field_3c;
    to.field_40[0] = from.field_40[0];
    to.field_40[1] = from.field_40[1];
    to.field_40[2] = from.field_40[2];
    to.field_4c = from.field_4c;
    to.field_50 = from.field_50;
    to.field_54 = from.field_54;
    to.field_58 = from.field_58;
    to.field_5c = from.field_5c;
    to.field_60 = from.field_60;
    to.field_64 = from.field_64;
    to.field_68 = from.field_68;
    for (i = 0; i < 16; i++)
        to.field_6c[i] = from.field_6c[i];
    for (i = 0; i < 16; i++)
        to.field_ac[i] = from.field_ac[i];
    for (i = 0; i < 9; i++)
        to.field_ec[i] = from.field_ec[i];
    to.field_110 = from.field_110;
    to.field_114 = from.field_114;
    to.field_118 = from.field_118;
    share(to.field_11c, from.field_11c);
    to.field_120 = from.field_120;
    to.field_124 = from.field_124;
    to.field_128 = from.field_128;
    to.field_12c = from.field_12c;
    to.field_130 = from.field_130;
    to.field_134 = from.field_134;
    to.field_138 = from.field_138;
    to.field_13c = from.field_13c;
}

Type_004c93a0 *Type_004c93a0::FUN_0046b270(const Type_004c93a0 *from)
{
    assign(*this, *from);
    return this;
}

Type_004c93a0 *Type_004c93a0::FUN_0046b3e0(unsigned flags)
{
    field_11c.release();
    field_11c.field_0 = 0;
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// --- the arrays' sizes ----------------------------------------------------------------

void Class_00730970::FUN_0046abb0(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

void Class_00733bc4::FUN_0046ae60(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

void Class_00730a58::FUN_004741c0(int size, int grow, int release)
{
    array_set_size(this, size, grow, release);
}

// --- saved games ------------------------------------------------------------------------

// The array's size and the step it grows by, ahead of its elements
template <class A>
__forceinline void write_sizes(Class_0073d078 *stream, A *array)
{
    int size = array->field_8;
    stream->FUN_006f4990(&size, sizeof size);
    write_value(stream, array->field_10);
}

int Class_00730970::FUN_0046a430(Class_0073d078 *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        Type_004c93a0 *gone = field_4;
        for (int count = field_8; count; count--, gone++)
            gone->FUN_0046b3e0(0);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_8 = field_c = 0;
    for (int i = 0; i < size; i++) {
        Type_004c93a0 record;
        record.FUN_005263c0();
        FUN_005267a0(stream, &record);
        int index = field_8;
        FUN_0046abb0(index + 1, -1, 1);
        field_4[index].FUN_0046b270(&record);
        record.field_11c.release();
        record.field_11c.field_0 = 0;
    }
    return 1;
}

int Class_00730970::FUN_0046a550(Class_0073d078 *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < field_8; i++)
        FUN_00526460(stream, field_4 + i);
    return 1;
}

int Class_00733bc4::FUN_004d1bb0(Class_0073d078 *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    array_set_size(this, 0, grow, 1);
    for (int i = 0; i < size; i++) {
        Type_0046ae60 message;
        read_value(stream, message.field_0);
        read_value(stream, message.field_4);
        int index = field_8;
        FUN_0046ae60(index + 1, -1, 1);
        field_4[index] = message;
    }
    return 1;
}

int Class_00733bc4::FUN_004d1c80(Class_0073d078 *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < field_8; i++) {
        const Type_0046ae60 &message = field_4[i];
        write_value(stream, message.field_0);
        write_value(stream, message.field_4);
    }
    return 1;
}

int Class_00730a58::FUN_004739d0(Class_0073d078 *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    array_set_size(this, 0, grow, 1);
    for (int i = 0; i < size; i++) {
        Type_00473630 money;
        read_value(stream, money.field_0);
        read_value(stream, money.field_4);
        read_value(stream, money.field_8);
        read_value(stream, money.field_c);
        int index = field_8;
        FUN_004741c0(index + 1, -1, 1);
        field_4[index] = money;
    }
    return 1;
}

int Class_00730a58::FUN_00473ae0(Class_0073d078 *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < field_8; i++) {
        const Type_00473630 &money = field_4[i];
        write_value(stream, money.field_0);
        write_value(stream, money.field_4);
        write_value(stream, money.field_8);
        write_value(stream, money.field_c);
    }
    return 1;
}

// --- the orders for a part's next tick ----------------------------------------------------

static __forceinline void construct(Type_004c99a0 *order)
{
    order->field_4 = 0;
    construct_array(&order->field_8);
    order->field_1c.FUN_004b9140();
}

static __forceinline void destruct(Type_004c99a0 *order)
{
    order->field_1c.FUN_004b9460();
    destruct_array(&order->field_8, &Class_0072b374::vftable, (Class_0073d150 **)0);
    let_go(order->field_4);
}

static __forceinline void construct_elements(Type_004c99a0 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            construct(elements);
}

// Orders let go of, as the array's own code does it: the objects' array by
// its elements' deleting destructors
static __forceinline void destruct_elements(Type_004c99a0 *elements, int count)
{
    for (; count; count--, elements++) {
        elements->field_1c.FUN_004b9460();
        destruct_array(&elements->field_8, &Class_0072b374::vftable, (Type_00404820 *)0);
        let_go(elements->field_4);
    }
}

static __forceinline void destruct_elements(Type_00404820 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_00404820(0);
}

static __forceinline void copy_slot(Class_0073d150 **to, Class_0073d150 *const *from)
{
    Class_0073d150 *value = *from;
    Class_0073d150 *old = *to;
    *to = value;
    if (value)
        ++value->field_8;
    release(old);
}

static __forceinline void copy_elements(Class_0073d150 **to, Class_0073d150 *const *from,
                                        int count)
{
    for (; count; count--) {
        Class_0073d150 *const *source = from++;
        copy_slot(to++, source);
    }
}

// The objects of one order given to another: MFC's Copy
static __forceinline void copy_objects(Class_0072b384 *to, const Class_0072b384 *from)
{
    to->FUN_0056cee0(from->field_8, -1, 1);
    copy_elements(to->field_4, from->field_4, from->field_8);
}

static __forceinline void assign(Type_004c99a0 *to, const Type_004c99a0 *from)
{
    to->field_0 = from->field_0;
    Class_0072dd94 *old = to->field_4;
    to->field_4 = from->field_4;
    if (from->field_4)
        ++from->field_4->field_8;
    release(old);
    copy_objects(&to->field_8, &from->field_8);
    to->field_1c = from->field_1c;
}

Type_004c99a0 *Type_004c99a0::FUN_004c7260(const Type_004c99a0 *from)
{
    field_0 = from->field_0;
    hold(field_4, from->field_4);
    copy_objects(&field_8, &from->field_8);
    field_1c = from->field_1c;
    return this;
}

void Type_004c99a0::FUN_004c9c50()
{
    destruct(this);
}

Type_004c99a0 *Type_004c99a0::FUN_004d2ad0(unsigned flags)
{
    destruct(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00733be4 *Class_00733be4::FUN_004d2870(unsigned flags)
{
    return delete_array(this, &Class_00733be4::vftable, field_4, flags);
}

void Class_00733bb4::FUN_004d2630()
{
    destruct_array(this, &Class_00733be4::vftable, field_4);
}

// The orders being carried out: 0x4c86b0's (src/partorders.cpp), let go of
// when the game ends
extern "C" Class_00733bb4 DAT_0076cfc0;

void __cdecl FUN_004c8f10()
{
    set_vftable(&DAT_0076cfc0, &Class_00733be4::vftable);
    if (DAT_0076cfc0.field_4) {
        Type_004c99a0 *gone = DAT_0076cfc0.field_4;
        int count = DAT_0076cfc0.field_8;
        if (count)
            for (; count; count--, gone++) {
                gone->field_1c.FUN_004b9460();
                destruct_array(&gone->field_8, &Class_0072b374::vftable, (Type_00404820 *)0);
                let_go(gone->field_4);
            }
        FUN_0071e2bc(DAT_0076cfc0.field_4);
        DAT_0076cfc0.field_4 = 0;
    }
    set_vftable(&DAT_0076cfc0, &Class_0072b394::vftable);
}

Class_00733bb4 *Class_00733bb4::FUN_004c7570(unsigned flags)
{
    return delete_array(this, &Class_00733be4::vftable, field_4, flags);
}

void Class_00733bb4::FUN_004d22b0(int size, int grow, int release)
{
    if (grow != -1)
        field_10 = grow;
    if (size == 0 && release) {
        if (field_4) {
            Type_004c99a0 *gone = field_4;
            for (int count = field_8; count; count--, gone++) {
                gone->field_1c.FUN_004b9460();
                gone->field_8.FUN_004d21f0();
                let_go(gone->field_4);
            }
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        field_8 = field_c = 0;
        return;
    }
    array_set_size(this, size, -1, 0);
}

// The order added to a part's: MFC's Add
static __forceinline void add_order(Class_00733bb4 *orders, const Type_004c99a0 *order)
{
    int index = orders->field_8;
    orders->FUN_004d22b0(index + 1, -1, 1);
    assign(&orders->field_4[index], order);
}

void Class_00733b90::FUN_004c99a0(const Class_00732cc0 *record)
{
    Type_004c99a0 order;
    field_108 = 1;
    construct(&order);
    order.field_0 = 1;
    order.field_1c = *record;
    add_order(&field_10c, &order);
    destruct(&order);
}

void Class_00733b90::FUN_004c9d00(const Class_00732cc0 *record)
{
    Type_004c99a0 order;
    field_108 = 1;
    construct(&order);
    order.field_0 = 2;
    order.field_1c = *record;
    add_order(&field_10c, &order);
    destruct(&order);
}

void Class_00733b90::FUN_004c9fb0(Class_0072dd94 *command, Type_00455890 *objects)
{
    Type_004c99a0 order;
    field_108 = 1;
    construct(&order);
    order.field_0 = 0;
    hold(order.field_4, command);
    int i = -1;
    while (List<Inline>::next_live(objects->field_0, i))
        add(&order.field_8, objects->field_0->field_4[i]);
    add_order(&field_10c, &order);
    destruct(&order);
}

int Class_00733bb4::FUN_004d1d20(Class_0073d078 *stream)
{
    int size = 0;
    int grow = 0;
    read_value(stream, size);
    read_value(stream, grow);
    if (grow != -1)
        field_10 = grow;
    if (field_4) {
        Type_004c99a0 *gone = field_4;
        for (int count = field_8; count; count--, gone++)
            gone->FUN_004d2ad0(0);
        FUN_0071e2bc(field_4);
        field_4 = 0;
    }
    field_8 = field_c = 0;
    for (int i = 0; i < size; i++) {
        Type_004c99a0 order;
        construct(&order);
        read_value(stream, order.field_0);
        clear(order.field_4, 0);
        stream->FUN_006ef240((Class_0073d150 **)&order.field_4);
        if (!(&order.field_8)->FUN_004045d0(stream))
            stream->field_8 = STATUS_MISUSE;
        if (!(&order.field_1c)->FUN_004b9490(stream))
            stream->field_8 = STATUS_MISUSE;
        add_order(this, &order);
        destruct(&order);
    }
    return 1;
}

int Class_00733bb4::FUN_004d2070(Class_0073d078 *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < field_8; i++) {
        Type_004c99a0 *order = &field_4[i];
        write_value(stream, order->field_0);
        stream->FUN_006ef0b0(order->field_4);
        if (!order->field_8.FUN_00404720(stream))
            stream->field_8 = STATUS_MISUSE;
        if (!order->field_1c.FUN_004b9550(stream))
            stream->field_8 = STATUS_MISUSE;
    }
    return 1;
}

// Numbers' SetSize, which the game calls wherever it isn't inline
void Class_0072b6a0::FUN_006c5cd0(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

Class_0072b384 *Class_0072b384::FUN_00404790(unsigned flags)
{
    return delete_array(this, &Class_0072b374::vftable, (Class_0073d150 **)0, flags);
}

Type_00404820 *Type_00404820::FUN_00404820(unsigned flags)
{
    if (field_0)
        field_0->give_up();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0072b6a0::FUN_00409530(Class_0073d078 *stream)
{
    write_sizes(stream, this);
    for (int i = 0; i < field_8; i++)
        write_value(stream, field_4[i]);
    return 1;
}

// --- constructors where they weren't inlined --------------------------------------------

Class_0072b384 *Class_0072b384::FUN_00486b20()
{
    construct_array(this);
    return this;
}

Class_00730aa8 *Class_00730aa8::LS_004761e0()
{
    construct_array(this);
    return this;
}
