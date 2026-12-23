// A mission (src/mission.h): made, given back, read and written, and the
// players' parts in its level.
#include <windows.h>
#include <string.h>
#include "mission.h"
#include "script.h"
#include "serial.h"

// The loops a mission's script may take in a tick
const int MISSION_BUDGET = 0x10000;

// A timer that never comes
const int NO_TIMER = 0x7fffffff;

// An array embedded, given back: its elements let go of
static __forceinline void end_goals(Class_0073ac34 *goals)
{
    set_vftable(goals, &Class_0073ac44::vftable);
    if (goals->field_4) {
        Class_0073ac34::Element *goal = goals->field_4;
        for (int count = goals->field_8; count; count--, goal++)
            goal->field_0.destroy();
        FUN_0071e2bc(goals->field_4);
        goals->field_4 = 0;
    }
    set_vftable(goals, &Class_0072b394::vftable);
}

static __forceinline void end_objects(Class_0073ab50 *objects)
{
    set_vftable(objects, &Class_0073ac00::vftable);
    if (objects->field_4) {
        Class_0073d150 **object = objects->field_4;
        for (int count = objects->field_8; count; count--, object++)
            FUN_00497010(object);
        FUN_0071e2bc(objects->field_4);
        objects->field_4 = 0;
    }
    set_vftable(objects, &Class_0072b394::vftable);
}

Class_0073ac34 *Class_0073ac34::FUN_005b5ae0(unsigned flags)
{
    end_goals(this);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073ac24 *Class_0073ac24::FUN_00590150()
{
    ((Class_0073d16c *)this)->FUN_006ffce0();
    construct_array(&field_50);
    construct_array(&field_64);
    construct_array(&field_80);
    set_vftable(this, &vftable);
    field_48 = 0;
    field_4c = 0;
    field_7c = 0;
    memset(field_8, 0, sizeof field_8);
    field_78 = 1;
    return this;
}

Class_0073ac24 *Class_0073ac24::FUN_00590300(Class_0073a940 *level, Type_006ce670 *script)
{
    ((Class_0073d16c *)this)->FUN_006ffce0();
    construct_array(&field_50);
    construct_array(&field_64);
    construct_array(&field_80);
    set_vftable(this, &vftable);
    field_7c = 0;
    field_4c = level;
    field_48 = script;
    if (script)
        script->FUN_006ce660(MISSION_BUDGET);
    if (field_48)
        field_48->field_0.mission = this;
    for (int i = 0; i < 8; i++)
        field_94[i] = NO_TIMER;
    memset(field_8, 0, sizeof field_8);
    field_78 = 1;
    return this;
}

Class_0073ac24 *Class_0073ac24::FUN_005901d0(unsigned flags)
{
    set_vftable(this, &vftable);
    if (field_48) {
        Type_006ce670 *script = field_48;
        script->FUN_006ce200();
        FUN_0071e2bc(script);
        field_48 = 0;
    }
    end_objects(&field_80);
    field_64.destruct();
    end_goals(&field_50);
    ((Class_0073d16c *)this)->FUN_0054f920();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

int Class_0073ac24::FUN_005903b0()
{
    memset(field_8, 0, sizeof field_8);
    return 1;
}

// A player's part in the level: a player who is destroyed with a level has
// one in the first only
static __forceinline Class_00733b90 *part_in(Class_00730a1c *player, int level)
{
    if (player && (player->field_50 || !level))
        return player->FUN_0046ded0(level);
    return 0;
}

int Class_0073ac24::FUN_005903d0()
{
    int level = level_index(field_4c);
    for (int i = 0; i < 16; i++) {
        Class_00733b90 *part = part_in(DAT_00767a6c[i], level);
        if (part)
            field_8[i] = part;
    }
    return 1;
}

void Class_0073ac24::FUN_00590430(Class_00730a1c *player)
{
    Class_00733b90 *part = part_in(player, level_index(field_4c));
    if (part)
        field_8[part->field_1c] = part;
}

void Class_0073ac24::FUN_00590480(Class_00730a1c *player)
{
    int level = level_index(field_4c);
    if (player) {
        Class_00733b90 *part = player->FUN_0046ded0(level);
        if (part)
            field_8[part->field_1c] = 0;
    }
}

int Class_0073ac24::FUN_005904d0(Class_0073d078 *stream)
{
    for (int i = 0; i < 16; i++)
        stream->FUN_006ef240((Class_0073d150 **)&field_8[i]);
    Type_006ce670_0 owner;
    owner.mission = this;
    if (!FUN_006ce550(stream, &field_48, owner))
        return 0;
    stream->FUN_006ef240((Class_0073d150 **)&field_4c);
    if (!(&field_50)->FUN_005b55f0(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!(&field_64)->LS_00525ff0(stream))
        stream->field_8 = STATUS_MISUSE;
    stream->FUN_006f4590(&field_7c, 4);
    if (!(&field_80)->FUN_004159c0(stream))
        stream->field_8 = STATUS_MISUSE;
    stream->FUN_006f4590(&field_78, 4);
    for (int j = 0; j < 8; j++)
        stream->FUN_006f4590(&field_94[j], 4);
    return 1;
}

static __forceinline void write_word_of(Class_0073d078 *stream, int word)
{
    stream->FUN_006f4990(&word, 4);
}

int Class_0073ac24::FUN_005905b0(Class_0073d078 *stream)
{
    for (int i = 0; i < 16; i++)
        stream->FUN_006ef0b0((Class_0073d150 *)field_8[i]);
    if (!FUN_006ce5e0(stream, field_48))
        return 0;
    stream->FUN_006ef0b0((Class_0073d150 *)field_4c);
    if (!(&field_50)->FUN_005b5750(stream))
        stream->field_8 = STATUS_MISUSE;
    if (!(&field_64)->LS_00526130(stream))
        stream->field_8 = STATUS_MISUSE;
    write_word_of(stream, field_7c);
    if (!(&field_80)->FUN_00474150(stream))
        stream->field_8 = STATUS_MISUSE;
    write_word_of(stream, field_78);
    for (int j = 0; j < 8; j++)
        write_word_of(stream, field_94[j]);
    return 1;
}
