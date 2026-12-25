// The shots in flight (src/shot.h): shot at an object or a point, where they
// go from tick to tick by their kind, what they meet there, and what they do
// to it. How they're made and let go of is in src/groundobjects.cpp, the
// arrays they hold objects in are in src/shotarrays.cpp.
#include <windows.h>
#include "angles.h"
#include "building.h"
#include "found.h"
#include "level.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "serial.h"
#include "shot.h"
#include "vehicle.h"
#include "weapon.h"
#include "buildingkind.h"
#include "objectkind.h"
#include "objectflags.h"
#include "unitactions.h"

#pragma inline_depth(255)

// The null references, in .rdata
static CountedObject *const g_null_object_shot_slots = 0;
static CountedObject *const g_null_object_shot = 0;

// The sine and cosine of a direction, 256 a turn, and its tangent
extern "C" float g_cosines[256];
extern "C" float g_sines[256];
extern "C" float g_tangents[256];

// By tile: a bit for each layer that has one of the kind 0x801, 8 and on
extern "C" BYTE g_tiles_with_mines[256][256];
extern "C" WORD g_ground_height[256][256];      // the ground's height,
extern "C" WORD g_heights_reached[2][256][256];  // by layer that of what's on it,
extern "C" WORD g_water_height[256][256];       // and the water's in the low 13 bits
extern "C" int g_second_random_state;           // the marks' random generator

extern "C" Level *g_current_level;              // the current level

// Room for what they leave behind, from their pools
extern "C" void *__stdcall allocate_held_ground_mark(unsigned size);
extern "C" void *__stdcall allocate_timed_steps(unsigned size);

// --- what's at a point -------------------------------------------------------

static __forceinline int has_water(int kind)
{
    return g_water_kinds & 1 << kind || kind == 14;
}

static __forceinline int higher(int a, int b)
{
    return a < b ? b : a;
}

// How high it is at a tile, with what's on it and the water
static __forceinline int top_of(int x, int y, int layer)
{
    if (has_water(ground(g_tiles[y][x], layer))) {
        int top = g_heights_reached[layer][y][x];
        int water = g_water_height[y][x] & 0x1fff;
        return top < water ? water : top;
    }
    return g_heights_reached[layer][y][x];
}

extern "C" int __stdcall top_at_tile(int x, int y, int layer)
{
    if (has_water(ground(g_tiles[y][x], layer))) {
        int top = g_heights_reached[layer][y][x];
        int water = g_water_height[y][x] & 0x1fff;
        return higher(top, water);
    }
    return g_heights_reached[layer][y][x];
}

// Whether a point is under what's at its tile; there also whether something
// stands on it, a building does, and with a, whether the point's close above
extern "C" int __stdcall is_below_top_at(int x, int y, int layer, int height, int tells_close,
    int *occupied,
                                         int *building, int *close)
{
    height &= 0x1fff;
    *occupied = (g_tiles[y][x] >> (layer * 3 + 12) & 7) != 0;
    *building = ground(g_tiles[y][x], layer) == 5;
    if (tells_close) {
        int top = top_of(x, y, layer);
        if (height < top) {
            *close = 1;
            return 1;
        }
        *close = height - top < 0x60;
        return 0;
    }
    *close = 0;
    return height < top_of(x, y, layer);
}

// src/command.h's hold, inline however long the function is
template <class T>
static __forceinline void take(T *&slot, CountedObject *object)
{
    CountedObject *old = slot;
    slot = (T *)object;
    if (object)
        object->references++;
    if (old && --old->references == 0) {
        if (old->flags & FLAG_LIVE)
            old->release_held();
        old->deleting_destructor(1);
    }
}

// Where something stands, by tile
extern "C" WORD g_heights_taken[256][256];

// Whether anything's on a tile's layer, or something stands on the tile
static __forceinline int is_taken(int x, int y, int layer)
{
    return (g_tiles[y][x] >> (layer * 3 + 12) & 7) != 0
        || (layer == 0 && (g_tiles[y][x] & 0xf) == 5) || g_heights_taken[y][x] != 0;
}

// Another building than the one found so far, if that's one that others stand on
#define HOLD_FIRST(out, object)                                                 \
    if (!*(out))                                                                \
        take(*(out), object);                                                   \
    else if (IS_A((*(out)), OBJECT_SCENERY)                          \
             && ((MapObject *)*(out))->entry_values[0x54 / 4] & 0x300)          \
        take(*(out), object);

// What a shot (by's) meets at a point: 4 off the level, 3 something, the
// object held in out if it's one, 1 or 2 when it's close to something (2 with
// a, by a tile that has something on it or beside it), 0 nothing. Aimed, its
// target is met whatever it is, and what stands on the tile isn't asked
static __forceinline int meet(const Position *position, CountedObject **out, int aimed,
                              CountedObject *target, CountedObject *by, int a)
{
    PlacedObject *object = 0;
    Position at(0, 0, 0);
    int x = position->tile_x();
    int y = position->tile_y();
    int height = position->z;
    int layer = height >> 13;
    RECT edges = g_current_level->edges;
    if (x < edges.left || y < edges.top || x >= edges.right || y >= edges.bottom)
        return 4;
    int occupied, building;
    int close = -1;
    if (is_below_top_at(x, y, layer, height, a, &occupied, &building, &close)) {
        if (building) {
            CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
            int i = -1;
            while (List<ByDeleting>::next_live(cell, i)) {
                take(object, ((MapObject *)cell->elements[i])->vehicle());
                if (!object->can_be_hit()
                    || (object->is_wall() && !object->is_flier_down()))
                    continue;
                if (object->is_one_tile) {
                    at.assign(&object->position);
                    if (at.tile_x() == x && at.tile_y() == y && at.layer() == layer) {
                        HOLD_FIRST(out, object)
                    }
                } else if (object->footprint_bits_at(x, y, layer)) {
                    HOLD_FIRST(out, object)
                }
            }
        } else if (occupied) {
            CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
            int i = -1;
            while (List<ByDestructor>::next_live(cell, i)) {
                take(object, ((MapObject *)cell->elements[i])->vehicle());
                if (!object->can_be_hit()
                    || (object->is_wall() && !object->is_flier_down()))
                    continue;
                if (object->is_one_tile) {
                    at.copy(object->position);
                    if (at.tile_x() == x && at.tile_y() == y && at.layer() == layer) {
                        take(*out, object);
                        break;
                    }
                } else if (object->footprint_bits_at(x, y, layer)) {
                    take(*out, object);
                    break;
                }
            }
        }
        let_go(object);
        return 3;
    }
    if (close == -1)
        close = height - top_of(x, y, layer) < 0x60;
    if (aimed || g_heights_taken[y][x]) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live(cell, i)) {
            take(object, ((MapObject *)cell->elements[i])->vehicle());
            if (!(aimed && object == target)
                && (!object->is_wall() || object->is_flier_down() || object == by))
                continue;
            object->get_position(0, &at);
            if (magnitude(position->x - at.x) < 0x80
                && magnitude(position->y - at.y) < 0x80
                && magnitude(position->z - at.z) < 0x80) {
                take(*out, object);
                let_go(object);
                return 3;
            }
        }
    }
    if (a) {
        if (is_taken(x, y, layer) || (x > edges.left && is_taken(x - 1, y, layer))
            || (x < edges.right - 1 && is_taken(x + 1, y, layer))
            || (y > edges.top && is_taken(x, y - 1, layer))
            || (y < edges.bottom - 1 && is_taken(x, y + 1, layer))) {
            let_go(object);
            return 2;
        }
    }
    if (close) {
        let_go(object);
        return 1;
    }
    let_go(object);
    return 0;
}

extern "C" int __stdcall what_is_at(const Position *position, CountedObject **out,
                                    CountedObject *by, int tells_close)
{
    clear(*out, g_null_object_shot_slots);
    return meet(position, out, 0, 0, by, tells_close);
}

// The same for one that follows its target
extern "C" int __stdcall what_is_at_but_target(const Position *position, CountedObject **out,
                                               CountedObject *target, CountedObject *by, int tells_close)
{
    return meet(position, out, 1, target, by, tells_close);
}

// What a vehicle laid on a tile, held, or none
extern "C" int __stdcall mine_at(int x, int y, int layer, Mine **out)
{
    if (!(g_tiles_with_mines[y][x] & 8 << layer)) {
        clear(*out, g_null_object_shot);
        return 0;
    }
    CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int i = -1;
    while (List<Inline>::next_live(cell, i)) {
        Mine *object =
            (Mine *)(CountedObject *)((MapObject *)cell->elements[i])->vehicle();
        if (IS_A(object, OBJECT_MINE)) {
            Position position(&object->position);
            if (position.tile_x() == x && position.tile_y() == y && position.layer() == layer) {
                take(*out, object);
                return 1;
            }
        }
    }
    clear(*out, g_null_object_shot);
    return 0;
}

// The same, one of these players'
extern "C" int __stdcall mine_of_players_at(int x, int y, int layer, WORD players, Mine **out)
{
    if (!(g_tiles_with_mines[y][x] & 8 << layer)) {
        clear(*out, g_null_object_shot);
        return 0;
    }
    CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int i = -1;
    while (List<Inline>::next_live(cell, i)) {
        Mine *object =
            (Mine *)(CountedObject *)((MapObject *)cell->elements[i])->vehicle();
        if (IS_A(object, OBJECT_MINE)
            && object->owner_part->player->player_bit & players) {
            Position position(&object->position);
            if (position.tile_x() == x && position.tile_y() == y && position.layer() == layer) {
                take(*out, object);
                return 1;
            }
        }
    }
    clear(*out, g_null_object_shot);
    return 0;
}

// --- what they do where they hit -------------------------------------------------

static __forceinline MapObject *on_map(CountedObject *object)
{
    return (MapObject *)object;
}

static __forceinline CActive *shooter(Shot *shot)
{
    return (CActive *)shot->shooter;
}

static __forceinline int way_between(const Position &a, const Position &b)
{
    return length_of(magnitude(a.x - b.x), magnitude(a.y - b.y),
                     magnitude(a.z - b.z));
}

// Seen by the players that see the shot, too
static __forceinline void seen_with(PlacedObject *object, Shot *shot)
{
    object->set_seen_by(object->players_seeing() | shot->players_seeing());
}

// What a vehicle laid near a point, if anything, hit too
#define HIT_LAID(position_, laid)                                               \
    {                                                                           \
        if (mine_at((position_).tile_x(), (position_).tile_y(), (position_).layer(), &laid)      \
            && length_of(magnitude((position_).x - laid->position.x),            \
                         magnitude((position_).y - laid->position.y),            \
                         magnitude((position_).z - laid->position.z)) < 0x80) {            \
            int held;                                                           \
            seen_with(laid, this);                                              \
            laid->take_shot(this, &(position_), -1, harm, values()->harm_kinds, &held, 1);       \
        }                                                                       \
    }

int Shot::aim_at_position(const Position *position)
{
    target_position.copy(*position);
    clear(target, g_null_object_shot_slots);
    switch (shot_kind) {
    case 1:
    case 2:
    case 3:
    case 15: {
        aim_kind = 1;
        leave_hit_effect(0, by_value(target_position), 0);
        Mine *laid = 0;
        HIT_LAID(target_position, laid)
        let_go(laid);
        break;
    }
    case 4:
    case 5:
        hit_ground(&target_position);
        break;
    case 6:
    case 9:
        shot_subkind = 1;
        choose_tick_function(shot_kind);
        begin_rocket_to_point();
        break;
    case 7:
    case 14:
        begin_missile();
        break;
    case 10:
        begin_thrown();
        break;
    case 16:
        begin_kind_16();
        break;
    case 12:
    case 13:
        begin_straight();
        break;
    }
    return 1;
}

// Shot at where a part of an object is, and the object kept
#define SHOOT_AT(object, part)                                                  \
    {                                                                           \
        Position position(0, 0, 0);                                             \
        on_map(object)->get_position((BYTE)part, &position);                    \
        aim_at_position(&position);                                             \
        take(target, object);                                                   \
    }

int Shot::aim_at_object(CountedObject *object, int part)
{
    target_part = part;
    switch (shot_kind) {
    case 4:
    case 5:
        on_map(object)->get_position((BYTE)part, &target_position);
        hit_object(object, &target_position);
        break;
    case 6:
        if (shot_subkind == 1)
            SHOOT_AT(object, part)
        else {
            take(target, object);
            on_map(object)->get_position(target_part, &target_position);
            switch (shot_subkind) {
            case 4:
            default:
                ticks_to_look_at_target = 1;
                begin_rocket_to_object();
                break;
            case 3:
                ticks_to_look_at_target = 4;
                begin_rocket_to_object();
                break;
            case 2:
                ticks_to_look_at_target = 8;
                begin_rocket_to_object();
                break;
            }
        }
        break;
    case 9:
        take(target, object);
        on_map(object)->get_position(target_part, &target_position);
        begin_rocket_to_object();
        break;
    default:
        SHOOT_AT(object, part)
        break;
    }
    if (values()->is_told && shot_kind != 7) {
        target_answer = on_map(object)->answer_shot(this);
        if (target_answer & 2)
            target_answer = 0;
    }
    return 1;
}

int Shot::aim_at_part(CountedObject *object, const Position *position, BYTE part,
                      int begins)
{
    Position at(0, 0, 0);
    target_part = part;
    take(target, object);
    on_map(object)->get_position(target_part, &at);
    int there = 1;
    if (IS_A(target, OBJECT_BUILDING)
        && way_between(at, *position) > 0x100) {
        there = 0;
        target_position.copy(*position);
    } else
        target_position.copy(at);
    if (begins) {
        if (there) {
            int x, y;
            int across = target_position.x - this->position.x;
            int along = target_position.y - this->position.y;
            distance_left = 0x80;
            int heading = angle_of(across, along);
            part_of(g_sines[heading & 0xff], distance_left, &x);
            part_of(g_cosines[heading & 0xff], distance_left, &y);
            target_position.x -= x;
            target_position.y += y;
        } else
            distance_left = length_of(magnitude(at.x - target_position.x),
                                      magnitude(at.y - target_position.y));
        aim_kind = 2;
        return 1;
    }
    aim_kind = 1;
    return 1;
}

void Shot::aim_again()
{
    if (target) {
        if (aim_kind == 2) {
            on_map(target)->get_position(target_part, &target_position);
            int x, y;
            int across = target_position.x - position.x;
            int along = target_position.y - position.y;
            int heading = angle_of(across, along);
            part_of(g_sines[heading & 0xff], distance_left, &x);
            part_of(g_cosines[heading & 0xff], distance_left, &y);
            target_position.x -= x;
            target_position.y += y;
            return;
        }
        on_map(target)->get_position(target_part, &target_position);
    }
}

int Shot::hit_object(CountedObject *object, const Position *position)
{
    if (object && object->flags & FLAG_EXISTS) {
        if (shot_kind != 4 && shot_kind != 5 && target && target != object && shooter)
            ::shooter(this)->forget_weapon_target((signed char)weapon_number, target, object);
        int held = 0;
        if (on_map(object)->take_shot(this, position, object == target ? target_part : -1,
                                      harm, values()->harm_kinds, &held, 1)
            && shooter)
            ::shooter(this)->count_destroyed((CActive *)object);
        leave_hit_effect(object, by_value(*position), held);
        leave_map(0);
        return 1;
    }
    hit_ground(position);
    return 1;
}

int Shot::harm_target(int amount)
{
    int gone;
    if (!number_in_weapon) {
        gone = on_map(target)->take_shot(this, &target_position, target_part, amount,
                                         values()->harm_kinds, &amount, 1);
        if (gone && shooter)
            ::shooter(this)->count_destroyed((CActive *)target);
        leave_hit_effect(((HeldCounted *)&target)->get(), by_value(target_position), amount);
        number_in_weapon = 1;
        return gone;
    }
    gone = on_map(target)->take_shot(this, &target_position, target_part, amount, values()->harm_kinds,
                                     &amount, 0);
    if (gone && shooter)
        ::shooter(this)->count_destroyed((CActive *)target);
    return gone;
}

int Shot::hit_ground(const Position *position)
{
    ticks_left = -1;
    leave_hit_effect(0, by_value(*position), 0);
    Mine *laid = 0;
    HIT_LAID(*position, laid)
    leave_map(0);
    let_go(laid);
    return 0;
}

// --- in a tick -------------------------------------------------------------------

void Shot::tick_as_beam()
{
    if (--ticks_left <= 0) {
        if (harm_done < harm && target && target->flags & FLAG_EXISTS)
            harm_target(harm - harm_done);
        leave_map(0);
        return;
    }
    if (!ticks_to_harm) {
        ticks_to_harm = 4;
        if (target) {
            if (target->flags & FLAG_EXISTS) {
                if (harm_done < harm) {
                    harm_target(damage);
                    harm_done += damage;
                }
            } else {
                clear(target, g_null_object_shot_slots);
                ticks_to_harm = 0xff;
            }
        }
    } else
        ticks_to_harm--;
}

// --- what it leaves --------------------------------------------------------------

// The game's random numbers for the marks, 15 bits
static __forceinline int mark_random()
{
    g_second_random_state = g_second_random_state * 0x343fd + 0x269ec3;
    return g_second_random_state >> 16 & 0x7fff;
}

// How high the ground or the water is under a point; its tunnels' is one height
static __forceinline int ground_at(const PositionArgument &position)
{
    if (position.z & 0xe000)
        return 0x800;
    int x = position.x >> 8;
    int y = position.y >> 8;
    return higher(g_ground_height[y][x], g_water_height[y][x] & 0x1fff);
}

// The level its shooter's player is in, or none
static __forceinline Level *level_of(Shot *shot)
{
    return shot->shooter ? on_map(shot->shooter)->player_part()->get_level() : 0;
}

void Shot::leave_hit_effect(CountedObject *object, PositionArgument position, int shield)
{
    int longer = 0;
    if (values()->hit_effect_entry == -1)
        return;
    if (shot_kind == 4 || shot_kind == 5)
        longer = (length_of(magnitude(this->position.x - position.x),
                            magnitude(this->position.y - position.y)) >> 8) * 2;
    if (number_in_weapon) {
        int number = mark_random();
        position.x += (number & 0x3f) - 0x1f;
        position.y += (number & 0x3f) - 0x1f;
        longer += (number & 7) + 2;
    }
    if (values()->shot_kind == 17 && (position.z & 0xe000) == 0x2000) {
        // from the first tunnels up to the surface
        int x = position.x >> 8;
        int y = position.y >> 8;
        position.z = higher(g_ground_height[y][x], g_water_height[y][x] & 0x1fff) + 0x20;
    }
    int which;
    if (object) {
        if (shield) {
            if (!number_in_weapon)
                put_hit_mark(object, (Position *)&position, &heading);
            return;
        }
        which = 3;
    }
    Angles facing;
    facing.heading = heading;
    facing.tilt = 0;
    facing.roll = 0;
    int ground_height = ground_at(position);
    int height = position.z & 0x1fff;
    if (!object) {
        if (height > ground_height + 0x20)
            which = 2;
        else
            which = (g_water_kinds
                     & 1 << ground(g_tiles[position.y >> 8][position.x >> 8],
                                   position.z >> 13)) != 0;
    }
    if (height < ground_height && ground_height - height < 0x17d)
        position.z = (position.z & 0xe000) + ground_height + 12;
    WORD players = players_seeing();
    int entry = values()->hit_effect_entry;
    if ((g_parameters.values_by_id(entry)->word & 0x20401) == 0x20401) {
        GroundMark *mark = (GroundMark *)allocate_ground_mark(sizeof(GroundMark));
        mark = mark ? mark->construct() : 0;
        mark->make_from_entry((entry & 0xffff0000) + which);
        mark->set_seen_by(players);
        mark->ticks_left += longer;
        mark->place_at((Position *)&position, &facing.heading, 1);
        mark->mark_cell();
        let_go(mark);
        return;
    }
    TimedSteps *steps = (TimedSteps *)allocate_timed_steps(sizeof(TimedSteps));
    steps = steps ? steps->construct_called() : 0;
    Level *level = level_of(this);
    steps->begin(values()->hit_effect_entry, level, (Position *)&position, &facing, players);
    let_go(steps);
}

void Shot::put_hit_mark(CountedObject *object, Position *position,
                        const BYTE *angles)
{
    if (values()->hit_effect_entry == -1
        || (g_parameters.values_by_id(values()->hit_effect_entry)->word & 0x20401) != 0x20401)
        return;
    BYTE facing[3];
    facing[0] = 0;
    facing[1] = 0;
    facing[2] = 0;
    if (object) {
        Position slot(0, 0, 0);
        WORD x = on_map(object)->position.x;
        WORD y = on_map(object)->position.y;
        on_map(object)->mesh->position_of_slot(0x2d, on_map(object)->heading, &slot);
        if (slot.x != 0x8000) {
            x += slot.x;
            y += slot.y;
            facing[0] = angle_of(position->x - x, position->y - y);
        } else
            facing[0] = angles[0] + 0x80;
    } else
        facing[0] = angles[0] + 0x80;
    facing[1] = angles[1] - 0x40;
    if (shot_kind != 1 && shot_kind != 3 && shot_kind != 15) {
        float out = object && IS_A(object, OBJECT_BUILDING) ? 48.0f
            : 32.0f;
        int x, y;
        nearest(g_sines[facing[0]] * out, &x);
        nearest(g_cosines[facing[0]] * out, &y);
        position->x += x;
        position->y -= y;
    }
    int entry = values()->hit_effect_entry;
    HeldGroundMark *made = (HeldGroundMark *)allocate_held_ground_mark(sizeof(HeldGroundMark));
    HeldGroundMark *mark = made ? made->construct() : 0;
    mark->make_from_entry((entry & 0xffff0000) + 4);
    mark->set_seen_by(players_seeing());
    mark->place_at(position, facing, 1);
    mark->attach_to(on_map(object), 0);
    mark->mark_cell();
    let_go(mark);
}

// The harm a wave does to one of those it reaches: less by how far it is
#define HIT_ONE(element, reach)                                                 \
    {                                                                           \
        int held = 0;                                                           \
        if ((element)->object->flags & FLAG_EXISTS) {                                     \
            Position at(0, 0, 0);                                               \
            Angles facing;                                                      \
            facing.heading = 0;                                                 \
            facing.tilt = 0;                                                    \
            facing.roll = 0;                                                    \
            int part = on_map((element)->object)->nearest_target_point(&position, &at); \
            if (on_map((element)->object)                                       \
                    ->take_shot(this, &at, part,                                \
                                (reach - (element)->distance) * harm / reach,        \
                                values()->harm_kinds, &held, 1)                 \
                && shooter)                                                     \
                ::shooter(this)->count_destroyed((CActive *)(element)->object);    \
            if (held)                                                           \
                put_hit_mark((element)->object, &at, &facing.heading);          \
        }                                                                       \
    }

void Shot::spread_blast()
{
    if (ticks_left-- <= 0) {
        leave_map(0);
        return;
    }
    distance_covered += 0x40;
    int reach = values()->area_tiles << 8;
    int i;
    for (i = objects_by_distance.count - 1; i >= 0; i--) {
        ObjectDistance *element = &objects_by_distance.elements[i];
        if (element->distance >= distance_covered)
            break;
        HIT_ONE(element, reach)
        List<ByDestructor>::remove_at(&objects_by_distance, i);
    }
    if (ticks_left == 0 && objects_by_distance.count > 0) {
        for (i = objects_by_distance.count - 1; i >= 0; i--) {
            ObjectDistance *element = &objects_by_distance.elements[i];
            HIT_ONE(element, reach)
            List<Inline>::remove_at(&objects_by_distance, i);
        }
    }
}

// Whether it's one of those down, which a shot of the kinds 8 and 11 leaves alone
static __forceinline int is_away(MapObject *object)
{
    return object->is_wall() && !object->is_flier_down();
}

// A slot set to share an object, the old one let go of after
template <class T>
static __forceinline void share_object(T *&slot, CountedObject *object)
{
    T *old = slot;
    slot = (T *)object;
    if (object)
        ++object->references;
    release(old);
}

// An object put at the array's end, with how far it is
static __forceinline void add_with_distance(ObjectDistanceArray *array, CountedObject *object, int distance)
{
    int index = array->count;
    array->set_size(index + 1, -1, 1);
    ObjectDistance *element = &array->elements[index];
    share_object(element->object, object);
    element->distance = distance;
}

// The farthest first: ObjectDistanceArray::sort, inline
static __forceinline void sort_all(ObjectDistanceArray *array)
{
    int to = array->count - 1;
    if (array->count != 0) {
        int first = 0;
        int end = to;
        ObjectDistance middle(array->elements[to / 2]);
        if (first < to) {
            do {
                while (array->is_before(&array->elements[first], &middle))
                    first++;
                while (array->is_before(&middle, &array->elements[to]))
                    to--;
                if (first > to)
                    break;
                ObjectDistance swapped(array->elements[first]);
                array->elements[first].assign(&array->elements[to]);
                array->elements[to].assign(&swapped);
                first++;
                to--;
            } while (first < to);
            if (0 < to)
                array->sort(0, to);
            if (first < end)
                array->sort(first, end);
        }
    }
}

void Shot::warn_interceptors()
{
    Found found;
    RECT edges = g_current_level->edges;
    int reach = length_of(magnitude(position.x - target_position.x),
                          magnitude(position.y - target_position.y)) + 0xa00;
    int left = (target_position.x - reach) >> 8;
    if (left < edges.left)
        left = edges.left;
    left >>= 2;
    int right = (target_position.x + reach) >> 8;
    if (right >= edges.right)
        right = edges.right - 1;
    right >>= 2;
    int top = (target_position.y - reach) >> 8;
    if (top < edges.top)
        top = edges.top;
    top >>= 2;
    int bottom = (target_position.y + reach) >> 8;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    bottom >>= 2;
    for (int x = left; x <= right; x++)
        for (int y = top; y <= bottom; y++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            int i = -1;
            while (List<ByDestructor>::next_live(*cell, i)) {
                Building *building =
                    (Building *)((MapObject *)(*cell)->elements[i])->vehicle();
                if (IS_A(building, OBJECT_BUILDING)
                    && building->building_kind == BUILDING_SDI_DEFENCE) {
                    if (shooter) {
                        WORD own = shooter->player_part()->player->player_bit;
                        if (own == building->player_part()->player->player_bit)
                            continue;
                    }
                    if (found.array()->index_of(building) == -1) {
                        found.array()->insert(building);
                        building->shoot_at_shot(this);
                    }
                }
            }
        }
    if (target && values()->is_told) {
        target_answer = on_map(target)->answer_shot(this);
        if (target_answer & 2)
            target_answer = 0;
    }
}

// --- set going -------------------------------------------------------------------

void Shot::make_trail_effect()
{
    if (values()->trail_effect_entry != -1) {
        PuffSource *made = (PuffSource *)allocate_puff_source(sizeof(PuffSource));
        made = made ? made->construct() : 0;
        let_go(trail_effect);
        trail_effect = made;
        int entry = values()->trail_effect_entry;
        made->make_from_entry(entry);
        PuffSource *effect = trail_effect;
        effect->set_seen_by(players_seeing());
        trail_effect->place_at(&position, &heading, 1);
        trail_effect->keep_puffs_in_place();
    }
}

// How far it is to the point it's shot at, the layers left out
static __forceinline int way_of(Shot *shot)
{
    return length_of(magnitude(shot->position.x - shot->target_position.x),
                     magnitude(shot->position.y - shot->target_position.y),
                     magnitude((shot->position.z & 0x1fff) - (shot->target_position.z & 0x1fff)));
}

void Shot::begin_straight()
{
    int ticks = (unsigned)way_of(this) / values()->speed;
    if (!ticks)
        ticks++;
    exact_x = position.x << 8;
    exact_y = position.y << 8;
    exact_z = position.z << 8;
    int x = target_position.x - position.x;
    int y = target_position.y - position.y;
    int z = (target_position.z & 0x1fff) - (position.z & 0x1fff);
    heading = angle_of(x, y);
    tilt = slope_of(z, length_of(magnitude(x), magnitude(y)));
    speed_x = x * 256 / ticks;
    speed_y = y * 256 / ticks;
    speed_z = z * 256 / ticks;
    make_trail_effect();
}

void Shot::begin_kind_16()
{
    int ticks = (unsigned)way_of(this) / values()->speed;
    if (!ticks)
        ticks++;
    int x = target_position.x - position.x;
    int y = target_position.y - position.y;
    int z = (target_position.z & 0x1fff) - (position.z & 0x1fff);
    heading = angle_of(x, y);
    tilt = slope_of(z, length_of(magnitude(x), magnitude(y)));
    speed_x = x / ticks;
    speed_y = y / ticks;
    speed_z = z / ticks;
    make_trail_effect();
}

// Which way it turns to a heading: the shorter
static __forceinline void turn_way(Shot *shot, int heading)
{
    heading = (heading & 0xff) << 16;
    if (shot->flight_heading < heading) {
        if (heading - shot->flight_heading >= 0x800000)
            shot->heading_change = -shot->turning_speed;
        else
            shot->heading_change = shot->turning_speed;
    } else {
        if (shot->flight_heading - heading < 0x800000)
            shot->heading_change = -shot->turning_speed;
        else
            shot->heading_change = shot->turning_speed;
    }
}

void Shot::begin_rocket_to_point()
{
    aim_kind = 1;
    flight_heading = heading << 16;
    flight_slope = (signed char)tilt << 16;
    int x = target_position.x - position.x;
    int y = target_position.y - position.y;
    turn_way(this, angle_of(x, y));
    exact_x = position.x << 8;
    exact_y = position.y << 8;
    exact_z = position.z << 8;
    turn_and_go_on();
    whole_distance = distance_left;
    make_trail_effect();
}

void Shot::begin_rocket_to_object()
{
    flight_heading = heading << 16;
    flight_slope = (signed char)tilt << 16;
    int x = target_position.x - position.x;
    int y = target_position.y - position.y;
    turn_way(this, angle_of(x, y));
    exact_x = position.x << 8;
    exact_y = position.y << 8;
    exact_z = position.z << 8;
    turn_and_go_on();
    make_trail_effect();
}

void Shot::turn_and_go_on()
{
    distance_left = way_of(this);
    int far_off = length_of(magnitude(position.x - target_position.x),
                            magnitude(position.y - target_position.y));
    int z = (target_position.z & 0x1fff) - (position.z & 0x1fff);
    int slope = slope_of(z, far_off);
    int turn = flight_slope - (slope << 16);
    int ticks = (unsigned)distance_left / values()->speed;
    if (!ticks)
        ticks++;
    slope_change = turn * 2 / ticks;
    if (magnitude(slope_change) > slope_speed)
        slope_change = slope_change < 0 ? -slope_speed : slope_speed;
    speed = (distance_left << 8) / ticks;
    ground_speed = (far_off << 8) / ticks;
    speed_x = (target_position.x - position.x) * 256 / ticks;
    speed_y = (target_position.y - position.y) * 256 / ticks;
    if (magnitude(turn >> 16) <= 2) {
        slope_change = 0;
        is_vertical = 1;
        speed_z = z * 256 / ticks;
        flight_slope = slope << 16;
    } else
        is_vertical = 0;
}

void Shot::begin_thrown()
{
    int x = target_position.x - position.x;
    int y = target_position.y - position.y;
    heading = angle_of(x, y);
    flight_slope = (signed char)tilt << 16;
    exact_x = position.x << 8;
    exact_y = position.y << 8;
    exact_z = position.z << 8;
    distance_left = way_of(this);
    int far_off = length_of(magnitude(position.x - target_position.x),
                            magnitude(position.y - target_position.y));
    int slope = slope_of((target_position.z & 0x1fff) - (position.z & 0x1fff), far_off);
    int turn = flight_slope - (slope << 16);
    int ticks = (unsigned)distance_left / values()->speed;
    if (!ticks)
        ticks++;
    slope_change = turn * 2 / ticks;
    speed = (distance_left << 8) / ticks;
    ground_speed = (far_off << 8) / ticks;
    speed_x = x * 256 / ticks;
    speed_y = y * 256 / ticks;
    make_trail_effect();
}

// How far along it is to go up so much on a slope
static __forceinline void along_for(int up, BYTE slope, int *at)
{
    nearest(up / g_tangents[slope], at);
}

void Shot::begin_missile()
{
    int x = target_position.x - position.x;
    int y = target_position.y - position.y;
    heading = angle_of(x, y);
    if (tilt < 0x2c)
        tilt = 0x2c;
    climb_height = (position.z & 0x1fff) + 0x1000;
    if (climb_height >= 0x1f00)
        climb_height = 0x1f00;
    if (tilt < 0x40) {
        int far_off = length_of(magnitude(position.x - target_position.x),
                                magnitude(position.y - target_position.y));
        int along;
        along_for(climb_height - (position.z & 0x1fff), tilt, &along);
        far_off -= 0x100;
        if (along > far_off) {
            int up = climb_height - (position.z & 0x1fff);
            tilt = slope_of(up, far_off);
            if (tilt > 0)
                along_for(up, tilt, &along);
            else
                along = 0;
        }
        part_of(g_sines[tilt], values()->speed, &speed_z);
        part_of(g_cosines[tilt], values()->speed, &along);
        part_of(g_sines[heading], along, &speed_x);
        nearest(-(g_cosines[heading] * along), &speed_y);
    } else {
        speed_x = 0;
        speed_y = 0;
        speed_z = values()->speed;
    }
    if (shot_kind != 7)
        flight_ticks = 30;
    else
        flight_ticks = 0;
    aim_kind = 4;
    is_held_in_silo = 0;
    make_trail_effect();
}

Shot *Shot::construct()
{
    TimedEffect::construct();
    ObjectDistanceArray *objects = &objects_by_distance;
    objects->construct_empty();
    objects->is_before = is_farther;
    *(const Vftable **)objects = &ObjectDistanceArray::vftable;
    target_position.copy(Position(0, 0, 0));
    target = 0;
    shooter = 0;
    fall_start.copy(Position(0, 0, 0));
    trail_effect = 0;
    *(const Vftable **)this = &Shot::vftable;
    number_in_weapon = 0;
    ticks_to_harm = 0;
    harm_done = 0;
    damage = 0;
    ticks_to_look_at_target = 0;
    target_position.copy(Position(0, 0, 0));
    clear(target, g_null_object_shot_slots);
    target_part = 0xff;
    clear(shooter, g_null_object_shot_slots);
    is_vertical = 0;
    field_bc = 0;
    weapon_number = 0xff;
    flight_ticks = 0;
    distance_left = 0;
    target_answer = 0;
    return this;
}

int Shot::own_take_shot(Shot *, const Position *, int, int, int, int *held,
                        int)
{
    *held = 0;
    leave_map(0);
    return 1;
}

// --- saved -----------------------------------------------------------------------

int Shot::own_read(Stream *stream)
{
    if (!TimedEffect::own_read(stream))
        return 0;
    read_value(stream, shot_kind);
    read_value(stream, shot_subkind);
    choose_tick_function(shot_kind);
    read_value(stream, ticks_to_look_at_target);
    read_value(stream, number_in_weapon);
    read_value(stream, ticks_to_harm);
    read_value(stream, harm_done);
    read_value(stream, damage);
    if (!objects_by_distance.read(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, distance_covered);
    read_position(stream, target_position);
    read_object(stream, target);
    read_value(stream, target_part);
    read_object(stream, shooter);
    read_value(stream, field_bc);
    read_value(stream, weapon_number);
    read_value(stream, flight_heading);
    read_value(stream, flight_slope);
    read_value(stream, turning_speed);
    read_value(stream, slope_speed);
    read_value(stream, exact_x);
    read_value(stream, exact_y);
    read_value(stream, exact_z);
    read_value(stream, speed_x);
    read_value(stream, speed_y);
    read_value(stream, speed_z);
    read_value(stream, ground_speed);
    read_value(stream, speed);
    read_value(stream, is_vertical);
    read_value(stream, slope_change);
    read_value(stream, heading_change);
    read_value(stream, aim_kind);
    read_value(stream, distance_left);
    read_value(stream, whole_distance);
    read_value(stream, harm);
    read_value(stream, range);
    read_value(stream, field_114);
    read_position(stream, fall_start);
    read_value(stream, flight_ticks);
    read_value(stream, climb_height);
    read_value(stream, is_held_in_silo);
    read_value(stream, is_near_something);
    read_object(stream, trail_effect);
    read_value(stream, target_answer);
    return 1;
}

static __forceinline void write_object(Stream *stream, CountedObject *object)
{
    stream->write_object(object);
}

int Shot::own_write(Stream *stream)
{
    if (!TimedEffect::own_write(stream))
        return 0;
    write_value(stream, shot_kind);
    write_value(stream, shot_subkind);
    write_value(stream, ticks_to_look_at_target);
    write_value(stream, number_in_weapon);
    write_value(stream, ticks_to_harm);
    write_value(stream, harm_done);
    write_value(stream, damage);
    if (!objects_by_distance.write(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, distance_covered);
    write_position(stream, target_position);
    write_object(stream, target);
    write_value(stream, target_part);
    write_object(stream, shooter);
    write_value(stream, field_bc);
    write_value(stream, weapon_number);
    write_value(stream, flight_heading);
    write_value(stream, flight_slope);
    write_value(stream, turning_speed);
    write_value(stream, slope_speed);
    write_value(stream, exact_x);
    write_value(stream, exact_y);
    write_value(stream, exact_z);
    write_value(stream, speed_x);
    write_value(stream, speed_y);
    write_value(stream, speed_z);
    write_value(stream, ground_speed);
    write_value(stream, speed);
    write_value(stream, is_vertical);
    write_value(stream, slope_change);
    write_value(stream, heading_change);
    write_value(stream, aim_kind);
    write_value(stream, distance_left);
    write_value(stream, whole_distance);
    write_value(stream, harm);
    write_value(stream, range);
    write_value(stream, field_114);
    write_position(stream, fall_start);
    write_value(stream, flight_ticks);
    write_value(stream, climb_height);
    write_value(stream, is_held_in_silo);
    write_value(stream, is_near_something);
    write_object(stream, trail_effect);
    write_value(stream, target_answer);
    return 1;
}

// --- flying ----------------------------------------------------------------------

// What it does where it is: to all around it, or to what it met there, if anything
#define BURST(position, met)                                                    \
    {                                                                           \
        if (!values()->harms_area) {                                            \
            if (!met)                                                           \
                hit_ground(position);                                           \
            else                                                                \
                hit_object(met, position);                                      \
        } else                                                                  \
            hit_in_reach(position);                                             \
    }

// Moved, and what goes with it
#define MOVE_TO(to, angles)                                                     \
    {                                                                           \
        place_at(&to, angles, 3);                                               \
        if (trail_effect)                                                       \
            trail_effect->move_to(here, 0);                                     \
    }

// Whether two points are on different halves of a tile, any way
#define FAR_FROM(to, x_, y_, z_)                                                \
    (((to.x ^ x_) & ~0x7f) || ((to.y ^ y_) & ~0x7f) || ((to.z ^ z_) & ~0x7f))

// Whether two are of one player's part
static __forceinline int in_one_part(CountedObject *a, CountedObject *b)
{
    PlayerPart *part = on_map(a)->player_part();
    return on_map(b)->player_part() == part;
}

#define AT_POINT what_is_at(&to, &met, shooter, 1)

// What it's after asked again whether the shot is drawn off it, while it is
#define ASK_TARGET()                                                            \
    if (target_answer && target) {                                              \
        target_answer = on_map(target)->answer_shot(this);                      \
        if (target_answer & 2)                                                  \
            target_answer = 0;                                                  \
    }

// Looked at what's where it goes to on each new half of a tile, and on every
// tick while it's close to something: it goes on, or bursts there
#define FLY(to, angles, x, y, z, WHAT, FIRST, SECOND)                           \
    FLY_AFTER(;, to, angles, x, y, z, WHAT, FIRST, SECOND)
#define FLY_ASKING(to, angles, x, y, z, WHAT, FIRST, SECOND)                    \
    FLY_AFTER(ASK_TARGET(), to, angles, x, y, z, WHAT, FIRST, SECOND)
#define FLY_AFTER(BEFORE, to, angles, x, y, z, WHAT, FIRST, SECOND)             \
    {                                                                           \
        if (FAR_FROM(to, x, y, z) || is_near_something) {                       \
            BEFORE                                                              \
            CountedObject *met = 0;                                             \
            switch (WHAT) {                                                     \
            case 0:                                                             \
                is_near_something = 0;                                          \
                break;                                                          \
            case 1:                                                             \
            case 2:                                                             \
                is_near_something = 1;                                          \
                break;                                                          \
            case 3:                                                             \
                if (met && shooter && met != target) {                          \
                    if (IS_A(met, OBJECT_VEHICLE)              \
                        && in_one_part(FIRST, SECOND))                          \
                        break;                                                  \
                    if (met == shooter)                                         \
                        break;                                                  \
                }                                                               \
                place_at(&to, angles, 3);                                       \
                BURST(here, met)                                                \
                let_go(met);                                                    \
                return;                                                         \
            case 4:                                                             \
                leave_map(0);                                                   \
                let_go(met);                                                    \
                return;                                                         \
            }                                                                   \
            let_go(met);                                                        \
        }                                                                       \
        MOVE_TO(to, angles)                                                     \
    }

void Shot::tick_straight()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->harms_area)
            hit_ground(here);
        else
            hit_in_reach(here);
        return;
    }
    WORD x = here->x;
    WORD y = here->y;
    WORD z = here->z;
    exact_x += speed_x;
    exact_y += speed_y;
    exact_z += speed_z;
    Position to((WORD)(exact_x >> 8), (WORD)(exact_y >> 8), (WORD)(exact_z >> 8));
    if ((short)to.z < 0)
        to.z = 0;
    FLY(to, &heading, x, y, z, AT_POINT, met, shooter)
}

// Falling on the way it goes along the ground: what it goes up by its slope
static __forceinline void dive(Shot *shot, BYTE slope, BYTE *angles)
{
    shot->exact_x += shot->speed_x;
    shot->exact_y += shot->speed_y;
    part_of(g_sines[slope], shot->speed, &shot->speed_z);
    shot->exact_z += shot->speed_z;
    angles[1] = slope_of(shot->speed_z, shot->ground_speed);
}

void Shot::tick_falling_away()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->harms_area)
            hit_ground(here);
        else
            hit_in_reach(here);
        return;
    }
    WORD x = here->x;
    WORD y = here->y;
    WORD z = here->z;
    BYTE angles[3];
    angles[0] = heading;
    angles[1] = 0;
    angles[2] = 0;
    flight_slope -= slope_change;
    BYTE slope = (BYTE)(flight_slope >> 16);
    if ((signed char)slope < -0x20)
        slope_change = 0;
    dive(this, slope, angles);
    Position to((WORD)(exact_x >> 8), (WORD)(exact_y >> 8), (WORD)(exact_z >> 8));
    if ((short)to.z < 0)
        to.z = 0;
    FLY(to, angles, x, y, z, AT_POINT, met, shooter)
}

void Shot::tick_thrown()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->harms_area)
            hit_ground(here);
        else
            hit_in_reach(here);
        return;
    }
    WORD x = here->x;
    WORD y = here->y;
    WORD z = here->z;
    BYTE angles[3];
    angles[0] = heading;
    angles[1] = 0;
    angles[2] = 0;
    flight_slope -= slope_change;
    BYTE slope = (BYTE)(flight_slope >> 16);
    if ((signed char)slope < -0x40) {
        slope = 0xc0;
        flight_slope = 0xc00000;
        slope_change = 0;
    }
    dive(this, slope, angles);
    Position to((WORD)(exact_x >> 8), (WORD)(exact_y >> 8), (WORD)(exact_z >> 8));
    if ((short)to.z < 0)
        to.z = 0;
    if (position.layer() == 0 && to.z > 0x1f7f)
        to.z = 0x1f7f;
    FLY(to, angles, x, y, z, AT_POINT, shooter, met)
}

static __forceinline int part_of(float part, int distance)
{
    int whole;
    part_of(part, distance, &whole);
    return whole;
}

// How far it is from its heading to another, either way, less than it turns
// in a tick
static __forceinline int is_near(Shot *shot, int heading)
{
    unsigned left = heading - shot->flight_heading;
    if (left & 0x800000)
        left |= 0xff000000;
    return magnitude((int)left) < magnitude(shot->heading_change);
}

// Turned to a heading by a tick's share, the shorter way
static __forceinline void turn_to(Shot *shot, int heading)
{
    turn_way(shot, heading);
    heading = (heading & 0xff) << 16;
    if (is_near(shot, heading))
        shot->flight_heading = heading;
    else
        shot->flight_heading = (shot->flight_heading + shot->heading_change) & 0xffffff;
}

// Moved by a tick on its heading and its slope
static __forceinline void go_ahead(Shot *shot, BYTE *angles)
{
    BYTE heading = (BYTE)(shot->flight_heading >> 16);
    shot->flight_slope -= shot->slope_change;
    BYTE slope = (BYTE)(shot->flight_slope >> 16);
    shot->exact_x += part_of(g_sines[heading], shot->ground_speed);
    shot->exact_y -= part_of(g_cosines[heading], shot->ground_speed);
    if (!shot->is_vertical) {
        int up = part_of(g_sines[slope], shot->speed);
        shot->exact_z += up;
        slope = slope_of(up, shot->ground_speed);
    } else
        shot->exact_z += shot->speed_z;
    angles[0] = heading;
    angles[1] = slope;
}

void Shot::tick_rocket_to_point()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->harms_area)
            hit_ground(here);
        else
            hit_in_reach(here);
        return;
    }
    WORD x = here->x;
    WORD y = here->y;
    WORD z = here->z;
    BYTE angles[3];
    angles[0] = 0;
    angles[1] = 0;
    angles[2] = 0;
    Position to(0, 0, 0);
    switch (aim_kind) {
    case 1: {
        // turning to where it's shot at
        int heading = (angle_of(target_position.x - here->x,
                                target_position.y - here->y) & 0xff) << 16;
        if (is_near(this, heading)) {
            flight_heading = heading;
            aim_kind = 2;
            turn_and_go_on();
        } else
            flight_heading = (flight_heading + heading_change) & 0xffffff;
        go_ahead(this, angles);
        to.x = exact_x >> 8;
        to.y = exact_y >> 8;
        to.z = exact_z >> 8;
        if ((short)to.z < 0)
            to.z = 0;
        distance_left -= speed >> 8;
        break;
    }
    case 2:
        // on its way there
        if (distance_left >= 0) {
            if (distance_left < whole_distance / 3 && !field_114) {
                field_114 = 0;      // the original's own: it stays 0
                turn_and_go_on();
            }
            flight_slope -= slope_change;
            BYTE slope = (BYTE)(flight_slope >> 16);
            angles[0] = heading;
            if (!is_vertical)
                dive(this, slope, angles);
            else {
                exact_x += speed_x;
                exact_y += speed_y;
                exact_z += speed_z;
                angles[1] = slope;
            }
            to.x = exact_x >> 8;
            to.y = exact_y >> 8;
            to.z = exact_z >> 8;
            if ((short)to.z < 0)
                to.z = 0;
            distance_left -= speed >> 8;
            break;
        }
        aim_kind = 3;
        part_of(g_sines[flight_slope >> 16 & 0xff], speed, &speed_z);
        tilt = slope_of(speed_z, ground_speed);
        // and past it, straight on
    case 3:
        angles[0] = heading;
        angles[1] = tilt;
        exact_x += speed_x;
        exact_y += speed_y;
        exact_z += speed_z;
        to.x = exact_x >> 8;
        to.y = exact_y >> 8;
        to.z = exact_z >> 8;
        if ((short)to.z < 0)
            to.z = 0;
        break;
    }
    FLY_ASKING(to, angles, x, y, z, AT_POINT, shooter, met)
}

void Shot::tick_rocket_to_object()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->harms_area)
            hit_ground(here);
        else
            hit_in_reach(here);
        return;
    }
    if (!(target->flags & FLAG_EXISTS)) {
        clear(target, g_null_object_shot_slots);
        aim_kind = 1;
        shot_subkind = 1;
        choose_tick_function(shot_kind);
        tick_rocket_to_point();
        return;
    }
    WORD x = here->x;
    WORD y = here->y;
    WORD z = here->z;
    BYTE angles[3];
    angles[0] = 0;
    angles[1] = 0;
    angles[2] = 0;
    if (--ticks_to_look_at_target <= 0) {
        switch (shot_subkind) {
        case 2:
            ticks_to_look_at_target = 8;
            break;
        case 3:
            ticks_to_look_at_target = 4;
            break;
        default:
            ticks_to_look_at_target = 1;
            break;
        }
        on_map(target)->get_position(target_part, &target_position);
        turn_and_go_on();
    }
    turn_to(this, angle_of(target_position.x - here->x, target_position.y - here->y));
    go_ahead(this, angles);
    Position to((WORD)(exact_x >> 8), (WORD)(exact_y >> 8), (WORD)(exact_z >> 8));
    if ((short)to.z < 0)
        to.z = 0;
    FLY_ASKING(to, angles, x, y, z, AT_POINT, shooter, met)
}

void Shot::tick_kind_9()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->harms_area)
            hit_ground(here);
        else
            hit_in_reach(here);
        return;
    }
    if (!(target->flags & FLAG_EXISTS)) {
        clear(target, g_null_object_shot_slots);
        shot_kind = 18;
        choose_tick_function(18);
        part_of(g_sines[heading], ground_speed, &speed_x);
        part_of(g_cosines[heading], ground_speed, &speed_y);
        speed_y = -speed_y;
        if ((signed char)tilt < -9)
            slope_change = 0;
        else
            slope_change = 0x8000;
        tick_falling_away();
        return;
    }
    WORD x = here->x;
    WORD y = here->y;
    WORD z = here->z;
    BYTE angles[3];
    angles[0] = 0;
    angles[1] = 0;
    angles[2] = 0;
    on_map(target)->get_position(target_part, &target_position);
    turn_and_go_on();
    turn_to(this, angle_of(target_position.x - here->x, target_position.y - here->y));
    go_ahead(this, angles);
    Position to((WORD)(exact_x >> 8), (WORD)(exact_y >> 8), (WORD)(exact_z >> 8));
    if ((short)to.z < 0)
        to.z = 0;
    FLY(to, angles, x, y, z, what_is_at_but_target(&to, &met, target, shooter, 1),
        met, shooter)
}

void Shot::tick_dropped()
{
    const Position *here = &position;
    Position to(here);
    to.z -= values()->speed;
    if ((short)to.z < 0)
        to.z = 0;
    WORD top = top_of(to.tile_x(), to.tile_y(), to.layer());
    if ((to.z & 0x1fff) < top) {
        if (!values()->harms_area)
            hit_ground(here);
        else
            hit_in_reach(here);
        return;
    }
    MOVE_TO(to, &heading)
}

void Shot::tick_kind_16()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->harms_area)
            hit_ground(here);
        else
            hit_in_reach(here);
        return;
    }
    Position to(here->x + speed_x, here->y + speed_y,
                here->z + speed_z);
    if ((short)to.z < 0)
        to.z = 0;
    int x = to.tile_x();
    int y = to.tile_y();
    if (x != here->tile_x() || y != here->tile_y()) {
        RECT edges = g_current_level->edges;
        if (x < edges.left || y < edges.top || x >= edges.right || y >= edges.bottom) {
            leave_map(0);
            return;
        }
    }
    if (to.z >= values()->speed + top_of(x, y, 0)) {
        MOVE_TO(to, &heading)
        return;
    }
    place_at(&to, &heading, 3);
    if (!values()->harms_area)
        hit_ground(here);
    else
        hit_in_reach(here);
}

void Shot::tick_as_missile()
{
    const Position *here = &position;
    Position to(0, 0, 0);
    switch (aim_kind) {
    case 4: {
        // up, in 30 ticks as fast as it goes at last
        if (is_held_in_silo)
            return;
        if (flight_ticks < 30) {
            flight_ticks++;
            to.x = speed_x * flight_ticks / 30 + here->x;
            to.y = speed_y * flight_ticks / 30 + here->y;
            int up = speed_z * flight_ticks / 30;
            if (!up)
                up = 1;
            to.z = up + here->z;
        } else {
            to.x = speed_x + here->x;
            to.y = speed_y + here->y;
            to.z = speed_z + here->z;
        }
        if (to.z < climb_height) {
            MOVE_TO(to, &heading)
            return;
        }
        // high enough: gone until it's where it falls from
        int far_off = length_of(magnitude(here->x - target_position.x),
                                magnitude(here->y - target_position.y));
        int along;
        nearest(((here->z & 0x1fff) - (target_position.z & 0x1fff)) / g_tangents[0x2c],
                &along);
        if (far_off > along) {
            unsigned over = far_off - along;
            flight_ticks = over / values()->speed;
            fall_start.x = here->x
                + (int)((target_position.x - here->x) * over) / far_off;
            fall_start.y = here->y
                + (int)((target_position.y - here->y) * over) / far_off;
            fall_start.z = here->z;
        } else {
            flight_ticks = 0;
            fall_start.copy(*here);
        }
        to.x = fall_start.x;
        to.y = fall_start.y;
        to.z = 0;
        aim_kind = 6;
        place_at(&to, &heading, 3);
        end_sounds(SOUND_RUNS);
        if (trail_effect)
            trail_effect->go_on();
        return;
    }
    case 5: {
        // down
        ASK_TARGET()
        to.x = speed_x + here->x;
        to.y = speed_y + here->y;
        to.z = speed_z + here->z;
        if ((short)to.z < 0)
            to.z = 0;
        if ((to.z & 0x1fff) < top_of(to.tile_x(), to.tile_y(), to.layer())) {
            if (!values()->harms_area)
                hit_ground(here);
            else
                hit_in_reach(here);
            return;
        }
        MOVE_TO(to, &heading)
        return;
    }
    case 6: {
        if (flight_ticks > 0) {
            flight_ticks--;
            return;
        }
        begin_sounds(SOUND_RUNS);
        if (trail_effect)
            trail_effect->begin_again();
        heading = angle_of(target_position.x - fall_start.x,
                           target_position.y - fall_start.y);
        int far_off = length_of(magnitude(fall_start.x - target_position.x),
                                magnitude(fall_start.y - target_position.y));
        tilt = slope_of((target_position.z & 0x1fff) - (fall_start.z & 0x1fff), far_off);
        int along;
        part_of(g_sines[tilt], values()->speed, &speed_z);
        part_of(g_cosines[tilt], values()->speed, &along);
        part_of(g_sines[heading], along, &speed_x);
        nearest(-(g_cosines[heading] * along), &speed_y);
        place_at(&fall_start, &heading, 3);
        aim_kind = 5;
        if (shot_kind == 7)
            warn_interceptors();
        return;
    }
    }
}

int Shot::hit_in_reach(const Position *position)
{
    Found found;
    int any = 0;
    RECT edges = g_current_level->edges;
    int layer = this->position.z >> 13;
    int reach = values()->area_tiles << 8;
    int left = (position->x - reach) >> 8;
    if (left < edges.left)
        left = edges.left;
    left >>= 2;
    int top = (position->y - reach) >> 8;
    if (top < edges.top)
        top = edges.top;
    top >>= 2;
    int right = (position->x + reach) >> 8;
    if (right >= edges.right)
        right = edges.right - 1;
    right >>= 2;
    int bottom = (position->y + reach) >> 8;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    bottom >>= 2;
    CountedObject *held = 0;
    Position nearest(0, 0, 0);
    Position middle(0, 0, 0);
    PlayerPart *own = 0;
    if (shooter)
        own = shooter->player_part();
    for (int x = left; x <= right; x++)
        for (int y = top; y <= bottom; y++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            int i = -1;
            while (List<ByDestructor>::next_live(*cell, i)) {
                CActive *object = ((MapObject *)(*cell)->elements[i])->vehicle();
                PlayerPart *part = object->player_part();
                if (shot_kind == 8) {
                    if (part && part->player->player_bit & own->friends)
                        continue;
                    if (is_away(object) || object->entry_values[0x4c / 4] & 2)
                        continue;
                }
                if (shot_kind == 0x11) {
                    if (!IS_A(object, OBJECT_BUILDING))
                        continue;
                    if (part && part->player->player_bit & own->friends)
                        continue;
                }
                if (shot_kind == 0xb && is_away(object))
                    continue;
                if (!object->can_be_hit()
                    && !IS_A(object, OBJECT_MINE))
                    continue;
                if (object->position.z >> 13 != layer && shot_kind != 0x11)
                    continue;
                object->nearest_target_point(&this->position, &nearest);
                object->get_target_point(&middle);
                int distance;
                int other;
                if (shot_kind == 8 || shot_kind == 0x11) {
                    distance = length_of(magnitude(nearest.x - position->x),
                                         magnitude(nearest.y - position->y));
                    other = length_of(magnitude(object->position.x - position->x),
                                      magnitude(object->position.y - position->y));
                } else {
                    int to_middle = (middle.z & 0x1fff) - (position->z & 0x1fff);
                    int to_nearest = (nearest.z & 0x1fff) - (position->z & 0x1fff);
                    int up = magnitude(to_middle) <= magnitude(to_nearest)
                                 ? magnitude(to_middle) : magnitude(to_nearest);
                    distance = length_of(magnitude(nearest.x - position->x),
                                         magnitude(nearest.y - position->y), up * 2);
                    other = length_of(magnitude(object->position.x - position->x),
                                      magnitude(object->position.y - position->y),
                                      up * 2);
                }
                if (distance >= other)
                    distance = other;
                if (distance < reach && found.array()->index_of(object) == -1) {
                    found.array()->insert(object);
                    share_object(held, object);
                    add_with_distance(&objects_by_distance, object, distance);
                    any = 1;
                }
            }
        }
    sort_all(&objects_by_distance);
    ticks_left = reach / 64;
    tick_function = &Shot::spread_blast;
    distance_covered = 0;
    shot_kind = 0x13;
    leave_hit_effect(0, by_value(*position), 0);
    this->position.z = 1;
    flags &= ~FLAG_EXISTS;
    let_go(held);
    return any;
}
