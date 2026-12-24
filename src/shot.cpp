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

#pragma inline_depth(255)

// The null references, in .rdata
static CountedObject *const DAT_00732110 = 0;
static CountedObject *const DAT_00731620 = 0;

// The sine and cosine of a direction, 256 a turn, and its tangent
extern "C" float g_cosines[256];
extern "C" float g_sines[256];
extern "C" float DAT_00a69500[256];

// By tile: a bit for each layer that has one of the kind 0x801, 8 and on
extern "C" BYTE DAT_008080a0[256][256];
extern "C" WORD g_ground_height[256][256];      // the ground's height,
extern "C" WORD DAT_0095c8b8[2][256][256];      // by layer that of what's on it,
extern "C" WORD g_water_height[256][256];       // and the water's in the low 13 bits
extern "C" int DAT_00757138;                    // the marks' random generator

extern "C" Level *g_current_level;              // the current level

// Room for what they leave behind, from their pools
extern "C" void *__stdcall FUN_004601b0(unsigned size);
extern "C" void *__stdcall FUN_00460ff0(unsigned size);

// --- what's at a point -------------------------------------------------------

static __forceinline int has_water(int kind)
{
    return DAT_0073a894 & 1 << kind || kind == 14;
}

static __forceinline int higher(int a, int b)
{
    return a < b ? b : a;
}

// How high it is at a tile, with what's on it and the water
static __forceinline int top_of(int x, int y, int layer)
{
    if (has_water(ground(g_tiles[y][x], layer))) {
        int top = DAT_0095c8b8[layer][y][x];
        int water = g_water_height[y][x] & 0x1fff;
        return top < water ? water : top;
    }
    return DAT_0095c8b8[layer][y][x];
}

extern "C" int __stdcall FUN_004a2f70(int x, int y, int layer)
{
    if (has_water(ground(g_tiles[y][x], layer))) {
        int top = DAT_0095c8b8[layer][y][x];
        int water = g_water_height[y][x] & 0x1fff;
        return higher(top, water);
    }
    return DAT_0095c8b8[layer][y][x];
}

// Whether a point is under what's at its tile; there also whether something
// stands on it, a building does, and with a, whether the point's close above
extern "C" int __stdcall FUN_004a45a0(int x, int y, int layer, int height, int a, int *occupied,
                                      int *building, int *close)
{
    height &= 0x1fff;
    *occupied = (g_tiles[y][x] >> (layer * 3 + 12) & 7) != 0;
    *building = ground(g_tiles[y][x], layer) == 5;
    if (a) {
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
        if (old->flags & 1)
            old->FUN_006ffb80();
        old->deleting_destructor(1);
    }
}

// Where something stands, by tile
extern "C" WORD DAT_007e80a0[256][256];

// Whether anything's on a tile's layer, or something stands on the tile
static __forceinline int is_taken(int x, int y, int layer)
{
    return (g_tiles[y][x] >> (layer * 3 + 12) & 7) != 0
        || (layer == 0 && (g_tiles[y][x] & 0xf) == 5) || DAT_007e80a0[y][x] != 0;
}

// Another building than the one found so far, if that's one with a bit of 0x300 in its +0x54
#define HOLD_FIRST(out, object)                                                 \
    if (!*(out))                                                                \
        take(*(out), object);                                                   \
    else if (((*(out))->class_bits() & OBJECT_SCENERY) == OBJECT_SCENERY                          \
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
    if (FUN_004a45a0(x, y, layer, height, a, &occupied, &building, &close)) {
        if (building) {
            CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
            int i = -1;
            while (List<ByDeleting>::next_live(cell, i)) {
                take(object, ((MapObject *)cell->elements[i])->vehicle());
                if (!object->FUN_00546c50_s302()
                    || (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46()))
                    continue;
                if (object->field_54) {
                    at.assign(&object->position);
                    if (at.tile_x() == x && at.tile_y() == y && at.layer() == layer) {
                        HOLD_FIRST(out, object)
                    }
                } else if (object->FUN_005487b0(x, y, layer)) {
                    HOLD_FIRST(out, object)
                }
            }
        } else if (occupied) {
            CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
            int i = -1;
            while (List<ByDestructor>::next_live(cell, i)) {
                take(object, ((MapObject *)cell->elements[i])->vehicle());
                if (!object->FUN_00546c50_s302()
                    || (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46()))
                    continue;
                if (object->field_54) {
                    at.copy(object->position);
                    if (at.tile_x() == x && at.tile_y() == y && at.layer() == layer) {
                        take(*out, object);
                        break;
                    }
                } else if (object->FUN_005487b0(x, y, layer)) {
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
    if (aimed || DAT_007e80a0[y][x]) {
        CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live(cell, i)) {
            take(object, ((MapObject *)cell->elements[i])->vehicle());
            if (!(aimed && object == target)
                && (!object->FUN_0049bd90_s45() || object->FUN_0049bd90_s46() || object == by))
                continue;
            object->FUN_00477770(0, &at);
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

extern "C" int __stdcall FUN_004a3020(const Position *position, CountedObject **out,
                                      CountedObject *by, int a)
{
    clear(*out, DAT_00732110);
    return meet(position, out, 0, 0, by, a);
}

// The same for one that follows its target
extern "C" int __stdcall FUN_004a3aa0(const Position *position, CountedObject **out,
                                      CountedObject *target, CountedObject *by, int a)
{
    return meet(position, out, 1, target, by, a);
}

// What a vehicle laid on a tile, held, or none
extern "C" int __stdcall FUN_00498770(int x, int y, int layer, Mine **out)
{
    if (!(DAT_008080a0[y][x] & 8 << layer)) {
        clear(*out, DAT_00731620);
        return 0;
    }
    CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int i = -1;
    while (List<Inline>::next_live(cell, i)) {
        Mine *object =
            (Mine *)(CountedObject *)((MapObject *)cell->elements[i])->vehicle();
        if ((object->class_bits() & OBJECT_MINE) == OBJECT_MINE) {
            Position position(&object->position);
            if (position.tile_x() == x && position.tile_y() == y && position.layer() == layer) {
                take(*out, object);
                return 1;
            }
        }
    }
    clear(*out, DAT_00731620);
    return 0;
}

// The same, one of these players'
extern "C" int __stdcall FUN_004989d0(int x, int y, int layer, WORD players, Mine **out)
{
    if (!(DAT_008080a0[y][x] & 8 << layer)) {
        clear(*out, DAT_00731620);
        return 0;
    }
    CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int i = -1;
    while (List<Inline>::next_live(cell, i)) {
        Mine *object =
            (Mine *)(CountedObject *)((MapObject *)cell->elements[i])->vehicle();
        if ((object->class_bits() & OBJECT_MINE) == OBJECT_MINE
            && object->field_68->player->player_bit & players) {
            Position position(&object->position);
            if (position.tile_x() == x && position.tile_y() == y && position.layer() == layer) {
                take(*out, object);
                return 1;
            }
        }
    }
    clear(*out, DAT_00731620);
    return 0;
}

// --- what they do where they hit -------------------------------------------------

static __forceinline MapObject *on_map(CountedObject *object)
{
    return (MapObject *)object;
}

static __forceinline CActive *shooter(Shot *shot)
{
    return (CActive *)shot->field_b8;
}

static __forceinline int way_between(const Position &a, const Position &b)
{
    return length_of(magnitude(a.x - b.x), magnitude(a.y - b.y),
                     magnitude(a.z - b.z));
}

// Seen by the players that see the shot, too
static __forceinline void seen_with(PlacedObject *object, Shot *shot)
{
    object->set_seen_by(object->FUN_00477df0() | shot->FUN_00477df0());
}

// What a vehicle laid near a point, if anything, hit too
#define HIT_LAID(position_, laid)                                               \
    {                                                                           \
        if (FUN_00498770((position_).tile_x(), (position_).tile_y(), (position_).layer(), &laid) \
            && length_of(magnitude((position_).x - laid->position.x),            \
                         magnitude((position_).y - laid->position.y),            \
                         magnitude((position_).z - laid->position.z)) < 0x80) {            \
            int held;                                                           \
            seen_with(laid, this);                                              \
            laid->FUN_004778c0(this, &(position_), -1, field_10c, values()->field_80, &held, 1); \
        }                                                                       \
    }

int Shot::FUN_0049ca20(const Position *position)
{
    target_position.copy(*position);
    clear(target, DAT_00732110);
    switch (shot_kind) {
    case 1:
    case 2:
    case 3:
    case 15: {
        field_100 = 1;
        FUN_004a47d0(0, by_value(target_position), 0);
        Mine *laid = 0;
        HIT_LAID(target_position, laid)
        let_go(laid);
        break;
    }
    case 4:
    case 5:
        FUN_0049d8b0(&target_position);
        break;
    case 6:
    case 9:
        field_78 = 1;
        FUN_0049bda0(shot_kind);
        FUN_004a20d0();
        break;
    case 7:
    case 14:
        FUN_004a2b90();
        break;
    case 10:
        FUN_004a27c0();
        break;
    case 16:
        FUN_004a1d80();
        break;
    case 12:
    case 13:
        FUN_004a1a00();
        break;
    }
    return 1;
}

// Shot at where a part of an object is, and the object kept
#define SHOOT_AT(object, part)                                                  \
    {                                                                           \
        Position position(0, 0, 0);                                             \
        on_map(object)->FUN_00477770((BYTE)part, &position);                    \
        FUN_0049ca20(&position);                                                \
        take(target, object);                                                   \
    }

int Shot::FUN_0049cd60(CountedObject *object, int part)
{
    field_b4 = part;
    switch (shot_kind) {
    case 4:
    case 5:
        on_map(object)->FUN_00477770((BYTE)part, &target_position);
        FUN_0049d6c0(object, &target_position);
        break;
    case 6:
        if (field_78 == 1)
            SHOOT_AT(object, part)
        else {
            take(target, object);
            on_map(object)->FUN_00477770(field_b4, &target_position);
            switch (field_78) {
            case 4:
            default:
                field_7c = 1;
                FUN_004a25c0();
                break;
            case 3:
                field_7c = 4;
                FUN_004a25c0();
                break;
            case 2:
                field_7c = 8;
                FUN_004a25c0();
                break;
            }
        }
        break;
    case 9:
        take(target, object);
        on_map(object)->FUN_00477770(field_b4, &target_position);
        FUN_004a25c0();
        break;
    default:
        SHOOT_AT(object, part)
        break;
    }
    if (values()->field_68 && shot_kind != 7) {
        field_134 = on_map(object)->FUN_00547ac0_s17(this);
        if (field_134 & 2)
            field_134 = 0;
    }
    return 1;
}

int Shot::FUN_0049cfe0(CountedObject *object, const Position *position, BYTE part,
                       int a)
{
    Position at(0, 0, 0);
    field_b4 = part;
    take(target, object);
    on_map(object)->FUN_00477770(field_b4, &at);
    int there = 1;
    if ((target->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING
        && way_between(at, *position) > 0x100) {
        there = 0;
        target_position.copy(*position);
    } else
        target_position.copy(at);
    if (a) {
        if (there) {
            int x, y;
            int across = target_position.x - this->position.x;
            int along = target_position.y - this->position.y;
            field_104 = 0x80;
            int heading = angle_of(across, along);
            part_of(g_sines[heading & 0xff], field_104, &x);
            part_of(g_cosines[heading & 0xff], field_104, &y);
            target_position.x -= x;
            target_position.y += y;
        } else
            field_104 = length_of(magnitude(at.x - target_position.x),
                                  magnitude(at.y - target_position.y));
        field_100 = 2;
        return 1;
    }
    field_100 = 1;
    return 1;
}

void Shot::FUN_0049d4c0()
{
    if (target) {
        if (field_100 == 2) {
            on_map(target)->FUN_00477770(field_b4, &target_position);
            int x, y;
            int across = target_position.x - position.x;
            int along = target_position.y - position.y;
            int heading = angle_of(across, along);
            part_of(g_sines[heading & 0xff], field_104, &x);
            part_of(g_cosines[heading & 0xff], field_104, &y);
            target_position.x -= x;
            target_position.y += y;
            return;
        }
        on_map(target)->FUN_00477770(field_b4, &target_position);
    }
}

int Shot::FUN_0049d6c0(CountedObject *object, const Position *position)
{
    if (object && object->flags & 2) {
        if (shot_kind != 4 && shot_kind != 5 && target && target != object && field_b8)
            shooter(this)->FUN_00410b20((signed char)field_c0, target, object);
        int held = 0;
        if (on_map(object)->FUN_004778c0(this, position, object == target ? field_b4 : -1,
                                         field_10c, values()->field_80, &held, 1)
            && field_b8)
            shooter(this)->FUN_004109a0((CActive *)object);
        FUN_004a47d0(object, by_value(*position), held);
        FUN_00476a20(0);
        return 1;
    }
    FUN_0049d8b0(position);
    return 1;
}

int Shot::FUN_0049d7b0(int amount)
{
    int gone;
    if (!field_80) {
        gone = on_map(target)->FUN_004778c0(this, &target_position, field_b4, amount,
                                            values()->field_80, &amount, 1);
        if (gone && field_b8)
            shooter(this)->FUN_004109a0((CActive *)target);
        FUN_004a47d0(((Type_00537590 *)&target)->get(), by_value(target_position), amount);
        field_80 = 1;
        return gone;
    }
    gone = on_map(target)->FUN_004778c0(this, &target_position, field_b4, amount, values()->field_80,
                                        &amount, 0);
    if (gone && field_b8)
        shooter(this)->FUN_004109a0((CActive *)target);
    return gone;
}

int Shot::FUN_0049d8b0(const Position *position)
{
    ticks_left = -1;
    FUN_004a47d0(0, by_value(*position), 0);
    Mine *laid = 0;
    HIT_LAID(*position, laid)
    FUN_00476a20(0);
    let_go(laid);
    return 0;
}

// --- in a tick -------------------------------------------------------------------

void Shot::FUN_0049e570()
{
    if (--ticks_left <= 0) {
        if (field_84 < field_10c && target && target->flags & 2)
            FUN_0049d7b0(field_10c - field_84);
        FUN_00476a20(0);
        return;
    }
    if (!field_81) {
        field_81 = 4;
        if (target) {
            if (target->flags & 2) {
                if (field_84 < field_10c) {
                    FUN_0049d7b0(field_88);
                    field_84 += field_88;
                }
            } else {
                clear(target, DAT_00732110);
                field_81 = 0xff;
            }
        }
    } else
        field_81--;
}

// --- what it leaves --------------------------------------------------------------

// The game's random numbers for the marks, 15 bits
static __forceinline int mark_random()
{
    DAT_00757138 = DAT_00757138 * 0x343fd + 0x269ec3;
    return DAT_00757138 >> 16 & 0x7fff;
}

// How high the ground or the water is under a point; its tunnels' is one height
static __forceinline int ground_at(const Type_0042cb30 &position)
{
    if (position.field_4 & 0xe000)
        return 0x800;
    int x = position.field_0 >> 8;
    int y = position.field_2 >> 8;
    return higher(g_ground_height[y][x], g_water_height[y][x] & 0x1fff);
}

// The level its shooter's player is in, or none
static __forceinline Level *level_of(Shot *shot)
{
    return shot->field_b8 ? on_map(shot->field_b8)->player_part()->get_level() : 0;
}

void Shot::FUN_004a47d0(CountedObject *object, Type_0042cb30 position, int shield)
{
    int longer = 0;
    if (values()->field_8c == -1)
        return;
    if (shot_kind == 4 || shot_kind == 5)
        longer = (length_of(magnitude(this->position.x - position.field_0),
                            magnitude(this->position.y - position.field_2)) >> 8) * 2;
    if (field_80) {
        int number = mark_random();
        position.field_0 += (number & 0x3f) - 0x1f;
        position.field_2 += (number & 0x3f) - 0x1f;
        longer += (number & 7) + 2;
    }
    if (values()->field_54 == 17 && (position.field_4 & 0xe000) == 0x2000) {
        // from the first tunnels up to the surface
        int x = position.field_0 >> 8;
        int y = position.field_2 >> 8;
        position.field_4 = higher(g_ground_height[y][x], g_water_height[y][x] & 0x1fff) + 0x20;
    }
    int which;
    if (object) {
        if (shield) {
            if (!field_80)
                put_hit_mark(object, (Position *)&position, &heading);
            return;
        }
        which = 3;
    }
    Angles facing;
    facing.heading = heading;
    facing.field_1 = 0;
    facing.field_2 = 0;
    int ground_height = ground_at(position);
    int height = position.field_4 & 0x1fff;
    if (!object) {
        if (height > ground_height + 0x20)
            which = 2;
        else
            which = (DAT_0073a894
                     & 1 << ground(g_tiles[position.field_2 >> 8][position.field_0 >> 8],
                                   position.field_4 >> 13)) != 0;
    }
    if (height < ground_height && ground_height - height < 0x17d)
        position.field_4 = (position.field_4 & 0xe000) + ground_height + 12;
    WORD players = FUN_00477df0();
    int entry = values()->field_8c;
    if ((g_parameters.values_by_id(entry)->word & 0x20401) == 0x20401) {
        GroundMark *mark = (GroundMark *)FUN_0045ff50(sizeof(GroundMark));
        mark = mark ? mark->construct() : 0;
        mark->make_from_entry((entry & 0xffff0000) + which);
        mark->set_seen_by(players);
        mark->ticks_left += longer;
        mark->place_at((Position *)&position, &facing.heading, 1);
        mark->FUN_0045ebd0();
        let_go(mark);
        return;
    }
    Class_00732c88 *steps = (Class_00732c88 *)FUN_00460ff0(sizeof(Class_00732c88));
    steps = steps ? steps->FUN_004b7cd0() : 0;
    Level *level = level_of(this);
    steps->FUN_004b7d30(values()->field_8c, level, (Position *)&position, &facing, players);
    let_go(steps);
}

void Shot::put_hit_mark(CountedObject *object, Position *position,
                        const BYTE *angles)
{
    if (values()->field_8c == -1
        || (g_parameters.values_by_id(values()->field_8c)->word & 0x20401) != 0x20401)
        return;
    BYTE facing[3];
    facing[0] = 0;
    facing[1] = 0;
    facing[2] = 0;
    if (object) {
        Position slot(0, 0, 0);
        WORD x = on_map(object)->position.x;
        WORD y = on_map(object)->position.y;
        on_map(object)->mesh->FUN_005f0030(0x2d, on_map(object)->heading, &slot);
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
        float out = object && (object->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING ? 48.0f
            : 32.0f;
        int x, y;
        nearest(g_sines[facing[0]] * out, &x);
        nearest(g_cosines[facing[0]] * out, &y);
        position->x += x;
        position->y -= y;
    }
    int entry = values()->field_8c;
    Class_0072fed8 *made = (Class_0072fed8 *)FUN_004601b0(sizeof(Class_0072fed8));
    Class_0072fed8 *mark = made ? made->construct() : 0;
    mark->make_from_entry((entry & 0xffff0000) + 4);
    mark->set_seen_by(FUN_00477df0());
    mark->place_at(position, facing, 1);
    mark->FUN_0045f830(on_map(object), 0);
    mark->FUN_0045ebd0();
    let_go(mark);
}

// The harm a wave does to one of those it reaches: less by how far it is
#define HIT_ONE(element, reach)                                                 \
    {                                                                           \
        int held = 0;                                                           \
        if ((element)->field_0->flags & 2) {                                    \
            Position at(0, 0, 0);                                               \
            Angles facing;                                                      \
            facing.heading = 0;                                                 \
            facing.field_1 = 0;                                                 \
            facing.field_2 = 0;                                                 \
            int part = on_map((element)->field_0)->FUN_004777d0(&position, &at); \
            if (on_map((element)->field_0)                                      \
                    ->FUN_004778c0(this, &at, part,                             \
                                   (reach - (element)->field_4) * field_10c / reach, \
                                   values()->field_80, &held, 1)                \
                && field_b8)                                                    \
                shooter(this)->FUN_004109a0((CActive *)(element)->field_0);        \
            if (held)                                                           \
                put_hit_mark((element)->field_0, &at, &facing.heading);         \
        }                                                                       \
    }

// One of the objects it holds let go of, by its destructor or inline
static __forceinline void close_gap(Class_00732640 *array, int index)
{
    int left = array->count - (index + 1);
    if (left)
        memcpy(&array->elements[index], &array->elements[index + 1], left * sizeof(ObjectDistance));
    array->count--;
}

void Shot::spread_blast()
{
    if (ticks_left-- <= 0) {
        FUN_00476a20(0);
        return;
    }
    field_a4 += 0x40;
    int reach = values()->field_7c << 8;
    int i;
    for (i = field_8c.count - 1; i >= 0; i--) {
        ObjectDistance *element = &field_8c.elements[i];
        if (element->field_4 >= field_a4)
            break;
        HIT_ONE(element, reach)
        FUN_00497010(&field_8c.elements[i].field_0);
        close_gap(&field_8c, i);
    }
    if (ticks_left == 0 && field_8c.count > 0) {
        for (i = field_8c.count - 1; i >= 0; i--) {
            ObjectDistance *element = &field_8c.elements[i];
            HIT_ONE(element, reach)
            let_go(field_8c.elements[i].field_0);
            close_gap(&field_8c, i);
        }
    }
}

// Whether it's one of those down, which a shot of the kinds 8 and 11 leaves alone
static __forceinline int is_away(MapObject *object)
{
    return object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46();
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
static __forceinline void add_with_distance(Class_00732640 *array, CountedObject *object, int distance)
{
    int index = array->count;
    array->FUN_004a53a0(index + 1, -1, 1);
    ObjectDistance *element = &array->elements[index];
    share_object(element->field_0, object);
    element->field_4 = distance;
}

// The farthest first: 0x4a5610, inline
static __forceinline void sort_all(Class_00732640 *array)
{
    int to = array->count - 1;
    if (array->count != 0) {
        int first = 0;
        int end = to;
        ObjectDistance middle(array->elements[to / 2]);
        if (first < to) {
            do {
                while (array->field_14(&array->elements[first], &middle))
                    first++;
                while (array->field_14(&middle, &array->elements[to]))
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
                array->FUN_004a5610(0, to);
            if (first < end)
                array->FUN_004a5610(first, end);
        }
    }
}

void Shot::FUN_004a1030()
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
                if ((building->class_bits() & OBJECT_BUILDING) == OBJECT_BUILDING
                    && building->building_kind == BUILDING_SDI_DEFENCE) {
                    if (field_b8) {
                        WORD own = field_b8->player_part()->player->player_bit;
                        if (own == building->player_part()->player->player_bit)
                            continue;
                    }
                    if (found.array()->index_of(building) == -1) {
                        found.array()->insert(building);
                        building->FUN_004285a0(this);
                    }
                }
            }
        }
    if (target && values()->field_68) {
        field_134 = on_map(target)->FUN_00547ac0_s17(this);
        if (field_134 & 2)
            field_134 = 0;
    }
}

// --- set going -------------------------------------------------------------------

void Shot::FUN_004a5060()
{
    if (values()->field_24 != -1) {
        PuffSource *made = (PuffSource *)allocate_effect(sizeof(PuffSource));
        made = made ? made->construct() : 0;
        let_go(field_130);
        field_130 = made;
        int entry = values()->field_24;
        made->make_from_entry(entry);
        PuffSource *effect = field_130;
        effect->set_seen_by(FUN_00477df0());
        field_130->place_at(&position, &heading, 1);
        field_130->FUN_005460f0();
    }
}

// How far it is to the point it's shot at, the layers left out
static __forceinline int way_of(Shot *shot)
{
    return length_of(magnitude(shot->position.x - shot->target_position.x),
                     magnitude(shot->position.y - shot->target_position.y),
                     magnitude((shot->position.z & 0x1fff) - (shot->target_position.z & 0x1fff)));
}

void Shot::FUN_004a1a00()
{
    int ticks = (unsigned)way_of(this) / values()->field_6c;
    if (!ticks)
        ticks++;
    field_d4 = position.x << 8;
    field_d8 = position.y << 8;
    field_dc = position.z << 8;
    int x = target_position.x - position.x;
    int y = target_position.y - position.y;
    int z = (target_position.z & 0x1fff) - (position.z & 0x1fff);
    heading = angle_of(x, y);
    field_2b = slope_of(z, length_of(magnitude(x), magnitude(y)));
    field_e0 = x * 256 / ticks;
    field_e4 = y * 256 / ticks;
    field_e8 = z * 256 / ticks;
    FUN_004a5060();
}

void Shot::FUN_004a1d80()
{
    int ticks = (unsigned)way_of(this) / values()->field_6c;
    if (!ticks)
        ticks++;
    int x = target_position.x - position.x;
    int y = target_position.y - position.y;
    int z = (target_position.z & 0x1fff) - (position.z & 0x1fff);
    heading = angle_of(x, y);
    field_2b = slope_of(z, length_of(magnitude(x), magnitude(y)));
    field_e0 = x / ticks;
    field_e4 = y / ticks;
    field_e8 = z / ticks;
    FUN_004a5060();
}

// Which way it turns to a heading: the shorter
static __forceinline void turn_way(Shot *shot, int heading)
{
    heading = (heading & 0xff) << 16;
    if (shot->field_c4 < heading) {
        if (heading - shot->field_c4 >= 0x800000)
            shot->field_fc = -shot->field_cc;
        else
            shot->field_fc = shot->field_cc;
    } else {
        if (shot->field_c4 - heading < 0x800000)
            shot->field_fc = -shot->field_cc;
        else
            shot->field_fc = shot->field_cc;
    }
}

void Shot::FUN_004a20d0()
{
    field_100 = 1;
    field_c4 = heading << 16;
    field_c8 = (signed char)field_2b << 16;
    int x = target_position.x - position.x;
    int y = target_position.y - position.y;
    turn_way(this, angle_of(x, y));
    field_d4 = position.x << 8;
    field_d8 = position.y << 8;
    field_dc = position.z << 8;
    FUN_004a22e0();
    field_108 = field_104;
    FUN_004a5060();
}

void Shot::FUN_004a25c0()
{
    field_c4 = heading << 16;
    field_c8 = (signed char)field_2b << 16;
    int x = target_position.x - position.x;
    int y = target_position.y - position.y;
    turn_way(this, angle_of(x, y));
    field_d4 = position.x << 8;
    field_d8 = position.y << 8;
    field_dc = position.z << 8;
    FUN_004a22e0();
    FUN_004a5060();
}

void Shot::FUN_004a22e0()
{
    field_104 = way_of(this);
    int far_off = length_of(magnitude(position.x - target_position.x),
                            magnitude(position.y - target_position.y));
    int z = (target_position.z & 0x1fff) - (position.z & 0x1fff);
    int slope = slope_of(z, far_off);
    int turn = field_c8 - (slope << 16);
    int ticks = (unsigned)field_104 / values()->field_6c;
    if (!ticks)
        ticks++;
    field_f8 = turn * 2 / ticks;
    if (magnitude(field_f8) > field_d0)
        field_f8 = field_f8 < 0 ? -field_d0 : field_d0;
    field_f0 = (field_104 << 8) / ticks;
    field_ec = (far_off << 8) / ticks;
    field_e0 = (target_position.x - position.x) * 256 / ticks;
    field_e4 = (target_position.y - position.y) * 256 / ticks;
    if (magnitude(turn >> 16) <= 2) {
        field_f8 = 0;
        field_f4 = 1;
        field_e8 = z * 256 / ticks;
        field_c8 = slope << 16;
    } else
        field_f4 = 0;
}

void Shot::FUN_004a27c0()
{
    int x = target_position.x - position.x;
    int y = target_position.y - position.y;
    heading = angle_of(x, y);
    field_c8 = (signed char)field_2b << 16;
    field_d4 = position.x << 8;
    field_d8 = position.y << 8;
    field_dc = position.z << 8;
    field_104 = way_of(this);
    int far_off = length_of(magnitude(position.x - target_position.x),
                            magnitude(position.y - target_position.y));
    int slope = slope_of((target_position.z & 0x1fff) - (position.z & 0x1fff), far_off);
    int turn = field_c8 - (slope << 16);
    int ticks = (unsigned)field_104 / values()->field_6c;
    if (!ticks)
        ticks++;
    field_f8 = turn * 2 / ticks;
    field_f0 = (field_104 << 8) / ticks;
    field_ec = (far_off << 8) / ticks;
    field_e0 = x * 256 / ticks;
    field_e4 = y * 256 / ticks;
    FUN_004a5060();
}

// How far along it is to go up so much on a slope
static __forceinline void along_for(int up, BYTE slope, int *at)
{
    nearest(up / DAT_00a69500[slope], at);
}

void Shot::FUN_004a2b90()
{
    int x = target_position.x - position.x;
    int y = target_position.y - position.y;
    heading = angle_of(x, y);
    if (field_2b < 0x2c)
        field_2b = 0x2c;
    field_124 = (position.z & 0x1fff) + 0x1000;
    if (field_124 >= 0x1f00)
        field_124 = 0x1f00;
    if (field_2b < 0x40) {
        int far_off = length_of(magnitude(position.x - target_position.x),
                                magnitude(position.y - target_position.y));
        int along;
        along_for(field_124 - (position.z & 0x1fff), field_2b, &along);
        far_off -= 0x100;
        if (along > far_off) {
            int up = field_124 - (position.z & 0x1fff);
            field_2b = slope_of(up, far_off);
            if (field_2b > 0)
                along_for(up, field_2b, &along);
            else
                along = 0;
        }
        part_of(g_sines[field_2b], values()->field_6c, &field_e8);
        part_of(g_cosines[field_2b], values()->field_6c, &along);
        part_of(g_sines[heading], along, &field_e0);
        nearest(-(g_cosines[heading] * along), &field_e4);
    } else {
        field_e0 = 0;
        field_e4 = 0;
        field_e8 = values()->field_6c;
    }
    if (shot_kind != 7)
        field_120 = 30;
    else
        field_120 = 0;
    field_100 = 4;
    field_128 = 0;
    FUN_004a5060();
}

Shot *Shot::construct()
{
    TimedEffect::construct();
    Class_00732640 *objects = &field_8c;
    objects->FUN_004a5320();
    objects->field_14 = FUN_004a5300;
    *(const Vftable **)objects = &Class_00732640::vftable;
    target_position.copy(Position(0, 0, 0));
    target = 0;
    field_b8 = 0;
    field_118.copy(Position(0, 0, 0));
    field_130 = 0;
    *(const Vftable **)this = &Shot::vftable;
    field_80 = 0;
    field_81 = 0;
    field_84 = 0;
    field_88 = 0;
    field_7c = 0;
    target_position.copy(Position(0, 0, 0));
    clear(target, DAT_00732110);
    field_b4 = 0xff;
    clear(field_b8, DAT_00732110);
    field_f4 = 0;
    field_bc = 0;
    field_c0 = 0xff;
    field_120 = 0;
    field_104 = 0;
    field_134 = 0;
    return this;
}

int Shot::FUN_004a5040(Shot *, const Position *, int, int, int, int *held,
                       int)
{
    *held = 0;
    FUN_00476a20(0);
    return 1;
}

// --- saved -----------------------------------------------------------------------

int Shot::FUN_0049c210(Stream *stream)
{
    if (!FUN_0045c350(stream))
        return 0;
    read_value(stream, shot_kind);
    read_value(stream, field_78);
    FUN_0049bda0(shot_kind);
    read_value(stream, field_7c);
    read_value(stream, field_80);
    read_value(stream, field_81);
    read_value(stream, field_84);
    read_value(stream, field_88);
    if (!field_8c.FUN_004a5120(stream))
        stream->status = STATUS_MISUSE;
    read_value(stream, field_a4);
    read_position(stream, target_position);
    read_object(stream, target);
    read_value(stream, field_b4);
    read_object(stream, field_b8);
    read_value(stream, field_bc);
    read_value(stream, field_c0);
    read_value(stream, field_c4);
    read_value(stream, field_c8);
    read_value(stream, field_cc);
    read_value(stream, field_d0);
    read_value(stream, field_d4);
    read_value(stream, field_d8);
    read_value(stream, field_dc);
    read_value(stream, field_e0);
    read_value(stream, field_e4);
    read_value(stream, field_e8);
    read_value(stream, field_ec);
    read_value(stream, field_f0);
    read_value(stream, field_f4);
    read_value(stream, field_f8);
    read_value(stream, field_fc);
    read_value(stream, field_100);
    read_value(stream, field_104);
    read_value(stream, field_108);
    read_value(stream, field_10c);
    read_value(stream, field_110);
    read_value(stream, field_114);
    read_position(stream, field_118);
    read_value(stream, field_120);
    read_value(stream, field_124);
    read_value(stream, field_128);
    read_value(stream, field_12c);
    read_object(stream, field_130);
    read_value(stream, field_134);
    return 1;
}

static __forceinline void write_object(Stream *stream, CountedObject *object)
{
    stream->write_object(object);
}

int Shot::FUN_0049c600(Stream *stream)
{
    if (!FUN_0045c3a0(stream))
        return 0;
    write_value(stream, shot_kind);
    write_value(stream, field_78);
    write_value(stream, field_7c);
    write_value(stream, field_80);
    write_value(stream, field_81);
    write_value(stream, field_84);
    write_value(stream, field_88);
    if (!field_8c.FUN_00415930(stream))
        stream->status = STATUS_MISUSE;
    write_value(stream, field_a4);
    write_position(stream, target_position);
    write_object(stream, target);
    write_value(stream, field_b4);
    write_object(stream, field_b8);
    write_value(stream, field_bc);
    write_value(stream, field_c0);
    write_value(stream, field_c4);
    write_value(stream, field_c8);
    write_value(stream, field_cc);
    write_value(stream, field_d0);
    write_value(stream, field_d4);
    write_value(stream, field_d8);
    write_value(stream, field_dc);
    write_value(stream, field_e0);
    write_value(stream, field_e4);
    write_value(stream, field_e8);
    write_value(stream, field_ec);
    write_value(stream, field_f0);
    write_value(stream, field_f4);
    write_value(stream, field_f8);
    write_value(stream, field_fc);
    write_value(stream, field_100);
    write_value(stream, field_104);
    write_value(stream, field_108);
    write_value(stream, field_10c);
    write_value(stream, field_110);
    write_value(stream, field_114);
    write_position(stream, field_118);
    write_value(stream, field_120);
    write_value(stream, field_124);
    write_value(stream, field_128);
    write_value(stream, field_12c);
    write_object(stream, field_130);
    write_value(stream, field_134);
    return 1;
}

// --- flying ----------------------------------------------------------------------

// What it does where it is: to all around it, or to what it met there, if anything
#define BURST(position, met)                                                    \
    {                                                                           \
        if (!values()->field_78) {                                              \
            if (!met)                                                           \
                FUN_0049d8b0(position);                                         \
            else                                                                \
                FUN_0049d6c0(met, position);                                    \
        } else                                                                  \
            hit_in_reach(position);                                             \
    }

// Moved, and what goes with it
#define MOVE_TO(to, angles)                                                     \
    {                                                                           \
        place_at(&to, angles, 3);                                               \
        if (field_130)                                                          \
            field_130->FUN_00545fb0(here, 0);                                   \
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

#define AT_POINT FUN_004a3020(&to, &met, field_b8, 1)

// What it's after asked again whether it's drawn off (its slot 17), while it is
#define ASK_TARGET()                                                            \
    if (field_134 && target) {                                                  \
        field_134 = on_map(target)->FUN_00547ac0_s17(this);                     \
        if (field_134 & 2)                                                      \
            field_134 = 0;                                                      \
    }

// Looked at what's where it goes to on each new half of a tile, and on every
// tick while it's close to something: it goes on, or bursts there
#define FLY(to, angles, x, y, z, WHAT, FIRST, SECOND)                           \
    FLY_AFTER(;, to, angles, x, y, z, WHAT, FIRST, SECOND)
#define FLY_ASKING(to, angles, x, y, z, WHAT, FIRST, SECOND)                    \
    FLY_AFTER(ASK_TARGET(), to, angles, x, y, z, WHAT, FIRST, SECOND)
#define FLY_AFTER(BEFORE, to, angles, x, y, z, WHAT, FIRST, SECOND)             \
    {                                                                           \
        if (FAR_FROM(to, x, y, z) || field_12c) {                               \
            BEFORE                                                              \
            CountedObject *met = 0;                                             \
            switch (WHAT) {                                                     \
            case 0:                                                             \
                field_12c = 0;                                                  \
                break;                                                          \
            case 1:                                                             \
            case 2:                                                             \
                field_12c = 1;                                                  \
                break;                                                          \
            case 3:                                                             \
                if (met && field_b8 && met != target) {                         \
                    if ((met->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE              \
                        && in_one_part(FIRST, SECOND))                          \
                        break;                                                  \
                    if (met == field_b8)                                        \
                        break;                                                  \
                }                                                               \
                place_at(&to, angles, 3);                                       \
                BURST(here, met)                                                \
                let_go(met);                                                    \
                return;                                                         \
            case 4:                                                             \
                FUN_00476a20(0);                                                \
                let_go(met);                                                    \
                return;                                                         \
            }                                                                   \
            let_go(met);                                                        \
        }                                                                       \
        MOVE_TO(to, angles)                                                     \
    }

void Shot::FUN_004a1710()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            hit_in_reach(here);
        return;
    }
    WORD x = here->x;
    WORD y = here->y;
    WORD z = here->z;
    field_d4 += field_e0;
    field_d8 += field_e4;
    field_dc += field_e8;
    Position to((WORD)(field_d4 >> 8), (WORD)(field_d8 >> 8), (WORD)(field_dc >> 8));
    if ((short)to.z < 0)
        to.z = 0;
    FLY(to, &heading, x, y, z, AT_POINT, met, field_b8)
}

// Falling on the way it goes along the ground: what it goes up by its slope
static __forceinline void dive(Shot *shot, BYTE slope, BYTE *angles)
{
    shot->field_d4 += shot->field_e0;
    shot->field_d8 += shot->field_e4;
    part_of(g_sines[slope], shot->field_f0, &shot->field_e8);
    shot->field_dc += shot->field_e8;
    angles[1] = slope_of(shot->field_e8, shot->field_ec);
}

void Shot::FUN_004a0090()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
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
    field_c8 -= field_f8;
    BYTE slope = (BYTE)(field_c8 >> 16);
    if ((signed char)slope < -0x20)
        field_f8 = 0;
    dive(this, slope, angles);
    Position to((WORD)(field_d4 >> 8), (WORD)(field_d8 >> 8), (WORD)(field_dc >> 8));
    if ((short)to.z < 0)
        to.z = 0;
    FLY(to, angles, x, y, z, AT_POINT, met, field_b8)
}

void Shot::FUN_004a0490()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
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
    field_c8 -= field_f8;
    BYTE slope = (BYTE)(field_c8 >> 16);
    if ((signed char)slope < -0x40) {
        slope = 0xc0;
        field_c8 = 0xc00000;
        field_f8 = 0;
    }
    dive(this, slope, angles);
    Position to((WORD)(field_d4 >> 8), (WORD)(field_d8 >> 8), (WORD)(field_dc >> 8));
    if ((short)to.z < 0)
        to.z = 0;
    if (position.layer() == 0 && to.z > 0x1f7f)
        to.z = 0x1f7f;
    FLY(to, angles, x, y, z, AT_POINT, field_b8, met)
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
    unsigned left = heading - shot->field_c4;
    if (left & 0x800000)
        left |= 0xff000000;
    return magnitude((int)left) < magnitude(shot->field_fc);
}

// Turned to a heading by a tick's share, the shorter way
static __forceinline void turn_to(Shot *shot, int heading)
{
    turn_way(shot, heading);
    heading = (heading & 0xff) << 16;
    if (is_near(shot, heading))
        shot->field_c4 = heading;
    else
        shot->field_c4 = (shot->field_c4 + shot->field_fc) & 0xffffff;
}

// Moved by a tick on its heading and its slope
static __forceinline void go_ahead(Shot *shot, BYTE *angles)
{
    BYTE heading = (BYTE)(shot->field_c4 >> 16);
    shot->field_c8 -= shot->field_f8;
    BYTE slope = (BYTE)(shot->field_c8 >> 16);
    shot->field_d4 += part_of(g_sines[heading], shot->field_ec);
    shot->field_d8 -= part_of(g_cosines[heading], shot->field_ec);
    if (!shot->field_f4) {
        int up = part_of(g_sines[slope], shot->field_f0);
        shot->field_dc += up;
        slope = slope_of(up, shot->field_ec);
    } else
        shot->field_dc += shot->field_e8;
    angles[0] = heading;
    angles[1] = slope;
}

void Shot::FUN_0049e6c0()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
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
    switch (field_100) {
    case 1: {
        // turning to where it's shot at
        int heading = (angle_of(target_position.x - here->x,
                                target_position.y - here->y) & 0xff) << 16;
        if (is_near(this, heading)) {
            field_c4 = heading;
            field_100 = 2;
            FUN_004a22e0();
        } else
            field_c4 = (field_c4 + field_fc) & 0xffffff;
        go_ahead(this, angles);
        to.x = field_d4 >> 8;
        to.y = field_d8 >> 8;
        to.z = field_dc >> 8;
        if ((short)to.z < 0)
            to.z = 0;
        field_104 -= field_f0 >> 8;
        break;
    }
    case 2:
        // on its way there
        if (field_104 >= 0) {
            if (field_104 < field_108 / 3 && !field_114) {
                field_114 = 0;      // the original's own: it stays 0
                FUN_004a22e0();
            }
            field_c8 -= field_f8;
            BYTE slope = (BYTE)(field_c8 >> 16);
            angles[0] = heading;
            if (!field_f4)
                dive(this, slope, angles);
            else {
                field_d4 += field_e0;
                field_d8 += field_e4;
                field_dc += field_e8;
                angles[1] = slope;
            }
            to.x = field_d4 >> 8;
            to.y = field_d8 >> 8;
            to.z = field_dc >> 8;
            if ((short)to.z < 0)
                to.z = 0;
            field_104 -= field_f0 >> 8;
            break;
        }
        field_100 = 3;
        part_of(g_sines[field_c8 >> 16 & 0xff], field_f0, &field_e8);
        field_2b = slope_of(field_e8, field_ec);
        // and past it, straight on
    case 3:
        angles[0] = heading;
        angles[1] = field_2b;
        field_d4 += field_e0;
        field_d8 += field_e4;
        field_dc += field_e8;
        to.x = field_d4 >> 8;
        to.y = field_d8 >> 8;
        to.z = field_dc >> 8;
        if ((short)to.z < 0)
            to.z = 0;
        break;
    }
    FLY_ASKING(to, angles, x, y, z, AT_POINT, field_b8, met)
}

void Shot::FUN_0049f280()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            hit_in_reach(here);
        return;
    }
    if (!(target->flags & 2)) {
        clear(target, DAT_00732110);
        field_100 = 1;
        field_78 = 1;
        FUN_0049bda0(shot_kind);
        FUN_0049e6c0();
        return;
    }
    WORD x = here->x;
    WORD y = here->y;
    WORD z = here->z;
    BYTE angles[3];
    angles[0] = 0;
    angles[1] = 0;
    angles[2] = 0;
    if (--field_7c <= 0) {
        switch (field_78) {
        case 2:
            field_7c = 8;
            break;
        case 3:
            field_7c = 4;
            break;
        default:
            field_7c = 1;
            break;
        }
        on_map(target)->FUN_00477770(field_b4, &target_position);
        FUN_004a22e0();
    }
    turn_to(this, angle_of(target_position.x - here->x, target_position.y - here->y));
    go_ahead(this, angles);
    Position to((WORD)(field_d4 >> 8), (WORD)(field_d8 >> 8), (WORD)(field_dc >> 8));
    if ((short)to.z < 0)
        to.z = 0;
    FLY_ASKING(to, angles, x, y, z, AT_POINT, field_b8, met)
}

void Shot::FUN_0049f970()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            hit_in_reach(here);
        return;
    }
    if (!(target->flags & 2)) {
        clear(target, DAT_00732110);
        shot_kind = 18;
        FUN_0049bda0(18);
        part_of(g_sines[heading], field_ec, &field_e0);
        part_of(g_cosines[heading], field_ec, &field_e4);
        field_e4 = -field_e4;
        if ((signed char)field_2b < -9)
            field_f8 = 0;
        else
            field_f8 = 0x8000;
        FUN_004a0090();
        return;
    }
    WORD x = here->x;
    WORD y = here->y;
    WORD z = here->z;
    BYTE angles[3];
    angles[0] = 0;
    angles[1] = 0;
    angles[2] = 0;
    on_map(target)->FUN_00477770(field_b4, &target_position);
    FUN_004a22e0();
    turn_to(this, angle_of(target_position.x - here->x, target_position.y - here->y));
    go_ahead(this, angles);
    Position to((WORD)(field_d4 >> 8), (WORD)(field_d8 >> 8), (WORD)(field_dc >> 8));
    if ((short)to.z < 0)
        to.z = 0;
    FLY(to, angles, x, y, z, FUN_004a3aa0(&to, &met, target, field_b8, 1),
        met, field_b8)
}

void Shot::FUN_004a13e0()
{
    const Position *here = &position;
    Position to(here);
    to.z -= values()->field_6c;
    if ((short)to.z < 0)
        to.z = 0;
    WORD top = top_of(to.tile_x(), to.tile_y(), to.layer());
    if ((to.z & 0x1fff) < top) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            hit_in_reach(here);
        return;
    }
    MOVE_TO(to, &heading)
}

void Shot::FUN_004a1540()
{
    const Position *here = &position;
    if (ticks_left-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            hit_in_reach(here);
        return;
    }
    Position to(here->x + field_e0, here->y + field_e4,
                here->z + field_e8);
    if ((short)to.z < 0)
        to.z = 0;
    int x = to.tile_x();
    int y = to.tile_y();
    if (x != here->tile_x() || y != here->tile_y()) {
        RECT edges = g_current_level->edges;
        if (x < edges.left || y < edges.top || x >= edges.right || y >= edges.bottom) {
            FUN_00476a20(0);
            return;
        }
    }
    if (to.z >= values()->field_6c + top_of(x, y, 0)) {
        MOVE_TO(to, &heading)
        return;
    }
    place_at(&to, &heading, 3);
    if (!values()->field_78)
        FUN_0049d8b0(here);
    else
        hit_in_reach(here);
}

void Shot::FUN_004a08a0()
{
    const Position *here = &position;
    Position to(0, 0, 0);
    switch (field_100) {
    case 4: {
        // up, in 30 ticks as fast as it goes at last
        if (field_128)
            return;
        if (field_120 < 30) {
            field_120++;
            to.x = field_e0 * field_120 / 30 + here->x;
            to.y = field_e4 * field_120 / 30 + here->y;
            int up = field_e8 * field_120 / 30;
            if (!up)
                up = 1;
            to.z = up + here->z;
        } else {
            to.x = field_e0 + here->x;
            to.y = field_e4 + here->y;
            to.z = field_e8 + here->z;
        }
        if (to.z < field_124) {
            MOVE_TO(to, &heading)
            return;
        }
        // high enough: gone until it's where it falls from
        int far_off = length_of(magnitude(here->x - target_position.x),
                                magnitude(here->y - target_position.y));
        int along;
        nearest(((here->z & 0x1fff) - (target_position.z & 0x1fff)) / DAT_00a69500[0x2c],
                &along);
        if (far_off > along) {
            unsigned over = far_off - along;
            field_120 = over / values()->field_6c;
            field_118.x = here->x
                + (int)((target_position.x - here->x) * over) / far_off;
            field_118.y = here->y
                + (int)((target_position.y - here->y) * over) / far_off;
            field_118.z = here->z;
        } else {
            field_120 = 0;
            field_118.copy(*here);
        }
        to.x = field_118.x;
        to.y = field_118.y;
        to.z = 0;
        field_100 = 6;
        place_at(&to, &heading, 3);
        clear_flags(0x10);
        if (field_130)
            field_130->FUN_00546130();
        return;
    }
    case 5: {
        // down
        ASK_TARGET()
        to.x = field_e0 + here->x;
        to.y = field_e4 + here->y;
        to.z = field_e8 + here->z;
        if ((short)to.z < 0)
            to.z = 0;
        if ((to.z & 0x1fff) < top_of(to.tile_x(), to.tile_y(), to.layer())) {
            if (!values()->field_78)
                FUN_0049d8b0(here);
            else
                hit_in_reach(here);
            return;
        }
        MOVE_TO(to, &heading)
        return;
    }
    case 6: {
        if (field_120 > 0) {
            field_120--;
            return;
        }
        set_flags(0x10);
        if (field_130)
            field_130->FUN_00546170();
        heading = angle_of(target_position.x - field_118.x,
                           target_position.y - field_118.y);
        int far_off = length_of(magnitude(field_118.x - target_position.x),
                                magnitude(field_118.y - target_position.y));
        field_2b = slope_of((target_position.z & 0x1fff) - (field_118.z & 0x1fff), far_off);
        int along;
        part_of(g_sines[field_2b], values()->field_6c, &field_e8);
        part_of(g_cosines[field_2b], values()->field_6c, &along);
        part_of(g_sines[heading], along, &field_e0);
        nearest(-(g_cosines[heading] * along), &field_e4);
        place_at(&field_118, &heading, 3);
        field_100 = 5;
        if (shot_kind == 7)
            FUN_004a1030();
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
    int reach = values()->field_7c << 8;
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
    if (field_b8)
        own = field_b8->player_part();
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
                    if ((object->class_bits() & OBJECT_BUILDING) != OBJECT_BUILDING)
                        continue;
                    if (part && part->player->player_bit & own->friends)
                        continue;
                }
                if (shot_kind == 0xb && is_away(object))
                    continue;
                if (!object->FUN_00546c50_s302()
                    && (object->class_bits() & OBJECT_MINE) != OBJECT_MINE)
                    continue;
                if (object->position.z >> 13 != layer && shot_kind != 0x11)
                    continue;
                object->FUN_004777d0(&this->position, &nearest);
                object->FUN_004777a0(&middle);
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
                    add_with_distance(&field_8c, object, distance);
                    any = 1;
                }
            }
        }
    sort_all(&field_8c);
    ticks_left = reach / 64;
    field_70 = &Shot::spread_blast;
    field_a4 = 0;
    shot_kind = 0x13;
    FUN_004a47d0(0, by_value(*position), 0);
    this->position.z = 1;
    flags &= ~2;
    let_go(held);
    return any;
}
