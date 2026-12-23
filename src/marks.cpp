// The marks on the map's tiles (src/marks.h; vtable 0x736788): the place of
// the order the player is giving, the orders already given, the buildings'
// reach.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "levels.h"
#include "unit.h"
#include "building.h"
#include "command.h"
#include "lists.h"
#include "game.h"
#include "interface.h"
#include "view.h"
#include "terrain.h"
#include "console.h"
#include "builder.h"
#include "vehicle.h"
#include "spans.h"
#include "arrays.h"
#include "marks.h"
#include "mesh.h"
#include "points.h"
#include "serial.h"

// The null objects the game stores in a slot it clears: 0, in .rdata
static Class_0073d150 *const DAT_0073675c = 0;

// The console's interface.DrawWaterBasePlaces, and whether it's there
extern "C" int DAT_00748ea0;
extern "C" int DAT_00789cb8;

// By tile, a bit: whether 0x5439c0 has found how it is, and whether it can
// have a building of kind 7; by layer, how
extern "C" DWORD DAT_00787cb8[0x800];
extern "C" DWORD DAT_00785cb8[0x800];
extern "C" DWORD DAT_00781cb8[2 * 0x800];

// Whether a bridge can begin at a tile, two wide or one
extern "C" int __stdcall FUN_004402b0(int x, int y, int layer);
extern "C" int __stdcall FUN_004403e0(int x, int y, int layer);

// Whether a work can be done at a point (src/builder.cpp)
extern "C" int __stdcall FUN_0043fc90(int work, int x, int y, int layer,
                                      const Type_004127b0 *position, const RECT *edges, int own,
                                      int any);

// By row, what the camera shows of a dragged rectangle
extern "C" Type_004812f0 DAT_007814b8[256];

extern "C" int FUN_004911e0();          // whether it's as the camera shows it (src/interface.cpp)

// By cell, players' bits as DAT_00767f70's
extern "C" WORD DAT_00769f70[GRID_WIDTH][GRID_WIDTH];

// By tile: bits 0 to 2, 1 where an order's place can't be (0x53bad0)
extern "C" BYTE DAT_008780a0[256][256];

// The deleting destructors' vtables
class Class_00736788 { public: static const Vftable vftable; };

// The mark of a tile
static __forceinline void set_mark(int x, int y, int layer, int mark)
{
    DAT_008dc8a0[y][x] = DAT_008dc8a0[y][x] & ~(0x1f << (layer * 5 + 22)) | mark << (layer * 5 + 22);
}

static __forceinline void destruct_elements(Class_00736764 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_00537d50(0);
}

static __forceinline void destruct_elements(Class_00736760 *elements, int count)
{
    for (; count; count--, elements++)
        elements->FUN_00537720(0);
}

static __forceinline void destruct_elements(Type_00544a00 *, int)
{
}

static __forceinline void destruct_elements(Type_004127b0 *, int)
{
}

// An array destroyed: its base's destructor, then the arrays' root's
template <class A>
static __forceinline void destroy_array(A *array, const Vftable *base)
{
    set_vftable(array, base);
    if (array->field_4) {
        destruct_elements(array->field_4, array->field_8);
        FUN_0071e2bc(array->field_4);
        array->field_4 = 0;
    }
    set_vftable(array, &Class_0072b394::vftable);
}

// MFC's RemoveAt with a count of one, inline
__forceinline void Class_0073678c::remove_at(int index)
{
    int move = field_8 - (index + 1);
    destruct_elements(&field_4[index], 1);
    if (move)
        memcpy((void *)&field_4[index], &field_4[index + 1], move * sizeof *field_4);
    field_8--;
}

__forceinline void Class_00736768::remove_at(int index)
{
    int move = field_8 - (index + 1);
    destruct_elements(&field_4[index], 1);
    if (move)
        memcpy((void *)&field_4[index], &field_4[index + 1], move * sizeof *field_4);
    field_8--;
}

__forceinline void Class_00736760::construct()
{
    field_c = 0;
    field_10 = 0;
    construct_array(&field_30);
    field_4a.clear();
    field_50.clear();
    new (&field_56) Type_004127b0;
    new (&field_60) Type_004127b0;
    field_68 = 0;
    set_vftable(this, &vftable);
}

__forceinline void Class_00736760::destroy()
{
    set_vftable(this, &vftable);
    let_go(field_68);
    destroy_array(&field_30, &Class_0072cd20::vftable);
    let_go(field_10);
    let_go(field_c);
}

// A mark of a function's own
#define MADE_MARK(name)                                                         \
    int name##_room[sizeof(Class_00736760) / sizeof(int)];                      \
    Class_00736760 &name = *(Class_00736760 *)name##_room;                      \
    name.construct()

// The console's variable, as the program starts
extern "C" void FUN_00538180()
{
    BYTE made[sizeof(Type_006f0090)];
    Type_006f0090 *variable = (Type_006f0090 *)made;
    DAT_00789cb8 = variable->FUN_006f0090("interface.DrawWaterBasePlaces", DAT_00748ea0)
                       ->FUN_006f1480();
    variable->destruct();
}

// A unit's marks set or taken away
__forceinline void mark_one(Type_005381f0 *marks, Class_00736764 *orders, int on)
{
    int count = orders->field_1c.field_8;
    for (int i = 0; i < count; i++)
        marks->FUN_005432c0(&orders->field_1c.field_4[i], on);
}

// Every unit's
__forceinline void Type_005381f0::mark_orders(int on)
{
    int count = field_94.field_8;
    for (int i = 0; i < count; i++)
        mark_one(this, &field_94.field_4[i], on);
}

// All that's shown, marked
__forceinline void Type_005381f0::mark_all(int on)
{
    if (field_70)
        FUN_0053e2b0(on);
    if (field_88)
        FUN_0053e5b0(on);
    if (field_8c)
        mark_orders(on);
}

// The same with the orders' out of line
__forceinline void Type_005381f0::show()
{
    if (field_70)
        FUN_0053e2b0(1);
    if (field_88)
        FUN_0053e5b0(1);
    if (field_8c)
        FUN_00543220(1);
}

// The building held marked where it is
__forceinline void Type_005381f0::mark_building(int on)
{
    Class_00730aec *building = field_54;
    const RECT *edges = &field_20->FUN_004c82b0()->field_8;
    FUN_0053ca20(edges, building, &field_3c, field_58, field_48, on);
}

// Kind 7's place, from one tile to another
__forceinline void Type_005381f0::mark_between(int on)
{
    int border = field_20->FUN_004c82b0()->field_34;
    const RECT *edges = &field_20->FUN_004c82b0()->field_8;
    FUN_0053c430(*edges, border, &field_3c, &field_42,
                 field_3c.field_4, field_10, field_14, field_1c, field_18, on);
}

static __forceinline int same(const RECT &a, const RECT &b)
{
    return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
}

// Whether an order's layers have one
static __forceinline int fits(int layers, int layer)
{
    if (layers == 3)
        return 1;
    if (layers == 1) {
        if (layer == 0)
            return 1;
        return 0;
    }
    if (layers == 2 && layer == 1)
        return 1;
    return 0;
}

// Whether a bridge's first tile is still to be given
__forceinline int Type_005381f0::waits() const
{
    return field_8 == 3 && field_24 == 4 || field_8 == 4 && field_24 == 6;
}

// The building held is of kind 7, and its places are drawn
#define DRAWS_WATER                                                             \
    (DAT_00748ea0 && field_8 == 8 && field_54 &&                                \
     ((Type_00417cb0 *)field_54->field_10)->field_7c == 7)

// The places found forgotten
__forceinline void Type_005381f0::clear_found()
{
    if (DRAWS_WATER)
        memset(DAT_00787cb8, 0, sizeof DAT_00787cb8);
}

// Whether the current view shows the surface (0 without one)
static __forceinline int view_surface()
{
    Class_0073c828 *view = current_view();
    if (view)
        return DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8].field_84 == 0;
    return 0;
}

// The same, the view and its camera got by their functions
static __forceinline int camera_surface()
{
    if (current_view())
        return DAT_009dc7e0.field_4[FUN_00403080(-1)->FUN_004030c0(-1)->field_8].field_84 == 0;
    return 0;
}

// And the view alone
static __forceinline int shown_surface()
{
    if (current_view()) {
        Class_0073c828 *view = FUN_00403080(-1);
        return DAT_009dc7e0.field_4[view->field_20[view->field_1c]->field_8].field_84 == 0;
    }
    return 0;
}

Type_005381f0 *Type_005381f0::FUN_005381f0()
{
    construct_array(&field_28);
    field_3c.clear();
    field_42.clear();
    field_54 = 0;
    field_5c = 0;
    field_60.left = 0;
    field_60.top = 0;
    field_60.right = 0;
    field_60.bottom = 0;
    construct_array(&field_74);
    construct_array(&field_94);
    set_vftable(this, &Class_00736788::vftable);
    field_4 = 0;
    field_4c = -1;
    field_24 = 0;
    field_58 = 0;
    field_9 = 0;
    field_20 = 0;
    field_10 = 0;
    field_14 = 1;
    field_18 = 1;
    field_1c = 1;
    field_70 = 0;
    field_88 = 0;
    field_8c = 1;
    field_90 = 1;
    field_a8 = 0;
    FUN_0053d720();
    if (DAT_00748ea0)
        memset(DAT_00787cb8, 0, sizeof DAT_00787cb8);
    return this;
}

void Type_005381f0::FUN_00538460()
{
    set_vftable(this, &Class_00736788::vftable);
    destroy_array(&field_94, &Class_007367bc::vftable);
    destroy_array(&field_74, &Class_007367ac::vftable);
    let_go(field_5c);
    let_go(field_54);
    destroy_array(&field_28, &Class_0072cd20::vftable);
}

void Type_005381f0::FUN_005389c0()
{
    FUN_0053d720();
    mark_all(1);
    FUN_0053d410();
}

void Type_005381f0::FUN_00538a60()
{
    if (field_24)
        FUN_0053b500();
    clear(field_54, DAT_0073675c);
    clear(field_5c, DAT_0073675c);
    if (field_94.field_4) {
        destruct_elements(field_94.field_4, field_94.field_8);
        FUN_0071e2bc(field_94.field_4);
        field_94.field_4 = 0;
    }
    field_94.field_8 = field_94.field_c = 0;
}

void Type_005381f0::FUN_00538b30(Class_00733b90 *part)
{
    if (field_20)
        mark_all(0);
    field_20 = part;
    if (part) {
        if (field_70)
            FUN_0053de20();
        if (field_94.field_8 > 0 && field_94.field_4[0].field_4 == 0) {
            field_94.remove_at(0);
        }
        field_a8 = 0;
        if (field_70 || field_88) {
            if (field_70)
                FUN_0053e2b0(0);
            if (field_88)
                FUN_0053e5b0(0);
            if (field_70)
                FUN_0053e2b0(1);
            if (field_88)
                FUN_0053e5b0(1);
        }
        if (!field_24) {
            int left = field_20->FUN_004c82b0()->field_8.left;
            field_3c.field_0 = (field_20->FUN_004c82b0()->field_8.right + left) / 2;
            int top = field_20->FUN_004c82b0()->field_8.top;
            field_3c.field_2 = (field_20->FUN_004c82b0()->field_8.bottom + top) / 2;
            field_3c.field_4 = 0;
        }
    }
    FUN_0053d720();
}

void Type_005381f0::FUN_00539180(BYTE layers, int shown, int a)
{
    field_9 = layers;
    field_c = shown;
    field_8 = 0;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    field_24 = 1;
    mark_orders(0);
    mark_all(1);
}

void Type_005381f0::FUN_00539290(BYTE layers, int command)
{
    field_9 = layers;
    field_8 = 1;
    FUN_005396c0(command, &field_10, &field_14, &field_18, &field_1c, 0);
    field_24 = 2;
}

void Type_005381f0::FUN_005392d0(BYTE layers, int command)
{
    field_9 = layers;
    field_8 = 2;
    FUN_005396c0(command, &field_10, &field_14, &field_18, &field_1c, 0);
    field_24 = 2;
}

void Type_005381f0::FUN_00539310(BYTE layers)
{
    field_9 = layers;
    field_8 = 3;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    field_24 = 4;
    field_3c.field_4 = !view_surface();
    DAT_00767a68->FUN_00481360(&field_60);
    FUN_0053d270(1);
}

void Type_005381f0::FUN_005393b0(BYTE layers)
{
    field_9 = layers;
    field_8 = 4;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    field_24 = 6;
    field_3c.field_4 = !view_surface();
    DAT_00767a68->FUN_00481360(&field_60);
    FUN_0053d270(1);
}

void Type_005381f0::FUN_00539450(BYTE layers)
{
    field_9 = layers;
    field_8 = 5;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    field_24 = 8;
}

void Type_005381f0::FUN_00539490(BYTE layers)
{
    field_9 = layers;
    field_8 = 6;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    field_24 = 10;
}

void Type_005381f0::FUN_005394d0(BYTE layers, int command)
{
    field_9 = layers;
    field_8 = 7;
    FUN_005396c0(command, &field_10, &field_14, &field_18, &field_1c, 0);
    field_24 = 2;
}

void Type_005381f0::FUN_00539510(int entry, BYTE layers)
{
    field_9 = layers;
    field_8 = 8;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    field_24 = 1;
    field_4c = entry;
    clear(field_54, FUN_00475550(entry, field_20, 1));
    field_3c.field_0 = 0;
    field_3c.field_2 = 0;
    clear_found();
    if (DRAWS_WATER) {
        DAT_00767a68->FUN_00481360(&field_60);
        FUN_005439c0(&field_60, field_3c.field_4, field_58, 1);
    }
}

void Type_005381f0::FUN_00539600(Class_00730aec *builder, BYTE layers)
{
    field_9 = layers;
    field_8 = 9;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    field_24 = 1;
    hold(field_5c, builder);
    field_4c = ((Type_00417cb0 *)field_5c->field_10)->field_dc;
    clear(field_54, FUN_00475550(field_4c, field_20, 1));
    field_3c.field_0 = 0;
    field_3c.field_2 = 0;
}

// The kinds of ground a unit goes on: 1 land, 2 water, 3 both
static __forceinline int ground_kinds(Class_00730aec *unit)
{
    switch (unit->field_10[38] >> 3 & 7) {
    case 1:
        return 3;
    case 2:
        return 2;
    default:
        return 1;
    }
}

// A command's marks: whether it's of an area, the kinds of ground, and the
// marks where it can and can't be
void Type_005381f0::FUN_005396c0(int command, int *a, BYTE *kinds, int *mark, int *other,
                                 Class_00730aec *builder)
{
    if (command == 2) {
        *a = 0;
        *kinds = 1;
        *mark = 1;
        *other = 1;
        return;
    }
    if (command >= 0x68 && command <= 0x71 || command >= 0x72 && command <= 0x72) {
        *a = 0;
        *kinds = 1;
        *mark = 1;
        *other = 1;
        return;
    }
    if (command >= 0x7c && command <= 0x85) {
        *a = 0;
        *kinds = 1;
        *mark = 1;
        *other = 1;
        return;
    }
    switch (command) {
    case 0x21:
        *a = 1;
        *kinds = 0x18;
        *mark = 0x12;
        *other = 0x13;
        return;
    case 0x22:
        *a = 1;
        *kinds = 0x18;
        *mark = 0x10;
        *other = 0x11;
        return;
    case 0x23:
        *a = 1;
        *kinds = 0x11;
        *mark = 0x14;
        *other = 0x15;
        return;
    case 0x161:
        *a = 1;
        *kinds = 0x31;
        *mark = 0x14;
        *other = 0x15;
        return;
    case 0x24:
        *a = 1;
        *kinds = 0x11;
        *mark = 0x10;
        *other = 0x11;
        return;
    case 0x29:
    case 0x2a:
    case 0x2b:
    case 0x2c:
        *a = 1;
        *kinds = 0;
        *mark = 0x1b;
        *other = 0x1c;
        if (builder)
            *kinds |= ground_kinds(builder);
        else {
            Type_00455890 *list = DAT_00767a68->FUN_0047edc0();
            int index = -1;
            while (List<Inline>::next_live(list->field_0, index)) {
                Class_00730aec *unit = (Class_00730aec *)list->field_0->field_4[index];
                if ((unit->FUN_00404110() & 0x8c00101) == 0x8c00101 && unit->FUN_00477690() &&
                    DAT_00767a68->FUN_0047e0a0()->field_8->field_30 ==
                        unit->FUN_00477690()->field_8->field_30)
                    *kinds |= ground_kinds(unit);
            }
        }
        if (!*kinds)
            *kinds = 1;
        if (*kinds & 1)
            *kinds |= 4;
        return;
    }
    *a = 0;
    *kinds = 1;
    *mark = 1;
    *other = 1;
}

void Type_005381f0::FUN_0053b390()
{
    if (field_8 != 8 || field_24 != 1 || !field_54)
        return;
    if (DRAWS_WATER)
        FUN_005439c0(&field_60, field_3c.field_4, field_58, 0);
    clear_found();
    mark_building(0);
    mark_all(1);
    field_58 = (field_58 + 1) % 4;
    FUN_00539a20(field_3c.field_0, field_3c.field_2, field_3c.field_4, 0, 1, -1);
}

void Type_005381f0::FUN_0053b500()
{
    if (!field_24) {
        clear(field_54, DAT_0073675c);
        clear(field_5c, DAT_0073675c);
        return;
    }
    switch (field_8) {
    case 0:
        field_24 = 0;
        if (field_c) {
            set_mark(field_3c.field_0, field_3c.field_2, field_3c.field_4, 0);
            show();
        }
        break;
    case 1:
    case 2:
        if (field_24 == 3) {
            FUN_0053bd80(&field_28, field_3c.field_4, field_18, field_1c, 0);
            show();
        }
        break;
    case 7:
        if (field_24 == 3) {
            mark_between(0);
            show();
        }
        break;
    case 8:
        if (DRAWS_WATER)
            FUN_005439c0(&field_60, field_3c.field_4, field_58, 0);
        mark_building(0);
        show();
        clear(field_54, DAT_0073675c);
        clear(field_5c, DAT_0073675c);
        break;
    case 9:
        FUN_0053d0b0(&field_3c, field_48, 0);
        show();
        clear(field_54, DAT_0073675c);
        clear(field_5c, DAT_0073675c);
        break;
    case 3:
        if (field_24 == 4)
            FUN_0053d270(0);
        else if (field_24 == 5) {
            FUN_0053c190(&field_28, field_3c.field_4, 0);
            show();
        }
        break;
    case 4:
        if (field_24 == 6)
            FUN_0053d270(0);
        else if (field_24 == 7) {
            FUN_0053c190(&field_28, field_3c.field_4, 0);
            show();
        }
        break;
    case 5:
        if (field_24 == 9) {
            FUN_0053c300(&field_28, field_3c.field_4, 0);
            show();
        }
        break;
    case 6:
        if (field_24 == 11) {
            FUN_0053c300(&field_28, field_3c.field_4, 0);
            show();
        }
        break;
    }
    field_24 = 0;
}

void Type_005381f0::FUN_0053b9a0(Type_004127b0 *tile)
{
    tile->copy(field_3c);
}

void Type_005381f0::FUN_0053b9d0(int *entry, Type_004127b0 *tile, int *direction)
{
    *entry = field_4c;
    tile->copy(field_3c);
    if (field_8 == 8)
        *direction = field_58;
    else
        *direction = 0;
    clear(field_54, DAT_0073675c);
    clear(field_5c, DAT_0073675c);
}

void Type_005381f0::FUN_0053ba90(Type_004127b0 *from, Type_004127b0 *to)
{
    from->copy(field_3c);
    to->copy(field_42);
}

// Whether an order can be on a tile, by the kinds of ground its units take
// (bits: 1 land, 2 water, 4 the ground of kind 5 as well, 8 anything but
// water with nothing on it, 16 not the ground of kind 6); any for one
// without
static __forceinline int can_be(int x, int y, int layer, int asks, int kinds)
{
    int can = 0;
    if (!asks)
        return 1;
    if (kinds & 8) {
        DWORD cell = DAT_008dc8a0[y][x];
        if (!(DAT_0073a894 & 1 << ground(cell, layer)) && occupant(x, y, layer) == 0 &&
            (layer || (DAT_008dc8a0[y][x] & 15) != 5) && (DAT_008780a0[y][x] & 7) != 1 &&
            (!(kinds & 16) || layer || (cell & 15) != 6))
            can = 1;
    } else {
        if (kinds & 1) {
            DWORD cell = DAT_008dc8a0[y][x];
            if (((WORD)DAT_0073a890 & 1 << ground(cell, layer)) &&
                (!(kinds & 16) || layer || (cell & 15) != 6) &&
                (occupant(x, y, layer) == 0 && (layer || (DAT_008dc8a0[y][x] & 15) != 5) ||
                 (kinds & 4) && ground(cell, layer) == 5))
                can = 1;
        }
        if ((kinds & 2) && (DAT_0073a894 & 1 << ground(DAT_008dc8a0[y][x], layer)))
            can = 1;
    }
    return can;
}

// A level's edges less its border and a tile
static __forceinline void shrink(RECT &edges, int border)
{
    edges.left += border + 1;
    edges.right += -1 - border;
    edges.top += border + 1;
    edges.bottom += -1 - border;
}

void Type_005381f0::FUN_0053bad0(RECT edges, int border, Class_0072cd10 *tiles, int layer, int a,
                                 int kinds)
{
    shrink(edges, border);
    int count = tiles->field_8;
    for (int i = 0; i < count; i++) {
        Type_004127b0 *tile = &tiles->field_4[i];
        Type_004127b0 where(tile);
        int x = where.field_0;
        int y = where.field_2;
        if (x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom) {
            // (0x20: only near a friend's starting place)
            int can = can_be(x, y, layer, a, kinds);
            if (a && can && (kinds & 0x20) && !field_20->LS_004d1090(x, y, layer))
                can = 0;
            tile->field_4 = can;
        } else {
            tile->field_4 = 0;
        }
    }
}

void Type_005381f0::FUN_0053be70(RECT edges, int border, Class_0072cd10 *tiles, int a, int kinds,
                                 int mark, int other, int on)
{
    shrink(edges, border);
    int count = tiles->field_8;
    int shown = 0;
    for (int i = 0; i < count; i++) {
        Type_004127b0 tile(&tiles->field_4[i]);
        int x = tile.field_0;
        int y = tile.field_2;
        int layer = tile.field_4;
        if (!(DAT_00767f70[layer][y >> 2][x >> 2] & field_20->field_8->field_30) && x >= edges.left &&
            x < edges.right && y >= edges.top && y < edges.bottom) {
            if (on)
                shown = can_be(x, y, layer, a, kinds) ? mark : other;
        } else
            shown = on ? other : 0;
        set_mark(x, y, layer, shown);
    }
}

void Type_005381f0::FUN_0053c430(RECT edges, int border, const Type_004127b0 *from,
                                 const Type_004127b0 *to, int layer, int a, int kinds, int other,
                                 int mark, int on)
{
    shrink(edges, border);
    int first_x, first_y, last_x, last_y;
    if (to->field_2 >= from->field_2) {
        first_y = from->field_2;
        last_y = to->field_2;
    } else {
        first_y = to->field_2;
        last_y = from->field_2;
    }
    if (to->field_0 >= from->field_0) {
        first_x = from->field_0;
        last_x = to->field_0;
    } else {
        first_x = to->field_0;
        last_x = from->field_0;
    }
    int shown = 0;
    for (int y = first_y; y <= last_y; y++)
        for (int x = first_x; x <= last_x; x++) {
            if (!(DAT_00767f70[layer][y >> 2][x >> 2] & field_20->field_8->field_30) &&
                x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom) {
                if (on)
                    shown = can_be(x, y, layer, a, kinds) ? mark : other;
            } else
                shown = on ? other : 0;
            set_mark(x, y, layer, shown);
        }
}

void Type_005381f0::FUN_0053bd80(Class_0072cd10 *tiles, int layer, int mark, int other, int on)
{
    int count = tiles->field_8;
    for (int i = 0; i < count; i++) {
        Type_004127b0 tile(tiles->field_4[i].field_0, tiles->field_4[i].field_2,
                           tiles->field_4[i].field_4);
        int shown;
        if (on) {
            if (tile.field_4 &&
                !(DAT_00767f70[layer][tile.field_2 >> 2][tile.field_0 >> 2] &
                  field_20->field_8->field_30))
                shown = mark;
            else
                shown = other;
        } else
            shown = 0;
        set_mark(tile.field_0, tile.field_2, layer, shown);
    }
}

void Type_005381f0::FUN_0053c190(Class_0072cd10 *tiles, int layer, int on)
{
    int count = tiles->field_8;
    if (on) {
        for (int i = 0; i < count; i++) {
            Type_004127b0 tile(&tiles->field_4[i]);
            int mark;
            if (!(DAT_00767f70[layer][tile.field_2 >> 2][tile.field_0 >> 2] &
                  field_20->field_8->field_30)) {
                switch (tile.field_4) {
                case 0:
                    mark = 24;
                    break;
                case 1:
                    mark = 23;
                    break;
                case 2:
                    mark = 22;
                    break;
                default:
                    mark = 24;
                    break;
                }
            } else
                mark = 24;
            set_mark(tile.field_0, tile.field_2, layer, mark);
        }
    } else {
        for (int i = 0; i < count; i++) {
            Type_004127b0 tile(&tiles->field_4[i]);
            set_mark(tile.field_0, tile.field_2, layer, 0);
        }
    }
}

void Type_005381f0::FUN_0053c300(Class_0072cd10 *tiles, int layer, int on)
{
    int count = tiles->field_8;
    if (on) {
        for (int i = 0; i < count; i++) {
            Type_004127b0 tile(&tiles->field_4[i]);
            int mark;
            switch (tile.field_4) {
            case 0:
                mark = 26;
                break;
            case 1:
                mark = 25;
                break;
            default:
                mark = 26;
                break;
            }
            set_mark(tile.field_0, tile.field_2, layer, mark);
        }
    } else {
        for (int i = 0; i < count; i++) {
            Type_004127b0 tile(&tiles->field_4[i]);
            set_mark(tile.field_0, tile.field_2, layer, 0);
        }
    }
}

// The mark by what 0x41e4c0 says of a building on a tile
static __forceinline int gather_mark(int how)
{
    if (how == 0)
        return 6;
    if (how == 1)
        return 7;
    if (how == 2)
        return 8;
    return how == 3 ? 9 : 6;
}

void Type_005381f0::FUN_0053d0b0(const Type_004127b0 *tile, int how, int on)
{
    int mark;
    if (on)
        mark = gather_mark(how);
    else
        mark = 0;
    set_mark(tile->field_0, tile->field_2, tile->field_4, mark);
}

void Type_005381f0::FUN_0053d140(Class_00730aec *object, Type_004127b0 *tile, int mark, int on)
{
    if (on) {
        if (!object)
            return;
        Type_004127b0 now(&object->field_24);
        now.field_0 >>= 8;
        now.field_2 >>= 8;
        now.field_4 >>= 13;
        if (now.field_0 != tile->field_0 || now.field_2 != tile->field_2 ||
            now.field_4 != tile->field_4)
            set_mark(tile->field_0, tile->field_2, tile->field_4, 0);
        tile->copy(now);
        if (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46())
            return;
    }
    set_mark(tile->field_0, tile->field_2, tile->field_4, on ? mark : 0);
}

void Type_005381f0::FUN_0053d270(int on)
{
    int (__stdcall *can)(int, int, int) = FUN_004402b0;
    if (field_8 != 3)
        can = FUN_004403e0;
    if (on) {
        for (int y = field_60.top; y <= field_60.bottom; y++)
            for (int x = field_60.left; x <= field_60.right; x++)
                if (!(DAT_00767f70[0][y >> 2][x >> 2] & field_20->field_8->field_30) &&
                    can(x, y, 0))
                    set_mark(x, y, 0, 22);
    } else {
        for (int y = field_60.top; y <= field_60.bottom; y++)
            for (int x = field_60.left; x <= field_60.right; x++)
                set_mark(x, y, 0, 0);
        mark_all(1);
    }
}

void Type_005381f0::FUN_0053d410()
{
    if (FUN_0053d500()) {
        RECT edges = field_20->FUN_004c82b0()->field_8;
        if (DAT_009dcd8c >= edges.left && DAT_009dcd8c < edges.right &&
            DAT_009dcd90 >= edges.top && DAT_009dcd90 < edges.bottom)
            FUN_00539a20(DAT_009dcd8c, DAT_009dcd90, !view_surface(), 0, 1, -1);
    } else if (waits())
        FUN_0053d270(1);
}

int Type_005381f0::FUN_0053d500()
{
    if (!field_24)
        return 0;
    switch (field_8) {
    case 0:
        return 1;
    case 1:
    case 2:
        return field_24 != 2;
    case 7:
        return field_24 != 2;
    case 3:
        return field_24 != 4;
    case 4:
        return field_24 != 6;
    case 5:
        return field_24 != 8;
    case 6:
        return field_24 != 10;
    case 8:
        return 1;
    case 9:
        return 1;
    }
    return 0;
}

void Type_005381f0::FUN_0053d590()
{
    field_4 = 0;
}

void Type_005381f0::FUN_0053d5a0()
{
    if (field_4-- > 0)
        return;
    field_4 = field_90 ? 10 : 15;
    BYTE changed = FUN_00540cf0();
    if (changed) {
        FUN_005437a0(changed);
        return;
    }
    if (waits()) {
        Inline_006ffa90 shown;
        DAT_00767a68->FUN_00481360(&shown);
        if (!same(shown, field_60)) {
            FUN_0053d270(0);
            mark_all(1);
            field_60 = shown;
            FUN_0053d270(1);
        }
    } else
        FUN_00543cf0(1);
}

void Type_005381f0::FUN_0053d720()
{
    DAT_00a30474[1] = 1;
    DAT_00a30474[2] = 2;
    DAT_00a30474[3] = 5;
    DAT_00a30474[4] = 4;
    DAT_00a30474[5] = 8;
    DAT_00a30474[6] = 9;
    DAT_00a30474[7] = 10;
    DAT_00a30474[8] = 11;
    DAT_00a30474[10] = 20;
    DAT_00a30474[11] = 21;
    DAT_00a30474[12] = 22;
    DAT_00a30474[13] = 23;
    DAT_00a30474[14] = 6;
    DAT_00a30474[15] = 16;
    DAT_00a30474[16] = 17;
    DAT_00a30474[17] = 18;
    DAT_00a30474[18] = 19;
    DAT_00a30474[19] = 14;
    DAT_00a30474[20] = 15;
    DAT_00a30474[21] = 24;
    DAT_00a30474[22] = 25;
    DAT_00a30474[23] = 26;
    DAT_00a30474[24] = 12;
    DAT_00a30474[25] = 13;
    DAT_00a30474[26] = 27;
    DAT_00a30474[27] = 63;
    DAT_00a30474[0] = 0;
    DAT_00a30474[28] = 61;
    DAT_00a30474[9] = 6;
    DAT_00a30474[29] = 3;
    DAT_00a30474[30] = 7;
}

void Type_005381f0::FUN_0053d860(int drawn, const Type_004127b0 *from, const Type_004127b0 *to,
                                 int camera, BYTE keys)
{
    if (!FUN_004911e0())
        FUN_0053d8b0(drawn, from, to, keys);
    else
        FUN_0053dab0(drawn, from, to, camera, keys);
}

// A dragged rectangle's mark, by the keys held
static __forceinline int drag_mark(int drawn, BYTE keys)
{
    int mark;
    if (drawn) {
        switch (keys) {
        case 0:
            mark = 1;
            break;
        case 1:
            mark = 2;
            break;
        case 2:
            mark = 3;
            break;
        default:
            mark = 1;
            break;
        }
    } else
        mark = 0;
    return mark;
}

void Type_005381f0::FUN_0053d8b0(int drawn, const Type_004127b0 *from, const Type_004127b0 *to,
                                 BYTE keys)
{
    int layer = !shown_surface();
    int top, bottom, left, right;
    if (to->field_2 >= from->field_2) {
        top = from->field_2;
        bottom = to->field_2;
    } else {
        top = to->field_2;
        bottom = from->field_2;
    }
    if (to->field_0 >= from->field_0) {
        left = from->field_0;
        right = to->field_0;
    } else {
        left = to->field_0;
        right = from->field_0;
    }
    int mark = drag_mark(drawn, keys);
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++)
            set_mark(x, y, layer, mark);
    if (!drawn)
        mark_all(1);
}

void Type_005381f0::FUN_0053dab0(int drawn, const Type_004127b0 *from, const Type_004127b0 *to,
                                 int camera, BYTE keys)
{
    int layer = !camera_surface();
    int mark = drag_mark(drawn, keys);
    const RECT *edges = &field_20->FUN_004c82b0()->field_8;
    FUN_00480ce0(edges, from->field_0, from->field_2,
                               to->field_0, to->field_2, camera, DAT_007814b8);
    for (int y = 0; y < 256; y++)
        if (DAT_007814b8[y].field_0 != -1)
            for (int x = DAT_007814b8[y].field_0; x <= DAT_007814b8[y].field_4; x++)
                set_mark(x, y, layer, mark);
    if (!drawn)
        mark_all(1);
}

void Type_005381f0::FUN_0053dc90()
{
    field_70 = !field_70;
    if (field_70) {
        FUN_0053de20();
        FUN_0053e2b0(1);
        if (field_88)
            FUN_0053e5b0(1);
        if (field_8c)
            mark_orders(1);
    } else {
        FUN_0053e2b0(0);
        if (field_74.field_8 > 0)
            field_74.field_8 = 0;
        if (field_88)
            FUN_0053e5b0(1);
        if (field_8c)
            mark_orders(1);
    }
    FUN_0053d410();
}

void Type_005381f0::FUN_0053dd60(int found)
{
    if (!field_70)
        return;
    if (!found)
        FUN_0053e2b0(0);
    FUN_0053de20();
    FUN_0053e2b0(1);
    if (field_88)
        FUN_0053e5b0(1);
    if (field_8c)
        mark_orders(1);
    FUN_0053d410();
}

void Type_005381f0::FUN_0053e2b0(int on)
{
    int i;
    if (on) {
        int count = field_74.field_8;
        for (i = 0; i < count; i++) {
            Type_00544a00 *source = &field_74.field_4[i];
            if (source->field_c > source->field_8)
                FUN_0053e350(source, source->field_c, 5);
        }
        for (i = 0; i < count; i++) {
            Type_00544a00 *source = &field_74.field_4[i];
            FUN_0053e350(source, source->field_8, 4);
        }
    } else {
        int count = field_74.field_8;
        for (i = 0; i < count; i++) {
            Type_00544a00 *source = &field_74.field_4[i];
            FUN_0053e350(source, source->field_8 < source->field_c ? source->field_c : source->field_8,
                         0);
        }
    }
}

void Type_005381f0::FUN_0053e350(const Type_00544a00 *source, int distance, int mark)
{
    RECT edges = field_20->FUN_004c82b0()->field_8;
    int left = source->field_0.field_0 - distance;
    if (left < edges.left)
        left = edges.left;
    int right = source->field_0.field_0 + distance;
    if (right >= edges.right)
        right = edges.right - 1;
    int top = source->field_0.field_2 - distance;
    if (top < edges.top)
        top = edges.top;
    int bottom = source->field_0.field_2 + distance;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++) {
            int down = y - source->field_0.field_2;
            if (down < 0)
                down = -down;
            int across = x - source->field_0.field_0;
            if (across < 0)
                across = -across;
            if ((across >= down ? across + down / 2 : down + across / 2) <= distance)
                set_mark(x, y, source->field_0.field_4, mark);
        }
}

void Type_005381f0::FUN_0053e480()
{
    field_88 = !field_88;
    if (field_88) {
        if (field_70)
            FUN_0053e2b0(1);
        FUN_0053e5b0(1);
        if (field_8c)
            mark_orders(1);
    } else {
        FUN_0053e5b0(0);
        if (field_70)
            FUN_0053e2b0(1);
        if (field_8c)
            mark_orders(1);
    }
    FUN_0053d410();
}

void Type_005381f0::FUN_0053e5b0(int on)
{
    int mark = on ? 29 : 0;
    RECT edges = field_20->FUN_004c82b0()->field_8;
    int left = edges.left >> 2;
    int top = edges.top >> 2;
    int right = (edges.right - 1) >> 2;
    int bottom = (edges.bottom - 1) >> 2;
    for (int cell_y = top; cell_y <= bottom; cell_y++)
        for (int cell_x = left; cell_x <= right; cell_x++)
            if (!(DAT_00769f70[cell_y][cell_x] & field_20->field_8->field_30)) {
                RECT cell;
                cell.left = cell_x * 4;
                cell.top = cell_y * 4;
                cell.right = cell.left + 3;
                cell.bottom = cell.top + 3;
                for (int y = cell.top; y <= cell.bottom; y++)
                    for (int x = cell.left; x <= cell.right; x++)
                        if (DAT_008dc8a0[y][x] & 0x80000)
                            set_mark(x, y, 0, mark);
            }
}

void Type_005381f0::FUN_0053e6f0()
{
    field_8c = !field_8c;
    if (field_8c) {
        FUN_0053ea40();
        return;
    }
    mark_orders(0);
    if (field_94.field_8 > 0) {
        destruct_elements(field_94.field_4, field_94.field_8);
        field_94.field_8 = 0;
    }
    if (field_70)
        FUN_0053e2b0(1);
    if (field_88)
        FUN_0053e5b0(1);
    FUN_0053d410();
}

void Type_005381f0::FUN_0053e7d0()
{
    field_90 = !field_90;
    if (field_8c) {
        mark_orders(0);
        int count = field_94.field_8;
        for (int i = 0; i < count;) {
            if (field_94.field_4[i].field_4 == 1) {
                field_94.remove_at(i);
                count--;
            } else
                i++;
        }
        FUN_0053ea40();
        mark_all(1);
    } else {
        mark_orders(0);
        if (field_94.field_8 > 0) {
            destruct_elements(field_94.field_4, field_94.field_8);
            field_94.field_8 = 0;
        }
        if (field_70)
            FUN_0053e2b0(1);
        if (field_88)
            FUN_0053e5b0(1);
    }
    FUN_0053d410();
}

void Type_005381f0::FUN_00543220(int on)
{
    mark_orders(on);
}

void Type_005381f0::FUN_00543280(Class_00736764 *orders, int on)
{
    mark_one(this, orders, on);
}

void Type_005381f0::FUN_005437a0(BYTE what)
{
    if (!what)
        return;
    if (FUN_0053d500()) {
        FUN_0053d410();
        return;
    }
    if ((what & 1) && (what & 2))
        mark_all(1);
    else if (what & 1) {
        if (field_8c)
            mark_orders(1);
    } else if (what & 2)
        mark_all(1);
    if (waits())
        FUN_0053d270(1);
    else
        FUN_00543cf0(1);
}

// A tile's bit in the tables above; the second layer's follow the first's
static __forceinline int bit_of(int x, int y, int layer)
{
    return ((layer * 256 + y) << 8) + x;
}

static __forceinline DWORD bit_test(const DWORD *bits, int at)
{
    return bits[at >> 5] & 1 << (at & 31);
}

static __forceinline void bit_set(DWORD *bits, int at)
{
    bits[at >> 5] |= 1 << (at & 31);
}

static __forceinline void bit_clear(DWORD *bits, int at)
{
    bits[at >> 5] &= ~(1 << (at & 31));
}

void Type_005381f0::FUN_005439c0(const RECT *tiles, int layer, int direction, int on)
{
    Type_004127b0 where(0, 0, 0);
    Type_004127b0 tile(0, 0, 0);
    if (!DAT_00748ea0)
        return;
    if (on) {
        if (!field_54 || ((Type_00417cb0 *)field_54->field_10)->field_7c != 7)
            return;
        tile.field_4 = 0;
        for (int y = tiles->top; y <= tiles->bottom; y++) {
            tile.field_2 = y;
            for (int x = tiles->left; x <= tiles->right; x++) {
                if (!bit_test(DAT_00787cb8, bit_of(x, y, 0))) {
                    bit_set(DAT_00787cb8, bit_of(x, y, 0));
                    tile.field_0 = x;
                    int how = ((Class_0072c744 *)field_54)->FUN_004292d0(&tile, direction, 0, 0,
                                                                         &where);
                    if (how) {
                        bit_set(DAT_00785cb8, bit_of(x, y, 0));
                        switch (how) {
                        case 1:
                            bit_set(DAT_00781cb8, bit_of(x, y, 0));
                            bit_clear(DAT_00781cb8, bit_of(x, y, 1));
                            set_mark(x, y, 0, 7);
                            break;
                        case 2:
                            bit_clear(DAT_00781cb8, bit_of(x, y, 0));
                            bit_set(DAT_00781cb8, bit_of(x, y, 1));
                            set_mark(x, y, 0, 8);
                            break;
                        case 3:
                            bit_set(DAT_00781cb8, bit_of(x, y, 0));
                            bit_set(DAT_00781cb8, bit_of(x, y, 1));
                            set_mark(x, y, 0, 9);
                        }
                    } else
                        bit_clear(DAT_00785cb8, bit_of(x, y, 0));
                } else if (bit_test(DAT_00785cb8, bit_of(x, y, 0))) {
                    if (bit_test(DAT_00781cb8, bit_of(x, y, 1))) {
                        if (bit_test(DAT_00781cb8, bit_of(x, y, 0)))
                            set_mark(x, y, 0, 9);
                        else
                            set_mark(x, y, 0, 8);
                    } else
                        set_mark(x, y, 0, 7);
                }
            }
        }
    } else {
        for (int y = tiles->top; y <= tiles->bottom; y++)
            for (int x = tiles->left; x <= tiles->right; x++)
                if (bit_test(DAT_00787cb8, bit_of(x, y, 0)) &&
                    bit_test(DAT_00785cb8, bit_of(x, y, 0)))
                    set_mark(x, y, 0, 0);
    }
}

void Type_005381f0::FUN_00543cf0(int a)
{
    if (!DRAWS_WATER)
        return;
    Inline_006ffa90 shown;
    DAT_00767a68->FUN_00481360(&shown);
    if (same(shown, field_60))
        return;
    if (DRAWS_WATER)
        FUN_005439c0(&field_60, field_3c.field_4, field_58, 0);
    if (field_70)
        FUN_0053e2b0(1);
    if (field_88)
        FUN_0053e5b0(1);
    if (field_8c) {
        int count = field_94.field_8;
        for (int i = 0; i < count; i++)
            FUN_00543280(&field_94.field_4[i], 1);
    }
    field_60 = shown;
    if (DRAWS_WATER)
        FUN_005439c0(&field_60, field_3c.field_4, field_58, 1);
    if (a) {
        if (!fits(field_9, field_3c.field_4))
            return;
        if (field_3c.field_4 == 0 || ((Class_0072c744 *)field_54)->field_fc == 25)
            mark_building(1);
    }
}

// Where a building sends its vehicles (the game asks the same whatever its
// kind)
static __forceinline void gather_point(Class_0072b6fc *&unit, Type_004127b0 *point)
{
    if (((Class_0072c744 *)unit)->FUN_0042ea00())
        ((Class_0072c744 *)unit)->FUN_004346e0(point);
    else if (((Class_0072c744 *)unit)->field_fc == 8)
        ((Class_0072c744 *)unit)->FUN_004346e0(point);
    else if (((Class_0072c744 *)unit)->field_fc == 0x1d)
        ((Class_0072c744 *)unit)->FUN_004346e0(point);
    else if (((Class_0072c744 *)unit)->field_fc == 0x19)
        ((Class_0072c744 *)unit)->FUN_004346e0(point);
    else
        ((Class_0072c744 *)unit)->FUN_004346e0(point);
}

// Brought up to date: 3 if it's elsewhere, 2 if it's gone (a building with no
// such point), else 0
BYTE Type_005381f0::FUN_00543110(Class_00736764 *orders)
{
    if (orders->field_1c.field_8 > 0) {
        Type_004127b0 now(0, 0, 0);
        Class_0072c744 *building = (Class_0072c744 *)orders->field_c;
        Type_004127b0 *last = &orders->field_1c.field_4[0].field_60;
        if (building->FUN_0042ea00())
            building->FUN_004346e0(&now);
        else if (building->field_fc == 8)
            building->FUN_004346e0(&now);
        else if (building->field_fc == 0x1d)
            building->FUN_004346e0(&now);
        else if (building->field_fc == 0x19)
            building->FUN_004346e0(&now);
        else if (building->field_fc == 0x10)
            building->FUN_004346e0(&now);
        else {
            if (last->field_0) {
                set_mark(last->field_0, last->field_2, last->field_4, 0);
                last->field_0 = 0;
                last->field_2 = 0;
                return 2;
            }
            return 0;
        }
        if (now.field_0 != last->field_0 || now.field_2 != last->field_2 ||
            now.field_4 != last->field_4) {
            set_mark(last->field_0, last->field_2, last->field_4, 0);
            orders->field_1c.field_4[0].field_60.copy(now);
            return 3;
        }
    }
    return 0;
}

// A building's gathering point marked, the first of its marks
void Type_005381f0::FUN_00540ac0(Class_0072b6fc *unit, Class_00736764 *orders)
{
    if (orders->field_1c.field_8 > 0) {
        destruct_elements(orders->field_1c.field_4, orders->field_1c.field_8);
        orders->field_1c.field_8 = 0;
    }
    orders->field_4 = 2;
    hold(orders->field_c, unit);
    MADE_MARK(mark);
    mark.field_4 = 8;
    mark.field_8 = 0;
    gather_point(unit, &mark.field_60);
    int size = orders->field_1c.field_8;
    orders->field_1c.FUN_00544640(size + 1, -1, 1);
    orders->field_1c.field_4[size].FUN_005377f0(&mark);
    mark.destroy();
}

// A builder's points it's done with taken from an order's mark, their marks
// too: whether there's any left. gone: bit 1 set if it changed.
int Type_005381f0::FUN_005429d0(Class_0072d2e4 *builder, Class_00736760 *mark, BYTE *gone)
{
    Type_004127b0 at(0, 0, 0);
    switch (mark->field_4) {
    case 0:
        if (builder->FUN_00449f50())
            FUN_005432c0(mark, 0);
        else
            return 1;
        break;
    case 3:
    case 4:
    case 5:
        if (builder->FUN_0044a2c0(&at)) {
            int count = mark->field_30.field_8;
            while (count > 0) {
                Type_004127b0 *point = mark->field_30.field_4;
                if (at.field_0 == point->field_0 && at.field_2 == point->field_2)
                    break;
                set_mark(point->field_0, point->field_2, mark->field_1c, 0);
                mark->field_30.remove_at(0);
                *gone |= 2;
                count--;
            }
            if (count > 0)
                return 1;
            return 0;
        }
        FUN_005432c0(mark, 0);
        break;
    }
    *gone |= 2;
    return 0;
}

// The same for a unit that lays mines
int Type_005381f0::FUN_00542b10(Class_00735bc4 *layer, Class_00736760 *mark, BYTE *gone)
{
    Type_004127b0 at(0, 0, 0);
    switch (mark->field_4) {
    case 6:
        if (layer->FUN_00534050(&at)) {
            int count = mark->field_30.field_8;
            while (count > 0) {
                Type_004127b0 *point = mark->field_30.field_4;
                if (at.field_0 == point->field_0 && at.field_2 == point->field_2)
                    break;
                set_mark(point->field_0, point->field_2, point->field_4, 0);
                mark->field_30.remove_at(0);
                *gone |= 2;
                count--;
            }
            if (count > 0)
                return 1;
            return 0;
        }
        FUN_005432c0(mark, 0);
        break;
    case 7: {
        int direction;
        if (layer->FUN_005340a0(&at, &direction)) {
            if (at.field_0 != mark->field_56.field_0 || at.field_2 != mark->field_56.field_2 ||
                at.field_4 != mark->field_56.field_4 || direction != mark->field_5c) {
                FUN_005432c0(mark, 0);
                mark->field_56.copy(at);
                mark->field_5c = direction;
                *gone |= 2;
            }
            return 1;
        }
        FUN_005432c0(mark, 0);
        break;
    }
    }
    *gone |= 2;
    return 0;
}

// A building ordered: its tile, and what's to be said of it
void Type_005381f0::FUN_0053f480(Class_00736760 *mark, const Type_0046b560 *ordered, int own)
{
    if (!ordered->field_4)
        return;
    mark->field_8 = 0;
    clear(mark->field_10, FUN_00475550(ordered->field_4->field_1c, field_20, 1));
    mark->field_14 = ordered->field_4->field_10[0];
    mark->field_18 = ordered->field_4->field_10[1];
    mark->field_1c = ordered->field_4->field_10[2];
    mark->field_20 = ordered->field_4->field_10[3];
    if (ordered->field_c) {
        if (DAT_00767f70[mark->field_1c][mark->field_18 >> 2][mark->field_14 >> 2] &
            field_20->field_8->field_30)
            mark->field_24 = 0;
        else
            mark->field_24 = ((Class_0072c744 *)ordered->field_c)
                                 ->FUN_0041e4c0((Class_0072c744 *)mark->field_10, mark->field_14,
                                                mark->field_18, mark->field_1c, 1, own);
        mark->field_4 = 1;
    } else if (((Class_0072c744 *)mark->field_10)->field_fc == 0x1b) {
        if (own)
            mark->field_24 = 1;
        else {
            Type_004127b0 nowhere(0, 0, 0);
            mark->field_24 = FUN_0043fc90(2, mark->field_14, mark->field_18, mark->field_1c,
                                          &nowhere, &field_20->FUN_004c82b0()->field_8, 0, 1);
        }
        mark->field_4 = 2;
    } else {
        if (DAT_00767f70[mark->field_1c][mark->field_18 >> 2][mark->field_14 >> 2] &
            field_20->field_8->field_30)
            mark->field_24 = 0;
        else {
            Type_004127b0 where(mark->field_14, mark->field_18, mark->field_1c);
            mark->field_24 = ((Class_0072c744 *)mark->field_10)
                                 ->FUN_00428600(&where, mark->field_20, own);
        }
        mark->field_4 = 0;
    }
}

// The constructors of its arrays
Class_00736768 *Class_00736768::FUN_0053f090()
{
    construct_array(this);
    return this;
}

Class_0072cd10 *Class_0072cd10::FUN_0053ff70()
{
    construct_array(this);
    return this;
}

// Their constructors and destructors out of line, and copies

Class_00736760 *Class_00736760::FUN_005376c0()
{
    field_c = 0;
    field_10 = 0;
    construct_array(&field_30);
    field_4a.clear();
    field_50.clear();
    field_56.clear();
    field_60.clear();
    field_68 = 0;
    set_vftable(this, &vftable);
    return this;
}

void Class_00736760::LS_00538400()
{
    destroy();
}

Class_00736760 *Class_00736760::FUN_00537720(unsigned flags)
{
    destroy();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// MFC's ConstructElements
static __forceinline void construct_elements(Class_00736760 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->FUN_005376c0();
}

// MFC's CopyElements
template <class T>
static __forceinline void copy_elements(T *to, const T *from, int count)
{
    while (count--)
        *to++ = *from++;
}

static __forceinline void copy_elements(Class_00736760 *to, const Class_00736760 *from, int count)
{
    while (count--)
        (to++)->FUN_005377f0(from++);
}

Class_00736760 *Class_00736760::FUN_005377f0(const Class_00736760 *from)
{
    field_4 = from->field_4;
    field_8 = from->field_8;
    hold(field_c, from->field_c);
    hold(field_10, from->field_10);
    field_14 = from->field_14;
    field_18 = from->field_18;
    field_1c = from->field_1c;
    field_20 = from->field_20;
    field_24 = from->field_24;
    field_28 = from->field_28;
    field_2c = from->field_2c;
    field_30.FUN_00416040(from->field_30.field_8, -1, 1);
    copy_elements(field_30.field_4, from->field_30.field_4, from->field_30.field_8);
    field_44 = from->field_44;
    field_48 = from->field_48;
    field_4a = from->field_4a;
    field_50 = from->field_50;
    field_56 = from->field_56;
    field_5c = from->field_5c;
    field_60 = from->field_60;
    hold(field_68, from->field_68);
    return this;
}

Class_00736764 *Class_00736764::FUN_00537d20()
{
    field_c = 0;
    construct_array(&field_1c);
    set_vftable(this, &vftable);
    field_8 = 0;
    return this;
}

Class_00736764 *Class_00736764::FUN_00537d50(unsigned flags)
{
    set_vftable(this, &vftable);
    destroy_array(&field_1c, &Class_00736778::vftable);
    let_go(field_c);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_00736764 *Class_00736764::FUN_00537e60(const Class_00736764 *from)
{
    field_4 = from->field_4;
    field_8 = from->field_8;
    hold(field_c, from->field_c);
    field_10 = from->field_10;
    field_14 = from->field_14;
    field_18 = from->field_18;
    array_set_size(&field_1c, from->field_1c.field_8);
    copy_elements(field_1c.field_4, from->field_1c.field_4, from->field_1c.field_8);
    return this;
}

Class_00736768 *Class_00736768::FUN_00537df0(unsigned flags)
{
    destroy_array(this, &Class_00736778::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073679c *Class_0073679c::FUN_00544ee0(unsigned flags)
{
    destroy_array(this, &Class_007367ac::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Class_0073678c *Class_0073678c::FUN_005383f0(unsigned flags)
{
    destroy_array(this, &Class_007367bc::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

Type_005381f0 *Type_005381f0::FUN_005382e0(unsigned flags)
{
    set_vftable(this, &Class_00736788::vftable);
    destroy_array(&field_94, &Class_007367bc::vftable);
    destroy_array(&field_74, &Class_007367ac::vftable);
    let_go(field_5c);
    let_go(field_54);
    destroy_array(&field_28, &Class_0072cd20::vftable);
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

// Saved, and read again. A part that can't be makes the stream's status say
// so.
#define STREAM_PART(part, slot)                                                 \
    if (!(&part)->slot(stream))                                                 \
        stream->field_8 = STATUS_MISUSE

extern "C" Class_0073d078 *__stdcall FUN_005379a0(Class_0073d078 *stream, Class_00736760 *mark)
{
    write_value(stream, mark->field_4);
    write_value(stream, mark->field_8);
    stream->FUN_006ef0b0(mark->field_c);
    stream->FUN_006ef0b0(mark->field_10);
    write_value(stream, mark->field_14);
    write_value(stream, mark->field_18);
    write_value(stream, mark->field_1c);
    write_value(stream, mark->field_20);
    write_value(stream, mark->field_24);
    write_value(stream, mark->field_28);
    write_value(stream, mark->field_2c);
    STREAM_PART(mark->field_30, FUN_00438870);
    write_value(stream, mark->field_44);
    write_value(stream, mark->field_48);
    write_position(stream, mark->field_4a);
    write_position(stream, mark->field_50);
    write_position(stream, mark->field_56);
    write_value(stream, mark->field_5c);
    write_position(stream, mark->field_60);
    stream->FUN_006ef0b0(mark->field_68);
    return stream;
}

extern "C" Class_0073d078 *__stdcall FUN_00537b40(Class_0073d078 *stream, Class_00736760 *mark)
{
    read_value(stream, mark->field_4);
    read_value(stream, mark->field_8);
    read_object(stream, mark->field_c);
    read_object(stream, mark->field_10);
    read_value(stream, mark->field_14);
    read_value(stream, mark->field_18);
    read_value(stream, mark->field_1c);
    read_value(stream, mark->field_20);
    read_value(stream, mark->field_24);
    read_value(stream, mark->field_28);
    read_value(stream, mark->field_2c);
    STREAM_PART(mark->field_30, FUN_00438790);
    read_value(stream, mark->field_44);
    read_value(stream, mark->field_48);
    read_position(stream, mark->field_4a);
    read_position(stream, mark->field_50);
    read_position(stream, mark->field_56);
    read_value(stream, mark->field_5c);
    read_position(stream, mark->field_60);
    read_object(stream, mark->field_68);
    return stream;
}

extern "C" void __stdcall FUN_00476ea0(Class_0073d078 *stream, int *id);
extern "C" void __stdcall FUN_00476f40(Class_0073d078 *stream, int id);

extern "C" Class_0073d078 *__stdcall FUN_00538560(Class_0073d078 *stream, Type_005381f0 *marks)
{
    write_value(stream, marks->field_4);
    write_value(stream, marks->field_8);
    write_value(stream, marks->field_9);
    write_value(stream, marks->field_c);
    write_value(stream, marks->field_10);
    write_value(stream, marks->field_14);
    write_value(stream, marks->field_18);
    write_value(stream, marks->field_1c);
    stream->FUN_006ef0b0((Class_0073d150 *)marks->field_20);
    write_value(stream, marks->field_24);
    STREAM_PART(marks->field_28, FUN_00438870);
    write_position(stream, marks->field_3c);
    write_position(stream, marks->field_42);
    write_value(stream, marks->field_48);
    FUN_00476f40(stream, marks->field_4c);
    write_value(stream, marks->field_50);
    stream->FUN_006ef0b0(marks->field_54);
    write_value(stream, marks->field_58);
    stream->FUN_006ef0b0(marks->field_5c);
    STREAM_PART(marks->field_60, FUN_006ffaf0);
    write_value(stream, marks->field_70);
    STREAM_PART(marks->field_74, FUN_00544230);
    write_value(stream, marks->field_88);
    write_value(stream, marks->field_8c);
    write_value(stream, marks->field_90);
    STREAM_PART(marks->field_94, FUN_005444f0);
    write_value(stream, marks->field_a8);
    return stream;
}

extern "C" Class_0073d078 *__stdcall FUN_00538790(Class_0073d078 *stream, Type_005381f0 *marks)
{
    read_value(stream, marks->field_4);
    read_value(stream, marks->field_8);
    read_value(stream, marks->field_9);
    read_value(stream, marks->field_c);
    read_value(stream, marks->field_10);
    read_value(stream, marks->field_14);
    read_value(stream, marks->field_18);
    read_value(stream, marks->field_1c);
    stream->FUN_006ef240((Class_0073d150 **)&marks->field_20);
    read_value(stream, marks->field_24);
    STREAM_PART(marks->field_28, FUN_00438790);
    read_position(stream, marks->field_3c);
    read_position(stream, marks->field_42);
    read_value(stream, marks->field_48);
    FUN_00476ea0(stream, &marks->field_4c);
    read_value(stream, marks->field_50);
    read_object(stream, marks->field_54);
    read_value(stream, marks->field_58);
    read_object(stream, marks->field_5c);
    STREAM_PART(marks->field_60, FUN_006ffa90);
    read_value(stream, marks->field_70);
    STREAM_PART(marks->field_74, FUN_00544110);
    read_value(stream, marks->field_88);
    read_value(stream, marks->field_8c);
    read_value(stream, marks->field_90);
    STREAM_PART(marks->field_94, FUN_00544300);
    read_value(stream, marks->field_a8);
    return stream;
}

// Whether an object is of a part in the level
static __forceinline int is_in(Class_00730aec *object, Class_0073a940 *level)
{
    return object->FUN_00477690()->FUN_004c82b0() == level;
}

void Type_005381f0::LS_005398b0(Class_0073a940 *level)
{
    if (field_54 && is_in(field_54, level)) {
        clear(field_54, 0);
        field_24 = 0;
    }
    if (field_5c && is_in(field_5c, level)) {
        clear(field_5c, 0);
        field_24 = 0;
    }
    int count = field_94.field_8;
    for (int i = 0; i < count; ) {
        if (field_94.field_4[i].field_c && field_94.field_4[i].field_c->FUN_00477690()
            && is_in(field_94.field_4[i].field_c, level)) {
            clear(field_94.field_4[i].field_c, 0);
            field_94.remove_at(i);
            count--;
            continue;
        }
        int marks = field_94.field_4[i].field_1c.field_8;
        for (int j = 0; j < marks; ) {
            int gone = 0;
            if (field_94.field_4[i].field_1c.field_4[j].field_c
                && field_94.field_4[i].field_1c.field_4[j].field_c->field_24
                && ((Class_00730aec *)field_94.field_4[i].field_1c.field_4[j].field_c->field_24)->FUN_00477690()
                && is_in((Class_00730aec *)field_94.field_4[i].field_1c.field_4[j].field_c->field_24, level)) {
                clear(field_94.field_4[i].field_1c.field_4[j].field_c, 0);
                gone = 1;
            }
            if (field_94.field_4[i].field_1c.field_4[j].field_10
                && is_in(field_94.field_4[i].field_1c.field_4[j].field_10, level)) {
                clear(field_94.field_4[i].field_1c.field_4[j].field_10, 0);
                gone = 1;
            }
            if (field_94.field_4[i].field_1c.field_4[j].field_68
                && field_94.field_4[i].field_1c.field_4[j].field_68->FUN_00477690()
                && is_in(field_94.field_4[i].field_1c.field_4[j].field_68, level)) {
                clear(field_94.field_4[i].field_1c.field_4[j].field_68, 0);
                gone = 1;
            }
            if (gone) {
                field_94.field_4[i].field_1c.remove_at(j);
                marks--;
            } else
                j++;
        }
        i++;
    }
}

// --- the footprint of a building --------------------------------------------

void Type_005381f0::FUN_0053ca20(const RECT *edges, Class_00730aec *building,
                                 const Type_004127b0 *tile, int direction, int how, int on)
{
    if (!building)
        return;
    DWORD print = building->field_14->field_1ac[direction];
    int cells = print & 0xffff;
    int corner_x = print >> 30;
    int corner_y = print >> 28 & 3;
    int left, right, top, bottom;
    if (tile->field_0 - edges->left < corner_x)
        left = edges->left - tile->field_0 + corner_x;
    else
        left = 0;
    if (tile->field_0 - corner_x + 4 > edges->right)
        right = edges->right - tile->field_0 + corner_x;
    else
        right = 4;
    if (tile->field_2 - edges->top < corner_y)
        top = edges->top - tile->field_2 + corner_y;
    else
        top = 0;
    if (tile->field_2 - corner_y + 4 > edges->bottom)
        bottom = edges->bottom - tile->field_2 + corner_y;
    else
        bottom = 4;
    int mark;
    if (on) {
        if (how == 0)
            mark = 6;
        else if (how == 1)
            mark = 7;
        else if (how == 2)
            mark = 8;
        else
            mark = how == 3 ? 9 : 6;
    } else
        mark = 0;
    int row, column;
    for (row = top; row < bottom; row++)
        for (column = left; column < right; column++)
            if (cells & 1 << (15 - row * 4 - column))
                set_mark(tile->field_0 - corner_x + column, tile->field_2 - corner_y + row,
                         tile->field_4, mark);
    // The two tiles 0x429e00 gives
    int first_x, first_y, second_x, second_y;
    ((Class_0072c744 *)building)->FUN_00429e00(tile->field_0, tile->field_2, direction << 6,
                                               &first_x, &first_y, &second_x, &second_y);
    int way = on ? 10 : 0;
    if (first_x != -1 && first_x >= edges->left && first_x < edges->right && first_y >= edges->top
        && first_y < edges->bottom)
        set_mark(first_x, first_y, tile->field_4, way);
    if (second_x != -1 && second_x >= edges->left && second_x < edges->right
        && second_y >= edges->top && second_y < edges->bottom)
        set_mark(second_x, second_y, tile->field_4, way);
    // An arrow before the middle of its front
    int x = 0, y = 0;
    int any = 0;
    int low = 5;
    int high = -1;
#define FRONT_CELL(along)                                                                   \
    if (cells & 1 << (15 - row * 4 - column)) {                                             \
        if (along < low)                                                                    \
            low = along;                                                                    \
        if (along > high)                                                                   \
            high = along;                                                                   \
        any = 1;                                                                            \
    }
    switch (direction) {
    case 0:
        mark = 11;
        for (row = top; row < bottom; row++) {
            for (column = left; column < right; column++)
                FRONT_CELL(column)
            if (any) {
                y = row;
                switch (high - low) {
                case 0:
                case 1:
                    x = low;
                    break;
                case 2:
                case 3:
                    x = low + 1;
                    break;
                default:
                    x = 0;
                }
                break;
            }
        }
        y--;
        break;
    case 1:
        mark = 12;
        for (column = right - 1; column >= left; column--) {
            for (row = top; row < bottom; row++)
                FRONT_CELL(row)
            if (any) {
                x = column;
                switch (high - low) {
                case 0:
                case 1:
                    y = low;
                    break;
                case 2:
                case 3:
                    y = low + 1;
                    break;
                default:
                    y = 0;
                }
                break;
            }
        }
        x++;
        break;
    case 2:
        mark = 13;
        for (row = bottom - 1; row >= top; row--) {
            for (column = left; column < right; column++)
                FRONT_CELL(column)
            if (any) {
                y = row;
                switch (high - low) {
                case 0:
                case 1:
                    x = high;
                    break;
                case 2:
                case 3:
                    x = high - 1;
                    break;
                default:
                    x = 0;
                }
                break;
            }
        }
        y++;
        break;
    case 3:
        mark = 14;
        for (column = left; column < right; column++) {
            for (row = top; row < bottom; row++)
                FRONT_CELL(row)
            if (any) {
                x = column;
                switch (high - low) {
                case 0:
                case 1:
                    y = high;
                    break;
                case 2:
                case 3:
                    y = high - 1;
                    break;
                default:
                    y = 0;
                }
                break;
            }
        }
        x--;
        break;
    default:
        mark = 11;
        y = 0;
        break;
    }
    x += tile->field_0 - corner_x;
    y += tile->field_2 - corner_y;
    if (first_x != -1 && x == first_x && y == first_y
        || second_x != -1 && x == second_x && y == second_y) {
        switch (direction) {
        case 0:
            y--;
            break;
        case 1:
            x++;
            break;
        case 2:
            y++;
            break;
        case 3:
            x--;
            break;
        }
    }
    if (x >= edges->left && x < edges->right && y >= edges->top && y < edges->bottom)
        set_mark(x, y, tile->field_4, on ? mark : 0);
}

void Type_005381f0::FUN_0053c770(RECT edges, int border, const Type_004127b0 *from,
                                 const Type_004127b0 *to, int layer, const Type_004127b0 *tile,
                                 int side, int a, int kinds, int other, int mark, int on)
{
    Type_004127b0 end(0, 0, 0);
    Type_004127b0 first(0, 0, 0);
    Type_004127b0 last(0, 0, 0);
    switch (side) {
    case 0:
        end.field_0 = to->field_0;
        end.field_2 = tile->field_2;
        first.field_0 = from->field_0;
        first.field_2 = tile->field_2 + 1;
        last = *to;
        break;
    case 1:
        end.field_0 = to->field_0;
        end.field_2 = tile->field_2;
        first = *from;
        last.field_0 = to->field_0;
        last.field_2 = tile->field_2 - 1;
        break;
    case 2:
        end.field_0 = from->field_0;
        end.field_2 = tile->field_2;
        first.field_0 = from->field_0;
        first.field_2 = tile->field_2 + 1;
        last = *to;
        break;
    case 3:
        end.field_0 = from->field_0;
        end.field_2 = tile->field_2;
        first = *from;
        last.field_0 = to->field_0;
        last.field_2 = tile->field_2 - 1;
        break;
    case 4:
        end.field_0 = tile->field_0;
        end.field_2 = to->field_2;
        first.field_0 = tile->field_0 + 1;
        first.field_2 = from->field_2;
        last = *to;
        break;
    case 5:
        end.field_0 = tile->field_0;
        end.field_2 = to->field_2;
        first = *from;
        last.field_0 = tile->field_0 - 1;
        last.field_2 = to->field_2;
        break;
    case 6:
        end.field_0 = tile->field_0;
        end.field_2 = from->field_2;
        first.field_0 = tile->field_0 + 1;
        first.field_2 = from->field_2;
        last = *to;
        break;
    case 7:
        end.field_0 = tile->field_0;
        end.field_2 = from->field_2;
        first = *from;
        last.field_0 = tile->field_0 - 1;
        last.field_2 = to->field_2;
        break;
    default:
        return;
    }
    FUN_0053c430(edges, border, tile, &end, layer, a, kinds, other, mark, on);
    if (first.field_0 <= last.field_0 && first.field_2 <= last.field_2)
        FUN_0053c430(edges, border, &first, &last, layer, a, kinds, other, mark, on);
}

// --- an order's place, tile by tile -----------------------------------------

// A tile put in one of its fields
static __forceinline void put_tile(Type_004127b0 &tile, int x, int y, int layer)
{
    tile.field_0 = x;
    tile.field_2 = y;
    tile.field_4 = layer;
}

static __forceinline int is_tile(const Type_004127b0 &tile, int x, int y, int layer)
{
    return x == tile.field_0 && y == tile.field_2 && layer == tile.field_4;
}

int Type_005381f0::FUN_0053ae20(int x, int y, int layer)
{
    switch (field_24) {
    case 1:
        switch (field_8) {
        case 0:
            if (field_c) {
                set_mark(field_3c.field_0, field_3c.field_2, field_3c.field_4, 0);
                mark_all(1);
            }
            break;
        case 8:
        case 9:
            if (DRAWS_WATER)
                FUN_005439c0(&field_60, field_3c.field_4, field_58, 0);
            if (!field_48)
                return 0;
            if (field_8 == 8) {
                mark_building(0);
                mark_all(1);
            } else {
                FUN_0053d0b0(&field_3c, field_48, 0);
                show();
            }
            clear(field_54, DAT_0073675c);
            clear(field_5c, DAT_0073675c);
            break;
        default:
            return 1;
        }
        field_24 = 0;
        return 1;
    case 2:
        put_tile(field_3c, x, y, layer);
        field_24 = 3;
        return 0;
    case 3:
        switch (field_8) {
        case 1:
        case 2:
            FUN_0053bd80(&field_28, field_3c.field_4, field_18, field_1c, 0);
            mark_all(1);
            break;
        case 7:
            mark_between(0);
            show();
            break;
        }
        field_24 = 0;
        return 1;
    case 4:
        FUN_0053d270(0);
        put_tile(field_3c, x, y, layer);
        field_24 = 5;
        return 0;
    case 5:
        FUN_0053c190(&field_28, field_3c.field_4, 0);
        show();
        field_24 = 0;
        return 1;
    case 6:
        FUN_0053d270(0);
        put_tile(field_3c, x, y, layer);
        field_24 = 7;
        return 0;
    case 7:
        FUN_0053c190(&field_28, field_3c.field_4, 0);
        show();
        field_24 = 0;
        return 1;
    case 8:
        put_tile(field_3c, x, y, layer);
        field_24 = 9;
        return 0;
    case 9:
        FUN_0053c300(&field_28, field_3c.field_4, 0);
        show();
        field_24 = 0;
        return 1;
    case 10:
        put_tile(field_3c, x, y, layer);
        field_24 = 11;
        return 0;
    case 11:
        FUN_0053c300(&field_28, field_3c.field_4, 0);
        show();
        field_24 = 0;
        return 1;
    }
    return 1;
}

extern "C" int FUN_0040b030();          // whether the game is paused

// Whether the part shown hasn't seen a tile (it's its player's bit, set)
#define UNSEEN(x, y, layer)                                                                 \
    (DAT_00767f70[layer][(y) >> 2][(x) >> 2] & field_20->field_8->field_30)
#define UNSEEN_TILE(tile) UNSEEN((tile).field_0, (tile).field_2, (tile).field_4)

// While the game is paused what the camera shows may have changed: the
// places a bridge can begin at marked again
#define SHOW_AGAIN                                                                          \
    if (FUN_0040b030()) {                                                                   \
        Inline_006ffa90 shown;                                                              \
        DAT_00767a68->FUN_00481360(&shown);                                                 \
        if (!same(shown, field_60)) {                                                       \
            FUN_0053d270(0);                                                                \
            show();                                                                         \
            field_60 = shown;                                                               \
            FUN_0053d270(1);                                                                \
        }                                                                                   \
    }

int Type_005381f0::FUN_00539a20(int x, int y, int layer, int keys, int a, int b)
{
    if (!a) {
        switch (field_24) {
        case 0:
        case 1:
        case 2:
            if (is_tile(field_3c, x, y, layer))
                return field_48;
            break;
        case 3:
            if (is_tile(field_42, x, y, layer))
                return field_48;
            break;
        case 4:
        case 6:
        case 8:
        case 10:
            if (is_tile(field_3c, x, y, layer))
                return field_48;
            break;
        case 5:
        case 7:
        case 9:
        case 11:
            if (is_tile(field_42, x, y, layer))
                return field_48;
            break;
        default:
            return 1;
        }
    }
    switch (field_8) {
    case 0:
        if (field_c) {
            set_mark(field_3c.field_0, field_3c.field_2, field_3c.field_4, 0);
            show();
        }
        put_tile(field_3c, x, y, layer);
        if (field_c)
            set_mark(field_3c.field_0, field_3c.field_2, field_3c.field_4, field_c);
        if (UNSEEN_TILE(field_3c))
            field_48 = 0;
        else
            field_48 = 1;
        return field_48;
    case 1:
    case 2:
        if (field_24 == 2) {
            put_tile(field_3c, x, y, layer);
            if (!UNSEEN_TILE(field_3c) && fits(field_9, layer)
                && (!(field_14 & 0x20)
                    || field_20->LS_004d1090(field_3c.field_0, field_3c.field_2, field_3c.field_4)))
                field_48 = 1;
            else
                field_48 = 0;
            return field_48;
        }
        FUN_0053bd80(&field_28, field_3c.field_4, field_18, field_1c, 0);
        show();
        put_tile(field_42, x, y, layer);
        FUN_00411ea0(by_value(field_3c), by_value(field_42), field_8 == 1 ? 1 : 2, &field_28);
        {
            int border = field_20->FUN_004c82b0()->field_34;
            const RECT *edges = &field_20->FUN_004c82b0()->field_8;
            FUN_0053bad0(*edges, border, &field_28, field_3c.field_4, field_10, field_14);
        }
        if (!fits(field_9, layer)) {
            field_48 = 0;
            return field_48;
        }
        FUN_0053bd80(&field_28, field_3c.field_4, field_18, field_1c, 1);
        if (UNSEEN_TILE(field_42))
            field_48 = 0;
        else
            field_48 = 1;
        return field_48;
    case 3:
        if (field_24 == 4) {
            SHOW_AGAIN
            put_tile(field_3c, x, y, layer);
            if (UNSEEN_TILE(field_3c))
                field_48 = 0;
            else
                field_48 = FUN_004402b0(field_3c.field_0, field_3c.field_2, field_3c.field_4);
            return field_48;
        } else {
            FUN_0053c190(&field_28, field_3c.field_4, 0);
            mark_all(1);
            put_tile(field_42, x, y, layer);
            int height;
            field_48 = FUN_00440820(by_value(field_3c), by_value(field_42), &field_28, &height);
            if (UNSEEN_TILE(field_42))
                field_48 = 0;
            if (!fits(field_9, layer))
                return 0;
            FUN_0053c190(&field_28, field_3c.field_4, 1);
            return field_48;
        }
    case 4:
        if (field_24 == 6) {
            SHOW_AGAIN
            put_tile(field_3c, x, y, layer);
            if (UNSEEN_TILE(field_3c))
                field_48 = 0;
            else
                field_48 = FUN_004403e0(field_3c.field_0, field_3c.field_2, field_3c.field_4);
            return field_48;
        } else {
            FUN_0053c190(&field_28, field_3c.field_4, 0);
            mark_all(1);
            put_tile(field_42, x, y, layer);
            int height;
            field_48 = FUN_00441370(by_value(field_3c), by_value(field_42), &field_28, &height);
            if (UNSEEN_TILE(field_42))
                field_48 = 0;
            if (!fits(field_9, layer))
                return 0;
            FUN_0053c190(&field_28, field_3c.field_4, 1);
            return field_48;
        }
    case 5:
        if (field_24 == 8) {
            put_tile(field_3c, x, y, layer);
            field_48 = FUN_00443ce0(field_3c.field_0, field_3c.field_2, field_3c.field_4);
            if (field_48 && UNSEEN(field_3c.field_0, field_3c.field_2, field_3c.field_4)
                && UNSEEN(field_3c.field_0 - 1, field_3c.field_2, field_3c.field_4)
                && UNSEEN(field_3c.field_0 + 1, field_3c.field_2, field_3c.field_4)
                && UNSEEN(field_3c.field_0, field_3c.field_2 + 1, field_3c.field_4))
                field_48 = 0;
            return field_48;
        }
        FUN_0053c300(&field_28, field_3c.field_4, 0);
        mark_all(1);
        put_tile(field_42, x, y, layer);
        field_48 = FUN_00443d40(by_value(field_3c), by_value(field_42), &field_28);
        if (!fits(field_9, layer))
            return 0;
        FUN_0053c300(&field_28, field_3c.field_4, 1);
        return field_48;
    case 6:
        if (field_24 == 10) {
            put_tile(field_3c, x, y, layer);
            field_48 = FUN_00443ce0(field_3c.field_0, field_3c.field_2, field_3c.field_4);
            if (field_48 && UNSEEN(field_3c.field_0, field_3c.field_2, field_3c.field_4)
                && UNSEEN(field_3c.field_0 - 1, field_3c.field_2, field_3c.field_4)
                && UNSEEN(field_3c.field_0 + 1, field_3c.field_2, field_3c.field_4)
                && UNSEEN(field_3c.field_0, field_3c.field_2 + 1, field_3c.field_4))
                field_48 = 0;
            return field_48;
        }
        FUN_0053c300(&field_28, field_3c.field_4, 0);
        mark_all(1);
        put_tile(field_42, x, y, layer);
        field_48 = FUN_00444080(by_value(field_3c), by_value(field_42), &field_28);
        if (!fits(field_9, layer))
            return 0;
        FUN_0053c300(&field_28, field_3c.field_4, 1);
        return field_48;
    case 7:
        if (field_24 == 2) {
            put_tile(field_3c, x, y, layer);
            if (!UNSEEN_TILE(field_3c) && fits(field_9, layer))
                field_48 = 1;
            else
                field_48 = 0;
            return field_48;
        }
        mark_between(0);
        show();
        put_tile(field_42, x, y, layer);
        if (!fits(field_9, layer)) {
            field_48 = 0;
            return field_48;
        }
        mark_between(1);
        if (UNSEEN_TILE(field_42))
            field_48 = 0;
        else
            field_48 = 1;
        return field_48;
    case 8:
        if (!field_54)
            return 0;
        mark_building(0);
        show();
        if (DRAWS_WATER)
            FUN_005439c0(&field_60, field_3c.field_4, field_58, 1);
        put_tile(field_3c, x, y, layer);
        if (UNSEEN_TILE(field_3c))
            field_48 = 0;
        else {
            // Asked for a player who isn't the one shown: its for the time
            Class_00733b90 *part = 0;
            if (b != -1 && DAT_00767a6c[b] && DAT_00767a6c[b]->FUN_0046ded0(0)) {
                part = field_54->FUN_00477690();
                field_54->FUN_004776b0(DAT_00767a6c[b]->FUN_0046ded0(0));
            }
            int kind = ((Type_00417cb0 *)field_54->field_10)->field_7c;
            if (kind == 0x16 || kind == 0x17 || kind == 0x14 || kind == 0x15)
                field_48 = ((Class_0072c744 *)field_54)->FUN_00429c40(&field_3c);
            else if (b == -1 && field_20->field_8->field_2c != 3) {
                // Whether one of the builders selected can come to it
                Class_0072bcd4 **selected = (Class_0072bcd4 **)DAT_00767a68->FUN_0047edc0();
                Class_00730aec *builder = 0;
                int i = -1;
                while (List<Inline>::next_live(*selected, i)) {
                    Class_00730aec *object = (Class_00730aec *)(*selected)->field_4[i];
                    if ((object->FUN_00404110() & 0x2c00101) == 0x2c00101
                        && object->FUN_00477690()
                        && DAT_00767a68->FUN_0047e0a0()->field_8->field_30
                               == object->FUN_00477690()->field_8->field_30) {
                        builder = object;
                        break;
                    }
                }
                if (builder) {
                    ++builder->field_8;
                    Type_004127b0 from;
                    from.field_0 = builder->field_24.tile_x();
                    from.field_2 = builder->field_24.tile_y();
                    from.field_4 = builder->field_24.field_4 >> 13;
                    field_48 = ((Class_0072c744 *)field_54)
                                   ->FUN_00428630(&field_3c, field_58, 0, 1, &from);
                    release(builder);
                } else
                    field_48 = ((Class_0072c744 *)field_54)->FUN_00428600(&field_3c, field_58, 0);
            } else
                field_48 = ((Class_0072c744 *)field_54)->FUN_00428600(&field_3c, field_58, 0);
            if (part)
                field_54->FUN_004776b0(part);
        }
        if (FUN_0040b030())
            FUN_00543cf0(0);
        if (!fits(field_9, layer))
            return 0;
        if (layer == 1 && ((Class_0072c744 *)field_54)->field_fc != 0x19)
            return 0;
        mark_building(1);
        return field_48 != 0;
    case 9:
        if (!field_5c || !field_54)
            return 0;
        FUN_0053d0b0(&field_3c, field_48, 0);
        mark_all(1);
        put_tile(field_3c, x, y, layer);
        if (UNSEEN_TILE(field_3c))
            field_48 = 0;
        else
            field_48 = ((Class_0072c744 *)field_5c)
                           ->FUN_0041e4c0((Class_0072c744 *)field_54, field_3c.field_0,
                                          field_3c.field_2, field_3c.field_4, 0, 0);
        if (!fits(field_9, layer))
            return 0;
        FUN_0053d0b0(&field_3c, field_48, 1);
        return field_48 != 0;
    }
    return 0;
}

// --- how far the buildings reach, found -------------------------------------

static __forceinline void put_reach(Type_00544a00 &to, Class_00730aec *building)
{
    const Type_00417cb0 *values = (const Type_00417cb0 *)building->field_10;
    Type_004127b0 at(&building->field_24);
    to.field_0.field_0 = at.field_0 >> 8;
    to.field_0.field_2 = at.field_2 >> 8;
    to.field_0.field_4 = 0;
    to.field_8 = values->field_e8;
    to.field_c = values->field_ec;
}

// Its fields alone: what lies between them stays as it was
static __forceinline void copy_reach(Type_00544a00 &to, const Type_00544a00 &from)
{
    to.field_0.copy(from.field_0);
    to.field_8 = from.field_8;
    to.field_c = from.field_c;
}

static __forceinline void construct_elements(Type_00544a00 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        new (&elements->field_0) Type_004127b0;
}

void Type_005381f0::FUN_0053de20()
{
    Type_00544a00 reach;
    if (field_74.field_8 > 0)
        field_74.field_8 = 0;
    if (field_20->field_8->field_2c == 3)
        return;
    Class_0072bcd4 **sources = field_20->FUN_004c82d0();
    int i = -1;
    while (List<ByDeleting>::next_live(*sources, i)) {
        Class_0072c744 *source = (Class_0072c744 *)(*sources)->field_4[i];
        put_reach(reach, source);
        int index = field_74.field_8;
        field_74.FUN_00544a00(index + 1, -1, 1);
        copy_reach(field_74.field_4[index], reach);
        Class_0072bcd4 **supplied = &((Class_0072c744 *)(*sources)->field_4[i])->field_178;
        int j = -1;
        while (List<ByDestructor>::next_live(*supplied, j)) {
            put_reach(reach, (Class_00730aec *)(*supplied)->field_4[j]);
            index = field_74.field_8;
            array_set_size(&field_74, index + 1);
            copy_reach(field_74.field_4[index], reach);
        }
    }
}

// --- the orders found -------------------------------------------------------

static __forceinline void construct_elements(Class_00736764 *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->FUN_00537d20();
}

// MFC's RemoveAll
static __forceinline void remove_all(Class_00736768 *marks)
{
    if (marks->field_8 > 0) {
        destruct_elements(marks->field_4, marks->field_8);
        marks->field_8 = 0;
    }
}

static __forceinline void remove_all(Class_00730a68 *ordered)
{
    if (ordered->field_8 > 0) {
        Type_0046b560 *gone = ordered->field_4;
        for (int count = ordered->field_8; count; count--, gone++)
            gone->FUN_0046b4e0(0);
        ordered->field_8 = 0;
    }
}

// One added at the end, and one put first
static __forceinline void add(Class_00736768 *marks, const Class_00736760 *mark)
{
    int index = marks->field_8;
    marks->FUN_00544640(index + 1, -1, 1);
    marks->field_4[index].FUN_005377f0(mark);
}

static __forceinline void add(Class_0073678c *orders, const Class_00736764 *one)
{
    int index = orders->field_8;
    orders->FUN_00544be0(index + 1, -1, 1);
    orders->field_4[index].FUN_00537e60(one);
}

static __forceinline void put_first(Class_0073678c *orders, const Class_00736764 *one)
{
    int size = orders->field_8;
    if (size <= 0)
        orders->FUN_00544be0(1, -1, 1);
    else {
        orders->FUN_00544be0(size + 1, -1, 1);
        destruct_elements(&orders->field_4[size], 1);
        FUN_0071eb10(&orders->field_4[1], orders->field_4, size * sizeof *orders->field_4);
        construct_elements(orders->field_4, 1);
    }
    orders->field_4[0].FUN_00537e60(one);
}

// An empty one on the stack, its destructor inline
#define MADE_ORDERS(name)                                                                   \
    int name##_room[sizeof(Class_00736764) / sizeof(int)];                                  \
    Class_00736764 &name = *(Class_00736764 *)name##_room;                                  \
    name.field_c = 0;                                                                       \
    construct_array(&name.field_1c);                                                        \
    set_vftable(&name, &Class_00736764::vftable);                                           \
    name.field_8 = 0
static __forceinline void destroy(Class_00736764 &orders)
{
    set_vftable(&orders, &Class_00736764::vftable);
    orders.field_1c.FUN_005449b0();
    let_go(orders.field_c);
}

static __forceinline int is_of_kind(Class_0073d150 *object, unsigned kind)
{
    return (object->FUN_00404110() & kind) == kind;
}

void Type_005381f0::FUN_0053ea40()
{
    BYTE changed = 0;
    if (!field_8c)
        return;
    if (field_20->field_8->field_2c == 3
        && (field_94.field_8 == 0 || field_94.field_4[0].field_4 != 0)) {
        MADE_ORDERS(made);
        put_first(&field_94, &made);
        destroy(made);
        FUN_0053f0b0(&field_94.field_4[0]);
        changed = 1;
    }
    int count = field_94.field_8;
    for (int n = 0; n < count;) {
        Class_00736764 *orders = &field_94.field_4[n];
        if ((orders->field_4 == 1 || orders->field_4 == 2)
            && !(orders->field_c && orders->field_c->FUN_0049bd90_s295()
                 && field_94.field_4[n].field_c->field_4 & 4
                 && field_94.field_4[n].field_c->FUN_00477690()->FUN_004c82b0()
                        == field_20->FUN_004c82b0())) {
            mark_one(this, &field_94.field_4[n], 0);
            field_94.remove_at(n);
            count--;
            changed |= 2;
        } else
            n++;
    }
    Class_0072bcd4 **selected = (Class_0072bcd4 **)DAT_00767a68->FUN_0047edc0();
    int i = -1;
    while (List<ByDestructor>::next_live(*selected, i)) {
        Class_0072b6fc *object = (Class_0072b6fc *)(*selected)->field_4[i];
        if (object->FUN_00477690()->field_8->field_30 != field_20->field_8->field_30)
            continue;
        if (!(is_of_kind(object, 0x2c00101) || is_of_kind(object, 0x8c00101)
              || field_90 && (is_of_kind(object, 0xc00101) || is_of_kind(object, 0x20101))
              || is_of_kind(object, 0x10101)
                 && (((Class_0072c744 *)object)->FUN_0042ea00()
                     || ((Class_0072c744 *)object)->field_fc == 8
                     || ((Class_0072c744 *)object)->field_fc == 0x1d
                     || ((Class_0072c744 *)object)->field_fc == 0x10
                     || ((Class_0072c744 *)object)->field_fc == 0x19)))
            continue;
        int known = field_94.field_8;
        int k;
        for (k = 0; k < known; k++)
            if (field_94.field_4[k].field_c == object)
                break;
        if (k == known) {
            if (is_of_kind(object, 0x10101)) {
                MADE_ORDERS(made);
                add(&field_94, &made);
                destroy(made);
                FUN_00540ac0(object, &field_94.field_4[field_94.field_8 - 1]);
            } else {
                MADE_ORDERS(made);
                add(&field_94, &made);
                destroy(made);
                FUN_0053f690(object, &field_94.field_4[field_94.field_8 - 1]);
            }
            changed |= 1;
        }
    }
    FUN_005437a0(changed);
}

// The player's buildings ordered, those on their way after them
extern "C" Class_00730a68 DAT_007814a0;
extern "C" BYTE DAT_007814b4;           // bit 0 once it's made

extern "C" void __cdecl FUN_0053f420()
{
    set_vftable(&DAT_007814a0, &Class_00730a88::vftable);
    if (DAT_007814a0.field_4) {
        Type_0046b560 *gone = DAT_007814a0.field_4;
        for (int count = DAT_007814a0.field_8; count; count--, gone++)
            gone->FUN_0046b4e0(0);
        FUN_0071e2bc(DAT_007814a0.field_4);
        DAT_007814a0.field_4 = 0;
    }
    set_vftable(&DAT_007814a0, &Class_0072b394::vftable);
}

static __forceinline void copy_ordered(Type_0046b560 *to, const Type_0046b560 *from, int count)
{
    while (count--)
        (to++)->FUN_00474cd0(from++);
}

void Type_005381f0::FUN_0053f0b0(Class_00736764 *orders)
{
    orders->field_4 = 0;
    orders->field_10 = -1;
    orders->field_14 = -1;
    orders->field_18 = 0;
    clear(orders->field_c, DAT_0073675c);
    remove_all(&orders->field_1c);
    if (!(DAT_007814b4 & 1)) {
        DAT_007814b4 |= 1;
        construct_array(&DAT_007814a0);
        atexit(FUN_0053f420);
    }
    remove_all(&DAT_007814a0);
    const Class_00730a68 *from = &field_20->field_8->field_d8;
    DAT_007814a0.FUN_00474350(from->field_8, -1, 1);
    copy_ordered(DAT_007814a0.field_4, from->field_4, from->field_8);
    from = &field_20->field_8->field_ec;
    int waiting = DAT_007814a0.field_8;
    DAT_007814a0.FUN_00474350(waiting + from->field_8, -1, 1);
    copy_ordered(&DAT_007814a0.field_4[waiting], from->field_4, from->field_8);
    field_a8 = DAT_007814a0.field_8;
    int count = DAT_007814a0.field_8;
    for (int i = 0; i < count; i++) {
        const Type_0046b560 *ordered = &DAT_007814a0.field_4[i];
        if (ordered->field_4 && ordered->field_8 == field_20) {
            MADE_MARK(mark);
            FUN_0053f480(&mark, ordered, waiting <= i);
            add(&orders->field_1c, &mark);
            mark.destroy();
        }
    }
    remove_all(&DAT_007814a0);
}

void Type_005381f0::FUN_0053f690(Class_0072b6fc *unit, Class_00736764 *orders)
{
    remove_all(&orders->field_1c);
    orders->field_4 = 1;
    hold(orders->field_c, unit);
    Class_0072dd94 *command = 0;
    if (!unit)
        return;
    if (is_of_kind(unit, 0xc00101))
        command = (Class_0072dd94 *)((Class_0073619c *)unit)->field_fc.field_0;
    else if (is_of_kind(unit, 0x20101))
        command = ((Class_00733594 *)unit)->field_150;
    if (command) {
        MADE_MARK(mark);
        if (FUN_0053ff90(unit, command, 1, &mark))
            add(&orders->field_1c, &mark);
        mark.destroy();
    }
    int repeats = unit->field_d8 & 1;
    int count = unit->field_dc.field_8;
    int i = unit->field_f0;
    orders->field_10 = i;
    orders->field_14 = count;
    orders->field_18 = repeats;
    if (i < 0) {
        if (repeats || i == -2)
            i = 0;
    } else if (command)
        i++;
    if (i >= 0)
        for (; i < count; i++) {
            MADE_MARK(mark);
            if (FUN_0053ff90(unit, (Class_0072dd94 *)unit->field_dc.field_4[i], 0, &mark))
                add(&orders->field_1c, &mark);
            mark.destroy();
        }
    if (field_90)
        FUN_0053f9f0(unit, orders);
}
