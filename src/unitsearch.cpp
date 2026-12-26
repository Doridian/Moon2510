// More of the units (CActive, src/unit.h): the nearest objects of a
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
#include "buildingkind.h"
#include "objectkind.h"
#include "unitvalues.h"

static __forceinline void destruct_elements(FoundUnit *elements, int count)
{
    for (; count; count--, elements++)
        FUN_004048d0(&elements->unit);
}

extern "C" int g_circle_columns[32][64][2];   // a circle's rows, as in src/unitbase.cpp
extern "C" WORD g_ground_height[256][256];  // the ground's height, by tile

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
    static __forceinline int wanted(CActive *object, unsigned)
    {
        return IS_A(object, OBJECT_SCENERY)
            && (object->entry_values[0x54 / 4] & 0x20);
    }
};

struct Artefacts {                          // those of some of the kinds
    static __forceinline int wanted(CActive *object, unsigned kinds)
    {
        return (object->class_bits() & 0x1020201) == 0x1020201
            && (object->entry_values[0x60 / 4] & kinds);
    }
};

// The nearest that its player sees within so many cells, in its layer, or 0
template <class Kind>
static __forceinline CActive *nearest_of(CActive *unit, unsigned kinds, int radius,
                                         Kind *)
{
    Held<CActive> best(0, 0);
    int least = 0x7fffffff;
    WORD own = unit->player_part()->player->player_bit;
    int x = unit->position.x >> 10;
    int y = unit->position.y >> 10;
    int layer = unit->position.layer();
    const RECT *edges = &unit->player_part()->get_level()->edges;
    int left = x - radius < edges->left >> 2 ? edges->left >> 2 : x - radius;
    int right = x + radius < edges->right >> 2 ? x + radius : (edges->right - 1) >> 2;
    int top = y - radius < edges->top >> 2 ? edges->top >> 2 : y - radius;
    int bottom = y + radius < edges->bottom >> 2 ? y + radius : (edges->bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = g_circle_columns[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            int cell = row * GRID_WIDTH + column;
            if (!(g_player_stakes[cell] & 0x8000))
                continue;
            int i = -1;
            while (List<Inline>::next_live(g_cells[cell], i)) {
                CActive *object =
                    ((MapObject *)g_cells[cell]->elements[i])->vehicle();
                if (Kind::wanted(object, kinds) && object->is_seen_by(own)
                    && object->position.layer() == layer) {
                    int length = far_apart(unit->position, object->position);
                    if (length < least) {
                        least = length;
                        hold(best.object, object);
                    }
                }
            }
        }
    }
    return best.object;
}

CountedObject *CActive::nearest_thing_to_take(int radius)
{
    return nearest_of(this, 0, radius, (Mines *)0);
}

CActive *CActive::own_find_nearest_artefact(unsigned kinds, int radius)
{
    return nearest_of(this, kinds, radius, (Artefacts *)0);
}

// What a vehicle stands on, for its tables' bits
static __forceinline int ground_of(CActive *object)
{
    return ground(g_tiles[object->position.tile_y()][object->position.tile_x()],
                  object->position.layer());
}

static __forceinline int is_vehicle(CActive *object)
{
    return IS_A(object, OBJECT_VEHICLE);
}

// Whether it's of the kinds only aimed at when they're asked for: what
// flies (2), and vehicles by how they move and what's under them (1, 4: the
// second those that fly too, while they're down)
static __forceinline int left_alone(CActive *object, unsigned kinds)
{
    if (object->is_wall() && !object->is_flier_down() && !(kinds & 2))
        return 1;
    if (is_vehicle(object)) {
        int move = object->entry_values[VALUE_MOVES] >> GOES_SHIFT & 7;
        if ((move == 2 || (move == 1 && g_water_kinds & 1 << ground_of(object))) && !(kinds & 1))
            return 1;
    }
    if (is_vehicle(object)) {
        int move = object->entry_values[VALUE_MOVES] >> GOES_SHIFT & 7;
        if ((move == 0 || (move == 1 && (WORD)g_ground_kinds_to_stand & 1 << ground_of(object))
             || (object->is_wall()
                 && ((Vehicle *)object)->is_down()))
            && !(kinds & 4))
            return 1;
    }
    return 0;
}

// Whether it's one of the players', or nobody's and of the kinds asked for
static __forceinline int is_aimed_at(CActive *object, unsigned kinds, WORD players)
{
    return (object->player_part() && (object->player_part()->player->player_bit & players))
        || ((kinds & 0x10) && IS_A(object, OBJECT_SCENERY)
            && (object->entry_values[0x54 / 4] & 6))
        || ((kinds & 0x20) && IS_A(object, OBJECT_SCENERY)
            && (object->entry_values[0x54 / 4] & 0x80)
            && (object->class_bits() & 0x20201) != 0x20201);
}

// A building of two kinds, passed over if asked
static __forceinline int passed_over(CActive *object, unsigned kinds)
{
    return IS_A(object, OBJECT_BUILDING) && (kinds & 0x40)
        && (((Building *)object)->building_kind == BUILDING_TUNNEL_ENTRANCE
            || ((Building *)object)->building_kind == BUILDING_TELEPORT);
}

// What to fire at within so many cells: the nearest that its player sees of
// its enemies' (and of what's nobody's: 0x10 and 0x20), a vehicle rather than
// anything else and a building last
CActive *CActive::own_find_target(BYTE kinds, int radius)
{
    Held<CActive> best(0, 0);
    int least = 0x7fffffff;
    WORD own = player_part()->player->player_bit;
    WORD bits = player_part()->player->enemies;
    if (kinds & 0x30)
        bits |= 0x8000;
    else
        bits &= 0x7fff;
    int x = position.x >> 10;
    int y = position.y >> 10;
    int layer = position.layer();
    const RECT *edges = &player_part()->get_level()->edges;
    int left = x - radius < edges->left >> 2 ? edges->left >> 2 : x - radius;
    int right = x + radius < edges->right >> 2 ? x + radius : (edges->right - 1) >> 2;
    int top = y - radius < edges->top >> 2 ? edges->top >> 2 : y - radius;
    int bottom = y + radius < edges->bottom >> 2 ? y + radius : (edges->bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = g_circle_columns[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            int cell = row * GRID_WIDTH + column;
            if (!(g_player_stakes[cell] & bits))
                continue;
            int i = -1;
            while (List<ByDestructor>::next_live(g_cells[cell], i)) {
                CActive *object =
                    ((MapObject *)g_cells[cell]->elements[i])->vehicle();
                if (!is_aimed_at(object, kinds, bits))
                    continue;
                if (!object->is_seen_by(own) || (object->entry_values[VALUE_UNIT_BITS]
                    & UNIT_NOT_AIMED_AT)
                    || object->position.layer() != layer)
                    continue;
                int length = length_of(size_of(position.x - object->position.x),
                                       size_of(position.y - object->position.y),
                                       size_of(position.z - object->position.z));
                if (best.object) {
                    if (is_vehicle(object)) {
                        if (left_alone(object, kinds)
                            || (!IS_A(best.object, OBJECT_BUILDING)
                                && length >= least))
                            continue;
                    } else if (is_vehicle(best.object) || length >= least
                               || passed_over(object, kinds))
                        continue;
                } else if (left_alone(object, kinds) || passed_over(object, kinds))
                    continue;
                least = length;
                hold(best.object, object);
            }
        }
    }
    return best.object;
}

CActive *CActive::own_find_unit_in_sight(int kinds, unsigned players, int measure, int layers,
                                         int radius)
{
    int nearest = 0x7fffffff;
    int least = 0x7fffffff;
    int most = -1;
    int hottest = -1;
    CActive *best = 0;
    WORD bits = 0;
    WORD own = player_part()->player->player_bit;
    if (players & 1)
        bits = player_part()->player->enemies;
    if (players & 2)
        bits |= player_part()->player->allies;
    if (players & 4)
        bits |= player_part()->player->neutrals;
    if (players & 8)
        bits |= player_part()->player->player_bit;
    if (kinds & 0x30)
        bits |= 0x8000;
    else
        bits &= 0x7fff;
    int x = position.x >> 10;
    int y = position.y >> 10;
    int layer = position.layer();
    const RECT edges = player_part()->get_level()->edges;
    int left = x - radius < edges.left >> 2 ? edges.left >> 2 : x - radius;
    int right = x + radius < edges.right >> 2 ? x + radius : (edges.right - 1) >> 2;
    int top = y - radius < edges.top >> 2 ? edges.top >> 2 : y - radius;
    int bottom = y + radius < edges.bottom >> 2 ? y + radius : (edges.bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = g_circle_columns[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            int cell = row * GRID_WIDTH + column;
            if (!(g_player_stakes[cell] & bits))
                continue;
            int i = -1;
            while (List<Inline>::next_live(g_cells[cell], i)) {
                CActive *object = ((MapObject *)g_cells[cell]->elements[i])->vehicle();
                if (!is_aimed_at(object, kinds, bits))
                    continue;
                if (!object->is_seen_by(own) || object == this
                    || (object->entry_values[VALUE_UNIT_BITS] & UNIT_NOT_AIMED_AT))
                    continue;
                Position at(object->position.x, object->position.y,
                            object->position.z);
                if (at.layer() != layer || left_alone(object, kinds))
                    continue;
                if (IS_A(object, OBJECT_BUILDING)) {
                    if (!(kinds & 8))
                        continue;
                    if ((kinds & 0x40)
                        && (((Building *)object)->building_kind == BUILDING_TUNNEL_ENTRANCE
                            || ((Building *)object)->building_kind == BUILDING_TELEPORT))
                        continue;
                }
                int on = object->weapon_kinds();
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
                    int length = length_of(size_of(position.x - at.x),
                                           size_of(position.y - at.y),
                                           size_of(position.z - at.z));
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
                    if (IS_A(object, OBJECT_ACTIVE)) {
                        int over = object->electronics
                            - object->entry_values[VALUE_MAX_ELECTRONICS];
                        if (over > hottest) {
                            hottest = over;
                            hold(best, object);
                        }
                    }
                    break;
                case 16:
                    if (object->GetHP() < object->max_hp()) {
                        int part = object->GetHP() * 100 / object->max_hp();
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
void CActive::own_find_units_around(int kinds, int players, int layers,
                                 const Position *position, int radius)
{
    if (g_found_units.count > 0) {
        destruct_elements(g_found_units.elements, g_found_units.count);
        g_found_units.count = 0;
    }
    WORD own = player_part()->player->player_bit;
    WORD bits = 0;
    if (players & 1)
        bits = player_part()->player->enemies;
    if (players & 2)
        bits |= player_part()->player->allies;
    if (players & 4)
        bits |= player_part()->player->neutrals;
    if (players & 8)
        bits |= player_part()->player->player_bit;
    if (kinds & 0x30)
        bits |= 0x8000;
    else
        bits &= 0x7fff;
    int x = position->x >> 10;
    int y = position->y >> 10;
    int layer = position->layer();
    const RECT *edges = &player_part()->get_level()->edges;
    int left = x - radius < edges->left >> 2 ? edges->left >> 2 : x - radius;
    int right = x + radius < edges->right >> 2 ? x + radius : (edges->right - 1) >> 2;
    int top = y - radius < edges->top >> 2 ? edges->top >> 2 : y - radius;
    int bottom = y + radius < edges->bottom >> 2 ? y + radius : (edges->bottom - 1) >> 2;
    for (int row = top; row <= bottom; row++) {
        const int *span = g_circle_columns[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            int cell = row * GRID_WIDTH + column;
            if (!(g_player_stakes[cell] & bits))
                continue;
            int i = -1;
            while (List<ByDestructor>::next_live(g_cells[cell], i)) {
                CActive *object =
                    ((MapObject *)g_cells[cell]->elements[i])->vehicle();
                if (!is_aimed_at(object, kinds, bits) || !object->is_seen_by(own)
                    || object == this || (object->entry_values[VALUE_UNIT_BITS]
                        & UNIT_NOT_AIMED_AT))
                    continue;
                Position at(object->position.x, object->position.y,
                            object->position.z);
                if (at.layer() != layer || left_alone(object, kinds))
                    continue;
                if (IS_A(object, OBJECT_BUILDING)
                    && (!(kinds & 8)
                        || ((kinds & 0x40)
                            && (((Building *)object)->building_kind == BUILDING_TUNNEL_ENTRANCE
                                || ((Building *)object)->building_kind == BUILDING_TELEPORT))))
                    continue;
                int on = object->weapon_kinds();
                if (on & 1 ? !(layers & 2) : on & 2 ? !(layers & 4)
                        : on & 0x10 ? !(layers & 8) : !(layers & 1))
                    continue;
                FoundUnit found;
                found.set(object);
                found.distance = length_of(size_of(position->x - at.x),
                                           size_of(position->y - at.y),
                                           size_of(position->z - at.z));
                int index = g_found_units.count;
                array_set_size(&g_found_units, index + 1);
                g_found_units.elements[index] = found;
            }
        }
    }
    g_next_found_unit = 0x7fffffff;
}

int CActive::own_find_units_around_it(int kinds, int players, int layers, int radius)
{
    return find_units_around(kinds, players, layers, &position, radius);
}

// --- what's seen ------------------------------------------------------------

// Whether the ground is nowhere above the straight line between two points
extern "C" int __stdcall is_ground_below_line(int x, int y, int z, int to_x, int to_y, int to_z)
{
    int along = to_x - x;
    int down = to_y - y;
    int up = to_z - z;
    int length = length_of(size_of(along), size_of(down), size_of(up));
    Position at((WORD)x, (WORD)y, (WORD)z);
    Position step(0, 0, 0);
    if (length > 0) {
        step.x = along * 256 / length;
        step.y = down * 256 / length;
        step.z = up * 256 / length;
    }
    int steps = length / 256 - 1;
    for (int i = 0; i < steps; i++) {
        at.add(step);
        if (at.z < g_ground_height[at.y >> 8][at.x >> 8])
            return 0;
    }
    return 1;
}

// Its allies told of a cell that has tiles of g_resources's, unless they go
// on into a cell beside it that its player doesn't see
void CActive::tell_of_resources(int x, int y, int layer)
{
    if (layer != 0)
        return;
    const RECT *level = &player_part()->get_level()->edges;
    int any = 0;
    int further = 0;
    int left = level->left;
    int top = level->top;
    int right = level->right;
    int bottom = level->bottom;
    for (int row = y * 4; row <= y * 4 + 3 && !further; row++)
        for (int column = x * 4; column <= x * 4 + 3; column++) {
            if (!g_resources[row][column])
                continue;
            any = 1;
            if (column == x * 4 && column > left && g_resources[row][column - 1]
                    && !(player_part()->player->player_bit
                         & g_unseen_cells[0][row >> 2][(column - 1) >> 2])
                || column == x * 4 + 3 && column < right - 1 && g_resources[row][column + 1]
                    && !(player_part()->player->player_bit
                         & g_unseen_cells[0][row >> 2][(column + 1) >> 2])
                || row == y * 4 && row > top && g_resources[row - 1][column]
                    && !(player_part()->player->player_bit
                         & g_unseen_cells[0][(row - 1) >> 2][column >> 2])
                || row == y * 4 + 3 && row < bottom - 1 && g_resources[row + 1][column]
                    && !(player_part()->player->player_bit
                         & g_unseen_cells[0][(row + 1) >> 2][column >> 2])) {
                further = 1;
                break;
            }
        }
    if (any && !further)
        say_resources_found(x, y);
}

extern "C" void __stdcall redraw_map_cell(int x, int y, int layer);

// A cell no longer hidden from the players: the map's picture of it drawn
// again if it was from the player here, and its allies told of it if asked
__forceinline void CActive::uncover(int x, int y, int layer, unsigned players, int told)
{
    player_part();                          // asked for, and nothing done with it
    WORD &cell = g_unseen_cells[layer][y][x];
    WORD hidden = cell;
    if (hidden & (WORD)players) {
        cell = hidden & ~(WORD)players;
        if (hidden & g_sight_shown_bit & (WORD)players)
            redraw_map_cell(x, y, layer);
        if (told)
            tell_of_resources(x, y, layer);
    }
}

// An enemy just seen, not a building: said
__forceinline void CActive::meet(CActive *object, const Position *at)
{
    PlayerPart *its = object->player_part();
    PlayerPart *own = player_part();
    if (its && (own->player->enemies & its->player->player_bit)
        && !IS_A(object, OBJECT_BUILDING))
        say_voice_at(4, at);
}

void CActive::look_around()
{
    PlayerPart *part = player_part();
    WORD players = part->friends | part->lent_view;
    WORD hidden = ~player_part()->player->player_bit;
    if ((position.z & 0xe000) == 0)
        uncover_around(players, hidden, 1);
    else
        uncover_around_in_tunnel(players, hidden, 1);
    find_mines_around();
}

void CActive::uncover_around(WORD players, WORD hidden, int told)
{
    Position at(0, 0, 0);
    int height = height_of_top();
    int x = position.x >> 10;
    int y = position.y >> 10;
    int radius = sight_range();
    unsigned hour = g_world_tick >> 6 & 0xff;
    int night = hour < 0x51 || hour >= 0xc3;
    if (night && radius > 1)
        radius--;
    if (player_part()->get_level()->is_heavy_snow_in_cell(x, y, 0) && radius > 1)
        radius--;
    const RECT *edges = &player_part()->get_level()->edges;
    int left = x - radius < edges->left >> 2 ? edges->left >> 2 : x - radius;
    int right = x + radius < edges->right >> 2 ? x + radius : (edges->right - 1) >> 2;
    int top = y - radius < edges->top >> 2 ? edges->top >> 2 : y - radius;
    int bottom = y + radius < edges->bottom >> 2 ? y + radius : (edges->bottom - 1) >> 2;
    int unlit = radius * 1024 / 2;          // how far a vehicle without its lights is seen
    for (int row = top; row <= bottom; row++) {
        const int *span = g_circle_columns[radius][radius - row + y];
        int column = span[0] + x - 32 < left ? left : span[0] + x - 32;
        int last = span[1] + x - 32 > right ? right : span[1] + x - 32;
        for (; column <= last; column++) {
            int cell = row * GRID_WIDTH + column;
            uncover(column, row, 0, players, told);
            if (!(g_player_stakes[cell] & hidden))
                continue;
            int i = -1;
            while (List<Inline>::next_live(g_cells[cell], i)) {
                CActive *object =
                    ((MapObject *)g_cells[cell]->elements[i])->vehicle();
                if (object->is_seen_by_all(players) || object->is_hidden_from(players))
                    continue;
                at = object->position;
                if (at.layer())
                    continue;
                if (!is_ground_below_line(position.x, position.y, height & 0x1fff,
                                          at.x, at.y, object->height_of_top() & 0x1fff))
                    continue;
                if (!night) {
                    if (!object->is_seen_by(players) && object->player_part())
                        meet(object, &at);
                } else if (IS_A(object, OBJECT_ACTIVE)) {
                    if (object->light_mode == 2 && far_apart(position, at) > unlit)
                        continue;
                    if (!object->is_seen_by(players))
                        meet(object, &at);
                }
                object->seen_by_more(players);
            }
        }
    }
}

void CActive::uncover_around_in_tunnel(WORD players, WORD hidden, int told)
{
    Position at(0, 0, 0);
    int x = position.x >> 10;
    int y = position.y >> 10;
    const RECT *edges = &player_part()->get_level()->edges;
    int left = x - 1 < edges->left >> 2 ? edges->left >> 2 : x - 1;
    int right = x + 1 < edges->right >> 2 ? x + 1 : (edges->right - 1) >> 2;
    int top = y - 1 < edges->top >> 2 ? edges->top >> 2 : y - 1;
    int bottom = y + 1 < edges->bottom >> 2 ? y + 1 : (edges->bottom - 1) >> 2;
    uncover(x, y, 1, players, told);
    for (int row = top; row <= bottom; row++)
        for (int column = left; column <= right; column++) {
            int cell = row * GRID_WIDTH + column;
            uncover(column, row, 1, players, told);
            if (!(g_player_stakes[cell] & hidden))
                continue;
            int i = -1;
            while (List<Inline>::next_live(g_cells[cell], i)) {
                CActive *object =
                    ((MapObject *)g_cells[cell]->elements[i])->vehicle();
                if (object->is_seen_by_all(players) || object->is_hidden_from(players))
                    continue;
                at = object->position;
                if (at.layer() != 1
                    || !is_dug_between(position.x, position.y, object->position.x,
                                       object->position.y))
                    continue;
                if (!object->is_seen_by(players) && object->player_part())
                    meet(object, &at);
                object->seen_by_more(players);
            }
        }
}

// --- its commands -----------------------------------------------------------

// What a command's type asks for: 3 for the rest
struct CommandVoice {
    unsigned command_type;
    int message;
};
extern "C" const CommandVoice g_command_voices[6];

static __forceinline int asked_by(unsigned type)
{
    for (unsigned i = 0; i < 6; i++)
        if (g_command_voices[i].command_type == type)
            return g_command_voices[i].message;
    return 3;
}

int CActive::take_command(UnitCommand *command)
{
    WORD type = command->type;
    if (type >= 0x11a && type <= 0x11f) {
        switch (type) {
        case 0x11a:                         // a record begun
            if (!(command_flags & 1)) {
                commands.set_size(0, -1, 1);
                command_index = -1;
                command_flags = 1;
            }
            break;
        case 0x11b:
            command_flags &= ~3;
            break;
        case 0x11c:                         // done
            if (commands.count > 0) {
                command_index = 0;
                command_flags = command_flags & ~3 | 4;
                hold(this->command, commands.elements[0]);
            } else
                command_flags &= ~4;
            break;
        case 0x11d:                         // the quick one
            if (!(command_flags & 2)) {
                if (command_index != -1)
                    command_flags = command_flags & ~1 | 2;
                else if (has_command_in_hand()) {
                    command_index = -2;
                    command_flags = 2;
                } else {
                    commands.set_size(0, -1, 1);
                    command_flags = 2;
                }
            }
            break;
        case 0x11e:
            command_flags &= ~3;
            break;
        case 0x11f:                         // repeated
            command_flags = command_flags & ~3 | 8;
            break;
        }
        return 1;
    }
    if (type >= 5 && type <= 0x8a) {
        say_voice(asked_by(type));
        if (!(command_flags & 3)) {
            command_index = -1;
            commands.remove_all();
            command_flags &= ~4;
            return give_command(command);
        }
        if (command_flags & 1) {
            add(&commands, command);
            return 1;
        }
        if (commands.count == 0) {
            command_flags |= 4;
            add(&commands, command);
            if (has_command_in_hand()) {
                command_index = -2;
                return 1;
            }
            command_index = 0;
            hold(this->command, commands.elements[0]);
        } else {
            add(&commands, command);
            if (command_index != -1)
                return 1;
            command_flags |= 4;
            command_index = commands.count - 1;
            hold(this->command, commands.elements[commands.count - 1]);
        }
        return 1;
    }
    if (type >= 0x120 && type <= 0x150)
        return give_command(command);
    return 0;
}

// Whether a command's target is of a level; where it's kept is read again each time
#define IS_IN(target, level) ((target) && ((MapObject *)(target))->player_part() \
                              && ((MapObject *)(target))->player_part()->get_level() == (level))

void CActive::own_leave_level(Level *level)
{
    int i;
    for (i = 0; i < 4; i++) {
        if (children[i]) {
            __try {
                children[i]->leave_level(level);
            } __except (1) {
            }
        }
    }
    if (command && IS_IN(command->target_object, level))
        clear(command, g_null_object_active);
    if (IS_IN(last_shooter, level))
        clear(last_shooter, g_null_object_active);
    int count = commands.count;
    for (i = 0; i < count;) {
        if (IS_IN(((UnitCommand *)commands.elements[i])->target_object, level)) {
            List<Inline>::remove_at(&commands, i);
            if (i == command_index)
                command_index = -1;
            else if (i < command_index)
                command_index--;
            count--;
        } else
            i++;
    }
}

// --- small ones -------------------------------------------------------------

int CActive::get_last_hit_tick()
{
    return last_hit_tick;
}

int CActive::is_seen_without_lights()
{
    return ~entry_values[VALUE_UNIT_BITS] >> 2 & 1;
}

// Whether it has a weapon, or a second one on it, that fires as 10
int CActive::has_weapon_firing_as_10()
{
    for (int i = 0; i < 4; i++) {
        MapObject *weapon = child(i);
        if (weapon) {
            if (IS_A(weapon, OBJECT_WEAPON)
                && ((Weapon *)weapon)->firing_kind() == 10)
                return 1;
            MapObject *second = weapon->child(0);
            if (second && IS_A(second, OBJECT_WEAPON)
                && ((Weapon *)second)->firing_kind() == 10)
                return 1;
        }
    }
    return 0;
}

void CActive::set_recycle_percent(BYTE percent)
{
    recycle_percent = percent;
}

int CActive::get_recycle_percent()
{
    return recycle_percent;
}

// --- an artefact put on a tile ----------------------------------------------

extern "C" int __stdcall make_delayed_object(int entry, int x, int y, int layer, int number, int message,
                                     int player)
{
    Artefact *artefact = (Artefact *)make_map_object(entry, 0, 1);
    if (!artefact)
        return 0;
    artefact->script_number = number;
    artefact->message_kind = message;
    artefact->only_seen_by = player;
    if (player != -1 && (player >= 16 || !g_players[player]))
        artefact->only_seen_by = -1;
#ifdef PORT                                 // the original looks past the 16 players for a script's 16 or more
    if (player >= 16)
        player = -1;
#endif
    WORD players = 0;
    CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int i = -1;
    while (List<ByDestructor>::next_live(cell, i)) {
        MapObject *object = (MapObject *)cell->elements[i];
        if ((object->class_bits() & 0x1020201) == 0x1020201 && object->position.tile_x() == x
            && object->position.tile_y() == y && object->position.layer() == layer) {
            players = object->players_seeing();
            break;
        }
    }
    if (player != -1 && g_players[player])
        players |= g_players[player]->lent_views | g_players[player]->friends;
    artefact->set_seen_by(players);
    artefact->put_at_tile(x, y, layer, 0, 1);
    artefact->give_up();
    return 1;
}

#ifdef PORT
enum { ARTEFACT_KIND = 0x1020201 };     // src/artefact.h
#endif

extern "C" int __stdcall make_delayed_object_by_name(const char *name, int x, int y, int layer, int number,
                                     int message, int player)
{
    if (!name)
        return 0;
    int entry = g_parameters.find_entry(name);
    if (entry == -1)
        return 0;
#ifdef PORT
    // Another kind has no room for what's set. The game's scripts name no other
    if ((g_parameters.groups.elements[entry >> 16].entry((WORD)entry)->values[0].word & ARTEFACT_KIND)
        != ARTEFACT_KIND)
        return 0;
#endif
    return make_delayed_object(entry, x, y, layer, number, message, player);
}

// Out of line, where the game calls it: no point yet
Position::Position() : x(0), y(0), z(0) {}

SortedFoundUnitArray *CActive::get_found_units()
{
    return &g_found_units;
}
