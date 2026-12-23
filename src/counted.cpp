// The bases of the game's objects (src/counted.h), and what saves them: the
// small values their classes are made of read from a stream and written to
// one, and the list of classes a stream can make an object of.
#include <windows.h>
#include "array.h"
#include "game.h"
#include "position.h"
#include "serial.h"

// --- values -----------------------------------------------------------------

int Type_004127b0::FUN_006ff8e0(Class_0073d078 *stream)
{
    read_value(stream, field_0);
    read_value(stream, field_2);
    read_value(stream, field_4);
    return 1;
}

int Type_004127b0::FUN_006ff930(Class_0073d078 *stream)
{
    write_value(stream, field_0);
    write_value(stream, field_2);
    write_value(stream, field_4);
    return 1;
}

int Type_006ff990::FUN_006ff990(Class_0073d078 *stream)
{
    read_value(stream, field_0);
    read_value(stream, field_2);
    read_value(stream, field_4);
    return 1;
}

int Type_006ff9e0::FUN_006ff9e0(Class_0073d078 *stream)
{
    read_value(stream, field_0);
    read_value(stream, field_1);
    read_value(stream, field_2);
    return 1;
}

int Type_006ff9e0::FUN_006ffa30(Class_0073d078 *stream)
{
    write_value(stream, field_0);
    write_value(stream, field_1);
    write_value(stream, field_2);
    return 1;
}

void Type_006ff9e0::LS_005593f0(const Type_006ff9e0 *from)
{
    field_0 = from->field_0;
    field_1 = from->field_1;
    field_2 = from->field_2;
}

int Type_006ffa90::FUN_006ffa90(Class_0073d078 *stream)
{
    read_value(stream, left);
    read_value(stream, top);
    read_value(stream, right);
    read_value(stream, bottom);
    return 1;
}

int Type_006ffa90::FUN_006ffaf0(Class_0073d078 *stream)
{
    write_value(stream, left);
    write_value(stream, top);
    write_value(stream, right);
    write_value(stream, bottom);
    return 1;
}

// --- the bases --------------------------------------------------------------

Class_0073d138 *Class_0073d138::FUN_006ffb60()
{
    field_4 = 0;
    set_vftable(this, &vftable);
    return this;
}

int Class_0073d138::FUN_006ffb90(Class_0073d078 *stream)
{
    read_value(stream, field_4);
    return 1;
}

int Class_0073d138::FUN_006ffbb0(Class_0073d078 *stream)
{
    write_value(stream, field_4);
    return 1;
}

Class_0073d150 *Class_0073d150::FUN_006ffbe0()
{
    field_4 = 0;
    field_8 = 1;
    set_vftable(this, &vftable);
    return this;
}

void Class_0073d150::FUN_0054f920()
{
    set_vftable(this, &Class_0072b394::vftable);
}

int Class_0073d150::FUN_006ffc00(Class_0073d078 *stream)
{
    read_value(stream, field_4);
    read_value(stream, field_8);
    return 1;
}

int Class_0073d150::FUN_006ffc40(Class_0073d078 *stream)
{
    write_value(stream, field_4);
    write_value(stream, field_8);
    return 1;
}

Class_0073d150 *Class_0073d150::FUN_006ef080(unsigned flags)
{
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void Class_0073d150::FUN_006ffb70()
{
    field_4 |= 1;
}

void Class_0073d150::FUN_006ffb80()
{
    if (field_4 & 1)
        field_4 &= ~1;
}

Class_0073d168 *Class_0073d168::FUN_006ffc90()
{
    set_vftable(this, &vftable);
    field_4 = 1;
    return this;
}

Class_0073d168 *Class_0073d168::FUN_006ffca0(unsigned flags)
{
    set_vftable(this, &vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073d168::FUN_00462c20()
{
    if (--field_4 == 0) {
        if (this)
            FUN_006ffca0(1);
        return 0;
    }
    return field_4;
}

void Class_0073d168::FUN_006ffcd0()
{
    set_vftable(this, &vftable);
}

Class_0073d16c *Class_0073d16c::FUN_006ffce0()
{
    set_vftable(this, &vftable);
    field_4 = 1;
    return this;
}

// --- the classes a stream can make ------------------------------------------

// The object's kind written, if it's one of the list's: 1 if it was
extern "C" int __stdcall FUN_006ffe70(Class_0073d078 *stream, Class_0073d150 *object)
{
    for (Type_0075a030 *type = DAT_0075a030; type; type = type->field_0) {
        unsigned kind = type->field_4;
        if (kind == object->FUN_00404110()) {
            write_value(stream, type->field_4);
            if (stream->good())
                return 1;
            break;
        }
    }
    return 0;
}

// An object made of the kind read, or 0
extern "C" Class_0073d150 *__stdcall FUN_006ffee0(Class_0073d078 *stream)
{
    unsigned kind;
    read_value(stream, kind);
    if (stream->good()) {
        for (Type_0075a030 *type = DAT_0075a030; type; type = type->field_0)
            if (type->field_4 == kind)
                return type->field_c();
    }
    return 0;
}

// An object made of the kind, or 0
extern "C" Class_0073d150 *__stdcall FUN_006fff30(unsigned kind)
{
    for (Type_0075a030 *type = DAT_0075a030; type; type = type->field_0)
        if (type->field_4 == kind)
            return type->field_c();
    return 0;
}
