// What a level's weather (Class_0073a9fc, src/weather.cpp) lets down: a
// lightning's shot at a tile and a meteor's from one point to another.
#include <windows.h>
#include "player.h"
#include "unit.h"
#include "shot.h"
#include "mapfind.h"
#include "angles.h"

extern "C" void *__stdcall FUN_0045fcf0(unsigned size);    // the shots' pool

// A shot by an entry of a group, for no player: all may see it
static __forceinline Class_00732114 *make_shot(int entry)
{
    Class_00732114 *made = (Class_00732114 *)FUN_0045fcf0(sizeof(Class_00732114));
    Class_00732114 *shot = made ? made->FUN_0049ba30() : 0;
    shot->FUN_004768f0(entry);
    shot->FUN_0054b6f0(0xffff);
    return shot;
}

// On what stands there; half a tile above it if that has a shield left
void Class_0073a9fc::FUN_0056fe20(Type_004127b0 *position, int entry)
{
    Class_0073d150 *object = 0;
    BYTE facing[3] = { 0, 0, 0 };
    FUN_00548d30(position->tile_x(), position->tile_y(), 0, &object);
    int part = 0;
    if (object && (object->FUN_00404110() & 0x101) == 0x101
        && ((Class_007372b8 *)object)->GetShield() > 0) {
        position->field_4 += 0x80;
        part = 1;
    }
    facing[1] = 0x40;
    Class_00732114 *shot = make_shot((field_60 & 0xffff0000) + entry);
    shot->FUN_0049bea0(0, 0x10, 0, 0, 0);
    shot->FUN_00477700(position, facing, 1);
    if (object) {
        Type_004127b0 nearest(0, 0, 0);
        int at = ((Class_007372b8 *)object)->FUN_004777d0(position, &nearest);
        shot->FUN_0049d400(object, position, at, part);
    } else
        shot->FUN_0049ca20(position);
    if (object)
        object->give_up();
    shot->give_up();
}

// As far as the way is long
void Class_0073a9fc::FUN_0056ff90(Type_004127b0 *from, Type_004127b0 *to, int entry)
{
    BYTE facing[3] = { 0, 0, 0 };
    Class_00732114 *shot = make_shot((field_68 & 0xffff0000) + entry);
    shot->FUN_0049bea0(0, length_of(magnitude(from->field_0 - to->field_0),
                                    magnitude(from->field_2 - to->field_2),
                                    magnitude(from->field_4 - to->field_4)), 0, 0, 0);
    shot->FUN_00477700(from, facing, 1);
    shot->FUN_0049ca20(to);
    shot->give_up();
}
