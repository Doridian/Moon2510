// The weapons (Weapon, src/weapon.h): made, put on a unit, loaded,
// given a target, turned to it and fired. The paths of the shots (Weapon::find_path on)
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
#include "objectflags.h"
#include "weaponpath.h"

// The null object the weapons store in a slot they clear: 0, in .rdata
static CountedObject *const g_null_object_weapon = 0;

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
extern "C" WORD g_player_stakes[];

// What a shot meets at a point: 3 an object, held, and 4 the ground
extern "C" int __stdcall what_is_at(const Position *position, CountedObject **object,
                                    MapObject *from, int a);
// How high it is at a tile, in its layer
extern "C" int __stdcall top_at_tile(unsigned x, unsigned y, unsigned layer);

// Room for the two kinds of a shot's flash, from their pools
extern "C" void *__stdcall allocate_ground_mark(unsigned size);
extern "C" void *__stdcall allocate_held_ground_mark(unsigned size);

// Room for a shot, from their pool
extern "C" void *__stdcall allocate_shot(unsigned size);

// An entry's id as it's saved: by its name (read_entry_id reads, write_entry_id writes)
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
    return object && object->flags & FLAG_EXISTS && object->flags & FLAG_ON_MAP;
}

// The best ammunition a player has for a weapon, or -1
static inline int better_ammunition(PlayerResearch *research, const WeaponValues *weapon)
{
    return research->best_entry_of_group(weapon->ammunition_entry);
}

// The ticks until a weapon looks at its target again: fewer on a building
static __forceinline int look_again(const Weapon *weapon)
{
    return weapon->weapon_flags & 8 ? 30 : 40;
}

// Whether it has the ammunition it waits for
static __forceinline int is_loaded(const Weapon *weapon)
{
    return weapon->ammunition >= weapon->ammunition_to_wait_for || !(weapon->weapon_flags & 1);
}

// Turned back, if it was turning or firing
static __forceinline void turn_back(Weapon *weapon)
{
    if (weapon->state == 3 || weapon->state == 4 || weapon->state == 5) {
        weapon->idle_ticks = 40;
        weapon->state = 6;
        weapon->ticks_to_look = look_again(weapon);
    }
}

// Turned to its target
static __forceinline void turn_to(Weapon *weapon)
{
    if (weapon->weapon_flags & 0x60) {
        weapon->state = 4;
        weapon->idle_ticks = 0;
        weapon->ticks_to_look = 0;
    } else {
        weapon->state = 3;
        weapon->idle_ticks = 0;
        weapon->ticks_to_look = 0;
        weapon->is_turned_to_target = 1;
        weapon->can_hit = 1;
    }
}

// The frame of its mesh's third animation
static __forceinline void set_frame(Weapon *weapon, int frame)
{
    if (frame < weapon->mesh->frames(2))
        weapon->animation_frames[2] = (BYTE)frame;
}

// The next live element of an array, those no longer live let go of: as
// ListSlot::next has it out of line and the others inline
template <class Release, class Array>
static __forceinline int next_shot(Array *&list, int *index, Release * = 0)
{
    if (!list)
        return 0;
    if (*index >= list->count)
        return 0;
    ++*index;
    while (*index < list->count) {
        if (list->elements[*index]->flags & FLAG_LIVE)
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

// The same as Weapon::own_forget_target has it: as the other lists' walks are (src/lists.h)
struct Listed {
};

static __forceinline int next_shot(ShotArray *&list, int *index, Listed *)
{
    return List<ByDeleting>::next_live_at(list, *index);
}

// Its shots ended, if it's firing, as its functions have it inline: the
// elements are let go of in one form (src/lists.h) as they're walked, in
// another as the array is emptied
template <class Walk, class Release>
struct Shots {
    static __forceinline void remove(ShotArray *shots)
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
                weapon->shots->elements[i]->end_soon();
            remove(weapon->shots);
            weapon->options = 0;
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
            weapon->shots->elements[shots.index]->end_soon();
        Shots<ByDeleting, ByDeleting>::remove(weapon->shots);
        weapon->options = 0;
        set_frame(weapon, 0);
    }
}

// Its target's fields cleared
static __forceinline void no_target(Weapon *weapon)
{
    weapon->has_target_point = 0;
    weapon->is_in_range = 0;
    weapon->is_turned_to_target = 0;
    weapon->can_hit = 1;
    weapon->hits_target = 0;
}

static __forceinline void drop_target(Weapon *weapon)
{
    clear(weapon->target, g_null_object_weapon);
    clear(weapon->weapon_target, g_null_object_weapon);
    no_target(weapon);
}

// Where it fires from
static __forceinline void muzzle(Weapon *weapon, Position *position, BYTE *facing)
{
    weapon->unit()->next_position(position, facing);
    position->z += weapon->field_66;
    if (weapon->values()->firing_kind >= 3 && weapon->values()->firing_kind <= 5 || weapon->weapon_flags & 8)
        position->z += weapon->muzzle_height;
}

// The same, as its own function has it
static __forceinline void muzzle_apart(Weapon *weapon, Position *position, BYTE *facing)
{
    weapon->unit()->next_position(position, facing);
    position->z += weapon->field_66;
    if (weapon->values()->firing_kind >= 3 && weapon->values()->firing_kind <= 5)
        position->z += weapon->muzzle_height;
    else if (weapon->weapon_flags & 8)
        position->z += weapon->muzzle_height;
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
    return other && both(part->player->enemies, other->player->player_bit).bits;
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
    int entry = values_of(weapon->ammunition_entry)[0x64 / 4].word;
    if (entry == -1)
        entry = weapon->ammunition_entry;
    for (int i = 0; i < weapon->ammunition; i++) {
        Scenery *made = (Scenery *)allocate_cleared(sizeof(Scenery));
        Scenery *rocket = made ? made->construct() : 0;
        rocket->make_from_entry(entry);
        weapon->mount_object(rocket, -1);
        release(rocket);
    }
}

// How long it loads, by its unit's rank
static __forceinline void set_loading(Weapon *weapon)
{
    int ticks = weapon->values()->loading_ticks;
    weapon->loading_ticks = ticks - weapon->unit()->rank_value(3) * ticks / 100;
    weapon->shot_ticks = weapon->values()->shot_ticks;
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
    Mount::construct();
    target = 0;
    clear(weapon_position);
    clear(hit_position);
    clear(traced_unit_position);
    clear(traced_target_position);
    shots = 0;
    weapon_target = 0;
    path_target = 0;
    clear(path_end);
    clear(path_start);
    set_vftable(this, &vftable);
    burst_shot_index = 0;
    shots_to_fire = 0;
    weapon_flags = 0;
    ammunition_entry = -1;
    ticks_to_look = 0;
    idle_ticks = 0;
    target_part = 0xff;
    turning_way = 1;
    state = 0;
    path_state = PATH_NONE;
    return this;
}

Weapon *Weapon::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(path_target);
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

int Weapon::own_make_from_entry(int entry)
{
    if (!Mount::own_make_from_entry(entry))
        return 0;
    shots_before_loading = values()->burst_shots;
    switch (values()->ammunition_to_wait_for) {
    case 1:
        ammunition_to_wait_for = shots_before_loading;
        break;
    case 2:
        ammunition_to_wait_for = shots_before_loading / 2;
        break;
    case 0:
        ammunition_to_wait_for = 1;
        break;
    default:
        ammunition_to_wait_for = 1;
        break;
    }
    if (values()->firing_kind == 9 || values()->firing_kind == 2)
        weapon_flags |= 0x80;
    else
        weapon_flags &= ~0x80;
    if (values()->waits_for_ammunition)
        weapon_flags |= 1;
    else
        weapon_flags &= ~1;
    if (values()->target_kinds & 2)
        weapon_flags |= 2;
    else
        weapon_flags &= ~2;
    if (values()->target_kinds & 1)
        weapon_flags |= 0x100;
    else
        weapon_flags &= ~0x100;
    switch (values()->firing_kind) {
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
    switch (values()->firing_kind) {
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
    if (values()->muzzle_kind == 1)
        weapon_flags |= 0x10;
    else
        weapon_flags &= ~0x10;
    if (values()->muzzle_kind == 2)
        weapon_flags &= ~0x40;
    if (weapon_flags & 0x10)
        weapon_flags &= ~0x40;
    is_in_range = 0;
    is_turned_to_target = 0;
    can_hit = 1;
    loading_ticks = 0;
    shot_ticks = 0;
    hits_target = 0;
    has_target_point = 0;
    options = 0;
    had_target = 0;
    hits_target_itself = 0;
    muzzle_height = 0;
    seeks_targets = 0;
    return 1;
}

void Weapon::own_set_up(int number)
{
    Mount::own_set_up(number);
    WeaponValues *own = values();
    int entry = better_ammunition(owner_part()->player->research, own);
    if (entry != -1) {
        ammunition_entry = entry;
        ammunition = values()->most_ammunition;
    } else {
        ammunition_entry = values()->ammunition_entry;
        ammunition = 0;
        state = 1;
    }
    if (mounted_on->is_wall())
        weapon_flags |= 4;
    else
        weapon_flags &= ~4;
    if (IS_A(mounted_on, OBJECT_BUILDING)) {
        set_seeks_targets(1);
        weapon_flags |= 8;
    } else {
        weapon_flags &= ~8;
    }
    if (number == -1)
        number_on_unit = (BYTE)unit()->number_of_weapon(this);
    else
        number_on_unit = (BYTE)number;
    if (weapon_flags & 0x10 && ammunition > 0)
        show_rockets(this);
    set_loading(this);
    if (values()->options & 1) {
        highest_tilt = 0;
        lowest_tilt = -((GeometryMesh *)mesh)->barrel_angle(0);
    } else {
        highest_tilt = ((GeometryMesh *)mesh)->barrel_angle(0);
        lowest_tilt = 0;
    }
    Position spot(0, 0, 0);
    ((GeometryMesh *)mesh)->spot_light_place((ShortPlace *)&spot, 0, 0);
    muzzle_height = spot.z;
}

void Weapon::own_release_all()
{
    clear(target, g_null_object_weapon);
    clear(path_target, g_null_object_weapon);
    if (shots) {
        shots->set_size(0, -1, 1);
        if (shots)
            shots->deleting_destructor(1);
        shots = 0;
    }
    clear(weapon_target, g_null_object_weapon);
    Mount::own_release_all();
}

void Weapon::own_leave_level(Level *level)
{
    Mount::own_leave_level(level);
    if (target && ((MapObject *)target)->player_part()
        && ((MapObject *)target)->player_part()->get_level() == level)
        clear(target, g_null_object_weapon);
    if (path_target && ((MapObject *)path_target)->player_part()
        && ((MapObject *)path_target)->player_part()->get_level() == level)
        clear(path_target, g_null_object_weapon);
    if (weapon_target && ((MapObject *)weapon_target)->player_part()
        && ((MapObject *)weapon_target)->player_part()->get_level() == level)
        clear(weapon_target, g_null_object_weapon);
}

void Weapon::own_be_destroyed()
{
    Shots<Inline, Inline>::end(this);
    drop_target(this);
    Mount::own_be_destroyed();
}

// --- read and written --------------------------------------------------------

int Weapon::own_read(Stream *stream)
{
    if (!Mount::own_read(stream))
        return 0;
    read_value(stream, state);
    read_value(stream, ticks_to_look);
    read_value(stream, seeks_targets);
    read_value(stream, weapon_flags);
    read_value(stream, options);
    read_value(stream, idle_ticks);
    read_entry_id(stream, &ammunition_entry);
    read_value(stream, ammunition);
    read_value(stream, loading_ticks);
    read_value(stream, shot_ticks);
    read_value(stream, shots_before_loading);
    read_value(stream, ammunition_to_wait_for);
    read_value(stream, burst_shot_index);
    read_value(stream, number_on_unit);
    read_value(stream, shots_to_fire);
    read_value(stream, has_target_point);
    read_value(stream, turning_way);
    read_object(stream, target);
    read_value(stream, target_part);
    read_position(stream, weapon_position);
    read_position(stream, hit_position);
    read_value(stream, hits_target);
    read_value(stream, traced_heading);
    read_position(stream, traced_unit_position);
    read_position(stream, traced_target_position);
    read_value(stream, is_in_range);
    read_value(stream, is_turned_to_target);
    read_value(stream, can_hit);
    bool shots;
    read_value(stream, shots);
    if (shots) {
        ShotArray *made = (ShotArray *)allocate_cleared(sizeof(ShotArray));
        ShotArray *array = made ? made->construct() : 0;
        this->shots = array;
        array->FUN_004159c0(stream);
    }
    read_object(stream, weapon_target);
    read_value(stream, had_target);
    read_value(stream, hits_target_itself);
    read_value(stream, muzzle_height);
    read_object(stream, path_target);
    read_position(stream, path_end);
    read_position(stream, path_start);
    read_value(stream, path_facing);
    read_value(stream, path_state);
    return 1;
}

int Weapon::own_write(Stream *stream)
{
    if (!Mount::own_write(stream))
        return 0;
    write_value(stream, state);
    write_value(stream, ticks_to_look);
    write_value(stream, seeks_targets);
    write_value(stream, weapon_flags);
    write_value(stream, options);
    write_value(stream, idle_ticks);
    write_entry_id(stream, ammunition_entry);
    write_value(stream, ammunition);
    write_value(stream, loading_ticks);
    write_value(stream, shot_ticks);
    write_value(stream, shots_before_loading);
    write_value(stream, ammunition_to_wait_for);
    write_value(stream, burst_shot_index);
    write_value(stream, number_on_unit);
    write_value(stream, shots_to_fire);
    write_value(stream, has_target_point);
    write_value(stream, turning_way);
    stream->write_object(target);
    write_value(stream, target_part);
    write_position(stream, weapon_position);
    write_position(stream, hit_position);
    write_value(stream, hits_target);
    write_value(stream, traced_heading);
    write_position(stream, traced_unit_position);
    write_position(stream, traced_target_position);
    write_value(stream, is_in_range);
    write_value(stream, is_turned_to_target);
    write_value(stream, can_hit);
    write_value(stream, (bool)(shots != 0));
    if (shots)
        shots->write(stream);
    stream->write_object(weapon_target);
    write_value(stream, had_target);
    write_value(stream, hits_target_itself);
    write_value(stream, muzzle_height);
    stream->write_object(path_target);
    write_position(stream, path_end);
    write_position(stream, path_start);
    write_value(stream, path_facing);
    write_value(stream, path_state);
    return 1;
}

// --- its ammunition ----------------------------------------------------------

// Whether it can hit an object: one in the air by bit 1, else by bit 8
static __forceinline int can_hit(Weapon *weapon, MapObject *object)
{
    if (!object->is_wall() || object->is_flier_down())
        return weapon->weapon_flags & 0x100;
    return weapon->weapon_flags & 2;
}

void Weapon::load_ammunition(int entry, int count)
{
    ammunition_entry = entry;
    ammunition += count;
    if (ammunition > values()->most_ammunition)
        ammunition = values()->most_ammunition;
    if (weapon_flags & 0x10) {
        unmount_object(-1);
        show_rockets(this);
    }
    set_loading(this);
    if (state == 1) {
        MapObject *target = (MapObject *)this->target;
        if (is_there(target)) {
            Position from(0, 0, 0);
            BYTE facing;
            firing_place(&from, &facing);
            if (find_path_to_object_from(target, &from, facing) == PATH_CLEAR
                && this->target && ::can_hit(this, (MapObject *)this->target)) {
                turn_to(this);
                return;
            }
        }
        clear(this->target, g_null_object_weapon);
        if (seeks_targets == 1) {
            state = 2;
            ticks_to_look = look_again(this);
        } else {
            clear(this->target, g_null_object_weapon);
            state = 0;
        }
    }
}

void Weapon::set_ammunition(int count)
{
    ammunition = count;
    if (count < ammunition_to_wait_for) {
        unit()->tell_ammunition_short(this);
        unit()->fill_weapon(this);
    } else if (count <= values()->most_ammunition / 2) {
        unit()->tell_ammunition_low(this);
    }
    if (weapon_flags & 0x10 && ammunition < values()->most_ammunition) {
        for (int i = 0; i < values()->most_ammunition - ammunition; i++) {
            int place = 3;
            for (; place >= 0; place--)
                if (mounted_object(place))
                    break;
            if (place >= 0)
                unmount_object(place);
        }
    }
}

WORD Weapon::own_get_ammo()
{
    WORD count = Mount::own_get_ammo();
    return ammunition + count;
}

WORD Weapon::own_max_ammo()
{
    WORD count = Mount::own_max_ammo();
    return values()->most_ammunition + count;
}

// --- its target --------------------------------------------------------------

void Weapon::fire_at_object(CountedObject *object, int shots, int weapon)
{
    if (!object || values()->firing_kind == 2 || values()->firing_kind == 9
        || weapon == -2 && values()->firing_kind == 7 || object == mounted_on)
        return;
    if (!::can_hit(this, (MapObject *)object))
        return;
    if (object == target) {
        if (state == 3 || state == 4) {
            idle_ticks = 0;
            return;
        }
        if (state == 5)
            return;
    }
    set_target_object(object, shots);
}

void Weapon::fire_at_tile(int x, int y, int z, int shots, int weapon)
{
    if (values()->firing_kind == 2 || values()->firing_kind == 9 || weapon == -2
        && values()->firing_kind == 7
        || !(weapon_flags & 0x100))
        return;
    if (has_target_point && (WORD)x == high_byte(weapon_position.x) && (WORD)y == high_byte(weapon_position.y)
        && (WORD)z == weapon_position.z >> 13) {
        if (state == 3 || state == 4) {
            idle_ticks = 0;
            return;
        }
        if (state == 5)
            return;
    }
    set_target_point(x * 256 + 128, y * 256 + 128,
                     z * 0x2000 + height((WORD)x, (WORD)y, (WORD)z), shots);
}

void Weapon::clear_target()
{
    Shots<Inline, Inline>::end(this);
    drop_target(this);
}

void Weapon::clear_target_and_turn_back()
{
    Shots<ByDeleting, ByDestructor>::end(this);
    drop_target(this);
    turn_back(this);
}

void Weapon::set_target_object(CountedObject *object, int shots)
{
    end_shots_called(this);
    drop_target(this);
    hold(target, object);
    shots_to_fire = shots;
    no_target(this);
    if (target) {
        traced_unit_position.copy(mounted_on->position);
        traced_heading = 0xff;
        target_part = (BYTE)((MapObject *)target)->nearest_target_point(&traced_unit_position,
                                                                        &weapon_position);
        traced_target_position.copy(weapon_position);
        if (values()->firing_kind == 6) {
            Position from(0, 0, 0);
            BYTE facing;
            muzzle(this, &from, &facing);
            turning_way = gets_to_object(target, &weapon_position, &from);
        } else if (values()->firing_kind == 9) {
            turning_way = 2;
        } else {
            turning_way = 1;
        }
        if (is_loaded(this)) {
            turn_to(this);
        } else if (state == 3 || state == 4 || state == 5) {
            idle_ticks = 40;
            state = 6;
            ticks_to_look = look_again(this);
        } else if (state != 6 && state != 7) {
            state = 1;
        }
    } else {
        clear_target();
        turn_back(this);
    }
}

void Weapon::set_target_point(WORD x, WORD y, WORD z, int shots)
{
    end_shots_called(this);
    clear(target, g_null_object_weapon);
    clear(weapon_target, g_null_object_weapon);
    weapon_position.x = x;
    weapon_position.y = y;
    weapon_position.z = z;
    has_target_point = 1;
    shots_to_fire = shots;
    is_in_range = 0;
    is_turned_to_target = 0;
    can_hit = 1;
    hits_target = 0;
    traced_unit_position.copy(mounted_on->position);
    traced_heading = 0xff;
    if (values()->firing_kind == 6) {
        Position from(0, 0, 0);
        BYTE facing;
        muzzle(this, &from, &facing);
        turning_way = gets_to_point(by_value(weapon_position), &from);
    } else if (values()->firing_kind == 9) {
        turning_way = 2;
    } else {
        turning_way = 1;
    }
    if (is_loaded(this)) {
        turn_to(this);
    } else if (state == 3 || state == 4 || state == 5) {
        idle_ticks = 40;
        state = 6;
        ticks_to_look = look_again(this);
    } else if (state != 6 && state != 7) {
        state = 1;
    }
}

// A shot coming at it: bit 0 it knows of it, bit 1 it fires at it, if its
// kind does and the shot is near enough
BYTE Weapon::own_answer_shot(CountedObject *object)
{
    BYTE told = Mount::own_answer_shot(object);
    if (values()->firing_kind != 9 || told & 2)
        return told;
    if (!is_there(target)) {
        const Position &at = ((MapObject *)object)->position;
        Position from(unit()->position.x + place_on_parent, unit()->position.y + field_64,
                      unit()->position.z + field_66);
        if (length_of(magnitude(at.x - from.x), magnitude(at.y - from.y),
                      magnitude(at.z - from.z)) <= weapon_range() * 0x100
            && ammunition > 0) {
            set_target_object(object, -1);
            return told | 2;
        }
    }
    return told | 1;
}

void Weapon::take_target_unless_there(CountedObject *object)
{
    if (!is_there(target))
        set_target_object(object, -1);
}

void Weapon::own_forget_target(CountedObject *object, MapObject *other)
{
    if (object != target)
        return;
    if (other && is_unit(other)) {
        PlayerPart *part = other->player_part();
        if (is_enemy(owner_part(), part))
            return;
    }
    if (path_state == PATH_CLEAR)
        clear(path_target, g_null_object_weapon);
    unit()->tell_target_gone(this, 1);
    Shots<Listed, ByDeleting>::end(this);
    drop_target(this);
    turn_back(this);
}

void Weapon::set_seeks_targets(int on)
{
    if (values()->firing_kind == 2 || values()->firing_kind == 9 || values()->firing_kind == 7 || on
        == seeks_targets)
        return;
    seeks_targets = (BYTE)on;
    end_shots_called(this);
    drop_target(this);
    turn_back(this);
    if (seeks_targets == 1) {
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
    object->nearest_target_point(from, &to);
    if (weapon->values()->firing_kind >= 3 && weapon->values()->firing_kind <= 5)
        object->get_target_point(&aim);
    else
        aim.copy(to);
    return weapon->find_path(object, &to, &aim, from, weapon->heading_if_carrier_faces(facing));
}

// The same where it has the positions' functions out of line
static __forceinline BYTE way_to_called(Weapon *weapon, MapObject *object,
                                        Position *from, BYTE facing)
{
    Position to;
    Position aim;
    object->nearest_target_point(from, &to);
    if (weapon->values()->firing_kind >= 3 && weapon->values()->firing_kind <= 5)
        object->get_target_point(&aim);
    else
        aim.assign(&to);
    return weapon->find_path(object, &to, &aim, from, weapon->heading_if_carrier_faces(facing));
}

// Its range, with its unit's rank's
static __forceinline int range_of(Weapon *weapon)
{
    WeaponValues *values = weapon->values();
    return weapon->unit()->rank_value(4) + values->range;
}

// The found sorted, the first step of it
static __forceinline void sort(SortedFoundUnitArray *found)
{
    int first = 0;
    int last = found->count - 1;
    if (found->count) {
        int end = last;
        FoundUnit middle;
        middle.copy(found->elements + last / 2);
        while (first < last) {
            while (found->is_before(found->elements + first, &middle))
                first++;
            while (found->is_before(&middle, found->elements + last))
                last--;
            if (first > last)
                break;
            FoundUnit other;
            other.copy(found->elements + first);
            found->elements[first].assign(found->elements + last);
            found->elements[last].assign(&other);
            first++;
            last--;
        }
        if (last > 0)
            found->sort(0, last);
        if (first < end)
            found->sort(first, end);
    }
}

static __forceinline void empty(SortedFoundUnitArray *found)
{
    if (found->count > 0) {
        FoundUnit *gone = found->elements;
        for (int count = found->count; count; count--, gone++)
            ((ArrayElement *)gone)->deleting_destructor(0);
        found->count = 0;
    }
}

// One to fire at looked for: the first of those in its range, in their
// order, it can hit; or on a vehicle the one its unit finds
void Weapon::look_for_target()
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
        on->find_units_around_it(kinds, 1, 15, range_of(this));
        SortedFoundUnitArray *found = on->get_found_units();
        if (found->count > 0) {
            Position from(0, 0, 0);
            BYTE facing;
            muzzle(this, &from, &facing);
            sort(found);
            int count = found->count;
            int i;
            for (i = 0; i < count; i++) {
                if (values()->firing_kind == 12 && weapon_flags & 8 && is_unit(found->elements[i].unit)
                    && found->elements[i].unit->flags & FLAG_DISABLED)
                    continue;
                if (way_to_called(this, (MapObject *)found->elements[i].unit, &from, facing)
                    == PATH_CLEAR)
                    break;
            }
            if (i < count)
                set_target_object(found->elements[i].unit, -1);
            empty(found);
        }
    } else {
        CountedObject *object = on->find_nearest_enemy_of_kinds(kinds, range_of(this));
        if (object) {
            object->references++;
            if (!on->tell_enemy_found(this, object)) {
                Position from(0, 0, 0);
                BYTE facing;
                firing_place(&from, &facing);
                if (find_path_to_object_from((MapObject *)object, &from, facing) == PATH_CLEAR)
                    set_target_object(object, -1);
            }
            object->give_up();
        }
    }
}

// Its burst over: back, with its unit's script told, or on to the next
void Weapon::look_at_target_again()
{
    if (has_target_point) {
        if (!shots_to_fire) {
            has_target_point = 0;
            clear(target, g_null_object_weapon);
            unit()->tell_target_gone(this, 0);
            idle_ticks = 40;
            state = 6;
            ticks_to_look = look_again(this);
            return;
        }
        if (!is_loaded(this)) {
            has_target_point = 0;
            clear(target, g_null_object_weapon);
            unit()->tell_target_gone(this, 2);
            idle_ticks = 40;
            state = 6;
            ticks_to_look = look_again(this);
            return;
        }
        ticks_to_look = 10;
        idle_ticks = 0;
        if (is_turned_to_target)
            state = 3;
        else
            state = 4;
        return;
    }
    MapObject *target = (MapObject *)this->target;
    if (is_there(target) && is_unit(target)) {
        PlayerPart *part = target->player_part();
        if (is_enemy(owner_part(), part)
            && !(values()->firing_kind == 12 && weapon_flags & 8 && is_unit(this->target)
                 && this->target->flags & 8 << 0)
            && shots_to_fire) {
            if (is_loaded(this)) {
                ticks_to_look = 10;
                idle_ticks = 0;
                if (is_turned_to_target)
                    state = 3;
                else
                    state = 4;
                return;
            }
            if (seeks_targets == 1)
                clear(this->target, g_null_object_weapon);
            unit()->tell_target_gone(this, 2);
            idle_ticks = 40;
            state = 6;
            ticks_to_look = look_again(this);
            return;
        }
    }
    clear(this->target, g_null_object_weapon);
    unit()->tell_target_gone(this, 0);
    idle_ticks = 40;
    state = 6;
    ticks_to_look = look_again(this);
}

// --- fired -------------------------------------------------------------------

// The players that see a tile's square of the map
static inline WORD seen_by(const Position &position)
{
    return g_player_stakes[(position.y >> 10) * 64 + (position.x >> 10)];
}

// Its shots' list, empty
static __forceinline ShotArray *new_shots()
{
    return new_array((ShotArray *)0);
}

// A shot, by its unit
static __forceinline Shot *make_shot(Weapon *weapon)
{
    Shot *made = (Shot *)allocate_shot(sizeof(Shot));
    Shot *shot = made ? made->construct() : 0;
    shot->make_from_entry(weapon->ammunition_entry);
    return shot;
}

static __forceinline int distance_of(Weapon *weapon)
{
    WeaponValues *values = weapon->values();
    return weapon->unit()->rank_value(5) + values->added_distance;
}

static __forceinline int harm_of(Weapon *weapon, Shot *shot)
{
    int harm = shot->values()->damage_by_rank;
    WeaponValues *values = weapon->values();
    return weapon->unit()->rank_value(2) * harm / 100 + values->added_damage;
}

static __forceinline void shoot(Weapon *weapon, Shot *shot, int number)
{
    MapObject *unit = weapon->mounted_on;
    int distance = distance_of(weapon);
    int harm = harm_of(weapon, shot);
    shot->set_shooter(harm, distance, unit, weapon->number_on_unit, (BYTE)number);
}

// src/counted.h's, inline however long the function is
static __forceinline void release_shot(CountedObject *object)
{
    if (object && --object->references == 0) {
        if (object->flags & FLAG_LIVE)
            object->release_held();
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

static __forceinline void add_shot(ShotArray *shots, Shot *shot)
{
    int index = shots->count;
    shots->set_size(index + 1, -1, 1);
    hold_shot(((CountedObject **)shots->elements)[index], shot);
}

// The players that see it and an object, once it's a unit
static __forceinline WORD seen_with(Weapon *weapon, CountedObject *object)
{
    WORD players = (WORD)((MapObject *)object)->players_seeing();
    return players |= (WORD)weapon->players_seeing();
}

// The same, asked in the other order
static __forceinline WORD seen_with_it(Weapon *weapon, CountedObject *object)
{
    WORD players = (WORD)weapon->players_seeing();
    return players |= (WORD)((MapObject *)object)->players_seeing();
}

static __forceinline int is_hostile(Weapon *weapon, CountedObject *object)
{
    return is_unit(object)
        && is_enemy(weapon->owner_part(), ((MapObject *)object)->player_part());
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
    if (weapon->hits_target_itself) {
        if (weapon->weapon_target && is_unit(weapon->weapon_target)) {
            Shot *shot = weapon->shots->elements[i];
            shot->set_seen_by((WORD)weapon->players_seeing()
                              | (WORD)((MapObject *)weapon->weapon_target)->players_seeing());
        } else {
            Shot *shot = weapon->shots->elements[i];
            shot->set_seen_by((WORD)weapon->players_seeing());
        }
        weapon->shots->elements[i]->aim_at_part(weapon->weapon_target, &weapon->hit_position,
            weapon->target_part, shielded);
    } else if (weapon->had_target && is_there(weapon->weapon_target)) {
        if (is_unit(weapon->weapon_target)) {
            Shot *shot = weapon->shots->elements[i];
            WORD players = (WORD)((MapObject *)weapon->weapon_target)->players_seeing();
            shot->set_seen_by(players | (WORD)weapon->players_seeing());
        } else {
            Shot *shot = weapon->shots->elements[i];
            shot->set_seen_by((WORD)weapon->players_seeing());
        }
        Position aim(0, 0, 0);
        BYTE part = (BYTE)((MapObject *)weapon->weapon_target)->nearest_target_point(from, &aim);
        weapon->shots->elements[i]->aim_at_part(weapon->weapon_target, &weapon->hit_position, part,
            shielded);
    } else {
        WORD seen = seen_by(weapon->hit_position);
        Shot *shot = weapon->shots->elements[i];
        shot->set_seen_by((WORD)weapon->players_seeing() | seen);
        weapon->shots->elements[i]->aim_at_position(&weapon->hit_position);
    }
}

// The same for one the weapon carries along
static __forceinline void send_carried_shot(Weapon *weapon, CountedObject *object, Shot *shot)
{
    if (weapon->hits_target && is_there(weapon->target)) {
        if (is_unit(weapon->target))
            shot->set_seen_by(seen_with(weapon, weapon->target));
        else
            shot->set_seen_by((WORD)weapon->players_seeing());
        shot->aim_at_object(weapon->target, weapon->target_part);
    } else if (is_there(object)) {
        if (is_unit(object))
            shot->set_seen_by(seen_with_it(weapon, object));
        else
            shot->set_seen_by((WORD)weapon->players_seeing());
        shot->aim_at_object(object, 0);
    } else {
        WORD seen = seen_by(weapon->hit_position);
        shot->set_seen_by((WORD)weapon->players_seeing() | seen);
        shot->aim_at_position(&weapon->hit_position);
    }
}

// Shots that follow the target: all made, then sent from one muzzle after the other
static __forceinline int fire_after_target(Weapon *weapon, int *ticks, Position &position,
                                           WeaponAngles &angles)
{
    if (!weapon->target)
        return 2;
    weapon->muzzle_position(0, &position, &angles, 1);
    WORD players = seen_with(weapon, weapon->target);
    for (int number = 0; number < weapon->ammunition_to_wait_for; number++) {
        Shot *shot = make_shot(weapon);
        shot->set_seen_by(players);
        shoot(weapon, shot, number);
        *ticks = shot->values()->burst_ticks;
        if (!weapon->shots) {
            ShotArray *made = (ShotArray *)allocate_cleared(sizeof(ShotArray));
            weapon->shots = made ? made->construct() : 0;
        }
        add_shot(weapon->shots, shot);
        release_shot(shot);
    }
    hold_shot(weapon->weapon_target, weapon->target);
    weapon->had_target = 1;
    weapon->hits_target_itself = 1;
    int i = -1;
    while (next_shot(weapon->shots, &i, (ByDeleting *)0)) {
        Position at(0, 0, 0);
        if (weapon->burst_shot_index)
            weapon->muzzle_position(weapon->burst_shot_index, &at, &angles, 1);
        else
            at.copy(position);
        weapon->shots->elements[i]->place_at(&at, (const BYTE *)&angles, 1);
        weapon->show_flash(&at, (const BYTE *)&angles);
        weapon->shots->elements[i]->aim_at_object(weapon->weapon_target, weapon->target_part);
        weapon->burst_shot_index = (weapon->burst_shot_index + 1) % weapon->shots_before_loading;
    }
    return 0;
}

// Shots that go straight: only if nothing of one's own is in the way
static __forceinline int fire_straight(Weapon *weapon, const Position *from, int *ticks,
                                       Position &position, WeaponAngles &angles)
{
    BYTE facing;
    muzzle(weapon, &position, &facing);
    if (!weapon->hits_target) {
        int distance;
        if (weapon->values()->firing_kind == 3 && weapon->target) {
            Position middle(0, 0, 0);
            ((MapObject *)weapon->target)->get_target_point(&middle);
            weapon->trace_shot(&position, &middle, weapon->target, &weapon->hit_position,
                &weapon->weapon_target, &distance, 0);
            if (weapon->weapon_target == weapon->target)
                weapon->hit_position.copy(weapon->weapon_position);
        } else {
            weapon->trace_shot(&position, &weapon->weapon_position, weapon->target,
                &weapon->hit_position, &weapon->weapon_target, &distance, 0);
        }
        int hit = weapon->weapon_target && weapon->weapon_target == weapon->target;
        weapon->hits_target = hit;
        weapon->had_target = weapon->weapon_target != 0;
        weapon->hits_target_itself = hit;
        int range = weapon->weapon_range();
        if (distance > range) {
            shorten(weapon->hit_position, position, range, distance);
            weapon->had_target = 0;
            weapon->hits_target_itself = 0;
            weapon->hits_target = 0;
        }
    }
    if (weapon->target) {
        if (!weapon->hits_target_itself && (!weapon->weapon_target
            || !is_hostile(weapon, weapon->weapon_target)))
            return 2;
    } else if (weapon->weapon_target && !is_hostile(weapon, weapon->weapon_target)) {
        return 2;
    }
    for (int number = 0; number < weapon->ammunition_to_wait_for; number++) {
        Shot *shot = make_shot(weapon);
        shoot(weapon, shot, number);
        *ticks = shot->values()->burst_ticks;
        if (!weapon->shots)
            weapon->shots = new_shots();
        add_shot(weapon->shots, shot);
        release_shot(shot);
    }
    int shielded = 0;
    if (weapon->had_target && weapon->weapon_target && is_unit(weapon->weapon_target)
        && ((MapObject *)weapon->weapon_target)->GetShield() > 0)
        shielded = 1;
    int i = -1;
    while (next_shot(weapon->shots, &i, (ByDestructor *)0)) {
        Position at(0, 0, 0);
        weapon->muzzle_position(weapon->burst_shot_index, &at, &angles, 1);
        weapon->shots->elements[i]->place_at(&at, (const BYTE *)&angles, 1);
        weapon->show_flash(&at, (const BYTE *)&angles);
        send_shot(weapon, from, shielded, i);
        weapon->burst_shot_index = (weapon->burst_shot_index + 1) % weapon->shots_before_loading;
    }
    return 0;
}

// Shots that stay with the weapon as they go
static __forceinline int fire_beam(Weapon *weapon, Position &position, WeaponAngles &angles)
{
    BYTE facing;
    muzzle(weapon, &position, &facing);
    CountedObject *object = 0;      // what the shot meets, held
    if (!weapon->hits_target) {
        int distance;
        if (weapon->target) {
            Position middle(0, 0, 0);
            ((MapObject *)weapon->target)->get_target_point(&middle);
            weapon->trace_shot(&position, &middle, weapon->target, &weapon->hit_position, &object,
                &distance, 0);
            if (object == weapon->target)
                weapon->hit_position.copy(weapon->weapon_position);
        } else {
            weapon->trace_shot(&position, &weapon->weapon_position, 0, &weapon->hit_position,
                &object, &distance, 0);
        }
        weapon->hits_target = object == weapon->target;
        int range = weapon->weapon_range();
        if (distance > range) {
            weapon->hits_target = 0;
            shorten(weapon->hit_position, position, range, distance);
        }
    }
    if (weapon->target) {
        if (!weapon->hits_target && (!object || !is_hostile(weapon, object))) {
            let_go(object);
            return 2;
        }
    } else if (object && !is_hostile(weapon, object)) {
        let_go(object);
        return 2;
    }
    ShotArray *shots = 0;
    for (int number = 0; number < weapon->ammunition_to_wait_for; number++) {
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
        weapon->muzzle_position(weapon->burst_shot_index, &at, &angles, 1);
        Shot *shot = shots->elements[i];
        if (shot)
            shot->references++;
        shot->set_place(&at, (const BYTE *)&angles);
        weapon->show_flash(&at, (const BYTE *)&angles);
        send_carried_shot(weapon, object, shot);
        weapon->burst_shot_index = (weapon->burst_shot_index + 1) % weapon->shots_before_loading;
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
    WeaponAngles angles;
    angles.heading = 0;
    angles.barrel_angle = 0;
    angles.field_2 = 0;
    switch (values()->firing_kind) {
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
            if (mounted_object(place))
                break;
        if (place >= 0)
            unmount_object(place);
    }
    WORD players;
    if (has_target_point) {
        WORD seen = seen_by(weapon_position);
        players = (WORD)players_seeing() | seen;
    } else if (target && is_unit(target)) {
        players = seen_with(this, target);
    } else {
        players = (WORD)players_seeing();
    }
    for (int number = 0; number < ammunition_to_wait_for; number++) {
        Shot *shot = make_shot(this);
        shot->set_seen_by(players);
        shoot(this, shot, number);
        Position at(0, 0, 0);
        muzzle_position(burst_shot_index, &at, &angles, 1);
        if (values()->muzzle_kind == 2)
            angles.barrel_angle = (signed char)values()->open_barrel_angle;
        shot->place_at(&at, (const BYTE *)&angles, 1);
        show_flash(&at, (const BYTE *)&angles);
        if (has_target_point)
            shot->aim_at_position(&weapon_position);
        else
            shot->aim_at_object(target, target_part);
        burst_shot_index = (burst_shot_index + 1) % shots_before_loading;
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
    if (weapon->values()->firing_kind == 11 || weapon->values()->firing_kind == 8
        || weapon->values()->firing_kind == 17) {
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
    weapon->idle_ticks = 40;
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
    int ticks = weapon->values()->loading_ticks;
    return ticks - weapon->unit()->rank_value(3) * ticks / 100;
}

// The target given up: it couldn't be fired at for too long
static __forceinline void give_up_target(Weapon *weapon)
{
    weapon->unit()->tell_target_gone(weapon, 1);
    weapon->has_target_point = 0;
    clear(weapon->target, g_null_object_weapon);
    weapon->state = 7;
    weapon->ticks_to_look = look_again(weapon);
}

// Whether it has to turn again first: what carries it, or the target, has moved too
// far since it was turned. Moved a little, only the distance is measured again
static __forceinline int has_to_turn(Weapon *weapon, const Position &from, BYTE heading)
{
    if (weapon->has_target_point) {
        if (heading == weapon->traced_heading && is_near(from, weapon->traced_unit_position)) {
            if (differ(from, weapon->traced_unit_position))
                weapon->can_hit = 1;
        } else {
            weapon->traced_heading = heading;
            weapon->traced_unit_position.copy(from);
            if (weapon->weapon_flags & 0x60) {
                weapon->is_turned_to_target = 0;
                weapon->state = 4;
                weapon->ticks_to_look = 10;
                return 1;
            }
            weapon->hits_target = 0;
            weapon->can_hit = 1;
        }
    } else {
        weapon->target_part = (BYTE)((MapObject *)weapon->target)->nearest_target_point(&from,
            &weapon->weapon_position);
        if (weapon->values()->firing_kind == 9) {
            if (!is_near_enough(heading, weapon->traced_heading, from, weapon->traced_unit_position)) {
                weapon->traced_heading = heading;
                weapon->traced_unit_position.copy(from);
                weapon->traced_target_position.copy(weapon->weapon_position);
                weapon->is_turned_to_target = 0;
                weapon->state = 4;
                weapon->ticks_to_look = 10;
                return 1;
            }
            if (differ(from, weapon->traced_unit_position)
                || differ(weapon->weapon_position, weapon->traced_target_position))
                weapon->can_hit = 1;
        } else if (heading == weapon->traced_heading && is_near(from, weapon->traced_unit_position)
                   && is_near(weapon->weapon_position, weapon->traced_target_position)) {
            if (differ(from, weapon->traced_unit_position)
                || differ(weapon->weapon_position, weapon->traced_target_position))
                weapon->can_hit = 1;
        } else {
            weapon->traced_heading = heading;
            weapon->traced_unit_position.copy(from);
            weapon->traced_target_position.copy(weapon->weapon_position);
            if (weapon->weapon_flags & 0x60) {
                weapon->is_turned_to_target = 0;
                weapon->state = 4;
                weapon->ticks_to_look = 10;
                return 1;
            }
            weapon->hits_target = 0;
            weapon->can_hit = 1;
        }
    }
    return 0;
}

// Its shots sent off, and what comes of them: the target let go if there's one's own in
// the way, the loading, the unit told when the ammunition is low or out
static __forceinline void shoot_at_target(Weapon *weapon, const Position &from)
{
    weapon->idle_ticks = 0;
    BYTE fired = weapon->fire(&from, &weapon->idle_ticks);
    if (fired == 2) {
        if (weapon->path_state == PATH_CLEAR)
            clear(weapon->path_target, g_null_object_weapon);
        weapon->unit()->tell_target_gone(weapon, 1);
        weapon->shots_to_fire = 0;
        clear(weapon->target, g_null_object_weapon);
        weapon->unit()->tell_target_gone(weapon, 0);
        stop(weapon);
        return;
    }
    if (weapon->shots_to_fire != -1)
        weapon->shots_to_fire--;
    weapon->ammunition -= weapon->ammunition_to_wait_for;
    weapon->loading_ticks = loading(weapon);
    if (weapon->mesh->frames(2) > 1 && !(weapon->weapon_flags & 0x10)) {
        weapon->options = 1;
        if (!fired)
            weapon->options = 3;
    } else {
        weapon->options = 0;
    }
    weapon->make_sounds_once(1);
    if (weapon->weapon_flags & 1) {
        if (weapon->ammunition < weapon->ammunition_to_wait_for) {
            weapon->unit()->tell_ammunition_short(weapon);
            weapon->unit()->fill_weapon(weapon);
        } else {
            int half = weapon->values()->most_ammunition / 2;
            if (weapon->ammunition <= half && weapon->ammunition > half - weapon->ammunition_to_wait_for)
                weapon->unit()->tell_ammunition_low(weapon);
        }
    }
    if (!fired) {
        weapon->traced_unit_position.copy(from);
        if (weapon->had_target)
            weapon->traced_target_position.copy(weapon->weapon_position);
        else
            weapon->traced_target_position.copy(weapon->hit_position);
        weapon->state = 5;
        return;
    }
    weapon->look_at_target_again();
}

// With a target it points at: fired once it is loaded and near enough, let go when the
// target is lost or it has waited too long; turned again when either has moved
static __forceinline void fire_when_ready(Weapon *weapon)
{
    weapon->idle_ticks++;
    if (weapon->ticks_to_look-- > 0)
        return;
    weapon->ticks_to_look = 10;
    if (weapon->idle_ticks > (weapon->seeks_targets == 1 ? 100 : 200)
                       + higher(weapon->values()->loading_ticks, weapon->values()->shot_ticks)) {
        give_up_target(weapon);
        return;
    }
    if (!weapon->has_target_point && is_lost(weapon)) {
        weapon->unit()->tell_target_gone(weapon, 0);
        clear(weapon->target, g_null_object_weapon);
        stop(weapon);
        return;
    }
    Position from(0, 0, 0);
    from.copy(weapon->mounted_on->position);
    BYTE heading = weapon->heading_of_mounted_on();
    if (has_to_turn(weapon, from, heading))
        return;
    if (weapon->can_hit) {
        if (weapon->weapon_position.layer() == from.layer()
            && distance_to(weapon, weapon->weapon_position, from) <= weapon->weapon_range() + 0x80)
            weapon->is_in_range = 1;
        else
            weapon->is_in_range = 0;
        weapon->can_hit = 0;
    }
    if (weapon->is_in_range && weapon->is_turned_to_target && weapon->loading_ticks <= 0
        && weapon->ammunition >= weapon->ammunition_to_wait_for)
        shoot_at_target(weapon, from);
}

// While it turns to its target; once it points there it can fire
static __forceinline void turn_to_target(Weapon *weapon)
{
    weapon->idle_ticks++;
    if (weapon->ticks_to_look-- <= 0) {
        weapon->ticks_to_look = 10;
        if (weapon->idle_ticks > (weapon->seeks_targets == 1 ? 100 : 200)) {
            give_up_target(weapon);
            return;
        }
        if (!weapon->has_target_point) {
            if (is_lost(weapon)) {
                weapon->unit()->tell_target_gone(weapon, 0);
                clear(weapon->target, g_null_object_weapon);
                stop(weapon);
                return;
            }
            weapon->traced_unit_position.copy(weapon->mounted_on->position);
            weapon->traced_heading = weapon->heading_of_mounted_on();
            weapon->target_part = (BYTE)((MapObject *)weapon->target)->nearest_target_point(&weapon->traced_unit_position,
                &weapon->weapon_position);
            weapon->traced_target_position.copy(weapon->weapon_position);
        }
    }
    if (!weapon->is_turned_to_target)
        weapon->hits_target = 0;
    weapon->is_turned_to_target = weapon->aim_at(&weapon->weapon_position);
    if (weapon->is_turned_to_target) {
        weapon->is_in_range = 0;
        weapon->ticks_to_look = 0;
        weapon->state = 3;
        weapon->can_hit = 1;
        return;
    }
}

// While its shots go on: they turn as it does, and end when it can no longer reach or
// aim at the place
static __forceinline void keep_shots_going(Weapon *weapon)
{
    if (weapon->idle_ticks-- == 0) {
        Shots<Inline, Inline>::remove(weapon->shots);
        weapon->options = 0;
        set_frame(weapon, 0);
        weapon->loading_ticks = loading(weapon);
        weapon->look_at_target_again();
        return;
    }
    int moved = 0;
    int touched = 0;
    Position from(Position::unset);
    from.copy(weapon->mounted_on->position);
    BYTE heading = weapon->heading_of_mounted_on();
    if (heading != weapon->traced_heading) {
        weapon->traced_heading = heading;
        weapon->is_turned_to_target = 0;
    }
    if (differ(from, weapon->traced_unit_position)) {
        weapon->traced_unit_position.copy(from);
        weapon->is_in_range = 0;
        weapon->is_turned_to_target = 0;
        weapon->hits_target = 0;
        moved = 1;
    }
    if (!weapon->has_target_point && weapon->had_target && weapon->weapon_target) {
        if (weapon->weapon_target->flags & FLAG_EXISTS && weapon->weapon_target->flags & FLAG_ON_MAP) {
            ((MapObject *)weapon->weapon_target)->get_position(weapon->target_part,
                &weapon->weapon_position);
            if (differ(weapon->weapon_position, weapon->traced_target_position)) {
                weapon->traced_target_position.copy(weapon->weapon_position);
                weapon->is_in_range = 0;
                weapon->is_turned_to_target = 0;
                weapon->hits_target = 0;
                moved = 1;
                touched = 1;
            }
        } else {
            weapon->is_in_range = 1;
            weapon->is_turned_to_target = 1;
            weapon->hits_target = 0;
            touched = 1;
            weapon->hits_target_itself = 0;
        }
    }
    if (!weapon->is_in_range)
        weapon->is_in_range = distance_to(weapon, weapon->weapon_position, from)
                           <= weapon->weapon_range() + 0x80;
    if (touched && weapon->had_target && !weapon->hits_target_itself)
        weapon->is_in_range = 0;
    if (!weapon->is_turned_to_target)
        weapon->is_turned_to_target = weapon->aim_at(&weapon->weapon_position);
    if (weapon->is_in_range && weapon->is_turned_to_target) {
        int first = -1;
        if (moved && next_shot(weapon->shots, &first, (Inline *)0)) {
            Position position(0, 0, 0);
            WeaponAngles angles;
            angles.heading = angles.barrel_angle = angles.field_2 = 0;
            int spot = (weapon->burst_shot_index
                        + weapon->ammunition_to_wait_for) % weapon->shots_before_loading;
            int i = -1;
            while (next_shot(weapon->shots, &i, (Inline *)0)) {
                weapon->muzzle_position(spot, &position, &angles, 1);
                weapon->shots->elements[i]->move_to(&position, (BYTE *)&angles);
                if (weapon->had_target)
                    weapon->shots->elements[i]->aim_again();
                spot = (spot + 1) % weapon->shots_before_loading;
            }
        }
        return;
    }
    int i = -1;
    while (next_shot(weapon->shots, &i, (Inline *)0))
        weapon->shots->elements[i]->end_soon();
    Shots<Inline, Inline>::remove(weapon->shots);
    weapon->options = 0;
    set_frame(weapon, 0);
    weapon->loading_ticks = loading(weapon) - weapon->idle_ticks;
    if (weapon->loading_ticks < 0)
        weapon->loading_ticks = 0;
    weapon->look_at_target_again();
}

int Weapon::own_tick(int bits)
{
    if (!Mount::own_tick(bits))
        return 0;
    if (loading_ticks > 0)
        loading_ticks--;
    if (!(weapon_flags & 1) && ammunition < values()->most_ammunition) {
        if (shot_ticks > 0) {
            shot_ticks--;
        } else {
            ammunition++;
            if (weapon_flags & 0x10) {
                int entry = values_of(ammunition_entry)[0x64 / 4].word;
                if (entry == -1)
                    entry = ammunition_entry;
                Scenery *made = (Scenery *)allocate_cleared(sizeof(Scenery));
                Scenery *rocket = made ? made->construct() : 0;
                rocket->make_from_entry(entry);
                mount_object(rocket, -1);
                release(rocket);
            }
            shot_ticks = values()->shot_ticks;
        }
    }
    if (options) {
        int frame = animation_frames[2];
        if (frame < mesh->frames(2) - 1) {
            set_frame(this, frame + 1);
        } else {
            set_frame(this, 0);
            if (!(options & 2))
                options = 0;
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
        if (idle_ticks-- <= 0)
            state = 7;
        else if (idle_ticks > 20)
            aim_at(&weapon_position);
        if (seeks_targets == 1 && is_loaded(this))
            look_for_target();
        break;
    case 7:
        if (is_at_rest()) {
            if (seeks_targets == 1) {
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
        if (seeks_targets == 1 && is_loaded(this))
            look_for_target();
        break;
    case 2:
        look_for_target();
        break;
    }
    return 1;
}

// --- where it is, and where it points ----------------------------------------

void Weapon::firing_place(Position *position, BYTE *facing)
{
    muzzle_apart(this, position, facing);
}

// The distance between two angles
static __forceinline BYTE apart(signed char angle)
{
    int off = angle;
    return (BYTE)(off < 0 ? -off : off);
}

int Weapon::tick_turn(char from, char to)
{
    signed char off;
    if (turns_all_round) {
        off = from - to;
        if (apart(off) <= turn_speed) {
            heading += to - from;
            return 1;
        }
        if (off > 0)
            heading -= turn_speed;
        else
            heading += turn_speed;
        return 0;
    }
    off = from - to;
    if (apart(off) <= turn_speed) {
        BYTE angle = heading + (to - from);
        signed char turned = angle - middle_heading;
        if (apart(turned) <= turn_range)
            heading = angle;
        else if (turned > 0)
            heading = turn_range + middle_heading;
        else
            heading = middle_heading - turn_range;
        return 1;
    }
    BYTE angle = heading;
    signed char turned = angle - middle_heading;
    signed char wanted = turned - from + to;
    if (turned >= 0) {
        if (wanted < 0)
            angle -= turn_speed;
        else if (off > 0)
            angle -= turn_speed;
        else
            angle += turn_speed;
    } else {
        if (wanted < 0 && off > 0)
            angle -= turn_speed;
        else
            angle += turn_speed;
    }
    signed char past = angle - middle_heading;
    if (apart(past) <= turn_range) {
        heading = angle;
        return 0;
    }
    if (past > 0)
        heading = turn_range + middle_heading;
    else
        heading = middle_heading - turn_range;
    signed char left = to - heading_of_mounted_on();
    left -= middle_heading;
    return apart(left) - turn_range <= (int)((unsigned)(values()->turn_tolerance * 6) / 5);
}

int Weapon::own_is_at_rest()
{
    int done = 0;
    if (weapon_flags & 0x40) {
        if (apart((signed char)tilt) < barrel_speed) {
            tilt = 0;
            if ((signed char)highest_tilt < 0)
                tilt = highest_tilt;
            else if ((signed char)lowest_tilt > 0)
                tilt = lowest_tilt;
            done = 1;
        } else if ((signed char)tilt < 0) {
            tilt += barrel_speed;
            if ((signed char)tilt > (signed char)highest_tilt) {
                tilt = highest_tilt;
                done = 1;
            }
        } else {
            tilt -= barrel_speed;
            if ((signed char)tilt < (signed char)lowest_tilt) {
                tilt = lowest_tilt;
                done = 1;
            }
        }
    } else if (weapon_flags & 0x10 && animation_frames[2] > 0) {
        set_frame(this, animation_frames[2] - 1);
        done = 0;
    } else {
        done = 1;
    }
    if ((!(weapon_flags & 0x20) || Mount::is_at_rest()) && done)
        return 1;
    return 0;
}

// Where its muzzle is (a spot light of its mesh, by number), and its angles:
// turned is whether the barrel's place turns with it
void Weapon::muzzle_position(int spot, Position *position, WeaponAngles *angles,
                             int turned)
{
    Position place(0, 0, 0);
    BYTE facing = mounted_on->heading;
    int x = 0, y = 0;
    if (turned) {
        BYTE heading = heading_on_carrier();
        ((GeometryMesh *)mesh)->spot_light_place((ShortPlace *)&place, spot, tilt);
        turn(heading, place, &x, &y);
    }
    place.x = x + place_on_parent;
    place.y = y + field_64;
    place.z += field_66;
    turn(facing, place, &x, &y);
    position->copy(mounted_on->position);
    position->x += x;
    position->y += y;
    position->z += place.z;
    angles->heading = heading_of_mounted_on();
    angles->heading += heading;
    angles->barrel_angle = tilt;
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
    WeaponAngles angles;
    angles.heading = 0;
    angles.barrel_angle = 0;
    angles.field_2 = 0;
    Position at(0, 0, 0);
    if (weapon_flags & 0x40) {
        muzzle_position(0, &at, &angles, 0);
        signed char most = highest_tilt;
        signed char least = lowest_tilt;
        int x = magnitude(at.x - to->x);
        int y = magnitude(at.y - to->y);
        signed char angle = slope((to->z & 0x1fff) - (at.z & 0x1fff),
                                  x < y ? x / 2 + y : y / 2 + x);
        switch (values()->firing_kind) {
        case 1:
        case 3:
        case 4:
        case 5:
        case 12:
        case 13:
            if (apart(angles.barrel_angle - angle) <= barrel_speed) {
                up = 1;
                if (angle > most)
                    angle = most;
                else if (angle < least)
                    angle = least;
                angles.barrel_angle = angle;
            } else if (angles.barrel_angle < angle) {
                angles.barrel_angle += barrel_speed;
                if (angles.barrel_angle > most) {
                    angles.barrel_angle = most;
                    if (apart(most - angle) <= (int)((unsigned)(values()->barrel_tolerance * 6) / 5))
                        up = 1;
                }
            } else {
                angles.barrel_angle -= barrel_speed;
                if (angles.barrel_angle < least) {
                    angles.barrel_angle = least;
                    if (apart(least - angle) <= (int)((unsigned)(values()->barrel_tolerance * 6) / 5))
                        up = 1;
                }
            }
            break;
        case 6:
        case 9:
            if (turning_way == 1) {
                if (angle > most)
                    angle = most;
                else if (angle < least)
                    angle = least;
            } else if (weapon_flags & 4) {
                angle = least;
            } else {
                angle = most;
            }
            if (apart(angles.barrel_angle - angle) < barrel_speed) {
                if (angle > most)
                    angle = most;
                else if (angle < least)
                    angle = least;
                angles.barrel_angle = angle;
                up = 1;
            } else if (angles.barrel_angle < angle) {
                angles.barrel_angle += barrel_speed;
                if (angles.barrel_angle > most) {
                    angles.barrel_angle = most;
                    up = 1;
                }
            } else {
                angles.barrel_angle -= barrel_speed;
                if (angles.barrel_angle < least) {
                    angles.barrel_angle = least;
                    up = 1;
                }
            }
            break;
        }
        tilt = angles.barrel_angle;
    } else if (weapon_flags & 0x10) {
        muzzle_position(0, &at, &angles, 0);
        int frames = mesh->frames(2);
        if (!frames)
            frames = 1;
        if (animation_frames[2] < frames - 1) {
            set_frame(this, animation_frames[2] + 1);
            up = 0;
        } else {
            tilt = (BYTE)values()->open_barrel_angle;
            up = 1;
        }
    } else {
        muzzle_position(0, &at, &angles, 0);
        up = 1;
    }
    int turned = 1;
    if (weapon_flags & 0x20)
        turned = tick_turn(angles.heading,
                           (char)angle_to(at.x, at.y, to->x, to->y));
    return up & turned;
}

// Whichever way it is, turned to an eighth
int Weapon::way_to_object(CountedObject *object)
{
    Position from(0, 0, 0);
    Position to(0, 0, 0);
    from.copy(mounted_on->position);
    ((MapObject *)object)->nearest_target_point(&from, &to);
    return eighth((BYTE)(angle_to(from.x, from.y, to.x, to.y) - middle_heading));
}

int Weapon::way_to_point(Position position)
{
    Position from(0, 0, 0);
    from.copy(mounted_on->position);
    return eighth((BYTE)(angle_to(from.x, from.y, position.x, position.y)
                         - middle_heading));
}

// --- whether it can hit ------------------------------------------------------

BYTE Weapon::find_path_to_object(CountedObject *object)
{
    Position from(0, 0, 0);
    BYTE facing;
    muzzle(this, &from, &facing);
    return way_to(this, (MapObject *)object, &from, facing);
}

BYTE Weapon::find_path_to_object_from(MapObject *object, Position *from, BYTE facing)
{
    return way_to(this, object, from, facing);
}

// The way of a shot from a point to another, a tile's quarter at a time: the
// object it meets first (held in *object), or the target it's aimed at, and
// where
void Weapon::trace_shot(const Position *from, const Position *to,
                        CountedObject *target, Position *hit,
                        CountedObject **object, int *distance, int over_ground)
{
    Position at(0, 0, 0);
    clear(*object, g_null_object_weapon);
    int z;
    if (values()->firing_kind >= 3 && values()->firing_kind <= 5)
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
        switch (what_is_at(&at, object, mounted_on, 0)) {
        case 3:
            if (*object == mounted_on)
                break;
            hit->x = last_x >> 8;
            hit->y = last_y >> 8;
            hit->z = last_z >> 8;
            if (!*object && over_ground) {
                int height = top_at_tile(at.tile_x(), at.tile_y(), at.layer());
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
int Weapon::line_gets_there(const Position *from, CountedObject *object,
                            const Position *to)
{
    CountedObject *met = 0;
    Position hit(0, 0, 0);
    int distance;
    trace_shot(from, to, object, &hit, &met, &distance, 0);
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

int Weapon::gets_to_object(CountedObject *object, const Position *to,
                                  const Position *from)
{
    switch (values()->firing_kind) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 12:
    case 13:
        return line_gets_there(from, object, to) != 0;
    case 10:
        return arc_gets_there(from, object, to) != 0;
    case 6:
        return shot_gets_there(from, values()->options & 1 ? 0 : (signed char)highest_tilt, object, to);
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

int Weapon::gets_to_point(PositionArgument to, const Position *from)
{
    switch (values()->firing_kind) {
    case 1:
    case 3:
    case 4:
    case 5:
    case 12:
    case 13:
        return line_gets_there(from, 0, to.position()) != 0;
    case 10:
        return arc_gets_there(from, 0, to.position()) != 0;
    case 6:
        return shot_gets_there(from, values()->options & 1 ? 0 : (signed char)highest_tilt, 0, to.position());
    case 9:
        return 1;
    case 7:
    case 14:
        if ((to.z & 0xe000) == 0x2000 || (from->z & 0xe000) == 0x2000)
            return 0;
        break;
    case 17:
        break;
    }
    return 1;
}

// --- what it is --------------------------------------------------------------

int Weapon::fires_as_kind_2()
{
    return values()->firing_kind == 2;
}

int Weapon::weapon_range()
{
    // The shot's values are looked up before the unit is asked
    const WeaponValues *own = values();
    if (own->firing_kind == 8 || own->firing_kind == 17) {
        const ParameterValue *shot = values_of(ammunition_entry);
        int most = unit()->rank_value(5) + shot[0x74 / 4].word + own->added_distance;
        return (unsigned)(most * 0x300) / 4;
    }
    const ParameterValue *shot = values_of(ammunition_entry);
    int most = unit()->rank_value(5) + shot[0x74 / 4].word + own->added_distance;
    return most * 0x100;
}

int Weapon::range_with_rank()
{
    return values()->range + unit()->rank_value(4);
}

int Weapon::firing_kind()
{
    switch (values()->firing_kind) {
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
        if (ammunition_entry != -1)
            return values_of(ammunition_entry)[0x58 / 4].word == 1 ? 5 : 6;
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
int Weapon::harm_in_20_ticks()
{
    if (ammunition_entry == -1)
        return -1;
    ParameterValue *shot = values_of(ammunition_entry);
    WeaponValues *own = values();
    switch (own->firing_kind) {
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
        int all = (unit()->rank_value(2) * hit / 100 + own->added_damage + hit) * ammunition_to_wait_for;
        if (weapon_flags & 1 && values()->most_ammunition == 1)
            return all;
        int ticks = shot[0x70 / 4].word + values()->loading_ticks;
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
extern "C" void __stdcall weapon_values_with_best(const WeaponValues *weapon, int *hits, int *distance,
                                                  int *flying, int *most, PlayerResearch *research)
{
    int entry = research->best_entry_of_group(weapon->ammunition_entry);
    if (entry == -1)
        entry = weapon->ammunition_entry;
    int count = weapon->burst_shots;
    switch (weapon->ammunition_to_wait_for) {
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
    switch (weapon->firing_kind) {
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
        *hits = (shot[0x84 / 4].word + weapon->added_damage) * count;
        if (!(weapon->waits_for_ammunition && weapon->most_ammunition == 1)) {
            int ticks = shot[0x70 / 4].word + weapon->loading_ticks;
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
    *distance = shot[0x74 / 4].word + weapon->added_distance;
    switch (weapon->firing_kind) {
    case 2:
    case 9:
        *flying = -1;
        break;
    default:
        *flying = weapon->target_kinds >> 1 & 1;
        break;
    }
    *most = weapon->most_ammunition;
}

// --- its shots ---------------------------------------------------------------

void Weapon::show_flash(const Position *position, const BYTE *directions)
{
    int entry = values()->flash_entry;
    if (entry == -1)
        return;
    if (weapon_flags & 4) {
        HeldGroundMark *made = (HeldGroundMark *)allocate_held_ground_mark(sizeof(HeldGroundMark));
        HeldGroundMark *flash = made ? made->construct() : 0;
        flash->make_from_entry(entry);
        flash->set_seen_by(players_seeing());
        flash->place_at(position, directions, 1);
        flash->attach_to(mounted_on, 1);
        flash->mark_cell();
        if (flash)
            flash->give_up();
    } else {
        GroundMark *made = (GroundMark *)allocate_ground_mark(sizeof(GroundMark));
        GroundMark *flash = made ? made->construct() : 0;
        flash->make_from_entry(entry);
        flash->set_seen_by(players_seeing());
        flash->place_at(position, directions, 1);
        flash->mark_cell();
        if (flash)
            flash->give_up();
    }
}

FoundUnit *FoundUnit::copy(const FoundUnit *other)
{
    start(unit, other->unit);
    distance = other->distance;
    return this;
}

ShotArray *ShotArray::construct()
{
    elements = 0;
    grow_by = 0;
    room = 0;
    count = 0;
    set_vftable(this, &vftable);
    return this;
}

ShotArray *ShotArray::deleting_destructor(unsigned flags)
{
    set_vftable(this, &ShotArrayBase::vftable);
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

void Shot::end_soon()
{
    if (flags & FLAG_ON_MAP) {
        ticks_left = 1;
        harm_done = harm;
    }
}

// --- only in Lost Souls ---------------------------------------------------------

// Done with a target: its unit told, and it turns back
static __forceinline void done_with(Weapon *weapon, int how)
{
    weapon->unit()->tell_target_gone(weapon, how);
    weapon->idle_ticks = 40;
    weapon->state = 6;
    weapon->ticks_to_look = look_again(weapon);
}

static __forceinline void turn_soon(Weapon *weapon)
{
    weapon->idle_ticks = 0;
    weapon->ticks_to_look = 10;
    weapon->state = weapon->is_turned_to_target ? 3 : 4;
}
