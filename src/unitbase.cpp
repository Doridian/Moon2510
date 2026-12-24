// The units' base class (CActive, src/unit.h): the buildings, the
// vehicles and the units with a list derive from it. Its strings call it
// CActive (0x741084). Its own base's functions are in src/unitroot.cpp.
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
        field_80[i] = 0;
    voice = 0;
    field_cc = 0;
    command = 0;
    commands.construct();
    set_vftable(this, &vftable);
    field_68 = 0;
    leader = 0;
    for (i = 0; i < 4; i++)
        clear(ammunition_objects[i], DAT_0072b6d8);
    for (i = 0; i < 4; i++)
        clear(field_80[i], DAT_0072b6d8);
    field_98 = 0xff;
    shield_entry = -1;
    command_index = -1;
    field_90 = -1;
    electronics = 0;
    field_a2 = 0;
    field_a4 = 0;
    field_b1 = 0;
    field_b4 = 0;
    seen_by = 0;
    field_bc = 0;
    field_be = 0;
    field_c0 = 0;
    field_c3 = 0;
    field_c4 = 0;
    field_c6 = 0;
    lights_on = 0;
    field_c7 = 0;
    field_c8 = 0xff;
    command_flags = 0;
    field_c2 = 0;
    field_d0 = 0;
    return this;
}

CActive *CActive::FUN_0040bd30(unsigned flags)
{
    set_vftable(this, &vftable);
    commands.destruct();
    let_go(command);
    let_go(field_cc);
    if (voice)
        voice->release_reference();
    let_go_all(field_80, 4);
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
    let_go(field_cc);
    if (voice)
        voice->release_reference();
    let_go_all(field_80, 4);
    let_go_all(ammunition_objects, 4);
    PlacedObject::destruct();
}

int CActive::FUN_0040c020(int a)
{
    if (!FUN_00546620(a))
        return 0;
    int i;
    for (i = 0; i < 4; i++)
        clear(ammunition_objects[i], DAT_0072b6d8);
    for (i = 0; i < 4; i++)
        clear(field_80[i], DAT_0072b6d8);
    DWORD *values = entry_values;
    seen_by = 0;
    field_9c = (WORD)values[0x44 / 4];
    temperature = 0;
    field_a0 = 0;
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
    field_54 = one;
    field_b8 = 0;
    field_ba = 0;
    if (values[0x4c / 4] & 1)
        flags |= 0x40;
    else
        flags &= ~0x40;
    if (values[0x3c / 4] > 0) {
        flags |= 0x20;
        if (flags & 0x20)
            flags |= 0x10;
    } else
        flags &= ~0x20;
    return 1;
}

// Its temperature starts at the level's part of the most it can take: the
// level's (+0xe8, -45 to 300), from its lowest, over the whole range
void CActive::FUN_0040c260(int a)
{
    MapObject::FUN_00547ac0(a);
    temperature = field_a0 = (WORD)((player_part()->get_level()->field_ec + 45) * field_9c / 345);
    if (entry_values[0x5c / 4] != -1 && player_part()->player->field_54) {
        MessageSoundArray *held = FUN_00675a30(entry_values[0x5c / 4]);
        if (held) {
            if (voice)
                voice->release_reference();
            voice = held;
        }
    }
}

// As it's destroyed: its weapons told they have no unit, and let go of
void CActive::FUN_0040c300()
{
    int i;
    for (i = 0; i < 4; i++)
        if (ammunition_objects[i]) {
            ammunition_objects[i]->parent = 0;
            clear(ammunition_objects[i], DAT_0072b6d8);
        }
    for (i = 0; i < 4; i++)
        if (field_80[i]) {
            field_80[i]->parent = 0;
            clear(field_80[i], DAT_0072b6d8);
        }
    FUN_00546730();
}

void CActive::FUN_0040c3d0()
{
    MapObject::FUN_004a7da0();
    int i;
    for (i = 0; i < 4; i++)
        if (ammunition_objects[i])
            ammunition_objects[i]->FUN_004a7da0_s14();
    for (i = 0; i < 4; i++)
        if (field_80[i])
            field_80[i]->FUN_004a7da0_s14();
    clear(command, DAT_0072b6d8);
    clear(field_cc, DAT_0072b6d8);
    commands.remove_all();
}

// Its voice is found again, by its values' +0x5c, if its player has any
int CActive::FUN_0040c7b0(Stream *stream)
{
    int result = FUN_005469b0(stream);
    if (!result)
        return result;
    result = FUN_00477350(stream, &field_68);
    if (!result)
        return result;
    stream->read_object((CountedObject **)&leader);
    int i;
    for (i = 0; i < 4; i++)
        read_object(stream, ammunition_objects[i]);
    for (i = 0; i < 4; i++)
        read_object(stream, field_80[i]);
    read_value(stream, field_90);
    if (entry_values[0x5c / 4] != -1 && player_part()->player->field_54) {
        MessageSoundArray *voice = FUN_00675a30(entry_values[0x5c / 4]);
        if (!voice)
            return 0;
        if (this->voice)
            this->voice->release_reference();
        this->voice = voice;
    }
    read_value(stream, field_98);
    read_value(stream, electronics);
    read_value(stream, field_9c);
    read_value(stream, temperature);
    read_value(stream, field_a0);
    read_value(stream, field_a2);
    read_value(stream, field_a4);
    read_value(stream, shield_entry);
    read_value(stream, shield);
    read_value(stream, field_ae);
    read_value(stream, field_b0);
    read_value(stream, field_b1);
    read_value(stream, field_b4);
    read_value(stream, field_b8);
    read_value(stream, field_ba);
    read_value(stream, field_bc);
    read_value(stream, field_be);
    read_value(stream, field_c0);
    read_value(stream, field_c2);
    read_value(stream, field_c3);
    read_value(stream, field_c4);
    read_value(stream, field_c6);
    read_value(stream, field_c7);
    read_value(stream, field_c8);
    read_object(stream, field_cc);
    read_value(stream, field_d0);
    read_object(stream, command);
    read_value(stream, command_flags);
    if (!commands.FUN_004159c0(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, command_index);
    return 1;
}

int CActive::FUN_0040cba0(Stream *stream)
{
    int result = FUN_00546ac0(stream);
    if (!result)
        return result;
    result = FUN_004773e0(stream, field_68);
    if (!result)
        return result;
    stream->write_object((CountedObject *)leader);
    int i;
    for (i = 0; i < 4; i++)
        stream->write_object(ammunition_objects[i]);
    for (i = 0; i < 4; i++)
        stream->write_object(field_80[i]);
    write_value(stream, field_90);
    write_value(stream, field_98);
    write_value(stream, electronics);
    write_value(stream, field_9c);
    write_value(stream, temperature);
    write_value(stream, field_a0);
    write_value(stream, field_a2);
    write_value(stream, field_a4);
    write_value(stream, shield_entry);
    write_value(stream, shield);
    write_value(stream, field_ae);
    write_value(stream, (BYTE)field_b0);
    write_value(stream, (BYTE)field_b1);
    write_value(stream, field_b4);
    write_value(stream, field_b8);
    write_value(stream, field_ba);
    write_value(stream, field_bc);
    write_value(stream, field_be);
    write_value(stream, field_c0);
    write_value(stream, field_c2);
    write_value(stream, field_c3);
    write_value(stream, field_c4);
    write_value(stream, field_c6);
    write_value(stream, field_c7);
    write_value(stream, field_c8);
    stream->write_object(field_cc);
    write_value(stream, field_d0);
    stream->write_object(command);
    write_value(stream, (int)command_flags);
    if (!commands.FUN_00474150(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, command_index);
    return 1;
}

void CActive::FUN_0040cf00()
{
    PlacedObject::FUN_00546bc0();       // slot 291's own: a jump to 0x54c020
    if (flags & 4)
        FUN_005474c0();
}

// For each row of a circle 32 tiles around, its first and last tile, 32 the
// middle; row 1 is another: its middle three tiles alone
extern "C" int DAT_0075a058[32][65][2];

extern "C" void FUN_0040d030()
{
    int id = g_parameters.FUN_004ba710(9) & 0xffff0000;
    for (int rank = 0; rank < 9; rank++) {
        ParameterValue *values = entry_values(id + rank);
        for (int i = 0; i < 6; i++)
            DAT_0075e178[rank][i] = values[i].word;
    }
}

MapObject *CActive::FUN_0040d0a0(int index)
{
    return ammunition_objects[index];
}

int CActive::FUN_0040d0b0(MapObject *weapon, int index, int b)
{
    DWORD *values = entry_values;
    if (index == -1) {
        for (index = 0; index < 4; index++)
            if (!ammunition_objects[index] && values[0x6c / 4 + index])
                break;
    }
    if (index >= 4)
        return 0;
    if (ammunition_objects[index] && !b)
        return 0;
    if (b)
        ammunition_objects[index]->FUN_00667c90(weapon, -1, 0);
    else {
        hold(ammunition_objects[index], weapon);
        ammunition_objects[index]->set_owner(this);
    }
    if ((weapon->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON)
        field_c2 |= 1;
    return 1;
}

int CActive::FUN_0040d180(MapObject *weapon, int index)
{
    // The index found is dropped: the one tested is -1, the slot before
    int i;
    if (index == -1)
        for (i = 0; i < 4 && ammunition_objects[i] != weapon; i++)
            ;
    if (index < 4 && ammunition_objects[index] == weapon) {
        ammunition_objects[index]->parent = 0;
        clear(ammunition_objects[index], DAT_0072b6d8);
        return 1;
    }
    return 0;
}

int CActive::FUN_0040d210(int index)
{
    if (index != -1) {
        ammunition_objects[index]->parent = 0;
        clear(ammunition_objects[index], DAT_0072b6d8);
    } else
        for (int i = 0; i < 4; i++)
            if (ammunition_objects[i]) {
                ammunition_objects[i]->parent = 0;
                clear(ammunition_objects[i], DAT_0072b6d8);
            }
    return 1;
}

BYTE CActive::FUN_0040d2e0()
{
    return field_c2;
}

int CActive::FUN_0040d2f0()
{
    if (field_98 == 0xff)
        return player_part()->player->colour;
    return field_98;
}

void CActive::FUN_0040d300(MapObject *weapon, Position *out)
{
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i] == weapon) {
            mesh->point_of_slot(i, 0, out);
            return;
        }
}

void CActive::FUN_0040d340(MapObject *weapon, BYTE *a, BYTE *b)
{
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i] == weapon) {
            *b = mesh->mesh_slots[i].field_7;
            *a = mesh->mesh_slots[i].field_6;
            return;
        }
}

int CActive::FUN_0040d390(MapObject *weapon)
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

MapObject *CActive::FUN_0040d3e0(int index)
{
    return field_80[index];
}

int CActive::FUN_0040d400(MapObject *object, int index)
{
    if (index == -1) {
        for (index = 0; index < 4; index++)
            if (!field_80[index])
                break;
    }
    if (index >= 4 || field_80[index])
        return 0;
    hold(field_80[index], object);
    field_80[index]->set_owner(this);
    return 1;
}

int CActive::FUN_0040d4a0(MapObject *object, int index)
{
    int i;
    if (index == -1)
        for (i = 0; i < 4 && field_80[i] != object; i++)
            ;
    if (index < 4 && field_80[index] == object) {
        field_80[index]->parent = 0;
        clear(field_80[index], DAT_0072b6d8);
        return 1;
    }
    return 0;
}

int CActive::FUN_0040d540(int index)
{
    if (index != -1) {
        field_80[index]->parent = 0;
        clear(field_80[index], DAT_0072b6d8);
    } else
        for (int i = 0; i < 4; i++)
            if (field_80[i]) {
                field_80[i]->parent = 0;
                clear(field_80[i], DAT_0072b6d8);
            }
    return 1;
}

void CActive::FUN_0040d610(int a)
{
    if (a == 0) {
        if (leader)
            leader->FUN_004c4150(this);
    } else if (a == 2) {
        commands.remove_all();
        command_index = -1;
    }
    FUN_005467b0(a);
}

void CActive::FUN_0040d6e0()
{
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            ammunition_objects[i]->FUN_004a7da0_s61();
    if (!leader || leader->units.count > 1)
        if ((class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
            if (!(((Building *)this)->building_flags & 0x10))
                player_part()->say_at(0x17, &position, 0);
        } else
            player_part()->say_at(0xf, &position, 0);
    MapObject::FUN_004a7da0();
}

void CActive::FUN_0040d750()
{
    MapObject::FUN_00477960();
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            ammunition_objects[i]->FUN_00477960();
}

MapObject *CActive::FUN_0040d780(int a, int b)
{
    MapObject *result = MapObject::FUN_00477b80(a, b);
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            ammunition_objects[i]->FUN_00477b80(0, 0);
    return result;
}

void CActive::FUN_0040d7d0(int shield)
{
    if (shield != -1 && entry_values[0x64 / 4] != -1) {
        int id = (entry_values[0x64 / 4] & 0xffff0000) + shield;
        shield_entry = shield;
        if (id == -1)
            return;
        ParameterValue *values = ::entry_values(id);
        if (values) {
            field_a4 = 1;
            field_ae = this->shield = (WORD)values[1].word;
            field_b0 = (signed char)values[2].word;
            field_b1 = 0;
            return;
        }
    }
    field_a4 = 0;
}

void CActive::FUN_0040d860(int a)
{
    field_90 = a;
}

int CActive::FUN_0040d870()
{
    return field_90;
}

// Hit: a shield takes what it can of the kinds with bit 2, and lets bit 1's
// by; its strings call it Hit
int CActive::Hit(const Position *position, int b, int amount, unsigned kinds)
{
    if (field_a4 && shield > 0) {
        if (kinds & 4) {
            if (amount > shield) {
                amount -= shield;
                shield = 0;
                if (!field_b1)
                    field_b1 = field_b0;
                ::FUN_004a7da0(DAT_00741084, 0);
            } else {
                shield -= amount;
                if (!field_b1)
                    field_b1 = field_b0;
                ::FUN_004a7da0(DAT_00741084, shield);
                return 0;
            }
        } else if (!(kinds & 2))
            return 0;
    }
    return PlacedObject::FUN_0054a1c0(position, b, amount, kinds);
}

// Hit by a shot. It tells its player, but for its friends' shots takes who
// shot it as the one to answer; the shield takes what it can as in Hit; then
// by the shot's kind it gets hotter, loses its electronics or is hit
int CActive::FUN_0040d880(Shot *shot, const Position *position, int b,
                          int amount, int kinds, int *held, int now)
{
    *held = 0;
    if (now) {
        if ((class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
            Building *building = (Building *)this;
            if (building->FUN_0042ea00())
                player_part()->say_at(0, &this->position, 0);
            else if (building->building_kind == BUILDING_SPACE_STATION)
                player_part()->say_at(2, &this->position, 0);
            else
                player_part()->say_at(1, &this->position, 0);
        } else
            FUN_00410720(5, &this->position);
        player_part()->FUN_004cb660();
        MapObject *shooter = shot->field_b8;
        if (shooter) {
            PlayerPart *his = shooter->player_part();
            PlayerPart *mine = player_part();
            if (!mine->is_friend(his)) {
                hold(field_cc, (CountedObject *)shooter);
                FUN_0049bd90_s337();
            }
            field_d0 = g_world_tick;
        }
        if (shot->FUN_0049d6b0() == 1)
            field_60 = 0;
    }
    if (field_a4 && shield > 0) {
        if (kinds & 4) {
            if (amount > shield) {
                amount -= shield;
                shield = 0;
                if (!field_b1)
                    field_b1 = field_b0;
                ::FUN_004a7da0(DAT_00741084, 0);
            } else {
                shield -= amount;
                if (!field_b1)
                    field_b1 = field_b0;
                ::FUN_004a7da0(DAT_00741084, shield);
                *held = 1;
                return 0;
            }
        } else if (!(kinds & 2))
            return 0;
    }
    if (shot->FUN_0049d6b0() == 1) {
        temperature += amount;
        ::FUN_004a7da0(DAT_00741040, temperature, field_9c);
        if (temperature > field_9c) {
            FUN_004778d0(0, 0);
            return 1;
        }
        if (!field_a2)
            field_a2 = 10;
        return 0;
    }
    if (shot->FUN_0049d6b0() == 12) {
        electronics += amount * 10;
        if (electronics > 0x400)
            electronics = 0x400;
        if (!(flags & 8) && electronics > entry_values[0x48 / 4])
            FUN_00411e50();
        ::FUN_004a7da0(DAT_00740ff8, electronics);
        return 0;
    }
    if (shot->FUN_0049d6b0() == 3) {
        electronics += amount;
        if (electronics > 0x400)
            electronics = 0x400;
        if (!(flags & 8) && electronics > entry_values[0x48 / 4])
            FUN_00411e50();
        ::FUN_004a7da0(DAT_00740ff8, electronics);
        return PlacedObject::FUN_0054a160(shot, position, b, amount, kinds, held, 1);
    }
    return PlacedObject::FUN_0054a160(shot, position, b, amount, kinds, held, 1);
}

// Hit by a laser wall, as its strings call it: what the shield leaves goes
// to its temperature, and over the most it takes destroys it
int CActive::HitByLaserWall(int amount)
{
    if (field_a4 && shield > 0) {
        if (amount > shield) {
            amount -= shield;
            shield = 0;
            if (!field_b1)
                field_b1 = field_b0;
            ::FUN_004a7da0(DAT_007410f8, 0);
        } else {
            shield -= amount;
            if (!field_b1)
                field_b1 = field_b0;
            ::FUN_004a7da0(DAT_00741084, shield);
            return 0;
        }
    }
    temperature += amount;
    ::FUN_004a7da0(DAT_007410ac, temperature, field_9c);
    if (temperature > field_9c) {
        FUN_004778d0(0, 0);
        return 1;
    }
    if (!field_a2)
        field_a2 = 10;
    return 0;
}

// What its weapons say to a shot coming at it, joined, up to the first bit 1
BYTE CActive::FUN_0040dde0(CountedObject *object)
{
    BYTE all = 0;
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i]) {
            all |= ammunition_objects[i]->FUN_00547ac0_s17(object);
            if (all & 2)
                return all;
        }
    return all;
}

CountedObject *CActive::FUN_0040de10()
{
    return field_cc;
}

void CActive::FUN_0040de20()
{
    clear(field_cc, DAT_0072b6d8);
}

int CActive::FUN_0040de70(PlayerPart *part)
{
    field_68 = part;
    if (part) {
        PlayerPart *own = player_part();
        seen_by |= own->field_22 | own->friends;
    }
    return 1;
}

void CActive::FUN_0040deb0(int player)
{
    field_98 = (BYTE)player;
    if (FUN_0054b6c0(DAT_0078b094))
        FUN_00547ac0_s318(1);
}

UnitList *CActive::FUN_0040def0()
{
    return leader;
}

int CActive::set_leader(UnitList *list, int b)
{
    if (leader && b && !leader->FUN_004c25a0(this, 0, 0, 0))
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
    if (field_a2 > 0 && --field_a2 == 0 && --temperature > field_a0)
        field_a2 = 10;
}

__forceinline void CActive::move_with(int a)
{
    if (a & 1)
        LS_0040ed90();
}

__forceinline int CActive::recover(int a)
{
    if (electronics > 0) {
        if (electronics < 0x400 || (flags & 0x40)) {
            electronics--;
            if ((flags & 8) && electronics <= entry_values[0x48 / 4])
                FUN_00411e70();
        }
        if (flags & 8) {
            if (lights_on)
                FUN_00477de0(0);
            move_with(a);
            return 0;
        }
    }
    return 1;
}

__forceinline void CActive::recharge()
{
    if (field_b1 > 0) {
        if (field_c3 & 0x88) {
            field_b1 -= (field_c4 >> 8) & 0xf;
            while (field_b1 <= 0 && shield < field_ae) {
                shield++;
                if (shield < field_ae)
                    field_b1 += field_b0;
                else
                    field_b1 = 0;
            }
        } else if (--field_b1 == 0 && shield < field_ae) {
            shield++;
            if (shield < field_ae)
                field_b1 = field_b0;
        }
    }
}

int CActive::FUN_0040e800(int a)
{
    if (!MapObject::FUN_004776d0(a))
        return 0;
    if (command) {
        UnitCommand *command;
        start(command, this->command);
        clear(this->command, DAT_0072b6d8);
        give_command(command);
        let_go(command);
    }
    if (!field_c6)
        FUN_0040e6e0();
    cool();
    if (!recover(a))
        return 0;
    if (!(g_world_tick & 0xf) && (flags & 0x10)) {
        if (field_c3 & 0x44)
            hit_points += repaired_by() * (WORD)entry_values[0x3c / 4];
        else
            hit_points += (WORD)entry_values[0x3c / 4];
        if (hit_points > max_hp())
            hit_points = max_hp();
    }
    recharge();
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            ammunition_objects[i]->FUN_004776d0(a);
    move_with(a);
    return 1;
}

int CActive::FUN_0040eaf0(int a)
{
    if (!field_c6)
        FUN_0040e6e0();
    cool();
    if (!recover(a))
        return 0;
    if (!(g_world_tick & 0xf) && (flags & 0x10)) {
        int repaired = entry_values[0x3c / 4];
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
    move_with(a);
    return 1;
}

// Slot 20 called with 0xff or 0, by the time of day (the tick's bits 6 to
// 13): 0 from 0x51 to 0xc2, at a random tick of the eleven values before
// and after, and 0xff the rest of the time or in a tunnel
void CActive::FUN_0040e6e0()
{
    if ((position.z & 0xe000) == 0x2000) {
        FUN_00477de0(0xff);
        return;
    }
    int time = (g_world_tick >> 6) & 0xff;
    if (time > 0x50 && time < 0xc3) {
        if (lights_on != 0)
            FUN_00477de0(0);
    } else if (time < 0x46 || time > 0xcd) {
        if (lights_on != 0xff)
            FUN_00477de0(0xff);
    } else if (time <= 0x50) {
        if (lights_on != 0 && chance())
            FUN_00477de0(0);
    } else if (time >= 0xc3) {
        if (lights_on == 0 && chance())
            FUN_00477de0(0xff);
    } else
        FUN_00477de0(0xff);
}

int CActive::FUN_0040ed30()
{
    int most = entry_values[0x54 / 4];
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i]) {
            int one = ammunition_objects[i]->FUN_0049bd90();
            if (one > most)
                most = one;
        }
    return DAT_0075e178[(WORD)FUN_005463b0_s52()][4] + most;
}

// Repaired by so many hit points and so much of the electronics: both at
// once, or the electronics first. Whether it's done, the electronics down
// to half its values' +0x48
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
            if ((flags & 8) && this->electronics <= entry_values[0x48 / 4])
                FUN_00411e70();
        }
    } else {
        if (jammed) {
            int left = this->electronics - electronics;
            if (left < 0)
                left = 0;
            this->electronics = (WORD)left;
            if ((flags & 8) && this->electronics <= entry_values[0x48 / 4])
                FUN_00411e70();
        } else if (hurt) {
            if ((hit_points += hp) >= most) {
                hit_points = most;
                hurt = 0;
            }
        }
    }
    if (!hurt && this->electronics <= entry_values[0x48 / 4] >> 1)
        return 1;
    return 0;
}

// Given to a player's part, from its own: out of the list it's in, its
// commands dropped unless the two are friends, and its cell's counts moved
void CActive::FUN_00410030(PlayerPart *part, int b)
{
    field_c7 = 0;
    if (leader)
        leader->FUN_004c25a0(this, 0, 0, 1);
    field_90 = -1;
    PlayerPart *old = player_part();
    if (!old->is_friend(part)) {
        commands.FUN_0056cee0(0, -1, 1);
        command_flags = 0;
        command_index = -1;
    }
    if (flags & 4)
        count_out(position.x >> 10, position.y >> 10, player_part()->player_number);
    set_player_part(part);
    if (!voice && entry_values[0x5c / 4] != -1 && player_part()->player->field_54) {
        MessageSoundArray *held = FUN_00675a30(entry_values[0x5c / 4]);
        if (held) {
            if (voice)
                voice->release_reference();
            voice = held;
        }
    }
    if (FUN_0049bd90_s295() && g_interface)
        g_interface->FUN_0047f9e0(this);
    if (flags & 4)
        count_in(position.x >> 10, position.y >> 10, player_part()->player_number);
    field_98 = 0xff;
    if (FUN_0054b6c0(DAT_0078b094))
        FUN_00547ac0_s318(1);
}

void CActive::FUN_00410200()
{
    electronics = 0;
    FUN_00411e70();
}

WORD CActive::FUN_00410220()
{
    WORD most = FUN_0054b6a0();
    return (WORD)(most + most * DAT_0075e178[field_ba][1] / 100);
}

WORD CActive::FUN_00410260()
{
    if (field_a4)
        return shield;
    return 0;
}

WORD CActive::FUN_00410280()
{
    if (field_a4)
        return field_ae;
    return 0;
}

WORD CActive::FUN_004102a0()
{
    if (field_c3 & 0x22) {
        int rank = (field_c4 & 0xf) + field_ba;
        if (rank > 8)
            return 8;
        return (WORD)rank;
    }
    return field_ba;
}

WORD CActive::FUN_004102d0()
{
    return 8;
}

WORD CActive::FUN_004102e0()
{
    return temperature;
}

WORD CActive::FUN_004102f0()
{
    return field_9c;
}

WORD CActive::FUN_00410300()
{
    return electronics;
}

WORD CActive::FUN_00410310()
{
    return 0x400;
}

WORD CActive::FUN_00410320()
{
    WORD sum = 0;
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            sum += ammunition_objects[i]->GetAmmo();
    return sum;
}

WORD CActive::FUN_00410350()
{
    WORD sum = 0;
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            sum += ammunition_objects[i]->FUN_005463b0_s59();
    return sum;
}

void CActive::FUN_00410380(int a)
{
    field_a0 = (WORD)((a + 45) * field_9c / 345);
    if (temperature <= field_a0) {
        temperature = field_a0;
        field_a2 = 0;
    } else if (!field_a2)
        field_a2 = 10;
}

void CActive::FUN_004103e0(int a)
{
    if ((field_bc & DAT_0078b094) && !(seen_by & DAT_0078b094))
        FUN_00547ac0_s318(0);
    field_bc = seen_by;
    PlayerPart *part = player_part();
    seen_by = part->field_22 | part->friends;
    field_c0 = field_be;
    if (!lights_on && entry_values[0x4c / 4] & 4) {
        part = player_part();
        field_be |= ~(part->field_22 | part->friends);
    } else {
        field_be = 0;
    }
    field_c3 <<= 4;
}

int CActive::FUN_00410450(WORD bits)
{
    return (field_bc | seen_by) & bits;
}

WORD CActive::FUN_00410480()
{
    return seen_by | field_bc;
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
        if (!(WORD)((field_bc | seen_by) & ~(part->field_22 | part->friends)))
            return 1;
    }
    return 0;
}

void CActive::FUN_00410520(WORD bits)
{
    if ((DAT_0078b094 & bits) && !(field_bc & bits)) {
        seen_by |= bits;
        FUN_00547ac0_s318(1);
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
    if (!lights_on && !(entry_values[0x4c / 4] & 0x20))
        field_be |= bits;
}

void CActive::FUN_00410590()
{
    field_c3 |= 1;
}

void CActive::FUN_004105a0(BYTE a)
{
    field_c3 |= 2;
    field_c4 = (field_c4 & 0xfff0) | a;
}

void CActive::FUN_004105d0(BYTE a)
{
    field_c3 |= 4;
    field_c4 = (field_c4 & 0xff0f) | (a << 4);
}

void CActive::FUN_00410610(BYTE a)
{
    field_c3 |= 8;
    field_c4 = (field_c4 & 0xf0ff) | (a << 8);
}

void CActive::FUN_00410640(int on, int told)
{
    if (on) {
        flags |= 0x80;
        if (told)
            FUN_00410690(0);
    } else
        flags &= ~0x80;
}

int CActive::FUN_00410680()
{
    return flags & 0x80;
}

void CActive::FUN_00410690(int a)
{
    if (player_part()->FUN_004c8260()) {
        WORD most = max_hp();
        player_part()->FUN_004cb390(
            voice, a, hit_points > most * 2 / 3 ? 0 : hit_points > most / 3 ? 1 : 2);
    }
}

void CActive::FUN_00410720(int a, const Position *position)
{
    if (player_part()->FUN_004c8260()) {
        WORD most = max_hp();
        player_part()->FUN_004cb3d0(
            voice, a, position, hit_points > most * 2 / 3 ? 0 : hit_points > most / 3 ? 1 : 2);
    }
}

void CActive::FUN_004107b0(int message, int a)
{
    player_part()->say(message, a);
}

void CActive::FUN_004107d0(int message, Position *position, int a)
{
    player_part()->say_at(message, position, a);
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
    WORD allies = player_part()->player->field_3c;
    for (int i = 0; i < 16; i++)
        if ((allies & (1 << i)) && g_players[i] && g_players[i]->part_in(level)) {
            g_players[i]->part_in(level)->say_at(
                0x15, TEMPORARY(Position((WORD)x, (WORD)y, 0)), 0);
        }
}

// It has destroyed another unit: an enemy's counts towards its rank, whose
// hit points it then has in the same proportion, and its player's part
// counts the vehicles and the buildings, not some kinds of them
void CActive::FUN_004109a0(CActive *other)
{
    if (!other->player_part())
        return;
    PlayerPart *its = other->player_part();
    PlayerPart *part = player_part();
    if (part->is_enemy(its)) {
        field_b8++;
        int rank;
        for (rank = 0; rank <= 8; rank++)
            if (field_b8 < DAT_00740fd0[rank])
                break;
        if (rank != field_ba) {
            WORD before = max_hp();
            field_ba = (BYTE)rank;
            WORD after = max_hp();
            hit_points = (WORD)(hit_points * after / before);
        }
    }
    part = player_part();
    if ((other->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE) {
        int player = other->player_part()->player_number;
        part->statistics.field_ac[player]++;
        return;
    }
    if ((other->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
        int kind = other->entry_values[0x7c / 4];
        if (kind != 0x1b
            && !(((Building *)other)->building_kind == BUILDING_TUNNEL_ENTRANCE
                 && (other->position.z & 0xe000) == 0x2000)
            && kind != 0x16 && kind != 0x17 && kind != 0x14 && kind != 0x15)
        {
            int player = other->player_part()->player_number;
            part->statistics.field_6c[player]++;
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
                    weapon->FUN_005e4480(object, other);
            } else
                weapon->FUN_005e4480(object, other);
        }
    }
}

int CActive::FUN_00410b80(int column)
{
    return DAT_0075e178[(WORD)FUN_005463b0_s52()][column];
}

void CActive::FUN_00410bb0(int a)
{
    for (int i = 0; i < 4; i++)
        if (ammunition_objects[i])
            ammunition_objects[i]->FUN_00477de0(a);
    lights_on = (BYTE)a;
}

void CActive::FUN_00410bf0(BYTE a)
{
    field_c6 = a;
    if (a == 1) {
        if (!(flags & 8))
            FUN_00477de0(0xff);
    } else if (a == 2)
        FUN_00477de0(0);
}

int CActive::FUN_00410c30()
{
    return field_c6;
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

int CActive::FUN_00410c90()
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
            if ((unsigned)(id & 0xffff) > entry_values[0x68 / 4])
                return (entry_values[0x64 / 4] & 0xffff0000) + entry_values[0x68 / 4];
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

void CActive::FUN_00411b10()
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
    int group = entry_values[0x64 / 4];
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
            if ((class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING)
                player_part()->pay(cost, 10);
            else
                player_part()->pay(cost, 11);
            field_b4 += cost;
            FUN_00547ac0_s10(shield);
            PlayerPart *part = player_part();
            part->statistics.field_4c++;
            player_part()->FUN_004cdbb0(this, 3);
        }
    } else {
        field_a4 = 0;
        this->shield = 0;
        field_ae = 0;
        field_b0 = 0;
        field_b1 = 0;
        shield_entry = -1;
        PlayerPart *part = player_part();
        part->statistics.field_4c++;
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
                field_3e = (WORD)entry_values[0x38 / 4];
                WORD after = max_hp();
                hit_points = (WORD)(hit_points * after / before);
                field_9c = (WORD)entry_values[0x44 / 4];
                field_a0 = (WORD)((player_part()->get_level()->field_ec + 45) * field_9c / 345);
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
    flags |= 8;
    field_c7 = timed_flags & 0xf0;
    timed_flags &= 0xf;
}

void CActive::FUN_00411e70()
{
    flags &= ~8;
    timed_flags |= field_c7;
    if (field_c6 == 1)
        FUN_00477de0(0xff);
}

int CActive::is_in_level(int x, int y, int layer)
{
    RECT rect = player_part()->get_level()->edges;
    if (x >= rect.left && x < rect.right && y >= rect.top && y < rect.bottom && layer >= 0 && layer < 2)
        return 1;
    return 0;
}

int CActive::FUN_00414e20(int a)
{
    if (a >= 0 && a < 4)
        return 1;
    return 0;
}

int CActive::FUN_00414e40(int id)
{
    ParameterGroup *group = &g_parameters.groups.elements[id >> 16];
    if (group->entries[id & 0xffff].values && group->field_8 == 4) {
        int race = group->field_4;
        if (race == player_part()->player->race)
            return 1;
    }
    return 0;
}

void CActive::FUN_00414ea0(MapObject *weapon)
{
    player_part()->FUN_004ce360(this, 0);
}

void CActive::FUN_00414ec0()
{
    LS_0040ed90();
}

// Its position with its mesh's slot 0 on top, turned as it is, and the
// first cell's height of its first weapon's mesh, or of its own if it has
// no such slot
void CActive::FUN_00414f00(Position *position, int *facing)
{
    Position slot(0, 0, 0);
    mesh->FUN_005f0030(0, heading, &slot);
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
            if ((weapon->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON
                && (((Weapon *)weapon)->weapon_flags & 1))
                return 1;
            weapon = weapon->child(0);
            if (weapon && (weapon->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON
                && (((Weapon *)weapon)->weapon_flags & 1))
                return 1;
        }
    }
    return (class_bits() & OBJECT_MINELAYER) == OBJECT_MINELAYER;
}

int CActive::FUN_00415120()
{
    int sum = -1;
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = child(i);
        if (weapon) {
            if ((weapon->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON) {
                int one = ((Weapon *)weapon)->FUN_00455580();
                if (one != -1) {
                    if (sum == -1)
                        sum = one;
                    else
                        sum += one;
                }
            }
            weapon = weapon->child(0);
            if (weapon && (weapon->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON) {
                int one = ((Weapon *)weapon)->FUN_00455580();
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

int CActive::FUN_004151b0()
{
    int most = -1;
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = child(i);
        if (weapon) {
            if ((weapon->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON) {
                int one = ((Weapon *)weapon)->FUN_004554c0();
                if (one > most)
                    most = one;
            }
            // The unit's own first weapon, not the weapon's
            weapon = child(0);
            if (weapon && (weapon->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON) {
                int one = ((Weapon *)weapon)->FUN_004554c0();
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
            if ((weapon->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON) {
                int one = ((Weapon *)weapon)->FUN_00455670();
                switch (one) {
                case 1:
                case 9:
                    break;
                default:
                    return 1;
                }
            }
            weapon = weapon->child(0);
            if (weapon && (weapon->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON) {
                int one = ((Weapon *)weapon)->FUN_00455670();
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
    if (field_a2) {
        field_a2 = 0;
        temperature = field_a0;
        return 1;
    }
    return 0;
}

int CActive::FUN_00415340()
{
    if (electronics > 0) {
        electronics = 0;
        if (flags & 8)
            FUN_00411e70();
        return 1;
    }
    return 0;
}

int CActive::FUN_00415370()
{
    if (field_a4 && field_b1 > 0) {
        field_b1 = 0;
        shield = field_ae;
        return 1;
    }
    return 0;
}

int CActive::FUN_00415750(int shield)
{
    if ((field_a4 && shield_entry < min(shield, (int)entry_values[0x68 / 4]))
        || (!field_a4 && entry_values[0x64 / 4] != -1)) {
        FUN_00547ac0_s10(min(shield, (int)entry_values[0x68 / 4]));
        return 1;
    }
    return 0;
}

void CActive::set_changed()
{
    flags |= 0x100;
}

// The rows of the circle (0x75a058): the first and the last tile of a
// circle's row around the middle
extern "C" void FUN_0040cf20()
{
    for (int row = 0; row < 32; row++) {
        if (row != 1) {
            for (int x = -32; x + 32 < 65; x++) {
                int across = x >= 0 ? x : -x;
                if (across <= row) {
                    int half = (int)sqrt((double)(row * row - x * x));
                    int *ends = DAT_0075a058[row][x + 32];
                    ends[0] = 32 - half;
                    ends[1] = half + 32;
                } else {
                    int *ends = DAT_0075a058[row][x + 32];
                    ends[0] = 0;
                    ends[1] = -1;
                }
            }
        } else {
            int x;
            for (x = 0; x < 31; x++) {
                DAT_0075a058[1][x][0] = 0;
                DAT_0075a058[1][x][1] = -1;
            }
            for (x = 31; x <= 33; x++) {
                DAT_0075a058[1][x][0] = 31;
                DAT_0075a058[1][x][1] = 33;
            }
            for (x = 34; x < 65; x++) {
                DAT_0075a058[1][x][0] = 0;
                DAT_0075a058[1][x][1] = -1;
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
    return DAT_0075e164[index];
}

static __forceinline void let_go_of_found(FoundUnit *found, int count)
{
    for (; count; count--, found++)
        if (found->field_0)
            found->field_0->give_up();
}

int CActive::FUN_004141b0()
{
    return DAT_0075e168;
}

int CActive::FUN_004141c0()
{
    if (DAT_0075e168 > 0) {
        DAT_00740ff4 = 0;
        return 1;
    }
    return 0;
}

CountedObject *CActive::FUN_004141e0()
{
    if (DAT_00740ff4 < DAT_0075e168)
        return found_at(DAT_00740ff4++).field_0;
    return 0;
}

void CActive::FUN_00414210()
{
    if (DAT_0075e168 > 0) {
        let_go_of_found(DAT_0075e164, DAT_0075e168);
        DAT_0075e168 = 0;
    }
}

CActive *CActive::FUN_00414270(int a)
{
    return FUN_0049bd80_s67(15, 1, 1, 15, a);
}

CActive *CActive::FUN_00414290(int a, int b)
{
    return FUN_0049bd80_s67(a, 1, 1, 15, b);
}

// Whether it's short of ammunition: a weapon with bit 8 of +0x78, or a
// vehicle of the kind 0x8c00101 itself
int CActive::FUN_00415060()
{
    for (int i = 0; i < 4; i++) {
        Weapon *weapon = (Weapon *)child(i);
        if (weapon) {
            if ((weapon->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON
                && (weapon->weapon_flags & 1)
                && weapon->entry_values[0x88 / 4] - weapon->ammunition != 0)
                return 1;
            weapon = (Weapon *)weapon->child(0);
            if (weapon && (weapon->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON
                && (weapon->weapon_flags & 1)
                && weapon->entry_values[0x88 / 4] - weapon->ammunition != 0)
                return 1;
        }
    }
    if ((class_bits() & OBJECT_MINELAYER) == OBJECT_MINELAYER
        && entry_values[0xd0 / 4] - ((MineLayer *)this)->field_198 != 0)
        return 1;
    return 0;
}

// A weapon's ammunition filled up, of the best its player has: whether any
// went in
#define FILL_UP(test)                                                                         \
    if ((weapon->class_bits() & OBJECT_WEAPON) == OBJECT_WEAPON) {                                            \
        int id = player_part()->player->research->better_ammunition(weapon->entry_values);    \
        if (id != -1 test) {                                                                  \
            int count = weapon->entry_values[0x88 / 4] - weapon->ammunition;                  \
            if (count) {                                                                      \
                any = 1;                                                                      \
                weapon->FUN_0044ccf0(id, count);                                              \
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
    if ((class_bits() & OBJECT_MINELAYER) == OBJECT_MINELAYER) {                                            \
        DWORD *values = entry_values;                                                         \
        int count = values[0xd0 / 4] - ((MineLayer *)this)->field_198;                        \
        if (count) {                                                                          \
            any = 1;                                                                          \
            ((MineLayer *)this)->FUN_00533de0(values[0xcc / 4], count);                       \
        }                                                                                     \
    }

int CActive::FUN_004153b0()
{
    FILL_WEAPONS(&& 1)
    if ((class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING) {
        Building *building = (Building *)this;
        if (building->building_kind == BUILDING_SILO) {
            int id = player_part()->player->research->FUN_0052bff0(building->field_224);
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
extern "C" int DAT_0075a158[][64][2];

Building *CActive::FUN_00412f80(int kind)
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

void MapObject::FUN_0054b720(int, int, int, int, int)
{
}

MapObject *MapObject::child(int)
{
    return 0;
}
