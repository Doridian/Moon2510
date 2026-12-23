// More of the buildings (Class_0072c744, src/building.h): the lines of tiles
// between those that are joined, the points before their doors, their
// production's queue changed, and what their source's others need.
#include <windows.h>
#include "building.h"
#include "lists.h"
#include "vehicle.h"
#include "weapon.h"
#include "effects.h"
#include "objects.h"
#include "mapfind.h"
#include "player.h"
#include "points.h"

extern "C" void *__stdcall FUN_00460d90(unsigned size);
extern "C" int DAT_00740f20;                // ticks a second (20)
extern "C" const Class_0072eaac::Values DAT_0072e9e0;

// The ticks until a weapon has all the ammunition it waits for
static __forceinline int ticks_to_load(const Class_0072d8d4 *weapon)
{
    if (weapon->field_80 >= weapon->field_90)
        return weapon->field_84;
    int lacking = weapon->field_90 - weapon->field_80;
    if (lacking == 1)
        return weapon->field_88;
    return ((const Type_0044c910 *)weapon->field_10)->field_84 * (lacking - 1) + weapon->field_88;
}

// An array of positions a function keeps from one call to the next: made at
// its first call, given back as the program ends
struct KeptPositions : public Room<Class_0072cd10> {
    __forceinline KeptPositions()
    {
        Class_0072cd10 *array = operator->();
        array->field_4 = 0;
        array->field_10 = 0;
        array->field_c = 0;
        array->field_8 = 0;
        set_vftable(array, &Class_0072cd10::vftable);
    }
    __forceinline ~KeptPositions()
    {
        Class_0072cd10 *array = operator->();
        set_vftable(array, &Class_0072cd20::vftable);
        if (array->field_4) {
            FUN_0071e2bc(array->field_4);
            array->field_4 = 0;
        }
        set_vftable(array, &Class_0072b394::vftable);
    }
    __forceinline void empty()
    {
        if (operator->()->field_8 > 0)
            operator->()->field_8 = 0;
    }
};

// The buildings of a list that are on and wait for a source, within its reach:
// what they need, summed
static __forceinline int waiting_need(Class_0072c744 *source, Class_0072bcd4 **buildings, int need)
{
    int i = -1;
    while (List<ByDestructor>::next_live(*buildings, i)) {
        Class_0072c744 *building = (Class_0072c744 *)(*buildings)->field_4[i];
        if (building->field_118 && building->field_110 && !(building->field_4 & 8)
            && source->FUN_00420680(&building->field_24))
            need += building->values()->field_d4;
    }
    return need;
}

// --- the tiles between two --------------------------------------------------

// The tiles on the line between two, each once
extern "C" void __stdcall FUN_004123e0(Class_0072cd10 *tiles, Type_0042cb30 from, Type_0042cb30 to)
{
    int first = 1;
    if (tiles->field_8 > 0)
        tiles->field_8 = 0;
    WORD tile_x = from.field_0;
    WORD tile_y = from.field_2;
    WORD x = from.field_0 * 256 + 128;
    WORD y = from.field_2 * 256 + 128;
    WORD end_x = to.field_0 * 256 + 128;
    WORD end_y = to.field_2 * 256 + 128;
    int down = size_of(y - end_y);
    int across = size_of(x - end_x);
    int length = across < down ? across / 2 + down : down / 2 + across;
    short step_x = 0;
    short step_y = 0;
    if (length > 0) {
        step_x = (end_x - x) * 64 / length;
        step_y = (end_y - y) * 64 / length;
    }
    int last = 0;
    int steps = length / 64 + (length % 64 != 0);
    do {
        if (steps == 0) {
            if (tile_x == end_x >> 8 && tile_y == end_y >> 8 && !first)
                return;
            last = 1;
        } else
            steps--;
        if (x >> 8 != tile_x || y >> 8 != tile_y || first) {
            tile_x = x >> 8;
            tile_y = y >> 8;
            int index = tiles->field_8;
            tiles->set_size(index + 1);
            tiles->field_4[index].copy(Type_004127b0(tile_x, tile_y, 0));
            first = 0;
        }
        x += step_x;
        y += step_y;
    } while (!last);
}

// Which of two tiles is the further down, or along: the line starts there
#define TILE_KEY(x, y) (((y) << 16) + (x))

int Class_0072c744::FUN_0042d460(const Type_004127b0 *point, int x, int y)
{
    static KeptPositions tiles;
    tiles.empty();
    Type_004127b0 from(Type_004127b0::unset);
    Type_004127b0 to(Type_004127b0::unset);
    if (TILE_KEY(field_24.field_0, field_24.field_2)
        > TILE_KEY(point->field_0, point->field_2) * 256 + 0x800080) {
        from.field_0 = field_24.tile_x();
        from.field_2 = field_24.tile_y();
        from.field_4 = 0;
        to.copy(*point);
    } else {
        from.copy(*point);
        to.field_0 = field_24.tile_x();
        to.field_2 = field_24.tile_y();
        to.field_4 = 0;
    }
    FUN_004123e0((Class_0072cd10 *)tiles.words, by_value(from), by_value(to));
    for (int i = tiles->field_8 - 1; i >= 0; i--)
        if (x == tiles->field_4[i].field_0 && y == tiles->field_4[i].field_2) {
            tiles.empty();
            return 0;
        }
    tiles.empty();
    return 1;
}

// Whether a building is near a tile between it and another
extern "C" int __stdcall FUN_0042a240(int x, int y, int layer, const RECT *edges);

int Class_0072c744::FUN_0042dab0(Class_0072c744 *other)
{
    static KeptPositions tiles;
    Type_004127b0 from(0, 0, 0);
    tiles.empty();
    if (!other)
        return 0;
    RECT edges = FUN_00477690()->FUN_004c82b0()->field_8;
    int layer = field_24.layer();
    Type_004127b0 to(0, 0, 0);
    if (TILE_KEY(field_24.field_0, field_24.field_2)
        > TILE_KEY(other->field_24.field_0, other->field_24.field_2)) {
        from.field_0 = field_24.tile_x();
        from.field_2 = field_24.tile_y();
        to.field_0 = other->field_24.tile_x();
        to.field_2 = other->field_24.tile_y();
    } else {
        from.field_0 = other->field_24.tile_x();
        from.field_2 = other->field_24.tile_y();
        to.field_0 = field_24.tile_x();
        to.field_2 = field_24.tile_y();
    }
    FUN_004123e0((Class_0072cd10 *)tiles.words, by_value(from), by_value(to));
    int last = tiles->field_8 - 1;
    for (int i = 1; i < last; i++)
        if (FUN_0042a240(tiles->field_4[i].field_0, tiles->field_4[i].field_2, layer, &edges)) {
            tiles.empty();
            return 1;
        }
    tiles.empty();
    return 0;
}

// A line from the further down of two buildings' tiles to the other
static __forceinline void line_between(KeptPositions &tiles, Class_0072c744 *building,
                                       Class_0072c744 *other, Type_004127b0 &from,
                                       Type_004127b0 &to)
{
    if (TILE_KEY(building->field_24.field_0, building->field_24.field_2)
        > TILE_KEY(other->field_24.field_0, other->field_24.field_2)) {
        from.field_0 = building->field_24.tile_x();
        from.field_2 = building->field_24.tile_y();
        to.field_0 = other->field_24.tile_x();
        to.field_2 = other->field_24.tile_y();
    } else {
        from.field_0 = other->field_24.tile_x();
        from.field_2 = other->field_24.tile_y();
        to.field_0 = building->field_24.tile_x();
        to.field_2 = building->field_24.tile_y();
    }
    FUN_004123e0((Class_0072cd10 *)tiles.words, by_value(from), by_value(to));
}

static __forceinline void line_between(KeptPositions &tiles, Class_0072c744 *building,
                                       Class_0072c744 *other)
{
    Type_004127b0 from(0, 0, 0);
    Type_004127b0 to(0, 0, 0);
    line_between(tiles, building, other, from, to);
}

// The ground shut to those that would cross a side or a corner of a tile
// opened again: the sides 0 to 3 (the top, the right, the bottom, the left),
// the corners 4 to 7
static __forceinline void open_side(int x, int y, int layer, int side)
{
    int column = side == 1 || side == 6 ? x + 1 : x;
    if (side == 7)
        column--;
    int row = side == 7 || side == 2 || side == 6 ? y + 1 : y;
    DAT_008dc8a0[row][column] &= ~(1 << ((side / 4 + layer * 2 + 2) * 2 + side % 2));
}

// The corner that the line crosses from a tile to the one before
static __forceinline void open_corner(KeptPositions &tiles, int i, int layer)
{
    const Type_004127b0 *tile = &tiles->field_4[i];
    if (tile[0].field_0 == tile[-1].field_0 || tile[0].field_2 == tile[-1].field_2)
        return;
    int side;
    if (tile[-1].field_0 < tile[0].field_0)
        side = tile[-1].field_2 <= tile[0].field_2 ? 7 : 4;
    else
        side = tile[-1].field_2 <= tile[0].field_2 ? 6 : 5;
    open_side(tile[0].field_0, tile[-1].field_2, layer, side);
}

void Class_0072c744::FUN_0042cba0()
{
    static KeptPositions tiles;
    field_284 = 1;
    for (int n = 0; n < 2; n++) {
        if (!field_270[n] || !field_278[n] || !field_268[n] || field_268[n]->field_8 <= 0)
            continue;
        tiles.empty();
        int layer = field_24.layer();
        line_between(tiles, this, field_270[n]);
        int last = tiles->field_8 - 1;
        int i;
        for (i = 1; i < last; i++) {
            int x = tiles->field_4[i].field_0;
            int y = tiles->field_4[i].field_2;
            open_side(x, y, layer, 0);
            open_side(x, y, layer, 1);
            open_side(x, y, layer, 2);
            open_side(x, y, layer, 3);
            open_side(x, y, layer, 4);
            open_side(x, y, layer, 5);
            open_side(x, y, layer, 7);
            open_side(x, y, layer, 6);
            open_corner(tiles, i, layer);
        }
        if (tiles->field_8 > 1)
            open_corner(tiles, i, layer);
        tiles.empty();
    }
}

// A tile of the line, read again each time as the original does
#define TILE(i) tiles->field_4[i].field_0, tiles->field_4[i].field_2

// A vehicle beside a tile that steps to it, held
static __forceinline void find_coming(Held<Class_0073d150> &found, Held<Class_00732688> &coming,
                                      KeptPositions &tiles, int i, int layer)
{
    const Type_004127b0 *tile = &tiles->field_4[i];
    int left = tile->field_0 - 1;
    int right = tile->field_0 + 1;
    int bottom = tile->field_2 + 1;
    for (int y = tile->field_2 - 1; y <= bottom && !coming.field_0; y++)
        for (int x = left; x <= right; x++) {
            FUN_005499b0(x, y, layer, &found.field_0);
            if (found.field_0 && (found.field_0->FUN_00404110() & 0xc00101) == 0xc00101
                && ((Class_00732688 *)found.field_0)->FUN_004b2c10(TILE(i), layer)) {
                start(coming.field_0, found.field_0);
                break;
            }
        }
}

// What is on a cell for the pathfinder, by layer: 1 a vehicle on its way
static __forceinline int standing(int layer, int x, int y)
{
    return DAT_008dc8a0[y][x] >> (layer * 3 + 12) & 7;
}

int Class_0072c744::FUN_0042d020(int index)
{
    static KeptPositions tiles;
    Held<Class_0072b6fc> object(0, 0);
    int hit = 0;
    tiles.empty();
    if (!field_270[index] || !field_278[index])
        return 0;
    int layer = field_24.layer();
    line_between(tiles, this, field_270[index]);
    int last = tiles->field_8 - 1;
    for (int i = 1; i < last; i++) {
        FUN_00548d30(TILE(i), layer, (Class_0073d150 **)&object.field_0);
        if (object.field_0) {
            if ((object.field_0->FUN_00404110() & 0x10101) == 0x10101
                && ((Class_0072c744 *)object.field_0)->field_fc == 0x1b
                && shares_with(object.field_0))
                continue;
            if (object.field_0->field_4 & 2) {
                if (object.field_0->FUN_0054a260(1))
                    FUN_0042cba0();
                hit = 1;
            }
        } else if (standing(layer, TILE(i)) == 1) {
            Held<Class_0073d150> found(0, 0);
            Held<Class_00732688> vehicle(0, 0);
            find_coming(found, vehicle, tiles, i, layer);
            if (vehicle.field_0) {
                if (vehicle.field_0->FUN_0054a260(1))
                    FUN_0042cba0();
                hit = 1;
            }
        }
    }
    tiles.empty();
    return hit;
}

// Whether an object on the line between two keeps them from being joined
__forceinline int Class_0072c744::keeps_apart(Class_0072b6fc *object)
{
    if ((object->FUN_00404110() & 0x10101) == 0x10101
        && ((Class_0072c744 *)object)->field_fc != 0x24
        && (((Class_0072c744 *)object)->field_fc != 0x1b || !shares_with(object)))
        return 1;
    return (object->FUN_00404110() & 0x201) == 0x201
        && ((object->field_10[0x54 / 4] & 6)
            || ((object->field_10[0x54 / 4] & 0x80)
                && (object->FUN_00404110() & 0x20201) != 0x20201));
}

int Class_0072c744::FUN_0042dcf0(Class_0072c744 *other)
{
    static KeptPositions tiles;
    tiles.empty();
    if (!other)
        return 0;
    line_between(tiles, this, other);
    int last = tiles->field_8 - 1;
    for (int i = 1; i < last; i++) {
        if ((DAT_008dc8a0[tiles->field_4[i].field_2][tiles->field_4[i].field_0] & 0x7000) == 0x4000) {
            Held<Class_0072b6fc> object(0, 0);
            FUN_00549010(TILE(i), 0, (Class_0073d150 **)&object.field_0);
            if (object.field_0 && keeps_apart(object.field_0))
                return 1;
        }
    }
    tiles.empty();
    return 0;
}

// The beams between it and another gone
static __forceinline void end_beams(Class_0072cd50 *&list)
{
    int i = -1;
    while (List<Inline>::next_live(list, i)) {
        Held<Class_0073a350> beam((Class_0073a350 *)list->field_4[i]);
        beam.field_0->FUN_0055b3f0();
    }
    if (list && list->field_8 > 0) {
        destruct_held((Class_0073d150 **)list->field_4, list->field_8, (Inline *)0);
        list->field_8 = 0;
    }
}

extern "C" BYTE DAT_0075e2e4;           // whether the tiles' array has been made

// The tiles between two buildings being joined
POINTS(DAT_0075e2d0, FUN_0042cb60)

void Class_0072c744::FUN_0042c0d0(Class_0072c744 *other, int on, int a)
{
    NEED(DAT_0075e2d0, DAT_0075e2e4, 1, FUN_0042cb60)
    KeptPositions &tiles = *(KeptPositions *)&DAT_0075e2d0;
    Held<Class_0072b6fc> object(0, 0);
    tiles.empty();
    int place;
    for (place = 0; place < 2; place++)
        if (field_270[place] == other)
            break;
    if (place >= 2) {
        tiles.empty();
        return;
    }
    field_278[place] = on;
    int theirs;
    for (theirs = 0; theirs < 2; theirs++)
        if (other->field_270[theirs] == this)
            break;
    if (theirs < 2) {
        other->field_278[theirs] = on;
        int layer = field_24.layer();
        Type_004127b0 from(0, 0, 0);
        Type_004127b0 to(0, 0, 0);
        line_between(tiles, this, other, from, to);
        if (!a) {
            int last = tiles->field_8 - 1;
            if (on) {
                int held_up = 0;
                for (int i = 1; i < last; i++) {
                    FUN_00548d30(TILE(i), layer, (Class_0073d150 **)&object.field_0);
                    if (object.field_0) {
                        if (keeps_apart(object.field_0))
                            goto changed;
                        if ((object.field_0->FUN_00404110() & 0x10101) != 0x10101
                            || ((Class_0072c744 *)object.field_0)->field_fc != 0x1b
                            || !shares_with(object.field_0))
                            held_up = 1;
                    } else if (standing(layer, TILE(i)) == 1) {
                        Held<Class_0073d150> found(0, 0);
                        Held<Class_00732688> vehicle(0, 0);
                        find_coming(found, vehicle, tiles, i, layer);
                        if (vehicle.field_0)
                            held_up = 1;
                    }
                }
                if (held_up) {
                    field_150 = 0xe;
                    field_280 |= 1 << place;
                }
                for (int n = 0; n < 2; n++) {
                    Class_0073a350 *made = (Class_0073a350 *)FUN_00460d90(sizeof(Class_0073a350));
                    made = made ? made->FUN_0055b000() : 0;
                    made->FUN_004768f0(values()->field_140);
                    made->FUN_0055b1e0(this, other, n);
                    made->give_up();
                }
            } else {
                field_280 &= ~(1 << place);
                if (!field_280)
                    field_150 = 0;
                other->field_280 &= ~(1 << theirs);
                if (!other->field_280)
                    other->field_150 = 0;
                end_beams(field_268[place]);
                end_beams(other->field_268[theirs]);
            }
        changed:
            RECT edges;
            if (from.field_0 < to.field_0) {
                edges.left = from.field_0 - 1;
                edges.right = to.field_0 + 1;
            } else {
                edges.left = to.field_0 - 1;
                edges.right = from.field_0 + 1;
            }
            if (from.field_2 < to.field_2) {
                edges.top = from.field_2 - 1;
                edges.bottom = to.field_2 + 1;
            } else {
                edges.top = to.field_2 - 1;
                edges.bottom = from.field_2 + 1;
            }
            Class_0073a940 *level = FUN_00477690()->FUN_004c82b0();
            if (edges.right - edges.left < 4)
                edges.right = edges.left + 4;
            if (edges.bottom - edges.top < 5)
                edges.bottom = edges.top + 4;
            if (edges.left < level->field_8.left)
                edges.left = level->field_8.left;
            if (edges.top < level->field_8.top)
                edges.top = level->field_8.top;
            if (edges.right >= level->field_8.right)
                edges.right = level->field_8.right - 1;
            if (edges.bottom >= level->field_8.bottom)
                edges.bottom = level->field_8.bottom - 1;
            level->FUN_00561180(&edges, layer);
        }
    }
    tiles.empty();
}

// The cells of the grid that a tile is in, and is beside
extern "C" int __stdcall FUN_0042a240(int x, int y, int layer, const RECT *edges)
{
    static KeptPositions cells;
    Held<Class_00730aec> object(0, 0);
    cells.empty();
    Class_0072cd10 *list = (Class_0072cd10 *)cells.words;
    Type_004127b0 cell(x >> 2, y >> 2, layer);
    int at = list->field_8;
    list->FUN_00416040(at + 1, -1, 1);
    list->field_4[at].FUN_00413220(&cell);
    if ((x & 3) == 0) {
        if (x - 1 >= edges->left) {
            Type_004127b0 beside(cell.field_0 - 1, cell.field_2, layer);
            at = list->field_8;
            list->FUN_00416040(at + 1, -1, 1);
            list->field_4[at].FUN_00413220(&beside);
        }
    } else if ((x & 3) == 3 && x + 1 < edges->right) {
        at = list->field_8;
        list->FUN_00416040(at + 1, -1, 1);
        list->field_4[at].copy(Type_004127b0(cell.field_0 + 1, cell.field_2, layer));
    }
    int step = 0;
    if ((y & 3) == 0) {
        if (y - 1 >= edges->top)
            step = -1;
    } else if ((y & 3) == 3 && y + 1 < edges->bottom) {
        step = 1;
    }
    if (step) {
        at = list->field_8;
        list->FUN_00416040(at + 1, -1, 1);
        list->field_4[at].copy(Type_004127b0(cell.field_0, cell.field_2 + step, layer));
    }
    for (int i = 0; i < list->field_8; i++) {
        Class_00733c70 *&objects =
            DAT_009cc8b8[list->field_4[i].field_2 * GRID_WIDTH + list->field_4[i].field_0];
        int n = -1;
        while (List<ByDestructor>::next_live(objects, n)) {
            hold(object.field_0,
                 (Class_00730aec *)((Class_00730aec *)objects->field_4[n])->FUN_004775a0());
            if ((object.field_0->FUN_00404110() & 0x10101) == 0x10101
                && ((Class_0072c744 *)object.field_0)->FUN_0042a640(x, y, layer)) {
                cells.empty();
                return 1;
            }
        }
    }
    cells.empty();
    return 0;
}

// A unit added to those of the building joined to it
void Class_0072c744::FUN_0042be60(Class_0073d150 *object, Class_0072c744 *other)
{
    for (int i = 0; i < 2; i++)
        if (field_270[i] == other) {
            if (!field_268[i])
                field_268[i] = new_array((Class_0072cd50 *)0);
            add_inline((Class_0072bcd4 *)field_268[i], object);     // the same shape
            return;
        }
}

// --- the points before its doors --------------------------------------------

// The buildings that have points before their doors, by kind
static __forceinline int has_doors(const Type_00417cb0 *values)
{
    int kind = values->field_7c;
    if (kind == 6 || kind == 0x21 || kind == 5 || kind == 0x10 || kind == 0x19 || kind == 0x1e
        || kind == 0x1d)
        return 1;
    if ((kind == 9 || kind == 0x1f || kind == 0x20 || kind == 10 || kind == 0xb)
        && (values->field_f4 & 0x31))
        return 1;
    return 0;
}

int Class_0072c744::FUN_0042a640(int x, int y, int layer)
{
    if (layer != field_24.layer())
        return 0;
    if (has_doors(values()))
        return FUN_0042a790(x, y, layer, &field_24, field_2a);
    if (field_fc == 0x1a && field_238 && !(field_238->field_4 & 4)
        && (field_238->FUN_00404110() & 0x10101) == 0x10101) {
        Class_0072c744 *building = (Class_0072c744 *)field_238;
        if (has_doors(building->values()))
            return building->FUN_0042a790(x, y, layer, &field_24, field_2a);
    }
    return 0;
}

// Whether a tile is one of those points', the building being at a position
int Class_0072c744::FUN_0042a790(int x, int y, int layer, const Type_004127b0 *position,
                                 int direction)
{
    Type_004127b0 offset(0, 0, 0);
    int kind = values()->field_7c;
    int slot;
    if (kind == 6 || kind == 0x21 || kind == 5 || kind == 0x10 || kind == 0x1e || kind == 0x19)
        slot = 0x2f;
    else if (kind == 0x1d)
        slot = 0x30;
    else {
        field_14->FUN_005f0100(0x14, direction, &offset);
        if (offset.field_0 != 0x8000) {
            Type_004127b0 point(position);
            point.add(offset);
            if (x == point.field_0 >> 8 && y == point.field_2 >> 8)
                return 1;
        }
        slot = 0x15;
    }
    field_14->FUN_005f0100(slot, direction, &offset);
    if (offset.field_0 == 0x8000)
        return 0;
    Type_004127b0 point(position);
    point.add(offset);
    if (x == point.field_0 >> 8 && y == point.field_2 >> 8)
        return 1;
    return 0;
}

void Class_0072c744::FUN_0042e850(Type_004127b0 *point, int *direction, int slot)
{
    Type_004127b0 offset(0, 0, 0);
    if (slot == -1) {
        slot = field_1f4;
        field_1f4 = field_1f4 == 0;
    }
    field_14->FUN_005f0100(slot + 0x14, field_2a, &offset);
    point->copy(field_24);
    point->add(offset);
    *direction = field_14->field_1e0[slot + 0x14].field_6;
    *direction += field_2a;
    if (slot != 2) {
        DWORD tile = DAT_008dc8a0[point->tile_y()][point->tile_x()];
        int layer = point->layer();
        if ((tile >> (layer * 3 + 12) & 7) == 4
            || !(1 << ground(tile, layer) & (WORD)DAT_0073a890)) {
            field_14->FUN_005f0100((slot == 0) + 0x14, field_2a, &offset);
            if (offset.field_0 != 0x8000) {
                point->copy(field_24);
                point->add(offset);
                *direction = field_14->field_1e0[(slot == 0) + 0x14].field_6;
                *direction += field_2a;
            }
        }
    }
    if ((*direction & 0x1f) < 0xf)
        *direction = (BYTE)*direction & 0xe0;
    else
        *direction = (BYTE)(((BYTE)*direction & 0xe0) + 0x20);
}

// --- what it makes ----------------------------------------------------------

static __forceinline int last_of(const Class_0072b6a0 *ids, int id)
{
    if (ids->field_8 <= 0)
        return -1;
    for (int i = ids->field_8 - 1; i >= 0; i--)
        if (ids->field_4[i] == id)
            return i;
    return -1;
}

// A record put in its queue; or the last of it taken out, and the money given
// back for the one it's making
void Class_0072c744::FUN_0042ea30(int id, int on)
{
    if (on) {
        field_1a8.add_sized(id);
        if (field_150 == 0) {
            field_150 = 9;
            field_1c8 = 0;
        }
        return;
    }
    int i = last_of(&field_1a8, id);
    if (i == -1)
        return;
    if (field_150 != 0) {
        FUN_004107b0(0xb, 0);
        if (field_150 == 1 && i == field_1c8) {
            field_1a8.remove_at(i);
            field_1c8--;
            if (field_1cc && last_of(&field_1a8, id) != -1)
                return;
            FUN_00477690()->FUN_004c90d0(field_1ec, 6);
            if (field_1c0 && field_1c4 > 0) {
                FUN_00477690()->FUN_004c91c0(field_1c4);
                field_1c4 = 0;
            }
            field_150 = 9;
            field_1c8++;
            return;
        }
        if (i < field_1c8) {
            field_1a8.remove_at(i);
            field_1c8--;
            return;
        }
    }
    field_1a8.remove_at(i);
}

// An object it's to work on (0x434e80's), held
void Class_0072c744::LS_0042b930(Class_00730aec *object)
{
    hold(field_238, object);
    field_25c = -1;
    field_248 = 0;
    if (!(values()->field_134.bits_0 & 3)) {
        FUN_00477830(0x20);
        field_1a0 = 40;
        field_150 = 0x15;
        return;
    }
    field_150 = 0x13;
    if (values()->field_134.bits_0 & 2) {
        set_frame(2, field_14->frames(2) - 1);
        set_frame(1, 0);
    } else
        set_frame(2, 0);
    FUN_004778a0(2);
}

// --- what its source gives --------------------------------------------------

// What's taken of its source, with what those waiting for it need
int Class_0072c744::FUN_00422db0()
{
    if (!field_174) {
        if (field_10c && field_10c != this)
            return field_10c->FUN_00422db0();
        return 0;
    }
    int need = field_18c + field_184;
    need = waiting_need(this, FUN_00477690()->FUN_004cb610(), need);
    need = waiting_need(this, FUN_00477690()->FUN_004cb620(), need);
    return need;
}

// --- where it's shot at, kind 0x11 ------------------------------------------

// Whether its weapon has nothing left; for the rest, whether it's repairing
// or being sold
int Class_0072c744::FUN_0042eed0()
{
    if (field_fc == 0x11) {
        if (field_70[0]) {
            return ticks_to_load((Class_0072d8d4 *)field_70[0]) < 1;
        }
    } else if (field_150 == 10 || field_fc == 0x14 && field_150 == 0x2a)
        return 1;
    return 0;
}

// The seconds until that
int Class_0072c744::FUN_0042ef50()
{
    if (field_fc != 0x11) {
        if (field_150 == 12)
            return field_1a0 / DAT_00740f20;
        return values()->field_128 / DAT_00740f20;
    }
    if (field_70[0])
        return ticks_to_load((Class_0072d8d4 *)field_70[0]) / DAT_00740f20;
    return 0;
}

// An object the target of its weapon of the kind 2, unless that has one
void Class_0072c744::FUN_004285a0(Class_00732114 *shot)
{
    for (int i = 0; i < 4; i++) {
        if (field_70[i] && (field_70[i]->FUN_00404110() & 0x102) == 0x102
            && ((Class_0072d8d4 *)field_70[i])->FUN_0044dc30()) {
            ((Class_0072d8d4 *)field_70[i])->FUN_00455490((Class_0073d150 *)shot);
            return;
        }
    }
}

// Its armour against each of the kinds, as 0x72e9e0 has them; other numbers
// for those with a weapon taken down, and the kinds 0x10 and 0x1b
void Class_0072c744::FUN_0041eb80(Class_0072eaac *values)
{
    values->field_4 = DAT_0072e9e0;
    int *value = values->field_4.field_0;
    if (FUN_00415240()) {
        value[16] = 16;
        value[17] = 16;
        value[18] = 16;
        value[19] = 16;
        value[20] = 16;
        value[21] = 16;
        value[26] = 16;
        value[27] = 16;
        value[59] = 16;
    }
    if (field_fc == 0x10) {
        value[28] = 31;
        value[29] = 31;
        value[30] = 31;
        value[31] = 31;
    }
    if (field_fc == 0x1b) {
        value[53] = 41;
        value[54] = 41;
    }
}
