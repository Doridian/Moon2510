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
#include "vehicle731b44.h"
#include "carrier.h"
#include "transporter.h"
#include "spans.h"
#include "arrays.h"
#include "marks.h"
#include "mesh.h"
#include "points.h"
#include "serial.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "race.h"
#include "objectkind.h"

// The null objects the game stores in a slot it clears: 0, in .rdata
static CountedObject *const DAT_0073675c = 0;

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
                                      const Position *position, const RECT *edges, int own,
                                      int any);

// By row, what the camera shows of a dragged rectangle
extern "C" Type_004812f0 DAT_007814b8[256];

extern "C" int FUN_004911e0();          // whether it's as the camera shows it (src/interface.cpp)

// By cell, players' bits (a player's at its +0x30); whether a set one says that
// the player sees the cell or, as DAT_00767f70's, that he doesn't isn't settled
extern "C" WORD DAT_00769f70[GRID_WIDTH][GRID_WIDTH];

// By tile: the terrain's kinds, bits 0 to 2; 1 is where an order's place can't
// be (0x53bad0)
extern "C" BYTE DAT_008780a0[256][256];

// The deleting destructors' vtables
class Class_00736788 { public: static const Vftable vftable; };

// The mark of a tile
static __forceinline void set_mark(int x, int y, int layer, int mark)
{
    g_tiles[y][x] = g_tiles[y][x] & ~(0x1f << (layer * 5 + 22)) | mark << (layer * 5 + 22);
}

static __forceinline void destruct_elements(OrderedUnitMarks *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void destruct_elements(OrderMark *elements, int count)
{
    for (; count; count--, elements++)
        elements->deleting_destructor(0);
}

static __forceinline void destruct_elements(Type_00544a00 *, int)
{
}

static __forceinline void destruct_elements(Position *, int)
{
}

// An array destroyed: its base's destructor, then the arrays' root's
template <class A>
static __forceinline void destroy_array(A *array, const Vftable *base)
{
    set_vftable(array, base);
    if (array->elements) {
        destruct_elements(array->elements, array->count);
        deallocate(array->elements);
        array->elements = 0;
    }
    set_vftable(array, &ArrayRoot::vftable);
}

// MFC's RemoveAt with a count of one, inline
__forceinline void OrderedUnitMarksArray::remove_at(int index)
{
    int move = count - (index + 1);
    destruct_elements(&elements[index], 1);
    if (move)
        memcpy((void *)&elements[index], &elements[index + 1], move * sizeof *elements);
    count--;
}

__forceinline void OrderMarkArray::remove_at(int index)
{
    int move = count - (index + 1);
    destruct_elements(&elements[index], 1);
    if (move)
        memcpy((void *)&elements[index], &elements[index + 1], move * sizeof *elements);
    count--;
}

__forceinline void OrderMark::construct()
{
    field_c = 0;
    field_10 = 0;
    construct_array(&field_30);
    field_4a.clear();
    field_50.clear();
    new (&field_56) Position;
    new (&last_tile) Position;
    field_68 = 0;
    set_vftable(this, &vftable);
}

__forceinline void OrderMark::destroy()
{
    set_vftable(this, &vftable);
    let_go(field_68);
    destroy_array(&field_30, &Class_0072cd20::vftable);
    let_go(field_10);
    let_go(field_c);
}

// A mark of a function's own
#define MADE_MARK(name)                                                         \
    int name##_room[sizeof(OrderMark) / sizeof(int)];                           \
    OrderMark &name = *(OrderMark *)name##_room;                                \
    name.construct()

// The console's variable, as the program starts
extern "C" void FUN_00538180()
{
    BYTE made[sizeof(ConsoleEntry)];
    ConsoleEntry *variable = (ConsoleEntry *)made;
    DAT_00789cb8 = variable->add_int("interface.DrawWaterBasePlaces", DAT_00748ea0)
                       ->add();
    variable->destruct();
}

// A unit's marks set or taken away
__forceinline void mark_one(OrderMarks *marks, OrderedUnitMarks *orders, int on)
{
    int count = orders->marks.count;
    for (int i = 0; i < count; i++)
        marks->FUN_005432c0(&orders->marks.elements[i], on);
}

// Every unit's
__forceinline void OrderMarks::mark_orders(int on)
{
    int count = units.count;
    for (int i = 0; i < count; i++)
        mark_one(this, &units.elements[i], on);
}

// All that's shown, marked
__forceinline void OrderMarks::mark_all(int on)
{
    if (field_70)
        FUN_0053e2b0(on);
    if (field_88)
        FUN_0053e5b0(on);
    if (field_8c)
        mark_orders(on);
}

// The same with the orders' out of line
__forceinline void OrderMarks::show()
{
    if (field_70)
        FUN_0053e2b0(1);
    if (field_88)
        FUN_0053e5b0(1);
    if (field_8c)
        FUN_00543220(1);
}

// The building held marked where it is
__forceinline void OrderMarks::mark_building(int on)
{
    MapObject *building = object;
    const RECT *edges = &marked_part->get_level()->edges;
    FUN_0053ca20(edges, building, &marked_tile, field_58, field_48, on);
}

// Kind 7's place, from one tile to another
__forceinline void OrderMarks::mark_between(int on)
{
    int border = marked_part->get_level()->border;
    const RECT *edges = &marked_part->get_level()->edges;
    FUN_0053c430(*edges, border, &marked_tile, &field_42,
                 marked_tile.z, field_10, field_14, field_1c, field_18, on);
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
__forceinline int OrderMarks::waits() const
{
    return field_8 == 3 && order_step == 4 || field_8 == 4 && order_step == 6;
}

// The building held is of kind 7, and its places are drawn
#define DRAWS_WATER                                                             \
    (DAT_00748ea0 && field_8 == 8 && object &&                                  \
     ((BuildingValues *)object->entry_values)->kind == 7)

// The places found forgotten
__forceinline void OrderMarks::clear_found()
{
    if (DRAWS_WATER)
        memset(DAT_00787cb8, 0, sizeof DAT_00787cb8);
}

// Whether the current view shows the surface (0 without one)
static __forceinline int view_surface()
{
    View *view = current_view();
    if (view)
        return g_camera_records.elements[view->cameras[view->camera_index]->record_index].field_84 == 0;
    return 0;
}

// The same, the view and its camera got by their functions
static __forceinline int camera_surface()
{
    if (current_view())
        return g_camera_records.elements[get_view(-1)->FUN_004030c0(-1)->record_index].field_84 == 0;
    return 0;
}

// And the view alone
static __forceinline int shown_surface()
{
    if (current_view()) {
        View *view = get_view(-1);
        return g_camera_records.elements[view->cameras[view->camera_index]->record_index].field_84 == 0;
    }
    return 0;
}

OrderMarks *OrderMarks::construct()
{
    construct_array(&field_28);
    marked_tile.clear();
    field_42.clear();
    object = 0;
    field_5c = 0;
    field_60.left = 0;
    field_60.top = 0;
    field_60.right = 0;
    field_60.bottom = 0;
    construct_array(&field_74);
    construct_array(&units);
    set_vftable(this, &Class_00736788::vftable);
    field_4 = 0;
    field_4c = -1;
    order_step = 0;
    field_58 = 0;
    field_9 = 0;
    marked_part = 0;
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

void OrderMarks::destruct()
{
    set_vftable(this, &Class_00736788::vftable);
    destroy_array(&units, &Class_007367bc::vftable);
    destroy_array(&field_74, &Class_007367ac::vftable);
    let_go(field_5c);
    let_go(object);
    destroy_array(&field_28, &Class_0072cd20::vftable);
}

void OrderMarks::FUN_005389c0()
{
    FUN_0053d720();
    mark_all(1);
    FUN_0053d410();
}

void OrderMarks::FUN_00538a60()
{
    if (order_step)
        FUN_0053b500();
    clear(object, DAT_0073675c);
    clear(field_5c, DAT_0073675c);
    if (units.elements) {
        destruct_elements(units.elements, units.count);
        deallocate(units.elements);
        units.elements = 0;
    }
    units.count = units.room = 0;
}

void OrderMarks::FUN_00538b30(PlayerPart *part)
{
    if (marked_part)
        mark_all(0);
    marked_part = part;
    if (part) {
        if (field_70)
            FUN_0053de20();
        if (units.count > 0 && units.elements[0].source == 0) {
            units.remove_at(0);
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
        if (!order_step) {
            int left = marked_part->get_level()->edges.left;
            marked_tile.x = (marked_part->get_level()->edges.right + left) / 2;
            int top = marked_part->get_level()->edges.top;
            marked_tile.y = (marked_part->get_level()->edges.bottom + top) / 2;
            marked_tile.z = 0;
        }
    }
    FUN_0053d720();
}

void OrderMarks::FUN_00539180(BYTE layers, int shown, int a)
{
    field_9 = layers;
    field_c = shown;
    field_8 = 0;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    order_step = 1;
    mark_orders(0);
    mark_all(1);
}

void OrderMarks::FUN_00539290(BYTE layers, int command)
{
    field_9 = layers;
    field_8 = 1;
    FUN_005396c0(command, &field_10, &field_14, &field_18, &field_1c, 0);
    order_step = 2;
}

void OrderMarks::FUN_005392d0(BYTE layers, int command)
{
    field_9 = layers;
    field_8 = 2;
    FUN_005396c0(command, &field_10, &field_14, &field_18, &field_1c, 0);
    order_step = 2;
}

void OrderMarks::FUN_00539310(BYTE layers)
{
    field_9 = layers;
    field_8 = 3;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    order_step = 4;
    marked_tile.z = !view_surface();
    g_interface->FUN_00481360(&field_60);
    FUN_0053d270(1);
}

void OrderMarks::FUN_005393b0(BYTE layers)
{
    field_9 = layers;
    field_8 = 4;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    order_step = 6;
    marked_tile.z = !view_surface();
    g_interface->FUN_00481360(&field_60);
    FUN_0053d270(1);
}

void OrderMarks::FUN_00539450(BYTE layers)
{
    field_9 = layers;
    field_8 = 5;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    order_step = 8;
}

void OrderMarks::FUN_00539490(BYTE layers)
{
    field_9 = layers;
    field_8 = 6;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    order_step = 10;
}

void OrderMarks::FUN_005394d0(BYTE layers, int command)
{
    field_9 = layers;
    field_8 = 7;
    FUN_005396c0(command, &field_10, &field_14, &field_18, &field_1c, 0);
    order_step = 2;
}

void OrderMarks::FUN_00539510(int entry, BYTE layers)
{
    field_9 = layers;
    field_8 = 8;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    order_step = 1;
    field_4c = entry;
    clear(object, make_map_object(entry, marked_part, 1));
    marked_tile.x = 0;
    marked_tile.y = 0;
    clear_found();
    if (DRAWS_WATER) {
        g_interface->FUN_00481360(&field_60);
        FUN_005439c0(&field_60, marked_tile.z, field_58, 1);
    }
}

void OrderMarks::FUN_00539600(MapObject *builder, BYTE layers)
{
    field_9 = layers;
    field_8 = 9;
    FUN_005396c0(2, &field_10, &field_14, &field_18, &field_1c, 0);
    order_step = 1;
    hold(field_5c, builder);
    field_4c = ((BuildingValues *)field_5c->entry_values)->field_dc;
    clear(object, make_map_object(field_4c, marked_part, 1));
    marked_tile.x = 0;
    marked_tile.y = 0;
}

// The kinds of ground a unit goes on: 1 land, 2 water, 3 both
static __forceinline int ground_kinds(MapObject *unit)
{
    switch (unit->entry_values[38] >> 3 & 7) {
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
void OrderMarks::FUN_005396c0(int command, int *a, BYTE *kinds, int *mark, int *other,
                              MapObject *builder)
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
            ListSlot *list = g_interface->selected_here();
            int index = -1;
            while (List<Inline>::next_live(list->array, index)) {
                MapObject *unit = (MapObject *)list->array->elements[index];
                if (IS_A(unit, OBJECT_MINELAYER) && unit->player_part() &&
                    g_interface->get_part()->player->player_bit ==
                        unit->player_part()->player->player_bit)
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

void OrderMarks::FUN_0053b390()
{
    if (field_8 != 8 || order_step != 1 || !object)
        return;
    if (DRAWS_WATER)
        FUN_005439c0(&field_60, marked_tile.z, field_58, 0);
    clear_found();
    mark_building(0);
    mark_all(1);
    field_58 = (field_58 + 1) % 4;
    FUN_00539a20(marked_tile.x, marked_tile.y, marked_tile.z, 0, 1, -1);
}

void OrderMarks::FUN_0053b500()
{
    if (!order_step) {
        clear(object, DAT_0073675c);
        clear(field_5c, DAT_0073675c);
        return;
    }
    switch (field_8) {
    case 0:
        order_step = 0;
        if (field_c) {
            set_mark(marked_tile.x, marked_tile.y, marked_tile.z, 0);
            show();
        }
        break;
    case 1:
    case 2:
        if (order_step == 3) {
            FUN_0053bd80(&field_28, marked_tile.z, field_18, field_1c, 0);
            show();
        }
        break;
    case 7:
        if (order_step == 3) {
            mark_between(0);
            show();
        }
        break;
    case 8:
        if (DRAWS_WATER)
            FUN_005439c0(&field_60, marked_tile.z, field_58, 0);
        mark_building(0);
        show();
        clear(object, DAT_0073675c);
        clear(field_5c, DAT_0073675c);
        break;
    case 9:
        FUN_0053d0b0(&marked_tile, field_48, 0);
        show();
        clear(object, DAT_0073675c);
        clear(field_5c, DAT_0073675c);
        break;
    case 3:
        if (order_step == 4)
            FUN_0053d270(0);
        else if (order_step == 5) {
            FUN_0053c190(&field_28, marked_tile.z, 0);
            show();
        }
        break;
    case 4:
        if (order_step == 6)
            FUN_0053d270(0);
        else if (order_step == 7) {
            FUN_0053c190(&field_28, marked_tile.z, 0);
            show();
        }
        break;
    case 5:
        if (order_step == 9) {
            FUN_0053c300(&field_28, marked_tile.z, 0);
            show();
        }
        break;
    case 6:
        if (order_step == 11) {
            FUN_0053c300(&field_28, marked_tile.z, 0);
            show();
        }
        break;
    }
    order_step = 0;
}

void OrderMarks::FUN_0053b9a0(Position *tile)
{
    tile->copy(marked_tile);
}

void OrderMarks::FUN_0053b9d0(int *entry, Position *tile, int *direction)
{
    *entry = field_4c;
    tile->copy(marked_tile);
    if (field_8 == 8)
        *direction = field_58;
    else
        *direction = 0;
    clear(object, DAT_0073675c);
    clear(field_5c, DAT_0073675c);
}

void OrderMarks::FUN_0053ba90(Position *from, Position *to)
{
    from->copy(marked_tile);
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
        DWORD cell = g_tiles[y][x];
        if (!(DAT_0073a894 & 1 << ground(cell, layer)) && occupant(x, y, layer) == 0 &&
            (layer || (g_tiles[y][x] & 15) != 5) && (DAT_008780a0[y][x] & 7) != 1 &&
            (!(kinds & 16) || layer || (cell & 15) != 6))
            can = 1;
    } else {
        if (kinds & 1) {
            DWORD cell = g_tiles[y][x];
            if (((WORD)DAT_0073a890 & 1 << ground(cell, layer)) &&
                (!(kinds & 16) || layer || (cell & 15) != 6) &&
                (occupant(x, y, layer) == 0 && (layer || (g_tiles[y][x] & 15) != 5) ||
                 (kinds & 4) && ground(cell, layer) == 5))
                can = 1;
        }
        if ((kinds & 2) && (DAT_0073a894 & 1 << ground(g_tiles[y][x], layer)))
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

void OrderMarks::FUN_0053bad0(RECT edges, int border, PositionArray *tiles, int layer, int a,
                              int kinds)
{
    shrink(edges, border);
    int count = tiles->count;
    for (int i = 0; i < count; i++) {
        Position *tile = &tiles->elements[i];
        Position where(tile);
        int x = where.x;
        int y = where.y;
        if (x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom) {
            // (0x20: only near a friend's starting place)
            int can = can_be(x, y, layer, a, kinds);
            if (a && can && (kinds & 0x20) && !marked_part->LS_004d1090(x, y, layer))
                can = 0;
            tile->z = can;
        } else {
            tile->z = 0;
        }
    }
}

void OrderMarks::FUN_0053be70(RECT edges, int border, PositionArray *tiles, int a, int kinds,
                              int mark, int other, int on)
{
    shrink(edges, border);
    int count = tiles->count;
    int shown = 0;
    for (int i = 0; i < count; i++) {
        Position tile(&tiles->elements[i]);
        int x = tile.x;
        int y = tile.y;
        int layer = tile.z;
        if (!(DAT_00767f70[layer][y >> 2][x >> 2] & marked_part->player->player_bit) && x >= edges.left &&
            x < edges.right && y >= edges.top && y < edges.bottom) {
            if (on)
                shown = can_be(x, y, layer, a, kinds) ? mark : other;
        } else
            shown = on ? other : 0;
        set_mark(x, y, layer, shown);
    }
}

void OrderMarks::FUN_0053c430(RECT edges, int border, const Position *from,
                              const Position *to, int layer, int a, int kinds, int other,
                              int mark, int on)
{
    shrink(edges, border);
    int first_x, first_y, last_x, last_y;
    if (to->y >= from->y) {
        first_y = from->y;
        last_y = to->y;
    } else {
        first_y = to->y;
        last_y = from->y;
    }
    if (to->x >= from->x) {
        first_x = from->x;
        last_x = to->x;
    } else {
        first_x = to->x;
        last_x = from->x;
    }
    int shown = 0;
    for (int y = first_y; y <= last_y; y++)
        for (int x = first_x; x <= last_x; x++) {
            if (!(DAT_00767f70[layer][y >> 2][x >> 2] & marked_part->player->player_bit) &&
                x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom) {
                if (on)
                    shown = can_be(x, y, layer, a, kinds) ? mark : other;
            } else
                shown = on ? other : 0;
            set_mark(x, y, layer, shown);
        }
}

void OrderMarks::FUN_0053bd80(PositionArray *tiles, int layer, int mark, int other, int on)
{
    int count = tiles->count;
    for (int i = 0; i < count; i++) {
        Position tile(tiles->elements[i].x, tiles->elements[i].y,
                      tiles->elements[i].z);
        int shown;
        if (on) {
            if (tile.z &&
                !(DAT_00767f70[layer][tile.y >> 2][tile.x >> 2] &
                  marked_part->player->player_bit))
                shown = mark;
            else
                shown = other;
        } else
            shown = 0;
        set_mark(tile.x, tile.y, layer, shown);
    }
}

void OrderMarks::FUN_0053c190(PositionArray *tiles, int layer, int on)
{
    int count = tiles->count;
    if (on) {
        for (int i = 0; i < count; i++) {
            Position tile(&tiles->elements[i]);
            int mark;
            if (!(DAT_00767f70[layer][tile.y >> 2][tile.x >> 2] &
                  marked_part->player->player_bit)) {
                switch (tile.z) {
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
            set_mark(tile.x, tile.y, layer, mark);
        }
    } else {
        for (int i = 0; i < count; i++) {
            Position tile(&tiles->elements[i]);
            set_mark(tile.x, tile.y, layer, 0);
        }
    }
}

void OrderMarks::FUN_0053c300(PositionArray *tiles, int layer, int on)
{
    int count = tiles->count;
    if (on) {
        for (int i = 0; i < count; i++) {
            Position tile(&tiles->elements[i]);
            int mark;
            switch (tile.z) {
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
            set_mark(tile.x, tile.y, layer, mark);
        }
    } else {
        for (int i = 0; i < count; i++) {
            Position tile(&tiles->elements[i]);
            set_mark(tile.x, tile.y, layer, 0);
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

void OrderMarks::FUN_0053d0b0(const Position *tile, int how, int on)
{
    int mark;
    if (on)
        mark = gather_mark(how);
    else
        mark = 0;
    set_mark(tile->x, tile->y, tile->z, mark);
}

void OrderMarks::FUN_0053d140(MapObject *object, Position *tile, int mark, int on)
{
    if (on) {
        if (!object)
            return;
        Position now(&object->position);
        now.x >>= 8;
        now.y >>= 8;
        now.z >>= 13;
        if (now.x != tile->x || now.y != tile->y ||
            now.z != tile->z)
            set_mark(tile->x, tile->y, tile->z, 0);
        tile->copy(now);
        if (object->FUN_0049bd90_s45() && !object->FUN_0049bd90_s46())
            return;
    }
    set_mark(tile->x, tile->y, tile->z, on ? mark : 0);
}

void OrderMarks::FUN_0053d270(int on)
{
    int (__stdcall *can)(int, int, int) = FUN_004402b0;
    if (field_8 != 3)
        can = FUN_004403e0;
    if (on) {
        for (int y = field_60.top; y <= field_60.bottom; y++)
            for (int x = field_60.left; x <= field_60.right; x++)
                if (!(DAT_00767f70[0][y >> 2][x >> 2] & marked_part->player->player_bit) &&
                    can(x, y, 0))
                    set_mark(x, y, 0, 22);
    } else {
        for (int y = field_60.top; y <= field_60.bottom; y++)
            for (int x = field_60.left; x <= field_60.right; x++)
                set_mark(x, y, 0, 0);
        mark_all(1);
    }
}

void OrderMarks::FUN_0053d410()
{
    if (FUN_0053d500()) {
        RECT edges = marked_part->get_level()->edges;
        if (DAT_009dcd8c >= edges.left && DAT_009dcd8c < edges.right &&
            DAT_009dcd90 >= edges.top && DAT_009dcd90 < edges.bottom)
            FUN_00539a20(DAT_009dcd8c, DAT_009dcd90, !view_surface(), 0, 1, -1);
    } else if (waits())
        FUN_0053d270(1);
}

int OrderMarks::FUN_0053d500()
{
    if (!order_step)
        return 0;
    switch (field_8) {
    case 0:
        return 1;
    case 1:
    case 2:
        return order_step != 2;
    case 7:
        return order_step != 2;
    case 3:
        return order_step != 4;
    case 4:
        return order_step != 6;
    case 5:
        return order_step != 8;
    case 6:
        return order_step != 10;
    case 8:
        return 1;
    case 9:
        return 1;
    }
    return 0;
}

void OrderMarks::FUN_0053d590()
{
    field_4 = 0;
}

void OrderMarks::FUN_0053d5a0()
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
        g_interface->FUN_00481360(&shown);
        if (!same(shown, field_60)) {
            FUN_0053d270(0);
            mark_all(1);
            field_60 = shown;
            FUN_0053d270(1);
        }
    } else
        FUN_00543cf0(1);
}

void OrderMarks::FUN_0053d720()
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

void OrderMarks::FUN_0053d860(int drawn, const Position *from, const Position *to,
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

void OrderMarks::FUN_0053d8b0(int drawn, const Position *from, const Position *to,
                              BYTE keys)
{
    int layer = !shown_surface();
    int top, bottom, left, right;
    if (to->y >= from->y) {
        top = from->y;
        bottom = to->y;
    } else {
        top = to->y;
        bottom = from->y;
    }
    if (to->x >= from->x) {
        left = from->x;
        right = to->x;
    } else {
        left = to->x;
        right = from->x;
    }
    int mark = drag_mark(drawn, keys);
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++)
            set_mark(x, y, layer, mark);
    if (!drawn)
        mark_all(1);
}

void OrderMarks::FUN_0053dab0(int drawn, const Position *from, const Position *to,
                              int camera, BYTE keys)
{
    int layer = !camera_surface();
    int mark = drag_mark(drawn, keys);
    const RECT *edges = &marked_part->get_level()->edges;
    FUN_00480ce0(edges, from->x, from->y,
                               to->x, to->y, camera, DAT_007814b8);
    for (int y = 0; y < 256; y++)
        if (DAT_007814b8[y].field_0 != -1)
            for (int x = DAT_007814b8[y].field_0; x <= DAT_007814b8[y].field_4; x++)
                set_mark(x, y, layer, mark);
    if (!drawn)
        mark_all(1);
}

void OrderMarks::FUN_0053dc90()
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
        if (field_74.count > 0)
            field_74.count = 0;
        if (field_88)
            FUN_0053e5b0(1);
        if (field_8c)
            mark_orders(1);
    }
    FUN_0053d410();
}

void OrderMarks::FUN_0053dd60(int found)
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

void OrderMarks::FUN_0053e2b0(int on)
{
    int i;
    if (on) {
        int count = field_74.count;
        for (i = 0; i < count; i++) {
            Type_00544a00 *source = &field_74.elements[i];
            if (source->field_c > source->field_8)
                FUN_0053e350(source, source->field_c, 5);
        }
        for (i = 0; i < count; i++) {
            Type_00544a00 *source = &field_74.elements[i];
            FUN_0053e350(source, source->field_8, 4);
        }
    } else {
        int count = field_74.count;
        for (i = 0; i < count; i++) {
            Type_00544a00 *source = &field_74.elements[i];
            FUN_0053e350(source, source->field_8 < source->field_c ? source->field_c : source->field_8,
                         0);
        }
    }
}

void OrderMarks::FUN_0053e350(const Type_00544a00 *source, int distance, int mark)
{
    RECT edges = marked_part->get_level()->edges;
    int left = source->field_0.x - distance;
    if (left < edges.left)
        left = edges.left;
    int right = source->field_0.x + distance;
    if (right >= edges.right)
        right = edges.right - 1;
    int top = source->field_0.y - distance;
    if (top < edges.top)
        top = edges.top;
    int bottom = source->field_0.y + distance;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++) {
            int down = y - source->field_0.y;
            if (down < 0)
                down = -down;
            int across = x - source->field_0.x;
            if (across < 0)
                across = -across;
            if ((across >= down ? across + down / 2 : down + across / 2) <= distance)
                set_mark(x, y, source->field_0.z, mark);
        }
}

void OrderMarks::FUN_0053e480()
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

void OrderMarks::FUN_0053e5b0(int on)
{
    int mark = on ? 29 : 0;
    RECT edges = marked_part->get_level()->edges;
    int left = edges.left >> 2;
    int top = edges.top >> 2;
    int right = (edges.right - 1) >> 2;
    int bottom = (edges.bottom - 1) >> 2;
    for (int cell_y = top; cell_y <= bottom; cell_y++)
        for (int cell_x = left; cell_x <= right; cell_x++)
            if (!(DAT_00769f70[cell_y][cell_x] & marked_part->player->player_bit)) {
                RECT cell;
                cell.left = cell_x * 4;
                cell.top = cell_y * 4;
                cell.right = cell.left + 3;
                cell.bottom = cell.top + 3;
                for (int y = cell.top; y <= cell.bottom; y++)
                    for (int x = cell.left; x <= cell.right; x++)
                        if (g_tiles[y][x] & 0x80000)
                            set_mark(x, y, 0, mark);
            }
}

void OrderMarks::FUN_0053e6f0()
{
    field_8c = !field_8c;
    if (field_8c) {
        FUN_0053ea40();
        return;
    }
    mark_orders(0);
    if (units.count > 0) {
        destruct_elements(units.elements, units.count);
        units.count = 0;
    }
    if (field_70)
        FUN_0053e2b0(1);
    if (field_88)
        FUN_0053e5b0(1);
    FUN_0053d410();
}

void OrderMarks::FUN_0053e7d0()
{
    field_90 = !field_90;
    if (field_8c) {
        mark_orders(0);
        int count = units.count;
        for (int i = 0; i < count;) {
            if (units.elements[i].source == 1) {
                units.remove_at(i);
                count--;
            } else
                i++;
        }
        FUN_0053ea40();
        mark_all(1);
    } else {
        mark_orders(0);
        if (units.count > 0) {
            destruct_elements(units.elements, units.count);
            units.count = 0;
        }
        if (field_70)
            FUN_0053e2b0(1);
        if (field_88)
            FUN_0053e5b0(1);
    }
    FUN_0053d410();
}

void OrderMarks::FUN_00543220(int on)
{
    mark_orders(on);
}

void OrderMarks::FUN_00543280(OrderedUnitMarks *orders, int on)
{
    mark_one(this, orders, on);
}

void OrderMarks::FUN_005437a0(BYTE what)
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

void OrderMarks::FUN_005439c0(const RECT *tiles, int layer, int direction, int on)
{
    Position where(0, 0, 0);
    Position tile(0, 0, 0);
    if (!DAT_00748ea0)
        return;
    if (on) {
        if (!object || ((BuildingValues *)object->entry_values)->kind != 7)
            return;
        tile.z = 0;
        for (int y = tiles->top; y <= tiles->bottom; y++) {
            tile.y = y;
            for (int x = tiles->left; x <= tiles->right; x++) {
                if (!bit_test(DAT_00787cb8, bit_of(x, y, 0))) {
                    bit_set(DAT_00787cb8, bit_of(x, y, 0));
                    tile.x = x;
                    int how = ((Building *)object)->FUN_004292d0(&tile, direction, 0, 0,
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

void OrderMarks::FUN_00543cf0(int a)
{
    if (!DRAWS_WATER)
        return;
    Inline_006ffa90 shown;
    g_interface->FUN_00481360(&shown);
    if (same(shown, field_60))
        return;
    if (DRAWS_WATER)
        FUN_005439c0(&field_60, marked_tile.z, field_58, 0);
    if (field_70)
        FUN_0053e2b0(1);
    if (field_88)
        FUN_0053e5b0(1);
    if (field_8c) {
        int count = units.count;
        for (int i = 0; i < count; i++)
            FUN_00543280(&units.elements[i], 1);
    }
    field_60 = shown;
    if (DRAWS_WATER)
        FUN_005439c0(&field_60, marked_tile.z, field_58, 1);
    if (a) {
        if (!fits(field_9, marked_tile.z))
            return;
        if (marked_tile.z == 0 || ((Building *)object)->building_kind == BUILDING_TUNNEL_ENTRANCE)
            mark_building(1);
    }
}

// Where a building sends its vehicles (the game asks the same whatever its
// kind)
static __forceinline void gather_point(CActive *&unit, Position *point)
{
    if (((Building *)unit)->FUN_0042ea00())
        ((Building *)unit)->FUN_004346e0(point);
    else if (((Building *)unit)->building_kind == BUILDING_SUPPLY_CENTER)
        ((Building *)unit)->FUN_004346e0(point);
    else if (((Building *)unit)->building_kind == BUILDING_TRANSPORT_CENTER)
        ((Building *)unit)->FUN_004346e0(point);
    else if (((Building *)unit)->building_kind == BUILDING_TUNNEL_ENTRANCE)
        ((Building *)unit)->FUN_004346e0(point);
    else
        ((Building *)unit)->FUN_004346e0(point);
}

// Brought up to date: 3 if it's elsewhere, 2 if it's gone (a building with no
// such point), else 0
BYTE OrderMarks::FUN_00543110(OrderedUnitMarks *orders)
{
    if (orders->marks.count > 0) {
        Position now(0, 0, 0);
        Building *building = (Building *)orders->unit;
        Position *last = &orders->marks.elements[0].last_tile;
        if (building->FUN_0042ea00())
            building->FUN_004346e0(&now);
        else if (building->building_kind == BUILDING_SUPPLY_CENTER)
            building->FUN_004346e0(&now);
        else if (building->building_kind == BUILDING_TRANSPORT_CENTER)
            building->FUN_004346e0(&now);
        else if (building->building_kind == BUILDING_TUNNEL_ENTRANCE)
            building->FUN_004346e0(&now);
        else if (building->building_kind == BUILDING_TELEPORT)
            building->FUN_004346e0(&now);
        else {
            if (last->x) {
                set_mark(last->x, last->y, last->z, 0);
                last->x = 0;
                last->y = 0;
                return 2;
            }
            return 0;
        }
        if (now.x != last->x || now.y != last->y ||
            now.z != last->z) {
            set_mark(last->x, last->y, last->z, 0);
            orders->marks.elements[0].last_tile.copy(now);
            return 3;
        }
    }
    return 0;
}

// A building's gathering point marked, the first of its marks
void OrderMarks::FUN_00540ac0(CActive *unit, OrderedUnitMarks *orders)
{
    if (orders->marks.count > 0) {
        destruct_elements(orders->marks.elements, orders->marks.count);
        orders->marks.count = 0;
    }
    orders->source = 2;
    hold(orders->unit, unit);
    MADE_MARK(mark);
    mark.field_4 = 8;
    mark.field_8 = 0;
    gather_point(unit, &mark.last_tile);
    int size = orders->marks.count;
    orders->marks.FUN_00544640(size + 1, -1, 1);
    orders->marks.elements[size].FUN_005377f0(&mark);
    mark.destroy();
}

// A builder's points it's done with taken from an order's mark, their marks
// too: whether there's any left. gone: bit 1 set if it changed.
int OrderMarks::FUN_005429d0(BuilderVehicle *builder, OrderMark *mark, BYTE *gone)
{
    Position at(0, 0, 0);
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
            int count = mark->field_30.count;
            while (count > 0) {
                Position *point = mark->field_30.elements;
                if (at.x == point->x && at.y == point->y)
                    break;
                set_mark(point->x, point->y, mark->field_1c, 0);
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
int OrderMarks::FUN_00542b10(MineLayer *layer, OrderMark *mark, BYTE *gone)
{
    Position at(0, 0, 0);
    switch (mark->field_4) {
    case 6:
        if (layer->FUN_00534050(&at)) {
            int count = mark->field_30.count;
            while (count > 0) {
                Position *point = mark->field_30.elements;
                if (at.x == point->x && at.y == point->y)
                    break;
                set_mark(point->x, point->y, point->z, 0);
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
            if (at.x != mark->field_56.x || at.y != mark->field_56.y ||
                at.z != mark->field_56.z || direction != mark->field_5c) {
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

// Whether a mark's target is there, and in the level of the part shown
static __forceinline int is_in_level(MapObject *const &target, PlayerPart *const &shown)
{
    if (!target || !(target->flags & 2) || !(target->flags & 4))
        return 0;
    if (target->player_part()) {
        PlayerPart *part = shown;
        Level *level = target->player_part()->get_level();
        if (level != part->get_level())
            return 0;
    }
    return 1;
}

// The same for a unit that carries
int OrderMarks::FUN_00542ca0(Vehicle *unit, OrderMark *mark, BYTE *gone)
{
    if (mark->field_4 == 9) {
        if (!mark->field_8)
            hold(mark->field_68, (MapObject *)unit->FUN_004b58f0());
        if (is_in_level(mark->field_68, marked_part) &&
            (mark->field_8 || unit->FUN_004b58f0())) {
            Position tile(&mark->field_68->position);
            tile.x = high_byte(tile.x);
            tile.y = high_byte(tile.y);
            tile.z >>= 13;
            Position at(Position::unset);
            at.FUN_0042cb30(&tile);
            if (at.x != mark->last_tile.x || at.y != mark->last_tile.y ||
                at.z != mark->last_tile.z)
                *gone |= 3;
            return 1;
        }
        FUN_0053d140(mark->field_68, &mark->last_tile, mark->field_28, 0);
        *gone |= 2;
        return 0;
    }
    if (mark->field_8)
        return 1;
    Position at(Position::unset);
    if (IS_A(unit, OBJECT_CARRIER)) {
        CarrierVehicle *carrier = (CarrierVehicle *)unit;
        if (mark->field_4 == 10) {
            if (!carrier->FUN_0045b620())
                goto none;
            at.clear();
            carrier->FUN_0045b630(&at);
        } else {
            if (!carrier->FUN_0045b660())
                goto none;
            at.clear();
            carrier->FUN_0045b670(&at);
        }
    } else if ((unit->class_bits() & 0x4c00101) == 0x4c00101) {
        Class_00731b44 *carrier = (Class_00731b44 *)unit;
        if (mark->field_4 == 10) {
            if (!carrier->FUN_0049b0a0())
                goto none;
            at.clear();
            carrier->FUN_0049b0b0(&at);
        } else {
            if (!carrier->FUN_0049b0e0())
                goto none;
            at.clear();
            carrier->FUN_0049b0f0(&at);
        }
    } else if (IS_A(unit, OBJECT_TRANSPORTER)) {
        Transporter *carrier = (Transporter *)unit;
        if (mark->field_4 == 10) {
            if (!carrier->LS_005522c0())
                goto none;
            at.clear();
            carrier->LS_005522d0(&at);
        } else {
            if (!carrier->LS_00552300())
                goto none;
            at.clear();
            carrier->LS_00552310(&at);
        }
    } else
        return 1;
    if (at.x != mark->last_tile.x || at.y != mark->last_tile.y ||
        at.z != mark->last_tile.z) {
        set_mark(mark->last_tile.x, mark->last_tile.y, mark->last_tile.z, 0);
        mark->last_tile.copy(at);
        *gone |= 3;
    }
    return 1;

none:
    set_mark(mark->last_tile.x, mark->last_tile.y, mark->last_tile.z, 0);
    *gone |= 2;
    return 0;
}

// One of an order's marks shown, or taken away: by its kind
void OrderMarks::FUN_005432c0(OrderMark *mark, int on)
{
    switch (mark->field_4) {
    case 0: {
        Position tile(mark->field_14, mark->field_18, mark->field_1c);
        MapObject *building = mark->field_10;
        const RECT *edges = &marked_part->get_level()->edges;
        FUN_0053ca20(edges, building, &tile, mark->field_20, mark->field_24, on);
        break;
    }
    case 1: {
        Position tile(mark->field_14, mark->field_18, mark->field_1c);
        set_mark(tile.x, tile.y, tile.z,
                 on ? gather_mark(mark->field_24) : 0);
        break;
    }
    case 2: {
        Position tile(mark->field_14, mark->field_18, mark->field_1c);
        int shown;
        if (on) {
            if (mark->field_24 &&
                !(DAT_00767f70[tile.z][tile.y >> 2][tile.x >> 2] &
                  marked_part->player->player_bit))
                shown = 0x14;
            else
                shown = 0x15;
        } else
            shown = 0;
        set_mark(tile.x, tile.y, tile.z, shown);
        break;
    }
    case 3:
        FUN_0053bd80(&mark->field_30, mark->field_1c, mark->field_28, mark->field_2c, on);
        break;
    case 4:
        FUN_0053c190(&mark->field_30, mark->field_1c, on);
        break;
    case 5:
        FUN_0053c300(&mark->field_30, mark->field_1c, on);
        break;
    case 6: {
        int border = marked_part->get_level()->border;
        FUN_0053be70(marked_part->get_level()->edges, border, &mark->field_30, mark->field_44,
                     mark->field_48, mark->field_28, mark->field_2c, on);
        break;
    }
    case 7:
        if (mark->field_5c == -1) {
            int border = marked_part->get_level()->border;
            FUN_0053c430(marked_part->get_level()->edges, border, &mark->field_4a,
                         &mark->field_50, mark->field_4a.z, mark->field_44, mark->field_48,
                         mark->field_2c, mark->field_28, on);
        } else {
            int border = marked_part->get_level()->border;
            FUN_0053c770(marked_part->get_level()->edges, border, &mark->field_4a,
                         &mark->field_50, mark->field_4a.z, &mark->field_56, mark->field_5c,
                         mark->field_44, mark->field_48, mark->field_2c, mark->field_28, on);
        }
        break;
    case 8: {
        int placing = field_8 == 0 && order_step == 1;
        int shown;
        if (on) {
            if (placing)
                return;
            shown = 0xf;
        } else
            shown = 0;
        set_mark(mark->last_tile.x, mark->last_tile.y, mark->last_tile.z, shown);
        break;
    }
    case 9: {
        MapObject *target;
        if (!mark->field_8)
            target = mark->field_68;
        else {
            if (!mark->field_c)
                return;
            target = (MapObject *)mark->field_c->target_object;
        }
        if (!target)
            return;
        if (on && !is_in_level(target, marked_part))
            return;
        FUN_0053d140(target, &mark->last_tile, mark->field_28, on);
        break;
    }
    case 10:
    case 11:
        set_mark(mark->last_tile.x, mark->last_tile.y, mark->last_tile.z,
                 on ? mark->field_28 : 0);
        break;
    }
}

// A building ordered: its tile, and what's to be said of it
void OrderMarks::FUN_0053f480(OrderMark *mark, const OrderedVehicle *ordered, int own)
{
    if (!ordered->command)
        return;
    mark->field_8 = 0;
    clear(mark->field_10, make_map_object(ordered->command->field_1c, marked_part, 1));
    mark->field_14 = ordered->command->parameters[0];
    mark->field_18 = ordered->command->parameters[1];
    mark->field_1c = ordered->command->parameters[2];
    mark->field_20 = ordered->command->parameters[3];
    if (ordered->field_c) {
        if (DAT_00767f70[mark->field_1c][mark->field_18 >> 2][mark->field_14 >> 2] &
            marked_part->player->player_bit)
            mark->field_24 = 0;
        else
            mark->field_24 = ((Building *)ordered->field_c)
                                 ->FUN_0041e4c0((Building *)mark->field_10, mark->field_14,
                                                mark->field_18, mark->field_1c, 1, own);
        mark->field_4 = 1;
    } else if (((Building *)mark->field_10)->building_kind == BUILDING_LASER_WALL) {
        if (own)
            mark->field_24 = 1;
        else {
            Position nowhere(0, 0, 0);
            mark->field_24 = FUN_0043fc90(2, mark->field_14, mark->field_18, mark->field_1c,
                                          &nowhere, &marked_part->get_level()->edges, 0, 1);
        }
        mark->field_4 = 2;
    } else {
        if (DAT_00767f70[mark->field_1c][mark->field_18 >> 2][mark->field_14 >> 2] &
            marked_part->player->player_bit)
            mark->field_24 = 0;
        else {
            Position where(mark->field_14, mark->field_18, mark->field_1c);
            mark->field_24 = ((Building *)mark->field_10)
                                 ->FUN_00428600(&where, mark->field_20, own);
        }
        mark->field_4 = 0;
    }
}

// The constructors of its arrays
OrderMarkArray *OrderMarkArray::FUN_0053f090()
{
    construct_array(this);
    return this;
}

PositionArray *PositionArray::construct()
{
    construct_array(this);
    return this;
}

// Their constructors and destructors out of line, and copies

OrderMark *OrderMark::FUN_005376c0()
{
    field_c = 0;
    field_10 = 0;
    construct_array(&field_30);
    field_4a.clear();
    field_50.clear();
    field_56.clear();
    last_tile.clear();
    field_68 = 0;
    set_vftable(this, &vftable);
    return this;
}

void OrderMark::destruct()
{
    destroy();
}

OrderMark *OrderMark::deleting_destructor(unsigned flags)
{
    destroy();
    if (flags & 1)
        deallocate(this);
    return this;
}

// MFC's ConstructElements
static __forceinline void construct_elements(OrderMark *elements, int count)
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

static __forceinline void copy_elements(OrderMark *to, const OrderMark *from, int count)
{
    while (count--)
        (to++)->FUN_005377f0(from++);
}

OrderMark *OrderMark::FUN_005377f0(const OrderMark *from)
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
    field_30.FUN_00416040(from->field_30.count, -1, 1);
    copy_elements(field_30.elements, from->field_30.elements, from->field_30.count);
    field_44 = from->field_44;
    field_48 = from->field_48;
    field_4a = from->field_4a;
    field_50 = from->field_50;
    field_56 = from->field_56;
    field_5c = from->field_5c;
    last_tile = from->last_tile;
    hold(field_68, from->field_68);
    return this;
}

OrderedUnitMarks *OrderedUnitMarks::construct()
{
    unit = 0;
    construct_array(&marks);
    set_vftable(this, &vftable);
    current_count = 0;
    return this;
}

OrderedUnitMarks *OrderedUnitMarks::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    destroy_array(&marks, &Class_00736778::vftable);
    let_go(unit);
    if (flags & 1)
        deallocate(this);
    return this;
}

OrderedUnitMarks *OrderedUnitMarks::FUN_00537e60(const OrderedUnitMarks *from)
{
    source = from->source;
    current_count = from->current_count;
    hold(unit, from->unit);
    field_10 = from->field_10;
    field_14 = from->field_14;
    field_18 = from->field_18;
    array_set_size(&marks, from->marks.count);
    copy_elements(marks.elements, from->marks.elements, from->marks.count);
    return this;
}

OrderMarkArray *OrderMarkArray::deleting_destructor(unsigned flags)
{
    destroy_array(this, &Class_00736778::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

Class_0073679c *Class_0073679c::deleting_destructor(unsigned flags)
{
    destroy_array(this, &Class_007367ac::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

OrderedUnitMarksArray *OrderedUnitMarksArray::deleting_destructor(unsigned flags)
{
    destroy_array(this, &Class_007367bc::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

OrderMarks *OrderMarks::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_00736788::vftable);
    destroy_array(&units, &Class_007367bc::vftable);
    destroy_array(&field_74, &Class_007367ac::vftable);
    let_go(field_5c);
    let_go(object);
    destroy_array(&field_28, &Class_0072cd20::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// Saved, and read again. A part that can't be makes the stream's status say
// so.
#define STREAM_PART(part, slot)                                                 \
    if (!(&part)->slot(stream))                                                 \
        stream->status = STATUS_MISUSE

extern "C" Stream *__stdcall FUN_005379a0(Stream *stream, OrderMark *mark)
{
    write_value(stream, mark->field_4);
    write_value(stream, mark->field_8);
    stream->write_object(mark->field_c);
    stream->write_object(mark->field_10);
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
    write_position(stream, mark->last_tile);
    stream->write_object(mark->field_68);
    return stream;
}

extern "C" Stream *__stdcall FUN_00537b40(Stream *stream, OrderMark *mark)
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
    read_position(stream, mark->last_tile);
    read_object(stream, mark->field_68);
    return stream;
}

extern "C" void __stdcall read_entry_id(Stream *stream, int *id);
extern "C" void __stdcall write_entry_id(Stream *stream, int id);

extern "C" Stream *__stdcall FUN_00538560(Stream *stream, OrderMarks *marks)
{
    write_value(stream, marks->field_4);
    write_value(stream, marks->field_8);
    write_value(stream, marks->field_9);
    write_value(stream, marks->field_c);
    write_value(stream, marks->field_10);
    write_value(stream, marks->field_14);
    write_value(stream, marks->field_18);
    write_value(stream, marks->field_1c);
    stream->write_object((CountedObject *)marks->marked_part);
    write_value(stream, marks->order_step);
    STREAM_PART(marks->field_28, FUN_00438870);
    write_position(stream, marks->marked_tile);
    write_position(stream, marks->field_42);
    write_value(stream, marks->field_48);
    write_entry_id(stream, marks->field_4c);
    write_value(stream, marks->field_50);
    stream->write_object(marks->object);
    write_value(stream, marks->field_58);
    stream->write_object(marks->field_5c);
    STREAM_PART(marks->field_60, write);
    write_value(stream, marks->field_70);
    STREAM_PART(marks->field_74, FUN_00544230);
    write_value(stream, marks->field_88);
    write_value(stream, marks->field_8c);
    write_value(stream, marks->field_90);
    STREAM_PART(marks->units, FUN_005444f0);
    write_value(stream, marks->field_a8);
    return stream;
}

extern "C" Stream *__stdcall FUN_00538790(Stream *stream, OrderMarks *marks)
{
    read_value(stream, marks->field_4);
    read_value(stream, marks->field_8);
    read_value(stream, marks->field_9);
    read_value(stream, marks->field_c);
    read_value(stream, marks->field_10);
    read_value(stream, marks->field_14);
    read_value(stream, marks->field_18);
    read_value(stream, marks->field_1c);
    stream->read_object((CountedObject **)&marks->marked_part);
    read_value(stream, marks->order_step);
    STREAM_PART(marks->field_28, FUN_00438790);
    read_position(stream, marks->marked_tile);
    read_position(stream, marks->field_42);
    read_value(stream, marks->field_48);
    read_entry_id(stream, &marks->field_4c);
    read_value(stream, marks->field_50);
    read_object(stream, marks->object);
    read_value(stream, marks->field_58);
    read_object(stream, marks->field_5c);
    STREAM_PART(marks->field_60, read);
    read_value(stream, marks->field_70);
    STREAM_PART(marks->field_74, FUN_00544110);
    read_value(stream, marks->field_88);
    read_value(stream, marks->field_8c);
    read_value(stream, marks->field_90);
    STREAM_PART(marks->units, FUN_00544300);
    read_value(stream, marks->field_a8);
    return stream;
}

// A position's words, and its height without its layer

WORD Position::FUN_00544f20()
{
    return x;
}

WORD Position::FUN_00544f30()
{
    return y;
}

WORD Position::FUN_00544f40()
{
    return z & 0x1fff;
}

// Whether an object is of a part in the level
static __forceinline int is_in(MapObject *object, Level *level)
{
    return object->player_part()->get_level() == level;
}

void OrderMarks::LS_005398b0(Level *level)
{
    if (object && is_in(object, level)) {
        clear(object, 0);
        order_step = 0;
    }
    if (field_5c && is_in(field_5c, level)) {
        clear(field_5c, 0);
        order_step = 0;
    }
    int count = units.count;
    for (int i = 0; i < count; ) {
        if (units.elements[i].unit && units.elements[i].unit->player_part()
            && is_in(units.elements[i].unit, level)) {
            clear(units.elements[i].unit, 0);
            units.remove_at(i);
            count--;
            continue;
        }
        int marks = units.elements[i].marks.count;
        for (int j = 0; j < marks; ) {
            int gone = 0;
            if (units.elements[i].marks.elements[j].field_c
                && units.elements[i].marks.elements[j].field_c->target_object
                && ((MapObject *)units.elements[i].marks.elements[j].field_c->target_object)->player_part()
                && is_in((MapObject *)units.elements[i].marks.elements[j].field_c->target_object, level)) {
                clear(units.elements[i].marks.elements[j].field_c, 0);
                gone = 1;
            }
            if (units.elements[i].marks.elements[j].field_10
                && is_in(units.elements[i].marks.elements[j].field_10, level)) {
                clear(units.elements[i].marks.elements[j].field_10, 0);
                gone = 1;
            }
            if (units.elements[i].marks.elements[j].field_68
                && units.elements[i].marks.elements[j].field_68->player_part()
                && is_in(units.elements[i].marks.elements[j].field_68, level)) {
                clear(units.elements[i].marks.elements[j].field_68, 0);
                gone = 1;
            }
            if (gone) {
                units.elements[i].marks.remove_at(j);
                marks--;
            } else
                j++;
        }
        i++;
    }
}

// --- the footprint of a building --------------------------------------------

void OrderMarks::FUN_0053ca20(const RECT *edges, MapObject *building,
                              const Position *tile, int direction, int how, int on)
{
    if (!building)
        return;
    DWORD print = building->mesh->turned_footprints[direction];
    int cells = print & 0xffff;
    int corner_x = print >> 30;
    int corner_y = print >> 28 & 3;
    int left, right, top, bottom;
    if (tile->x - edges->left < corner_x)
        left = edges->left - tile->x + corner_x;
    else
        left = 0;
    if (tile->x - corner_x + 4 > edges->right)
        right = edges->right - tile->x + corner_x;
    else
        right = 4;
    if (tile->y - edges->top < corner_y)
        top = edges->top - tile->y + corner_y;
    else
        top = 0;
    if (tile->y - corner_y + 4 > edges->bottom)
        bottom = edges->bottom - tile->y + corner_y;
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
                set_mark(tile->x - corner_x + column, tile->y - corner_y + row,
                         tile->z, mark);
    // The two tiles 0x429e00 gives
    int first_x, first_y, second_x, second_y;
    ((Building *)building)->FUN_00429e00(tile->x, tile->y, direction << 6,
                                         &first_x, &first_y, &second_x, &second_y);
    int way = on ? 10 : 0;
    if (first_x != -1 && first_x >= edges->left && first_x < edges->right && first_y >= edges->top
        && first_y < edges->bottom)
        set_mark(first_x, first_y, tile->z, way);
    if (second_x != -1 && second_x >= edges->left && second_x < edges->right
        && second_y >= edges->top && second_y < edges->bottom)
        set_mark(second_x, second_y, tile->z, way);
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
    x += tile->x - corner_x;
    y += tile->y - corner_y;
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
        set_mark(x, y, tile->z, on ? mark : 0);
}

void OrderMarks::FUN_0053c770(RECT edges, int border, const Position *from,
                              const Position *to, int layer, const Position *tile,
                              int side, int a, int kinds, int other, int mark, int on)
{
    Position end(0, 0, 0);
    Position first(0, 0, 0);
    Position last(0, 0, 0);
    switch (side) {
    case 0:
        end.x = to->x;
        end.y = tile->y;
        first.x = from->x;
        first.y = tile->y + 1;
        last = *to;
        break;
    case 1:
        end.x = to->x;
        end.y = tile->y;
        first = *from;
        last.x = to->x;
        last.y = tile->y - 1;
        break;
    case 2:
        end.x = from->x;
        end.y = tile->y;
        first.x = from->x;
        first.y = tile->y + 1;
        last = *to;
        break;
    case 3:
        end.x = from->x;
        end.y = tile->y;
        first = *from;
        last.x = to->x;
        last.y = tile->y - 1;
        break;
    case 4:
        end.x = tile->x;
        end.y = to->y;
        first.x = tile->x + 1;
        first.y = from->y;
        last = *to;
        break;
    case 5:
        end.x = tile->x;
        end.y = to->y;
        first = *from;
        last.x = tile->x - 1;
        last.y = to->y;
        break;
    case 6:
        end.x = tile->x;
        end.y = from->y;
        first.x = tile->x + 1;
        first.y = from->y;
        last = *to;
        break;
    case 7:
        end.x = tile->x;
        end.y = from->y;
        first = *from;
        last.x = tile->x - 1;
        last.y = to->y;
        break;
    default:
        return;
    }
    FUN_0053c430(edges, border, tile, &end, layer, a, kinds, other, mark, on);
    if (first.x <= last.x && first.y <= last.y)
        FUN_0053c430(edges, border, &first, &last, layer, a, kinds, other, mark, on);
}

// --- an order's place, tile by tile -----------------------------------------

// A tile put in one of its fields
static __forceinline void put_tile(Position &tile, int x, int y, int layer)
{
    tile.x = x;
    tile.y = y;
    tile.z = layer;
}

static __forceinline int is_tile(const Position &tile, int x, int y, int layer)
{
    return x == tile.x && y == tile.y && layer == tile.z;
}

int OrderMarks::FUN_0053ae20(int x, int y, int layer)
{
    switch (order_step) {
    case 1:
        switch (field_8) {
        case 0:
            if (field_c) {
                set_mark(marked_tile.x, marked_tile.y, marked_tile.z, 0);
                mark_all(1);
            }
            break;
        case 8:
        case 9:
            if (DRAWS_WATER)
                FUN_005439c0(&field_60, marked_tile.z, field_58, 0);
            if (!field_48)
                return 0;
            if (field_8 == 8) {
                mark_building(0);
                mark_all(1);
            } else {
                FUN_0053d0b0(&marked_tile, field_48, 0);
                show();
            }
            clear(object, DAT_0073675c);
            clear(field_5c, DAT_0073675c);
            break;
        default:
            return 1;
        }
        order_step = 0;
        return 1;
    case 2:
        put_tile(marked_tile, x, y, layer);
        order_step = 3;
        return 0;
    case 3:
        switch (field_8) {
        case 1:
        case 2:
            FUN_0053bd80(&field_28, marked_tile.z, field_18, field_1c, 0);
            mark_all(1);
            break;
        case 7:
            mark_between(0);
            show();
            break;
        }
        order_step = 0;
        return 1;
    case 4:
        FUN_0053d270(0);
        put_tile(marked_tile, x, y, layer);
        order_step = 5;
        return 0;
    case 5:
        FUN_0053c190(&field_28, marked_tile.z, 0);
        show();
        order_step = 0;
        return 1;
    case 6:
        FUN_0053d270(0);
        put_tile(marked_tile, x, y, layer);
        order_step = 7;
        return 0;
    case 7:
        FUN_0053c190(&field_28, marked_tile.z, 0);
        show();
        order_step = 0;
        return 1;
    case 8:
        put_tile(marked_tile, x, y, layer);
        order_step = 9;
        return 0;
    case 9:
        FUN_0053c300(&field_28, marked_tile.z, 0);
        show();
        order_step = 0;
        return 1;
    case 10:
        put_tile(marked_tile, x, y, layer);
        order_step = 11;
        return 0;
    case 11:
        FUN_0053c300(&field_28, marked_tile.z, 0);
        show();
        order_step = 0;
        return 1;
    }
    return 1;
}

extern "C" int is_paused();             // whether the game is paused

// Whether the part shown hasn't seen a tile (it's its player's bit, set)
#define UNSEEN(x, y, layer)                                                                 \
    (DAT_00767f70[layer][(y) >> 2][(x) >> 2] & marked_part->player->player_bit)
#define UNSEEN_TILE(tile) UNSEEN((tile).x, (tile).y, (tile).z)

// While the game is paused what the camera shows may have changed: the
// places a bridge can begin at marked again
#define SHOW_AGAIN                                                                          \
    if (is_paused()) {                                                                      \
        Inline_006ffa90 shown;                                                              \
        g_interface->FUN_00481360(&shown);                                                  \
        if (!same(shown, field_60)) {                                                       \
            FUN_0053d270(0);                                                                \
            show();                                                                         \
            field_60 = shown;                                                               \
            FUN_0053d270(1);                                                                \
        }                                                                                   \
    }

int OrderMarks::FUN_00539a20(int x, int y, int layer, int keys, int a, int b)
{
    if (!a) {
        switch (order_step) {
        case 0:
        case 1:
        case 2:
            if (is_tile(marked_tile, x, y, layer))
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
            if (is_tile(marked_tile, x, y, layer))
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
            set_mark(marked_tile.x, marked_tile.y, marked_tile.z, 0);
            show();
        }
        put_tile(marked_tile, x, y, layer);
        if (field_c)
            set_mark(marked_tile.x, marked_tile.y, marked_tile.z, field_c);
        if (UNSEEN_TILE(marked_tile))
            field_48 = 0;
        else
            field_48 = 1;
        return field_48;
    case 1:
    case 2:
        if (order_step == 2) {
            put_tile(marked_tile, x, y, layer);
            if (!UNSEEN_TILE(marked_tile) && fits(field_9, layer)
                && (!(field_14 & 0x20)
                    || marked_part->LS_004d1090(marked_tile.x, marked_tile.y, marked_tile.z)))
                field_48 = 1;
            else
                field_48 = 0;
            return field_48;
        }
        FUN_0053bd80(&field_28, marked_tile.z, field_18, field_1c, 0);
        show();
        put_tile(field_42, x, y, layer);
        line_tiles(by_value(marked_tile), by_value(field_42), field_8 == 1 ? 1 : 2, &field_28);
        {
            int border = marked_part->get_level()->border;
            const RECT *edges = &marked_part->get_level()->edges;
            FUN_0053bad0(*edges, border, &field_28, marked_tile.z, field_10, field_14);
        }
        if (!fits(field_9, layer)) {
            field_48 = 0;
            return field_48;
        }
        FUN_0053bd80(&field_28, marked_tile.z, field_18, field_1c, 1);
        if (UNSEEN_TILE(field_42))
            field_48 = 0;
        else
            field_48 = 1;
        return field_48;
    case 3:
        if (order_step == 4) {
            SHOW_AGAIN
            put_tile(marked_tile, x, y, layer);
            if (UNSEEN_TILE(marked_tile))
                field_48 = 0;
            else
                field_48 = FUN_004402b0(marked_tile.x, marked_tile.y, marked_tile.z);
            return field_48;
        } else {
            FUN_0053c190(&field_28, marked_tile.z, 0);
            mark_all(1);
            put_tile(field_42, x, y, layer);
            int height;
            field_48 = FUN_00440820(by_value(marked_tile), by_value(field_42), &field_28, &height);
            if (UNSEEN_TILE(field_42))
                field_48 = 0;
            if (!fits(field_9, layer))
                return 0;
            FUN_0053c190(&field_28, marked_tile.z, 1);
            return field_48;
        }
    case 4:
        if (order_step == 6) {
            SHOW_AGAIN
            put_tile(marked_tile, x, y, layer);
            if (UNSEEN_TILE(marked_tile))
                field_48 = 0;
            else
                field_48 = FUN_004403e0(marked_tile.x, marked_tile.y, marked_tile.z);
            return field_48;
        } else {
            FUN_0053c190(&field_28, marked_tile.z, 0);
            mark_all(1);
            put_tile(field_42, x, y, layer);
            int height;
            field_48 = FUN_00441370(by_value(marked_tile), by_value(field_42), &field_28, &height);
            if (UNSEEN_TILE(field_42))
                field_48 = 0;
            if (!fits(field_9, layer))
                return 0;
            FUN_0053c190(&field_28, marked_tile.z, 1);
            return field_48;
        }
    case 5:
        if (order_step == 8) {
            put_tile(marked_tile, x, y, layer);
            field_48 = FUN_00443ce0(marked_tile.x, marked_tile.y, marked_tile.z);
            if (field_48 && UNSEEN(marked_tile.x, marked_tile.y, marked_tile.z)
                && UNSEEN(marked_tile.x - 1, marked_tile.y, marked_tile.z)
                && UNSEEN(marked_tile.x + 1, marked_tile.y, marked_tile.z)
                && UNSEEN(marked_tile.x, marked_tile.y + 1, marked_tile.z))
                field_48 = 0;
            return field_48;
        }
        FUN_0053c300(&field_28, marked_tile.z, 0);
        mark_all(1);
        put_tile(field_42, x, y, layer);
        field_48 = FUN_00443d40(by_value(marked_tile), by_value(field_42), &field_28);
        if (!fits(field_9, layer))
            return 0;
        FUN_0053c300(&field_28, marked_tile.z, 1);
        return field_48;
    case 6:
        if (order_step == 10) {
            put_tile(marked_tile, x, y, layer);
            field_48 = FUN_00443ce0(marked_tile.x, marked_tile.y, marked_tile.z);
            if (field_48 && UNSEEN(marked_tile.x, marked_tile.y, marked_tile.z)
                && UNSEEN(marked_tile.x - 1, marked_tile.y, marked_tile.z)
                && UNSEEN(marked_tile.x + 1, marked_tile.y, marked_tile.z)
                && UNSEEN(marked_tile.x, marked_tile.y + 1, marked_tile.z))
                field_48 = 0;
            return field_48;
        }
        FUN_0053c300(&field_28, marked_tile.z, 0);
        mark_all(1);
        put_tile(field_42, x, y, layer);
        field_48 = FUN_00444080(by_value(marked_tile), by_value(field_42), &field_28);
        if (!fits(field_9, layer))
            return 0;
        FUN_0053c300(&field_28, marked_tile.z, 1);
        return field_48;
    case 7:
        if (order_step == 2) {
            put_tile(marked_tile, x, y, layer);
            if (!UNSEEN_TILE(marked_tile) && fits(field_9, layer))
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
        if (!object)
            return 0;
        mark_building(0);
        show();
        if (DRAWS_WATER)
            FUN_005439c0(&field_60, marked_tile.z, field_58, 1);
        put_tile(marked_tile, x, y, layer);
        if (UNSEEN_TILE(marked_tile))
            field_48 = 0;
        else {
            // Asked for a player who isn't the one shown: its for the time
            PlayerPart *part = 0;
            if (b != -1 && g_players[b] && g_players[b]->part_in(0)) {
                part = object->player_part();
                object->set_player_part(g_players[b]->part_in(0));
            }
            int kind = ((BuildingValues *)object->entry_values)->kind;
            if (kind == 0x16 || kind == 0x17 || kind == 0x14 || kind == 0x15)
                field_48 = ((Building *)object)->FUN_00429c40(&marked_tile);
            else if (b == -1 && marked_part->player->race != RACE_LC) {
                // Whether one of the builders selected can come to it
                ObjectArray **selected = (ObjectArray **)g_interface->selected_here();
                MapObject *builder = 0;
                int i = -1;
                while (List<Inline>::next_live(*selected, i)) {
                    MapObject *object = (MapObject *)(*selected)->elements[i];
                    if (IS_A(object, OBJECT_BUILDER)
                        && object->player_part()
                        && g_interface->get_part()->player->player_bit
                               == object->player_part()->player->player_bit) {
                        builder = object;
                        break;
                    }
                }
                if (builder) {
                    ++builder->references;
                    Position from;
                    from.x = builder->position.tile_x();
                    from.y = builder->position.tile_y();
                    from.z = builder->position.z >> 13;
                    field_48 = ((Building *)object)
                                   ->FUN_00428630(&marked_tile, field_58, 0, 1, &from);
                    release(builder);
                } else
                    field_48 = ((Building *)object)->FUN_00428600(&marked_tile, field_58, 0);
            } else
                field_48 = ((Building *)object)->FUN_00428600(&marked_tile, field_58, 0);
            if (part)
                object->set_player_part(part);
        }
        if (is_paused())
            FUN_00543cf0(0);
        if (!fits(field_9, layer))
            return 0;
        if (layer == 1 && ((Building *)object)->building_kind != BUILDING_TUNNEL_ENTRANCE)
            return 0;
        mark_building(1);
        return field_48 != 0;
    case 9:
        if (!field_5c || !object)
            return 0;
        FUN_0053d0b0(&marked_tile, field_48, 0);
        mark_all(1);
        put_tile(marked_tile, x, y, layer);
        if (UNSEEN_TILE(marked_tile))
            field_48 = 0;
        else
            field_48 = ((Building *)field_5c)
                           ->FUN_0041e4c0((Building *)object, marked_tile.x,
                                          marked_tile.y, marked_tile.z, 0, 0);
        if (!fits(field_9, layer))
            return 0;
        FUN_0053d0b0(&marked_tile, field_48, 1);
        return field_48 != 0;
    }
    return 0;
}

// --- how far the buildings reach, found -------------------------------------

static __forceinline void put_reach(Type_00544a00 &to, MapObject *building)
{
    const BuildingValues *values = (const BuildingValues *)building->entry_values;
    Position at(&building->position);
    to.field_0.x = at.x >> 8;
    to.field_0.y = at.y >> 8;
    to.field_0.z = 0;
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
        new (&elements->field_0) Position;
}

void OrderMarks::FUN_0053de20()
{
    Type_00544a00 reach;
    if (field_74.count > 0)
        field_74.count = 0;
    if (marked_part->player->race == RACE_LC)
        return;
    ObjectArray **sources = marked_part->FUN_004c82d0();
    int i = -1;
    while (List<ByDeleting>::next_live(*sources, i)) {
        Building *source = (Building *)(*sources)->elements[i];
        put_reach(reach, source);
        int index = field_74.count;
        field_74.FUN_00544a00(index + 1, -1, 1);
        copy_reach(field_74.elements[index], reach);
        ObjectArray **supplied = &((Building *)(*sources)->elements[i])->supplied;
        int j = -1;
        while (List<ByDestructor>::next_live(*supplied, j)) {
            put_reach(reach, (MapObject *)(*supplied)->elements[j]);
            index = field_74.count;
            array_set_size(&field_74, index + 1);
            copy_reach(field_74.elements[index], reach);
        }
    }
}

// --- the orders found -------------------------------------------------------

static __forceinline void construct_elements(OrderedUnitMarks *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        if (elements)
            elements->construct();
}

// MFC's RemoveAll
static __forceinline void remove_all(OrderMarkArray *marks)
{
    if (marks->count > 0) {
        destruct_elements(marks->elements, marks->count);
        marks->count = 0;
    }
}

static __forceinline void remove_all(Class_00730a68 *ordered)
{
    if (ordered->count > 0) {
        OrderedVehicle *gone = ordered->elements;
        for (int count = ordered->count; count; count--, gone++)
            gone->deleting_destructor(0);
        ordered->count = 0;
    }
}

// One added at the end, and one put first
static __forceinline void add(OrderMarkArray *marks, const OrderMark *mark)
{
    int index = marks->count;
    marks->FUN_00544640(index + 1, -1, 1);
    marks->elements[index].FUN_005377f0(mark);
}

static __forceinline void add(OrderedUnitMarksArray *orders, const OrderedUnitMarks *one)
{
    int index = orders->count;
    orders->FUN_00544be0(index + 1, -1, 1);
    orders->elements[index].FUN_00537e60(one);
}

static __forceinline void put_first(OrderedUnitMarksArray *orders, const OrderedUnitMarks *one)
{
    int size = orders->count;
    if (size <= 0)
        orders->FUN_00544be0(1, -1, 1);
    else {
        orders->FUN_00544be0(size + 1, -1, 1);
        destruct_elements(&orders->elements[size], 1);
        FUN_0071eb10(&orders->elements[1], orders->elements, size * sizeof *orders->elements);
        construct_elements(orders->elements, 1);
    }
    orders->elements[0].FUN_00537e60(one);
}

// An empty one on the stack, its destructor inline
#define MADE_ORDERS(name)                                                                   \
    int name##_room[sizeof(OrderedUnitMarks) / sizeof(int)];                                \
    OrderedUnitMarks &name = *(OrderedUnitMarks *)name##_room;                              \
    name.unit = 0;                                                                          \
    construct_array(&name.marks);                                                           \
    set_vftable(&name, &OrderedUnitMarks::vftable);                                         \
    name.current_count = 0
static __forceinline void destroy(OrderedUnitMarks &orders)
{
    set_vftable(&orders, &OrderedUnitMarks::vftable);
    orders.marks.destruct();
    let_go(orders.unit);
}

static __forceinline int is_of_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

void OrderMarks::FUN_0053ea40()
{
    BYTE changed = 0;
    if (!field_8c)
        return;
    if (marked_part->player->race == RACE_LC
        && (units.count == 0 || units.elements[0].source != 0)) {
        MADE_ORDERS(made);
        put_first(&units, &made);
        destroy(made);
        FUN_0053f0b0(&units.elements[0]);
        changed = 1;
    }
    int count = units.count;
    for (int n = 0; n < count;) {
        OrderedUnitMarks *orders = &units.elements[n];
        if ((orders->source == 1 || orders->source == 2)
            && !(orders->unit && orders->unit->FUN_0049bd90_s295()
                 && units.elements[n].unit->flags & 4
                 && units.elements[n].unit->player_part()->get_level()
                        == marked_part->get_level())) {
            mark_one(this, &units.elements[n], 0);
            units.remove_at(n);
            count--;
            changed |= 2;
        } else
            n++;
    }
    ObjectArray **selected = (ObjectArray **)g_interface->selected_here();
    int i = -1;
    while (List<ByDestructor>::next_live(*selected, i)) {
        CActive *object = (CActive *)(*selected)->elements[i];
        if (object->player_part()->player->player_bit != marked_part->player->player_bit)
            continue;
        if (!(is_of_kind(object, 0x2c00101) || is_of_kind(object, 0x8c00101)
              || field_90 && (is_of_kind(object, 0xc00101) || is_of_kind(object, 0x20101))
              || is_of_kind(object, 0x10101)
                 && (((Building *)object)->FUN_0042ea00()
                     || ((Building *)object)->building_kind == BUILDING_SUPPLY_CENTER
                     || ((Building *)object)->building_kind == BUILDING_TRANSPORT_CENTER
                     || ((Building *)object)->building_kind == BUILDING_TELEPORT
                     || ((Building *)object)->building_kind == BUILDING_TUNNEL_ENTRANCE)))
            continue;
        int known = units.count;
        int k;
        for (k = 0; k < known; k++)
            if (units.elements[k].unit == object)
                break;
        if (k == known) {
            if (is_of_kind(object, 0x10101)) {
                MADE_ORDERS(made);
                add(&units, &made);
                destroy(made);
                FUN_00540ac0(object, &units.elements[units.count - 1]);
            } else {
                MADE_ORDERS(made);
                add(&units, &made);
                destroy(made);
                FUN_0053f690(object, &units.elements[units.count - 1]);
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
    if (DAT_007814a0.elements) {
        OrderedVehicle *gone = DAT_007814a0.elements;
        for (int count = DAT_007814a0.count; count; count--, gone++)
            gone->deleting_destructor(0);
        deallocate(DAT_007814a0.elements);
        DAT_007814a0.elements = 0;
    }
    set_vftable(&DAT_007814a0, &ArrayRoot::vftable);
}

static __forceinline void copy_ordered(OrderedVehicle *to, const OrderedVehicle *from, int count)
{
    while (count--)
        (to++)->FUN_00474cd0(from++);
}

void OrderMarks::FUN_0053f0b0(OrderedUnitMarks *orders)
{
    orders->source = 0;
    orders->field_10 = -1;
    orders->field_14 = -1;
    orders->field_18 = 0;
    clear(orders->unit, DAT_0073675c);
    remove_all(&orders->marks);
    if (!(DAT_007814b4 & 1)) {
        DAT_007814b4 |= 1;
        construct_array(&DAT_007814a0);
        atexit(FUN_0053f420);
    }
    remove_all(&DAT_007814a0);
    const Class_00730a68 *from = &marked_part->player->ordered_vehicles;
    DAT_007814a0.FUN_00474350(from->count, -1, 1);
    copy_ordered(DAT_007814a0.elements, from->elements, from->count);
    from = &marked_part->player->field_ec;
    int waiting = DAT_007814a0.count;
    DAT_007814a0.FUN_00474350(waiting + from->count, -1, 1);
    copy_ordered(&DAT_007814a0.elements[waiting], from->elements, from->count);
    field_a8 = DAT_007814a0.count;
    int count = DAT_007814a0.count;
    for (int i = 0; i < count; i++) {
        const OrderedVehicle *ordered = &DAT_007814a0.elements[i];
        if (ordered->command && ordered->field_8 == marked_part) {
            MADE_MARK(mark);
            FUN_0053f480(&mark, ordered, waiting <= i);
            add(&orders->marks, &mark);
            mark.destroy();
        }
    }
    remove_all(&DAT_007814a0);
}

void OrderMarks::FUN_0053f690(CActive *unit, OrderedUnitMarks *orders)
{
    remove_all(&orders->marks);
    orders->source = 1;
    hold(orders->unit, unit);
    UnitCommand *command = 0;
    if (!unit)
        return;
    if (is_of_kind(unit, 0xc00101))
        command = (UnitCommand *)((ScriptedUnit *)unit)->field_fc.object;
    else if (is_of_kind(unit, 0x20101))
        command = ((UnitList *)unit)->field_150;
    if (command) {
        MADE_MARK(mark);
        if (FUN_0053ff90(unit, command, 1, &mark))
            add(&orders->marks, &mark);
        mark.destroy();
    }
    int repeats = unit->command_flags & 1;
    int count = unit->commands.count;
    int i = unit->command_index;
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
            if (FUN_0053ff90(unit, (UnitCommand *)unit->commands.elements[i], 0, &mark))
                add(&orders->marks, &mark);
            mark.destroy();
        }
    if (field_90)
        FUN_0053f9f0(unit, orders);
}

// --- the orders found, brought up to date --------------------------------

// One put first
static __forceinline void put_first(OrderMarkArray *marks, const OrderMark *mark)
{
    int size = marks->count;
    if (size <= 0)
        array_set_size(marks, 1);
    else {
        array_set_size(marks, size + 1);
        destruct_elements(&marks->elements[size], 1);
        FUN_0071eb10(&marks->elements[1], marks->elements, size * sizeof *marks->elements);
        construct_elements(marks->elements, 1);
    }
    marks->elements[0].FUN_005377f0(mark);
}

// The function's own list of what's ordered
extern "C" Class_00730a68 DAT_00781488;
extern "C" BYTE DAT_0078149c;           // bit 0 once it's made

extern "C" void __cdecl FUN_00541480()
{
    set_vftable(&DAT_00781488, &Class_00730a88::vftable);
    if (DAT_00781488.elements) {
        OrderedVehicle *gone = DAT_00781488.elements;
        for (int count = DAT_00781488.count; count; count--, gone++)
            gone->deleting_destructor(0);
        deallocate(DAT_00781488.elements);
        DAT_00781488.elements = 0;
    }
    set_vftable(&DAT_00781488, &ArrayRoot::vftable);
}

// Whether a mark is of what a command orders: the building, its tile and its
// direction
static __forceinline int is_ordered(const OrderMark *mark, const UnitCommand *command)
{
    return command->field_1c == (int)mark->field_10->entry_id
        && command->parameters[0] == mark->field_14 && command->parameters[1] == mark->field_18
        && command->parameters[2] == mark->field_1c && command->parameters[3] == mark->field_20;
}

BYTE OrderMarks::FUN_00540f60(OrderedUnitMarks *orders)
{
    if (!(DAT_0078149c & 1)) {
        DAT_0078149c |= 1;
        construct_array(&DAT_00781488);
        atexit(FUN_00541480);
    }
    remove_all(&DAT_00781488);
    BYTE changed = 0;
    const Class_00730a68 *from = &marked_part->player->ordered_vehicles;
    DAT_00781488.FUN_00474350(from->count, -1, 1);
    copy_ordered(DAT_00781488.elements, from->elements, from->count);
    int waiting = DAT_00781488.count;
    from = &marked_part->player->field_ec;
    DAT_00781488.FUN_00474350(waiting + from->count, -1, 1);
    copy_ordered(&DAT_00781488.elements[waiting], from->elements, from->count);
    int count = DAT_00781488.count;
    if (count == field_a8) {
        remove_all(&DAT_00781488);
        return 0;
    }
    field_a8 = count;
    int marks = orders->marks.count;
    for (int n = 0; n < marks;) {
        OrderMark *mark = &orders->marks.elements[n];
        int i;
        for (i = 0; i < count; i++) {
            const OrderedVehicle *ordered = &DAT_00781488.elements[i];
            if (ordered->command && ordered->field_8 == marked_part
                && is_ordered(mark, ordered->command))
                break;
        }
        if (i == count) {
            changed |= 2;
            FUN_005432c0(mark, 0);
            orders->marks.remove_at(n);
            marks--;
        } else
            n++;
    }
    for (int i = 0; i < count; i++) {
        const OrderedVehicle *ordered = &DAT_00781488.elements[i];
        const UnitCommand *command = ordered->command;
        if (!command || ordered->field_8 != marked_part)
            continue;
        int k;
        int known = orders->marks.count;
        for (k = 0; k < known; k++)
            if (is_ordered(&orders->marks.elements[k], command))
                break;
        if (k == known) {
            MADE_MARK(mark);
            FUN_0053f480(&mark, ordered, waiting <= i);
            add(&orders->marks, &mark);
            changed |= 1;
            mark.destroy();
        }
    }
    remove_all(&DAT_00781488);
    return changed;
}

BYTE OrderMarks::FUN_005414e0(OrderedUnitMarks *orders)
{
    CActive *unit = orders->unit;
    BYTE changed = 0;
    if (!unit)
        return 2;
    UnitCommand *command = 0;
    if (is_of_kind(unit, 0xc00101))
        command = (UnitCommand *)((ScriptedUnit *)unit)->field_fc.object;
    else if (is_of_kind(unit, 0x20101))
        command = ((UnitList *)unit)->field_150;
    int count = unit->commands.count;
    int first = unit->command_index;
    int repeats = unit->command_flags & 1;
    int kept = 0;
    int is_new;
    if (orders->marks.count > 0 && orders->marks.elements[0].field_8 == 1) {
        OrderMark *mark = &orders->marks.elements[0];
        if (mark->field_c == command) {
            int kind = mark->field_4;
            int left = 0;
            kept = 1;
            is_new = 0;
            if (kind >= 0 && kind <= 5) {
                if (is_of_kind(unit, 0x2c00101))
                    left = FUN_005429d0((BuilderVehicle *)unit, &orders->marks.elements[0],
                                        &changed);
            } else if (kind >= 6 && kind <= 7) {
                if (is_of_kind(unit, 0x8c00101))
                    left = FUN_00542b10((MineLayer *)unit, &orders->marks.elements[0],
                                        &changed);
            } else
                left = FUN_00542ca0((Vehicle *)unit, mark, &changed);
            if (!left)
                orders->marks.remove_at(0);
        } else {
            FUN_005432c0(mark, 0);
            orders->marks.remove_at(0);
            changed |= 2;
            is_new = command != 0;
        }
    } else
        is_new = command != 0;
    if (field_90) {
        int marks = orders->marks.count;
        for (int i = kept != 0; i < marks;) {
            OrderMark *mark = &orders->marks.elements[i];
            if (mark->field_4 >= 9 && !FUN_00542ca0((Vehicle *)unit, mark, &changed)) {
                mark = &orders->marks.elements[i];
                if (!mark->field_8) {
                    if (mark->field_4 == 9)
                        orders->current_count &= ~1;
                    else if (mark->field_4 == 10)
                        orders->current_count &= ~2;
                    else
                        orders->current_count &= ~4;
                }
                orders->marks.remove_at(i);
                marks--;
            } else
                i++;
        }
        FUN_00542430(orders, &changed);
    }
    if (orders->field_10 != first || orders->field_14 != count || orders->field_18 != repeats) {
        orders->field_10 = first;
        orders->field_14 = count;
        orders->field_18 = repeats;
        if (first < 0) {
            if (repeats || first == -2)
                first = 0;
        } else if (command)
            first++;
        if (first < 0) {
            int marks = orders->marks.count;
            for (int i = 0; i < marks;) {
                OrderMark *mark = &orders->marks.elements[i];
                if (mark->field_8 == 2) {
                    FUN_005432c0(mark, 0);
                    orders->marks.remove_at(i);
                    changed |= 2;
                    marks--;
                } else
                    i++;
            }
        } else {
            int i = 0;
            int marks = orders->marks.count;
            if (marks > 0 && orders->marks.elements[0].field_8 == 1)
                i = 1;
            while (i < marks) {
                int k;
                for (k = first; k < count; k++)
                    if (orders->marks.elements[i].field_c == unit->commands.elements[k])
                        break;
                if (k == count && orders->marks.elements[i].field_8) {
                    FUN_005432c0(&orders->marks.elements[i], 0);
                    orders->marks.remove_at(i);
                    changed |= 2;
                    marks--;
                } else
                    i++;
            }
        }
        if (first >= 0)
            for (int i = first; i < count; i++) {
                int marks = orders->marks.count;
                int k;
                for (k = 0; k < marks; k++)
                    if (orders->marks.elements[k].field_c == unit->commands.elements[i])
                        break;
                if (k == marks) {
                    MADE_MARK(mark);
                    if (FUN_0053ff90(unit, (UnitCommand *)unit->commands.elements[i], 0,
                                     &mark)) {
                        add(&orders->marks, &mark);
                        changed |= 1;
                    }
                    mark.destroy();
                }
            }
    }
    if (is_new && command) {
        int marks = orders->marks.count;
        int i;
        for (i = 0; i < marks; i++)
            if (orders->marks.elements[i].field_c == command)
                break;
        if (i < marks) {
            OrderMark *mark = &orders->marks.elements[i];
            int kind = mark->field_4;
            mark->field_8 = 1;
            if (kind >= 6 && kind <= 7 && orders->unit
                && is_of_kind(orders->unit, 0x8c00101))
                ((MineLayer *)orders->unit)->FUN_005340a0(&mark->field_56,
                                                          &mark->field_5c);
            for (; i > 0; i--) {
                FUN_005432c0(&orders->marks.elements[0], 0);
                orders->marks.remove_at(0);
                changed |= 2;
            }
        } else {
            MADE_MARK(mark);
            if (FUN_0053ff90(unit, command, 1, &mark)) {
                put_first(&orders->marks, &mark);
                changed |= 1;
            }
            mark.destroy();
        }
    }
    return changed;
}

BYTE OrderMarks::FUN_00540cf0()
{
    BYTE changed = 0;
    if (field_8c && marked_part->player->race == RACE_LC
        && (units.count == 0 || units.elements[0].source != 0)) {
        MADE_ORDERS(made);
        put_first(&units, &made);
        destroy(made);
        FUN_0053f0b0(&units.elements[0]);
        changed = 1;
    }
    int count = units.count;
    for (int i = 0; i < count; i++) {
        BYTE done = 0;
        OrderedUnitMarks *orders = &units.elements[i];
        switch (orders->source) {
        case 0:
            done = FUN_00540f60(orders);
            break;
        case 1:
            done = FUN_005414e0(orders);
            break;
        case 2:
            done = FUN_00543110(orders);
            break;
        }
        changed |= done;
    }
    return changed;
}

// What a unit that carries has of its own, marked where it isn't yet
// (field_8's bits: 1 its target, 2 where it takes from, 4 where it brings to)
#define CARRIER_MARK(KIND, SHOWN, BIT, WHERE)                                               \
    {                                                                                       \
        MADE_MARK(mark);                                                                    \
        mark.field_8 = 0;                                                                   \
        mark.field_4 = KIND;                                                                \
        mark.field_28 = SHOWN;                                                              \
        WHERE;                                                                              \
        add(&orders->marks, &mark);                                                         \
        orders->current_count |= BIT;                                                       \
        *found |= 1;                                                                        \
        mark.destroy();                                                                     \
    }

void OrderMarks::FUN_00542430(OrderedUnitMarks *orders, BYTE *found)
{
    CActive *unit = orders->unit;
    if (!unit)
        return;
    if (is_of_kind(unit, 0x10c00101)) {
        CarrierVehicle *carrier = (CarrierVehicle *)unit;
        if (carrier->FUN_0045b620() && !(orders->current_count & 2))
            CARRIER_MARK(10, 10, 2, carrier->FUN_0045b630(&mark.last_tile))
        if (carrier->FUN_0045b660() && !(orders->current_count & 4))
            CARRIER_MARK(11, 10, 4, carrier->FUN_0045b670(&mark.last_tile))
    } else if (is_of_kind(unit, 0x4c00101)) {
        Class_00731b44 *carrier = (Class_00731b44 *)unit;
        if (carrier->FUN_0049b0a0() && !(orders->current_count & 2)) {
            MADE_MARK(mark);
            carrier->FUN_0049b0b0(&mark.last_tile);
            if (g_resources[mark.last_tile.y][mark.last_tile.x]) {
                mark.field_8 = 0;
                mark.field_4 = 10;
                mark.field_28 = 0x1f;
                add(&orders->marks, &mark);
                orders->current_count |= 2;
                *found |= 1;
            }
            mark.destroy();
        }
        if (carrier->FUN_0049b0e0() && !(orders->current_count & 4))
            CARRIER_MARK(11, 10, 4, carrier->FUN_0049b0f0(&mark.last_tile))
    } else if (is_of_kind(unit, 0x40c00101)) {
        Transporter *carrier = (Transporter *)unit;
        if (carrier->LS_005522c0() && !(orders->current_count & 2))
            CARRIER_MARK(10, 0x1f, 2, carrier->LS_005522d0(&mark.last_tile))
        if (carrier->LS_00552300() && !(orders->current_count & 4))
            CARRIER_MARK(11, 10, 4, carrier->LS_00552310(&mark.last_tile))
        MapObject *target = (MapObject *)carrier->FUN_004b58f0();
        if (target && !(orders->current_count & 1))
            CARRIER_MARK(9, 0x1f, 1, hold(mark.field_68, target))
    } else if (is_of_kind(unit, 0xc00101)) {
        MapObject *target = (MapObject *)((Vehicle *)unit)->FUN_004b58f0();
        if (target && !(orders->current_count & 1))
            CARRIER_MARK(9, 0x1e, 1, hold(mark.field_68, target);
                         if (is_of_kind(unit, 0x1c00101) || is_of_kind(unit, 0x20c00101))
                             mark.field_28 = 0x1f)
    }
}

// --- what a unit's orders mark ------------------------------------------------------------

extern "C" CommandType *__stdcall FUN_00458a60(int type);       // a command's type, or 0

// A command's marks begun: carried out now or waiting
static __forceinline void begin(OrderMark *mark, int what, UnitCommand *command, int now)
{
    mark->field_4 = what;
    mark->field_8 = now ? 1 : 2;
    hold(mark->field_c, command);
}

// One that asks for a tile, or a building, of a unit that carries
#define MARK_POINT(what, picture, call, bit)                                    \
    {                                                                           \
        MADE_MARK(mark);                                                        \
        call(&mark.last_tile);                                                  \
        mark.field_4 = what;                                                    \
        mark.field_8 = 0;                                                       \
        mark.field_28 = picture;                                                \
        add(&orders->marks, &mark);                                             \
        orders->current_count |= bit;                                           \
        mark.destroy();                                                         \
    }

// Its target's
#define MARK_TARGET(target, picture)                                            \
    {                                                                           \
        MADE_MARK(mark);                                                        \
        mark.field_4 = 9;                                                       \
        mark.field_8 = 0;                                                       \
        hold(mark.field_68, (MapObject *)target);                               \
        mark.field_28 = picture;                                                \
        add(&orders->marks, &mark);                                             \
        orders->current_count |= 1;                                             \
        mark.destroy();                                                         \
    }

// Whether what a unit is after can be shown: it's on the map, in the level
// shown if it's a player's
static __forceinline int can_be_shown(CountedObject *target, const OrderMarks *marks)
{
    if (!target || !(target->flags & 2) || !(target->flags & 4))
        return 0;
    MapObject *object = (MapObject *)target;
    if (!object->player_part())
        return 1;
    PlayerPart *shown = marks->marked_part;
    return object->player_part()->get_level() == shown->get_level();
}

// What a unit does of itself: the tiles a carrier takes from and brings to,
// and what the others are after
void OrderMarks::FUN_0053f9f0(CActive *unit, OrderedUnitMarks *orders)
{
    if (is_of_kind(unit, 0x10c00101)) {
        CarrierVehicle *carrier = (CarrierVehicle *)unit;
        if (carrier->FUN_0045b620())
            MARK_POINT(10, 10, carrier->FUN_0045b630, 2)
        if (carrier->FUN_0045b660())
            MARK_POINT(11, 10, carrier->FUN_0045b670, 4)
    } else if (is_of_kind(unit, 0x4c00101)) {
        Class_00731b44 *carrier = (Class_00731b44 *)unit;
        if (carrier->FUN_0049b0a0()) {
            MADE_MARK(mark);
            carrier->FUN_0049b0b0(&mark.last_tile);
            if (g_resources[mark.last_tile.y][mark.last_tile.x]) {
                mark.field_4 = 10;
                mark.field_8 = 0;
                mark.field_28 = 0x1f;
                add(&orders->marks, &mark);
                orders->current_count |= 2;
            }
            mark.destroy();
        }
        if (carrier->FUN_0049b0e0())
            MARK_POINT(11, 10, carrier->FUN_0049b0f0, 4)
    } else if (is_of_kind(unit, 0x40c00101)) {
        Transporter *carrier = (Transporter *)unit;
        if (carrier->LS_005522c0())
            MARK_POINT(10, 0x1f, carrier->LS_005522d0, 2)
        if (carrier->LS_00552300())
            MARK_POINT(11, 10, carrier->LS_00552310, 4)
        CountedObject *target = carrier->FUN_004b58f0();
        if (can_be_shown(target, this))
            MARK_TARGET(target, 0x1f)
    } else if (is_of_kind(unit, 0xc00101)) {
        CountedObject *target = ((Vehicle *)unit)->FUN_004b58f0();
        if (can_be_shown(target, this))
            MARK_TARGET(target, is_of_kind(unit, 0x1c00101) || is_of_kind(unit, 0x20c00101)
                                    ? 0x1f : 0x1e)
    }
}

// A unit's command marked, being carried out or waiting: 0 where it marks nothing
int OrderMarks::FUN_0053ff90(MapObject *unit, UnitCommand *command, int now,
                             OrderMark *mark)
{
    switch (command->type) {
    case COMMAND_BUILD:
    case COMMAND_DITCH:
    case COMMAND_FLATTEN:
    case COMMAND_WALL:
    case 0x24:
    case COMMAND_WIDE_BRIDGE:
    case COMMAND_NARROW_BRIDGE:
    case COMMAND_WIDE_TUNNEL:
    case COMMAND_NARROW_TUNNEL:
        if (unit && is_of_kind(unit, 0x2c00101))
            return mark_builder_order((BuilderVehicle *)unit, command, now, mark);
        return 0;
    case COMMAND_MINE:
    case 0x2a:
    case 0x2b:
    case 0x2c:
        if (unit && is_of_kind(unit, 0x8c00101))
            return FUN_00540820((MineLayer *)unit, command, now, mark);
        return 0;
    }
    if (!field_90)
        return 0;
    const CommandType *type = FUN_00458a60(command->type);
    if (!type)
        return 0;
    switch (type->field_6) {
    case 3:
        if (!command->target_object)
            return 0;
        break;
    case 4:
        break;
    default:
        return 0;
    }
    mark->field_8 = now ? 1 : 2;
    hold(mark->field_c, command);
    if (type->field_6 == 3) {
        mark->field_4 = 9;
        hold(mark->field_68, (MapObject *)command->target_object);
    } else {
        mark->field_4 = 10;
        mark->last_tile.x = command->parameters[0];
        mark->last_tile.y = command->parameters[1];
        mark->last_tile.z = command->parameters[2];
    }
    switch (command->type) {
    case COMMAND_MOVE:
    case COMMAND_ENTER:
    case COMMAND_TRANSPORTER_PUT_UNIT_TO_POINT:
    case COMMAND_TRANSPORTER_DROP_UNIT_TO_POINT:
        mark->field_28 = 10;
        return 1;
    case COMMAND_ATTACK:
    case COMMAND_ATTACK_ON_POINT:
        mark->field_28 = 0x1e;
        return 1;
    default:
        mark->field_28 = 0x1f;
        return 1;
    }
}

// A command's two tiles
#define TILES(from, to, command)                                                \
    Position to(command->parameters[3], command->parameters[4], command->parameters[5]); \
    Position from(command->parameters[0], command->parameters[1], command->parameters[2])

// A builder's: the points left of a work being done, or all a waiting one's
int OrderMarks::mark_builder_order(BuilderVehicle *builder, UnitCommand *command, int now,
                                   OrderMark *mark)
{
    int asks;
    BYTE kinds;
    int height;
    switch (command->type) {
    case COMMAND_BUILD: {
        if (now && builder->FUN_00449f50())
            return 0;
        begin(mark, 0, command, now);
        clear(mark->field_10, make_map_object(command->field_1c, marked_part, 1));
        mark->field_14 = command->parameters[0];
        mark->field_18 = command->parameters[1];
        mark->field_1c = command->parameters[2];
        mark->field_20 = command->parameters[3];
        if (DAT_00767f70[mark->field_1c][mark->field_18 >> 2][mark->field_14 >> 2]
            & marked_part->player->player_bit) {
            mark->field_24 = 0;
            return 1;
        }
        Position from(builder->position.tile_x(), builder->position.tile_y(),
                      builder->position.layer());
        Position at(mark->field_14, mark->field_18, mark->field_1c);
        mark->field_24 = ((Building *)mark->field_10)
                             ->FUN_00428630(&at, mark->field_20, 0, 1, &from);
        return 1;
    }
    case COMMAND_DITCH:
    case COMMAND_FLATTEN:
    case COMMAND_WALL:
    case 0x24:
        if (now) {
            if (!builder->FUN_00449f80(&mark->field_30))
                return 0;
            begin(mark, 3, command, 1);
            mark->field_1c = 0;
            FUN_005396c0(command->type, &asks, &kinds, &mark->field_28, &mark->field_2c, 0);
            return 1;
        }
        begin(mark, 3, command, 0);
        mark->field_1c = 0;
        {
            TILES(from, to, command);
            line_tiles(by_value(from), by_value(to), command->type == 0x24 ? 2 : 1,
                       &mark->field_30);
        }
        FUN_005396c0(command->type, &asks, &kinds, &mark->field_28, &mark->field_2c, 0);
        FUN_0053bad0(marked_part->get_level()->edges, marked_part->get_level()->border,
                     &mark->field_30, mark->field_1c, asks, kinds);
        return 1;
    case COMMAND_WIDE_BRIDGE:
    case COMMAND_NARROW_BRIDGE: {
        if (now) {
            if (!builder->FUN_00449f80(&mark->field_30))
                return 0;
            begin(mark, 4, command, 1);
            mark->field_1c = 0;
            return 1;
        }
        begin(mark, 4, command, 0);
        mark->field_1c = 0;
        TILES(from, to, command);
        if (command->type == COMMAND_WIDE_BRIDGE)
            FUN_00440820(by_value(from), by_value(to), &mark->field_30, &height);
        else
            FUN_00441370(by_value(from), by_value(to), &mark->field_30, &height);
        return 1;
    }
    case COMMAND_WIDE_TUNNEL:
    case COMMAND_NARROW_TUNNEL: {
        if (now) {
            if (!builder->FUN_00449f80(&mark->field_30))
                return 0;
            begin(mark, 5, command, 1);
            mark->field_1c = 1;
            return 1;
        }
        begin(mark, 5, command, 0);
        mark->field_1c = 1;
        TILES(from, to, command);
        // A bridge's number, which it never is here: every tunnel is marked
        // as one of 0x28's
        if (command->type == COMMAND_WIDE_BRIDGE)
            FUN_00443d40(by_value(from), by_value(to), &mark->field_30);
        else
            FUN_00444080(by_value(from), by_value(to), &mark->field_30);
        return 1;
    }
    }
    return 0;
}

// The same for one that lays: an area's, or a line's
int OrderMarks::FUN_00540820(MineLayer *layer, UnitCommand *command, int now,
                             OrderMark *mark)
{
    switch (command->type) {
    case COMMAND_MINE:
    case 0x2a:
    case 0x2b:
        mark->field_4a.x = command->parameters[0];
        mark->field_4a.y = command->parameters[1];
        mark->field_4a.z = command->parameters[2];
        mark->field_50.x = command->parameters[3];
        mark->field_50.y = command->parameters[4];
        mark->field_50.z = command->parameters[5];
        if (mark->field_4a.x > mark->field_50.x) {
            WORD swapped = mark->field_4a.x;
            mark->field_4a.x = mark->field_50.x;
            mark->field_50.x = swapped;
        }
        if (mark->field_4a.y > mark->field_50.y) {
            WORD swapped = mark->field_4a.y;
            mark->field_4a.y = mark->field_50.y;
            mark->field_50.y = swapped;
        }
        if (now) {
            if (!layer->FUN_005340a0(&mark->field_56, &mark->field_5c))
                return 0;
            mark->field_4 = 7;
            mark->field_8 = 1;
        } else {
            mark->field_4 = 7;
            mark->field_8 = 2;
            mark->field_5c = -1;
        }
        FUN_005396c0(command->type, &mark->field_44, &mark->field_48, &mark->field_28,
                     &mark->field_2c, 0);
        return 1;
    case 0x2c:
        if (now) {
            if (!layer->FUN_00533e00(&mark->field_30))
                return 0;
            begin(mark, 6, command, 1);
        } else {
            begin(mark, 6, command, 0);
            TILES(from, to, command);
            line_tiles(by_value(from), by_value(to), 1, &mark->field_30);
        }
        FUN_005396c0(command->type, &mark->field_44, &mark->field_48, &mark->field_28,
                     &mark->field_2c, 0);
        return 1;
    }
    return 0;
}
// The arrays, saved and read: how many, the step they grow by, and each element

void PositionArray::destruct()
{
    destroy_array(this, &Class_0072cd20::vftable);
}

void OrderMarkArray::destruct()
{
    destroy_array(this, &Class_00736778::vftable);
}

void OrderMarkArray::FUN_00544640(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void Class_0073679c::FUN_00544a00(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void OrderedUnitMarksArray::FUN_00544be0(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

int OrderMarkArray::FUN_00543ec0(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    array_set_size_step(this, 0, grow, 1);
    for (int i = 0; i < count; i++) {
        MADE_MARK(mark);
        FUN_00537b40(stream, &mark);
        int index = this->count;
        FUN_00544640(index + 1, -1, 1);
        elements[index].FUN_005377f0(&mark);
        set_vftable(&mark, &OrderMark::vftable);
        let_go(mark.field_68);
        mark.field_30.destruct();
        let_go(mark.field_10);
        let_go(mark.field_c);
    }
    return 1;
}

int OrderMarkArray::FUN_00544090(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++)
        FUN_005379a0(stream, &elements[i]);
    return 1;
}

int Class_0073679c::FUN_00544110(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    array_set_size_step(this, 0, grow, 1);
    for (int i = 0; i < count; i++) {
        Type_00544a00 reach;
        reach.field_0.clear();
        read_position(stream, reach.field_0);
        read_value(stream, reach.field_8);
        read_value(stream, reach.field_c);
        int index = this->count;
        FUN_00544a00(index + 1, -1, 1);
        elements[index] = reach;
    }
    return 1;
}

int Class_0073679c::FUN_00544230(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        Type_00544a00 &reach = elements[i];
        write_position(stream, reach.field_0);
        write_value(stream, reach.field_8);
        write_value(stream, reach.field_c);
    }
    return 1;
}

int OrderedUnitMarksArray::FUN_00544300(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    array_set_size_step(this, 0, grow, 1);
    for (int i = 0; i < count; i++) {
        int room[sizeof(OrderedUnitMarks) / sizeof(int)];
        OrderedUnitMarks &orders = *(OrderedUnitMarks *)room;
        orders.unit = 0;
        construct_array(&orders.marks);
        set_vftable(&orders, &OrderedUnitMarks::vftable);
        orders.current_count = 0;
        read_value(stream, orders.source);
        read_value(stream, orders.current_count);
        read_object(stream, orders.unit);
        read_value(stream, orders.field_10);
        read_value(stream, orders.field_14);
        read_value(stream, orders.field_18);
        STREAM_PART(orders.marks, FUN_00543ec0);
        int index = this->count;
        FUN_00544be0(index + 1, -1, 1);
        elements[index].FUN_00537e60(&orders);
        set_vftable(&orders, &OrderedUnitMarks::vftable);
        orders.marks.destruct();
        let_go(orders.unit);
    }
    return 1;
}

int OrderedUnitMarksArray::FUN_005444f0(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        OrderedUnitMarks &orders = elements[i];
        write_value(stream, orders.source);
        write_value(stream, orders.current_count);
        stream->write_object(orders.unit);
        write_value(stream, orders.field_10);
        write_value(stream, orders.field_14);
        write_value(stream, orders.field_18);
        STREAM_PART(orders.marks, FUN_00544090);
    }
    return 1;
}
