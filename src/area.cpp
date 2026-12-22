// What happens to an area of a level: the console's commands' and the
// natives KillArea, DamageArea, ShowArea and HideArea's work (0x4d0920,
// 0x4d0ef0, 0x4d1560, 0x4d1800). An area is a point, in tiles, and a radius
// around it; the map's grid (src/array.h) is walked by cells of four tiles.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "lists.h"
#include "arrays.h"

extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit

extern "C" WORD DAT_0078b094;           // the players whose view is shown
extern "C" WORD DAT_008880a0[GRID_WIDTH * GRID_WIDTH];  // by cell, the players' bits with
                                        // something in it
extern "C" void __stdcall FUN_0046fa20(int x, int y, int layer);
extern "C" void __stdcall FUN_0056b430(int left, int top, int right, int bottom, int a, int b);

// The distances' measure: the longer side and half the shorter
static __forceinline int length(int x, int y)
{
    return x < y ? x / 2 + y : y / 2 + x;
}

static __forceinline int magnitude(int a)
{
    return a < 0 ? -a : a;
}

static __forceinline int cells(int radius)
{
    return radius % 4 ? (radius >> 2) + 1 : radius >> 2;
}

// --- arrays a function keeps between its calls ------------------------------

extern "C" Class_00733c70 DAT_0076cf30;     // 0x4d0920's: a cell's objects
extern "C" BYTE DAT_0076cf44;
extern "C" Class_00733c70 DAT_0076cf18;     // 0x4d0ef0's, and their positions
extern "C" Class_0072cd10 DAT_0076cf00;
extern "C" BYTE DAT_0076cf2c;               // bits 0 and 1 for the two

#define DESTRUCT_ARRAY(array, base, T)                                      \
    set_vftable(&array, &base::vftable);                                    \
    if (array.field_4) {                                                    \
        T *gone = (T *)array.field_4;                                       \
        int count = array.field_8;                                          \
        if (count)                                                          \
            for (; count; count--, gone++)                                         \
                gone->destroy();                                                \
        FUN_0071e2bc(array.field_4);                                        \
        array.field_4 = 0;                                                  \
    }                                                                       \
    set_vftable(&array, &Class_0072b394::vftable);

void __cdecl FUN_004d0de0()
{
    DESTRUCT_ARRAY(DAT_0076cf30, Class_00733c80, Reference)
}

void __cdecl FUN_004d14a0()
{
    destruct_array(&DAT_0076cf00, &Class_0072cd20::vftable, DAT_0076cf00.field_4);
}

void __cdecl FUN_004d14e0()
{
    DESTRUCT_ARRAY(DAT_0076cf18, Class_00733c80, Reference)
}

// MFC's RemoveAll of an array that's a variable of its own: given a pointer
// to it instead, VC6 no longer sees that nothing else changes its count
#define REMOVE_ALL(array, release)                                          \
    if (array.field_8 > 0) {                                                \
        Class_0073d150 **gone = (Class_0073d150 **)array.field_4;           \
        int count = array.field_8;                                          \
        if (count)                                                          \
            for (; count; count--, gone++)                                         \
                release::let_go(gone);                                          \
        array.field_8 = 0;                                                  \
    }

static __forceinline void remove_all(Class_0072cd10 *array)
{
    if (array->field_8 > 0)
        array->field_8 = 0;
}

// Whether an area takes in an object: one of the players' given, or with
// bit 15 one of nobody's that can be hit, if its slot 332 says so too
static __forceinline bool is_for(Class_00730aec *object, WORD players)
{
    return (object->FUN_00477690() && (object->FUN_00477690()->field_8->field_30 & players))
        || ((object->FUN_00404110() & 0x201) == 0x201
            && ((Class_007372b8 *)object)->FUN_00546c50_s302() && (players & 0x8000));
}

// The objects in an area destroyed, a cell at a time
extern "C" void __stdcall FUN_004d0920(Class_0073a940 *level, WORD players, int x, int y, int layer,
                                       int radius)
{
    if (!(DAT_0076cf44 & 1)) {
        DAT_0076cf44 |= 1;
        construct_array(&DAT_0076cf30);
        FUN_0071e4c5(FUN_004d0de0);
    }
    REMOVE_ALL(DAT_0076cf30, ByDestructor)
    RECT edges = level->field_8;
    int left = (x - radius) >> 2;
    if (left < (edges.left >> 2))
        left = edges.left >> 2;
    int right = (x + radius) >> 2;
    if (right > ((edges.right - 1) >> 2))
        right = (edges.right - 1) >> 2;
    int top = (y - radius) >> 2;
    if (top < (edges.top >> 2))
        top = edges.top >> 2;
    int bottom = (y + radius) >> 2;
    if (bottom > ((edges.bottom - 1) >> 2))
        bottom = (edges.bottom - 1) >> 2;
    int cell_x = x >> 2;
    int cell_y = y >> 2;
    int reach = cells(radius);
    for (int row = top; row <= bottom; row++)
        for (int column = left; column <= right; column++)
            if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach) {
                int cell = row * GRID_WIDTH + column;
                if ((DAT_008880a0[cell] & players) || (players & 0x8000)) {
                    int i = -1;
                    while (List<ByDestructor>::next_live(DAT_009cc8b8[cell], i)) {
                        Class_00730aec *object = ((Class_00730aec *)
                            DAT_009cc8b8[cell]->field_4[i])->FUN_004775a0();
                        Type_004127b0 position(object->field_24.field_0, object->field_24.field_2,
                                               object->field_24.field_4);
                        if (is_for(object, players)
                            && position.field_4 >> 13 == layer
                            && length(magnitude((position.field_0 >> 8) - x),
                                      magnitude((position.field_2 >> 8) - y)) <= radius)
                            add(&DAT_0076cf30, object);
                    }
                    for (int k = 0; k < DAT_0076cf30.field_8; k++)
                        if (DAT_0076cf30.field_4[k]->field_4 & 2)
                            ((Class_00730aec *)DAT_0076cf30.field_4[k])->FUN_004778d0(0, 0);
                    REMOVE_ALL(DAT_0076cf30, Inline)
                }
            }
    REMOVE_ALL(DAT_0076cf30, Inline)
}

// The objects in an area hit where they are, for a part of the hit points
// they have, in hundredths
extern "C" void __stdcall FUN_004d0ef0(Class_0073a940 *level, WORD players, int x, int y, int layer,
                                       int radius, int percent)
{
    if (!(DAT_0076cf2c & 1)) {
        DAT_0076cf2c |= 1;
        construct_array(&DAT_0076cf18);
        FUN_0071e4c5(FUN_004d14e0);
    }
    if (!(DAT_0076cf2c & 2)) {
        DAT_0076cf2c |= 2;
        construct_array(&DAT_0076cf00);
        FUN_0071e4c5(FUN_004d14a0);
    }
    REMOVE_ALL(DAT_0076cf18, ByDestructor)
    remove_all(&DAT_0076cf00);
    RECT edges = level->field_8;
    int left = (x - radius) >> 2;
    if (left < (edges.left >> 2))
        left = edges.left >> 2;
    int right = (x + radius) >> 2;
    if (right > ((edges.right - 1) >> 2))
        right = (edges.right - 1) >> 2;
    int top = (y - radius) >> 2;
    if (top < (edges.top >> 2))
        top = edges.top >> 2;
    int bottom = (y + radius) >> 2;
    if (bottom > ((edges.bottom - 1) >> 2))
        bottom = (edges.bottom - 1) >> 2;
    int cell_x = x >> 2;
    int cell_y = y >> 2;
    int reach = cells(radius);
    for (int row = top; row <= bottom; row++)
        for (int column = left; column <= right; column++)
            if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach) {
                int cell = row * GRID_WIDTH + column;
                if ((DAT_008880a0[cell] & players) || (players & 0x8000)) {
                    int i = -1;
                    while (List<ByDestructor>::next_live(DAT_009cc8b8[cell], i)) {
                        Class_00730aec *object = ((Class_00730aec *)
                            DAT_009cc8b8[cell]->field_4[i])->FUN_004775a0();
                        Type_004127b0 position(object->field_24.field_0, object->field_24.field_2,
                                               object->field_24.field_4);
                        if (is_for(object, players)
                            && position.field_4 >> 13 == layer
                            && length(magnitude((position.field_0 >> 8) - x),
                                      magnitude((position.field_2 >> 8) - y)) <= radius) {
                            add(&DAT_0076cf18, object);
                            int index = DAT_0076cf00.field_8;
                            DAT_0076cf00.FUN_00416040(index + 1, -1, 1);
                            DAT_0076cf00.field_4[index].copy(position);
                        }
                    }
                    for (int k = 0; k < DAT_0076cf18.field_8; k++)
                        if (DAT_0076cf18.field_4[k]->field_4 & 2) {
                            int damage = ((Class_00730aec *)DAT_0076cf18.field_4[k])->GetHP()
                                         * percent / 100;
                            ((Class_0072b6fc *)DAT_0076cf18.field_4[k])
                                ->FUN_0054a1c0(&DAT_0076cf00.field_4[k], 0, damage, 3);
                        }
                    REMOVE_ALL(DAT_0076cf18, Inline)
                    remove_all(&DAT_0076cf00);
                }
            }
    REMOVE_ALL(DAT_0076cf18, Inline)
    remove_all(&DAT_0076cf00);
}

// The cells of an area shown to players: their bits taken out, and the
// cells' objects told where one's view is shown
extern "C" void __stdcall FUN_004d1560(Class_0073a940 *level, WORD players, int x, int y, int layer,
                                       int radius)
{
    WORD others = ~players;
    RECT edges = level->field_8;
    int reach = cells(radius);
    int cell_x = x >> 2;
    int left = cell_x - reach;
    if (left < (edges.left >> 2))
        left = edges.left >> 2;
    int right = cell_x + reach;
    if (right > ((edges.right - 1) >> 2))
        right = (edges.right - 1) >> 2;
    int cell_y = y >> 2;
    int top = cell_y - reach;
    if (top < (edges.top >> 2))
        top = edges.top >> 2;
    int bottom = cell_y + reach;
    if (bottom > ((edges.bottom - 1) >> 2))
        bottom = (edges.bottom - 1) >> 2;
    int row, column;
    if (DAT_0078b094 & players) {
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++)
                if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach) {
                    WORD &cell = DAT_00767f70[layer][row][column];
                    if (cell & players) {
                        cell &= others;
                        FUN_0046fa20(column, row, layer);
                    } else {
                        cell &= others;
                    }
                }
    } else {
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++)
                if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach)
                    DAT_00767f70[layer][row][column] &= others;
    }
}

// The same in Lost Souls, which can also tell the objects there, by their
// kinds (1 0x201, 2 a building, 4 a wall): shown to the players, unless they
// see them already
#define TELL_OBJECTS                                                           \
    if (kinds) {                                                               \
        int place = row * GRID_WIDTH + column;                                 \
        if (DAT_008880a0[place] & held) {                                      \
            int i = -1;                                                        \
            while (List<Inline>::next_live(DAT_009cc8b8[place], i)) {          \
                Class_007372b8 *object = (Class_007372b8 *)((Class_00730aec *)          \
                    DAT_009cc8b8[place]->field_4[i])->FUN_004775a0();          \
                if (((kinds & 1 && (object->FUN_00404110() & 0x201) == 0x201)  \
                     || (kinds & 2 && (object->FUN_00404110() & 0x10101) == 0x10101)    \
                     || (kinds & 4 && (object->FUN_00404110() & 0xc00101) == 0xc00101)) \
                    && object->field_24.field_4 >> 13 == layer                 \
                    && !object->FUN_005463a0_s306(players))                    \
                    object->FUN_00547ac0_s309(players);                        \
            }                                                                  \
        }                                                                      \
    }

extern "C" void __stdcall LS_004d1d10(Class_0073a940 *level, int players, int x, int y, int layer,
                                      int radius, int kinds)
{
    int others = ~players;
    int held = 0;
    if (kinds & 6)
        held = 0x7fff;
    if (kinds & 1)
        held |= 0x8000;
    RECT edges = level->field_8;
    int reach = cells(radius);
    int cell_x = x >> 2;
    int left = cell_x - reach;
    if (left < (edges.left >> 2))
        left = edges.left >> 2;
    int right = cell_x + reach;
    if (right > ((edges.right - 1) >> 2))
        right = (edges.right - 1) >> 2;
    int cell_y = y >> 2;
    int top = cell_y - reach;
    if (top < (edges.top >> 2))
        top = edges.top >> 2;
    int bottom = cell_y + reach;
    if (bottom > ((edges.bottom - 1) >> 2))
        bottom = (edges.bottom - 1) >> 2;
    int row, column;
    if (DAT_0078b094 & (WORD)players) {
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++)
                if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach) {
                    WORD &cell = DAT_00767f70[layer][row][column];
                    if (cell & (WORD)players) {
                        cell &= others;
                        FUN_0046fa20(column, row, layer);
                    } else {
                        cell &= others;
                    }
                    TELL_OBJECTS
                }
    } else {
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++) {
                if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach)
                    DAT_00767f70[layer][row][column] &= others;
                TELL_OBJECTS
            }
    }
}

// An element of a list by its index, out of line
struct Type_004d2630 {
    Class_0073d150 **LS_004d2630(const int *index);

    Class_00733c70 *field_0;
};

Class_0073d150 **Type_004d2630::LS_004d2630(const int *index)
{
    return (Class_0073d150 **)&field_0->field_4[*index];
}

// The cells of an area hidden from players: their bits put in, and the map
// there drawn again where one's view is shown
extern "C" void __stdcall FUN_004d1800(Class_0073a940 *level, WORD players, int x, int y, int layer,
                                       int radius)
{
    RECT edges = level->field_8;
    int left = (x - radius) >> 2;
    if (left < (edges.left >> 2))
        left = edges.left >> 2;
    int right = (x + radius) >> 2;
    if (right > ((edges.right - 1) >> 2))
        right = (edges.right - 1) >> 2;
    int top = (y - radius) >> 2;
    if (top < (edges.top >> 2))
        top = edges.top >> 2;
    int bottom = (y + radius) >> 2;
    if (bottom > ((edges.bottom - 1) >> 2))
        bottom = (edges.bottom - 1) >> 2;
    int cell_x = x >> 2;
    int cell_y = y >> 2;
    int reach = cells(radius);
    int row, column;
    if (DAT_0078b094 & players) {
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++)
                if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach)
                    DAT_00767f70[layer][row][column] |= players;
        FUN_0056b430(left * 4, top * 4, right * 4 + 3, bottom * 4 + 3, -1, 1);
    } else {
        for (row = top; row <= bottom; row++)
            for (column = left; column <= right; column++)
                if (length(magnitude(column - cell_x), magnitude(row - cell_y)) <= reach)
                    DAT_00767f70[layer][row][column] |= players;
    }
}
