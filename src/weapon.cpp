// The weapons (Weapon, src/weapon.h): made, put on a unit, loaded,
// given a target, turned to it and fired. The paths of the shots (0x453620 on)
// aren't here.
#include <windows.h>
#include <math.h>
#include "weapon.h"
#include "building.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "research.h"
#include "serial.h"
#include "unitbase.h"
#include "objectkind.h"

// The null object the weapons store in a slot they clear: 0, in .rdata
static CountedObject *const DAT_0072d8d0 = 0;

// The angle of a slope, in 256ths of a turn: by 256 times the slope, -256 to
// 256
extern "C" const int g_arc_tangents[257];

// The sine and cosine of a direction, 256 a turn
extern "C" float g_cosines[256];
extern "C" float g_sines[256];

// By tile: how high what stands on it is, and the ground
extern "C" WORD g_ground_height[256][256];
extern "C" WORD g_water_height[256][256];

// By square of four tiles, 64 a row: the bits of the players that see it
extern "C" WORD DAT_008880a0[];

// What a shot meets at a point: 3 an object, held, and 4 the ground
extern "C" int __stdcall FUN_004a3020(const Position *position, CountedObject **object,
                                      MapObject *from, int a);
// How high it is at a tile, in its layer
extern "C" int __stdcall FUN_004a2f70(unsigned x, unsigned y, unsigned layer);

// Room for the two kinds of a shot's flash, from their pools
extern "C" void *__stdcall FUN_0045ff50(unsigned size);
extern "C" void *__stdcall FUN_004601b0(unsigned size);

// Room for a shot, from their pool
extern "C" void *__stdcall FUN_0045fcf0(unsigned size);

// An entry's id as it's saved: by its name (0x476ea0 reads, 0x476f40 writes)
extern "C" void __stdcall read_entry_id(Stream *stream, int *id);
extern "C" void __stdcall write_entry_id(Stream *stream, int id);

// --- the parts of its functions they have inline ----------------------------

// The values of an entry of the parameters
static __forceinline ParameterValue *values_of(int entry)
{
    return g_parameters.groups.elements[entry >> 16].entry((WORD)entry)->values;
}

// Whether an object is live, and on the map
static __forceinline int is_there(const CountedObject *object)
{
    return object && object->flags & 2 && object->flags & 4;
}

// The best ammunition a player has for a weapon, or -1
static inline int better_ammunition(PlayerResearch *research, const Type_0044c910 *weapon)
{
    return research->FUN_0052bff0(weapon->field_64);
}

// The ticks until a weapon looks at its target again: fewer on a building
static __forceinline int look_again(const Weapon *weapon)
{
    return weapon->weapon_flags & 8 ? 30 : 40;
}

// Whether it has the ammunition it waits for
static __forceinline int is_loaded(const Weapon *weapon)
{
    return weapon->ammunition >= weapon->field_90 || !(weapon->weapon_flags & 1);
}

// Turned back, if it was turning or firing
static __forceinline void turn_back(Weapon *weapon)
{
    if (weapon->state == 3 || weapon->state == 4 || weapon->state == 5) {
        weapon->field_78 = 40;
        weapon->state = 6;
        weapon->ticks_to_look = look_again(weapon);
    }
}

// Turned to its target
static __forceinline void turn_to(Weapon *weapon)
{
    if (weapon->weapon_flags & 0x60) {
        weapon->state = 4;
        weapon->field_78 = 0;
        weapon->ticks_to_look = 0;
    } else {
        weapon->state = 3;
        weapon->field_78 = 0;
        weapon->ticks_to_look = 0;
        weapon->field_d4 = 1;
        weapon->field_d8 = 1;
    }
}

// The frame of its mesh's third animation
static __forceinline void set_frame(Weapon *weapon, int frame)
{
    if (frame < weapon->mesh->frames(2))
        weapon->animation_frames[2] = (BYTE)frame;
}

// The next live element of an array, those no longer live let go of: as
// 0x455890 has it out of line and the others inline
template <class Release, class Array>
static __forceinline int next_shot(Array *&list, int *index, Release * = 0)
{
    if (!list)
        return 0;
    if (*index >= list->count)
        return 0;
    ++*index;
    while (*index < list->count) {
        if (list->elements[*index]->flags & 1)
            return 1;
        Array *array = list;
        int at = *index;
        int move = array->count - (at + 1);
        CountedObject **gone = (CountedObject **)array->elements + at;
        for (int count = 1; count; count--, gone++)
            Release::let_go(gone);
        if (move)
            memcpy(&array->elements[at], &array->elements[at + 1], move * sizeof *array->elements);
        array->count--;
    }
    return 0;
}

// The same as 0x4526f0 has it: as the other lists' walks are (src/lists.h)
struct Listed {
};

static __forceinline int next_shot(Class_0072dd6c *&list, int *index, Listed *)
{
    return List<ByDeleting>::next_live_at(list, *index);
}

// Its shots ended, if it's firing, as its functions have it inline: the
// elements are let go of in one form (src/lists.h) as they're walked, in
// another as the array is emptied
template <class Walk, class Release>
struct Shots {
    static __forceinline void remove(Class_0072dd6c *shots)
    {
        if (shots && shots->count > 0) {
            CountedObject **gone = (CountedObject **)shots->elements;
            for (int count = shots->count; count; count--, gone++)
                Release::let_go(gone);
            shots->count = 0;
        }
    }

    static __forceinline void end(Weapon *weapon)
    {
        if (weapon->state == 5) {
            int i = -1;
            while (next_shot(weapon->shots, &i, (Walk *)0))
                weapon->shots->elements[i]->FUN_0049e670();
            remove(weapon->shots);
            weapon->field_74 = 0;
            set_frame(weapon, 0);
        }
    }
};

// The same with the walk out of line
struct Walked {
    int index;
};

static __forceinline Walked walked(int index)
{
    Walked walked;
    walked.index = index;
    return walked;
}

static __forceinline void end_shots_called(Weapon *weapon)
{
    Walked shots = walked(-1);
    if (weapon->state == 5) {
        shots = walked(-1);
        while (((ListSlot *)&weapon->shots)->next(&shots.index))
            weapon->shots->elements[shots.index]->FUN_0049e670();
        Shots<ByDeleting, ByDeleting>::remove(weapon->shots);
        weapon->field_74 = 0;
        set_frame(weapon, 0);
    }
}

// Its target's fields cleared
static __forceinline void no_target(Weapon *weapon)
{
    weapon->field_a0 = 0;
    weapon->field_d0 = 0;
    weapon->field_d4 = 0;
    weapon->field_d8 = 1;
    weapon->field_bc = 0;
}

static __forceinline void drop_target(Weapon *weapon)
{
    clear(weapon->target, DAT_0072d8d0);
    clear(weapon->weapon_target, DAT_0072d8d0);
    no_target(weapon);
}

// Where it fires from
static __forceinline void muzzle(Weapon *weapon, Position *position, BYTE *facing)
{
    weapon->unit()->FUN_004152c0(position, facing);
    position->z += weapon->field_66;
    if (weapon->values()->field_68 >= 3 && weapon->values()->field_68 <= 5 || weapon->weapon_flags & 8)
        position->z += weapon->field_ec;
}

// The same, as its own function has it
static __forceinline void muzzle_apart(Weapon *weapon, Position *position, BYTE *facing)
{
    weapon->unit()->FUN_004152c0(position, facing);
    position->z += weapon->field_66;
    if (weapon->values()->field_68 >= 3 && weapon->values()->field_68 <= 5)
        position->z += weapon->field_ec;
    else if (weapon->weapon_flags & 8)
        position->z += weapon->field_ec;
}

// A position cleared
static __forceinline void clear(Position &position)
{
    position.x = 0;
    position.y = 0;
    position.z = 0;
}

// The higher of two
static __forceinline int higher(int a, int b)
{
    return a < b ? b : a;
}

// The nearest whole number, by the FPU (the original's code has it inline)
static __forceinline void nearest(float value, int *at)
{
#ifdef PORT
    *at = moon_fistp(value);
#else
    __asm {
        fld value
        mov eax, at
        fistp dword ptr [eax]
    }
#endif
}

// A place turned by a heading
static __forceinline void turn(BYTE heading, const Position &place, int *x, int *y)
{
    float across = g_sines[heading];
    float along = g_cosines[heading];
    int a, b, c, d;
    nearest((short)place.x * along, &a);
    nearest((short)place.y * across, &b);
    nearest((short)place.x * across, &c);
    nearest((short)place.y * along, &d);
    *x = a - b;
    *y = d + c;
}

static __forceinline int magnitude(int value)
{
    return value < 0 ? -value : value;
}

// About how long a way is: the longest of its three, half the next and a
// quarter of the last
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

// How high a tile is, or the tunnels' middle under it
static __forceinline int height(int x, int y, WORD layer)
{
    if (!layer)
        return higher(g_ground_height[y][x], g_water_height[y][x] & 0x1fff);
    return 0x800;
}

// Whether two parts' players are enemies
struct Players {
    unsigned bits;
};

static __forceinline Players both(WORD a, WORD b)
{
    Players players;
    players.bits = a & b;
    return players;
}

static __forceinline int is_enemy(PlayerPart *part, PlayerPart *other)
{
    return other && both(part->player->field_48, other->player->player_bit).bits;
}

static __forceinline int is_unit(CountedObject *object)
{
    return IS_A(object, OBJECT_ACTIVE);
}

// Its rockets put on it, as many as it shows
static __forceinline void show_rockets(Weapon *weapon)
{
    if (weapon->ammunition > 4)
        weapon->ammunition = 4;
    int entry = values_of(weapon->field_7c)[0x64 / 4].word;
    if (entry == -1)
        entry = weapon->field_7c;
    for (int i = 0; i < weapon->ammunition; i++) {
        Scenery *made = (Scenery *)allocate_cleared(sizeof(Scenery));
        Scenery *rocket = made ? made->construct() : 0;
        rocket->make_from_entry(entry);
        weapon->FUN_00630160_s34(rocket, -1);
        release(rocket);
    }
}

// How long it loads, by its unit's rank
static __forceinline void set_loading(Weapon *weapon)
{
    int ticks = weapon->values()->field_7c;
    weapon->field_84 = ticks - weapon->unit()->FUN_00410b80(3) * ticks / 100;
    weapon->field_88 = weapon->values()->field_84;
}

// The angle from a point to another: 0 up, 0x40 right
static inline int angle_to(int from_x, int from_y, int to_x, int to_y)
{
    int x = to_x - from_x;
    int y = to_y - from_y;
    if (!y)
        return x < 0 ? 0xc0 : 0x40;
    if (!x)
        return -(y >= 0) & 0x80;
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return g_arc_tangents[y * 256 / x] + 0x40;
            return 0x80 - g_arc_tangents[x * 256 / y];
        }
        if (x > -y)
            return 0x40 - g_arc_tangents[-(y * 256 / x)] & 0xff;
        return g_arc_tangents[-(x * 256 / y)] + 0x100;
    }
    if (y > 0) {
        if (-x > y)
            return 0xc0 - g_arc_tangents[-(y * 256 / x)];
        return g_arc_tangents[-(x * 256 / y)] + 0x80;
    }
    if (x < y)
        return g_arc_tangents[y * 256 / x] + 0xc0;
    return 0x100 - g_arc_tangents[x * 256 / y];
}

// An angle by its high three bits, up from the last of the low ones
static inline BYTE eighth(BYTE angle)
{
    if ((angle & 0x1f) < 15)
        return angle & 0xe0;
    return (angle & 0xe0) + 0x20;
}

// --- made and let go of ------------------------------------------------------

Weapon *Weapon::construct()
{
    Class_0072f50c::construct();
    target = 0;
    clear(weapon_position);
    clear(field_b4);
    clear(field_c2);
    clear(field_c8);
    shots = 0;
    weapon_target = 0;
    field_f0 = 0;
    clear(field_f4);
    clear(field_fa);
    set_vftable(this, &vftable);
    field_94 = 0;
    field_9c = 0;
    weapon_flags = 0;
    field_7c = -1;
    ticks_to_look = 0;
    field_78 = 0;
    field_ac = 0xff;
    field_a4 = 1;
    state = 0;
    field_101 = 0;
    return this;
}

Weapon *Weapon::FUN_0044c840(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(field_f0);
    let_go(weapon_target);
    if (shots) {
        shots->deleting_destructor(1);
        shots = 0;
    }
    let_go(target);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int Weapon::FUN_0044c910(int entry)
{
    if (!FUN_0045dc30(entry))
        return 0;
    field_8c = values()->field_5c;
    switch (values()->field_78) {
    case 1:
        field_90 = field_8c;
        break;
    case 2:
        field_90 = field_8c / 2;
        break;
    case 0:
        field_90 = 1;
        break;
    default:
        field_90 = 1;
        break;
    }
    if (values()->field_68 == 9 || values()->field_68 == 2)
        weapon_flags |= 0x80;
    else
        weapon_flags &= ~0x80;
    if (values()->field_80)
        weapon_flags |= 1;
    else
        weapon_flags &= ~1;
    if (values()->field_6c & 2)
        weapon_flags |= 2;
    else
        weapon_flags &= ~2;
    if (values()->field_6c & 1)
        weapon_flags |= 0x100;
    else
        weapon_flags &= ~0x100;
    switch (values()->field_68) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
    case 10:
    case 12:
    case 13:
        weapon_flags |= 0x20;
        break;
    case 8:
    case 11:
    case 14:
    case 17:
        weapon_flags &= ~0x20;
        break;
    default:
        weapon_flags &= ~0x20;
        break;
    }
    switch (values()->field_68) {
    case 2:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
    case 14:
    case 17:
        weapon_flags &= ~0x40;
        break;
    default:
        weapon_flags |= 0x40;
        break;
    }
    if (values()->field_54 == 1)
        weapon_flags |= 0x10;
    else
        weapon_flags &= ~0x10;
    if (values()->field_54 == 2)
        weapon_flags &= ~0x40;
    if (weapon_flags & 0x10)
        weapon_flags &= ~0x40;
    field_d0 = 0;
    field_d4 = 0;
    field_d8 = 1;
    field_84 = 0;
    field_88 = 0;
    field_bc = 0;
    field_a0 = 0;
    field_74 = 0;
    field_e4 = 0;
    field_e8 = 0;
    field_ec = 0;
    field_70 = 0;
    return 1;
}

void Weapon::FUN_0044cab0(int number)
{
    FUN_0045dcc0(number);
    Type_0044c910 *own = values();
    int entry = better_ammunition(FUN_0045e630()->player->research, own);
    if (entry != -1) {
        field_7c = entry;
        ammunition = values()->field_88;
    } else {
        field_7c = values()->field_64;
        ammunition = 0;
        state = 1;
    }
    if (mounted_on->FUN_0049bd90_s45())
        weapon_flags |= 4;
    else
        weapon_flags &= ~4;
    if (IS_A(mounted_on, OBJECT_BUILDING)) {
        FUN_00452990(1);
        weapon_flags |= 8;
    } else {
        weapon_flags &= ~8;
    }
    if (number == -1)
        field_98 = (BYTE)unit()->FUN_0040d390(this);
    else
        field_98 = (BYTE)number;
    if (weapon_flags & 0x10 && ammunition > 0)
        show_rockets(this);
    set_loading(this);
    if (values()->field_3c & 1) {
        field_60 = 0;
        field_61 = -((GeometryMesh *)mesh)->FUN_00605f20(0);
    } else {
        field_60 = ((GeometryMesh *)mesh)->FUN_00605f20(0);
        field_61 = 0;
    }
    Position spot(0, 0, 0);
    ((GeometryMesh *)mesh)->FUN_00605f50((Type_00605f50 *)&spot, 0, 0);
    field_ec = spot.z;
}

void Weapon::FUN_0044d070()
{
    clear(target, DAT_0072d8d0);
    clear(field_f0, DAT_0072d8d0);
    if (shots) {
        shots->FUN_0056cee0(0, -1, 1);
        if (shots)
            shots->deleting_destructor(1);
        shots = 0;
    }
    clear(weapon_target, DAT_0072d8d0);
    FUN_0045de50();
}

void Weapon::FUN_0044d160(Level *level)
{
    FUN_0045de90(level);
    if (target && ((MapObject *)target)->player_part()
        && ((MapObject *)target)->player_part()->get_level() == level)
        clear(target, DAT_0072d8d0);
    if (field_f0 && ((MapObject *)field_f0)->player_part()
        && ((MapObject *)field_f0)->player_part()->get_level() == level)
        clear(field_f0, DAT_0072d8d0);
    if (weapon_target && ((MapObject *)weapon_target)->player_part()
        && ((MapObject *)weapon_target)->player_part()->get_level() == level)
        clear(weapon_target, DAT_0072d8d0);
}

void Weapon::FUN_0044d2c0()
{
    Shots<Inline, Inline>::end(this);
    drop_target(this);
    FUN_0045e480();
}

// --- read and written --------------------------------------------------------

int Weapon::FUN_0044d4e0(Stream *stream)
{
    if (!FUN_0045df00(stream))
        return 0;
    read_value(stream, state);
    read_value(stream, ticks_to_look);
    read_value(stream, field_70);
    read_value(stream, weapon_flags);
    read_value(stream, field_74);
    read_value(stream, field_78);
    read_entry_id(stream, &field_7c);
    read_value(stream, ammunition);
    read_value(stream, field_84);
    read_value(stream, field_88);
    read_value(stream, field_8c);
    read_value(stream, field_90);
    read_value(stream, field_94);
    read_value(stream, field_98);
    read_value(stream, field_9c);
    read_value(stream, field_a0);
    read_value(stream, field_a4);
    read_object(stream, target);
    read_value(stream, field_ac);
    read_position(stream, weapon_position);
    read_position(stream, field_b4);
    read_value(stream, field_bc);
    read_value(stream, field_c0);
    read_position(stream, field_c2);
    read_position(stream, field_c8);
    read_value(stream, field_d0);
    read_value(stream, field_d4);
    read_value(stream, field_d8);
    bool shots;
    read_value(stream, shots);
    if (shots) {
        Class_0072dd6c *made = (Class_0072dd6c *)allocate_cleared(sizeof(Class_0072dd6c));
        Class_0072dd6c *array = made ? made->construct() : 0;
        this->shots = array;
        array->FUN_004159c0(stream);
    }
    read_object(stream, weapon_target);
    read_value(stream, field_e4);
    read_value(stream, field_e8);
    read_value(stream, field_ec);
    read_object(stream, field_f0);
    read_position(stream, field_f4);
    read_position(stream, field_fa);
    read_value(stream, field_100);
    read_value(stream, field_101);
    return 1;
}

int Weapon::FUN_0044d890(Stream *stream)
{
    if (!FUN_0045e070(stream))
        return 0;
    write_value(stream, state);
    write_value(stream, ticks_to_look);
    write_value(stream, field_70);
    write_value(stream, weapon_flags);
    write_value(stream, field_74);
    write_value(stream, field_78);
    write_entry_id(stream, field_7c);
    write_value(stream, ammunition);
    write_value(stream, field_84);
    write_value(stream, field_88);
    write_value(stream, field_8c);
    write_value(stream, field_90);
    write_value(stream, field_94);
    write_value(stream, field_98);
    write_value(stream, field_9c);
    write_value(stream, field_a0);
    write_value(stream, field_a4);
    stream->write_object(target);
    write_value(stream, field_ac);
    write_position(stream, weapon_position);
    write_position(stream, field_b4);
    write_value(stream, field_bc);
    write_value(stream, field_c0);
    write_position(stream, field_c2);
    write_position(stream, field_c8);
    write_value(stream, field_d0);
    write_value(stream, field_d4);
    write_value(stream, field_d8);
    write_value(stream, (bool)(shots != 0));
    if (shots)
        shots->FUN_00474150(stream);
    stream->write_object(weapon_target);
    write_value(stream, field_e4);
    write_value(stream, field_e8);
    write_value(stream, field_ec);
    stream->write_object(field_f0);
    write_position(stream, field_f4);
    write_position(stream, field_fa);
    write_value(stream, field_100);
    write_value(stream, field_101);
    return 1;
}

// --- its ammunition ----------------------------------------------------------

// Whether it can hit an object: one in the air by bit 1, else by bit 8
static __forceinline int can_hit(Weapon *weapon, MapObject *object)
{
    if (!object->FUN_0049bd90_s45() || object->FUN_0049bd90_s46())
        return weapon->weapon_flags & 0x100;
    return weapon->weapon_flags & 2;
}

void Weapon::FUN_0044ccf0(int entry, int count)
{
    field_7c = entry;
    ammunition += count;
    if (ammunition > values()->field_88)
        ammunition = values()->field_88;
    if (weapon_flags & 0x10) {
        FUN_005463a0_s35(-1);
        show_rockets(this);
    }
    set_loading(this);
    if (state == 1) {
        MapObject *target = (MapObject *)this->target;
        if (is_there(target)) {
            Position from(0, 0, 0);
            BYTE facing;
            FUN_0044e900(&from, &facing);
            if (FUN_00453580(target, &from, facing) == PATH_CLEAR
                && this->target && can_hit(this, (MapObject *)this->target)) {
                turn_to(this);
                return;
            }
        }
        clear(this->target, DAT_0072d8d0);
        if (field_70 == 1) {
            state = 2;
            ticks_to_look = look_again(this);
        } else {
            clear(this->target, DAT_0072d8d0);
            state = 0;
        }
    }
}

void Weapon::FUN_0044cfb0(int count)
{
    ammunition = count;
    if (count < field_90) {
        unit()->FUN_005463a0_s339(this);
        unit()->FUN_00414ea0(this);
    } else if (count <= values()->field_88 / 2) {
        unit()->FUN_005463a0_s338(this);
    }
    if (weapon_flags & 0x10 && ammunition < values()->field_88) {
        for (int i = 0; i < values()->field_88 - ammunition; i++) {
            int place = 3;
            for (; place >= 0; place--)
                if (FUN_005463a0_s33(place))
                    break;
            if (place >= 0)
                FUN_005463a0_s35(place);
        }
    }
}

WORD Weapon::FUN_00455410()
{
    WORD count = FUN_0045ea70();
    return ammunition + count;
}

WORD Weapon::FUN_00455430()
{
    WORD count = FUN_0045ea90();
    return values()->field_88 + count;
}

// --- its target --------------------------------------------------------------

void Weapon::FUN_0044e970(CountedObject *object, int a, int b)
{
    if (!object || values()->field_68 == 2 || values()->field_68 == 9
        || b == -2 && values()->field_68 == 7 || object == mounted_on)
        return;
    if (!can_hit(this, (MapObject *)object))
        return;
    if (object == target) {
        if (state == 3 || state == 4) {
            field_78 = 0;
            return;
        }
        if (state == 5)
            return;
    }
    FUN_0044ef20(object, a);
}

void Weapon::FUN_0044ea00(int x, int y, int z, int a, int b)
{
    if (values()->field_68 == 2 || values()->field_68 == 9 || b == -2 && values()->field_68 == 7
        || !(weapon_flags & 0x100))
        return;
    if (field_a0 && (WORD)x == high_byte(weapon_position.x) && (WORD)y == high_byte(weapon_position.y)
        && (WORD)z == weapon_position.z >> 13) {
        if (state == 3 || state == 4) {
            field_78 = 0;
            return;
        }
        if (state == 5)
            return;
    }
    FUN_0044f290(x * 256 + 128, y * 256 + 128,
                 z * 0x2000 + height((WORD)x, (WORD)y, (WORD)z), a);
}

void Weapon::FUN_0044eb10()
{
    Shots<Inline, Inline>::end(this);
    drop_target(this);
}

void Weapon::FUN_0044ed30()
{
    Shots<ByDeleting, ByDestructor>::end(this);
    drop_target(this);
    turn_back(this);
}

void Weapon::FUN_0044ef20(CountedObject *object, int a)
{
    end_shots_called(this);
    drop_target(this);
    hold(target, object);
    field_9c = a;
    no_target(this);
    if (target) {
        field_c2.copy(mounted_on->position);
        field_c0 = 0xff;
        field_ac = (BYTE)((MapObject *)target)->FUN_004777d0(&field_c2, &weapon_position);
        field_c8.copy(weapon_position);
        if (values()->field_68 == 6) {
            Position from(0, 0, 0);
            BYTE facing;
            muzzle(this, &from, &facing);
            field_a4 = FUN_00453bf0(target, &weapon_position, &from);
        } else if (values()->field_68 == 9) {
            field_a4 = 2;
        } else {
            field_a4 = 1;
        }
        if (is_loaded(this)) {
            turn_to(this);
        } else if (state == 3 || state == 4 || state == 5) {
            field_78 = 40;
            state = 6;
            ticks_to_look = look_again(this);
        } else if (state != 6 && state != 7) {
            state = 1;
        }
    } else {
        FUN_0044eb10();
        turn_back(this);
    }
}

void Weapon::FUN_0044f290(WORD x, WORD y, WORD z, int a)
{
    end_shots_called(this);
    clear(target, DAT_0072d8d0);
    clear(weapon_target, DAT_0072d8d0);
    weapon_position.x = x;
    weapon_position.y = y;
    weapon_position.z = z;
    field_a0 = 1;
    field_9c = a;
    field_d0 = 0;
    field_d4 = 0;
    field_d8 = 1;
    field_bc = 0;
    field_c2.copy(mounted_on->position);
    field_c0 = 0xff;
    if (values()->field_68 == 6) {
        Position from(0, 0, 0);
        BYTE facing;
        muzzle(this, &from, &facing);
        field_a4 = FUN_00453ce0(by_value(weapon_position), &from);
    } else if (values()->field_68 == 9) {
        field_a4 = 2;
    } else {
        field_a4 = 1;
    }
    if (is_loaded(this)) {
        turn_to(this);
    } else if (state == 3 || state == 4 || state == 5) {
        field_78 = 40;
        state = 6;
        ticks_to_look = look_again(this);
    } else if (state != 6 && state != 7) {
        state = 1;
    }
}

// A shot coming at it: bit 0 it knows of it, bit 1 it fires at it, if its
// kind does and the shot is near enough
BYTE Weapon::FUN_00455450(CountedObject *object)
{
    BYTE told = FUN_0045e790(object);
    if (values()->field_68 != 9 || told & 2)
        return told;
    if (!is_there(target)) {
        const Position &at = ((MapObject *)object)->position;
        Position from(unit()->position.x + field_62, unit()->position.y + field_64,
                      unit()->position.z + field_66);
        if (length_of(magnitude(at.x - from.x), magnitude(at.y - from.y),
                      magnitude(at.z - from.z)) <= FUN_004554c0() * 0x100
            && ammunition > 0) {
            FUN_0044ef20(object, -1);
            return told | 2;
        }
    }
    return told | 1;
}

void Weapon::FUN_00455490(CountedObject *object)
{
    if (!is_there(target))
        FUN_0044ef20(object, -1);
}

void Weapon::FUN_004526f0(CountedObject *object, MapObject *other)
{
    if (object != target)
        return;
    if (other && is_unit(other)) {
        PlayerPart *part = other->player_part();
        if (is_enemy(FUN_0045e630(), part))
            return;
    }
    if (field_101 == 4)
        clear(field_f0, DAT_0072d8d0);
    unit()->FUN_00630160_s341(this, 1);
    Shots<Listed, ByDeleting>::end(this);
    drop_target(this);
    turn_back(this);
}

void Weapon::FUN_00452990(int a)
{
    if (values()->field_68 == 2 || values()->field_68 == 9 || values()->field_68 == 7 || a == field_70)
        return;
    field_70 = (BYTE)a;
    end_shots_called(this);
    drop_target(this);
    turn_back(this);
    if (field_70 == 1) {
        if (state == 0) {
            state = 2;
            ticks_to_look = look_again(this);
        } else if (state == 6 || state == 7) {
            ticks_to_look = look_again(this);
        }
    } else if (state == 2) {
        state = 0;
    }
}

// What the way to an object is, from a point with its unit facing so
static __forceinline BYTE way_to(Weapon *weapon, MapObject *object, Position *from,
                                 BYTE facing)
{
    Position to(0, 0, 0);
    Position aim(0, 0, 0);
    object->FUN_004777d0(from, &to);
    if (weapon->values()->field_68 >= 3 && weapon->values()->field_68 <= 5)
        object->FUN_004777a0(&aim);
    else
        aim.copy(to);
    return weapon->FUN_00453620(object, &to, &aim, from, weapon->FUN_0045e680(facing));
}

// The same where it has the positions' functions out of line
static __forceinline BYTE way_to_called(Weapon *weapon, MapObject *object,
                                        Position *from, BYTE facing)
{
    Position to;
    Position aim;
    object->FUN_004777d0(from, &to);
    if (weapon->values()->field_68 >= 3 && weapon->values()->field_68 <= 5)
        object->FUN_004777a0(&aim);
    else
        aim.assign(&to);
    return weapon->FUN_00453620(object, &to, &aim, from, weapon->FUN_0045e680(facing));
}

// Its range, with its unit's rank's
static __forceinline int range_of(Weapon *weapon)
{
    Type_0044c910 *values = weapon->values();
    return weapon->unit()->FUN_00410b80(4) + values->field_38;
}

// The found sorted: the first step of 0x415e30
static __forceinline void sort(Class_0072b6dc *found)
{
    int first = 0;
    int last = found->count - 1;
    if (found->count) {
        int end = last;
        FoundUnit middle;
        middle.FUN_004559a0(found->elements + last / 2);
        while (first < last) {
            while (found->field_14(found->elements + first, &middle))
                first++;
            while (found->field_14(&middle, found->elements + last))
                last--;
            if (first > last)
                break;
            FoundUnit other;
            other.FUN_004559a0(found->elements + first);
            found->elements[first].FUN_004a58b0(found->elements + last);
            found->elements[last].FUN_004a58b0(&other);
            first++;
            last--;
        }
        if (last > 0)
            found->FUN_00415e30(0, last);
        if (first < end)
            found->FUN_00415e30(first, end);
    }
}

static __forceinline void empty(Class_0072b6dc *found)
{
    if (found->count > 0) {
        FoundUnit *gone = found->elements;
        for (int count = found->count; count; count--, gone++)
            ((Type_00404820 *)gone)->FUN_00404820(0);
        found->count = 0;
    }
}

// One to fire at looked for: the first of those in its range, in their
// order, it can hit; or on a vehicle the one its unit finds
void Weapon::FUN_00450e20()
{
    if (ticks_to_look > 0) {
        ticks_to_look--;
        return;
    }
    int kinds = 0x40;
    ticks_to_look = look_again(this);
    if (weapon_flags & 0x100)
        kinds = 0x4d;
    if (weapon_flags & 2)
        kinds |= 2;
    CActive *on = unit();
    if (weapon_flags & 8) {
        on->FUN_004786d0_s68(kinds, 1, 15, range_of(this));
        Class_0072b6dc *found = on->FUN_00413fa0();
        if (found->count > 0) {
            Position from(0, 0, 0);
            BYTE facing;
            muzzle(this, &from, &facing);
            sort(found);
            int count = found->count;
            int i;
            for (i = 0; i < count; i++) {
                if (values()->field_68 == 12 && weapon_flags & 8 && is_unit(found->elements[i].field_0)
                    && found->elements[i].field_0->flags & 8)
                    continue;
                if (way_to_called(this, (MapObject *)found->elements[i].field_0, &from, facing)
                    == PATH_CLEAR)
                    break;
            }
            if (i < count)
                FUN_0044ef20(found->elements[i].field_0, -1);
            empty(found);
        }
    } else {
        CountedObject *object = on->FUN_00630160_s75(kinds, range_of(this));
        if (object) {
            object->references++;
            if (!on->FUN_00630160_s340(this, object)) {
                Position from(0, 0, 0);
                BYTE facing;
                FUN_0044e900(&from, &facing);
                if (FUN_00453580((MapObject *)object, &from, facing) == PATH_CLEAR)
                    FUN_0044ef20(object, -1);
            }
            object->give_up();
        }
    }
}

// Its burst over: back, with its unit's script told, or on to the next
void Weapon::FUN_00450b40()
{
    if (field_a0) {
        if (!field_9c) {
            field_a0 = 0;
            clear(target, DAT_0072d8d0);
            unit()->FUN_00630160_s341(this, 0);
            field_78 = 40;
            state = 6;
            ticks_to_look = look_again(this);
            return;
        }
        if (!is_loaded(this)) {
            field_a0 = 0;
            clear(target, DAT_0072d8d0);
            unit()->FUN_00630160_s341(this, 2);
            field_78 = 40;
            state = 6;
            ticks_to_look = look_again(this);
            return;
        }
        ticks_to_look = 10;
        field_78 = 0;
        if (field_d4)
            state = 3;
        else
            state = 4;
        return;
    }
    MapObject *target = (MapObject *)this->target;
    if (is_there(target) && is_unit(target)) {
        PlayerPart *part = target->player_part();
        if (is_enemy(FUN_0045e630(), part)
            && !(values()->field_68 == 12 && weapon_flags & 8 && is_unit(this->target)
                 && this->target->flags & 8 << 0)
            && field_9c) {
            if (is_loaded(this)) {
                ticks_to_look = 10;
                field_78 = 0;
                if (field_d4)
                state = 3;
            else
                state = 4;
                return;
            }
            if (field_70 == 1)
                clear(this->target, DAT_0072d8d0);
            unit()->FUN_00630160_s341(this, 2);
            field_78 = 40;
            state = 6;
            ticks_to_look = look_again(this);
            return;
        }
    }
    clear(this->target, DAT_0072d8d0);
    unit()->FUN_00630160_s341(this, 0);
    field_78 = 40;
    state = 6;
    ticks_to_look = look_again(this);
}

// --- fired -------------------------------------------------------------------

// The players that see a tile's square of the map
static inline WORD seen_by(const Position &position)
{
    return DAT_008880a0[(position.y >> 10) * 64 + (position.x >> 10)];
}

// Its shots' list, empty
static __forceinline Class_0072dd6c *new_shots()
{
    return new_array((Class_0072dd6c *)0);
}

// A shot, by its unit
static __forceinline Shot *make_shot(Weapon *weapon)
{
    Shot *made = (Shot *)FUN_0045fcf0(sizeof(Shot));
    Shot *shot = made ? made->construct() : 0;
    shot->make_from_entry(weapon->field_7c);
    return shot;
}

static __forceinline int distance_of(Weapon *weapon)
{
    Type_0044c910 *values = weapon->values();
    return weapon->unit()->FUN_00410b80(5) + values->field_70;
}

static __forceinline int harm_of(Weapon *weapon, Shot *shot)
{
    int harm = shot->values()->field_84;
    Type_0044c910 *values = weapon->values();
    return weapon->unit()->FUN_00410b80(2) * harm / 100 + values->field_74;
}

static __forceinline void shoot(Weapon *weapon, Shot *shot, int number)
{
    MapObject *unit = weapon->mounted_on;
    int distance = distance_of(weapon);
    int harm = harm_of(weapon, shot);
    shot->FUN_0049bea0(harm, distance, unit, weapon->field_98, (BYTE)number);
}

// src/counted.h's, inline however long the function is
static __forceinline void release_shot(CountedObject *object)
{
    if (object && --object->references == 0) {
        if (object->flags & 1)
            object->FUN_006ffb80();
        object->deleting_destructor(1);
    }
}

static __forceinline void hold_shot(CountedObject *&slot, CountedObject *object)
{
    CountedObject *old = slot;
    slot = object;
    if (object)
        object->references++;
    release_shot(old);
}

static __forceinline void add_shot(Class_0072dd6c *shots, Shot *shot)
{
    int index = shots->count;
    shots->FUN_0056cee0(index + 1, -1, 1);
    hold_shot(((CountedObject **)shots->elements)[index], shot);
}

// The players that see it and an object, once it's a unit
static __forceinline WORD seen_with(Weapon *weapon, CountedObject *object)
{
    WORD players = (WORD)((MapObject *)object)->FUN_00477df0();
    return players |= (WORD)weapon->FUN_00477df0();
}

// The same, asked in the other order
static __forceinline WORD seen_with_it(Weapon *weapon, CountedObject *object)
{
    WORD players = (WORD)weapon->FUN_00477df0();
    return players |= (WORD)((MapObject *)object)->FUN_00477df0();
}

static __forceinline int is_hostile(Weapon *weapon, CountedObject *object)
{
    return is_unit(object)
        && is_enemy(weapon->FUN_0045e630(), ((MapObject *)object)->player_part());
}

// Where a shot ends that can't go all the way
static __forceinline void shorten(Position &end, const Position &from, int range,
                                  int distance)
{
    end.x = (end.x - from.x) * range / distance + from.x;
    end.y = (end.y - from.y) * range / distance + from.y;
    end.z = (end.z - from.z) * range / distance + from.z;
}

// A shot sent on to what's hit, to what's in the way or to the place; seen by the players
// who see either end
static __forceinline void send_shot(Weapon *weapon, const Position *from, int shielded, int i)
{
    // The shot is looked up before the players are asked for, as the original does
    if (weapon->field_e8) {
        if (weapon->weapon_target && is_unit(weapon->weapon_target)) {
            Shot *shot = weapon->shots->elements[i];
            shot->set_seen_by((WORD)weapon->FUN_00477df0()
                              | (WORD)((MapObject *)weapon->weapon_target)->FUN_00477df0());
        } else {
            Shot *shot = weapon->shots->elements[i];
            shot->set_seen_by((WORD)weapon->FUN_00477df0());
        }
        weapon->shots->elements[i]->FUN_0049cfe0(weapon->weapon_target, &weapon->field_b4,
            weapon->field_ac, shielded);
    } else if (weapon->field_e4 && is_there(weapon->weapon_target)) {
        if (is_unit(weapon->weapon_target)) {
            Shot *shot = weapon->shots->elements[i];
            WORD players = (WORD)((MapObject *)weapon->weapon_target)->FUN_00477df0();
            shot->set_seen_by(players | (WORD)weapon->FUN_00477df0());
        } else {
            Shot *shot = weapon->shots->elements[i];
            shot->set_seen_by((WORD)weapon->FUN_00477df0());
        }
        Position aim(0, 0, 0);
        BYTE part = (BYTE)((MapObject *)weapon->weapon_target)->FUN_004777d0(from, &aim);
        weapon->shots->elements[i]->FUN_0049cfe0(weapon->weapon_target, &weapon->field_b4, part,
            shielded);
    } else {
        WORD seen = seen_by(weapon->field_b4);
        Shot *shot = weapon->shots->elements[i];
        shot->set_seen_by((WORD)weapon->FUN_00477df0() | seen);
        weapon->shots->elements[i]->FUN_0049ca20(&weapon->field_b4);
    }
}

// The same for one the weapon carries along
static __forceinline void send_carried_shot(Weapon *weapon, CountedObject *object, Shot *shot)
{
    if (weapon->field_bc && is_there(weapon->target)) {
        if (is_unit(weapon->target))
            shot->set_seen_by(seen_with(weapon, weapon->target));
        else
            shot->set_seen_by((WORD)weapon->FUN_00477df0());
        shot->FUN_0049cd60(weapon->target, weapon->field_ac);
    } else if (is_there(object)) {
        if (is_unit(object))
            shot->set_seen_by(seen_with_it(weapon, object));
        else
            shot->set_seen_by((WORD)weapon->FUN_00477df0());
        shot->FUN_0049cd60(object, 0);
    } else {
        WORD seen = seen_by(weapon->field_b4);
        shot->set_seen_by((WORD)weapon->FUN_00477df0() | seen);
        shot->FUN_0049ca20(&weapon->field_b4);
    }
}

// Shots that follow the target: all made, then sent from one muzzle after the other
static __forceinline int fire_after_target(Weapon *weapon, int *ticks, Position &position,
                                           Type_0044e700 &angles)
{
    if (!weapon->target)
        return 2;
    weapon->muzzle_position(0, &position, &angles, 1);
    WORD players = seen_with(weapon, weapon->target);
    for (int number = 0; number < weapon->field_90; number++) {
        Shot *shot = make_shot(weapon);
        shot->set_seen_by(players);
        shoot(weapon, shot, number);
        *ticks = shot->values()->field_70;
        if (!weapon->shots) {
            Class_0072dd6c *made = (Class_0072dd6c *)allocate_cleared(sizeof(Class_0072dd6c));
            weapon->shots = made ? made->construct() : 0;
        }
        add_shot(weapon->shots, shot);
        release_shot(shot);
    }
    hold_shot(weapon->weapon_target, weapon->target);
    weapon->field_e4 = 1;
    weapon->field_e8 = 1;
    int i = -1;
    while (next_shot(weapon->shots, &i, (ByDeleting *)0)) {
        Position at(0, 0, 0);
        if (weapon->field_94)
            weapon->muzzle_position(weapon->field_94, &at, &angles, 1);
        else
            at.copy(position);
        weapon->shots->elements[i]->place_at(&at, (const BYTE *)&angles, 1);
        weapon->FUN_004552f0(&at, (const BYTE *)&angles);
        weapon->shots->elements[i]->FUN_0049cd60(weapon->weapon_target, weapon->field_ac);
        weapon->field_94 = (weapon->field_94 + 1) % weapon->field_8c;
    }
    return 0;
}

// Shots that go straight: only if nothing of one's own is in the way
static __forceinline int fire_straight(Weapon *weapon, const Position *from, int *ticks,
                                       Position &position, Type_0044e700 &angles)
{
    BYTE facing;
    muzzle(weapon, &position, &facing);
    if (!weapon->field_bc) {
        int distance;
        if (weapon->values()->field_68 == 3 && weapon->target) {
            Position middle(0, 0, 0);
            ((MapObject *)weapon->target)->FUN_004777a0(&middle);
            weapon->FUN_0044dc40(&position, &middle, weapon->target, &weapon->field_b4,
                &weapon->weapon_target, &distance, 0);
            if (weapon->weapon_target == weapon->target)
                weapon->field_b4.copy(weapon->weapon_position);
        } else {
            weapon->FUN_0044dc40(&position, &weapon->weapon_position, weapon->target,
                &weapon->field_b4, &weapon->weapon_target, &distance, 0);
        }
        int hit = weapon->weapon_target && weapon->weapon_target == weapon->target;
        weapon->field_bc = hit;
        weapon->field_e4 = weapon->weapon_target != 0;
        weapon->field_e8 = hit;
        int range = weapon->FUN_004554c0();
        if (distance > range) {
            shorten(weapon->field_b4, position, range, distance);
            weapon->field_e4 = 0;
            weapon->field_e8 = 0;
            weapon->field_bc = 0;
        }
    }
    if (weapon->target) {
        if (!weapon->field_e8 && (!weapon->weapon_target
            || !is_hostile(weapon, weapon->weapon_target)))
            return 2;
    } else if (weapon->weapon_target && !is_hostile(weapon, weapon->weapon_target)) {
        return 2;
    }
    for (int number = 0; number < weapon->field_90; number++) {
        Shot *shot = make_shot(weapon);
        shoot(weapon, shot, number);
        *ticks = shot->values()->field_70;
        if (!weapon->shots)
            weapon->shots = new_shots();
        add_shot(weapon->shots, shot);
        release_shot(shot);
    }
    int shielded = 0;
    if (weapon->field_e4 && weapon->weapon_target && is_unit(weapon->weapon_target)
        && ((MapObject *)weapon->weapon_target)->GetShield() > 0)
        shielded = 1;
    int i = -1;
    while (next_shot(weapon->shots, &i, (ByDestructor *)0)) {
        Position at(0, 0, 0);
        weapon->muzzle_position(weapon->field_94, &at, &angles, 1);
        weapon->shots->elements[i]->place_at(&at, (const BYTE *)&angles, 1);
        weapon->FUN_004552f0(&at, (const BYTE *)&angles);
        send_shot(weapon, from, shielded, i);
        weapon->field_94 = (weapon->field_94 + 1) % weapon->field_8c;
    }
    return 0;
}

// Shots that stay with the weapon as they go
static __forceinline int fire_beam(Weapon *weapon, Position &position, Type_0044e700 &angles)
{
    BYTE facing;
    muzzle(weapon, &position, &facing);
    CountedObject *object = 0;      // what the shot meets, held
    if (!weapon->field_bc) {
        int distance;
        if (weapon->target) {
            Position middle(0, 0, 0);
            ((MapObject *)weapon->target)->FUN_004777a0(&middle);
            weapon->FUN_0044dc40(&position, &middle, weapon->target, &weapon->field_b4, &object,
                &distance, 0);
            if (object == weapon->target)
                weapon->field_b4.copy(weapon->weapon_position);
        } else {
            weapon->FUN_0044dc40(&position, &weapon->weapon_position, 0, &weapon->field_b4,
                &object, &distance, 0);
        }
        weapon->field_bc = object == weapon->target;
        int range = weapon->FUN_004554c0();
        if (distance > range) {
            weapon->field_bc = 0;
            shorten(weapon->field_b4, position, range, distance);
        }
    }
    if (weapon->target) {
        if (!weapon->field_bc && (!object || !is_hostile(weapon, object))) {
            let_go(object);
            return 2;
        }
    } else if (object && !is_hostile(weapon, object)) {
        let_go(object);
        return 2;
    }
    Class_0072dd6c *shots = 0;
    for (int number = 0; number < weapon->field_90; number++) {
        Shot *shot = make_shot(weapon);
        shoot(weapon, shot, number);
        if (!shots)
            shots = new_shots();
        add_shot(shots, shot);
        release_shot(shot);
    }
    int i = -1;
    while (next_shot(shots, &i, (Inline *)0)) {
        Position at(0, 0, 0);
        weapon->muzzle_position(weapon->field_94, &at, &angles, 1);
        Shot *shot = shots->elements[i];
        if (shot)
            shot->references++;
        shot->FUN_004a4790(&at, (const BYTE *)&angles);
        weapon->FUN_004552f0(&at, (const BYTE *)&angles);
        send_carried_shot(weapon, object, shot);
        weapon->field_94 = (weapon->field_94 + 1) % weapon->field_8c;
        release_shot(shot);
    }
    if (shots)
        shots->deleting_destructor(1);
    let_go(object);
    return 1;
}

BYTE Weapon::fire(const Position *from, int *ticks)
{
    Position position(0, 0, 0);
    Type_0044e700 angles;
    angles.field_0 = 0;
    angles.field_1 = 0;
    angles.field_2 = 0;
    switch (values()->field_68) {
    case 2:
        return fire_after_target(this, ticks, position, angles);
    case 1:
    case 3:
        return fire_straight(this, from, ticks, position, angles);
    case 4:
    case 5:
        return fire_beam(this, position, angles);
    case 7:
    case 14:
        // None from the tunnels
        position.copy(mounted_on->position);
        if ((position.z & 0xe000) == 0x2000)
            return 2;
        break;
    }
    if (weapon_flags & 0x10) {
        int place;
        for (place = 3; place >= 0; place--)
            if (FUN_005463a0_s33(place))
                break;
        if (place >= 0)
            FUN_005463a0_s35(place);
    }
    WORD players;
    if (field_a0) {
        WORD seen = seen_by(weapon_position);
        players = (WORD)FUN_00477df0() | seen;
    } else if (target && is_unit(target)) {
        players = seen_with(this, target);
    } else {
        players = (WORD)FUN_00477df0();
    }
    for (int number = 0; number < field_90; number++) {
        Shot *shot = make_shot(this);
        shot->set_seen_by(players);
        shoot(this, shot, number);
        Position at(0, 0, 0);
        muzzle_position(field_94, &at, &angles, 1);
        if (values()->field_54 == 2)
            angles.field_1 = (signed char)values()->field_58;
        shot->place_at(&at, (const BYTE *)&angles, 1);
        FUN_004552f0(&at, (const BYTE *)&angles);
        if (field_a0)
            shot->FUN_0049ca20(&weapon_position);
        else
            shot->FUN_0049cd60(target, field_ac);
        field_94 = (field_94 + 1) % field_8c;
        release_shot(shot);
    }
    return 1;
}

// --- its tick ----------------------------------------------------------------

// Whether two points are within a quarter of a tile
static inline int is_near(const Position &a, const Position &b)
{
    return magnitude(a.x - b.x) < 0x40 && magnitude(a.y - b.y) <= 0x40
        && magnitude(a.z - b.z) < 0x40;
}

// The same within half of one, and a few degrees: for the kind 9
static __forceinline int is_near_enough(BYTE a, BYTE b, const Position &from,
                                        const Position &to)
{
    return magnitude(a - b) <= 9 && magnitude(from.x - to.x) < 0x80
        && magnitude(from.y - to.y) <= 0x80
        && magnitude(from.z - to.z) < 0x80;
}

static inline int differ(const Position &a, const Position &b)
{
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

// How far a point is on the map
static __forceinline int flat_distance(const Position &to, const Position &from)
{
    int y = magnitude(to.y - from.y);
    int x = magnitude(to.x - from.x);
    return x < y ? x / 2 + y : y / 2 + x;
}

// How far a point is; how high it is doesn't count for the kinds 8, 11 and 17,
// and what they fire at counts where it stands, if that's nearer
static __forceinline int distance_to(Weapon *weapon, const Position &to,
                                     const Position &from)
{
    if (weapon->values()->field_68 == 11 || weapon->values()->field_68 == 8
        || weapon->values()->field_68 == 17) {
        int distance = flat_distance(to, from);
        MapObject *target = (MapObject *)weapon->target;
        if (target) {
            int other = flat_distance(target->position, from);
            if (other <= distance)
                distance = other;
        }
        return distance;
    }
    return length_of(magnitude(to.x - from.x), magnitude(to.y - from.y),
                     magnitude(to.z - from.z));
}

// Its burst over, its unit's script told what of it
static __forceinline void stop(Weapon *weapon)
{
    weapon->field_78 = 40;
    weapon->state = 6;
    weapon->ticks_to_look = look_again(weapon);
}

// Whether what it fires at can't be fired at any more
static __forceinline int is_lost(Weapon *weapon)
{
    return !is_there(weapon->target) || !can_hit(weapon, (MapObject *)weapon->target);
}

// The ticks it loads for, less by its unit's rank's
static __forceinline int loading(Weapon *weapon)
{
    int ticks = weapon->values()->field_7c;
    return ticks - weapon->unit()->FUN_00410b80(3) * ticks / 100;
}

// The target given up: it couldn't be fired at for too long
static __forceinline void give_up_target(Weapon *weapon)
{
    weapon->unit()->FUN_00630160_s341(weapon, 1);
    weapon->field_a0 = 0;
    clear(weapon->target, DAT_0072d8d0);
    weapon->state = 7;
    weapon->ticks_to_look = look_again(weapon);
}

// Whether it has to turn again first: what carries it, or the target, has moved too
// far since it was turned. Moved a little, only the distance is measured again
static __forceinline int has_to_turn(Weapon *weapon, const Position &from, BYTE heading)
{
    if (weapon->field_a0) {
        if (heading == weapon->field_c0 && is_near(from, weapon->field_c2)) {
            if (differ(from, weapon->field_c2))
                weapon->field_d8 = 1;
        } else {
            weapon->field_c0 = heading;
            weapon->field_c2.copy(from);
            if (weapon->weapon_flags & 0x60) {
                weapon->field_d4 = 0;
                weapon->state = 4;
                weapon->ticks_to_look = 10;
                return 1;
            }
            weapon->field_bc = 0;
            weapon->field_d8 = 1;
        }
    } else {
        weapon->field_ac = (BYTE)((MapObject *)weapon->target)->FUN_004777d0(&from,
            &weapon->weapon_position);
        if (weapon->values()->field_68 == 9) {
            if (!is_near_enough(heading, weapon->field_c0, from, weapon->field_c2)) {
                weapon->field_c0 = heading;
                weapon->field_c2.copy(from);
                weapon->field_c8.copy(weapon->weapon_position);
                weapon->field_d4 = 0;
                weapon->state = 4;
                weapon->ticks_to_look = 10;
                return 1;
            }
            if (differ(from, weapon->field_c2) || differ(weapon->weapon_position, weapon->field_c8))
                weapon->field_d8 = 1;
        } else if (heading == weapon->field_c0 && is_near(from, weapon->field_c2)
                   && is_near(weapon->weapon_position, weapon->field_c8)) {
            if (differ(from, weapon->field_c2) || differ(weapon->weapon_position, weapon->field_c8))
                weapon->field_d8 = 1;
        } else {
            weapon->field_c0 = heading;
            weapon->field_c2.copy(from);
            weapon->field_c8.copy(weapon->weapon_position);
            if (weapon->weapon_flags & 0x60) {
                weapon->field_d4 = 0;
                weapon->state = 4;
                weapon->ticks_to_look = 10;
                return 1;
            }
            weapon->field_bc = 0;
            weapon->field_d8 = 1;
        }
    }
    return 0;
}

// Its shots sent off, and what comes of them: the target let go if there's one's own in
// the way, the loading, the unit told when the ammunition is low or out
static __forceinline void shoot_at_target(Weapon *weapon, const Position &from)
{
    weapon->field_78 = 0;
    BYTE fired = weapon->fire(&from, &weapon->field_78);
    if (fired == 2) {
        if (weapon->field_101 == 4)
            clear(weapon->field_f0, DAT_0072d8d0);
        weapon->unit()->FUN_00630160_s341(weapon, 1);
        weapon->field_9c = 0;
        clear(weapon->target, DAT_0072d8d0);
        weapon->unit()->FUN_00630160_s341(weapon, 0);
        stop(weapon);
        return;
    }
    if (weapon->field_9c != -1)
        weapon->field_9c--;
    weapon->ammunition -= weapon->field_90;
    weapon->field_84 = loading(weapon);
    if (weapon->mesh->frames(2) > 1 && !(weapon->weapon_flags & 0x10)) {
        weapon->field_74 = 1;
        if (!fired)
            weapon->field_74 = 3;
    } else {
        weapon->field_74 = 0;
    }
    weapon->set_timed_flags(1);
    if (weapon->weapon_flags & 1) {
        if (weapon->ammunition < weapon->field_90) {
            weapon->unit()->FUN_005463a0_s339(weapon);
            weapon->unit()->FUN_00414ea0(weapon);
        } else {
            int half = weapon->values()->field_88 / 2;
            if (weapon->ammunition <= half && weapon->ammunition > half - weapon->field_90)
                weapon->unit()->FUN_005463a0_s338(weapon);
        }
    }
    if (!fired) {
        weapon->field_c2.copy(from);
        if (weapon->field_e4)
            weapon->field_c8.copy(weapon->weapon_position);
        else
            weapon->field_c8.copy(weapon->field_b4);
        weapon->state = 5;
        return;
    }
    weapon->FUN_00450b40();
}

// With a target it points at: fired once it is loaded and near enough, let go when the
// target is lost or it has waited too long; turned again when either has moved
static __forceinline void fire_when_ready(Weapon *weapon)
{
    weapon->field_78++;
    if (weapon->ticks_to_look-- > 0)
        return;
    weapon->ticks_to_look = 10;
    if (weapon->field_78 > (weapon->field_70 == 1 ? 100 : 200)
                       + higher(weapon->values()->field_7c, weapon->values()->field_84)) {
        give_up_target(weapon);
        return;
    }
    if (!weapon->field_a0 && is_lost(weapon)) {
        weapon->unit()->FUN_00630160_s341(weapon, 0);
        clear(weapon->target, DAT_0072d8d0);
        stop(weapon);
        return;
    }
    Position from(0, 0, 0);
    from.copy(weapon->mounted_on->position);
    BYTE heading = weapon->FUN_0045e660();
    if (has_to_turn(weapon, from, heading))
        return;
    if (weapon->field_d8) {
        if (weapon->weapon_position.layer() == from.layer()
            && distance_to(weapon, weapon->weapon_position, from) <= weapon->FUN_004554c0() + 0x80)
            weapon->field_d0 = 1;
        else
            weapon->field_d0 = 0;
        weapon->field_d8 = 0;
    }
    if (weapon->field_d0 && weapon->field_d4 && weapon->field_84 <= 0
        && weapon->ammunition >= weapon->field_90)
        shoot_at_target(weapon, from);
}

// While it turns to its target; once it points there it can fire
static __forceinline void turn_to_target(Weapon *weapon)
{
    weapon->field_78++;
    if (weapon->ticks_to_look-- <= 0) {
        weapon->ticks_to_look = 10;
        if (weapon->field_78 > (weapon->field_70 == 1 ? 100 : 200)) {
            give_up_target(weapon);
            return;
        }
        if (!weapon->field_a0) {
            if (is_lost(weapon)) {
                weapon->unit()->FUN_00630160_s341(weapon, 0);
                clear(weapon->target, DAT_0072d8d0);
                stop(weapon);
                return;
            }
            weapon->field_c2.copy(weapon->mounted_on->position);
            weapon->field_c0 = weapon->FUN_0045e660();
            weapon->field_ac = (BYTE)((MapObject *)weapon->target)->FUN_004777d0(&weapon->field_c2,
                &weapon->weapon_position);
            weapon->field_c8.copy(weapon->weapon_position);
        }
    }
    if (!weapon->field_d4)
        weapon->field_bc = 0;
    weapon->field_d4 = weapon->aim_at(&weapon->weapon_position);
    if (weapon->field_d4) {
        weapon->field_d0 = 0;
        weapon->ticks_to_look = 0;
        weapon->state = 3;
        weapon->field_d8 = 1;
        return;
    }
}

// While its shots go on: they turn as it does, and end when it can no longer reach or
// aim at the place
static __forceinline void keep_shots_going(Weapon *weapon)
{
    if (weapon->field_78-- == 0) {
        Shots<Inline, Inline>::remove(weapon->shots);
        weapon->field_74 = 0;
        set_frame(weapon, 0);
        weapon->field_84 = loading(weapon);
        weapon->FUN_00450b40();
        return;
    }
    int moved = 0;
    int touched = 0;
    Position from(Position::unset);
    from.copy(weapon->mounted_on->position);
    BYTE heading = weapon->FUN_0045e660();
    if (heading != weapon->field_c0) {
        weapon->field_c0 = heading;
        weapon->field_d4 = 0;
    }
    if (differ(from, weapon->field_c2)) {
        weapon->field_c2.copy(from);
        weapon->field_d0 = 0;
        weapon->field_d4 = 0;
        weapon->field_bc = 0;
        moved = 1;
    }
    if (!weapon->field_a0 && weapon->field_e4 && weapon->weapon_target) {
        if (weapon->weapon_target->flags & 2 && weapon->weapon_target->flags & 4) {
            ((MapObject *)weapon->weapon_target)->FUN_00477770(weapon->field_ac,
                &weapon->weapon_position);
            if (differ(weapon->weapon_position, weapon->field_c8)) {
                weapon->field_c8.copy(weapon->weapon_position);
                weapon->field_d0 = 0;
                weapon->field_d4 = 0;
                weapon->field_bc = 0;
                moved = 1;
                touched = 1;
            }
        } else {
            weapon->field_d0 = 1;
            weapon->field_d4 = 1;
            weapon->field_bc = 0;
            touched = 1;
            weapon->field_e8 = 0;
        }
    }
    if (!weapon->field_d0)
        weapon->field_d0 = distance_to(weapon, weapon->weapon_position, from)
                           <= weapon->FUN_004554c0() + 0x80;
    if (touched && weapon->field_e4 && !weapon->field_e8)
        weapon->field_d0 = 0;
    if (!weapon->field_d4)
        weapon->field_d4 = weapon->aim_at(&weapon->weapon_position);
    if (weapon->field_d0 && weapon->field_d4) {
        int first = -1;
        if (moved && next_shot(weapon->shots, &first, (Inline *)0)) {
            Position position(0, 0, 0);
            Type_0044e700 angles;
            angles.field_0 = angles.field_1 = angles.field_2 = 0;
            int spot = (weapon->field_94 + weapon->field_90) % weapon->field_8c;
            int i = -1;
            while (next_shot(weapon->shots, &i, (Inline *)0)) {
                weapon->muzzle_position(spot, &position, &angles, 1);
                weapon->shots->elements[i]->FUN_0049d4a0(&position, (BYTE *)&angles);
                if (weapon->field_e4)
                    weapon->shots->elements[i]->FUN_0049d4c0();
                spot = (spot + 1) % weapon->field_8c;
            }
        }
        return;
    }
    int i = -1;
    while (next_shot(weapon->shots, &i, (Inline *)0))
        weapon->shots->elements[i]->FUN_0049e670();
    Shots<Inline, Inline>::remove(weapon->shots);
    weapon->field_74 = 0;
    set_frame(weapon, 0);
    weapon->field_84 = loading(weapon) - weapon->field_78;
    if (weapon->field_84 < 0)
        weapon->field_84 = 0;
    weapon->FUN_00450b40();
}

int Weapon::FUN_0044f560(int a)
{
    if (!FUN_0045e7d0(a))
        return 0;
    if (field_84 > 0)
        field_84--;
    if (!(weapon_flags & 1) && ammunition < values()->field_88) {
        if (field_88 > 0) {
            field_88--;
        } else {
            ammunition++;
            if (weapon_flags & 0x10) {
                int entry = values_of(field_7c)[0x64 / 4].word;
                if (entry == -1)
                    entry = field_7c;
                Scenery *made = (Scenery *)allocate_cleared(sizeof(Scenery));
                Scenery *rocket = made ? made->construct() : 0;
                rocket->make_from_entry(entry);
                FUN_00630160_s34(rocket, -1);
                release(rocket);
            }
            field_88 = values()->field_84;
        }
    }
    if (field_74) {
        int frame = animation_frames[2];
        if (frame < mesh->frames(2) - 1) {
            set_frame(this, frame + 1);
        } else {
            set_frame(this, 0);
            if (!(field_74 & 2))
                field_74 = 0;
        }
    }
    switch (state) {
    case 3:
        fire_when_ready(this);
        break;
    case 4:
        turn_to_target(this);
        break;
    case 5:
        keep_shots_going(this);
        break;
    case 6:
        if (field_78-- <= 0)
            state = 7;
        else if (field_78 > 20)
            aim_at(&weapon_position);
        if (field_70 == 1 && is_loaded(this))
            FUN_00450e20();
        break;
    case 7:
        if (FUN_0045e980()) {
            if (field_70 == 1) {
                if (is_loaded(this))
                    state = 2;
                else
                    state = 1;
            } else {
                if (is_loaded(this))
                    state = 0;
                else
                    state = 1;
            }
            return 1;
        }
        if (field_70 == 1 && is_loaded(this))
            FUN_00450e20();
        break;
    case 2:
        FUN_00450e20();
        break;
    }
    return 1;
}

// --- where it is, and where it points ----------------------------------------

void Weapon::FUN_0044e900(Position *position, BYTE *facing)
{
    muzzle_apart(this, position, facing);
}

// The distance between two angles
static __forceinline BYTE apart(signed char angle)
{
    int off = angle;
    return (BYTE)(off < 0 ? -off : off);
}

int Weapon::FUN_0044e4b0(char from, char to)
{
    signed char off;
    if (field_5c) {
        off = from - to;
        if (apart(off) <= field_54) {
            heading += to - from;
            return 1;
        }
        if (off > 0)
            heading -= field_54;
        else
            heading += field_54;
        return 0;
    }
    off = from - to;
    if (apart(off) <= field_54) {
        BYTE angle = heading + (to - from);
        signed char turned = angle - field_56;
        if (apart(turned) <= field_58)
            heading = angle;
        else if (turned > 0)
            heading = field_58 + field_56;
        else
            heading = field_56 - field_58;
        return 1;
    }
    BYTE angle = heading;
    signed char turned = angle - field_56;
    signed char wanted = turned - from + to;
    if (turned >= 0) {
        if (wanted < 0)
            angle -= field_54;
        else if (off > 0)
            angle -= field_54;
        else
            angle += field_54;
    } else {
        if (wanted < 0 && off > 0)
            angle -= field_54;
        else
            angle += field_54;
    }
    signed char past = angle - field_56;
    if (apart(past) <= field_58) {
        heading = angle;
        return 0;
    }
    if (past > 0)
        heading = field_58 + field_56;
    else
        heading = field_56 - field_58;
    signed char left = to - FUN_0045e660();
    left -= field_56;
    return apart(left) - field_58 <= (int)((unsigned)(values()->field_4c * 6) / 5);
}

int Weapon::FUN_0044e650()
{
    int done = 0;
    if (weapon_flags & 0x40) {
        if (apart((signed char)field_2b) < field_55) {
            field_2b = 0;
            if ((signed char)field_60 < 0)
                field_2b = field_60;
            else if ((signed char)field_61 > 0)
                field_2b = field_61;
            done = 1;
        } else if ((signed char)field_2b < 0) {
            field_2b += field_55;
            if ((signed char)field_2b > (signed char)field_60) {
                field_2b = field_60;
                done = 1;
            }
        } else {
            field_2b -= field_55;
            if ((signed char)field_2b < (signed char)field_61) {
                field_2b = field_61;
                done = 1;
            }
        }
    } else if (weapon_flags & 0x10 && animation_frames[2] > 0) {
        set_frame(this, animation_frames[2] - 1);
        done = 0;
    } else {
        done = 1;
    }
    if ((!(weapon_flags & 0x20) || Class_0072f50c::FUN_0045e980()) && done)
        return 1;
    return 0;
}

// Where its muzzle is (a spot light of its mesh, by number), and its angles:
// turned is whether the barrel's place turns with it
void Weapon::muzzle_position(int spot, Position *position, Type_0044e700 *angles,
                             int turned)
{
    Position place(0, 0, 0);
    BYTE facing = mounted_on->heading;
    int x = 0, y = 0;
    if (turned) {
        BYTE heading = FUN_0045e6b0();
        ((GeometryMesh *)mesh)->FUN_00605f50((Type_00605f50 *)&place, spot, field_2b);
        turn(heading, place, &x, &y);
    }
    place.x = x + field_62;
    place.y = y + field_64;
    place.z += field_66;
    turn(facing, place, &x, &y);
    position->copy(mounted_on->position);
    position->x += x;
    position->y += y;
    position->z += place.z;
    angles->field_0 = FUN_0045e660();
    angles->field_0 += heading;
    angles->field_1 = field_2b;
}

// The angle up a slope: how much higher, and how far
static __forceinline signed char slope(int up, int far_off)
{
    if (!up)
        return 0;
    if (!far_off)
        return up < 0 ? -0x40 : 0x40;
    if (up > 0) {
        if (up < far_off)
            return g_arc_tangents[up * 256 / far_off];
        return 0x40 - g_arc_tangents[far_off * 256 / up];
    }
    if (-up < far_off)
        return -g_arc_tangents[-(up * 256 / far_off)];
    return g_arc_tangents[-(far_off * 256 / up)] - 0x40;
}

int Weapon::aim_at(const Position *to)
{
    int up = 0;
    Type_0044e700 angles;
    angles.field_0 = 0;
    angles.field_1 = 0;
    angles.field_2 = 0;
    Position at(0, 0, 0);
    if (weapon_flags & 0x40) {
        muzzle_position(0, &at, &angles, 0);
        signed char most = field_60;
        signed char least = field_61;
        int x = magnitude(at.x - to->x);
        int y = magnitude(at.y - to->y);
        signed char angle = slope((to->z & 0x1fff) - (at.z & 0x1fff),
                                  x < y ? x / 2 + y : y / 2 + x);
        switch (values()->field_68) {
        case 1:
        case 3:
        case 4:
        case 5:
        case 12:
        case 13:
            if (apart(angles.field_1 - angle) <= field_55) {
                up = 1;
                if (angle > most)
                    angle = most;
                else if (angle < least)
                    angle = least;
                angles.field_1 = angle;
            } else if (angles.field_1 < angle) {
                angles.field_1 += field_55;
                if (angles.field_1 > most) {
                    angles.field_1 = most;
                    if (apart(most - angle) <= (int)((unsigned)(values()->field_50 * 6) / 5))
                        up = 1;
                }
            } else {
                angles.field_1 -= field_55;
                if (angles.field_1 < least) {
                    angles.field_1 = least;
                    if (apart(least - angle) <= (int)((unsigned)(values()->field_50 * 6) / 5))
                        up = 1;
                }
            }
            break;
        case 6:
        case 9:
            if (field_a4 == 1) {
                if (angle > most)
                    angle = most;
                else if (angle < least)
                    angle = least;
            } else if (weapon_flags & 4) {
                angle = least;
            } else {
                angle = most;
            }
            if (apart(angles.field_1 - angle) < field_55) {
                if (angle > most)
                    angle = most;
                else if (angle < least)
                    angle = least;
                angles.field_1 = angle;
                up = 1;
            } else if (angles.field_1 < angle) {
                angles.field_1 += field_55;
                if (angles.field_1 > most) {
                    angles.field_1 = most;
                    up = 1;
                }
            } else {
                angles.field_1 -= field_55;
                if (angles.field_1 < least) {
                    angles.field_1 = least;
                    up = 1;
                }
            }
            break;
        }
        field_2b = angles.field_1;
    } else if (weapon_flags & 0x10) {
        muzzle_position(0, &at, &angles, 0);
        int frames = mesh->frames(2);
        if (!frames)
            frames = 1;
        if (animation_frames[2] < frames - 1) {
            set_frame(this, animation_frames[2] + 1);
            up = 0;
        } else {
            field_2b = (BYTE)values()->field_58;
            up = 1;
        }
    } else {
        muzzle_position(0, &at, &angles, 0);
        up = 1;
    }
    int turned = 1;
    if (weapon_flags & 0x20)
        turned = FUN_0044e4b0(angles.field_0,
                              (char)angle_to(at.x, at.y, to->x, to->y));
    return up & turned;
}

// Whichever way it is, turned to an eighth
int Weapon::FUN_00453200(CountedObject *object)
{
    Position from(0, 0, 0);
    Position to(0, 0, 0);
    from.copy(mounted_on->position);
    ((MapObject *)object)->FUN_004777d0(&from, &to);
    return eighth((BYTE)(angle_to(from.x, from.y, to.x, to.y) - field_56));
}

int Weapon::FUN_004533e0(Position position)
{
    Position from(0, 0, 0);
    from.copy(mounted_on->position);
    return eighth((BYTE)(angle_to(from.x, from.y, position.x, position.y)
                         - field_56));
}

// --- whether it can hit ------------------------------------------------------

BYTE Weapon::FUN_00452b90(CountedObject *object)
{
    Position from(0, 0, 0);
    BYTE facing;
    muzzle(this, &from, &facing);
    return way_to(this, (MapObject *)object, &from, facing);
}

BYTE Weapon::FUN_00453580(MapObject *object, Position *from, BYTE facing)
{
    return way_to(this, object, from, facing);
}

// The way of a shot from a point to another, a tile's quarter at a time: the
// object it meets first (held in *object), or the target it's aimed at, and
// where
void Weapon::FUN_0044dc40(const Position *from, const Position *to,
                          CountedObject *target, Position *hit,
                          CountedObject **object, int *distance, int a)
{
    Position at(0, 0, 0);
    clear(*object, DAT_0072d8d0);
    int z;
    if (values()->field_68 >= 3 && values()->field_68 <= 5)
        z = from->z + 0x50;
    else
        z = from->z;
    int x = from->x;
    int y = from->y;
    int way_x = to->x - x;
    int way_y = to->y - y;
    int way_z = (to->z & 0x1fff) - (z & 0x1fff);
    x <<= 8;
    y <<= 8;
    z <<= 8;
    float f_z = (float)way_z;
    float f_y = (float)way_y;
    float f_x = (float)way_x;
    nearest((float)sqrt(f_x * f_x + f_y * f_y + f_z * f_z), distance);
    int length = *distance;
    if (length > 0) {
        way_x = way_x * 0x4000 / length;
        way_y = way_y * 0x4000 / length;
        way_z = way_z * 0x4000 / length;
    } else {
        way_x = 0;
        way_y = 0;
        way_z = 0;
    }
    int count = (length + 0x100) / 64;
    int i = 0;
    while (i < count) {
        i++;
        int last_x = x;
        int last_y = y;
        int last_z = z;
        x += way_x;
        y += way_y;
        z += way_z;
        at.x = x >> 8;
        at.y = y >> 8;
        at.z = z >> 8;
        if ((short)at.z < 0)
            at.z = 0;
        switch (FUN_004a3020(&at, object, mounted_on, 0)) {
        case 3:
            if (*object == mounted_on)
                break;
            hit->x = last_x >> 8;
            hit->y = last_y >> 8;
            hit->z = last_z >> 8;
            if (!*object && a) {
                int height = FUN_004a2f70(at.tile_x(), at.tile_y(), at.layer());
                int low = hit->z & 0x1fff;
                if (low < height && height - low < 0x17d)
                    hit->z = (hit->z & 0xe000) + height + 0x40;
            }
            return;
        case 4:
            hit->x = last_x >> 8;
            hit->y = last_y >> 8;
            hit->z = last_z >> 8;
            return;
        }
    }
    hold(*object, target);
    hit->copy(*to);
}

// Whether a shot straight from a point gets to an object, or within a tile
// of a point
int Weapon::FUN_00453dd0(const Position *from, CountedObject *object,
                         const Position *to)
{
    CountedObject *met = 0;
    Position hit(0, 0, 0);
    int distance;
    FUN_0044dc40(from, to, object, &hit, &met, &distance, 0);
    if (object) {
        int same = object == met;
        let_go(met);
        return same;
    }
    int z = magnitude((hit.z & 0x1fff) - (to->z & 0x1fff));
    int y = magnitude(hit.y - to->y);
    int x = magnitude(hit.x - to->x);
    if (length_of(x, y, z) < 0x100) {
        let_go(met);
        return 1;
    }
    let_go(met);
    return 0;
}

int Weapon::FUN_00453bf0(CountedObject *object, const Position *to,
                                  const Position *from)
{
    switch (values()->field_68) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 12:
    case 13:
        return FUN_00453dd0(from, object, to) != 0;
    case 10:
        return FUN_00454af0(from, object, to) != 0;
    case 6:
        return FUN_00453fc0(from, values()->field_3c & 1 ? 0 : (signed char)field_60, object, to);
    case 9:
        return 2;
    case 7:
    case 14:
        if ((to->z & 0xe000) == 0x2000 || (from->z & 0xe000) == 0x2000)
            return 0;
        break;
    case 17:
        break;
    }
    return 1;
}

int Weapon::FUN_00453ce0(Type_0042cb30 to, const Position *from)
{
    switch (values()->field_68) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 12:
    case 13:
        return FUN_00453dd0(from, 0, to.position()) != 0;
    case 10:
        return FUN_00454af0(from, 0, to.position()) != 0;
    case 6:
        return FUN_00453fc0(from, values()->field_3c & 1 ? 0 : (signed char)field_60, 0, to.position());
    case 9:
        return 1;
    case 7:
    case 14:
        if ((to.field_4 & 0xe000) == 0x2000 || (from->z & 0xe000) == 0x2000)
            return 0;
        break;
    case 17:
        break;
    }
    return 1;
}

// --- what it is --------------------------------------------------------------

int Weapon::FUN_0044dc30()
{
    return values()->field_68 == 2;
}

int Weapon::FUN_004554c0()
{
    // The shot's values are looked up before the unit is asked
    const Type_0044c910 *own = values();
    if (own->field_68 == 8 || own->field_68 == 17) {
        const ParameterValue *shot = values_of(field_7c);
        int most = unit()->FUN_00410b80(5) + shot[0x74 / 4].word + own->field_70;
        return (unsigned)(most * 0x300) / 4;
    }
    const ParameterValue *shot = values_of(field_7c);
    int most = unit()->FUN_00410b80(5) + shot[0x74 / 4].word + own->field_70;
    return most * 0x100;
}

int Weapon::FUN_00455560()
{
    return values()->field_38 + unit()->FUN_00410b80(4);
}

int Weapon::FUN_00455670()
{
    switch (values()->field_68) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 3:
        return 2;
    case 4:
        return 3;
    case 5:
        return 4;
    case 6:
        if (field_7c != -1)
            return values_of(field_7c)[0x58 / 4].word == 1 ? 5 : 6;
        return 5;
    case 7:
        return 7;
    case 8:
        return 8;
    case 9:
        return 9;
    case 10:
        return 10;
    case 11:
        return 11;
    case 12:
        return 12;
    case 13:
        return 13;
    case 14:
        return 14;
    case 17:
        return 15;
    }
    return 3;
}

// What a weapon does in 20 ticks, by its parameters and its ammunition's
int Weapon::FUN_00455580()
{
    if (field_7c == -1)
        return -1;
    ParameterValue *shot = values_of(field_7c);
    Type_0044c910 *own = values();
    switch (own->field_68) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 17: {
        unsigned hit = shot[0x84 / 4].word;
        int all = (unit()->FUN_00410b80(2) * hit / 100 + own->field_74 + hit) * field_90;
        if (weapon_flags & 1 && values()->field_88 == 1)
            return all;
        int ticks = shot[0x70 / 4].word + values()->field_7c;
        if (ticks <= 0)
            return all;
        return all * 20 / ticks;
    }
    }
    return -1;
}

// The same of its parameters alone, with the best ammunition a player has
// for it; how far it shoots, whether it can hit what flies, and the most
// ammunition it holds
extern "C" void __stdcall FUN_00455750(const Type_0044c910 *weapon, int *hits, int *distance,
                                       int *flying, int *most, PlayerResearch *research)
{
    int entry = research->FUN_0052bff0(weapon->field_64);
    if (entry == -1)
        entry = weapon->field_64;
    int count = weapon->field_5c;
    switch (weapon->field_78) {
    case 1:
        break;
    case 2:
        count /= 2;
        break;
    case 0:
        count = 1;
        break;
    default:
        count = 1;
        break;
    }
    ParameterValue *shot = values_of(entry);
    switch (weapon->field_68) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 17:
        *hits = (shot[0x84 / 4].word + weapon->field_74) * count;
        if (!(weapon->field_80 && weapon->field_88 == 1)) {
            int ticks = shot[0x70 / 4].word + weapon->field_7c;
            if (ticks > 0)
                *hits = *hits * 20 / ticks;
        }
        break;
    case 2:
    case 9:
        *hits = -1;
        break;
    default:
        *hits = -1;
        break;
    }
    *distance = shot[0x74 / 4].word + weapon->field_70;
    switch (weapon->field_68) {
    case 2:
    case 9:
        *flying = -1;
        break;
    default:
        *flying = weapon->field_6c >> 1 & 1;
        break;
    }
    *most = weapon->field_88;
}

// --- its shots ---------------------------------------------------------------

void Weapon::FUN_004552f0(const Position *position, const BYTE *directions)
{
    int entry = values()->field_90;
    if (entry == -1)
        return;
    if (weapon_flags & 4) {
        Class_0072fed8 *made = (Class_0072fed8 *)FUN_004601b0(sizeof(Class_0072fed8));
        Class_0072fed8 *flash = made ? made->construct() : 0;
        flash->make_from_entry(entry);
        flash->set_seen_by(FUN_00477df0());
        flash->place_at(position, directions, 1);
        flash->FUN_0045f830(mounted_on, 1);
        flash->FUN_0045ebd0();
        if (flash)
            flash->give_up();
    } else {
        GroundMark *made = (GroundMark *)FUN_0045ff50(sizeof(GroundMark));
        GroundMark *flash = made ? made->construct() : 0;
        flash->make_from_entry(entry);
        flash->set_seen_by(FUN_00477df0());
        flash->place_at(position, directions, 1);
        flash->FUN_0045ebd0();
        if (flash)
            flash->give_up();
    }
}

FoundUnit *FoundUnit::FUN_004559a0(const FoundUnit *other)
{
    start(field_0, other->field_0);
    field_4 = other->field_4;
    return this;
}

Class_0072dd6c *Class_0072dd6c::construct()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    return this;
}

Class_0072dd6c *Class_0072dd6c::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_0072dd80::vftable);
    if (elements) {
        int count = this->count;
        for (CountedObject **gone = (CountedObject **)elements; count; count--, gone++)
            let_go(*gone);
        deallocate(elements);
        elements = 0;
    }
    set_vftable(this, &ArrayRoot::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

int ListSlot::next(int *index)
{
    return next_shot(array, index, (Inline *)0);
}

void Shot::FUN_0049e670()
{
    if (flags & 4) {
        ticks_left = 1;
        field_84 = field_10c;
    }
}

// --- only in Lost Souls ---------------------------------------------------------

// Done with a target: its unit told, and it turns back
static __forceinline void done_with(Weapon *weapon, int how)
{
    weapon->unit()->FUN_00630160_s341(weapon, how);
    weapon->field_78 = 40;
    weapon->state = 6;
    weapon->ticks_to_look = look_again(weapon);
}

static __forceinline void turn_soon(Weapon *weapon)
{
    weapon->field_78 = 0;
    weapon->ticks_to_look = 10;
    weapon->state = weapon->field_d4 ? 3 : 4;
}
