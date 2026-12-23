// The objects in a view (src/scene.h): those in sight gathered, and the
// meshes among them drawn, with what's on them and the marks over them.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "building.h"
#include "game.h"
#include "globals.h"
#include "level.h"
#include "part.h"
#include "player.h"
#include "scene.h"
#include "spans.h"

extern "C" void __stdcall FUN_005fc0a0(float *x, float *y, float *z);   // where the camera is

extern "C" Class_0073a940 *DAT_00767abc;    // the current level
extern "C" int DAT_009dc3d0;            // 1: no image is taken for what's drawn
extern "C" int DAT_009db7e0;            // where the camera is, in 1/256: x,
extern "C" int DAT_009db7dc;            // y
extern "C" int DAT_009db7d8;            // and z

// The console's commands' settings
extern "C" int DAT_007501d0;            // the way every mesh faces, or -1
extern "C" Type_006fe590 DAT_009db874;  // a texture shown
extern "C" int DAT_009db878;            // the meshes in one texture
extern "C" int DAT_009db8c4;            // what isn't seen is drawn too

// The marks over the units and buildings (src/screendraw.cpp)
extern "C" Class_0073ae94 *DAT_009db86c;
extern "C" Class_0073ae94 *DAT_009db868;
extern "C" Class_0073ae94 *DAT_009db864;
extern "C" Class_0073ae94 *LSDAT_009fca30;
extern "C" Class_0073ae94 *LSDAT_009fca2c;

extern "C" const char DAT_00750bf8[];   // what tells of a mesh with no texture
extern "C" const char DAT_00750c0c[];   // that texture's file

// --- gathered ----------------------------------------------------------------------------

#define MARGIN 4                        // tiles more than what's in sight, on each side
#define CELL 4                          // tiles across a cell of the grid

#define IS(object, kind) (((object)->FUN_00404110() & (kind)) == (kind))

static __forceinline int within(int value, int low, int high)
{
    return value < low ? low : value > high ? high : value;
}

// Whether one of an object's tiles is seen
static __forceinline int footprint_seen(Class_007372b8 *object, int x, int y)
{
    for (int i = -3; i < 3; i++)
        for (int j = -3; j < 3; j++)
            if (object->FUN_00548850(i, j) && FUN_00481960(i + x, j + y))
                return 1;
    return 0;
}

// Put in the list it's drawn from, if where it stands is seen
static __forceinline void gather(Class_007372b8 *object)
{
    Class_0073ae94 *mesh = object->field_14;
    mesh->FUN_006060e0(object);
    mesh->FUN_00606fc0(object);
    if (!object->field_54) {
        int x = (WORD)object->field_24.field_0 >> 8;
        int y = (WORD)object->field_24.field_2 >> 8;
        if (corners(x, y) || footprint_seen(object, x, y))
            DAT_009db430.add(object);
    } else if (FUN_00481960((WORD)object->field_24.field_0 >> 8,
                            (WORD)object->field_24.field_2 >> 8)) {
        if (!mesh->field_c && !IS(object, 0x80401))
            DAT_009db430.add(object);
        else if (((Class_0073acf0 *)mesh)->FUN_005d36b0())
            DAT_009db400.add(object);
        else
            DAT_009db418.add(object);
    } else if (IS(object, 0x1100401)) {
        // Its other end may be
        Type_004127b0 end;
        object->FUN_00547ac0_s321(&end);
        if (FUN_00481960((WORD)end.field_0 >> 8, (WORD)end.field_2 >> 8))
            DAT_009db418.add(object);
    }
}

extern "C" void __stdcall FUN_005d3020(int all, int layer)
{
    if (DAT_007518f8 == -1)
        return;
    const RECT &edges = DAT_00767abc->field_8;
    int left = within(DAT_007518f8 - MARGIN, edges.left, edges.right);
    int right = within(DAT_007518fc + MARGIN, edges.left, edges.right);
    int top = within(DAT_00751900 - MARGIN, edges.top, edges.bottom);
    int bottom = within(DAT_00751904 + MARGIN, edges.top, edges.bottom);
    unsigned first_x = (unsigned)left / CELL;
    unsigned end_x = (unsigned)(right + CELL - 1) / CELL;
    unsigned first_y = (unsigned)top / CELL;
    unsigned end_y = (unsigned)(bottom + CELL - 1) / CELL;
    array_set_size_step(&DAT_009db430, 0, -1, 0);
    array_set_size_step(&DAT_009db418, 0, -1, 0);
    array_set_size_step(&DAT_009db400, 0, -1, 0);
    WORD player = DAT_00767a68->FUN_0047e0a0()->field_8->field_30;
    for (unsigned x = first_x; x < end_x; x++) {
        for (unsigned y = first_y; y < end_y; y++) {
            Type_00455890 *cell = (Type_00455890 *)&DAT_009cc8b8[y * GRID_WIDTH + x];
            int index = -1;
            while (cell->FUN_00455890(&index)) {
                Class_007372b8 *object = ((Class_00730aec *)cell->field_0->field_4[index])->FUN_004775b0(0);
                if (object && (WORD)object->field_24.field_4 >> 13 == layer
                    && (all || object->FUN_0054b6c0(player) || DAT_009db8c4))
                    gather(object);
            }
        }
    }
}

// Whether a tree is one of the three kinds that are drawn before the others
int Class_0073acf0::FUN_005d36b0()
{
    return field_370 == 4 || field_370 == 2 || field_370 == 14;
}

// --- drawn -------------------------------------------------------------------------------

// How far something is from the camera, about: the longest way, half the
// next and a quarter of the shortest
static __forceinline int distance(const Class_00730aec *object)
{
    int z = abs((WORD)object->field_24.field_4 - DAT_009db7d8);
    int y = abs((WORD)object->field_24.field_2 - DAT_009db7dc);
    int x = abs((WORD)object->field_24.field_0 - DAT_009db7e0);
    if (x > z) {
        if (x > y) {
            if (y > z)
                return x + y / 2 + z / 4;
            return x + z / 2 + y / 4;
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

// qsort's: the nearer first
extern "C" int FUN_005d36d0(const void *a, const void *b)
{
    int first = distance(*(Class_00730aec *const *)a);
    return distance(*(Class_00730aec *const *)b) - first;
}

#define TILE (1 / 256.0f)               // a position's unit
#define FAR_AWAY 10000.0f
#define NO_SLOT 0x8000                  // a slot the mesh doesn't have
#define MARK_SLOT 0x2d                  // where the marks go

// A place in the node, on the map
#define ALONG(axis)                                                              \
    (float)((double)DAT_009dccd0.field_0[0][axis] * x                            \
            + (double)DAT_009dccd0.field_0[1][axis] * y                          \
            + (double)DAT_009dccd0.field_0[2][axis] * z + DAT_009dccd0.field_0[3][axis])

// The node at an object's slot for the marks, turned as the object is
static __forceinline void put_mark(const Class_00730aec *object)
{
    Type_004127b0 point(0, 0, 0);
    object->field_14->FUN_005f0030(MARK_SLOT, 0, &point);
    put_node((WORD)object->field_24.field_0 * TILE, (WORD)object->field_24.field_2 * TILE,
             height_of(object) * TILE);
    if ((WORD)point.field_0 != NO_SLOT) {
        float x = -(short)point.field_2 * TILE;
        float y = (short)point.field_0 * TILE;
        float z = (short)point.field_4 * TILE;
        DAT_009dccd0.field_0[3][0] = ALONG(0);
        DAT_009dccd0.field_0[3][1] = ALONG(1);
        DAT_009dccd0.field_0[3][2] = ALONG(2);
    }
    turn_node(object->field_2a, -object->field_2b & 0xff, object->field_2c);
    DAT_009dd094 = 0;
}

// The object under the mouse: the first, or a nearer one at a depth
static __forceinline void found(Class_00730aec **under, Class_00730aec *object)
{
    Class_00730aec *old = *under;
    *under = object;
    object->field_8++;
    if (old)
        old->give_up();
}

// A point of the node on the map, all three of its coordinates the same
#define PLACED(axis, along)                                                      \
    ((DAT_009dccd0.field_0[0][axis] + DAT_009dccd0.field_0[1][axis]              \
      + DAT_009dccd0.field_0[2][axis]) * (along) + DAT_009dccd0.field_0[3][axis])
#define ORIGIN 0.0f

// The depth of the node's origin, as the renderer has it. It's no number where
// the node's matrix isn't one, as the original's.
static __forceinline double node_depth()
{
    double x = PLACED(0, ORIGIN) + DAT_009dc840.field_0[0];
    double y = PLACED(1, ORIGIN) + DAT_009dc840.field_0[1];
    double z = PLACED(2, ORIGIN);
    return (DAT_009dc840.field_0[2]
            - ((x * DAT_009dc840.field_64[0] + y * DAT_009dc840.field_64[1])
                   * DAT_009dc840.field_6c[1]
               + z * DAT_009dc840.field_6c[0]))
        * DAT_009dc8bc;
}

// The object's own, by the camera's matrix
static __forceinline double object_depth(const Class_00730aec *object)
{
    double z = height_of(object) * TILE;
    double x = (WORD)object->field_24.field_0 * TILE;
    double y = (WORD)object->field_24.field_2 * TILE;
    return z * DAT_009dc800.field_0[2][2] + x * DAT_009dc800.field_0[0][2]
        + y * DAT_009dc800.field_0[1][2] + DAT_009dc800.field_0[3][2];
}

#define UNDER_MOUSE(depth)                                                       \
    if (!*under && DAT_009db8d0) {                                               \
        *under = object;                                                         \
        object->field_8++;                                                       \
    } else {                                                                     \
        double how_far = depth;                                                  \
        if (nearest > how_far && DAT_009db8d0) {                                 \
            nearest = (float)how_far;                                            \
            found(under, object);                                                \
        }                                                                        \
    }

// A part of an object drawn, at a place in the node kept last: whether the
// mouse is on it
static __forceinline unsigned draw_part(Class_00730aec *part, const float *place)
{
    Class_0073ae94 *mesh = part->field_14;
    put_at(place);
    turn_to(part);
    Type_00608380 matrix = DAT_009dc910[DAT_009dcd7c - 1];
    DAT_009dcd98 = part->field_2b;
    matrix.FUN_005ee050(&DAT_009dccd0);
    DAT_009dccd0 = matrix;
    mesh->field_18 = frames_of(part);
    return mesh->FUN_00604410(part);
}

// Which images an object's faces take, from its harm and its colour, and how
// hot it is
static __forceinline void set_looks(Class_007372b8 *object, Class_0073ae70 *texture)
{
    DAT_009dcd9c = object->FUN_00546c40();
    unsigned harm = object->FUN_005463b0_s49();
    if (harm)
        harm = ((harm - object->GetHP()) << 4) / (harm + 1);
    DAT_009dd094 = (object->FUN_0049bd90_s81() | harm << 12) << 12;
    if (DAT_009db878) {
        DAT_009dc3d0 = 0;
        texture->FUN_005ed240(DAT_009dd094, 0x1000);
        DAT_009dc3d0 = 1;
    }
    DAT_009dd098 = object->field_60 >> 4;
    unsigned most = (WORD)object->FUN_005463b0_s55();
    if (most) {
        unsigned heat = object->GetTemperature();
        unsigned quarter = most >> 2;
        if (most - heat < quarter)
            DAT_009dcff8.field_0[0] =
                (float)((double)(heat - quarter * 3) / quarter + DAT_009dcff8.field_0[0]);
    }
}

// Whether a building shows that it's short of power
static __forceinline int short_of_power(Class_0072c744 *building, WORD player,
                                        Class_00733b90 *part)
{
    if (!building->field_110 || building->field_114 || building->field_4 & 8)
        return 0;
    int kind = building->field_fc;
    if (kind == 1 || kind == 2 || kind == 0x17 || kind == 0x16)
        return 0;
    int needs = building->field_10[53] > 0;
    return needs && !(building->field_120 & 4) && kind != 0x23 && kind != 0x24
        && building->FUN_00477690()->field_8->field_30 == player
        && (unsigned)part->FUN_004c82b0()->field_40 > 80;
}

// The kept faces' textures as the arrays make them and let them go
static __forceinline void construct_elements(Type_005fff60 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof(*elements));
    for (; count; count--, elements++)
        ::new ((void *)&elements->field_0) Type_005ca120;
}

static __forceinline void destruct_elements(Type_005fff60 *elements, int count)
{
    for (; count; count--, elements++)
        if (elements->field_0)
            elements->field_0->FUN_005ed2c0();
}

// Room for so many more kept faces
#define ROOM 10000

extern "C" void __stdcall FUN_005d41e0(Class_00730aec **under)
{
    float nearest = FAR_AWAY;
    Class_00733b90 *part_of_player = DAT_00767a68->FUN_0047e0a0();
    WORD player = part_of_player->field_8->field_30;
    Class_0073ae70 *texture = FUN_005ece90(DAT_00750c0c);
    float x, y, z;
    FUN_005fc0a0(&x, &y, &z);
    DAT_009db7e0 = (int)(x * 256.0f);
    DAT_009db7dc = (int)(y * 256.0f);
    DAT_009db7d8 = (int)(z * 256.0f);
    qsort(DAT_009db430.field_4, DAT_009db430.field_8, sizeof *DAT_009db430.field_4,
          FUN_005d36d0);
    for (int i = 0; i < DAT_009db430.field_8; i++) {
        Class_007372b8 *object = (Class_007372b8 *)DAT_009db430.field_4[i];
        Class_0073ae94 *mesh = object->field_14;
        mesh->field_18 = frames_of(object);
        put_node((WORD)object->field_24.field_0 * TILE, (WORD)object->field_24.field_2 * TILE,
                 height_of(object) * TILE);
        turn_node(DAT_007501d0 != -1 ? DAT_007501d0 : object->field_2a,
                  -object->field_2b & 0xff, object->field_2c);
        set_looks(object, texture);
        if (!((Class_0073af5c *)mesh)->field_5d8.field_2c)
            MessageBoxA(0, DAT_00750bf8, mesh->field_8.chars(), 0);
        if (mesh->FUN_00604410(object) && DAT_009db570 && object->FUN_00546c50_s297())
            UNDER_MOUSE(object_depth(object));
        for (int slot = 0; slot < 4; slot++) {
            Class_00730aec *part = object->FUN_005463a0(slot);
            if (!part)
                continue;
            push_matrix();
            if (draw_part(part, mesh->field_1c[slot]) && DAT_009db570
                && object->FUN_00546c50_s297())
                UNDER_MOUSE(node_depth());
            Class_00730aec *on_it = part->FUN_005463a0(0);
            if (on_it) {
                push_matrix();
                if (draw_part(on_it, part->field_14->field_1c[0]) && DAT_009db570
                    && object->FUN_00546c50_s297())
                    UNDER_MOUSE(node_depth());
                DAT_009dcd7c--;
            }
            pop_matrix();
        }
        DAT_009dcff8 = DAT_009dcfe8;
        DAT_009dc3d0 = 0;

        // The marks over it
        if (object->FUN_005463a0_s307(player) && object->LS_004ede90()) {
            put_mark(object);
            DAT_009db86c->FUN_00604410(0);
        }
        if (IS(object, 0x101)) {
            Class_0072b6fc *unit = (Class_0072b6fc *)object;
            if (unit->field_c3 & 0x11) {
                put_mark(unit);
                DAT_009db868->FUN_00604410(0);
            }
            if (unit->field_4 & 8) {
                put_mark(unit);
                if (IS(unit, 0x10101))
                    LSDAT_009fca30->FUN_00604410(0);
                else
                    DAT_009db864->FUN_00604410(0);
            }
            if (IS(unit, 0x10101)
                && short_of_power((Class_0072c744 *)unit, player, part_of_player)) {
                put_mark(unit);
                LSDAT_009fca2c->FUN_00604410(0);
            }
        }

        if (DAT_009dcdb8 + ROOM > DAT_009dcdc0.field_8) {
            array_set_size_step(&DAT_009dcf50, DAT_009dcf50.field_8 + ROOM * 3, -1, 0);
            array_set_size_step(&DAT_009dcdc0, DAT_009dcdc0.field_8 + ROOM, -1, 0);
        }
    }
    DAT_009dc3d0 = 0;
    if (texture)
        texture->FUN_005ed2c0();
}
