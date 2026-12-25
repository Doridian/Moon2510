// The units' base class (CActive, src/unit.h): the buildings, the
// vehicles and the units with a list derive from it. Its own base's functions are in src/unitroot.cpp.
#include <windows.h>
#include <math.h>
#include "address.h"
#include "unitbase.h"
#include "player.h"
#include "game.h"
#include "mesh.h"
#include "building.h"
#include "vehicle.h"
#include "command.h"
#include "part.h"
#include "stream.h"
#include "serial.h"
#include "lists.h"
#include "shot.h"
#include "port.h"
#include "buildingkind.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitvalues.h"

// The game's debug output's texts, by address
extern "C" const char DAT_00740ff8[];
extern "C" const char DAT_00741040[];
extern "C" const char DAT_00741084[];
extern "C" const char DAT_007410ac[];
extern "C" const char DAT_007410f8[];

// A player's part read, and written, by its player's number and level
extern "C" int __stdcall FUN_00477350(Stream *stream, PlayerPart **part);
extern "C" int __stdcall FUN_004773e0(Stream *stream, PlayerPart *part);

// Random's step: 0 to 0x7fff
static __forceinline int next_random()
{
    g_random_state = g_random_state * 0x343fd + 0x269ec3;
    return (g_random_state >> 16) & 0x7fff;
}

// Whether 0x7fff over it, times ten, isn't 0: most often it isn't
static __forceinline int chance()
{
    return 0x7fff / ((next_random() + 1) * 10);
}

int CountedObject::release_reference()
{
    return give_up();
}

CActive *CActive::construct()
{
    PlacedObject::construct();
    int i;
    for (i = 0; i < 4; i++)
        ammunition_objects[i] = 0;
    for (i = 0; i < 4; i++)
        mounts[i] = 0;
    voice = 0;
    held_target = 0;
    command = 0;
    commands.construct();
    set_vftable(this, &vftable);
    owner_part = 0;
    leader = 0;
    for (i = 0; i < 4; i++)
        clear(ammunition_objects[i], g_null_object_active);
    for (i = 0; i < 4; i++)
        clear(mounts[i], g_null_object_active);
    paint_number = 0xff;
    shield_entry = -1;
    command_index = -1;
    field_90 = -1;
    electronics = 0;
    overheat_ticks = 0;
    is_shield_on = 0;
    shield_ticks = 0;
    shield_cost = 0;
    seen_by = 0;
    seen_by_before = 0;
    field_be = 0;
    field_c0 = 0;
    field_c3 = 0;
    field_c4 = 0;
    light_mode = 0;
    lights_on = 0;
    kept_timed_flags = 0;
    recycle_percent = 0xff;
    command_flags = 0;
    weapon_flags = 0;
    last_hit_tick = 0;
    return this;
}

CActive *CActive::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    commands.destruct();
    let_go(command);
    let_go(held_target);
    if (voice)
        voice->release_reference();
    let_go_all(mounts, 4);
    let_go_all(ammunition_objects, 4);
    PlacedObject::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void CActive::destruct()
{
    set_vftable(this, &vftable);
    commands.destruct();
    let_go(command);
    let_go(held_target);
    if (voice)
        voice->release_reference();
    let_go_all(mounts, 4);
    let_go_all(ammunition_objects, 4);
    PlacedObject::destruct();
}

int CActive::own_make_from_entry(int entry)
{
    if (!PlacedObject::own_make_from_entry(entry))
        return 0;
    int i;
    for (i = 0; i < 4; i++)
        clear(ammunition_objects[i], g_null_object_active);
    for (i = 0; i < 4; i++)
        clear(mounts[i], g_null_object_active);
    DWORD *values = entry_values;
    seen_by = 0;
    max_temperature = (WORD)values[0x44 / 4];
    temperature = 0;
    surrounding_temperature = 0;
    int one;
    switch (mesh->turned_footprints[0] & 0xffff) {
    case 0x1:
    case 0x2:
    case 0x4:
    case 0x8:
    case 0x10:
    case 0x20:
    case 0x40:
    case 0x80:
    case 0x100:
    case 0x200:
    case 0x400:
    case 0x800:
    case 0x1000:
    case 0x2000:
    case 0x4000:
    case 0x8000:
        one = 1;
        break;
    default:
        one = 0;
    }
    is_one_tile = one;
    destroyed_count = 0;
    rank = 0;
    if (values[0x4c / 4] & 1)
        flags |= FLAG_ELECTRONICS_RECOVER;
    else
        flags &= ~FLAG_ELECTRONICS_RECOVER;
    if (values[0x3c / 4] > 0) {
        flags |= FLAG_REPAIRS_ITSELF;
        if (flags & FLAG_REPAIRS_ITSELF)
            flags |= FLAG_REPAIRING;
    } else
        flags &= ~FLAG_REPAIRS_ITSELF;
    return 1;
}

// Its temperature starts at the level's part of the most it can take: the
// level's daylight (-45 to 300), from its lowest, over the whole range
void CActive::own_set_up(int number)
{
    MapObject::set_up(number);
    temperature = surrounding_temperature = (WORD)((player_part()->get_level()->daylight + 45)
                                                   * max_temperature / 345);
    if (entry_values[VALUE_VOICE] != -1 && player_part()->player->is_shown) {
        MessageSoundArray *held = load_message_sounds(entry_values[VALUE_VOICE]);
        if (held) {
            if (voice)
                voice->release_reference();
            voice = held;
        }
    }
}

// As it's destroyed: its weapons told they have no unit, and let go of
void CActive::own_release_held()
{
    int i;
    for (i = 0; i < 4; i++)
        if (ammunition_objects[i]) {
            ammunition_objects[i]->parent = 0;
            clear(ammunition_objects[i], g_null_object_active);
        }
    for (i = 0; i < 4; i++)
        if (mounts[i]) {
            mounts[i]->parent = 0;
            clear(mounts[i], g_null_object_active);
        }
    PlacedObject::own_release_held();
}

void CActive::own_release_all()
{
    MapObject::FUN_004a7da0();
    int i;
    for (i = 0; i < 4; i++)
        if (ammunition_objects[i])
            ammunition_objects[i]->release_all();
    for (i = 0; i < 4; i++)
        if (mounts[i])
            mounts[i]->release_all();
    clear(command, g_null_object_active);
    clear(held_target, g_null_object_active);
    commands.remove_all();
}

// Its voice is found again, if its player is the one shown
int CActive::own_read(Stream *stream)
{
    int result = PlacedObject::own_read(stream);
    if (!result)
        return result;
    result = FUN_00477350(stream, &owner_part);
    if (!result)
        return result;
    stream->read_object((CountedObject **)&leader);
    int i;
    for (i = 0; i < 4; i++)
        read_object(stream, ammunition_objects[i]);
    for (i = 0; i < 4; i++)
        read_object(stream, mounts[i]);
    read_value(stream, field_90);
    if (entry_values[VALUE_VOICE] != -1 && player_part()->player->is_shown) {
        MessageSoundArray *voice = load_message_sounds(entry_values[VALUE_VOICE]);
        if (!voice)
            return 0;
        if (this->voice)
            this->voice->release_reference();
        this->voice = voice;
    }
    read_value(stream, paint_number);
    read_value(stream, electronics);
    read_value(stream, max_temperature);
    read_value(stream, temperature);
    read_value(stream, surrounding_temperature);
    read_value(stream, overheat_ticks);
    read_value(stream, is_shield_on);
    read_value(stream, shield_entry);
    read_value(stream, shield);
    read_value(stream, max_shield);
    read_value(stream, shield_flash);
    read_value(stream, shield_ticks);
    read_value(stream, shield_cost);
    read_value(stream, destroyed_count);
    read_value(stream, rank);
    read_value(stream, seen_by_before);
    read_value(stream, field_be);
    read_value(stream, field_c0);
    read_value(stream, weapon_flags);
    read_value(stream, field_c3);
    read_value(stream, field_c4);
    read_value(stream, light_mode);
    read_value(stream, kept_timed_flags);
    read_value(stream, recycle_percent);
    read_object(stream, held_target);
    read_value(stream, last_hit_tick);
    read_object(stream, command);
    read_value(stream, command_flags);
    if (!commands.FUN_004159c0(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, command_index);
    return 1;
}

int CActive::own_write(Stream *stream)
{
    int result = PlacedObject::own_write(stream);
    if (!result)
        return result;
    result = FUN_004773e0(stream, owner_part);
    if (!result)
        return result;
    stream->write_object((CountedObject *)leader);
    int i;
    for (i = 0; i < 4; i++)
        stream->write_object(ammunition_objects[i]);
    for (i = 0; i < 4; i++)
        stream->write_object(mounts[i]);
    write_value(stream, field_90);
    write_value(stream, paint_number);
    write_value(stream, electronics);
    write_value(stream, max_temperature);
    write_value(stream, temperature);
    write_value(stream, surrounding_temperature);
    write_value(stream, overheat_ticks);
    write_value(stream, is_shield_on);
    write_value(stream, shield_entry);
    write_value(stream, shield);
    write_value(stream, max_shield);
    write_value(stream, (BYTE)shield_flash);
    write_value(stream, (BYTE)shield_ticks);
    write_value(stream, shield_cost);
    write_value(stream, destroyed_count);
    write_value(stream, rank);
    write_value(stream, seen_by_before);
    write_value(stream, field_be);
    write_value(stream, field_c0);
    write_value(stream, weapon_flags);
    write_value(stream, field_c3);
    write_value(stream, field_c4);
    write_value(stream, light_mode);
    write_value(stream, kept_timed_flags);
    write_value(stream, recycle_percent);
    stream->write_object(held_target);
    write_value(stream, last_hit_tick);
    stream->write_object(command);
    write_value(stream, (int)command_flags);
    if (!commands.FUN_00474150(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, command_index);
    return 1;
}

void CActive::own_put_from_save()
{
    PlacedObject::put_from_save();      // its own of the base's
    if (flags & FLAG_ON_MAP)
        FUN_005474c0();
}

// For each row of a circle 32 tiles around, its first and last tile, 32 the
// middle; row 1 is another: its middle three tiles alone
extern "C" int g_circle_rows[32][65][2];

extern "C" void FUN_0040d030()
{
    int id = g_parameters.FUN_004ba710(9) & 0xffff0000;
    for (int rank = 0; rank < 9; rank++) {
        ParameterValue *values = entry_values(id + rank);
        for (int i = 0; i < 6; i++)
            g_rank_values[rank][i] = values[i].word;
    }
}

MapObject *CActive::own_child(int index)
{
    return ammunition_objects[index];
}

int CActive::own_put_child(MapObject *weapon, int index, int on_it)
{
    DWORD *values = entry_values;
    if (index == -1) {
        for (index = 0; index < 4; index++)
            if (!ammunition_objects[index] && values[0x6c / 4 + index])
                break;
    }
    if (index >= 4)
        return 0;
    if (ammunition_objects[index] && !on_it)
        return 0;
    if (on_it)
        ammunition_objects[index]->put_child(weapon, -1, 0);
    else {
        hold(ammunition_objects[index], weapon);
        ammunition_objects[index]->set_owner(this);
    }
    if (IS_A(weapon, OBJECT_WEAPON))
        weapon_flags |= 1;
    return 1;
}

int CActive::own_remove_child(MapObject *weapon, int index)
{
    // The index found is dropped: the one tested is -1, the slot before
    int i;
    if (index == -1)
        for (i = 0; i < 4 && ammunition_objects[i] != weapon; i++)
            ;
    if (index < 4 && ammunition_objects[index] == weapon) {
        ammunition_objects[index]->parent = 0;
        clear(ammunition_objects[index], g_null_object_active);
        return 1;
    }
    return 0;
}

int CActive::own_remove_ammunition_object(int index)
{
    if (index != -1) {
        ammunition_objects[index]->parent = 0;
        clear(ammunition_objects[index], g_null_object_active);
    } else
        for (int i = 0; i < 4; i++)
            if (ammunition_objects[i]) {
                ammunition_objects[i]->parent = 0;
                clear(ammunition_objects[i], g_null_object_active);
            }
    return 1;
}

BYTE CActive::FUN_0040d2e0()
{
    return weapon_flags;
}

int CActive::FUN_0040d2f0()
{
    if (paint_number == 0xff)
        return player_part()->player->colour;
    return paint_number;
}

void CActive::own_position_of_part(MapObject *weapon, Position *out)
{
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i] == weapon) {
            mesh->point_of_slot(i, 0, out);
            return;
        }
}

void CActive::own_place_of_part(MapObject *weapon, BYTE *direction, BYTE *angle)
{
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i] == weapon) {
            *angle = mesh->mesh_slots[i].angle;
            *direction = mesh->mesh_slots[i].direction;
            return;
        }
}

int CActive::number_of_weapon(MapObject *weapon)
{
    for (int i = 0; i < 4; i++) {
        MapObject *one = child(i);
        if (one == weapon)
            return i * 2;
        if (one && one->child(0) == weapon)
            return i * 2 + 1;
    }
    return -1;
}

MapObject *CActive::own_mounted_object(int index)
{
    return mounts[index];
}

int CActive::own_mount_object(MapObject *object, int index)
{
    if (index == -1) {
        for (index = 0; index < 4; index++)
            if (!mounts[index])
                break;
    }
    if (index >= 4 || mounts[index])
        return 0;
    hold(mounts[index], object);
    mounts[index]->set_owner(this);
    return 1;
}

int CActive::FUN_0040d4a0(MapObject *object, int index)
{
    int i;
    if (index == -1)
        for (i = 0; i < 4 && mounts[i] != object; i++)
            ;
    if (index < 4 && mounts[index] == object) {
        mounts[index]->parent = 0;
        clear(mounts[index], g_null_object_active);
        return 1;
    }
    return 0;
}

int CActive::own_unmount_object(int index)
{
    if (index != -1) {
        mounts[index]->parent = 0;
        clear(mounts[index], g_null_object_active);
    } else
        for (int i = 0; i < 4; i++)
            if (mounts[i]) {
                mounts[i]->parent = 0;
                clear(mounts[i], g_null_object_active);
            }
    return 1;
}

void CActive::own_leave_map(int how)
{
    if (how == 0) {
        if (leader)
            leader->FUN_004c4150(this);
    } else if (how == 2) {
        commands.remove_all();
        command_index = -1;
    }
    PlacedObject::own_leave_map(how);
}

void CActive::own_be_destroyed()
{
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            ammunition_objects[i]->be_destroyed();
    if (!leader || leader->units.count > 1)
        if (IS_A(this, OBJECT_BUILDING)) {
            if (!(((Building *)this)->building_flags & 0x10))
                player_part()->say_at(0x17, &position, 0);
        } else
            player_part()->say_at(0xf, &position, 0);
    MapObject::FUN_004a7da0();
}

void CActive::own_leave_track()
{
    MapObject::leave_track();
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            ammunition_objects[i]->leave_track();
}

MapObject *CActive::own_leave_remains(int amount, int kinds)
{
    MapObject *result = MapObject::leave_remains(amount, kinds);
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            ammunition_objects[i]->leave_remains(0, 0);
    return result;
}

void CActive::own_fit_shield(int shield)
{
    if (shield != -1 && entry_values[VALUE_SHIELD_GROUP] != -1) {
        int id = (entry_values[VALUE_SHIELD_GROUP] & 0xffff0000) + shield;
        shield_entry = shield;
        if (id == -1)
            return;
        ParameterValue *values = ::entry_values(id);
        if (values) {
            is_shield_on = 1;
            max_shield = this->shield = (WORD)values[1].word;
            shield_flash = (signed char)values[2].word;
            shield_ticks = 0;
            return;
        }
    }
    is_shield_on = 0;
}

void CActive::FUN_0040d860(int id)
{
    field_90 = id;
}

int CActive::FUN_0040d870()
{
    return field_90;
}

// Hit: a shield takes what it can of the kinds with bit 2, and lets bit 1's
// by; its strings call it Hit
int CActive::Hit(const Position *position, int part, int amount, unsigned kinds)
{
    if (is_shield_on && shield > 0) {
        if (kinds & 4) {
            if (amount > shield) {
                amount -= shield;
                shield = 0;
                if (!shield_ticks)
                    shield_ticks = shield_flash;
                ::FUN_004a7da0(DAT_00741084, 0);
            } else {
                shield -= amount;
                if (!shield_ticks)
                    shield_ticks = shield_flash;
                ::FUN_004a7da0(DAT_00741084, shield);
                return 0;
            }
        } else if (!(kinds & 2))
            return 0;
    }
    return PlacedObject::take_hit(position, part, amount, kinds);
}

// Hit by a shot. It tells its player, but for its friends' shots takes who
// shot it as the one to answer; the shield takes what it can as in Hit; then
// by the shot's kind it gets hotter, loses its electronics or is hit
int CActive::own_take_shot(Shot *shot, const Position *position, int part,
                           int amount, int kinds, int *held, int now)
{
    *held = 0;
    if (now) {
        if (IS_A(this, OBJECT_BUILDING)) {
            Building *building = (Building *)this;
            if (building->get_makes_units())
                player_part()->say_at(0, &this->position, 0);
            else if (building->building_kind == BUILDING_SPACE_STATION)
                player_part()->say_at(2, &this->position, 0);
            else
                player_part()->say_at(1, &this->position, 0);
        } else
            FUN_00410720(5, &this->position);
        player_part()->FUN_004cb660();
        MapObject *shooter = shot->shooter;
        if (shooter) {
            PlayerPart *his = shooter->player_part();
            PlayerPart *mine = player_part();
            if (!mine->is_friend(his)) {
                hold(held_target, (CountedObject *)shooter);
                FUN_0049bd90_s337();
            }
            last_hit_tick = g_world_tick;
        }
        if (shot->effect_kind() == 1)
            cover = 0;
    }
    if (is_shield_on && shield > 0) {
        if (kinds & 4) {
            if (amount > shield) {
                amount -= shield;
                shield = 0;
                if (!shield_ticks)
                    shield_ticks = shield_flash;
                ::FUN_004a7da0(DAT_00741084, 0);
            } else {
                shield -= amount;
                if (!shield_ticks)
                    shield_ticks = shield_flash;
                ::FUN_004a7da0(DAT_00741084, shield);
                *held = 1;
                return 0;
            }
        } else if (!(kinds & 2))
            return 0;
    }
    if (shot->effect_kind() == 1) {
        temperature += amount;
        ::FUN_004a7da0(DAT_00741040, temperature, max_temperature);
        if (temperature > max_temperature) {
            tell_and_destroy(0, 0);
            return 1;
        }
        if (!overheat_ticks)
            overheat_ticks = 10;
        return 0;
    }
    if (shot->effect_kind() == 12) {
        electronics += amount * 10;
        if (electronics > 0x400)
            electronics = 0x400;
        if (!(flags & FLAG_DISABLED) && electronics > entry_values[VALUE_MAX_ELECTRONICS])
            FUN_00411e50();
        ::FUN_004a7da0(DAT_00740ff8, electronics);
        return 0;
    }
    if (shot->effect_kind() == 3) {
        electronics += amount;
        if (electronics > 0x400)
            electronics = 0x400;
        if (!(flags & FLAG_DISABLED) && electronics > entry_values[VALUE_MAX_ELECTRONICS])
            FUN_00411e50();
        ::FUN_004a7da0(DAT_00740ff8, electronics);
        return PlacedObject::own_take_shot(shot, position, part, amount, kinds, held, 1);
    }
    return PlacedObject::own_take_shot(shot, position, part, amount, kinds, held, 1);
}

// Hit by a laser wall, as its strings call it: what the shield leaves goes
// to its temperature, and over the most it takes destroys it
int CActive::HitByLaserWall(int amount)
{
    if (is_shield_on && shield > 0) {
        if (amount > shield) {
            amount -= shield;
            shield = 0;
            if (!shield_ticks)
                shield_ticks = shield_flash;
            ::FUN_004a7da0(DAT_007410f8, 0);
        } else {
            shield -= amount;
            if (!shield_ticks)
                shield_ticks = shield_flash;
            ::FUN_004a7da0(DAT_00741084, shield);
            return 0;
        }
    }
    temperature += amount;
    ::FUN_004a7da0(DAT_007410ac, temperature, max_temperature);
    if (temperature > max_temperature) {
        tell_and_destroy(0, 0);
        return 1;
    }
    if (!overheat_ticks)
        overheat_ticks = 10;
    return 0;
}

// What its weapons say to a shot coming at it, joined, up to the first bit 1
BYTE CActive::own_answer_shot(CountedObject *object)
{
    BYTE all = 0;
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i]) {
            all |= ammunition_objects[i]->answer_shot(object);
            if (all & 2)
                return all;
        }
    return all;
}

CountedObject *CActive::own_get_last_shooter()
{
    return held_target;
}

void CActive::own_forget_last_shooter()
{
    clear(held_target, g_null_object_active);
}

int CActive::own_set_player_part(PlayerPart *part)
{
    owner_part = part;
    if (part) {
        PlayerPart *own = player_part();
        seen_by |= own->lent_view | own->friends;
    }
    return 1;
}

void CActive::FUN_0040deb0(int player)
{
    paint_number = (BYTE)player;
    if (is_seen_by(g_sight_shown_bit))
        show_on_tiles(1);
}

UnitList *CActive::get_leader()
{
    return leader;
}

int CActive::set_leader(UnitList *list, int leaves_first)
{
    if (leader && leaves_first && !leader->let_go_of_unit(this, 0, 0, 0))
        return 0;
    leader = list;
    if (list && !list->FUN_004c2a70(this)) {
        leader = 0;
        return 0;
    }
    return 1;
}

int CActive::FUN_0040df50(UnitList *list)
{
    leader = list;
    return 1;
}

// A command done, or dropped (done 0): the next begun. While they repeat,
// one dropped is taken out, and after the last comes the first again
void CActive::end_command(UnitCommand *command, int done)
{
    if (leader) {
        leader->end_command(command, done);
        return;
    }
    if (!(command_flags & 4) || command_index == -1 || command_index >= commands.count)
        return;
    if (command_index == -2) {
        if (commands.count > 0) {
            command_index = 0;
            hold(this->command, commands.elements[command_index]);
        }
        return;
    }
    if (commands.elements[command_index] != command)
        return;
    if (!done && (command_flags & 8))
        commands.remove_at(command_index);
    else
        command_index++;
    if (command_index < commands.count)
        hold(this->command, commands.elements[command_index]);
    else if (command_flags & 8) {
        if (commands.count > 0) {
            command_index = 0;
            hold(this->command, commands.elements[command_index]);
        } else {
            command_index = -1;
            command_flags &= ~0xc;
        }
    } else {
        command_index = -1;
        command_flags &= ~4;
    }
}

// The parts of its tick: what heats it cools, and its electronics come back;
// 0 while they're over what it takes, as it does no more
__forceinline BYTE CActive::repaired_by()
{
    return (field_c4 >> 4) & 0xf;
}

__forceinline void CActive::cool()
{
    if (overheat_ticks > 0 && --overheat_ticks == 0 && --temperature > surrounding_temperature)
        overheat_ticks = 10;
}

__forceinline void CActive::move_with(int bits)
{
    if (bits & 1)
        LS_0040ed90();
}

__forceinline int CActive::recover(int bits)
{
    if (electronics > 0) {
        if (electronics < 0x400 || (flags & FLAG_ELECTRONICS_RECOVER)) {
            electronics--;
            if ((flags & FLAG_DISABLED) && electronics <= entry_values[VALUE_MAX_ELECTRONICS])
                FUN_00411e70();
        }
        if (flags & FLAG_DISABLED) {
            if (lights_on)
                set_lights(0);
            move_with(bits);
            return 0;
        }
    }
    return 1;
}

__forceinline void CActive::recharge()
{
    if (shield_ticks > 0) {
        if (field_c3 & 0x88) {
            shield_ticks -= (field_c4 >> 8) & 0xf;
            while (shield_ticks <= 0 && shield < max_shield) {
                shield++;
                if (shield < max_shield)
                    shield_ticks += shield_flash;
                else
                    shield_ticks = 0;
            }
        } else if (--shield_ticks == 0 && shield < max_shield) {
            shield++;
            if (shield < max_shield)
                shield_ticks = shield_flash;
        }
    }
}

int CActive::own_tick(int bits)
{
    if (!MapObject::tick(bits))
        return 0;
    if (command) {
        UnitCommand *command;
        start(command, this->command);
        clear(this->command, g_null_object_active);
        give_command(command);
        let_go(command);
    }
    if (!light_mode)
        switch_lights_by_time();
    cool();
    if (!recover(bits))
        return 0;
    if (!(g_world_tick & 0xf) && (flags & FLAG_REPAIRING)) {
        if (field_c3 & 0x44)
            hit_points += repaired_by() * (WORD)entry_values[VALUE_REPAIR];
        else
            hit_points += (WORD)entry_values[VALUE_REPAIR];
        if (hit_points > max_hp())
            hit_points = max_hp();
    }
    recharge();
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            ammunition_objects[i]->tick(bits);
    move_with(bits);
    return 1;
}

int CActive::FUN_0040eaf0(int bits)
{
    if (!light_mode)
        switch_lights_by_time();
    cool();
    if (!recover(bits))
        return 0;
    if (!(g_world_tick & 0xf) && (flags & FLAG_REPAIRING)) {
        int repaired = entry_values[VALUE_REPAIR];
        if (repaired > 0) {
            if (field_c3 & 0x44)
                hit_points += repaired_by() * repaired;
            else
                hit_points += repaired;
            if (hit_points > max_hp())
                hit_points = max_hp();
        }
    }
    recharge();
    move_with(bits);
    return 1;
}

// Slot 20 called with 0xff or 0, by the time of day (the tick's bits 6 to
// 13): 0 from 0x51 to 0xc2, at a random tick of the eleven values before
// and after, and 0xff the rest of the time or in a tunnel
void CActive::switch_lights_by_time()
{
    if ((position.z & 0xe000) == 0x2000) {
        set_lights(0xff);
        return;
    }
    int time = (g_world_tick >> 6) & 0xff;
    if (time > 0x50 && time < 0xc3) {
        if (lights_on != 0)
            set_lights(0);
    } else if (time < 0x46 || time > 0xcd) {
        if (lights_on != 0xff)
            set_lights(0xff);
    } else if (time <= 0x50) {
        if (lights_on != 0 && chance())
            set_lights(0);
    } else if (time >= 0xc3) {
        if (lights_on == 0 && chance())
            set_lights(0xff);
    } else
        set_lights(0xff);
}

int CActive::own_sight_range()
{
    int most = entry_values[VALUE_SIGHT];
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i]) {
            int one = ammunition_objects[i]->sight_range();
            if (one > most)
                most = one;
        }
    return g_rank_values[(WORD)get_rank()][4] + most;
}

// Repaired by so many hit points and so much of the electronics: both at
// once, or the electronics first. Whether it's done, the electronics down
// to half of VALUE_MAX_ELECTRONICS
int CActive::FUN_0040ff20(WORD hp, int electronics, int both)
{
    WORD most = max_hp();
    int hurt = hit_points < most;
    int jammed = this->electronics > 0;
    if (both) {
        if (hurt) {
            if ((hit_points += hp) >= most) {
                hit_points = most;
                hurt = 0;
            }
        } else if (jammed) {
            int left = this->electronics - electronics;
            if (left < 0)
                left = 0;
            this->electronics = (WORD)left;
            if ((flags & FLAG_DISABLED) && this->electronics <= entry_values[VALUE_MAX_ELECTRONICS])
                FUN_00411e70();
        }
    } else {
        if (jammed) {
            int left = this->electronics - electronics;
            if (left < 0)
                left = 0;
            this->electronics = (WORD)left;
            if ((flags & FLAG_DISABLED) && this->electronics <= entry_values[VALUE_MAX_ELECTRONICS])
                FUN_00411e70();
        } else if (hurt) {
            if ((hit_points += hp) >= most) {
                hit_points = most;
                hurt = 0;
            }
        }
    }
    if (!hurt && this->electronics <= entry_values[VALUE_MAX_ELECTRONICS] >> 1)
        return 1;
    return 0;
}

// Given to a player's part, from its own: out of the list it's in, its
// commands dropped unless the two are friends, and its cell's counts moved
void CActive::own_change_player(PlayerPart *part, int given)
{
    kept_timed_flags = 0;
    if (leader)
        leader->let_go_of_unit(this, 0, 0, 1);
    field_90 = -1;
    PlayerPart *old = player_part();
    if (!old->is_friend(part)) {
        commands.set_size(0, -1, 1);
        command_flags = 0;
        command_index = -1;
    }
    if (flags & FLAG_ON_MAP)
        count_out(position.x >> 10, position.y >> 10, player_part()->player_number);
    set_player_part(part);
    if (!voice && entry_values[VALUE_VOICE] != -1 && player_part()->player->is_shown) {
        MessageSoundArray *held = load_message_sounds(entry_values[VALUE_VOICE]);
        if (held) {
            if (voice)
                voice->release_reference();
            voice = held;
        }
    }
    if (is_selected() && g_interface)
        g_interface->mark_level_of(this);
    if (flags & FLAG_ON_MAP)
        count_in(position.x >> 10, position.y >> 10, player_part()->player_number);
    paint_number = 0xff;
    if (is_seen_by(g_sight_shown_bit))
        show_on_tiles(1);
}

void CActive::FUN_00410200()
{
    electronics = 0;
    FUN_00411e70();
}

WORD CActive::own_max_hp()
{
    WORD most = PlacedObject::own_max_hp();
    return (WORD)(most + most * g_rank_values[rank][1] / 100);
}

WORD CActive::own_get_shield()
{
    if (is_shield_on)
        return shield;
    return 0;
}

WORD CActive::own_max_shield()
{
    if (is_shield_on)
        return max_shield;
    return 0;
}

WORD CActive::own_rank()
{
    if (field_c3 & 0x22) {
        int rank = (field_c4 & 0xf) + this->rank;
        if (rank > 8)
            return 8;
        return (WORD)rank;
    }
    return rank;
}

WORD CActive::own_max_rank()
{
    return 8;
}

WORD CActive::own_get_temperature()
{
    return temperature;
}

WORD CActive::own_max_temperature()
{
    return max_temperature;
}

WORD CActive::own_get_electronics()
{
    return electronics;
}

WORD CActive::own_max_electronics()
{
    return 0x400;
}

WORD CActive::own_get_ammo()
{
    WORD sum = 0;
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            sum += ammunition_objects[i]->GetAmmo();
    return sum;
}

WORD CActive::own_max_ammo()
{
    WORD sum = 0;
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            sum += ammunition_objects[i]->max_ammo();
    return sum;
}

void CActive::FUN_00410380(int daylight)
{
    surrounding_temperature = (WORD)((daylight + 45) * max_temperature / 345);
    if (temperature <= surrounding_temperature) {
        temperature = surrounding_temperature;
        overheat_ticks = 0;
    } else if (!overheat_ticks)
        overheat_ticks = 10;
}

void CActive::own_set_seen_by_player(int slow)
{
    if ((seen_by_before & g_sight_shown_bit) && !(seen_by & g_sight_shown_bit))
        show_on_tiles(0);
    seen_by_before = seen_by;
    PlayerPart *part = player_part();
    seen_by = part->lent_view | part->friends;
    field_c0 = field_be;
    if (!lights_on && entry_values[VALUE_UNIT_BITS] & UNIT_HIDES_IN_THE_DARK) {
        part = player_part();
        field_be |= ~(part->lent_view | part->friends);
    } else {
        field_be = 0;
    }
    field_c3 <<= 4;
}

int CActive::own_is_seen_by(WORD bits)
{
    return (seen_by_before | seen_by) & bits;
}

WORD CActive::own_players_seeing()
{
    return seen_by | seen_by_before;
}

int CActive::FUN_00410490(WORD bits)
{
    return (field_c0 | field_be) & bits;
}

int CActive::FUN_004104c0(WORD bits)
{
    WORD all = field_c0 | field_be;
    if (all && !(all & bits)) {
        PlayerPart *part = player_part();
        if (!(WORD)((seen_by_before | seen_by) & ~(part->lent_view | part->friends)))
            return 1;
    }
    return 0;
}

void CActive::own_seen_by_more(WORD bits)
{
    if ((g_sight_shown_bit & bits) && !(seen_by_before & bits)) {
        seen_by |= bits;
        show_on_tiles(1);
        return;
    }
    seen_by |= bits;
}

void CActive::FUN_00410560(WORD bits)
{
    seen_by |= bits;
}

void CActive::FUN_00410570(WORD bits)
{
    if (!lights_on && !(entry_values[VALUE_UNIT_BITS] & 0x20))
        field_be |= bits;
}

void CActive::FUN_00410590()
{
    field_c3 |= 1;
}

void CActive::FUN_004105a0(BYTE ranks)
{
    field_c3 |= 2;
    field_c4 = (field_c4 & 0xfff0) | ranks;
}

void CActive::FUN_004105d0(BYTE times)
{
    field_c3 |= 4;
    field_c4 = (field_c4 & 0xff0f) | (times << 4);
}

void CActive::FUN_00410610(BYTE times)
{
    field_c3 |= 8;
    field_c4 = (field_c4 & 0xf0ff) | (times << 8);
}

void CActive::set_told(int on, int told)
{
    if (on) {
        flags |= FLAG_SELECTED;
        if (told)
            FUN_00410690(0);
    } else
        flags &= ~FLAG_SELECTED;
}

int CActive::FUN_00410680()
{
    return flags & FLAG_SELECTED;
}

void CActive::FUN_00410690(int message)
{
    if (player_part()->get_game_interface()) {
        WORD most = max_hp();
        player_part()->FUN_004cb390(
            voice, message, hit_points > most * 2 / 3 ? 0 : hit_points > most / 3 ? 1 : 2);
    }
}

void CActive::FUN_00410720(int message, const Position *position)
{
    if (player_part()->get_game_interface()) {
        WORD most = max_hp();
        player_part()->FUN_004cb3d0(
            voice, message, position, hit_points > most * 2 / 3 ? 0 : hit_points > most / 3 ? 1
                : 2);
    }
}

void CActive::say_message(int message, int wait)
{
    player_part()->say(message, wait);
}

void CActive::say_message_at(int message, Position *position, int wait)
{
    player_part()->say_at(message, position, wait);
}

void CActive::FUN_00410800()
{
    if (player_part()->is_base == 1)
        player_part()->say(5, 0);
    else
        player_part()->say(4, 0);
}

void CActive::FUN_00410840()
{
    if (player_part()->is_base == 1)
        player_part()->say_at(7, &position, 0);
    else
        player_part()->say_at(6, &position, 0);
}

void CActive::FUN_00410890(int x, int y)
{
    x = (x + 1) << 10;
    y = (y + 1) << 10;
    {
        Position position((WORD)x, (WORD)y, 0);
        player_part()->say_at(0x15, &position, 0);
    }
    int level = level_index(player_part()->get_level());
    WORD allies = player_part()->player->allies;
    for (int i = 0; i < 16; i++)
        if ((allies & (1 << i)) && g_players[i] && g_players[i]->part_in(level)) {
            g_players[i]->part_in(level)->say_at(
                0x15, TEMPORARY(Position((WORD)x, (WORD)y, 0)), 0);
        }
}

// It has destroyed another unit: an enemy's counts towards its rank, whose
// hit points it then has in the same proportion, and its player's part
// counts the vehicles and the buildings, not some kinds of them
void CActive::count_destroyed(CActive *other)
{
    if (!other->player_part())
        return;
    PlayerPart *its = other->player_part();
    PlayerPart *part = player_part();
    if (part->is_enemy(its)) {
        destroyed_count++;
        int rank;
        for (rank = 0; rank <= 8; rank++)
            if (destroyed_count < DAT_00740fd0[rank])
                break;
        if (rank != this->rank) {
            WORD before = max_hp();
            this->rank = (BYTE)rank;
            WORD after = max_hp();
            hit_points = (WORD)(hit_points * after / before);
        }
    }
    part = player_part();
    if (IS_A(other, OBJECT_VEHICLE)) {
        int player = other->player_part()->player_number;
        part->statistics.vehicles_destroyed_by_player[player]++;
        return;
    }
    if (IS_A(other, OBJECT_BUILDING)) {
        int kind = other->entry_values[VALUE_BUILDING_KIND];
        if (kind != BUILDING_LASER_WALL
            && !(((Building *)other)->building_kind == BUILDING_TUNNEL_ENTRANCE
                 && (other->position.z & 0xe000) == 0x2000)
            && kind != BUILDING_GENERATOR && kind != BUILDING_SOLAR_BATTERY
            && kind != BUILDING_SILO && kind != BUILDING_PLASMA_CANNON)
        {
            int player = other->player_part()->player_number;
            part->statistics.buildings_destroyed_by_player[player]++;
        }
    }
}

void CActive::FUN_00410b20(int number, CountedObject *object, CountedObject *other)
{
    if (number != -1) {
        MapObject *weapon = child(number / 2);
        if (weapon) {
            if (number & 1) {
                weapon = weapon->child(0);
                if (weapon)
                    weapon->forget_target(object, other);
            } else
                weapon->forget_target(object, other);
        }
    }
}

int CActive::rank_value(int column)
{
    return g_rank_values[(WORD)get_rank()][column];
}

void CActive::own_set_lights(int lights)
{
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            ammunition_objects[i]->set_lights(lights);
    lights_on = (BYTE)lights;
}

void CActive::set_light_mode(BYTE mode)
{
    light_mode = mode;
    if (mode == 1) {
        if (!(flags & FLAG_DISABLED))
            set_lights(0xff);
    } else if (mode == 2)
        set_lights(0);
}

int CActive::FUN_00410c30()
{
    return light_mode;
}

void CActive::FUN_00410c40(Position *position, int *facing)
{
    position->x = this->position.x;
    position->y = this->position.y;
    position->z = this->position.z;
    if ((char)(*facing & 0x1f) < 0xf)
        *facing = (BYTE)*facing & 0xe0;
    else
        *facing = (BYTE)(((BYTE)*facing & 0xe0) + 0x20);
}

int CActive::find_better_shield()
{
    DWORD *values = entry_values;
    if (values[0x64 / 4] != -1 && shield_entry != (int)values[0x68 / 4]) {
        int id = player_part()->player->research->better_shield(values);
        if (id != -1)
            return (int)(id & 0xffff) > shield_entry;
    }
    return 0;
}

int CActive::FUN_00410cf0()
{
    DWORD *values = entry_values;
    if (values[0x64 / 4] != -1 && shield_entry != (int)values[0x68 / 4]) {
        int id = player_part()->player->research->better_shield(values);
        if (id != -1 && (int)(id & 0xffff) > shield_entry) {
            if ((unsigned)(id & 0xffff) > entry_values[VALUE_BEST_SHIELD])
                return (entry_values[VALUE_SHIELD_GROUP] & 0xffff0000)
                    + entry_values[VALUE_BEST_SHIELD];
            return id;
        }
    }
    return -1;
}

int CActive::FUN_00411280()
{
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = child(i);
        if (weapon) {
            int id = player_part()->player->research->better_part(weapon->entry_id);
            if (id != -1 && (unsigned)(id & 0xffff) > (weapon->entry_id & 0xffff))
                return 1;
            weapon = weapon->child(0);
            if (weapon) {
                id = player_part()->player->research->better_part(weapon->entry_id);
                if (id != -1 && (unsigned)(id & 0xffff) > (weapon->entry_id & 0xffff))
                    return 1;
            }
        }
    }
    return 0;
}

int CActive::FUN_00411330()
{
    int id = player_part()->player->research->better_kind(entry_id);
    if (id != -1 && (unsigned)(id & 0xffff) > (entry_id & 0xffff))
        return 1;
    return 0;
}

int CActive::FUN_00411370()
{
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = child(i);
        if (weapon && (weapon->class_bits() & 0x1002) == 0x1002)
            return 1;
    }
    return 0;
}

int CActive::FUN_00411b00(int a)
{
    return -1;
}

void CActive::buy_better_shield()
{
    int id = FUN_00410cf0();
    if (id != -1)
        FUN_00411b30(id & 0xffff);
}

// A shield bought, its entry's cost less its own one's: short of money, a
// message; or taken off, with -1. Its player's part told
void CActive::FUN_00411b30(int shield)
{
    if (!player_part())
        return;
    int group = entry_values[VALUE_SHIELD_GROUP];
    if (group == -1)
        return;
    if (shield != -1) {
        group &= 0xffff0000;
        ParameterValue *values = ::entry_values(shield + group);
        if (!values)
            return;
        int cost = values[0].word;
        if (shield_entry != -1) {
            values = ::entry_values(shield_entry + group);
            if (!values)
                return;
            cost -= values[0].word;
        }
        if (player_part()->money < cost) {
            if (player_part()->is_base == 1)
                player_part()->say(5, 0);
            else
                player_part()->say(4, 0);
            player_part()->FUN_004cdbb0(this, 0);
        } else {
            if (IS_A(this, OBJECT_BUILDING))
                player_part()->pay(cost, 10);
            else
                player_part()->pay(cost, 11);
            shield_cost += cost;
            fit_shield(shield);
            PlayerPart *part = player_part();
            part->statistics.shields_bought++;
            player_part()->FUN_004cdbb0(this, 3);
        }
    } else {
        is_shield_on = 0;
        this->shield = 0;
        max_shield = 0;
        shield_flash = 0;
        shield_ticks = 0;
        shield_entry = -1;
        PlayerPart *part = player_part();
        part->statistics.shields_bought++;
        player_part()->FUN_004cdbb0(this, 3);
    }
}

// Made the better one of its kind its player has, if that's of the same
// kind of object: its values, its mesh, its hit points in proportion
void CActive::FUN_00411ce0()
{
    int id = player_part()->player->research->better_kind(entry_id);
    if (id != -1 && (unsigned)(id & 0xffff) > (entry_id & 0xffff)) {
        DWORD *values = (DWORD *)::entry_values(id);
        if (values && values[0] == entry_values[0]) {
            entry_id = id;
            entry_values = values;
            Mesh *mesh = load_mesh(WORD_ADDRESS(const char *, values[1]));
            if (mesh) {
                if (this->mesh)
                    this->mesh->release_reference();
                this->mesh = mesh;
                WORD before = max_hp();
                max_hit_points = (WORD)entry_values[VALUE_HIT_POINTS];
                WORD after = max_hp();
                hit_points = (WORD)(hit_points * after / before);
                max_temperature = (WORD)entry_values[VALUE_MAX_TEMPERATURE];
                surrounding_temperature = (WORD)((player_part()->get_level()->daylight + 45) * max_temperature
                                                 / 345);
                FUN_004a7da0_s19();
            }
        }
    }
}

void CActive::FUN_00411e20()
{
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = child(i);
        if (weapon)
            weapon->FUN_004a7da0_s19();
    }
}

void CActive::FUN_00411e50()
{
    flags |= FLAG_DISABLED;
    kept_timed_flags = timed_flags & 0xf0;
    timed_flags &= 0xf;
}

void CActive::FUN_00411e70()
{
    flags &= ~FLAG_DISABLED;
    timed_flags |= kept_timed_flags;
    if (light_mode == 1)
        set_lights(0xff);
}

int CActive::is_in_level(int x, int y, int layer)
{
    RECT rect = player_part()->get_level()->edges;
    if (x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom && layer >= 0 && layer < 2)
        return 1;
    return 0;
}

int CActive::FUN_00414e20(int place)
{
    if (place >= 0 && place < 4)
        return 1;
    return 0;
}

int CActive::FUN_00414e40(int id)
{
    ParameterGroup *group = &g_parameters.groups.elements[id >> 16];
    if (group->entries[id & 0xffff].values && group->entry_type == 4) {
        int race = group->side;
        if (race == player_part()->player->race)
            return 1;
    }
    return 0;
}

void CActive::fill_weapon(MapObject *weapon)
{
    player_part()->send_to_supply_building(this, 0);
}

void CActive::FUN_00414ec0()
{
    LS_0040ed90();
}

// Its position with its mesh's place 0 on top, turned as it is, and the
// first cell's height of its first weapon's mesh, or of its own if it has
// no such slot
void CActive::FUN_00414f00(Position *position, int *facing)
{
    Position slot(0, 0, 0);
    mesh->position_of_slot(0, heading, &slot);
    if (slot.x != 0x8000) {
        position->copy(this->position);
        position->x += slot.x;
        position->y += slot.y;
        position->z += slot.z;
        if (child(0))
            position->z += child(0)->mesh->footprint_heights[0];
    } else {
        position->copy(this->position);
        position->z += mesh->footprint_heights[0];
    }
    *facing = heading;
}

int CActive::FUN_00414fe0()
{
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = child(i);
        if (weapon) {
            if (IS_A(weapon, OBJECT_WEAPON)
                && (((Weapon *)weapon)->weapon_flags & 1))
                return 1;
            weapon = weapon->child(0);
            if (weapon && IS_A(weapon, OBJECT_WEAPON)
                && (((Weapon *)weapon)->weapon_flags & 1))
                return 1;
        }
    }
    return IS_A(this, OBJECT_MINELAYER);
}

int CActive::FUN_00415120()
{
    int sum = -1;
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = child(i);
        if (weapon) {
            if (IS_A(weapon, OBJECT_WEAPON)) {
                int one = ((Weapon *)weapon)->harm_in_20_ticks();
                if (one != -1) {
                    if (sum == -1)
                        sum = one;
                    else
                        sum += one;
                }
            }
            weapon = weapon->child(0);
            if (weapon && IS_A(weapon, OBJECT_WEAPON)) {
                int one = ((Weapon *)weapon)->harm_in_20_ticks();
                if (one != -1) {
                    if (sum == -1)
                        sum = one;
                    else
                        sum += one;
                }
            }
        }
    }
    return sum;
}

int CActive::longest_weapon_range()
{
    int most = -1;
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = child(i);
        if (weapon) {
            if (IS_A(weapon, OBJECT_WEAPON)) {
                int one = ((Weapon *)weapon)->weapon_range();
                if (one > most)
                    most = one;
            }
            // The unit's own first weapon, not the weapon's
            weapon = child(0);
            if (weapon && IS_A(weapon, OBJECT_WEAPON)) {
                int one = ((Weapon *)weapon)->weapon_range();
                if (one > most)
                    most = one;
            }
        }
    }
    return most >> 8;
}

int CActive::FUN_00415240()
{
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = child(i);
        if (weapon) {
            if (IS_A(weapon, OBJECT_WEAPON)) {
                int one = ((Weapon *)weapon)->firing_kind();
                switch (one) {
                case 1:
                case 9:
                    break;
                default:
                    return 1;
                }
            }
            weapon = weapon->child(0);
            if (weapon && IS_A(weapon, OBJECT_WEAPON)) {
                int one = ((Weapon *)weapon)->firing_kind();
                switch (one) {
                case 1:
                case 9:
                    break;
                default:
                    return 1;
                }
            }
        }
    }
    return 0;
}

void CActive::FUN_004152c0(Position *position, BYTE *facing)
{
    position->x = this->position.x;
    position->y = this->position.y;
    position->z = this->position.z;
    *facing = heading;
}

int CActive::FUN_004152f0()
{
    WORD most = max_hp();
    if (hit_points < most) {
        hit_points = most;
        return 1;
    }
    return 0;
}

int CActive::FUN_00415310()
{
    if (overheat_ticks) {
        overheat_ticks = 0;
        temperature = surrounding_temperature;
        return 1;
    }
    return 0;
}

int CActive::FUN_00415340()
{
    if (electronics > 0) {
        electronics = 0;
        if (flags & FLAG_DISABLED)
            FUN_00411e70();
        return 1;
    }
    return 0;
}

int CActive::FUN_00415370()
{
    if (is_shield_on && shield_ticks > 0) {
        shield_ticks = 0;
        shield = max_shield;
        return 1;
    }
    return 0;
}

int CActive::FUN_00415750(int shield)
{
    if ((is_shield_on && shield_entry < min(shield, (int)entry_values[VALUE_BEST_SHIELD]))
        || (!is_shield_on && entry_values[VALUE_SHIELD_GROUP] != -1)) {
        fit_shield(min(shield, (int)entry_values[VALUE_BEST_SHIELD]));
        return 1;
    }
    return 0;
}

void CActive::set_changed()
{
    flags |= FLAG_CHANGED;
}

// The rows of the circle (g_circle_rows): the first and the last tile of a
// circle's row around the middle
extern "C" void FUN_0040cf20()
{
    for (int row = 0; row < 32; row++) {
        if (row != 1) {
            for (int x = -32; x + 32 < 65; x++) {
                int across = x >= 0 ? x : -x;
                if (across <= row) {
                    int half = (int)sqrt((double)(row * row - x * x));
                    int *ends = g_circle_rows[row][x + 32];
                    ends[0] = 32 - half;
                    ends[1] = half + 32;
                } else {
                    int *ends = g_circle_rows[row][x + 32];
                    ends[0] = 0;
                    ends[1] = -1;
                }
            }
        } else {
            int x;
            for (x = 0; x < 31; x++) {
                g_circle_rows[1][x][0] = 0;
                g_circle_rows[1][x][1] = -1;
            }
            for (x = 31; x <= 33; x++) {
                g_circle_rows[1][x][0] = 31;
                g_circle_rows[1][x][1] = 33;
            }
            for (x = 34; x < 65; x++) {
                g_circle_rows[1][x][0] = 0;
                g_circle_rows[1][x][1] = -1;
            }
        }
    }
}

static __forceinline DWORD tile_at(const Position &position)
{
    return g_tiles[position.y >> 8][position.x >> 8];
}

int __stdcall CActive::FUN_0040fc20(int x, int y, int to_x, int to_y)
{
    to_y -= y;
    int down = to_y < 0 ? -to_y : to_y;
    int across = to_x - x;
    int over = across < 0 ? -across : across;
    int length = over < down ? over / 2 + down : down / 2 + over;
    Position at((WORD)x, (WORD)y, 0);
    int step_x, step_y;
    if (length > 0) {
        step_x = across * 192 / length;
        step_y = to_y * 192 / length;
    } else {
        step_x = 0;
        step_y = 0;
    }
    int steps = length / 192 - 1;
    for (int i = 0; i < steps; i++) {
        at.x += step_x;
        at.y += step_y;
        if (!(tile_at(at) & 0x80000))
            return 0;
    }
    return 1;
}

static __forceinline FoundUnit &found_at(int index)
{
    return g_found_unit_elements[index];
}

static __forceinline void let_go_of_found(FoundUnit *found, int count)
{
    for (; count; count--, found++)
        if (found->unit)
            found->unit->give_up();
}

int CActive::own_found_unit_count()
{
    return g_found_unit_count;
}

int CActive::own_start_found_units()
{
    if (g_found_unit_count > 0) {
        g_next_found_unit = 0;
        return 1;
    }
    return 0;
}

CountedObject *CActive::own_next_found_unit()
{
    if (g_next_found_unit < g_found_unit_count)
        return found_at(g_next_found_unit++).unit;
    return 0;
}

void CActive::own_clear_found_units()
{
    if (g_found_unit_count > 0) {
        let_go_of_found(g_found_unit_elements, g_found_unit_count);
        g_found_unit_count = 0;
    }
}

CActive *CActive::own_find_nearest_enemy(int radius)
{
    return find_unit_in_sight(15, 1, 1, 15, radius);
}

CActive *CActive::own_find_nearest_enemy_of_kinds(int kinds, int radius)
{
    return find_unit_in_sight(kinds, 1, 1, 15, radius);
}

// Whether it's short of ammunition: a weapon with bit 8 of field_78, or a
// minelayer itself
int CActive::own_lacks_ammunition()
{
    for (int i = 0; i < 4; i++) {
        Weapon *weapon = (Weapon *)child(i);
        if (weapon) {
            if (IS_A(weapon, OBJECT_WEAPON)
                && (weapon->weapon_flags & 1)
                && weapon->entry_values[0x88 / 4] - weapon->ammunition != 0)
                return 1;
            weapon = (Weapon *)weapon->child(0);
            if (weapon && IS_A(weapon, OBJECT_WEAPON)
                && (weapon->weapon_flags & 1)
                && weapon->entry_values[0x88 / 4] - weapon->ammunition != 0)
                return 1;
        }
    }
    if (IS_A(this, OBJECT_MINELAYER)
        && entry_values[0xd0 / 4] - ((MineLayer *)this)->ammunition != 0)
        return 1;
    return 0;
}

// A weapon's ammunition filled up, of the best its player has: whether any
// went in
#define FILL_UP(test)                                                                         \
    if (IS_A(weapon, OBJECT_WEAPON)) {                                            \
        int id = player_part()->player->research->better_ammunition(weapon->entry_values);    \
        if (id != -1 test) {                                                                  \
            int count = weapon->entry_values[0x88 / 4] - weapon->ammunition;                  \
            if (count) {                                                                      \
                any = 1;                                                                      \
                weapon->load_ammunition(id, count);                                           \
            }                                                                                 \
        }                                                                                     \
    }
#define FILL_WEAPONS(test)                                                                    \
    int any = 0;                                                                              \
    for (int i = 0; i < 4; i++) {                                                             \
        Weapon *weapon = (Weapon *)child(i);                                                  \
        if (weapon) {                                                                         \
            FILL_UP(test)                                                                     \
            weapon = (Weapon *)weapon->child(0);                                              \
            if (weapon) {                                                                     \
                FILL_UP(test)                                                                 \
            }                                                                                 \
        }                                                                                     \
    }
#define FILL_VEHICLE                                                                          \
    if (IS_A(this, OBJECT_MINELAYER)) {                                            \
        DWORD *values = entry_values;                                                         \
        int count = values[0xd0 / 4] - ((MineLayer *)this)->ammunition;                       \
        if (count) {                                                                          \
            any = 1;                                                                          \
            ((MineLayer *)this)->add_ammunition(values[0xcc / 4], count);                     \
        }                                                                                     \
    }

int CActive::FUN_004153b0()
{
    FILL_WEAPONS(&& 1)
    if (IS_A(this, OBJECT_BUILDING)) {
        Building *building = (Building *)this;
        if (building->building_kind == BUILDING_SILO) {
            int id = player_part()->player->research->best_entry_of_group(building->ammunition_entry);
            if (id != -1 && building->state == 0xd)
                building->FUN_0042f5b0(id);
        }
    }
    FILL_VEHICLE
    return any;
}

int CActive::FUN_004154f0()
{
    FILL_WEAPONS(&& (weapon->weapon_flags & 1))
    FILL_VEHICLE
    return any;
}

int CActive::FUN_00415640()
{
    FILL_WEAPONS(&& !(weapon->weapon_flags & 1))
    return any;
}

void Position::assign(const Position *from)
{
    copy(*from);
}

void CActive::FUN_0040c7a0()
{
    MapObject::FUN_004a7da0();
}

// How long a way is, about: its longest side, half the next and a quarter
// of the shortest
static __forceinline int length_of(int x, int y, int z)
{
    if (x > z) {
        if (x > y) {
            if (y > z)
                return x + y / 2 + z / 4;
            return x + y / 4 + z / 2;
        }
        return y + x / 2 + z / 4;
    }
    if (z > y) {
        if (y > x)
            return z + x / 4 + y / 2;
        return z + x / 2 + y / 4;
    }
    return y + x / 4 + z / 2;
}

// By a circle's radius, in cells, and the row of its square, from 32 before
// the middle: the first and the last column in it, the middle one 32
extern "C" int g_circle_columns[32][64][2];

Building *CActive::nearest_building_of_kind(int kind)
{
    Position at(0, 0, 0);
    Building *best = 0;
    int nearest = 0x7fffffff;
    ObjectArray **buildings = player_part()->buildings_slot();
    int i = -1;
    while (List<ByDeleting>::next_live_at(*buildings, i)) {
        Building *building = (Building *)(*buildings)->elements[i];
        if (building->building_kind != kind)
            continue;
        if (best && !best->is_on && building->is_on) {
            hold(best, building);
            at.assign(&building->position);
            nearest = far_apart(position, at);
        } else {
            if (best && best->is_on && !building->is_on)
                continue;
            at.x = building->position.x;
            at.y = building->position.y;
            at.z = building->position.z;
            int length = far_apart(position, at);
            if (length < nearest) {
                nearest = length;
                hold(best, building);
            }
        }
    }
    let_go(best);
    return best;
}

// --- the base's own slots, empty, which other classes' share ---------------------

void MapObject::FUN_004a7da0()
{
}

void MapObject::fire_weapon_at_tile(int, int, int, int, int)
{
}

MapObject *MapObject::child(int)
{
    return 0;
}
