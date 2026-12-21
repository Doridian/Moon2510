// A level read, written and destroyed (Class_0073a940): what isn't in its
// grid.
#include <windows.h>
#include "player.h"
#include "mission.h"
#include "serial.h"
#include "resize.h"

// An object that's part of another read or written through its vtable; what
// fails makes the stream fail
template <class T>
static __forceinline void read_part(Class_0073d078 *stream, T &part)
{
    if (!part.FUN_006ffb90(stream))
        stream->field_8 = STATUS_MISUSE;
}

template <class T>
static __forceinline void write_part(Class_0073d078 *stream, T &part)
{
    if (!part.FUN_006ffbb0(stream))
        stream->field_8 = STATUS_MISUSE;
}

int Class_0073a940::FUN_0055dc00(Class_0073d078 *stream)
{
    FUN_006ff0e0(stream, &field_18);
    if (field_1c)
        field_1c->FUN_0046c620();
    field_1c = 0;
    stream->FUN_006ef240((Class_0073d150 **)&field_1c);
    read_value(stream, field_20);
    read_value(stream, field_24);
    read_value(stream, field_28);
    read_value(stream, field_2c);
    read_value(stream, field_30);
    read_value(stream, field_34);
    read_value(stream, field_38);
    read_value(stream, field_3c);
    read_value(stream, field_40);
    read_value(stream, field_e8);
    read_value(stream, field_ec);
    read_value(stream, field_f0);
    read_value(stream, field_f4);
    read_value(stream, field_f8);
    read_value(stream, field_fc);
    read_value(stream, field_100);
    read_part(stream, (Class_0073d138 &)field_104);
    read_part(stream, (Class_0073d138 &)field_174);
    read_part(stream, (Class_0073d138 &)field_190);
    read_part(stream, (Class_0073d138 &)field_1a4);
    read_value(stream, field_1b8);
    read_value(stream, field_1bc);
    return 1;
}

int Class_0073a940::FUN_0055e520(Class_0073d078 *stream)
{
    write_text(stream, field_18.field_0->field_c);
    stream->FUN_006ef0b0((Class_0073d150 *)field_1c);
    write_value(stream, field_20);
    write_value(stream, field_24);
    write_value(stream, field_28);
    write_value(stream, field_2c);
    write_value(stream, field_30);
    write_value(stream, field_34);
    write_value(stream, field_38);
    write_value(stream, field_3c);
    write_value(stream, field_40);
    write_value(stream, field_e8);
    write_value(stream, field_ec);
    write_value(stream, field_f0);
    write_value(stream, field_f4);
    write_value(stream, field_f8);
    write_value(stream, field_fc);
    write_value(stream, field_100);
    write_part(stream, (Class_0073d138 &)field_104);
    write_part(stream, (Class_0073d138 &)field_174);
    write_part(stream, (Class_0073d138 &)field_190);
    write_part(stream, (Class_0073d138 &)field_1a4);
    write_value(stream, field_1b8);
    write_value(stream, field_1bc);
    return 1;
}

// The deleting destructor: the grid emptied, then what the level holds from
// the last to the first
Class_0073a940 *Class_0073a940::FUN_0055bdd0(unsigned flags)
{
    set_vftable(this, &vftable);
    Class_0073a940::FUN_0055cdb0();
    destruct_array(&field_1a4, &Class_0073a9a8::vftable, (Type_00404820 *)0);
    destruct_array(&field_190, &Class_0073a998::vftable, (Type_00568470 *)0);
    destruct_map(&field_174, &Class_0073a988::vftable, (Class_0073a978::Entry *)0);
    field_104.FUN_0056d950();
    field_44.release();
    // Cleared where the destructor does it, not dropped or put off
    *(Type_006fe590::Buffer *volatile *)&field_44.field_0 = 0;
    if (field_1c)
        field_1c->give_up();
    field_18.release();
    field_18.field_0 = 0;
    set_vftable(this, &Class_0072b394::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}
