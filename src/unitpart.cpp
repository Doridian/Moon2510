// The parts of a unit that are on the map by themselves (UnitPart,
// src/unitbase.h; PlacedObject::parts): each at a tile of its own.
#include <windows.h>
#include "unitbase.h"
#include "level.h"
#include "serial.h"
#include "objectflags.h"

// The null object this file's functions store in a slot they clear: 0
static CountedObject *const g_null_object_unit_part = 0;

extern "C" int __stdcall read_position_in_level(Stream *stream, Position *position);
extern "C" int __stdcall write_position_in_level(Stream *stream, const Position *position);

UnitPart *UnitPart::construct()
{
    MapObject::construct();
    set_vftable(this, &vftable);
    return this;
}

UnitPart *UnitPart::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int UnitPart::make_for(PlacedObject *owner)
{
    if (!MapObject::make_from_entry(0x80000000))
        return 0;
    parent = owner;
    return 1;
}

int UnitPart::own_put_at_tile(int x, int y, int layer, int facing, int flags)
{
    BYTE directions[3] = {0, 0, 0};
    Position position((x << 8) + 0x80, (y << 8) + 0x80, layer << 13);
    MapObject::place_at(&position, directions, 1);
    if (flags & 1)
        put_in_grid(this, -1, -1);
    return 0;
}

void UnitPart::own_release_held()
{
    if (parent)
        ((PlacedObject *)parent)->remove_part(this, -1);
    MapObject::own_release_held();
}

int UnitPart::own_read(Stream *stream)
{
    if (!CountedObject::read(stream))
        return 0;
    read_position_in_level(stream, &position);
    stream->read_object((CountedObject **)&parent);
    return 1;
}

int UnitPart::own_write(Stream *stream)
{
    if (!CountedObject::write(stream))
        return 0;
    write_position_in_level(stream, &position);
    stream->write_object(parent);
    return 1;
}

void UnitPart::take_off_map()
{
    if (flags & FLAG_LIVE) {
        take_from_grid(this, -1, -1);
        flags &= ~FLAG_LIVE;
    }
}
