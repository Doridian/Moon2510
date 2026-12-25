// The bases of the game's objects (src/counted.h), and what saves them: the
// small values their classes are made of read from a stream and written to
// one, and the list of classes a stream can make an object of.
#include <windows.h>
#include "array.h"
#include "game.h"
#include "position.h"
#include "serial.h"

// --- values -----------------------------------------------------------------

int Position::read(Stream *stream)
{
    read_value(stream, x);
    read_value(stream, y);
    read_value(stream, z);
    return 1;
}

int Position::write(Stream *stream)
{
    write_value(stream, x);
    write_value(stream, y);
    write_value(stream, z);
    return 1;
}

int SavedPosition::read_out_of_line(Stream *stream)
{
    read_value(stream, x);
    read_value(stream, y);
    read_value(stream, z);
    return 1;
}

int Angles::read(Stream *stream)
{
    read_value(stream, heading);
    read_value(stream, tilt);
    read_value(stream, roll);
    return 1;
}

int Angles::write(Stream *stream)
{
    write_value(stream, heading);
    write_value(stream, tilt);
    write_value(stream, roll);
    return 1;
}

void Angles::assign_called(const Angles *from)
{
    heading = from->heading;
    tilt = from->tilt;
    roll = from->roll;
}

int SavedRect::read(Stream *stream)
{
    read_value(stream, left);
    read_value(stream, top);
    read_value(stream, right);
    read_value(stream, bottom);
    return 1;
}

int SavedRect::write(Stream *stream)
{
    write_value(stream, left);
    write_value(stream, top);
    write_value(stream, right);
    write_value(stream, bottom);
    return 1;
}

// --- the bases --------------------------------------------------------------

SavedObject *SavedObject::construct()
{
    field_4 = 0;
    set_vftable(this, &vftable);
    return this;
}

int SavedObject::read(Stream *stream)
{
    read_value(stream, field_4);
    return 1;
}

int SavedObject::write(Stream *stream)
{
    write_value(stream, field_4);
    return 1;
}

CountedObject *CountedObject::construct()
{
    flags = 0;
    references = 1;
    set_vftable(this, &vftable);
    return this;
}

void CountedObject::destruct()
{
    set_vftable(this, &ArrayRoot::vftable);
}

int CountedObject::read(Stream *stream)
{
    read_value(stream, flags);
    read_value(stream, references);
    return 1;
}

int CountedObject::write(Stream *stream)
{
    write_value(stream, flags);
    write_value(stream, references);
    return 1;
}

CountedObject *CountedObject::deleting_destructor(unsigned flags)
{
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

void CountedObject::set_first_flag()
{
    flags |= 1;
}

void CountedObject::release_held()
{
    if (flags & 1)
        flags &= ~1;
}

Counted *Counted::construct()
{
    set_vftable(this, &vftable);
    references = 1;
    return this;
}

Counted *Counted::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

int Counted::release_reference()
{
    if (--references == 0) {
        if (this)
            deleting_destructor(1);
        return 0;
    }
    return references;
}

void Counted::destruct()
{
    set_vftable(this, &vftable);
}

CountedRoot *CountedRoot::construct()
{
    set_vftable(this, &vftable);
    references = 1;
    return this;
}

// --- the classes a stream can make ------------------------------------------

// The object's kind written, if it's one of the list's: 1 if it was
extern "C" int __stdcall write_by_kind(Stream *stream, CountedObject *object)
{
    for (ObjectMaker *type = g_object_kinds; type; type = type->next) {
        unsigned kind = type->kind;
        if (kind == object->class_bits()) {
            write_value(stream, type->kind);
            if (stream->good())
                return 1;
            break;
        }
    }
    return 0;
}

// An object made of the kind read, or 0
extern "C" CountedObject *__stdcall read_by_kind(Stream *stream)
{
    unsigned kind;
    read_value(stream, kind);
    if (stream->good()) {
        for (ObjectMaker *type = g_object_kinds; type; type = type->next)
            if (type->kind == kind)
                return type->make();
    }
    return 0;
}

// An object made of the kind, or 0
extern "C" CountedObject *__stdcall make_by_kind(unsigned kind)
{
    for (ObjectMaker *type = g_object_kinds; type; type = type->next)
        if (type->kind == kind)
            return type->make();
    return 0;
}
