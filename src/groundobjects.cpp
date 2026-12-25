// What a vehicle lays on the ground (the kind 0x801), a part that turns by
// itself (0x802, both src/objects.h) and the shots in flight (src/shot.h):
// how they're made, put on the map, saved and let go of.
#include <windows.h>
#include "shot.h"
#include "building.h"
#include "weapon.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "serial.h"
#include "buildingkind.h"
#include "objectkind.h"

#pragma inline_depth(255)

// The null reference, in .rdata
static CountedObject *const g_null_object_shot_slots = 0;

// The pools (src/pool.cpp)
extern "C" void __stdcall FUN_00461840(void *object);
extern "C" void __stdcall FUN_0045fe30(void *object);

// A part read and written (src/mapobject.cpp)
extern "C" int __stdcall FUN_00477350(Stream *stream, PlayerPart **part);
extern "C" int __stdcall FUN_004773e0(Stream *stream, PlayerPart *part);

// By tile, a bit for each layer that has a mine: 8 and on
extern "C" BYTE g_tiles_with_mines[256][256];

// --- the part that turns (0x802) --------------------------------------------------------------

EquipmentMount *EquipmentMount::construct()
{
    Mount::construct();
    set_vftable(this, &vftable);
    ticks_left = 21;
    return this;
}

EquipmentMount *EquipmentMount::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int EquipmentMount::own_read(Stream *stream)
{
    if (!Mount::own_read(stream))
        return 0;
    read_value(stream, ticks_left);
    read_value(stream, equipment_kinds);
    read_value(stream, turn_a_tick);
    return 1;
}

int EquipmentMount::own_write(Stream *stream)
{
    if (!Mount::own_write(stream))
        return 0;
    write_value(stream, ticks_left);
    write_value(stream, equipment_kinds);
    write_value(stream, turn_a_tick);
    return 1;
}

int EquipmentMount::own_make_from_entry(int entry)
{
    if (!Mount::own_make_from_entry(entry))
        return 0;
    equipment_kinds = entry_values[0x4c / 4];
    turn_a_tick = entry_values[0x54 / 4];
    return 1;
}

int EquipmentMount::own_tick(int a)
{
    if (!Mount::own_tick(a))
        return 0;
    heading += (BYTE)turn_a_tick;
    if (--ticks_left == 0) {
        FUN_00497a30();
        ticks_left = 21;
    }
    return 1;
}

extern "C" WORD g_player_stakes[GRID_WIDTH * GRID_WIDTH];  // by cell, the players' bits with
                                        // something in it
extern "C" int g_circle_columns[32][64][2];  // a circle's rows, as in src/unitbase.cpp

// What it does to the vehicles and the buildings around it, by its bits: 1
// raises its friends' rank, 2 shows its part all others, 4 jams the enemies, 8
// hides its friends, 0x10 speeds up their repair and 0x20 their shields
void EquipmentMount::FUN_00497a30()
{
    PlayerPart *part = owner_part();
    unsigned bits = equipment_kinds;
    WORD own, others, told, enemies, shown, hidden, fourth, fifth;
    if (bits & 1)
        own = part->friends;
    else
        own = 0;
    if (bits & 2) {
        told = part->friends;
        others = ~part->player->player_bit;
    } else {
        others = 0;
        told = 0;
    }
    if (bits & 4)
        enemies = part->player->enemies;
    else
        enemies = 0;
    if (bits & 8) {
        shown = part->friends;
        hidden = ~shown;
    } else {
        shown = 0;
        hidden = 0;
    }
    if (bits & 0x10)
        fourth = part->friends;
    else
        fourth = 0;
    if (bits & 0x20)
        fifth = part->friends;
    else
        fifth = 0;
    WORD all = (fifth | fourth | shown | enemies | others | own) & 0x7fff;
    int amount = entry_values[0x58 / 4];
    int fourth_amount = entry_values[0x5c / 4];
    int fifth_amount = entry_values[0x60 / 4];
    int radius = entry_values[0x50 / 4];
    const Position *at = &mounted_on->position;
    Position position(at->x, at->y, at->z);
    int x = position.x >> 10;
    int y = position.y >> 10;
    int layer = position.layer();
    const RECT edges = part->get_level()->edges;
    int left = x - radius < edges.left >> 2 ? edges.left >> 2 : x - radius;
    int right = x + radius < edges.right >> 2 ? x + radius : (edges.right - 1) >> 2;
    int top = y - radius < edges.top >> 2 ? edges.top >> 2 : y - radius;
    int bottom = y + radius < edges.bottom >> 2 ? y + radius : (edges.bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = g_circle_columns[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            if (g_unseen_cells[layer][row][column] & part->player->player_bit)
                continue;
            int cell = row * GRID_WIDTH + column;
            if (!(g_player_stakes[cell] & all))
                continue;
            int i = -1;
            while (List<Inline>::next_live(g_cells[cell], i)) {
                CActive *object =
                    ((MapObject *)g_cells[cell]->elements[i])->vehicle();
                if (!object->player_part())
                    continue;
                WORD player = object->player_part()->player->player_bit;
                if (!(player & all))
                    continue;
                Position there(object->position.x, object->position.y,
                               object->position.z);
                if (there.layer() != layer)
                    continue;
                if (player & own)
                    object->FUN_00547ac0_s313(amount);
                if (player & others)
                    object->FUN_00547ac0_s310(told);
                if (player & enemies)
                    object->FUN_004a7da0_s312();
                if (player & shown)
                    object->FUN_00547ac0_s311(hidden);
                if (player & fourth)
                    object->FUN_00547ac0_s314(fourth_amount);
                if (player & fifth)
                    object->FUN_00547ac0_s315(fifth_amount);
            }
        }
    }
}

// --- the mine (0x801) --------------------------------------------------------------

Mine *Mine::construct()
{
    PlacedObject::construct();
    set_vftable(this, &vftable);
    owner_part = 0;
    seen_before = 0;
    ticks_to_look = 6;
    return this;
}

Mine *Mine::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destruct();
    if (flags & 1)
        FUN_00461840(this);
    return this;
}

int Mine::own_read(Stream *stream)
{
    if (!PlacedObject::own_read(stream))
        return 0;
    if (!FUN_00477350(stream, &owner_part))
        return 0;
    read_value(stream, ticks_to_look);
    read_value(stream, seen_before);
    return 1;
}

int Mine::own_write(Stream *stream)
{
    if (!PlacedObject::own_write(stream))
        return 0;
    if (!FUN_004773e0(stream, owner_part))
        return 0;
    write_value(stream, ticks_to_look);
    write_value(stream, seen_before);
    return 1;
}

void Mine::own_put_from_save()
{
    PlacedObject::put_from_save();
    int x = position.tile_x();
    int y = position.tile_y();
    g_tiles_with_mines[0][y * 256 + x] |= 8 << position.layer();
}

int Mine::own_put_at_tile(int x, int y, int z, BYTE facing, int a)
{
    PlacedObject::own_put_at_tile(x, y, z, facing, a);
    if (entry_values[0x50 / 4] == 1)
        settle_on_ground(&position, &heading, 1, 0);
    else
        position.z = z * 0x2000 + (z == 0 ? g_ground_height[0][y * 256 + x] : 0x800);
    g_tiles_with_mines[0][y * 256 + x] |= 8 << z;
    return 1;
}

void Mine::own_leave_map(int a)
{
    int x = position.tile_x();
    int y = position.tile_y();
    g_tiles_with_mines[0][y * 256 + x] &= ~(8 << position.layer());
    PlacedObject::own_leave_map(a);
}

int Mine::FUN_00498140(const Position *from, Position *out)
{
    out->copy(position);
    return 0;
}

// An object destroyed by a part, counted against its player: a vehicle, or a
// building but for the kinds left out (as CActive::count_destroyed counts them)
static __forceinline void count_destroyed(PlayerPart *part, PlacedObject *other)
{
    if (IS_A(other, OBJECT_VEHICLE)) {
        int player = other->player_part()->player_number;
        part->statistics.vehicles_destroyed_by_player[player]++;
    } else if (IS_A(other, OBJECT_BUILDING)) {
        int kind = other->entry_values[0x7c / 4];
        if (kind != BUILDING_LASER_WALL
            && !(((Building *)other)->building_kind == BUILDING_TUNNEL_ENTRANCE
                 && (other->position.z & 0xe000) == 0x2000)
            && kind != BUILDING_GENERATOR && kind != BUILDING_SOLAR_BATTERY && kind != BUILDING_SILO
            && kind != BUILDING_PLASMA_CANNON) {
            int player = other->player_part()->player_number;
            part->statistics.buildings_destroyed_by_player[player]++;
        }
    }
}

// Whether an object is at a tile: the one it's on, or one its footprint covers
static __forceinline int is_on(PlacedObject *object, int x, int y, int layer)
{
    if (object->is_one_tile) {
        Position position(&object->position);
        return position.tile_x() == x && position.tile_y() == y && position.layer() == layer;
    }
    return object->footprint_bits_at(x, y, layer);
}

// It goes off: the object that's on it hit, and seen by those who see the one or
// the other
static __forceinline void go_off(Mine *mine, PlacedObject *object)
{
    Position position(0, 0, 0);
    mine->set_seen_by((WORD)object->players_seeing() | mine->players_seeing());
    object->get_position(0, &position);
    if (object->take_hit(&position, 0, mine->entry_values[0x5c / 4], mine->entry_values[0x58 / 4]))
        count_destroyed(mine->owner_part, object);
    mine->tell_and_destroy(0, 0);
}

int Mine::own_tick(int a)
{
    if (!MapObject::tick(a))
        return 0;
    if (ticks_to_look-- <= 0) {
        int y = position.tile_y();
        int x = position.tile_x();
        int layer = position.layer();
        ticks_to_look = 6;
        if (g_tiles[y][x] >> (layer * 3 + 12) & 7) {
            CellArray **cell = &g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
            PlacedObject *object = 0;
            int i = -1;
            while (List<ByDeleting>::next_live(*cell, i)) {
                PlacedObject *old = object;
                start(object, ((MapObject *)(*cell)->elements[i])->vehicle());
                release(old);
                if (object->can_be_hit()
                    && (!object->is_wall() || object->is_flier_down())
                    && object->player_part() && owner_part->is_enemy(object->player_part())
                    && is_on(object, x, y, layer)) {
                    int way = object->entry_values[0x50 / 4];
                    if (IS_A(object, OBJECT_BUILDING)) {
                        go_off(this, object);
                        release(object);
                        return 0;
                    }
                    if (way == 0 || way == 2)
                        break;
                    go_off(this, object);
                    release(object);
                    return 0;
                }
            }
            release(object);
        }
    }
    return 1;
}

void Mine::own_set_seen_by_player(int a)
{
    if (seen_before & g_sight_shown_bit && !(seen_by & g_sight_shown_bit))
        show_on_tiles(0);
    seen_before = seen_by;
    seen_by = owner_part->lent_view | owner_part->friends;
}

int Mine::own_is_seen_by(WORD players)
{
    return (seen_before | seen_by) & players;
}

WORD Mine::own_players_seeing()
{
    return seen_before | seen_by;
}

void Mine::own_seen_by_more(WORD players)
{
    if (g_sight_shown_bit & players && !(seen_before & players)) {
        seen_by |= players;
        show_on_tiles(1);
        return;
    }
    seen_by |= players;
}

// --- the shots -------------------------------------------------------------------

static __forceinline void destruct_elements(ObjectDistance *elements, int count)
{
    for (; count; count--, elements++)
        let_go(elements->object);
}

Shot *Shot::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    let_go(trail_effect);
    let_go(shooter);
    let_go(target);
    set_vftable(&objects_by_distance, &Class_00732650::vftable);
    if (objects_by_distance.elements) {
        ObjectDistance *gone = objects_by_distance.elements;
        for (int count = objects_by_distance.count; count; count--, gone++)
            FUN_00497010(&gone->object);
        deallocate(objects_by_distance.elements);
        objects_by_distance.elements = 0;
    }
    set_vftable(&objects_by_distance, &ArrayRoot::vftable);
    destruct();
    if (flags & 1)
        FUN_0045fe30(this);
    return this;
}

int Shot::own_make_from_entry(unsigned entry)
{
    if (!TimedEffect::own_make_from_entry(entry))
        return 0;
    target_position.clear();
    clear(target, g_null_object_shot_slots);
    shot_kind = values()->shot_kind;
    shot_subkind = values()->field_58;
    choose_tick_function(shot_kind);
    turning_speed = values()->speed * 0x2000 & 0xffff0000;
    if (!turning_speed)
        turning_speed = 0x10000;
    slope_speed = turning_speed;
    field_114 = 1;
    field_12c = 1;
    set_flags(0x10);
    if (shot_kind == 15)
        set_timed_flags(1);
    return 1;
}

void Shot::choose_tick_function(int kind)
{
    switch (kind) {
    case 2:
        tick_function = &Shot::FUN_0049e540;
        break;
    case 1:
    case 3:
    case 15:
        tick_function = &Shot::FUN_0049e570;
        break;
    case 6:
        if (shot_subkind == 1)
            tick_function = &Shot::FUN_0049e6c0;
        else
            tick_function = &Shot::FUN_0049f280;
        break;
    case 7:
    case 14:
        tick_function = &Shot::FUN_004a08a0;
        break;
    case 8:
    case 17:
        tick_function = &Shot::FUN_004a1010;
        break;
    case 9:
        tick_function = &Shot::FUN_0049f970;
        break;
    case 18:
        tick_function = &Shot::FUN_004a0090;
        break;
    case 10:
        tick_function = &Shot::FUN_004a0490;
        break;
    case 16:
        tick_function = &Shot::FUN_004a1540;
        break;
    case 12:
    case 13:
        tick_function = &Shot::FUN_004a1710;
        break;
    case 19:
        tick_function = &Shot::spread_blast;
        break;
    default:
        tick_function = &Shot::FUN_004a13e0;
    }
}

void Shot::set_shooter(int more, int distance, MapObject *unit, BYTE weapon,
                       BYTE number)
{
    number_in_weapon = number;
    hold(shooter, unit);
    weapon_number = weapon;
    harm = values()->field_84 + more;
    range = values()->field_74 + distance;
    if (shot_kind == 6 || shot_kind == 9 || shot_kind == 10)
        range += range / 2;
    if (shot_kind == 1 || shot_kind == 2 || shot_kind == 3 || shot_kind == 15) {
        int ticks = values()->burst_ticks;
        set_ticks(ticks);
        if (ticks > 4)
            damage = harm / (ticks / 4);
        else
            damage = harm;
        harm_done = 0;
        field_81 = 0;
    } else if (shot_kind == 7) {
        if (!values()->speed)
            set_ticks(1);
        else {
            range += 0x20;
            set_ticks((unsigned)(range << 8) / values()->speed);
        }
    } else if (shot_kind == 8 || shot_kind == 17)
        set_ticks(1);
    else if (!values()->speed)
        set_ticks(1);
    else
        set_ticks((unsigned)((range << 8) / 3 + (range << 8)) / values()->speed);
}

void Shot::own_leave_map(int a)
{
    if (trail_effect) {
        trail_effect->end_with_last_puff();
        clear(trail_effect, g_null_object_shot_slots);
    }
    PlacedObject::own_leave_map(a);
}

void Shot::own_release_all()
{
    clear(target, g_null_object_shot_slots);
    clear(shooter, g_null_object_shot_slots);
    clear(trail_effect, g_null_object_shot_slots);
    if (objects_by_distance.elements) {
        destruct_elements(objects_by_distance.elements, objects_by_distance.count);
        deallocate(objects_by_distance.elements);
        objects_by_distance.elements = 0;
    }
    objects_by_distance.count = objects_by_distance.room = 0;
    MapObject::FUN_004a7da0();
}

void Shot::FUN_0049cfc0()
{
    field_128 = 1;
}

void Shot::FUN_0049cfd0()
{
    field_128 = 0;
}

int Shot::FUN_0049d400(CountedObject *object, const Position *position, BYTE part,
                       int a)
{
    target_part = part;
    target_position.copy(*position);
    hold(target, object);
    if (a) {
        aim_kind = 2;
        return 1;
    }
    aim_kind = 1;
    return 1;
}

void Shot::FUN_0049d4a0(const Position *position, const BYTE *angles)
{
    if (flags & 4)
        place_at(position, angles, 3);
}

int Shot::effect_kind()
{
    return shot_kind;
}

int Shot::own_tick(int a)
{
    (this->*tick_function)();
    return 1;
}

void Shot::FUN_0049e540()
{
    if (--ticks_left <= 0)
        hit_object(target, &target_position);
}

void Shot::FUN_0049e690(Position *out)
{
    out->copy(target_position);
}

void Shot::FUN_004a1010()
{
    const Position *position = &this->position;
    if (values()->harms_area == 0)
        hit_ground(position);
    else
        hit_in_reach(position);
}

// --- the root's own, which do nothing or little ----------------------------------

int MapObject::put_at_tile(int a, int b, int c, int d, int e)
{
    return 0;
}

int MapObject::sight_range()
{
    return 0;
}

void MapObject::FUN_004a4790(const Position *position, const BYTE *directions)
{
    this->position.copy(*position);
    heading = directions[0];
    tilt = directions[1];
    roll = directions[2];
}
