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
static __forceinline void end_goals(GoalArray *goals)
{
    set_vftable(goals, &GoalArrayBase::vftable);
    if (goals->elements) {
        GoalArray::Element *goal = goals->elements;
        for (int count = goals->count; count; count--, goal++)
            goal->goal_text.destroy();
        deallocate(goals->elements);
        goals->elements = 0;
    }
    set_vftable(goals, &ArrayRoot::vftable);
}

static __forceinline void end_objects(CountedObjectArray *objects)
{
    set_vftable(objects, &CountedObjectArrayBase::vftable);
    if (objects->elements) {
        CountedObject **object = objects->elements;
        for (int count = objects->count; count; count--, object++)
            FUN_004048d0(object);
        deallocate(objects->elements);
        objects->elements = 0;
    }
    set_vftable(objects, &ArrayRoot::vftable);
}

GoalArray *GoalArray::deleting_destructor(unsigned flags)
{
    end_goals(this);
    if (flags & 1)
        deallocate(this);
    return this;
}

Mission *Mission::construct_empty()
{
    ((CountedRoot *)this)->construct();
    construct_array(&goals);
    construct_array(&briefings);
    construct_array(&field_80);
    set_vftable(this, &vftable);
    script = 0;
    level = 0;
    mission_flags = 0;
    memset(parts_by_number, 0, sizeof parts_by_number);
    result = 1;
    return this;
}

Mission *Mission::construct(Level *level, RunningScript *script)
{
    ((CountedRoot *)this)->construct();
    construct_array(&goals);
    construct_array(&briefings);
    construct_array(&field_80);
    set_vftable(this, &vftable);
    mission_flags = 0;
    this->level = level;
    this->script = script;
    if (script)
        script->set_loop_budget(MISSION_BUDGET);
    if (this->script)
        this->script->owner.mission = this;
    for (int i = 0; i < 8; i++)
        timers[i] = NO_TIMER;
    memset(parts_by_number, 0, sizeof parts_by_number);
    result = 1;
    return this;
}

Mission *Mission::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (script) {
        RunningScript *script = this->script;
        script->end();
        deallocate(script);
        this->script = 0;
    }
    end_objects(&field_80);
    briefings.destruct();
    end_goals(&goals);
    ((CountedRoot *)this)->destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Mission::forget_parts()
{
    memset(parts_by_number, 0, sizeof parts_by_number);
    return 1;
}

// A player's part in the level: a player who is destroyed with a level has
// one in the first only
static __forceinline PlayerPart *part_in(Player *player, int level)
{
    if (player && (player->outlives_level || !level))
        return player->part_in(level);
    return 0;
}

int Mission::find_parts()
{
    int level = level_index(this->level);
    for (int i = 0; i < 16; i++) {
        PlayerPart *part = part_in(g_players[i], level);
        if (part)
            parts_by_number[i] = part;
    }
    return 1;
}

void Mission::add_player_part(Player *player)
{
    PlayerPart *part = part_in(player, level_index(level));
    if (part)
        parts_by_number[part->player_number] = part;
}

void Mission::remove_player_part(Player *player)
{
    int level = level_index(this->level);
    if (player) {
        PlayerPart *part = player->part_in(level);
        if (part)
            parts_by_number[part->player_number] = 0;
    }
}

int Mission::read(Stream *stream)
{
    for (int i = 0; i < 16; i++)
        stream->read_object((CountedObject **)&parts_by_number[i]);
    ScriptOwner owner;
    owner.mission = this;
    if (!read_running_script(stream, &script, owner))
        return 0;
    stream->read_object((CountedObject **)&level);
    if (!(&goals)->read(stream))
        stream->status = STATUS_MISUSE;
    if (!(&briefings)->read(stream))
        stream->status = STATUS_MISUSE;
    stream->read(&mission_flags, 4);
    if (!(&field_80)->read(stream))
        stream->status = STATUS_MISUSE;
    stream->read(&result, 4);
    for (int j = 0; j < 8; j++)
        stream->read(&timers[j], 4);
    return 1;
}

static __forceinline void write_word_of(Stream *stream, int word)
{
    stream->write(&word, 4);
}

int Mission::write(Stream *stream)
{
    for (int i = 0; i < 16; i++)
        stream->write_object((CountedObject *)parts_by_number[i]);
    if (!write_running_script(stream, script))
        return 0;
    stream->write_object((CountedObject *)level);
    if (!(&goals)->write(stream))
        stream->status = STATUS_MISUSE;
    if (!(&briefings)->FUN_00526130(stream))
        stream->status = STATUS_MISUSE;
    write_word_of(stream, mission_flags);
    if (!(&field_80)->write(stream))
        stream->status = STATUS_MISUSE;
    write_word_of(stream, result);
    for (int j = 0; j < 8; j++)
        write_word_of(stream, timers[j]);
    return 1;
}
