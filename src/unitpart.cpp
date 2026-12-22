// The parts of a unit that are on the map by themselves (Class_00739ec0,
// src/unitbase.h; held at the unit's +0x48): each at a tile of its own.
#include <windows.h>
#include "unitbase.h"
#include "level.h"
#include "serial.h"

// The null object this file's functions store in a slot they clear: 0
static Class_0073d150 *const DAT_00739ebc = 0;

extern "C" int __stdcall FUN_00477450(Class_0073d078 *stream, Type_004127b0 *position);
extern "C" int __stdcall FUN_004774e0(Class_0073d078 *stream, const Type_004127b0 *position);

Class_00739ec0 *Class_00739ec0::FUN_0055ae50()
{
    FUN_004767c0();
    set_vftable(this, &vftable);
    return this;
}

Class_00739ec0 *Class_00739ec0::FUN_0055ae70(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_004768b0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_00739ec0::FUN_0055aea0(Class_007372b8 *owner)
{
    if (!Class_00730aec::FUN_004768f0(0x80000000))
        return 0;
    field_30 = owner;
    return 1;
}

int Class_00739ec0::FUN_0055aed0(int x, int y, int layer, int d, int flags)
{
    BYTE directions[3] = {0, 0, 0};
    Type_004127b0 position((x << 8) + 0x80, (y << 8) + 0x80, layer << 13);
    Class_00730aec::FUN_00477700(&position, directions, 1);
    if (flags & 1)
        FUN_00561850(this, -1, -1);
    return 0;
}

void Class_00739ec0::FUN_0055af40()
{
    if (field_30)
        ((Class_007372b8 *)field_30)->FUN_00548560(this, -1);
    FUN_004769e0();
}

int Class_00739ec0::FUN_0055af60(Class_0073d078 *stream)
{
    if (!Class_0073d150::FUN_006ffc00(stream))
        return 0;
    FUN_00477450(stream, &field_24);
    stream->FUN_006ef240((Class_0073d150 **)&field_30);
    return 1;
}

int Class_00739ec0::FUN_0055afa0(Class_0073d078 *stream)
{
    if (!Class_0073d150::FUN_006ffc40(stream))
        return 0;
    FUN_004774e0(stream, &field_24);
    stream->FUN_006ef0b0(field_30);
    return 1;
}

void Class_00739ec0::FUN_0055afe0()
{
    if (field_4 & 1) {
        FUN_00561ad0(this, -1, -1);
        field_4 &= ~1;
    }
}
