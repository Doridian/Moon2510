// What a level's weather (Weather, src/weather.cpp) lets down: a
// lightning's shot at a tile and a meteor's from one point to another.
#include <windows.h>
#include "player.h"
#include "unit.h"
#include "shot.h"
#include "mapfind.h"
#include "angles.h"
#include "objectkind.h"

extern "C" void *__stdcall allocate_shot(unsigned size);   // the shots' pool

// A shot by an entry of a group, for no player: all may see it
static __forceinline Shot *make_shot(int entry)
{
    Shot *made = (Shot *)allocate_shot(sizeof(Shot));
    Shot *shot = made ? made->construct() : 0;
    shot->make_from_entry(entry);
    shot->set_seen_by(0xffff);
    return shot;
}

// On what stands there; half a tile above it if that has a shield left
void Weather::make_lightning_shot(Position *position, int entry)
{
    CountedObject *object = 0;
    BYTE facing[3] = { 0, 0, 0 };
    hittable_object_at(position->tile_x(), position->tile_y(), 0, &object);
    int part = 0;
    if (object && IS_A(object, OBJECT_ACTIVE)
        && ((PlacedObject *)object)->GetShield() > 0) {
        position->z += 0x80;
        part = 1;
    }
    facing[1] = 0x40;
    Shot *shot = make_shot((lightning_entries & 0xffff0000) + entry);
    shot->set_shooter(0, 0x10, 0, 0, 0);
    shot->place_at(position, facing, 1);
    if (object) {
        Position nearest(0, 0, 0);
        int at = ((PlacedObject *)object)->nearest_target_point(position, &nearest);
        shot->aim_at_given_point(object, position, at, part);
    } else
        shot->aim_at_position(position);
    if (object)
        object->give_up();
    shot->give_up();
}

// As far as the way is long
void Weather::make_meteor_shot(Position *from, Position *to, int entry)
{
    BYTE facing[3] = { 0, 0, 0 };
    Shot *shot = make_shot((meteor_entries & 0xffff0000) + entry);
    shot->set_shooter(0, length_of(magnitude(from->x - to->x),
                                   magnitude(from->y - to->y),
                                   magnitude(from->z - to->z)), 0, 0, 0);
    shot->place_at(from, facing, 1);
    shot->aim_at_position(to);
    shot->give_up();
}
