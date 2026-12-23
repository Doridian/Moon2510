// More of the units (Class_0072b6fc, src/unit.h): the nearest objects of a
// kind around one, what the ground hides, a command given, a level going;
// and an artefact put on a tile.
#include <windows.h>
#include "unitbase.h"
#include "building.h"
#include "player.h"
#include "weapon.h"
#include "artefact.h"
#include "lists.h"
#include "params.h"
#include "mission.h"
#include "vehicle.h"

static __forceinline void destruct_elements(Type_0075e160 *elements, int count)
{
    for (; count; count--, elements++)
        FUN_00497010(&elements->field_0);
}

extern "C" int DAT_0075a158[][64][2];       // a circle's rows, as in src/unitbase.cpp
extern "C" WORD DAT_0099c8b8[256][256];     // the ground's height, by tile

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

// --- the nearest around it --------------------------------------------------

struct Mines {                              // those of kind 0x201 with the entry's bit 5
    static __forceinline int wanted(Class_0072b6fc *object, unsigned)
    {
        return (object->FUN_00404110() & 0x201) == 0x201 && (object->field_10[0x54 / 4] & 0x20);
    }
};

struct Artefacts {                          // those of some of the kinds
    static __forceinline int wanted(Class_0072b6fc *object, unsigned kinds)
    {
        return (object->FUN_00404110() & 0x1020201) == 0x1020201
            && (object->field_10[0x60 / 4] & kinds);
    }
};

// The nearest that its player sees within so many cells, in its layer, or 0
template <class Kind>
static __forceinline Class_0072b6fc *nearest_of(Class_0072b6fc *unit, unsigned kinds, int radius,
                                                Kind *)
{
    Held<Class_0072b6fc> best(0, 0);
    int least = 0x7fffffff;
    WORD own = unit->FUN_00477690()->field_8->field_30;
    int x = unit->field_24.field_0 >> 10;
    int y = unit->field_24.field_2 >> 10;
    int layer = unit->field_24.layer();
    const RECT *edges = &unit->FUN_00477690()->FUN_004c82b0()->field_8;
    int left = x - radius < edges->left >> 2 ? edges->left >> 2 : x - radius;
    int right = x + radius < edges->right >> 2 ? x + radius : (edges->right - 1) >> 2;
    int top = y - radius < edges->top >> 2 ? edges->top >> 2 : y - radius;
    int bottom = y + radius < edges->bottom >> 2 ? y + radius : (edges->bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = DAT_0075a158[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            int cell = row * GRID_WIDTH + column;
            if (!(DAT_008880a0[cell] & 0x8000))
                continue;
            int i = -1;
            while (List<Inline>::next_live(DAT_009cc8b8[cell], i)) {
                Class_0072b6fc *object =
                    ((Class_00730aec *)DAT_009cc8b8[cell]->field_4[i])->FUN_004775a0();
                if (Kind::wanted(object, kinds) && object->FUN_0054b6c0(own)
                    && object->field_24.layer() == layer) {
                    int length = far_apart(unit->field_24, object->field_24);
                    if (length < least) {
                        least = length;
                        hold(best.field_0, object);
                    }
                }
            }
        }
    }
    return best.field_0;
}

Class_0073d150 *Class_0072b6fc::FUN_00414990(int radius)
{
    return nearest_of(this, 0, radius, (Mines *)0);
}

Class_0072b6fc *Class_0072b6fc::LS_00414f10(unsigned kinds, int radius)
{
    return nearest_of(this, kinds, radius, (Artefacts *)0);
}

// What a vehicle stands on, for its tables' bits
static __forceinline int ground_of(Class_0072b6fc *object)
{
    return ground(DAT_008dc8a0[object->field_24.tile_y()][object->field_24.tile_x()],
                  object->field_24.layer());
}

static __forceinline int is_vehicle(Class_0072b6fc *object)
{
    return (object->FUN_00404110() & 0xc00101) == 0xc00101;
}

// Whether it's of the kinds only aimed at when they're asked for: by slots 45
// and 46 (2), and vehicles by how they move and what's under them (1, 4: the
// second those that fly too, while they're down)
static __forceinline int left_alone(Class_0072b6fc *object, unsigned kinds)
{
    if (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46() && !(kinds & 2))
        return 1;
    if (is_vehicle(object)) {
        int move = object->field_10[0x98 / 4] >> 3 & 7;
        if ((move == 2 || (move == 1 && DAT_0073a894 & 1 << ground_of(object))) && !(kinds & 1))
            return 1;
    }
    if (is_vehicle(object)) {
        int move = object->field_10[0x98 / 4] >> 3 & 7;
        if ((move == 0 || (move == 1 && (WORD)DAT_0073a890 & 1 << ground_of(object))
             || (object->FUN_0049bd90_s45()
                 && ((Class_00732688 *)object)->is_down()))
            && !(kinds & 4))
            return 1;
    }
    return 0;
}

// Whether it's one of the players', or nobody's and of the kinds asked for
static __forceinline int is_aimed_at(Class_0072b6fc *object, unsigned kinds, WORD players)
{
    return (object->FUN_00477690() && (object->FUN_00477690()->field_8->field_30 & players))
        || ((kinds & 0x10) && (object->FUN_00404110() & 0x201) == 0x201
            && (object->field_10[0x54 / 4] & 6))
        || ((kinds & 0x20) && (object->FUN_00404110() & 0x201) == 0x201
            && (object->field_10[0x54 / 4] & 0x80)
            && (object->FUN_00404110() & 0x20201) != 0x20201);
}

// A building of two kinds, passed over if asked
static __forceinline int passed_over(Class_0072b6fc *object, unsigned kinds)
{
    return (object->FUN_00404110() & 0x10101) == 0x10101 && (kinds & 0x40)
        && (((Class_0072c744 *)object)->field_fc == 0x19
            || ((Class_0072c744 *)object)->field_fc == 0x10);
}

// What to fire at within so many cells: the nearest that its player sees of
// its enemies' (and of what's nobody's: 0x10 and 0x20), a vehicle rather than
// anything else and a building last
Class_0072b6fc *Class_0072b6fc::LS_00414330(BYTE kinds, int radius)
{
    Held<Class_0072b6fc> best(0, 0);
    int least = 0x7fffffff;
    WORD own = FUN_00477690()->field_8->field_30;
    WORD bits = FUN_00477690()->field_8->field_48;
    if (kinds & 0x30)
        bits |= 0x8000;
    else
        bits &= 0x7fff;
    int x = field_24.field_0 >> 10;
    int y = field_24.field_2 >> 10;
    int layer = field_24.layer();
    const RECT *edges = &FUN_00477690()->FUN_004c82b0()->field_8;
    int left = x - radius < edges->left >> 2 ? edges->left >> 2 : x - radius;
    int right = x + radius < edges->right >> 2 ? x + radius : (edges->right - 1) >> 2;
    int top = y - radius < edges->top >> 2 ? edges->top >> 2 : y - radius;
    int bottom = y + radius < edges->bottom >> 2 ? y + radius : (edges->bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = DAT_0075a158[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            int cell = row * GRID_WIDTH + column;
            if (!(DAT_008880a0[cell] & bits))
                continue;
            int i = -1;
            while (List<ByDestructor>::next_live(DAT_009cc8b8[cell], i)) {
                Class_0072b6fc *object =
                    ((Class_00730aec *)DAT_009cc8b8[cell]->field_4[i])->FUN_004775a0();
                if (!is_aimed_at(object, kinds, bits))
                    continue;
                if (!object->FUN_0054b6c0(own) || (object->field_10[0x4c / 4] & 8)
                    || object->field_24.layer() != layer)
                    continue;
                int length = length_of(size_of(field_24.field_0 - object->field_24.field_0),
                                       size_of(field_24.field_2 - object->field_24.field_2),
                                       size_of(field_24.field_4 - object->field_24.field_4));
                if (best.field_0) {
                    if (is_vehicle(object)) {
                        if (left_alone(object, kinds)
                            || ((best.field_0->FUN_00404110() & 0x10101) != 0x10101
                                && length >= least))
                            continue;
                    } else if (is_vehicle(best.field_0) || length >= least
                               || passed_over(object, kinds))
                        continue;
                } else if (left_alone(object, kinds) || passed_over(object, kinds))
                    continue;
                least = length;
                hold(best.field_0, object);
            }
        }
    }
    return best.field_0;
}

Class_0072b6fc *Class_0072b6fc::FUN_004127c0(int kinds, unsigned players, int measure, int layers,
                                             int radius)
{
    int nearest = 0x7fffffff;
    int least = 0x7fffffff;
    int most = -1;
    int hottest = -1;
    Class_0072b6fc *best = 0;
    WORD bits = 0;
    WORD own = FUN_00477690()->field_8->field_30;
    if (players & 1)
        bits = FUN_00477690()->field_8->field_48;
    if (players & 2)
        bits |= FUN_00477690()->field_8->field_3c;
    if (players & 4)
        bits |= FUN_00477690()->field_8->field_46;
    if (players & 8)
        bits |= FUN_00477690()->field_8->field_30;
    if (kinds & 0x30)
        bits |= 0x8000;
    else
        bits &= 0x7fff;
    int x = field_24.field_0 >> 10;
    int y = field_24.field_2 >> 10;
    int layer = field_24.layer();
    const RECT edges = FUN_00477690()->FUN_004c82b0()->field_8;
    int left = x - radius < edges.left >> 2 ? edges.left >> 2 : x - radius;
    int right = x + radius < edges.right >> 2 ? x + radius : (edges.right - 1) >> 2;
    int top = y - radius < edges.top >> 2 ? edges.top >> 2 : y - radius;
    int bottom = y + radius < edges.bottom >> 2 ? y + radius : (edges.bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = DAT_0075a158[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            int cell = row * GRID_WIDTH + column;
            if (!(DAT_008880a0[cell] & bits))
                continue;
            int i = -1;
            while (List<Inline>::next_live(DAT_009cc8b8[cell], i)) {
                Class_0072b6fc *object = ((Class_00730aec *)DAT_009cc8b8[cell]->field_4[i])->FUN_004775a0();
                if (!is_aimed_at(object, kinds, bits))
                    continue;
                if (!object->FUN_0054b6c0(own) || object == this
                    || (object->field_10[0x4c / 4] & 8))
                    continue;
                Type_004127b0 at(object->field_24.field_0, object->field_24.field_2,
                                 object->field_24.field_4);
                if (at.layer() != layer || left_alone(object, kinds))
                    continue;
                if ((object->FUN_00404110() & 0x10101) == 0x10101) {
                    if (!(kinds & 8))
                        continue;
                    if ((kinds & 0x40)
                        && (((Class_0072c744 *)object)->field_fc == 0x19
                            || ((Class_0072c744 *)object)->field_fc == 0x10))
                        continue;
                }
                int on = object->FUN_00546c40_s294();
                if (on & 1) {
                    if (!(layers & 2))
                        continue;
                } else if (on & 2) {
                    if (!(layers & 4))
                        continue;
                } else if (on & 0x10) {
                    if (!(layers & 8))
                        continue;
                } else if (!(layers & 1))
                    continue;
                switch (measure) {
                case 1: {
                    int length = length_of(size_of(field_24.field_0 - at.field_0),
                                           size_of(field_24.field_2 - at.field_2),
                                           size_of(field_24.field_4 - at.field_4));
                    if (length < nearest) {
                        nearest = length;
                        hold(best, object);
                    }
                    break;
                }
                case 2: {
                    int hp = object->GetHP();
                    if (hp < least) {
                        least = hp;
                        hold(best, object);
                    }
                    break;
                }
                case 4: {
                    int hp = object->GetHP();
                    if (hp > most) {
                        most = hp;
                        hold(best, object);
                    }
                    break;
                }
                case 8:
                    if ((object->FUN_00404110() & 0x101) == 0x101) {
                        int over = object->field_9a - object->field_10[0x48 / 4];
                        if (over > hottest) {
                            hottest = over;
                            hold(best, object);
                        }
                    }
                    break;
                case 16:
                    if (object->GetHP() < object->FUN_005463b0_s49()) {
                        int part = object->GetHP() * 100 / object->FUN_005463b0_s49();
                        if (part < least) {
                            least = part;
                            hold(best, object);
                        }
                    }
                    break;
                }
            }
        }
    }
    let_go(best);
    return best;
}

// The units' array found again: all that its player sees within so many cells
// of a position, of the kinds, the players (1 its enemies, 2 and 4 its
// allies' sorts, 8 its own) and the layers asked for, each with how far it is
void Class_0072b6fc::FUN_004136b0(int kinds, int players, int layers,
                                 const Type_004127b0 *position, int radius)
{
    if (DAT_0075e160.field_8 > 0) {
        destruct_elements(DAT_0075e160.field_4, DAT_0075e160.field_8);
        DAT_0075e160.field_8 = 0;
    }
    WORD own = FUN_00477690()->field_8->field_30;
    WORD bits = 0;
    if (players & 1)
        bits = FUN_00477690()->field_8->field_48;
    if (players & 2)
        bits |= FUN_00477690()->field_8->field_3c;
    if (players & 4)
        bits |= FUN_00477690()->field_8->field_46;
    if (players & 8)
        bits |= FUN_00477690()->field_8->field_30;
    if (kinds & 0x30)
        bits |= 0x8000;
    else
        bits &= 0x7fff;
    int x = position->field_0 >> 10;
    int y = position->field_2 >> 10;
    int layer = position->layer();
    const RECT *edges = &FUN_00477690()->FUN_004c82b0()->field_8;
    int left = x - radius < edges->left >> 2 ? edges->left >> 2 : x - radius;
    int right = x + radius < edges->right >> 2 ? x + radius : (edges->right - 1) >> 2;
    int top = y - radius < edges->top >> 2 ? edges->top >> 2 : y - radius;
    int bottom = y + radius < edges->bottom >> 2 ? y + radius : (edges->bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = DAT_0075a158[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            int cell = row * GRID_WIDTH + column;
            if (!(DAT_008880a0[cell] & bits))
                continue;
            int i = -1;
            while (List<ByDestructor>::next_live(DAT_009cc8b8[cell], i)) {
                Class_0072b6fc *object =
                    ((Class_00730aec *)DAT_009cc8b8[cell]->field_4[i])->FUN_004775a0();
                if (!is_aimed_at(object, kinds, bits) || !object->FUN_0054b6c0(own)
                    || object == this || (object->field_10[0x4c / 4] & 8))
                    continue;
                Type_004127b0 at(object->field_24.field_0, object->field_24.field_2,
                                 object->field_24.field_4);
                if (at.layer() != layer || left_alone(object, kinds))
                    continue;
                if ((object->FUN_00404110() & 0x10101) == 0x10101
                    && (!(kinds & 8)
                        || ((kinds & 0x40)
                            && (((Class_0072c744 *)object)->field_fc == 0x19
                                || ((Class_0072c744 *)object)->field_fc == 0x10))))
                    continue;
                int on = object->FUN_00546c40_s294();
                if (on & 1 ? !(layers & 2) : on & 2 ? !(layers & 4)
                        : on & 0x10 ? !(layers & 8) : !(layers & 1))
                    continue;
                Type_0075e160 found;
                found.set(object);
                found.field_4 = length_of(size_of(position->field_0 - at.field_0),
                                          size_of(position->field_2 - at.field_2),
                                          size_of(position->field_4 - at.field_4));
                int index = DAT_0075e160.field_8;
                array_set_size(&DAT_0075e160, index + 1);
                DAT_0075e160.field_4[index] = found;
            }
        }
    }
    DAT_00740ff4 = 0x7fffffff;
}

int Class_0072b6fc::LS_004136c0(int a, int b, int c, int d)
{
    return LS_00479f80(a, b, c, &field_24, d);
}

// --- what's seen ------------------------------------------------------------

// Whether the ground is nowhere above the straight line between two points
extern "C" int __stdcall FUN_0040fa70(int x, int y, int z, int to_x, int to_y, int to_z)
{
    int along = to_x - x;
    int down = to_y - y;
    int up = to_z - z;
    int length = length_of(size_of(along), size_of(down), size_of(up));
    Type_004127b0 at((WORD)x, (WORD)y, (WORD)z);
    Type_004127b0 step(0, 0, 0);
    if (length > 0) {
        step.field_0 = along * 256 / length;
        step.field_2 = down * 256 / length;
        step.field_4 = up * 256 / length;
    }
    int steps = length / 256 - 1;
    for (int i = 0; i < steps; i++) {
        at.add(step);
        if (at.field_4 < DAT_0099c8b8[at.field_2 >> 8][at.field_0 >> 8])
            return 0;
    }
    return 1;
}

// Its allies told of a cell that has tiles of DAT_009bc8b8's, unless they go
// on into a cell beside it that its player doesn't see
void Class_0072b6fc::FUN_0040fd00(int x, int y, int a)
{
    if (a != 0)
        return;
    const RECT *level = &FUN_00477690()->FUN_004c82b0()->field_8;
    int any = 0;
    int further = 0;
    int left = level->left;
    int top = level->top;
    int right = level->right;
    int bottom = level->bottom;
    for (int row = y * 4; row <= y * 4 + 3 && !further; row++)
        for (int column = x * 4; column <= x * 4 + 3; column++) {
            if (!DAT_009bc8b8[row][column])
                continue;
            any = 1;
            if (column == x * 4 && column > left && DAT_009bc8b8[row][column - 1]
                    && !(FUN_00477690()->field_8->field_30
                         & DAT_00767f70[0][row >> 2][(column - 1) >> 2])
                || column == x * 4 + 3 && column < right - 1 && DAT_009bc8b8[row][column + 1]
                    && !(FUN_00477690()->field_8->field_30
                         & DAT_00767f70[0][row >> 2][(column + 1) >> 2])
                || row == y * 4 && row > top && DAT_009bc8b8[row - 1][column]
                    && !(FUN_00477690()->field_8->field_30
                         & DAT_00767f70[0][(row - 1) >> 2][column >> 2])
                || row == y * 4 + 3 && row < bottom - 1 && DAT_009bc8b8[row + 1][column]
                    && !(FUN_00477690()->field_8->field_30
                         & DAT_00767f70[0][(row + 1) >> 2][column >> 2])) {
                further = 1;
                break;
            }
        }
    if (any && !further)
        FUN_00410890(x, y);
}

extern "C" void __stdcall FUN_0046fa20(int x, int y, int layer);

// A cell no longer hidden from the players: the map's picture of it drawn
// again if it was from the player here, and its allies told of it if asked
__forceinline void Class_0072b6fc::uncover(int x, int y, int layer, unsigned players, int told)
{
    FUN_00477690();                         // asked for, and nothing done with it
    WORD &cell = DAT_00767f70[layer][y][x];
    WORD hidden = cell;
    if (hidden & (WORD)players) {
        cell = hidden & ~(WORD)players;
        if (hidden & DAT_0078b094 & (WORD)players)
            FUN_0046fa20(x, y, layer);
        if (told)
            FUN_0040fd00(x, y, layer);
    }
}

// An enemy just seen, not a building: said
__forceinline void Class_0072b6fc::meet(Class_0072b6fc *object, const Type_004127b0 *at)
{
    Class_00733b90 *its = object->FUN_00477690();
    Class_00733b90 *own = FUN_00477690();
    if (its && (own->field_8->field_48 & its->field_8->field_30)
        && (object->FUN_00404110() & 0x10101) != 0x10101)
        FUN_00410720(4, at);
}

void Class_0072b6fc::LS_0040ed90()
{
    Class_00733b90 *part = FUN_00477690();
    WORD players = part->field_20 | part->field_22;
    WORD hidden = ~FUN_00477690()->field_8->field_30;
    if ((field_24.field_4 & 0xe000) == 0)
        FUN_0040ed90(players, hidden, 1);
    else
        FUN_0040f650(players, hidden, 1);
    FUN_004a7da0_s354();
}

void Class_0072b6fc::FUN_0040ed90(WORD players, WORD hidden, int told)
{
    Type_004127b0 at(0, 0, 0);
    int height = FUN_0054b700();
    int x = field_24.field_0 >> 10;
    int y = field_24.field_2 >> 10;
    int radius = FUN_0049bd90();
    unsigned hour = DAT_00767a50 >> 6 & 0xff;
    int night = hour < 0x51 || hour >= 0xc3;
    if (night && radius > 1)
        radius--;
    if (FUN_00477690()->FUN_004c82b0()->FUN_005683e0(x, y, 0) && radius > 1)
        radius--;
    const RECT *edges = &FUN_00477690()->FUN_004c82b0()->field_8;
    int left = x - radius < edges->left >> 2 ? edges->left >> 2 : x - radius;
    int right = x + radius < edges->right >> 2 ? x + radius : (edges->right - 1) >> 2;
    int top = y - radius < edges->top >> 2 ? edges->top >> 2 : y - radius;
    int bottom = y + radius < edges->bottom >> 2 ? y + radius : (edges->bottom - 1) >> 2;
    int unlit = radius * 1024 / 2;          // how far a vehicle without its lights is seen
    for (int row = top; row <= bottom; row++) {
        const int *span = DAT_0075a158[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            int cell = row * GRID_WIDTH + column;
            uncover(column, row, 0, players, told);
            if (!(DAT_008880a0[cell] & hidden))
                continue;
            int i = -1;
            while (List<Inline>::next_live(DAT_009cc8b8[cell], i)) {
                Class_0072b6fc *object =
                    ((Class_00730aec *)DAT_009cc8b8[cell]->field_4[i])->FUN_004775a0();
                if (object->FUN_004be0c0(players) || object->FUN_005463a0_s306(players))
                    continue;
                at = object->field_24;
                if (at.layer())
                    continue;
                if (!FUN_0040fa70(field_24.field_0, field_24.field_2, height & 0x1fff,
                                  at.field_0, at.field_2, object->FUN_0054b700() & 0x1fff))
                    continue;
                if (!night) {
                    if (!object->FUN_0054b6c0(players) && object->FUN_00477690())
                        meet(object, &at);
                } else if ((object->FUN_00404110() & 0x101) == 0x101) {
                    if (object->field_c6 == 2 && far_apart(field_24, at) > unlit)
                        continue;
                    if (!object->FUN_0054b6c0(players))
                        meet(object, &at);
                }
                object->FUN_00547ac0_s309(players);
            }
        }
    }
}

void Class_0072b6fc::FUN_0040f650(WORD players, WORD hidden, int told)
{
    Type_004127b0 at(0, 0, 0);
    int x = field_24.field_0 >> 10;
    int y = field_24.field_2 >> 10;
    const RECT *edges = &FUN_00477690()->FUN_004c82b0()->field_8;
    int left = x - 1 < edges->left >> 2 ? edges->left >> 2 : x - 1;
    int right = x + 1 < edges->right >> 2 ? x + 1 : (edges->right - 1) >> 2;
    int top = y - 1 < edges->top >> 2 ? edges->top >> 2 : y - 1;
    int bottom = y + 1 < edges->bottom >> 2 ? y + 1 : (edges->bottom - 1) >> 2;
    uncover(x, y, 1, players, told);
    for (int row = top; row <= bottom; row++)
        for (int column = left; column <= right; column++) {
            int cell = row * GRID_WIDTH + column;
            uncover(column, row, 1, players, told);
            if (!(DAT_008880a0[cell] & hidden))
                continue;
            int i = -1;
            while (List<Inline>::next_live(DAT_009cc8b8[cell], i)) {
                Class_0072b6fc *object =
                    ((Class_00730aec *)DAT_009cc8b8[cell]->field_4[i])->FUN_004775a0();
                if (object->FUN_004be0c0(players) || object->FUN_005463a0_s306(players))
                    continue;
                at = object->field_24;
                if (at.layer() != 1
                    || !FUN_0040fc20(field_24.field_0, field_24.field_2, object->field_24.field_0,
                                     object->field_24.field_2))
                    continue;
                if (!object->FUN_0054b6c0(players) && object->FUN_00477690())
                    meet(object, &at);
                object->FUN_00547ac0_s309(players);
            }
        }
}

// --- its commands -----------------------------------------------------------

// What a command's type asks slot 392 for: 3 for the rest
struct Type_0075edd0 {
    unsigned field_0;
    int field_4;
};
extern "C" const Type_0075edd0 LSDAT_0075edd0[6];

static __forceinline int asked_by(unsigned type)
{
    for (unsigned i = 0; i < 6; i++)
        if (LSDAT_0075edd0[i].field_0 == type)
            return LSDAT_0075edd0[i].field_4;
    return 3;
}

int Class_0072b6fc::FUN_0040df70(Class_0072dd94 *command)
{
    WORD type = command->field_c;
    if (type >= 0x11a && type <= 0x11f) {
        switch (type) {
        case 0x11a:                         // a record begun
            if (!(field_d8 & 1)) {
                field_dc.FUN_0056cee0(0, -1, 1);
                field_f0 = -1;
                field_d8 = 1;
            }
            break;
        case 0x11b:
            field_d8 &= ~3;
            break;
        case 0x11c:                         // done
            if (field_dc.field_8 > 0) {
                field_f0 = 0;
                field_d8 = field_d8 & ~3 | 4;
                hold(field_d4, field_dc.field_4[0]);
            } else
                field_d8 &= ~4;
            break;
        case 0x11d:                         // the quick one
            if (!(field_d8 & 2)) {
                if (field_f0 != -1)
                    field_d8 = field_d8 & ~1 | 2;
                else if (FUN_0049bd90_s347()) {
                    field_f0 = -2;
                    field_d8 = 2;
                } else {
                    field_dc.FUN_0056cee0(0, -1, 1);
                    field_d8 = 2;
                }
            }
            break;
        case 0x11e:
            field_d8 &= ~3;
            break;
        case 0x11f:                         // repeated
            field_d8 = field_d8 & ~3 | 8;
            break;
        }
        return 1;
    }
    if (type >= 5 && type <= 0x8a) {
        FUN_00410690(asked_by(type));
        if (!(field_d8 & 3)) {
            field_f0 = -1;
            field_dc.remove_all();
            field_d8 &= ~4;
            return FUN_005463a0_s346(command);
        }
        if (field_d8 & 1) {
            add(&field_dc, command);
            return 1;
        }
        if (field_dc.field_8 == 0) {
            field_d8 |= 4;
            add(&field_dc, command);
            if (FUN_0049bd90_s347()) {
                field_f0 = -2;
                return 1;
            }
            field_f0 = 0;
            hold(field_d4, field_dc.field_4[0]);
        } else {
            add(&field_dc, command);
            if (field_f0 != -1)
                return 1;
            field_d8 |= 4;
            field_f0 = field_dc.field_8 - 1;
            hold(field_d4, field_dc.field_4[field_dc.field_8 - 1]);
        }
        return 1;
    }
    if (type >= 0x120 && type <= 0x150)
        return FUN_005463a0_s346(command);
    return 0;
}

// Whether a command's target is of a level
static __forceinline int is_in(Class_0073d150 *const &target, const Class_0073a940 *level)
{
    return target && ((Class_00730aec *)target)->FUN_00477690()
        && ((Class_00730aec *)target)->FUN_00477690()->FUN_004c82b0() == level;
}

void Class_0072b6fc::FUN_0040c510(Class_0073a940 *level)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (field_70[i]) {
            __try {
                field_70[i]->FUN_00547ac0_s15(level);
            } __except (1) {
            }
        }
    }
    if (field_d4 && is_in(field_d4->field_24, level))
        clear(field_d4, DAT_0072b6d8);
    if (is_in(field_cc, level))
        clear(field_cc, DAT_0072b6d8);
    int count = field_dc.field_8;
    for (i = 0; i < count;) {
        if (is_in(((Class_0072dd94 *)field_dc.field_4[i])->field_24, level)) {
            List<Inline>::remove_at(&field_dc, i);
            if (i == field_f0)
                field_f0 = -1;
            else if (i < field_f0)
                field_f0--;
            count--;
        } else
            i++;
    }
}

// --- small ones -------------------------------------------------------------

int Class_0072b6fc::LS_0040e020()
{
    return field_d0;
}

int Class_0072b6fc::LS_004104a0()
{
    return ~field_10[0x4c / 4] >> 2 & 1;
}

// Whether it has a weapon, or a second one on it, that fires as 10
int Class_0072b6fc::LS_00415740()
{
    for (int i = 0; i < 4; i++) {
        Class_00730aec *weapon = FUN_005463a0(i);
        if (weapon) {
            if ((weapon->FUN_00404110() & 0x102) == 0x102
                && ((Class_0072d8d4 *)weapon)->FUN_00455670() == 10)
                return 1;
            Class_00730aec *second = weapon->FUN_005463a0(0);
            if (second && (second->FUN_00404110() & 0x102) == 0x102
                && ((Class_0072d8d4 *)second)->FUN_00455670() == 10)
                return 1;
        }
    }
    return 0;
}

void Class_0072b6fc::LS_00415d10(BYTE a)
{
    field_c8 = a;
}

int Class_0072b6fc::LS_00415d20()
{
    return field_c8;
}

// --- an artefact put on a tile ----------------------------------------------

extern "C" int __stdcall FUN_00416680(int entry, int x, int y, int layer, int number, int message,
                                     int player)
{
    Class_0072bcf8 *artefact = (Class_0072bcf8 *)FUN_00475550(entry, 0, 1);
    if (!artefact)
        return 0;
    artefact->field_70 = number;
    artefact->field_74 = message;
    artefact->field_78 = player;
    if (player != -1 && (player >= 16 || !DAT_00767a6c[player]))
        artefact->field_78 = -1;
    WORD players = 0;
    Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int i = -1;
    while (List<ByDestructor>::next_live(cell, i)) {
        Class_00730aec *object = (Class_00730aec *)cell->field_4[i];
        if ((object->FUN_00404110() & 0x1020201) == 0x1020201 && object->field_24.tile_x() == x
            && object->field_24.tile_y() == y && object->field_24.layer() == layer) {
            players = object->FUN_00477df0();
            break;
        }
    }
    if (player != -1 && DAT_00767a6c[player])
        players |= DAT_00767a6c[player]->field_3e | DAT_00767a6c[player]->field_42;
    artefact->FUN_0054b6f0(players);
    artefact->FUN_0049bd80(x, y, layer, 0, 1);
    artefact->give_up();
    return 1;
}

extern "C" int __stdcall FUN_004165d0(const char *name, int x, int y, int layer, int number,
                                     int message, int player)
{
    if (!name)
        return 0;
    int entry = DAT_00767ac0.FUN_004ba660(name);
    if (entry == -1)
        return 0;
    return FUN_00416680(entry, x, y, layer, number, message, player);
}

// Out of line, where the game calls it: no point yet
Type_004127b0::Type_004127b0() : field_0(0), field_2(0), field_4(0) {}

Class_0072b6dc *Class_0072b6fc::FUN_00413fa0()
{
    return &DAT_0075e160;
}
