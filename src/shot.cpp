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

#pragma inline_depth(255)

// The null references, in .rdata
static Class_0073d150 *const DAT_00732110 = 0;
static Class_0073d150 *const DAT_00731620 = 0;

// The sine and cosine of a direction, 256 a turn, and its tangent
extern "C" float DAT_00a69900[256];
extern "C" float DAT_00a69d00[256];
extern "C" float DAT_00a69500[256];

// By tile: a bit for each layer that has one of the kind 0x801, 8 and on
extern "C" BYTE DAT_008080a0[256][256];
extern "C" WORD DAT_0099c8b8[256][256];         // the ground's height,
extern "C" WORD DAT_0095c8b8[2][256][256];      // by layer that of what's on it,
extern "C" WORD DAT_008180a0[256][256];         // and the water's in the low 13 bits
extern "C" int DAT_00757138;                    // the marks' random generator

extern "C" Class_0073a940 *DAT_00767abc;        // the current level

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
    if (has_water(ground(DAT_008dc8a0[y][x], layer))) {
        int top = DAT_0095c8b8[layer][y][x];
        int water = DAT_008180a0[y][x] & 0x1fff;
        return top < water ? water : top;
    }
    return DAT_0095c8b8[layer][y][x];
}

extern "C" int __stdcall FUN_004a2f70(int x, int y, int layer)
{
    if (has_water(ground(DAT_008dc8a0[y][x], layer))) {
        int top = DAT_0095c8b8[layer][y][x];
        int water = DAT_008180a0[y][x] & 0x1fff;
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
    *occupied = (DAT_008dc8a0[y][x] >> (layer * 3 + 12) & 7) != 0;
    *building = ground(DAT_008dc8a0[y][x], layer) == 5;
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
static __forceinline void take(T *&slot, Class_0073d150 *object)
{
    Class_0073d150 *old = slot;
    slot = (T *)object;
    if (object)
        object->field_8++;
    if (old && --old->field_8 == 0) {
        if (old->field_4 & 1)
            old->FUN_006ffb80();
        old->FUN_006ef080(1);
    }
}

// Where something stands, by tile
extern "C" WORD DAT_007e80a0[256][256];

// Whether anything's on a tile's layer, or something stands on the tile
static __forceinline int is_taken(int x, int y, int layer)
{
    return (DAT_008dc8a0[y][x] >> (layer * 3 + 12) & 7) != 0
        || (layer == 0 && (DAT_008dc8a0[y][x] & 0xf) == 5) || DAT_007e80a0[y][x] != 0;
}

// Another building than the one found so far, if that's one with a bit of 0x300 in its +0x54
#define HOLD_FIRST(out, object)                                                 \
    if (!*(out))                                                                \
        take(*(out), object);                                                   \
    else if (((*(out))->FUN_00404110() & 0x201) == 0x201                        \
             && ((Class_00730aec *)*(out))->field_10[0x54 / 4] & 0x300)         \
        take(*(out), object);

// What a shot (by's) meets at a point: 4 off the level, 3 something, the
// object held in out if it's one, 1 or 2 when it's close to something (2 with
// a, by a tile that has something on it or beside it), 0 nothing. Aimed, its
// target is met whatever it is, and what stands on the tile isn't asked
static __forceinline int meet(const Type_004127b0 *position, Class_0073d150 **out, int aimed,
                              Class_0073d150 *target, Class_0073d150 *by, int a)
{
    Class_007372b8 *object = 0;
    Type_004127b0 at(0, 0, 0);
    int x = position->tile_x();
    int y = position->tile_y();
    int height = position->field_4;
    int layer = height >> 13;
    RECT edges = DAT_00767abc->field_8;
    if (x < edges.left || y < edges.top || x >= edges.right || y >= edges.bottom)
        return 4;
    int occupied, building;
    int close = -1;
    if (FUN_004a45a0(x, y, layer, height, a, &occupied, &building, &close)) {
        if (building) {
            Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
            int i = -1;
            while (List<ByDeleting>::next_live(cell, i)) {
                take(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
                if (!object->FUN_00546c50_s302()
                    || (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46()))
                    continue;
                if (object->field_54) {
                    at.FUN_00413220(&object->field_24);
                    if (at.tile_x() == x && at.tile_y() == y && at.layer() == layer) {
                        HOLD_FIRST(out, object)
                    }
                } else if (object->FUN_005487b0(x, y, layer)) {
                    HOLD_FIRST(out, object)
                }
            }
        } else if (occupied) {
            Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
            int i = -1;
            while (List<ByDestructor>::next_live(cell, i)) {
                take(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
                if (!object->FUN_00546c50_s302()
                    || (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46()))
                    continue;
                if (object->field_54) {
                    at.copy(object->field_24);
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
        Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
        int i = -1;
        while (List<ByDestructor>::next_live(cell, i)) {
            take(object, ((Class_00730aec *)cell->field_4[i])->FUN_004775a0());
            if (!(aimed && object == target)
                && (!object->FUN_0049bd90_s45() || object->FUN_0049bd90_s46() || object == by))
                continue;
            object->FUN_00477770(0, &at);
            if (magnitude(position->field_0 - at.field_0) < 0x80
                && magnitude(position->field_2 - at.field_2) < 0x80
                && magnitude(position->field_4 - at.field_4) < 0x80) {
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

extern "C" int __stdcall FUN_004a3020(const Type_004127b0 *position, Class_0073d150 **out,
                                      Class_0073d150 *by, int a)
{
    clear(*out, DAT_00732110);
    return meet(position, out, 0, 0, by, a);
}

// The same for one that follows its target
extern "C" int __stdcall FUN_004a3aa0(const Type_004127b0 *position, Class_0073d150 **out,
                                      Class_0073d150 *target, Class_0073d150 *by, int a)
{
    return meet(position, out, 1, target, by, a);
}

// What a vehicle laid on a tile, held, or none
extern "C" int __stdcall FUN_00498770(int x, int y, int layer, Class_00731624 **out)
{
    if (!(DAT_008080a0[y][x] & 8 << layer)) {
        clear(*out, DAT_00731620);
        return 0;
    }
    Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int i = -1;
    while (List<Inline>::next_live(cell, i)) {
        Class_00731624 *object =
            (Class_00731624 *)(Class_0073d150 *)((Class_00730aec *)cell->field_4[i])->FUN_004775a0();
        if ((object->FUN_00404110() & 0x801) == 0x801) {
            Type_004127b0 position(&object->field_24);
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
extern "C" int __stdcall FUN_004989d0(int x, int y, int layer, WORD players, Class_00731624 **out)
{
    if (!(DAT_008080a0[y][x] & 8 << layer)) {
        clear(*out, DAT_00731620);
        return 0;
    }
    Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int i = -1;
    while (List<Inline>::next_live(cell, i)) {
        Class_00731624 *object =
            (Class_00731624 *)(Class_0073d150 *)((Class_00730aec *)cell->field_4[i])->FUN_004775a0();
        if ((object->FUN_00404110() & 0x801) == 0x801
            && object->field_68->field_8->field_30 & players) {
            Type_004127b0 position(&object->field_24);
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

static __forceinline Class_00730aec *on_map(Class_0073d150 *object)
{
    return (Class_00730aec *)object;
}

static __forceinline Class_0072b6fc *shooter(Class_00732114 *shot)
{
    return (Class_0072b6fc *)shot->field_b8;
}

static __forceinline int way_between(const Type_004127b0 &a, const Type_004127b0 &b)
{
    return length_of(magnitude(a.field_0 - b.field_0), magnitude(a.field_2 - b.field_2),
                     magnitude(a.field_4 - b.field_4));
}

// Seen by the players that see the shot, too
static __forceinline void seen_with(Class_007372b8 *object, Class_00732114 *shot)
{
    object->FUN_0054b6f0(object->FUN_00477df0() | shot->FUN_00477df0());
}

// What a vehicle laid near a point, if anything, hit too
#define HIT_LAID(position, laid)                                                \
    {                                                                           \
        if (FUN_00498770((position).tile_x(), (position).tile_y(), (position).layer(), &laid) \
            && length_of(magnitude((position).field_0 - laid->field_24.field_0), \
                         magnitude((position).field_2 - laid->field_24.field_2), \
                         magnitude((position).field_4 - laid->field_24.field_4)) < 0x80) { \
            int held;                                                           \
            seen_with(laid, this);                                              \
            laid->FUN_004778c0(this, &(position), -1, field_10c, values()->field_80, &held, 1); \
        }                                                                       \
    }

int Class_00732114::FUN_0049ca20(const Type_004127b0 *position)
{
    field_a8.copy(*position);
    clear(field_b0, DAT_00732110);
    switch (field_74) {
    case 1:
    case 2:
    case 3:
    case 15: {
        field_100 = 1;
        FUN_004a47d0(0, by_value(field_a8), 0);
        Class_00731624 *laid = 0;
        HIT_LAID(field_a8, laid)
        let_go(laid);
        break;
    }
    case 4:
    case 5:
        FUN_0049d8b0(&field_a8);
        break;
    case 6:
    case 9:
        field_78 = 1;
        FUN_0049bda0(field_74);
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
        Type_004127b0 position(0, 0, 0);                                        \
        on_map(object)->FUN_00477770((BYTE)part, &position);                    \
        FUN_0049ca20(&position);                                                \
        take(field_b0, object);                                                 \
    }

int Class_00732114::FUN_0049cd60(Class_0073d150 *object, int part)
{
    field_b4 = part;
    switch (field_74) {
    case 4:
    case 5:
        on_map(object)->FUN_00477770((BYTE)part, &field_a8);
        FUN_0049d6c0(object, &field_a8);
        break;
    case 6:
        if (field_78 == 1)
            SHOOT_AT(object, part)
        else {
            take(field_b0, object);
            on_map(object)->FUN_00477770(field_b4, &field_a8);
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
        take(field_b0, object);
        on_map(object)->FUN_00477770(field_b4, &field_a8);
        FUN_004a25c0();
        break;
    default:
        SHOOT_AT(object, part)
        break;
    }
    if (values()->field_68 && field_74 != 7) {
        field_134 = on_map(object)->FUN_00547ac0_s17(this);
        if (field_134 & 2)
            field_134 = 0;
    }
    return 1;
}

int Class_00732114::FUN_0049cfe0(Class_0073d150 *object, const Type_004127b0 *position, BYTE part,
                                 int a)
{
    Type_004127b0 at(0, 0, 0);
    field_b4 = part;
    take(field_b0, object);
    on_map(object)->FUN_00477770(field_b4, &at);
    int there = 1;
    if ((field_b0->FUN_00404110() & 0x10101) == 0x10101 && way_between(at, *position) > 0x100) {
        there = 0;
        field_a8.copy(*position);
    } else
        field_a8.copy(at);
    if (a) {
        if (there) {
            int x, y;
            int across = field_a8.field_0 - field_24.field_0;
            int along = field_a8.field_2 - field_24.field_2;
            field_104 = 0x80;
            int heading = angle_of(across, along);
            part_of(DAT_00a69d00[heading & 0xff], field_104, &x);
            part_of(DAT_00a69900[heading & 0xff], field_104, &y);
            field_a8.field_0 -= x;
            field_a8.field_2 += y;
        } else
            field_104 = length_of(magnitude(at.field_0 - field_a8.field_0),
                                  magnitude(at.field_2 - field_a8.field_2));
        field_100 = 2;
        return 1;
    }
    field_100 = 1;
    return 1;
}

void Class_00732114::FUN_0049d4c0()
{
    if (field_b0) {
        if (field_100 == 2) {
            on_map(field_b0)->FUN_00477770(field_b4, &field_a8);
            int x, y;
            int across = field_a8.field_0 - field_24.field_0;
            int along = field_a8.field_2 - field_24.field_2;
            int heading = angle_of(across, along);
            part_of(DAT_00a69d00[heading & 0xff], field_104, &x);
            part_of(DAT_00a69900[heading & 0xff], field_104, &y);
            field_a8.field_0 -= x;
            field_a8.field_2 += y;
            return;
        }
        on_map(field_b0)->FUN_00477770(field_b4, &field_a8);
    }
}

int Class_00732114::FUN_0049d6c0(Class_0073d150 *object, const Type_004127b0 *position)
{
    if (object && object->field_4 & 2) {
        if (field_74 != 4 && field_74 != 5 && field_b0 && field_b0 != object && field_b8)
            shooter(this)->FUN_00410b20((signed char)field_c0, field_b0, object);
        int held = 0;
        if (on_map(object)->FUN_004778c0(this, position, object == field_b0 ? field_b4 : -1,
                                         field_10c, values()->field_80, &held, 1)
            && field_b8)
            shooter(this)->FUN_004109a0((Class_0072b6fc *)object);
        FUN_004a47d0(object, by_value(*position), held);
        FUN_00476a20(0);
        return 1;
    }
    FUN_0049d8b0(position);
    return 1;
}

int Class_00732114::FUN_0049d7b0(int amount)
{
    int gone;
    if (!field_80) {
        gone = on_map(field_b0)->FUN_004778c0(this, &field_a8, field_b4, amount,
                                              values()->field_80, &amount, 1);
        if (gone && field_b8)
            shooter(this)->FUN_004109a0((Class_0072b6fc *)field_b0);
        FUN_004a47d0(((Type_00537590 *)&field_b0)->FUN_004a5110(), by_value(field_a8), amount);
        field_80 = 1;
        return gone;
    }
    gone = on_map(field_b0)->FUN_004778c0(this, &field_a8, field_b4, amount, values()->field_80,
                                          &amount, 0);
    if (gone && field_b8)
        shooter(this)->FUN_004109a0((Class_0072b6fc *)field_b0);
    return gone;
}

int Class_00732114::FUN_0049d8b0(const Type_004127b0 *position)
{
    field_68 = -1;
    FUN_004a47d0(0, by_value(*position), 0);
    Class_00731624 *laid = 0;
    HIT_LAID(*position, laid)
    FUN_00476a20(0);
    let_go(laid);
    return 0;
}

// --- in a tick -------------------------------------------------------------------

void Class_00732114::FUN_0049e570()
{
    if (--field_68 <= 0) {
        if (field_84 < field_10c && field_b0 && field_b0->field_4 & 2)
            FUN_0049d7b0(field_10c - field_84);
        FUN_00476a20(0);
        return;
    }
    if (!field_81) {
        field_81 = 4;
        if (field_b0) {
            if (field_b0->field_4 & 2) {
                if (field_84 < field_10c) {
                    FUN_0049d7b0(field_88);
                    field_84 += field_88;
                }
            } else {
                clear(field_b0, DAT_00732110);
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
    return higher(DAT_0099c8b8[y][x], DAT_008180a0[y][x] & 0x1fff);
}

// The level its shooter's player is in, or none
static __forceinline Class_0073a940 *level_of(Class_00732114 *shot)
{
    return shot->field_b8 ? on_map(shot->field_b8)->FUN_00477690()->FUN_004c82b0() : 0;
}

void Class_00732114::FUN_004a47d0(Class_0073d150 *object, Type_0042cb30 position, int shield)
{
    int longer = 0;
    if (values()->field_8c == -1)
        return;
    if (field_74 == 4 || field_74 == 5)
        longer = (length_of(magnitude(field_24.field_0 - position.field_0),
                            magnitude(field_24.field_2 - position.field_2)) >> 8) * 2;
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
        position.field_4 = higher(DAT_0099c8b8[y][x], DAT_008180a0[y][x] & 0x1fff) + 0x20;
    }
    int which;
    if (object) {
        if (shield) {
            if (!field_80)
                FUN_004a4c90(object, (Type_004127b0 *)&position, &field_2a);
            return;
        }
        which = 3;
    }
    Type_006ff9e0 facing;
    facing.field_0 = field_2a;
    facing.field_1 = 0;
    facing.field_2 = 0;
    int ground_height = ground_at(position);
    int height = position.field_4 & 0x1fff;
    if (!object) {
        if (height > ground_height + 0x20)
            which = 2;
        else
            which = (DAT_0073a894
                     & 1 << ground(DAT_008dc8a0[position.field_2 >> 8][position.field_0 >> 8],
                                   position.field_4 >> 13)) != 0;
    }
    if (height < ground_height && ground_height - height < 0x17d)
        position.field_4 = (position.field_4 & 0xe000) + ground_height + 12;
    WORD players = FUN_00477df0();
    int entry = values()->field_8c;
    if ((DAT_00767ac0.values_by_id(entry)->word & 0x20401) == 0x20401) {
        Class_0072f9b0 *mark = (Class_0072f9b0 *)FUN_0045ff50(sizeof(Class_0072f9b0));
        mark = mark ? mark->FUN_0045eaf0() : 0;
        mark->FUN_004768f0((entry & 0xffff0000) + which);
        mark->FUN_0054b6f0(players);
        mark->field_68 += longer;
        mark->FUN_00477700((Type_004127b0 *)&position, &facing.field_0, 1);
        mark->FUN_0045ebd0();
        let_go(mark);
        return;
    }
    Class_00732c88 *steps = (Class_00732c88 *)FUN_00460ff0(sizeof(Class_00732c88));
    steps = steps ? steps->FUN_004b7cd0() : 0;
    Class_0073a940 *level = level_of(this);
    steps->FUN_004b7d30(values()->field_8c, level, (Type_004127b0 *)&position, &facing, players);
    let_go(steps);
}

void Class_00732114::FUN_004a4c90(Class_0073d150 *object, Type_004127b0 *position,
                                  const BYTE *angles)
{
    if (values()->field_8c == -1
        || (DAT_00767ac0.values_by_id(values()->field_8c)->word & 0x20401) != 0x20401)
        return;
    BYTE facing[3];
    facing[0] = 0;
    facing[1] = 0;
    facing[2] = 0;
    if (object) {
        Type_004127b0 slot(0, 0, 0);
        WORD x = on_map(object)->field_24.field_0;
        WORD y = on_map(object)->field_24.field_2;
        on_map(object)->field_14->FUN_005f0030(0x2d, on_map(object)->field_2a, &slot);
        if (slot.field_0 != 0x8000) {
            x += slot.field_0;
            y += slot.field_2;
            facing[0] = angle_of(position->field_0 - x, position->field_2 - y);
        } else
            facing[0] = angles[0] + 0x80;
    } else
        facing[0] = angles[0] + 0x80;
    facing[1] = angles[1] - 0x40;
    if (field_74 != 1 && field_74 != 3 && field_74 != 15) {
        float out = object && (object->FUN_00404110() & 0x10101) == 0x10101 ? 48.0f : 32.0f;
        int x, y;
        nearest(DAT_00a69d00[facing[0]] * out, &x);
        nearest(DAT_00a69900[facing[0]] * out, &y);
        position->field_0 += x;
        position->field_2 -= y;
    }
    int entry = values()->field_8c;
    Class_0072fed8 *made = (Class_0072fed8 *)FUN_004601b0(sizeof(Class_0072fed8));
    Class_0072fed8 *mark = made ? made->FUN_0045f5a0() : 0;
    mark->FUN_004768f0((entry & 0xffff0000) + 4);
    mark->FUN_0054b6f0(FUN_00477df0());
    mark->FUN_00477700(position, facing, 1);
    mark->FUN_0045f830(on_map(object), 0);
    mark->FUN_0045ebd0();
    let_go(mark);
}

// The harm a wave does to one of those it reaches: less by how far it is
#define HIT_ONE(element, reach)                                                 \
    {                                                                           \
        int held = 0;                                                           \
        if ((element)->field_0->field_4 & 2) {                                  \
            Type_004127b0 at(0, 0, 0);                                          \
            Type_006ff9e0 facing;                                               \
            facing.field_0 = 0;                                                 \
            facing.field_1 = 0;                                                 \
            facing.field_2 = 0;                                                 \
            int part = on_map((element)->field_0)->FUN_004777d0(&field_24, &at); \
            if (on_map((element)->field_0)                                      \
                    ->FUN_004778c0(this, &at, part,                             \
                                   (reach - (element)->field_4) * field_10c / reach, \
                                   values()->field_80, &held, 1)                \
                && field_b8)                                                    \
                shooter(this)->FUN_004109a0((Class_0072b6fc *)(element)->field_0); \
            if (held)                                                           \
                FUN_004a4c90((element)->field_0, &at, &facing.field_0);         \
        }                                                                       \
    }

// One of the objects it holds let go of, by its destructor or inline
static __forceinline void close_gap(Class_00732640 *array, int index)
{
    int left = array->field_8 - (index + 1);
    if (left)
        memcpy(&array->field_4[index], &array->field_4[index + 1], left * sizeof(Type_004a5120));
    array->field_8--;
}

void Class_00732114::FUN_0049e220()
{
    if (field_68-- <= 0) {
        FUN_00476a20(0);
        return;
    }
    field_a4 += 0x40;
    int reach = values()->field_7c << 8;
    int i;
    for (i = field_8c.field_8 - 1; i >= 0; i--) {
        Type_004a5120 *element = &field_8c.field_4[i];
        if (element->field_4 >= field_a4)
            break;
        HIT_ONE(element, reach)
        FUN_00497010(&field_8c.field_4[i].field_0);
        close_gap(&field_8c, i);
    }
    if (field_68 == 0 && field_8c.field_8 > 0) {
        for (i = field_8c.field_8 - 1; i >= 0; i--) {
            Type_004a5120 *element = &field_8c.field_4[i];
            HIT_ONE(element, reach)
            let_go(field_8c.field_4[i].field_0);
            close_gap(&field_8c, i);
        }
    }
}

// Whether it's one of those down, which a shot of the kinds 8 and 11 leaves alone
static __forceinline int is_away(Class_00730aec *object)
{
    return object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46();
}

// A slot set to share an object, the old one let go of after
template <class T>
static __forceinline void share_object(T *&slot, Class_0073d150 *object)
{
    T *old = slot;
    slot = (T *)object;
    if (object)
        ++object->field_8;
    release(old);
}

// An object put at the array's end, with how far it is
static __forceinline void add_with_distance(Class_00732640 *array, Class_0073d150 *object, int distance)
{
    int index = array->field_8;
    array->FUN_004a53a0(index + 1, -1, 1);
    Type_004a5120 *element = &array->field_4[index];
    share_object(element->field_0, object);
    element->field_4 = distance;
}

// The farthest first: 0x4a5610, inline
static __forceinline void sort_all(Class_00732640 *array)
{
    int to = array->field_8 - 1;
    if (array->field_8 != 0) {
        int first = 0;
        int end = to;
        Type_004a5120 middle(array->field_4[to / 2]);
        if (first < to) {
            do {
                while (array->field_14(&array->field_4[first], &middle))
                    first++;
                while (array->field_14(&middle, &array->field_4[to]))
                    to--;
                if (first > to)
                    break;
                Type_004a5120 swapped(array->field_4[first]);
                array->field_4[first].FUN_004a58b0(&array->field_4[to]);
                array->field_4[to].FUN_004a58b0(&swapped);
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

void Class_00732114::FUN_004a1030()
{
    Found found;
    RECT edges = DAT_00767abc->field_8;
    int reach = length_of(magnitude(field_24.field_0 - field_a8.field_0),
                          magnitude(field_24.field_2 - field_a8.field_2)) + 0xa00;
    int left = (field_a8.field_0 - reach) >> 8;
    if (left < edges.left)
        left = edges.left;
    left >>= 2;
    int right = (field_a8.field_0 + reach) >> 8;
    if (right >= edges.right)
        right = edges.right - 1;
    right >>= 2;
    int top = (field_a8.field_2 - reach) >> 8;
    if (top < edges.top)
        top = edges.top;
    top >>= 2;
    int bottom = (field_a8.field_2 + reach) >> 8;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    bottom >>= 2;
    for (int x = left; x <= right; x++)
        for (int y = top; y <= bottom; y++) {
            Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];
            int i = -1;
            while (List<ByDestructor>::next_live(*cell, i)) {
                Class_0072c744 *building =
                    (Class_0072c744 *)((Class_00730aec *)(*cell)->field_4[i])->FUN_004775a0();
                if ((building->FUN_00404110() & 0x10101) == 0x10101 && building->field_fc == 0x11) {
                    if (field_b8) {
                        WORD own = field_b8->FUN_00477690()->field_8->field_30;
                        if (own == building->FUN_00477690()->field_8->field_30)
                            continue;
                    }
                    if (found.array()->index_of(building) == -1) {
                        found.array()->insert(building);
                        building->FUN_004285a0(this);
                    }
                }
            }
        }
    if (field_b0 && values()->field_68) {
        field_134 = on_map(field_b0)->FUN_00547ac0_s17(this);
        if (field_134 & 2)
            field_134 = 0;
    }
}

// --- set going -------------------------------------------------------------------

void Class_00732114::FUN_004a5060()
{
    if (values()->field_24 != -1) {
        Class_007367d0 *made = (Class_007367d0 *)FUN_00460670(sizeof(Class_007367d0));
        made = made ? made->FUN_00544f50() : 0;
        let_go(field_130);
        field_130 = made;
        int entry = values()->field_24;
        made->FUN_004768f0(entry);
        Class_007367d0 *effect = field_130;
        effect->FUN_0054b6f0(FUN_00477df0());
        field_130->FUN_00477700(&field_24, &field_2a, 1);
        field_130->FUN_005460f0();
    }
}

// How far it is to the point it's shot at, the layers left out
static __forceinline int way_of(Class_00732114 *shot)
{
    return length_of(magnitude(shot->field_24.field_0 - shot->field_a8.field_0),
                     magnitude(shot->field_24.field_2 - shot->field_a8.field_2),
                     magnitude((shot->field_24.field_4 & 0x1fff) - (shot->field_a8.field_4 & 0x1fff)));
}

void Class_00732114::FUN_004a1a00()
{
    int ticks = (unsigned)way_of(this) / values()->field_6c;
    if (!ticks)
        ticks++;
    field_d4 = field_24.field_0 << 8;
    field_d8 = field_24.field_2 << 8;
    field_dc = field_24.field_4 << 8;
    int x = field_a8.field_0 - field_24.field_0;
    int y = field_a8.field_2 - field_24.field_2;
    int z = (field_a8.field_4 & 0x1fff) - (field_24.field_4 & 0x1fff);
    field_2a = angle_of(x, y);
    field_2b = slope_of(z, length_of(magnitude(x), magnitude(y)));
    field_e0 = x * 256 / ticks;
    field_e4 = y * 256 / ticks;
    field_e8 = z * 256 / ticks;
    FUN_004a5060();
}

void Class_00732114::FUN_004a1d80()
{
    int ticks = (unsigned)way_of(this) / values()->field_6c;
    if (!ticks)
        ticks++;
    int x = field_a8.field_0 - field_24.field_0;
    int y = field_a8.field_2 - field_24.field_2;
    int z = (field_a8.field_4 & 0x1fff) - (field_24.field_4 & 0x1fff);
    field_2a = angle_of(x, y);
    field_2b = slope_of(z, length_of(magnitude(x), magnitude(y)));
    field_e0 = x / ticks;
    field_e4 = y / ticks;
    field_e8 = z / ticks;
    FUN_004a5060();
}

// Which way it turns to a heading: the shorter
static __forceinline void turn_way(Class_00732114 *shot, int heading)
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

void Class_00732114::FUN_004a20d0()
{
    field_100 = 1;
    field_c4 = field_2a << 16;
    field_c8 = (signed char)field_2b << 16;
    int x = field_a8.field_0 - field_24.field_0;
    int y = field_a8.field_2 - field_24.field_2;
    turn_way(this, angle_of(x, y));
    field_d4 = field_24.field_0 << 8;
    field_d8 = field_24.field_2 << 8;
    field_dc = field_24.field_4 << 8;
    FUN_004a22e0();
    field_108 = field_104;
    FUN_004a5060();
}

void Class_00732114::FUN_004a25c0()
{
    field_c4 = field_2a << 16;
    field_c8 = (signed char)field_2b << 16;
    int x = field_a8.field_0 - field_24.field_0;
    int y = field_a8.field_2 - field_24.field_2;
    turn_way(this, angle_of(x, y));
    field_d4 = field_24.field_0 << 8;
    field_d8 = field_24.field_2 << 8;
    field_dc = field_24.field_4 << 8;
    FUN_004a22e0();
    FUN_004a5060();
}

void Class_00732114::FUN_004a22e0()
{
    field_104 = way_of(this);
    int far_off = length_of(magnitude(field_24.field_0 - field_a8.field_0),
                            magnitude(field_24.field_2 - field_a8.field_2));
    int z = (field_a8.field_4 & 0x1fff) - (field_24.field_4 & 0x1fff);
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
    field_e0 = (field_a8.field_0 - field_24.field_0) * 256 / ticks;
    field_e4 = (field_a8.field_2 - field_24.field_2) * 256 / ticks;
    if (magnitude(turn >> 16) <= 2) {
        field_f8 = 0;
        field_f4 = 1;
        field_e8 = z * 256 / ticks;
        field_c8 = slope << 16;
    } else
        field_f4 = 0;
}

void Class_00732114::FUN_004a27c0()
{
    int x = field_a8.field_0 - field_24.field_0;
    int y = field_a8.field_2 - field_24.field_2;
    field_2a = angle_of(x, y);
    field_c8 = (signed char)field_2b << 16;
    field_d4 = field_24.field_0 << 8;
    field_d8 = field_24.field_2 << 8;
    field_dc = field_24.field_4 << 8;
    field_104 = way_of(this);
    int far_off = length_of(magnitude(field_24.field_0 - field_a8.field_0),
                            magnitude(field_24.field_2 - field_a8.field_2));
    int slope = slope_of((field_a8.field_4 & 0x1fff) - (field_24.field_4 & 0x1fff), far_off);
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

void Class_00732114::FUN_004a2b90()
{
    int x = field_a8.field_0 - field_24.field_0;
    int y = field_a8.field_2 - field_24.field_2;
    field_2a = angle_of(x, y);
    if (field_2b < 0x2c)
        field_2b = 0x2c;
    field_124 = (field_24.field_4 & 0x1fff) + 0x1000;
    if (field_124 >= 0x1f00)
        field_124 = 0x1f00;
    if (field_2b < 0x40) {
        int far_off = length_of(magnitude(field_24.field_0 - field_a8.field_0),
                                magnitude(field_24.field_2 - field_a8.field_2));
        int along;
        along_for(field_124 - (field_24.field_4 & 0x1fff), field_2b, &along);
        far_off -= 0x100;
        if (along > far_off) {
            int up = field_124 - (field_24.field_4 & 0x1fff);
            field_2b = slope_of(up, far_off);
            if (field_2b > 0)
                along_for(up, field_2b, &along);
            else
                along = 0;
        }
        part_of(DAT_00a69d00[field_2b], values()->field_6c, &field_e8);
        part_of(DAT_00a69900[field_2b], values()->field_6c, &along);
        part_of(DAT_00a69d00[field_2a], along, &field_e0);
        nearest(-(DAT_00a69900[field_2a] * along), &field_e4);
    } else {
        field_e0 = 0;
        field_e4 = 0;
        field_e8 = values()->field_6c;
    }
    if (field_74 != 7)
        field_120 = 30;
    else
        field_120 = 0;
    field_100 = 4;
    field_128 = 0;
    FUN_004a5060();
}

Class_00732114 *Class_00732114::FUN_0049ba30()
{
    FUN_0045c2d0();
    Class_00732640 *objects = &field_8c;
    objects->FUN_004a5320();
    objects->field_14 = FUN_004a5300;
    *(const Vftable **)objects = &Class_00732640::vftable;
    field_a8.copy(Type_004127b0(0, 0, 0));
    field_b0 = 0;
    field_b8 = 0;
    field_118.copy(Type_004127b0(0, 0, 0));
    field_130 = 0;
    *(const Vftable **)this = &Class_00732114::vftable;
    field_80 = 0;
    field_81 = 0;
    field_84 = 0;
    field_88 = 0;
    field_7c = 0;
    field_a8.copy(Type_004127b0(0, 0, 0));
    clear(field_b0, DAT_00732110);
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

int Class_00732114::FUN_004a5040(Class_00732114 *, const Type_004127b0 *, int, int, int, int *held,
                                 int)
{
    *held = 0;
    FUN_00476a20(0);
    return 1;
}

// --- saved -----------------------------------------------------------------------

int Class_00732114::FUN_0049c210(Class_0073d078 *stream)
{
    if (!FUN_0045c350(stream))
        return 0;
    read_value(stream, field_74);
    read_value(stream, field_78);
    FUN_0049bda0(field_74);
    read_value(stream, field_7c);
    read_value(stream, field_80);
    read_value(stream, field_81);
    read_value(stream, field_84);
    read_value(stream, field_88);
    if (!field_8c.FUN_004a5120(stream))
        stream->field_8 = STATUS_MISUSE;
    read_value(stream, field_a4);
    read_position(stream, field_a8);
    read_object(stream, field_b0);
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

static __forceinline void write_object(Class_0073d078 *stream, Class_0073d150 *object)
{
    stream->FUN_006ef0b0(object);
}

int Class_00732114::FUN_0049c600(Class_0073d078 *stream)
{
    if (!FUN_0045c3a0(stream))
        return 0;
    write_value(stream, field_74);
    write_value(stream, field_78);
    write_value(stream, field_7c);
    write_value(stream, field_80);
    write_value(stream, field_81);
    write_value(stream, field_84);
    write_value(stream, field_88);
    if (!field_8c.FUN_00415930(stream))
        stream->field_8 = STATUS_MISUSE;
    write_value(stream, field_a4);
    write_position(stream, field_a8);
    write_object(stream, field_b0);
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
            FUN_0049da90(position);                                             \
    }

// Moved, and what goes with it
#define MOVE_TO(to, angles)                                                     \
    {                                                                           \
        FUN_00477700(&to, angles, 3);                                           \
        if (field_130)                                                          \
            field_130->FUN_00545fb0(here, 0);                                   \
    }

// Whether two points are on different halves of a tile, any way
#define FAR_FROM(to, x, y, z)                                                   \
    (((to.field_0 ^ x) & ~0x7f) || ((to.field_2 ^ y) & ~0x7f) || ((to.field_4 ^ z) & ~0x7f))

// Whether two are of one player's part
static __forceinline int in_one_part(Class_0073d150 *a, Class_0073d150 *b)
{
    Class_00733b90 *part = on_map(a)->FUN_00477690();
    return on_map(b)->FUN_00477690() == part;
}

#define AT_POINT FUN_004a3020(&to, &met, field_b8, 1)

// What it's after asked again whether it's drawn off (its slot 17), while it is
#define ASK_TARGET()                                                            \
    if (field_134 && field_b0) {                                                \
        field_134 = on_map(field_b0)->FUN_00547ac0_s17(this);                   \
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
            Class_0073d150 *met = 0;                                            \
            switch (WHAT) {                                                     \
            case 0:                                                             \
                field_12c = 0;                                                  \
                break;                                                          \
            case 1:                                                             \
            case 2:                                                             \
                field_12c = 1;                                                  \
                break;                                                          \
            case 3:                                                             \
                if (met && field_b8 && met != field_b0) {                       \
                    if ((met->FUN_00404110() & 0xc00101) == 0xc00101            \
                        && in_one_part(FIRST, SECOND))                          \
                        break;                                                  \
                    if (met == field_b8)                                        \
                        break;                                                  \
                }                                                               \
                FUN_00477700(&to, angles, 3);                                   \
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

void Class_00732114::FUN_004a1710()
{
    const Type_004127b0 *here = &field_24;
    if (field_68-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            FUN_0049da90(here);
        return;
    }
    WORD x = here->field_0;
    WORD y = here->field_2;
    WORD z = here->field_4;
    field_d4 += field_e0;
    field_d8 += field_e4;
    field_dc += field_e8;
    Type_004127b0 to((WORD)(field_d4 >> 8), (WORD)(field_d8 >> 8), (WORD)(field_dc >> 8));
    if ((short)to.field_4 < 0)
        to.field_4 = 0;
    FLY(to, &field_2a, x, y, z, AT_POINT, met, field_b8)
}

// Falling on the way it goes along the ground: what it goes up by its slope
static __forceinline void dive(Class_00732114 *shot, BYTE slope, BYTE *angles)
{
    shot->field_d4 += shot->field_e0;
    shot->field_d8 += shot->field_e4;
    part_of(DAT_00a69d00[slope], shot->field_f0, &shot->field_e8);
    shot->field_dc += shot->field_e8;
    angles[1] = slope_of(shot->field_e8, shot->field_ec);
}

void Class_00732114::FUN_004a0090()
{
    const Type_004127b0 *here = &field_24;
    if (field_68-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            FUN_0049da90(here);
        return;
    }
    WORD x = here->field_0;
    WORD y = here->field_2;
    WORD z = here->field_4;
    BYTE angles[3];
    angles[0] = field_2a;
    angles[1] = 0;
    angles[2] = 0;
    field_c8 -= field_f8;
    BYTE slope = (BYTE)(field_c8 >> 16);
    if ((signed char)slope < -0x20)
        field_f8 = 0;
    dive(this, slope, angles);
    Type_004127b0 to((WORD)(field_d4 >> 8), (WORD)(field_d8 >> 8), (WORD)(field_dc >> 8));
    if ((short)to.field_4 < 0)
        to.field_4 = 0;
    FLY(to, angles, x, y, z, AT_POINT, met, field_b8)
}

void Class_00732114::FUN_004a0490()
{
    const Type_004127b0 *here = &field_24;
    if (field_68-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            FUN_0049da90(here);
        return;
    }
    WORD x = here->field_0;
    WORD y = here->field_2;
    WORD z = here->field_4;
    BYTE angles[3];
    angles[0] = field_2a;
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
    Type_004127b0 to((WORD)(field_d4 >> 8), (WORD)(field_d8 >> 8), (WORD)(field_dc >> 8));
    if ((short)to.field_4 < 0)
        to.field_4 = 0;
    if (field_24.layer() == 0 && to.field_4 > 0x1f7f)
        to.field_4 = 0x1f7f;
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
static __forceinline int is_near(Class_00732114 *shot, int heading)
{
    unsigned left = heading - shot->field_c4;
    if (left & 0x800000)
        left |= 0xff000000;
    return magnitude((int)left) < magnitude(shot->field_fc);
}

// Turned to a heading by a tick's share, the shorter way
static __forceinline void turn_to(Class_00732114 *shot, int heading)
{
    turn_way(shot, heading);
    heading = (heading & 0xff) << 16;
    if (is_near(shot, heading))
        shot->field_c4 = heading;
    else
        shot->field_c4 = (shot->field_c4 + shot->field_fc) & 0xffffff;
}

// Moved by a tick on its heading and its slope
static __forceinline void go_ahead(Class_00732114 *shot, BYTE *angles)
{
    BYTE heading = (BYTE)(shot->field_c4 >> 16);
    shot->field_c8 -= shot->field_f8;
    BYTE slope = (BYTE)(shot->field_c8 >> 16);
    shot->field_d4 += part_of(DAT_00a69d00[heading], shot->field_ec);
    shot->field_d8 -= part_of(DAT_00a69900[heading], shot->field_ec);
    if (!shot->field_f4) {
        int up = part_of(DAT_00a69d00[slope], shot->field_f0);
        shot->field_dc += up;
        slope = slope_of(up, shot->field_ec);
    } else
        shot->field_dc += shot->field_e8;
    angles[0] = heading;
    angles[1] = slope;
}

void Class_00732114::FUN_0049e6c0()
{
    const Type_004127b0 *here = &field_24;
    if (field_68-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            FUN_0049da90(here);
        return;
    }
    WORD x = here->field_0;
    WORD y = here->field_2;
    WORD z = here->field_4;
    BYTE angles[3];
    angles[0] = 0;
    angles[1] = 0;
    angles[2] = 0;
    Type_004127b0 to(0, 0, 0);
    switch (field_100) {
    case 1: {
        // turning to where it's shot at
        int heading = (angle_of(field_a8.field_0 - here->field_0,
                                field_a8.field_2 - here->field_2) & 0xff) << 16;
        if (is_near(this, heading)) {
            field_c4 = heading;
            field_100 = 2;
            FUN_004a22e0();
        } else
            field_c4 = (field_c4 + field_fc) & 0xffffff;
        go_ahead(this, angles);
        to.field_0 = field_d4 >> 8;
        to.field_2 = field_d8 >> 8;
        to.field_4 = field_dc >> 8;
        if ((short)to.field_4 < 0)
            to.field_4 = 0;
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
            angles[0] = field_2a;
            if (!field_f4)
                dive(this, slope, angles);
            else {
                field_d4 += field_e0;
                field_d8 += field_e4;
                field_dc += field_e8;
                angles[1] = slope;
            }
            to.field_0 = field_d4 >> 8;
            to.field_2 = field_d8 >> 8;
            to.field_4 = field_dc >> 8;
            if ((short)to.field_4 < 0)
                to.field_4 = 0;
            field_104 -= field_f0 >> 8;
            break;
        }
        field_100 = 3;
        part_of(DAT_00a69d00[field_c8 >> 16 & 0xff], field_f0, &field_e8);
        field_2b = slope_of(field_e8, field_ec);
        // and past it, straight on
    case 3:
        angles[0] = field_2a;
        angles[1] = field_2b;
        field_d4 += field_e0;
        field_d8 += field_e4;
        field_dc += field_e8;
        to.field_0 = field_d4 >> 8;
        to.field_2 = field_d8 >> 8;
        to.field_4 = field_dc >> 8;
        if ((short)to.field_4 < 0)
            to.field_4 = 0;
        break;
    }
    FLY_ASKING(to, angles, x, y, z, AT_POINT, field_b8, met)
}

void Class_00732114::FUN_0049f280()
{
    const Type_004127b0 *here = &field_24;
    if (field_68-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            FUN_0049da90(here);
        return;
    }
    if (!(field_b0->field_4 & 2)) {
        clear(field_b0, DAT_00732110);
        field_100 = 1;
        field_78 = 1;
        FUN_0049bda0(field_74);
        FUN_0049e6c0();
        return;
    }
    WORD x = here->field_0;
    WORD y = here->field_2;
    WORD z = here->field_4;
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
        on_map(field_b0)->FUN_00477770(field_b4, &field_a8);
        FUN_004a22e0();
    }
    turn_to(this, angle_of(field_a8.field_0 - here->field_0, field_a8.field_2 - here->field_2));
    go_ahead(this, angles);
    Type_004127b0 to((WORD)(field_d4 >> 8), (WORD)(field_d8 >> 8), (WORD)(field_dc >> 8));
    if ((short)to.field_4 < 0)
        to.field_4 = 0;
    FLY_ASKING(to, angles, x, y, z, AT_POINT, field_b8, met)
}

void Class_00732114::FUN_0049f970()
{
    const Type_004127b0 *here = &field_24;
    if (field_68-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            FUN_0049da90(here);
        return;
    }
    if (!(field_b0->field_4 & 2)) {
        clear(field_b0, DAT_00732110);
        field_74 = 18;
        FUN_0049bda0(18);
        part_of(DAT_00a69d00[field_2a], field_ec, &field_e0);
        part_of(DAT_00a69900[field_2a], field_ec, &field_e4);
        field_e4 = -field_e4;
        if ((signed char)field_2b < -9)
            field_f8 = 0;
        else
            field_f8 = 0x8000;
        FUN_004a0090();
        return;
    }
    WORD x = here->field_0;
    WORD y = here->field_2;
    WORD z = here->field_4;
    BYTE angles[3];
    angles[0] = 0;
    angles[1] = 0;
    angles[2] = 0;
    on_map(field_b0)->FUN_00477770(field_b4, &field_a8);
    FUN_004a22e0();
    turn_to(this, angle_of(field_a8.field_0 - here->field_0, field_a8.field_2 - here->field_2));
    go_ahead(this, angles);
    Type_004127b0 to((WORD)(field_d4 >> 8), (WORD)(field_d8 >> 8), (WORD)(field_dc >> 8));
    if ((short)to.field_4 < 0)
        to.field_4 = 0;
    FLY(to, angles, x, y, z, FUN_004a3aa0(&to, &met, field_b0, field_b8, 1),
        met, field_b8)
}

void Class_00732114::FUN_004a13e0()
{
    const Type_004127b0 *here = &field_24;
    Type_004127b0 to(here);
    to.field_4 -= values()->field_6c;
    if ((short)to.field_4 < 0)
        to.field_4 = 0;
    WORD top = top_of(to.tile_x(), to.tile_y(), to.layer());
    if ((to.field_4 & 0x1fff) < top) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            FUN_0049da90(here);
        return;
    }
    MOVE_TO(to, &field_2a)
}

void Class_00732114::FUN_004a1540()
{
    const Type_004127b0 *here = &field_24;
    if (field_68-- <= 0) {
        if (!values()->field_78)
            FUN_0049d8b0(here);
        else
            FUN_0049da90(here);
        return;
    }
    Type_004127b0 to(here->field_0 + field_e0, here->field_2 + field_e4,
                     here->field_4 + field_e8);
    if ((short)to.field_4 < 0)
        to.field_4 = 0;
    int x = to.tile_x();
    int y = to.tile_y();
    if (x != here->tile_x() || y != here->tile_y()) {
        RECT edges = DAT_00767abc->field_8;
        if (x < edges.left || y < edges.top || x >= edges.right || y >= edges.bottom) {
            FUN_00476a20(0);
            return;
        }
    }
    if (to.field_4 >= values()->field_6c + top_of(x, y, 0)) {
        MOVE_TO(to, &field_2a)
        return;
    }
    FUN_00477700(&to, &field_2a, 3);
    if (!values()->field_78)
        FUN_0049d8b0(here);
    else
        FUN_0049da90(here);
}

void Class_00732114::FUN_004a08a0()
{
    const Type_004127b0 *here = &field_24;
    Type_004127b0 to(0, 0, 0);
    switch (field_100) {
    case 4: {
        // up, in 30 ticks as fast as it goes at last
        if (field_128)
            return;
        if (field_120 < 30) {
            field_120++;
            to.field_0 = field_e0 * field_120 / 30 + here->field_0;
            to.field_2 = field_e4 * field_120 / 30 + here->field_2;
            int up = field_e8 * field_120 / 30;
            if (!up)
                up = 1;
            to.field_4 = up + here->field_4;
        } else {
            to.field_0 = field_e0 + here->field_0;
            to.field_2 = field_e4 + here->field_2;
            to.field_4 = field_e8 + here->field_4;
        }
        if (to.field_4 < field_124) {
            MOVE_TO(to, &field_2a)
            return;
        }
        // high enough: gone until it's where it falls from
        int far_off = length_of(magnitude(here->field_0 - field_a8.field_0),
                                magnitude(here->field_2 - field_a8.field_2));
        int along;
        nearest(((here->field_4 & 0x1fff) - (field_a8.field_4 & 0x1fff)) / DAT_00a69500[0x2c],
                &along);
        if (far_off > along) {
            unsigned over = far_off - along;
            field_120 = over / values()->field_6c;
            field_118.field_0 = here->field_0
                + (int)((field_a8.field_0 - here->field_0) * over) / far_off;
            field_118.field_2 = here->field_2
                + (int)((field_a8.field_2 - here->field_2) * over) / far_off;
            field_118.field_4 = here->field_4;
        } else {
            field_120 = 0;
            field_118.copy(*here);
        }
        to.field_0 = field_118.field_0;
        to.field_2 = field_118.field_2;
        to.field_4 = 0;
        field_100 = 6;
        FUN_00477700(&to, &field_2a, 3);
        FUN_00477880(0x10);
        if (field_130)
            field_130->FUN_00546130();
        return;
    }
    case 5: {
        // down
        ASK_TARGET()
        to.field_0 = field_e0 + here->field_0;
        to.field_2 = field_e4 + here->field_2;
        to.field_4 = field_e8 + here->field_4;
        if ((short)to.field_4 < 0)
            to.field_4 = 0;
        if ((to.field_4 & 0x1fff) < top_of(to.tile_x(), to.tile_y(), to.layer())) {
            if (!values()->field_78)
                FUN_0049d8b0(here);
            else
                FUN_0049da90(here);
            return;
        }
        MOVE_TO(to, &field_2a)
        return;
    }
    case 6: {
        if (field_120 > 0) {
            field_120--;
            return;
        }
        FUN_00477830(0x10);
        if (field_130)
            field_130->FUN_00546170();
        field_2a = angle_of(field_a8.field_0 - field_118.field_0,
                            field_a8.field_2 - field_118.field_2);
        int far_off = length_of(magnitude(field_118.field_0 - field_a8.field_0),
                                magnitude(field_118.field_2 - field_a8.field_2));
        field_2b = slope_of((field_a8.field_4 & 0x1fff) - (field_118.field_4 & 0x1fff), far_off);
        int along;
        part_of(DAT_00a69d00[field_2b], values()->field_6c, &field_e8);
        part_of(DAT_00a69900[field_2b], values()->field_6c, &along);
        part_of(DAT_00a69d00[field_2a], along, &field_e0);
        nearest(-(DAT_00a69900[field_2a] * along), &field_e4);
        FUN_00477700(&field_118, &field_2a, 3);
        field_100 = 5;
        if (field_74 == 7)
            FUN_004a1030();
        return;
    }
    }
}

int Class_00732114::FUN_0049da90(const Type_004127b0 *position)
{
    Found found;
    int any = 0;
    RECT edges = DAT_00767abc->field_8;
    int layer = field_24.field_4 >> 13;
    int reach = values()->field_7c << 8;
    int left = (position->field_0 - reach) >> 8;
    if (left < edges.left)
        left = edges.left;
    left >>= 2;
    int top = (position->field_2 - reach) >> 8;
    if (top < edges.top)
        top = edges.top;
    top >>= 2;
    int right = (position->field_0 + reach) >> 8;
    if (right >= edges.right)
        right = edges.right - 1;
    right >>= 2;
    int bottom = (position->field_2 + reach) >> 8;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    bottom >>= 2;
    Class_0073d150 *held = 0;
    Type_004127b0 nearest(0, 0, 0);
    Type_004127b0 middle(0, 0, 0);
    Class_00733b90 *own = 0;
    if (field_b8)
        own = field_b8->FUN_00477690();
    for (int x = left; x <= right; x++)
        for (int y = top; y <= bottom; y++) {
            Class_00733c70 **cell = &DAT_009cc8b8[y * GRID_WIDTH + x];
            int i = -1;
            while (List<ByDestructor>::next_live(*cell, i)) {
                Class_0072b6fc *object = ((Class_00730aec *)(*cell)->field_4[i])->FUN_004775a0();
                Class_00733b90 *part = object->FUN_00477690();
                if (field_74 == 8) {
                    if (part && part->field_8->field_30 & own->field_20)
                        continue;
                    if (is_away(object) || object->field_10[0x4c / 4] & 2)
                        continue;
                }
                if (field_74 == 0x11) {
                    if ((object->FUN_00404110() & 0x10101) != 0x10101)
                        continue;
                    if (part && part->field_8->field_30 & own->field_20)
                        continue;
                }
                if (field_74 == 0xb && is_away(object))
                    continue;
                if (!object->FUN_00546c50_s302() && (object->FUN_00404110() & 0x801) != 0x801)
                    continue;
                if (object->field_24.field_4 >> 13 != layer && field_74 != 0x11)
                    continue;
                object->FUN_004777d0(&field_24, &nearest);
                object->FUN_004777a0(&middle);
                int distance;
                int other;
                if (field_74 == 8 || field_74 == 0x11) {
                    distance = length_of(magnitude(nearest.field_0 - position->field_0),
                                         magnitude(nearest.field_2 - position->field_2));
                    other = length_of(magnitude(object->field_24.field_0 - position->field_0),
                                      magnitude(object->field_24.field_2 - position->field_2));
                } else {
                    int to_middle = (middle.field_4 & 0x1fff) - (position->field_4 & 0x1fff);
                    int to_nearest = (nearest.field_4 & 0x1fff) - (position->field_4 & 0x1fff);
                    int up = magnitude(to_middle) <= magnitude(to_nearest)
                                 ? magnitude(to_middle) : magnitude(to_nearest);
                    distance = length_of(magnitude(nearest.field_0 - position->field_0),
                                         magnitude(nearest.field_2 - position->field_2), up * 2);
                    other = length_of(magnitude(object->field_24.field_0 - position->field_0),
                                      magnitude(object->field_24.field_2 - position->field_2),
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
    field_68 = reach / 64;
    field_70 = &Class_00732114::FUN_0049e220;
    field_a4 = 0;
    field_74 = 0x13;
    FUN_004a47d0(0, by_value(*position), 0);
    field_24.field_4 = 1;
    field_4 &= ~2;
    let_go(held);
    return any;
}
