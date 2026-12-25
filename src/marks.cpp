// The marks on the map's tiles (src/marks.h): the place of the order the
// player is giving, the orders already given, the buildings' reach.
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
#include "markkinds.h"
#include "marks.h"
#include "orderplace.h"
#include "mesh.h"
#include "points.h"
#include "serial.h"
#include "buildingkind.h"
#include "commandnumbers.h"
#include "race.h"
#include "objectkind.h"

// The null objects the game stores in a slot it clears: 0, in .rdata
static CountedObject *const g_null_object_marks = 0;

// The console's interface.DrawWaterBasePlaces, and whether it's there
extern "C" int g_draws_water_base_places;
extern "C" int g_water_base_places_variable_added;

// By tile, a bit: whether OrderMarks::mark_water_base_places has found how it is, and whether it can
// have a building of kind 7; by layer, how
extern "C" DWORD g_water_base_checked[0x800];
extern "C" DWORD g_water_base_possible[0x800];
extern "C" DWORD g_marked_tiles[2 * 0x800];

// Whether a work can be done at a point (src/builder.cpp)
extern "C" int __stdcall can_do_work_at(int work, int x, int y, int layer,
                                        const Position *position, const RECT *edges, int own,
                                        int any);

// By row, what the camera shows of a dragged rectangle
extern "C" Span g_drag_rows[256];

extern "C" int drag_follows_camera();   // whether it's as the camera shows it (src/interface.cpp)

// By cell, players' bits (a player's at its +0x30); whether a set one says that
// the player sees the cell or, as g_unseen_cells's, that he doesn't isn't settled
extern "C" WORD DAT_00769f70[GRID_WIDTH][GRID_WIDTH];

// By tile: the terrain's kinds, bits 0 to 2; 1 is where an order's place can't
// be (OrderMarks::keep_possible_tiles)
extern "C" BYTE g_terrain_kinds[256][256];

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

static __forceinline void destruct_elements(BuildingReach *, int)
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
    command = 0;
    building = 0;
    construct_array(&tiles);
    line_start.clear();
    second_tile.clear();
    new (&builder_place) Position;
    new (&last_tile) Position;
    target = 0;
    set_vftable(this, &vftable);
}

__forceinline void OrderMark::destroy()
{
    set_vftable(this, &vftable);
    let_go(target);
    destroy_array(&tiles, &PositionArrayBase::vftable);
    let_go(building);
    let_go(command);
}

// A mark of a function's own
#define MADE_MARK(name)                                                         \
    int name##_room[sizeof(OrderMark) / sizeof(int)];                           \
    OrderMark &name = *(OrderMark *)name##_room;                                \
    name.construct()

// The console's variable, as the program starts
extern "C" void add_water_base_places_variable()
{
    BYTE made[sizeof(ConsoleEntry)];
    ConsoleEntry *variable = (ConsoleEntry *)made;
    g_water_base_places_variable_added = variable->add_int("interface.DrawWaterBasePlaces",
                                                           g_draws_water_base_places)
                       ->add();
    variable->destruct();
}

// A unit's marks set or taken away
__forceinline void mark_one(OrderMarks *marks, OrderedUnitMarks *orders, int on)
{
    int count = orders->marks.count;
    for (int i = 0; i < count; i++)
        marks->show_mark(&orders->marks.elements[i], on);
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
    if (reaches_shown)
        mark_reaches(on);
    if (ground_marks_shown)
        mark_ground_bits(on);
    if (orders_shown)
        mark_orders(on);
}

// The same with the orders' out of line
__forceinline void OrderMarks::show()
{
    if (reaches_shown)
        mark_reaches(1);
    if (ground_marks_shown)
        mark_ground_bits(1);
    if (orders_shown)
        mark_orders_called(1);
}

// The building held marked where it is
__forceinline void OrderMarks::mark_building(int on)
{
    MapObject *building = object;
    const RECT *edges = &marked_part->get_level()->edges;
    mark_footprint(edges, building, &marked_tile, building_direction, tile_states, on);
}

// PLACE_RECTANGLE's place, from one tile to another
__forceinline void OrderMarks::mark_between(int on)
{
    int border = marked_part->get_level()->border;
    const RECT *edges = &marked_part->get_level()->edges;
    mark_area(*edges, border, &marked_tile, &other_end,
              marked_tile.z, is_area, ground_kinds, mark_impossible, mark_possible, on);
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
    return place_kind == PLACE_WIDE_BRIDGE && order_step == STEP_WIDE_BRIDGE_START
        || place_kind == PLACE_NARROW_BRIDGE && order_step == STEP_NARROW_BRIDGE_START;
}

// The building held is a water base, and its places are drawn
#define DRAWS_WATER                                                             \
    (g_draws_water_base_places && place_kind == PLACE_BUILDING && object &&                  \
     ((BuildingValues *)object->entry_values)->kind == BUILDING_WATER_BASE)

// The places found forgotten
__forceinline void OrderMarks::clear_found()
{
    if (DRAWS_WATER)
        memset(g_water_base_checked, 0, sizeof g_water_base_checked);
}

// Whether the current view shows the surface (0 without one)
static __forceinline int view_surface()
{
    View *view = current_view();
    if (view)
        return g_camera_records.elements[view->cameras[view->camera_index]->record_index].layer == 0;
    return 0;
}

// The same, the view and its camera got by their functions
static __forceinline int camera_surface()
{
    if (current_view())
        return g_camera_records.elements[get_view(-1)->get_camera(-1)->record_index].layer == 0;
    return 0;
}

// And the view alone
static __forceinline int shown_surface()
{
    if (current_view()) {
        View *view = get_view(-1);
        return g_camera_records.elements[view->cameras[view->camera_index]->record_index].layer == 0;
    }
    return 0;
}

OrderMarks *OrderMarks::construct()
{
    construct_array(&tiles);
    marked_tile.clear();
    other_end.clear();
    object = 0;
    builder = 0;
    shown_tiles.left = 0;
    shown_tiles.top = 0;
    shown_tiles.right = 0;
    shown_tiles.bottom = 0;
    construct_array(&reaches);
    construct_array(&units);
    set_vftable(this, &Class_00736788::vftable);
    calls_to_refresh = 0;
    building_entry = -1;
    order_step = STEP_NONE;
    building_direction = 0;
    place_layers = 0;
    marked_part = 0;
    is_area = 0;
    ground_kinds = 1;
    mark_possible = 1;
    mark_impossible = 1;
    reaches_shown = 0;
    ground_marks_shown = 0;
    orders_shown = 1;
    all_orders_shown = 1;
    ordered_building_count = 0;
    set_mark_pictures();
    if (g_draws_water_base_places)
        memset(g_water_base_checked, 0, sizeof g_water_base_checked);
    return this;
}

void OrderMarks::destruct()
{
    set_vftable(this, &Class_00736788::vftable);
    destroy_array(&units, &OrderedUnitMarksArrayBase::vftable);
    destroy_array(&reaches, &BuildingReachArrayBase::vftable);
    ::let_go(builder);
    ::let_go(object);
    destroy_array(&tiles, &PositionArrayBase::vftable);
}

void OrderMarks::remake()
{
    set_mark_pictures();
    mark_all(1);
    show_place_again();
}

void OrderMarks::let_go()
{
    if (order_step)
        hide_place();
    clear(object, g_null_object_marks);
    clear(builder, g_null_object_marks);
    if (units.elements) {
        destruct_elements(units.elements, units.count);
        deallocate(units.elements);
        units.elements = 0;
    }
    units.count = units.room = 0;
}

void OrderMarks::set_part(PlayerPart *part)
{
    if (marked_part)
        mark_all(0);
    marked_part = part;
    if (part) {
        if (reaches_shown)
            find_reaches();
        if (units.count > 0 && units.elements[0].source == 0) {
            units.remove_at(0);
        }
        ordered_building_count = 0;
        if (reaches_shown || ground_marks_shown) {
            if (reaches_shown)
                mark_reaches(0);
            if (ground_marks_shown)
                mark_ground_bits(0);
            if (reaches_shown)
                mark_reaches(1);
            if (ground_marks_shown)
                mark_ground_bits(1);
        }
        if (!order_step) {
            int left = marked_part->get_level()->edges.left;
            marked_tile.x = (marked_part->get_level()->edges.right + left) / 2;
            int top = marked_part->get_level()->edges.top;
            marked_tile.y = (marked_part->get_level()->edges.bottom + top) / 2;
            marked_tile.z = 0;
        }
    }
    set_mark_pictures();
}

void OrderMarks::begin_tile(BYTE layers, int shown, int command)
{
    place_layers = layers;
    place_shown = shown;
    place_kind = PLACE_TILE;
    find_command_marks(2, &is_area, &ground_kinds, &mark_possible, &mark_impossible, 0);
    order_step = STEP_ONLY_PLACE;
    mark_orders(0);
    mark_all(1);
}

void OrderMarks::begin_narrow_line(BYTE layers, int command)
{
    place_layers = layers;
    place_kind = PLACE_NARROW_LINE;
    find_command_marks(command, &is_area, &ground_kinds, &mark_possible, &mark_impossible, 0);
    order_step = STEP_FIRST_END;
}

void OrderMarks::begin_wide_line(BYTE layers, int command)
{
    place_layers = layers;
    place_kind = PLACE_WIDE_LINE;
    find_command_marks(command, &is_area, &ground_kinds, &mark_possible, &mark_impossible, 0);
    order_step = STEP_FIRST_END;
}

void OrderMarks::begin_wide_bridge(BYTE layers)
{
    place_layers = layers;
    place_kind = PLACE_WIDE_BRIDGE;
    find_command_marks(2, &is_area, &ground_kinds, &mark_possible, &mark_impossible, 0);
    order_step = STEP_WIDE_BRIDGE_START;
    marked_tile.z = !view_surface();
    g_interface->get_shown_tiles(&shown_tiles);
    mark_bridge_starts(1);
}

void OrderMarks::begin_narrow_bridge(BYTE layers)
{
    place_layers = layers;
    place_kind = PLACE_NARROW_BRIDGE;
    find_command_marks(2, &is_area, &ground_kinds, &mark_possible, &mark_impossible, 0);
    order_step = STEP_NARROW_BRIDGE_START;
    marked_tile.z = !view_surface();
    g_interface->get_shown_tiles(&shown_tiles);
    mark_bridge_starts(1);
}

void OrderMarks::begin_wide_tunnel(BYTE layers)
{
    place_layers = layers;
    place_kind = PLACE_WIDE_TUNNEL;
    find_command_marks(2, &is_area, &ground_kinds, &mark_possible, &mark_impossible, 0);
    order_step = STEP_WIDE_TUNNEL_START;
}

void OrderMarks::begin_narrow_tunnel(BYTE layers)
{
    place_layers = layers;
    place_kind = PLACE_NARROW_TUNNEL;
    find_command_marks(2, &is_area, &ground_kinds, &mark_possible, &mark_impossible, 0);
    order_step = STEP_NARROW_TUNNEL_START;
}

void OrderMarks::begin_rectangle(BYTE layers, int command)
{
    place_layers = layers;
    place_kind = PLACE_RECTANGLE;
    find_command_marks(command, &is_area, &ground_kinds, &mark_possible, &mark_impossible, 0);
    order_step = STEP_FIRST_END;
}

void OrderMarks::begin_building(int entry, BYTE layers)
{
    place_layers = layers;
    place_kind = PLACE_BUILDING;
    find_command_marks(2, &is_area, &ground_kinds, &mark_possible, &mark_impossible, 0);
    order_step = STEP_ONLY_PLACE;
    building_entry = entry;
    clear(object, make_map_object(entry, marked_part, 1));
    marked_tile.x = 0;
    marked_tile.y = 0;
    clear_found();
    if (DRAWS_WATER) {
        g_interface->get_shown_tiles(&shown_tiles);
        mark_water_base_places(&shown_tiles, marked_tile.z, building_direction, 1);
    }
}

void OrderMarks::begin_builder_building(MapObject *builder, BYTE layers)
{
    place_layers = layers;
    place_kind = PLACE_CARRIED_BUILDING;
    find_command_marks(2, &is_area, &ground_kinds, &mark_possible, &mark_impossible, 0);
    order_step = STEP_ONLY_PLACE;
    hold(this->builder, builder);
    building_entry = ((BuildingValues *)this->builder->entry_values)->carried_building_entry;
    clear(object, make_map_object(building_entry, marked_part, 1));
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
void OrderMarks::find_command_marks(int command, int *is_area, BYTE *kinds, int *mark, int *other,
                                    MapObject *builder)
{
    if (command == 2) {
        *is_area = 0;
        *kinds = 1;
        *mark = 1;
        *other = 1;
        return;
    }
    if (command >= 0x68 && command <= 0x71 || command >= 0x72 && command <= 0x72) {
        *is_area = 0;
        *kinds = 1;
        *mark = 1;
        *other = 1;
        return;
    }
    if (command >= 0x7c && command <= 0x85) {
        *is_area = 0;
        *kinds = 1;
        *mark = 1;
        *other = 1;
        return;
    }
    switch (command) {
    case COMMAND_DITCH:
        *is_area = 1;
        *kinds = 0x18;
        *mark = 0x12;
        *other = 0x13;
        return;
    case COMMAND_FLATTEN:
        *is_area = 1;
        *kinds = 0x18;
        *mark = 0x10;
        *other = 0x11;
        return;
    case COMMAND_WALL:
        *is_area = 1;
        *kinds = 0x11;
        *mark = 0x14;
        *other = 0x15;
        return;
    case 0x161:
        *is_area = 1;
        *kinds = 0x31;
        *mark = 0x14;
        *other = 0x15;
        return;
    case 0x24:
        *is_area = 1;
        *kinds = 0x11;
        *mark = 0x10;
        *other = 0x11;
        return;
    case COMMAND_MINE:
    case 0x2a:
    case 0x2b:
    case 0x2c:
        *is_area = 1;
        *kinds = 0;
        *mark = 0x1b;
        *other = 0x1c;
        if (builder)
            *kinds |= ::ground_kinds(builder);
        else {
            ListSlot *list = g_interface->selected_here();
            int index = -1;
            while (List<Inline>::next_live(list->array, index)) {
                MapObject *unit = (MapObject *)list->array->elements[index];
                if (IS_A(unit, OBJECT_MINELAYER) && unit->player_part() &&
                    g_interface->get_part()->player->player_bit ==
                        unit->player_part()->player->player_bit)
                    *kinds |= ::ground_kinds(unit);
            }
        }
        if (!*kinds)
            *kinds = 1;
        if (*kinds & 1)
            *kinds |= 4;
        return;
    }
    *is_area = 0;
    *kinds = 1;
    *mark = 1;
    *other = 1;
}

void OrderMarks::turn_building()
{
    if (place_kind != PLACE_BUILDING || order_step != STEP_ONLY_PLACE || !object)
        return;
    if (DRAWS_WATER)
        mark_water_base_places(&shown_tiles, marked_tile.z, building_direction, 0);
    clear_found();
    mark_building(0);
    mark_all(1);
    building_direction = (building_direction + 1) % 4;
    place_over_tile(marked_tile.x, marked_tile.y, marked_tile.z, 0, 1, -1);
}

void OrderMarks::hide_place()
{
    if (!order_step) {
        clear(object, g_null_object_marks);
        clear(builder, g_null_object_marks);
        return;
    }
    switch (place_kind) {
    case PLACE_TILE:
        order_step = STEP_NONE;
        if (place_shown) {
            set_mark(marked_tile.x, marked_tile.y, marked_tile.z, 0);
            show();
        }
        break;
    case PLACE_NARROW_LINE:
    case PLACE_WIDE_LINE:
        if (order_step == STEP_OTHER_END) {
            mark_tiles_by_sight(&tiles, marked_tile.z, mark_possible, mark_impossible, 0);
            show();
        }
        break;
    case PLACE_RECTANGLE:
        if (order_step == STEP_OTHER_END) {
            mark_between(0);
            show();
        }
        break;
    case PLACE_BUILDING:
        if (DRAWS_WATER)
            mark_water_base_places(&shown_tiles, marked_tile.z, building_direction, 0);
        mark_building(0);
        show();
        clear(object, g_null_object_marks);
        clear(builder, g_null_object_marks);
        break;
    case PLACE_CARRIED_BUILDING:
        mark_tile(&marked_tile, tile_states, 0);
        show();
        clear(object, g_null_object_marks);
        clear(builder, g_null_object_marks);
        break;
    case PLACE_WIDE_BRIDGE:
        if (order_step == STEP_WIDE_BRIDGE_START)
            mark_bridge_starts(0);
        else if (order_step == STEP_WIDE_BRIDGE_END) {
            mark_bridge_tiles(&tiles, marked_tile.z, 0);
            show();
        }
        break;
    case PLACE_NARROW_BRIDGE:
        if (order_step == STEP_NARROW_BRIDGE_START)
            mark_bridge_starts(0);
        else if (order_step == STEP_NARROW_BRIDGE_END) {
            mark_bridge_tiles(&tiles, marked_tile.z, 0);
            show();
        }
        break;
    case PLACE_WIDE_TUNNEL:
        if (order_step == STEP_WIDE_TUNNEL_END) {
            mark_tiles(&tiles, marked_tile.z, 0);
            show();
        }
        break;
    case PLACE_NARROW_TUNNEL:
        if (order_step == STEP_NARROW_TUNNEL_END) {
            mark_tiles(&tiles, marked_tile.z, 0);
            show();
        }
        break;
    }
    order_step = STEP_NONE;
}

void OrderMarks::get_tile(Position *tile)
{
    tile->copy(marked_tile);
}

void OrderMarks::get_building_place(int *entry, Position *tile, int *direction)
{
    *entry = building_entry;
    tile->copy(marked_tile);
    if (place_kind == PLACE_BUILDING)
        *direction = building_direction;
    else
        *direction = 0;
    clear(object, g_null_object_marks);
    clear(builder, g_null_object_marks);
}

void OrderMarks::get_ends(Position *from, Position *to)
{
    from->copy(marked_tile);
    to->copy(other_end);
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
        if (!(g_water_kinds & 1 << ground(cell, layer)) && occupant(x, y, layer) == 0 &&
            (layer || (g_tiles[y][x] & 15) != 5) && (g_terrain_kinds[y][x] & 7) != 1 &&
            (!(kinds & 16) || layer || (cell & 15) != 6))
            can = 1;
    } else {
        if (kinds & 1) {
            DWORD cell = g_tiles[y][x];
            if (((WORD)g_ground_kinds_to_stand & 1 << ground(cell, layer)) &&
                (!(kinds & 16) || layer || (cell & 15) != 6) &&
                (occupant(x, y, layer) == 0 && (layer || (g_tiles[y][x] & 15) != 5) ||
                 (kinds & 4) && ground(cell, layer) == 5))
                can = 1;
        }
        if ((kinds & 2) && (g_water_kinds & 1 << ground(g_tiles[y][x], layer)))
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

void OrderMarks::keep_possible_tiles(RECT edges, int border, PositionArray *tiles, int layer, int is_area,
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
            int can = can_be(x, y, layer, is_area, kinds);
            if (is_area && can && (kinds & 0x20) && !marked_part->is_near_starting_place(x, y, layer))
                can = 0;
            tile->z = can;
        } else {
            tile->z = 0;
        }
    }
}

void OrderMarks::mark_order_tiles(RECT edges, int border, PositionArray *tiles, int is_area, int kinds,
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
        if (!(g_unseen_cells[layer][y >> 2][x >> 2] & marked_part->player->player_bit) && x >= edges.left &&
            x < edges.right && y >= edges.top && y < edges.bottom) {
            if (on)
                shown = can_be(x, y, layer, is_area, kinds) ? mark : other;
        } else
            shown = on ? other : 0;
        set_mark(x, y, layer, shown);
    }
}

void OrderMarks::mark_area(RECT edges, int border, const Position *from,
                           const Position *to, int layer, int is_area, int kinds, int other,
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
            if (!(g_unseen_cells[layer][y >> 2][x >> 2] & marked_part->player->player_bit) &&
                x >= edges.left && x < edges.right && y >= edges.top && y < edges.bottom) {
                if (on)
                    shown = can_be(x, y, layer, is_area, kinds) ? mark : other;
            } else
                shown = on ? other : 0;
            set_mark(x, y, layer, shown);
        }
}

void OrderMarks::mark_tiles_by_sight(PositionArray *tiles, int layer, int mark, int other, int on)
{
    int count = tiles->count;
    for (int i = 0; i < count; i++) {
        Position tile(tiles->elements[i].x, tiles->elements[i].y,
                      tiles->elements[i].z);
        int shown;
        if (on) {
            if (tile.z &&
                !(g_unseen_cells[layer][tile.y >> 2][tile.x >> 2] &
                  marked_part->player->player_bit))
                shown = mark;
            else
                shown = other;
        } else
            shown = 0;
        set_mark(tile.x, tile.y, layer, shown);
    }
}

void OrderMarks::mark_bridge_tiles(PositionArray *tiles, int layer, int on)
{
    int count = tiles->count;
    if (on) {
        for (int i = 0; i < count; i++) {
            Position tile(&tiles->elements[i]);
            int mark;
            if (!(g_unseen_cells[layer][tile.y >> 2][tile.x >> 2] &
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

void OrderMarks::mark_tiles(PositionArray *tiles, int layer, int on)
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

// The mark by what Building::can_carry_at says of a building on a tile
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

void OrderMarks::mark_tile(const Position *tile, int how, int on)
{
    int mark;
    if (on)
        mark = gather_mark(how);
    else
        mark = 0;
    set_mark(tile->x, tile->y, tile->z, mark);
}

void OrderMarks::mark_target(MapObject *object, Position *tile, int mark, int on)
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
        if (object->is_wall() && !object->is_flier_down())
            return;
    }
    set_mark(tile->x, tile->y, tile->z, on ? mark : 0);
}

void OrderMarks::mark_bridge_starts(int on)
{
    int (__stdcall *can)(int, int, int) = can_begin_wide_bridge;
    if (place_kind != PLACE_WIDE_BRIDGE)
        can = can_begin_narrow_bridge;
    if (on) {
        for (int y = shown_tiles.top; y <= shown_tiles.bottom; y++)
            for (int x = shown_tiles.left; x <= shown_tiles.right; x++)
                if (!(g_unseen_cells[0][y >> 2][x >> 2] & marked_part->player->player_bit) &&
                    can(x, y, 0))
                    set_mark(x, y, 0, 22);
    } else {
        for (int y = shown_tiles.top; y <= shown_tiles.bottom; y++)
            for (int x = shown_tiles.left; x <= shown_tiles.right; x++)
                set_mark(x, y, 0, 0);
        mark_all(1);
    }
}

void OrderMarks::show_place_again()
{
    if (has_place()) {
        RECT edges = marked_part->get_level()->edges;
        if (g_tile_under_mouse_x >= edges.left && g_tile_under_mouse_x < edges.right &&
            g_tile_under_mouse_y >= edges.top && g_tile_under_mouse_y < edges.bottom)
            place_over_tile(g_tile_under_mouse_x, g_tile_under_mouse_y, !view_surface(), 0, 1, -1);
    } else if (waits())
        mark_bridge_starts(1);
}

int OrderMarks::has_place()
{
    if (!order_step)
        return 0;
    switch (place_kind) {
    case PLACE_TILE:
        return 1;
    case PLACE_NARROW_LINE:
    case PLACE_WIDE_LINE:
        return order_step != STEP_FIRST_END;
    case PLACE_RECTANGLE:
        return order_step != STEP_FIRST_END;
    case PLACE_WIDE_BRIDGE:
        return order_step != STEP_WIDE_BRIDGE_START;
    case PLACE_NARROW_BRIDGE:
        return order_step != STEP_NARROW_BRIDGE_START;
    case PLACE_WIDE_TUNNEL:
        return order_step != STEP_WIDE_TUNNEL_START;
    case PLACE_NARROW_TUNNEL:
        return order_step != STEP_NARROW_TUNNEL_START;
    case PLACE_BUILDING:
        return 1;
    case PLACE_CARRIED_BUILDING:
        return 1;
    }
    return 0;
}

void OrderMarks::forget_place()
{
    calls_to_refresh = 0;
}

void OrderMarks::refresh()
{
    if (calls_to_refresh-- > 0)
        return;
    calls_to_refresh = all_orders_shown ? 10 : 15;
    BYTE changed = refresh_orders();
    if (changed) {
        show_changes(changed);
        return;
    }
    if (waits()) {
        EmptyRect shown;
        g_interface->get_shown_tiles(&shown);
        if (!same(shown, shown_tiles)) {
            mark_bridge_starts(0);
            mark_all(1);
            shown_tiles = shown;
            mark_bridge_starts(1);
        }
    } else
        follow_camera(1);
}

void OrderMarks::set_mark_pictures()
{
    g_mark_pictures[1] = 1;
    g_mark_pictures[2] = 2;
    g_mark_pictures[3] = 5;
    g_mark_pictures[4] = 4;
    g_mark_pictures[5] = 8;
    g_mark_pictures[6] = 9;
    g_mark_pictures[7] = 10;
    g_mark_pictures[8] = 11;
    g_mark_pictures[10] = 20;
    g_mark_pictures[11] = 21;
    g_mark_pictures[12] = 22;
    g_mark_pictures[13] = 23;
    g_mark_pictures[14] = 6;
    g_mark_pictures[15] = 16;
    g_mark_pictures[16] = 17;
    g_mark_pictures[17] = 18;
    g_mark_pictures[18] = 19;
    g_mark_pictures[19] = 14;
    g_mark_pictures[20] = 15;
    g_mark_pictures[21] = 24;
    g_mark_pictures[22] = 25;
    g_mark_pictures[23] = 26;
    g_mark_pictures[24] = 12;
    g_mark_pictures[25] = 13;
    g_mark_pictures[26] = 27;
    g_mark_pictures[27] = 63;
    g_mark_pictures[0] = 0;
    g_mark_pictures[28] = 61;
    g_mark_pictures[9] = 6;
    g_mark_pictures[29] = 3;
    g_mark_pictures[30] = 7;
}

void OrderMarks::draw_drag_rectangle(int drawn, const Position *from, const Position *to,
                                     int camera, BYTE keys)
{
    if (!drag_follows_camera())
        draw_straight_drag_rectangle(drawn, from, to, keys);
    else
        draw_camera_drag_rectangle(drawn, from, to, camera, keys);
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

void OrderMarks::draw_straight_drag_rectangle(int drawn, const Position *from, const Position *to,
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

void OrderMarks::draw_camera_drag_rectangle(int drawn, const Position *from, const Position *to,
                                            int camera, BYTE keys)
{
    int layer = !camera_surface();
    int mark = drag_mark(drawn, keys);
    const RECT *edges = &marked_part->get_level()->edges;
    rows_of_rectangle(edges, from->x, from->y,
                               to->x, to->y, camera, g_drag_rows);
    for (int y = 0; y < 256; y++)
        if (g_drag_rows[y].first != -1)
            for (int x = g_drag_rows[y].first; x <= g_drag_rows[y].last; x++)
                set_mark(x, y, layer, mark);
    if (!drawn)
        mark_all(1);
}

void OrderMarks::show_reaches()
{
    reaches_shown = !reaches_shown;
    if (reaches_shown) {
        find_reaches();
        mark_reaches(1);
        if (ground_marks_shown)
            mark_ground_bits(1);
        if (orders_shown)
            mark_orders(1);
    } else {
        mark_reaches(0);
        if (reaches.count > 0)
            reaches.count = 0;
        if (ground_marks_shown)
            mark_ground_bits(1);
        if (orders_shown)
            mark_orders(1);
    }
    show_place_again();
}

void OrderMarks::refresh_reaches(int found)
{
    if (!reaches_shown)
        return;
    if (!found)
        mark_reaches(0);
    find_reaches();
    mark_reaches(1);
    if (ground_marks_shown)
        mark_ground_bits(1);
    if (orders_shown)
        mark_orders(1);
    show_place_again();
}

void OrderMarks::mark_reaches(int on)
{
    int i;
    if (on) {
        int count = reaches.count;
        for (i = 0; i < count; i++) {
            BuildingReach *source = &reaches.elements[i];
            if (source->second_reach > source->first_reach)
                mark_reach(source, source->second_reach, 5);
        }
        for (i = 0; i < count; i++) {
            BuildingReach *source = &reaches.elements[i];
            mark_reach(source, source->first_reach, 4);
        }
    } else {
        int count = reaches.count;
        for (i = 0; i < count; i++) {
            BuildingReach *source = &reaches.elements[i];
            mark_reach(source, source->first_reach < source->second_reach
                       ? source->second_reach : source->first_reach,
                       0);
        }
    }
}

void OrderMarks::mark_reach(const BuildingReach *source, int distance, int mark)
{
    RECT edges = marked_part->get_level()->edges;
    int left = source->tile.x - distance;
    if (left < edges.left)
        left = edges.left;
    int right = source->tile.x + distance;
    if (right >= edges.right)
        right = edges.right - 1;
    int top = source->tile.y - distance;
    if (top < edges.top)
        top = edges.top;
    int bottom = source->tile.y + distance;
    if (bottom >= edges.bottom)
        bottom = edges.bottom - 1;
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++) {
            int down = y - source->tile.y;
            if (down < 0)
                down = -down;
            int across = x - source->tile.x;
            if (across < 0)
                across = -across;
            if ((across >= down ? across + down / 2 : down + across / 2) <= distance)
                set_mark(x, y, source->tile.z, mark);
        }
}

void OrderMarks::toggle_ground_marks()
{
    ground_marks_shown = !ground_marks_shown;
    if (ground_marks_shown) {
        if (reaches_shown)
            mark_reaches(1);
        mark_ground_bits(1);
        if (orders_shown)
            mark_orders(1);
    } else {
        mark_ground_bits(0);
        if (reaches_shown)
            mark_reaches(1);
        if (orders_shown)
            mark_orders(1);
    }
    show_place_again();
}

void OrderMarks::mark_ground_bits(int on)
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

void OrderMarks::switch_orders()
{
    orders_shown = !orders_shown;
    if (orders_shown) {
        selection_changed();
        return;
    }
    mark_orders(0);
    if (units.count > 0) {
        destruct_elements(units.elements, units.count);
        units.count = 0;
    }
    if (reaches_shown)
        mark_reaches(1);
    if (ground_marks_shown)
        mark_ground_bits(1);
    show_place_again();
}

void OrderMarks::switch_all_orders()
{
    all_orders_shown = !all_orders_shown;
    if (orders_shown) {
        mark_orders(0);
        int count = units.count;
        for (int i = 0; i < count;) {
            if (units.elements[i].source == 1) {
                units.remove_at(i);
                count--;
            } else
                i++;
        }
        selection_changed();
        mark_all(1);
    } else {
        mark_orders(0);
        if (units.count > 0) {
            destruct_elements(units.elements, units.count);
            units.count = 0;
        }
        if (reaches_shown)
            mark_reaches(1);
        if (ground_marks_shown)
            mark_ground_bits(1);
    }
    show_place_again();
}

void OrderMarks::mark_orders_called(int on)
{
    mark_orders(on);
}

void OrderMarks::mark_one_called(OrderedUnitMarks *orders, int on)
{
    mark_one(this, orders, on);
}

void OrderMarks::show_changes(BYTE what)
{
    if (!what)
        return;
    if (has_place()) {
        show_place_again();
        return;
    }
    if ((what & 1) && (what & 2))
        mark_all(1);
    else if (what & 1) {
        if (orders_shown)
            mark_orders(1);
    } else if (what & 2)
        mark_all(1);
    if (waits())
        mark_bridge_starts(1);
    else
        follow_camera(1);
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

void OrderMarks::mark_water_base_places(const RECT *tiles, int layer, int direction, int on)
{
    Position where(0, 0, 0);
    Position tile(0, 0, 0);
    if (!g_draws_water_base_places)
        return;
    if (on) {
        if (!object || ((BuildingValues *)object->entry_values)->kind != BUILDING_WATER_BASE)
            return;
        tile.z = 0;
        for (int y = tiles->top; y <= tiles->bottom; y++) {
            tile.y = y;
            for (int x = tiles->left; x <= tiles->right; x++) {
                if (!bit_test(g_water_base_checked, bit_of(x, y, 0))) {
                    bit_set(g_water_base_checked, bit_of(x, y, 0));
                    tile.x = x;
                    int how = ((Building *)object)->check_harbour_place(&tile, direction, 0, 0,
                                                                        &where);
                    if (how) {
                        bit_set(g_water_base_possible, bit_of(x, y, 0));
                        switch (how) {
                        case 1:
                            bit_set(g_marked_tiles, bit_of(x, y, 0));
                            bit_clear(g_marked_tiles, bit_of(x, y, 1));
                            set_mark(x, y, 0, 7);
                            break;
                        case 2:
                            bit_clear(g_marked_tiles, bit_of(x, y, 0));
                            bit_set(g_marked_tiles, bit_of(x, y, 1));
                            set_mark(x, y, 0, 8);
                            break;
                        case 3:
                            bit_set(g_marked_tiles, bit_of(x, y, 0));
                            bit_set(g_marked_tiles, bit_of(x, y, 1));
                            set_mark(x, y, 0, 9);
                        }
                    } else
                        bit_clear(g_water_base_possible, bit_of(x, y, 0));
                } else if (bit_test(g_water_base_possible, bit_of(x, y, 0))) {
                    if (bit_test(g_marked_tiles, bit_of(x, y, 1))) {
                        if (bit_test(g_marked_tiles, bit_of(x, y, 0)))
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
                if (bit_test(g_water_base_checked, bit_of(x, y, 0)) &&
                    bit_test(g_water_base_possible, bit_of(x, y, 0)))
                    set_mark(x, y, 0, 0);
    }
}

void OrderMarks::follow_camera(int with_building)
{
    if (!DRAWS_WATER)
        return;
    EmptyRect shown;
    g_interface->get_shown_tiles(&shown);
    if (same(shown, shown_tiles))
        return;
    if (DRAWS_WATER)
        mark_water_base_places(&shown_tiles, marked_tile.z, building_direction, 0);
    if (reaches_shown)
        mark_reaches(1);
    if (ground_marks_shown)
        mark_ground_bits(1);
    if (orders_shown) {
        int count = units.count;
        for (int i = 0; i < count; i++)
            mark_one_called(&units.elements[i], 1);
    }
    shown_tiles = shown;
    if (DRAWS_WATER)
        mark_water_base_places(&shown_tiles, marked_tile.z, building_direction, 1);
    if (with_building) {
        if (!fits(place_layers, marked_tile.z))
            return;
        if (marked_tile.z == 0 || ((Building *)object)->building_kind == BUILDING_TUNNEL_ENTRANCE)
            mark_building(1);
    }
}

// Where a building sends its vehicles (the game asks the same whatever its
// kind)
static __forceinline void gather_point(CActive *&unit, Position *point)
{
    if (((Building *)unit)->get_makes_units())
        ((Building *)unit)->get_exit_target(point);
    else if (((Building *)unit)->building_kind == BUILDING_SUPPLY_CENTER)
        ((Building *)unit)->get_exit_target(point);
    else if (((Building *)unit)->building_kind == BUILDING_TRANSPORT_CENTER)
        ((Building *)unit)->get_exit_target(point);
    else if (((Building *)unit)->building_kind == BUILDING_TUNNEL_ENTRANCE)
        ((Building *)unit)->get_exit_target(point);
    else
        ((Building *)unit)->get_exit_target(point);
}

// Brought up to date: 3 if it's elsewhere, 2 if it's gone (a building with no
// such point), else 0
BYTE OrderMarks::refresh_gathering_point(OrderedUnitMarks *orders)
{
    if (orders->marks.count > 0) {
        Position now(0, 0, 0);
        Building *building = (Building *)orders->unit;
        Position *last = &orders->marks.elements[0].last_tile;
        if (building->get_makes_units())
            building->get_exit_target(&now);
        else if (building->building_kind == BUILDING_SUPPLY_CENTER)
            building->get_exit_target(&now);
        else if (building->building_kind == BUILDING_TRANSPORT_CENTER)
            building->get_exit_target(&now);
        else if (building->building_kind == BUILDING_TUNNEL_ENTRANCE)
            building->get_exit_target(&now);
        else if (building->building_kind == BUILDING_TELEPORT)
            building->get_exit_target(&now);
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
void OrderMarks::mark_gathering_point(CActive *unit, OrderedUnitMarks *orders)
{
    if (orders->marks.count > 0) {
        destruct_elements(orders->marks.elements, orders->marks.count);
        orders->marks.count = 0;
    }
    orders->source = 2;
    hold(orders->unit, unit);
    MADE_MARK(mark);
    mark.mark_kind = MARKS_GATHERING_POINT;
    mark.place_owner = 0;
    gather_point(unit, &mark.last_tile);
    int size = orders->marks.count;
    orders->marks.set_size(size + 1, -1, 1);
    orders->marks.elements[size].assign(&mark);
    mark.destroy();
}

// A builder's points it's done with taken from an order's mark, their marks
// too: whether there's any left. gone: bit 1 set if it changed.
int OrderMarks::drop_done_builder_points(BuilderVehicle *builder, OrderMark *mark, BYTE *gone)
{
    Position at(0, 0, 0);
    switch (mark->mark_kind) {
    case MARKS_BUILDING:
        if (builder->is_building_on_map())
            show_mark(mark, 0);
        else
            return 1;
        break;
    case MARKS_GROUND_WORK:
    case MARKS_BRIDGE:
    case MARKS_TUNNEL:
        if (builder->get_work_point(&at)) {
            int count = mark->tiles.count;
            while (count > 0) {
                Position *point = mark->tiles.elements;
                if (at.x == point->x && at.y == point->y)
                    break;
                set_mark(point->x, point->y, mark->tile_layer, 0);
                mark->tiles.remove_at(0);
                *gone |= 2;
                count--;
            }
            if (count > 0)
                return 1;
            return 0;
        }
        show_mark(mark, 0);
        break;
    }
    *gone |= 2;
    return 0;
}

// The same for a unit that lays mines
int OrderMarks::drop_done_layer_points(MineLayer *layer, OrderMark *mark, BYTE *gone)
{
    Position at(0, 0, 0);
    switch (mark->mark_kind) {
    case MARKS_MINE_TILES:
        if (layer->get_next_listed_tile(&at)) {
            int count = mark->tiles.count;
            while (count > 0) {
                Position *point = mark->tiles.elements;
                if (at.x == point->x && at.y == point->y)
                    break;
                set_mark(point->x, point->y, point->z, 0);
                mark->tiles.remove_at(0);
                *gone |= 2;
                count--;
            }
            if (count > 0)
                return 1;
            return 0;
        }
        show_mark(mark, 0);
        break;
    case MARKS_MINE_AREA: {
        int direction;
        if (layer->get_next_tile(&at, &direction)) {
            if (at.x != mark->builder_place.x || at.y != mark->builder_place.y ||
                at.z != mark->builder_place.z || direction != mark->builder_direction) {
                show_mark(mark, 0);
                mark->builder_place.copy(at);
                mark->builder_direction = direction;
                *gone |= 2;
            }
            return 1;
        }
        show_mark(mark, 0);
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
int OrderMarks::refresh_carrier_mark(Vehicle *unit, OrderMark *mark, BYTE *gone)
{
    if (mark->mark_kind == MARKS_TARGET) {
        if (!mark->place_owner)
            hold(mark->target, (MapObject *)unit->get_followed_object());
        if (is_in_level(mark->target, marked_part) &&
            (mark->place_owner || unit->get_followed_object())) {
            Position tile(&mark->target->position);
            tile.x = high_byte(tile.x);
            tile.y = high_byte(tile.y);
            tile.z >>= 13;
            Position at(Position::unset);
            at.assign_called(&tile);
            if (at.x != mark->last_tile.x || at.y != mark->last_tile.y ||
                at.z != mark->last_tile.z)
                *gone |= 3;
            return 1;
        }
        mark_target(mark->target, &mark->last_tile, mark->mark_possible, 0);
        *gone |= 2;
        return 0;
    }
    if (mark->place_owner)
        return 1;
    Position at(Position::unset);
    if (IS_A(unit, OBJECT_CARRIER)) {
        CarrierVehicle *carrier = (CarrierVehicle *)unit;
        if (mark->mark_kind == MARKS_SOURCE_TILE) {
            if (!carrier->own_has_source_building())
                goto none;
            at.clear();
            carrier->get_source_tile(&at);
        } else {
            if (!carrier->has_target_tile())
                goto none;
            at.clear();
            carrier->get_target_tile(&at);
        }
    } else if ((unit->class_bits() & 0x4c00101) == 0x4c00101) {
        HarvesterVehicle *carrier = (HarvesterVehicle *)unit;
        if (mark->mark_kind == MARKS_SOURCE_TILE) {
            if (!carrier->has_source_tile())
                goto none;
            at.clear();
            carrier->get_source_tile(&at);
        } else {
            if (!carrier->has_target_tile())
                goto none;
            at.clear();
            carrier->get_target_tile(&at);
        }
    } else if (IS_A(unit, OBJECT_TRANSPORTER)) {
        Transporter *carrier = (Transporter *)unit;
        if (mark->mark_kind == MARKS_SOURCE_TILE) {
            if (!carrier->has_source_tile())
                goto none;
            at.clear();
            carrier->get_source_tile(&at);
        } else {
            if (!carrier->has_target_tile())
                goto none;
            at.clear();
            carrier->get_target_tile(&at);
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
void OrderMarks::show_mark(OrderMark *mark, int on)
{
    switch (mark->mark_kind) {
    case MARKS_BUILDING: {
        Position tile(mark->tile_x, mark->tile_y, mark->tile_layer);
        MapObject *building = mark->building;
        const RECT *edges = &marked_part->get_level()->edges;
        mark_footprint(edges, building, &tile, mark->direction, mark->placing_answer, on);
        break;
    }
    case MARKS_BROUGHT_BUILDING: {
        Position tile(mark->tile_x, mark->tile_y, mark->tile_layer);
        set_mark(tile.x, tile.y, tile.z,
                 on ? gather_mark(mark->placing_answer) : 0);
        break;
    }
    case MARKS_WORK: {
        Position tile(mark->tile_x, mark->tile_y, mark->tile_layer);
        int shown;
        if (on) {
            if (mark->placing_answer &&
                !(g_unseen_cells[tile.z][tile.y >> 2][tile.x >> 2] &
                  marked_part->player->player_bit))
                shown = 0x14;
            else
                shown = 0x15;
        } else
            shown = 0;
        set_mark(tile.x, tile.y, tile.z, shown);
        break;
    }
    case MARKS_GROUND_WORK:
        mark_tiles_by_sight(&mark->tiles, mark->tile_layer, mark->mark_possible, mark->mark_impossible, on);
        break;
    case MARKS_BRIDGE:
        mark_bridge_tiles(&mark->tiles, mark->tile_layer, on);
        break;
    case MARKS_TUNNEL:
        mark_tiles(&mark->tiles, mark->tile_layer, on);
        break;
    case MARKS_MINE_TILES: {
        int border = marked_part->get_level()->border;
        mark_order_tiles(marked_part->get_level()->edges, border, &mark->tiles, mark->is_area,
                         mark->ground_kinds, mark->mark_possible, mark->mark_impossible, on);
        break;
    }
    case MARKS_MINE_AREA:
        if (mark->builder_direction == -1) {
            int border = marked_part->get_level()->border;
            mark_area(marked_part->get_level()->edges, border, &mark->line_start,
                      &mark->second_tile, mark->line_start.z, mark->is_area, mark->ground_kinds,
                      mark->mark_impossible, mark->mark_possible, on);
        } else {
            int border = marked_part->get_level()->border;
            resize_marked_area(marked_part->get_level()->edges, border, &mark->line_start,
                               &mark->second_tile, mark->line_start.z, &mark->builder_place,
                               mark->builder_direction,
                               mark->is_area, mark->ground_kinds, mark->mark_impossible, mark->mark_possible,
                               on);
        }
        break;
    case MARKS_GATHERING_POINT: {
        int placing = place_kind == PLACE_TILE && order_step == STEP_ONLY_PLACE;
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
    case MARKS_TARGET: {
        MapObject *target;
        if (!mark->place_owner)
            target = mark->target;
        else {
            if (!mark->command)
                return;
            target = (MapObject *)mark->command->target_object;
        }
        if (!target)
            return;
        if (on && !is_in_level(target, marked_part))
            return;
        mark_target(target, &mark->last_tile, mark->mark_possible, on);
        break;
    }
    case MARKS_SOURCE_TILE:
    case MARKS_TARGET_TILE:
        set_mark(mark->last_tile.x, mark->last_tile.y, mark->last_tile.z,
                 on ? mark->mark_possible : 0);
        break;
    }
}

// A building ordered: its tile, and what's to be said of it
void OrderMarks::set_building_mark(OrderMark *mark, const OrderedVehicle *ordered, int own)
{
    if (!ordered->command)
        return;
    mark->place_owner = 0;
    clear(mark->building, make_map_object(ordered->command->entry, marked_part, 1));
    mark->tile_x = ordered->command->parameters[0];
    mark->tile_y = ordered->command->parameters[1];
    mark->tile_layer = ordered->command->parameters[2];
    mark->direction = ordered->command->parameters[3];
    if (ordered->ordered_by) {
        if (g_unseen_cells[mark->tile_layer][mark->tile_y >> 2][mark->tile_x >> 2] &
            marked_part->player->player_bit)
            mark->placing_answer = 0;
        else
            mark->placing_answer = ((Building *)ordered->ordered_by)
                                 ->can_carry_at((Building *)mark->building, mark->tile_x,
                                                mark->tile_y, mark->tile_layer, 1, own);
        mark->mark_kind = MARKS_BROUGHT_BUILDING;
    } else if (((Building *)mark->building)->building_kind == BUILDING_LASER_WALL) {
        if (own)
            mark->placing_answer = 1;
        else {
            Position nowhere(0, 0, 0);
            mark->placing_answer = can_do_work_at(2, mark->tile_x, mark->tile_y, mark->tile_layer,
                                                  &nowhere, &marked_part->get_level()->edges, 0, 1);
        }
        mark->mark_kind = MARKS_WORK;
    } else {
        if (g_unseen_cells[mark->tile_layer][mark->tile_y >> 2][mark->tile_x >> 2] &
            marked_part->player->player_bit)
            mark->placing_answer = 0;
        else {
            Position where(mark->tile_x, mark->tile_y, mark->tile_layer);
            mark->placing_answer = ((Building *)mark->building)
                                 ->can_stand_at(&where, mark->direction, own);
        }
        mark->mark_kind = MARKS_BUILDING;
    }
}

// The constructors of its arrays
OrderMarkArray *OrderMarkArray::construct()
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

OrderMark *OrderMark::construct_called()
{
    command = 0;
    building = 0;
    construct_array(&tiles);
    line_start.clear();
    second_tile.clear();
    builder_place.clear();
    last_tile.clear();
    target = 0;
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
            elements->construct_called();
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
        (to++)->assign(from++);
}

OrderMark *OrderMark::assign(const OrderMark *from)
{
    mark_kind = from->mark_kind;
    place_owner = from->place_owner;
    hold(command, from->command);
    hold(building, from->building);
    tile_x = from->tile_x;
    tile_y = from->tile_y;
    tile_layer = from->tile_layer;
    direction = from->direction;
    placing_answer = from->placing_answer;
    mark_possible = from->mark_possible;
    mark_impossible = from->mark_impossible;
    tiles.set_size_called(from->tiles.count, -1, 1);
    copy_elements(tiles.elements, from->tiles.elements, from->tiles.count);
    is_area = from->is_area;
    ground_kinds = from->ground_kinds;
    line_start = from->line_start;
    second_tile = from->second_tile;
    builder_place = from->builder_place;
    builder_direction = from->builder_direction;
    last_tile = from->last_tile;
    hold(target, from->target);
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
    destroy_array(&marks, &OrderMarkArrayBase::vftable);
    let_go(unit);
    if (flags & 1)
        deallocate(this);
    return this;
}

OrderedUnitMarks *OrderedUnitMarks::assign(const OrderedUnitMarks *from)
{
    source = from->source;
    current_count = from->current_count;
    hold(unit, from->unit);
    last_first_order = from->last_first_order;
    last_order_count = from->last_order_count;
    last_repeats = from->last_repeats;
    array_set_size(&marks, from->marks.count);
    copy_elements(marks.elements, from->marks.elements, from->marks.count);
    return this;
}

OrderMarkArray *OrderMarkArray::deleting_destructor(unsigned flags)
{
    destroy_array(this, &OrderMarkArrayBase::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

BuildingReachArray *BuildingReachArray::deleting_destructor(unsigned flags)
{
    destroy_array(this, &BuildingReachArrayBase::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

OrderedUnitMarksArray *OrderedUnitMarksArray::deleting_destructor(unsigned flags)
{
    destroy_array(this, &OrderedUnitMarksArrayBase::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

OrderMarks *OrderMarks::deleting_destructor(unsigned flags)
{
    set_vftable(this, &Class_00736788::vftable);
    destroy_array(&units, &OrderedUnitMarksArrayBase::vftable);
    destroy_array(&reaches, &BuildingReachArrayBase::vftable);
    ::let_go(builder);
    ::let_go(object);
    destroy_array(&tiles, &PositionArrayBase::vftable);
    if (flags & 1)
        deallocate(this);
    return this;
}

// Saved, and read again. A part that can't be makes the stream's status say
// so.
#define STREAM_PART(part, slot)                                                 \
    if (!(&part)->slot(stream))                                                 \
        stream->status = STATUS_MISUSE

extern "C" Stream *__stdcall write_order_mark(Stream *stream, OrderMark *mark)
{
    write_value(stream, mark->mark_kind);
    write_value(stream, mark->place_owner);
    stream->write_object(mark->command);
    stream->write_object(mark->building);
    write_value(stream, mark->tile_x);
    write_value(stream, mark->tile_y);
    write_value(stream, mark->tile_layer);
    write_value(stream, mark->direction);
    write_value(stream, mark->placing_answer);
    write_value(stream, mark->mark_possible);
    write_value(stream, mark->mark_impossible);
    STREAM_PART(mark->tiles, write);
    write_value(stream, mark->is_area);
    write_value(stream, mark->ground_kinds);
    write_position(stream, mark->line_start);
    write_position(stream, mark->second_tile);
    write_position(stream, mark->builder_place);
    write_value(stream, mark->builder_direction);
    write_position(stream, mark->last_tile);
    stream->write_object(mark->target);
    return stream;
}

extern "C" Stream *__stdcall read_order_mark(Stream *stream, OrderMark *mark)
{
    read_value(stream, mark->mark_kind);
    read_value(stream, mark->place_owner);
    read_object(stream, mark->command);
    read_object(stream, mark->building);
    read_value(stream, mark->tile_x);
    read_value(stream, mark->tile_y);
    read_value(stream, mark->tile_layer);
    read_value(stream, mark->direction);
    read_value(stream, mark->placing_answer);
    read_value(stream, mark->mark_possible);
    read_value(stream, mark->mark_impossible);
    STREAM_PART(mark->tiles, read);
    read_value(stream, mark->is_area);
    read_value(stream, mark->ground_kinds);
    read_position(stream, mark->line_start);
    read_position(stream, mark->second_tile);
    read_position(stream, mark->builder_place);
    read_value(stream, mark->builder_direction);
    read_position(stream, mark->last_tile);
    read_object(stream, mark->target);
    return stream;
}

extern "C" Stream *__stdcall write_order_marks(Stream *stream, OrderMarks *marks)
{
    write_value(stream, marks->calls_to_refresh);
    write_value(stream, marks->place_kind);
    write_value(stream, marks->place_layers);
    write_value(stream, marks->place_shown);
    write_value(stream, marks->is_area);
    write_value(stream, marks->ground_kinds);
    write_value(stream, marks->mark_possible);
    write_value(stream, marks->mark_impossible);
    stream->write_object((CountedObject *)marks->marked_part);
    write_value(stream, marks->order_step);
    STREAM_PART(marks->tiles, write);
    write_position(stream, marks->marked_tile);
    write_position(stream, marks->other_end);
    write_value(stream, marks->tile_states);
    write_entry_id(stream, marks->building_entry);
    write_value(stream, marks->field_50);
    stream->write_object(marks->object);
    write_value(stream, marks->building_direction);
    stream->write_object(marks->builder);
    STREAM_PART(marks->shown_tiles, write);
    write_value(stream, marks->reaches_shown);
    STREAM_PART(marks->reaches, write);
    write_value(stream, marks->ground_marks_shown);
    write_value(stream, marks->orders_shown);
    write_value(stream, marks->all_orders_shown);
    STREAM_PART(marks->units, write);
    write_value(stream, marks->ordered_building_count);
    return stream;
}

extern "C" Stream *__stdcall read_order_marks(Stream *stream, OrderMarks *marks)
{
    read_value(stream, marks->calls_to_refresh);
    read_value(stream, marks->place_kind);
    read_value(stream, marks->place_layers);
    read_value(stream, marks->place_shown);
    read_value(stream, marks->is_area);
    read_value(stream, marks->ground_kinds);
    read_value(stream, marks->mark_possible);
    read_value(stream, marks->mark_impossible);
    stream->read_object((CountedObject **)&marks->marked_part);
    read_value(stream, marks->order_step);
    STREAM_PART(marks->tiles, read);
    read_position(stream, marks->marked_tile);
    read_position(stream, marks->other_end);
    read_value(stream, marks->tile_states);
    read_entry_id(stream, &marks->building_entry);
    read_value(stream, marks->field_50);
    read_object(stream, marks->object);
    read_value(stream, marks->building_direction);
    read_object(stream, marks->builder);
    STREAM_PART(marks->shown_tiles, read);
    read_value(stream, marks->reaches_shown);
    STREAM_PART(marks->reaches, read);
    read_value(stream, marks->ground_marks_shown);
    read_value(stream, marks->orders_shown);
    read_value(stream, marks->all_orders_shown);
    STREAM_PART(marks->units, read);
    read_value(stream, marks->ordered_building_count);
    return stream;
}

// A position's words, and its height without its layer

WORD Position::x_called()
{
    return x;
}

WORD Position::y_called()
{
    return y;
}

WORD Position::height_in_layer()
{
    return z & 0x1fff;
}

// Whether an object is of a part in the level
static __forceinline int is_in(MapObject *object, Level *level)
{
    return object->player_part()->get_level() == level;
}

void OrderMarks::let_go_of_level(Level *level)
{
    if (object && is_in(object, level)) {
        clear(object, 0);
        order_step = STEP_NONE;
    }
    if (builder && is_in(builder, level)) {
        clear(builder, 0);
        order_step = STEP_NONE;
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
            if (units.elements[i].marks.elements[j].command
                && units.elements[i].marks.elements[j].command->target_object
                && ((MapObject *)units.elements[i].marks.elements[j].command->target_object)->player_part()
                && is_in((MapObject *)units.elements[i].marks.elements[j].command->target_object, level)) {
                clear(units.elements[i].marks.elements[j].command, 0);
                gone = 1;
            }
            if (units.elements[i].marks.elements[j].building
                && is_in(units.elements[i].marks.elements[j].building, level)) {
                clear(units.elements[i].marks.elements[j].building, 0);
                gone = 1;
            }
            if (units.elements[i].marks.elements[j].target
                && units.elements[i].marks.elements[j].target->player_part()
                && is_in(units.elements[i].marks.elements[j].target, level)) {
                clear(units.elements[i].marks.elements[j].target, 0);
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

// The mark of a building's tiles, by how it can stand there
static __forceinline int footprint_mark(int how)
{
    if (how == 0)
        return 6;
    if (how == 1)
        return 7;
    if (how == 2)
        return 8;
    return how == 3 ? 9 : 6;
}

// A tile further from a building's front
static __forceinline void step_ahead(int direction, int &x, int &y)
{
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

// The tile before the middle of a footprint's front, in it, and the mark of an
// arrow that way
static __forceinline void find_front(int cells, int direction, int left, int right, int top, int bottom,
                                     int &mark, int &x, int &y)
{
    int row, column;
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
}

void OrderMarks::mark_footprint(const RECT *edges, MapObject *building,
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
        mark = footprint_mark(how);
    } else
        mark = 0;
    int row, column;
    for (row = top; row < bottom; row++)
        for (column = left; column < right; column++)
            if (cells & 1 << (15 - row * 4 - column))
                set_mark(tile->x - corner_x + column, tile->y - corner_y + row,
                         tile->z, mark);
    // The two tiles Building::door_points gives
    int first_x, first_y, second_x, second_y;
    ((Building *)building)->door_points(tile->x, tile->y, direction << 6,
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
    find_front(cells, direction, left, right, top, bottom, mark, x, y);
    x += tile->x - corner_x;
    y += tile->y - corner_y;
    if (first_x != -1 && x == first_x && y == first_y
        || second_x != -1 && x == second_x && y == second_y) {
        step_ahead(direction, x, y);
    }
    if (x >= edges->left && x < edges->right && y >= edges->top && y < edges->bottom)
        set_mark(x, y, tile->z, on ? mark : 0);
}

void OrderMarks::resize_marked_area(RECT edges, int border, const Position *from,
                                    const Position *to, int layer, const Position *tile,
                                    int side, int is_area, int kinds, int other, int mark, int on)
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
    mark_area(edges, border, tile, &end, layer, is_area, kinds, other, mark, on);
    if (first.x <= last.x && first.y <= last.y)
        mark_area(edges, border, &first, &last, layer, is_area, kinds, other, mark, on);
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

int OrderMarks::give_place(int x, int y, int layer)
{
    switch (order_step) {
    case STEP_ONLY_PLACE:
        switch (place_kind) {
        case PLACE_TILE:
            if (place_shown) {
                set_mark(marked_tile.x, marked_tile.y, marked_tile.z, 0);
                mark_all(1);
            }
            break;
        case PLACE_BUILDING:
        case PLACE_CARRIED_BUILDING:
            if (DRAWS_WATER)
                mark_water_base_places(&shown_tiles, marked_tile.z, building_direction, 0);
            if (!tile_states)
                return 0;
            if (place_kind == PLACE_BUILDING) {
                mark_building(0);
                mark_all(1);
            } else {
                mark_tile(&marked_tile, tile_states, 0);
                show();
            }
            clear(object, g_null_object_marks);
            clear(builder, g_null_object_marks);
            break;
        default:
            return 1;
        }
        order_step = STEP_NONE;
        return 1;
    case STEP_FIRST_END:
        put_tile(marked_tile, x, y, layer);
        order_step = STEP_OTHER_END;
        return 0;
    case STEP_OTHER_END:
        switch (place_kind) {
        case PLACE_NARROW_LINE:
        case PLACE_WIDE_LINE:
            mark_tiles_by_sight(&tiles, marked_tile.z, mark_possible, mark_impossible, 0);
            mark_all(1);
            break;
        case PLACE_RECTANGLE:
            mark_between(0);
            show();
            break;
        }
        order_step = STEP_NONE;
        return 1;
    case STEP_WIDE_BRIDGE_START:
        mark_bridge_starts(0);
        put_tile(marked_tile, x, y, layer);
        order_step = STEP_WIDE_BRIDGE_END;
        return 0;
    case STEP_WIDE_BRIDGE_END:
        mark_bridge_tiles(&tiles, marked_tile.z, 0);
        show();
        order_step = STEP_NONE;
        return 1;
    case STEP_NARROW_BRIDGE_START:
        mark_bridge_starts(0);
        put_tile(marked_tile, x, y, layer);
        order_step = STEP_NARROW_BRIDGE_END;
        return 0;
    case STEP_NARROW_BRIDGE_END:
        mark_bridge_tiles(&tiles, marked_tile.z, 0);
        show();
        order_step = STEP_NONE;
        return 1;
    case STEP_WIDE_TUNNEL_START:
        put_tile(marked_tile, x, y, layer);
        order_step = STEP_WIDE_TUNNEL_END;
        return 0;
    case STEP_WIDE_TUNNEL_END:
        mark_tiles(&tiles, marked_tile.z, 0);
        show();
        order_step = STEP_NONE;
        return 1;
    case STEP_NARROW_TUNNEL_START:
        put_tile(marked_tile, x, y, layer);
        order_step = STEP_NARROW_TUNNEL_END;
        return 0;
    case STEP_NARROW_TUNNEL_END:
        mark_tiles(&tiles, marked_tile.z, 0);
        show();
        order_step = STEP_NONE;
        return 1;
    }
    return 1;
}

extern "C" int is_paused();             // whether the game is paused

// Whether the part shown hasn't seen a tile (it's its player's bit, set)
#define UNSEEN(x, y, layer)                                                                 \
    (g_unseen_cells[layer][(y) >> 2][(x) >> 2] & marked_part->player->player_bit)
#define UNSEEN_TILE(tile) UNSEEN((tile).x, (tile).y, (tile).z)

// While the game is paused what the camera shows may have changed: the
// places a bridge can begin at marked again
#define SHOW_AGAIN                                                                          \
    if (is_paused()) {                                                                      \
        EmptyRect shown;                                                                    \
        g_interface->get_shown_tiles(&shown);                                               \
        if (!same(shown, shown_tiles)) {                                                    \
            mark_bridge_starts(0);                                                          \
            show();                                                                         \
            shown_tiles = shown;                                                            \
            mark_bridge_starts(1);                                                          \
        }                                                                                   \
    }

int OrderMarks::place_over_tile(int x, int y, int layer, int keys, int always, int player)
{
    if (!always) {
        switch (order_step) {
        case STEP_NONE:
        case STEP_ONLY_PLACE:
        case STEP_FIRST_END:
            if (is_tile(marked_tile, x, y, layer))
                return tile_states;
            break;
        case STEP_OTHER_END:
            if (is_tile(other_end, x, y, layer))
                return tile_states;
            break;
        case STEP_WIDE_BRIDGE_START:
        case STEP_NARROW_BRIDGE_START:
        case STEP_WIDE_TUNNEL_START:
        case STEP_NARROW_TUNNEL_START:
            if (is_tile(marked_tile, x, y, layer))
                return tile_states;
            break;
        case STEP_WIDE_BRIDGE_END:
        case STEP_NARROW_BRIDGE_END:
        case STEP_WIDE_TUNNEL_END:
        case STEP_NARROW_TUNNEL_END:
            if (is_tile(other_end, x, y, layer))
                return tile_states;
            break;
        default:
            return 1;
        }
    }
    switch (place_kind) {
    case PLACE_TILE:
        if (place_shown) {
            set_mark(marked_tile.x, marked_tile.y, marked_tile.z, 0);
            show();
        }
        put_tile(marked_tile, x, y, layer);
        if (place_shown)
            set_mark(marked_tile.x, marked_tile.y, marked_tile.z, place_shown);
        if (UNSEEN_TILE(marked_tile))
            tile_states = 0;
        else
            tile_states = 1;
        return tile_states;
    case PLACE_NARROW_LINE:
    case PLACE_WIDE_LINE:
        if (order_step == STEP_FIRST_END) {
            put_tile(marked_tile, x, y, layer);
            if (!UNSEEN_TILE(marked_tile) && fits(place_layers, layer)
                && (!(ground_kinds & 0x20)
                    || marked_part->is_near_starting_place(marked_tile.x, marked_tile.y, marked_tile.z)))
                tile_states = 1;
            else
                tile_states = 0;
            return tile_states;
        }
        mark_tiles_by_sight(&tiles, marked_tile.z, mark_possible, mark_impossible, 0);
        show();
        put_tile(other_end, x, y, layer);
        line_tiles(by_value(marked_tile), by_value(other_end),
                   place_kind == PLACE_NARROW_LINE ? 1 : 2, &tiles);
        {
            int border = marked_part->get_level()->border;
            const RECT *edges = &marked_part->get_level()->edges;
            keep_possible_tiles(*edges, border, &tiles, marked_tile.z, is_area, ground_kinds);
        }
        if (!fits(place_layers, layer)) {
            tile_states = 0;
            return tile_states;
        }
        mark_tiles_by_sight(&tiles, marked_tile.z, mark_possible, mark_impossible, 1);
        if (UNSEEN_TILE(other_end))
            tile_states = 0;
        else
            tile_states = 1;
        return tile_states;
    case PLACE_WIDE_BRIDGE:
        if (order_step == STEP_WIDE_BRIDGE_START) {
            SHOW_AGAIN
            put_tile(marked_tile, x, y, layer);
            if (UNSEEN_TILE(marked_tile))
                tile_states = 0;
            else
                tile_states = can_begin_wide_bridge(marked_tile.x, marked_tile.y, marked_tile.z);
            return tile_states;
        } else {
            mark_bridge_tiles(&tiles, marked_tile.z, 0);
            mark_all(1);
            put_tile(other_end, x, y, layer);
            int height;
            tile_states = plan_bridge(by_value(marked_tile), by_value(other_end), &tiles, &height);
            if (UNSEEN_TILE(other_end))
                tile_states = 0;
            if (!fits(place_layers, layer))
                return 0;
            mark_bridge_tiles(&tiles, marked_tile.z, 1);
            return tile_states;
        }
    case PLACE_NARROW_BRIDGE:
        if (order_step == STEP_NARROW_BRIDGE_START) {
            SHOW_AGAIN
            put_tile(marked_tile, x, y, layer);
            if (UNSEEN_TILE(marked_tile))
                tile_states = 0;
            else
                tile_states = can_begin_narrow_bridge(marked_tile.x, marked_tile.y, marked_tile.z);
            return tile_states;
        } else {
            mark_bridge_tiles(&tiles, marked_tile.z, 0);
            mark_all(1);
            put_tile(other_end, x, y, layer);
            int height;
            tile_states = plan_narrow_bridge(by_value(marked_tile), by_value(other_end), &tiles, &height);
            if (UNSEEN_TILE(other_end))
                tile_states = 0;
            if (!fits(place_layers, layer))
                return 0;
            mark_bridge_tiles(&tiles, marked_tile.z, 1);
            return tile_states;
        }
    case PLACE_WIDE_TUNNEL:
        if (order_step == STEP_WIDE_TUNNEL_START) {
            put_tile(marked_tile, x, y, layer);
            tile_states = can_be_tunnel(marked_tile.x, marked_tile.y, marked_tile.z);
            if (tile_states && UNSEEN(marked_tile.x, marked_tile.y, marked_tile.z)
                && UNSEEN(marked_tile.x - 1, marked_tile.y, marked_tile.z)
                && UNSEEN(marked_tile.x + 1, marked_tile.y, marked_tile.z)
                && UNSEEN(marked_tile.x, marked_tile.y + 1, marked_tile.z))
                tile_states = 0;
            return tile_states;
        }
        mark_tiles(&tiles, marked_tile.z, 0);
        mark_all(1);
        put_tile(other_end, x, y, layer);
        tile_states = plan_tunnel(by_value(marked_tile), by_value(other_end), &tiles);
        if (!fits(place_layers, layer))
            return 0;
        mark_tiles(&tiles, marked_tile.z, 1);
        return tile_states;
    case PLACE_NARROW_TUNNEL:
        if (order_step == STEP_NARROW_TUNNEL_START) {
            put_tile(marked_tile, x, y, layer);
            tile_states = can_be_tunnel(marked_tile.x, marked_tile.y, marked_tile.z);
            if (tile_states && UNSEEN(marked_tile.x, marked_tile.y, marked_tile.z)
                && UNSEEN(marked_tile.x - 1, marked_tile.y, marked_tile.z)
                && UNSEEN(marked_tile.x + 1, marked_tile.y, marked_tile.z)
                && UNSEEN(marked_tile.x, marked_tile.y + 1, marked_tile.z))
                tile_states = 0;
            return tile_states;
        }
        mark_tiles(&tiles, marked_tile.z, 0);
        mark_all(1);
        put_tile(other_end, x, y, layer);
        tile_states = plan_narrow_tunnel(by_value(marked_tile), by_value(other_end), &tiles);
        if (!fits(place_layers, layer))
            return 0;
        mark_tiles(&tiles, marked_tile.z, 1);
        return tile_states;
    case PLACE_RECTANGLE:
        if (order_step == STEP_FIRST_END) {
            put_tile(marked_tile, x, y, layer);
            if (!UNSEEN_TILE(marked_tile) && fits(place_layers, layer))
                tile_states = 1;
            else
                tile_states = 0;
            return tile_states;
        }
        mark_between(0);
        show();
        put_tile(other_end, x, y, layer);
        if (!fits(place_layers, layer)) {
            tile_states = 0;
            return tile_states;
        }
        mark_between(1);
        if (UNSEEN_TILE(other_end))
            tile_states = 0;
        else
            tile_states = 1;
        return tile_states;
    case PLACE_BUILDING:
        if (!object)
            return 0;
        mark_building(0);
        show();
        if (DRAWS_WATER)
            mark_water_base_places(&shown_tiles, marked_tile.z, building_direction, 1);
        put_tile(marked_tile, x, y, layer);
        if (UNSEEN_TILE(marked_tile))
            tile_states = 0;
        else {
            // Asked for a player who isn't the one shown: its for the time
            PlayerPart *part = 0;
            if (player != -1 && g_players[player] && g_players[player]->part_in(0)) {
                part = object->player_part();
                object->set_player_part(g_players[player]->part_in(0));
            }
            int kind = ((BuildingValues *)object->entry_values)->kind;
            if (kind == BUILDING_GENERATOR || kind == BUILDING_SOLAR_BATTERY || kind == BUILDING_SILO
                || kind == BUILDING_PLASMA_CANNON)
                tile_states = ((Building *)object)->check_place_beside_carrier(&marked_tile);
            else if (player == -1 && marked_part->player->race != RACE_LC) {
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
                    tile_states = ((Building *)object)
                                   ->check_place(&marked_tile, building_direction, 0, 1, &from);
                    release(builder);
                } else
                    tile_states = ((Building *)object)->can_stand_at(&marked_tile, building_direction, 0);
            } else
                tile_states = ((Building *)object)->can_stand_at(&marked_tile, building_direction, 0);
            if (part)
                object->set_player_part(part);
        }
        if (is_paused())
            follow_camera(0);
        if (!fits(place_layers, layer))
            return 0;
        if (layer == 1 && ((Building *)object)->building_kind != BUILDING_TUNNEL_ENTRANCE)
            return 0;
        mark_building(1);
        return tile_states != 0;
    case PLACE_CARRIED_BUILDING:
        if (!builder || !object)
            return 0;
        mark_tile(&marked_tile, tile_states, 0);
        mark_all(1);
        put_tile(marked_tile, x, y, layer);
        if (UNSEEN_TILE(marked_tile))
            tile_states = 0;
        else
            tile_states = ((Building *)builder)
                           ->can_carry_at((Building *)object, marked_tile.x,
                                          marked_tile.y, marked_tile.z, 0, 0);
        if (!fits(place_layers, layer))
            return 0;
        mark_tile(&marked_tile, tile_states, 1);
        return tile_states != 0;
    }
    return 0;
}

// --- how far the buildings reach, found -------------------------------------

static __forceinline void put_reach(BuildingReach &to, MapObject *building)
{
    const BuildingValues *values = (const BuildingValues *)building->entry_values;
    Position at(&building->position);
    to.tile.x = at.x >> 8;
    to.tile.y = at.y >> 8;
    to.tile.z = 0;
    to.first_reach = values->supply_reach;
    to.second_reach = values->source_reach;
}

// Its fields alone: what lies between them stays as it was
static __forceinline void copy_reach(BuildingReach &to, const BuildingReach &from)
{
    to.tile.copy(from.tile);
    to.first_reach = from.first_reach;
    to.second_reach = from.second_reach;
}

static __forceinline void construct_elements(BuildingReach *elements, int count)
{
    memset((void *)elements, 0, count * sizeof *elements);
    for (; count; count--, elements++)
        new (&elements->tile) Position;
}

void OrderMarks::find_reaches()
{
    BuildingReach reach;
    if (reaches.count > 0)
        reaches.count = 0;
    if (marked_part->player->race == RACE_LC)
        return;
    ObjectArray **sources = marked_part->get_sources();
    int i = -1;
    while (List<ByDeleting>::next_live(*sources, i)) {
        Building *source = (Building *)(*sources)->elements[i];
        put_reach(reach, source);
        int index = reaches.count;
        reaches.set_size(index + 1, -1, 1);
        copy_reach(reaches.elements[index], reach);
        ObjectArray **supplied = &((Building *)(*sources)->elements[i])->supplied;
        int j = -1;
        while (List<ByDestructor>::next_live(*supplied, j)) {
            put_reach(reach, (MapObject *)(*supplied)->elements[j]);
            index = reaches.count;
            array_set_size(&reaches, index + 1);
            copy_reach(reaches.elements[index], reach);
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

static __forceinline void remove_all(OrderedVehicleArray *ordered)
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
    marks->set_size(index + 1, -1, 1);
    marks->elements[index].assign(mark);
}

static __forceinline void add(OrderedUnitMarksArray *orders, const OrderedUnitMarks *one)
{
    int index = orders->count;
    orders->set_size(index + 1, -1, 1);
    orders->elements[index].assign(one);
}

static __forceinline void put_first(OrderedUnitMarksArray *orders, const OrderedUnitMarks *one)
{
    int size = orders->count;
    if (size <= 0)
        orders->set_size(1, -1, 1);
    else {
        orders->set_size(size + 1, -1, 1);
        destruct_elements(&orders->elements[size], 1);
        move_bytes(&orders->elements[1], orders->elements, size * sizeof *orders->elements);
        construct_elements(orders->elements, 1);
    }
    orders->elements[0].assign(one);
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

void OrderMarks::selection_changed()
{
    BYTE changed = 0;
    if (!orders_shown)
        return;
    if (marked_part->player->race == RACE_LC
        && (units.count == 0 || units.elements[0].source != 0)) {
        MADE_ORDERS(made);
        put_first(&units, &made);
        destroy(made);
        mark_ordered_buildings(&units.elements[0]);
        changed = 1;
    }
    int count = units.count;
    for (int n = 0; n < count;) {
        OrderedUnitMarks *orders = &units.elements[n];
        if ((orders->source == 1 || orders->source == 2)
            && !(orders->unit && orders->unit->is_selected()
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
        if (!(is_of_kind(object, OBJECT_BUILDER) || is_of_kind(object, OBJECT_MINELAYER)
              || all_orders_shown && (is_of_kind(object, OBJECT_VEHICLE) || is_of_kind(object, OBJECT_UNIT_LIST))
              || is_of_kind(object, OBJECT_BUILDING)
                 && (((Building *)object)->get_makes_units()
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
            if (is_of_kind(object, OBJECT_BUILDING)) {
                MADE_ORDERS(made);
                add(&units, &made);
                destroy(made);
                mark_gathering_point(object, &units.elements[units.count - 1]);
            } else {
                MADE_ORDERS(made);
                add(&units, &made);
                destroy(made);
                mark_unit_orders(object, &units.elements[units.count - 1]);
            }
            changed |= 1;
        }
    }
    show_changes(changed);
}

// The player's buildings ordered, those on their way after them
extern "C" OrderedVehicleArray g_ordered_buildings;
extern "C" BYTE g_ordered_buildings_made;  // bit 0 once it's made

extern "C" void __cdecl destruct_ordered_buildings()
{
    set_vftable(&g_ordered_buildings, &OrderedVehicleArrayBase::vftable);
    if (g_ordered_buildings.elements) {
        OrderedVehicle *gone = g_ordered_buildings.elements;
        for (int count = g_ordered_buildings.count; count; count--, gone++)
            gone->deleting_destructor(0);
        deallocate(g_ordered_buildings.elements);
        g_ordered_buildings.elements = 0;
    }
    set_vftable(&g_ordered_buildings, &ArrayRoot::vftable);
}

static __forceinline void copy_ordered(OrderedVehicle *to, const OrderedVehicle *from, int count)
{
    while (count--)
        (to++)->assign(from++);
}

void OrderMarks::mark_ordered_buildings(OrderedUnitMarks *orders)
{
    orders->source = 0;
    orders->last_first_order = -1;
    orders->last_order_count = -1;
    orders->last_repeats = 0;
    clear(orders->unit, g_null_object_marks);
    remove_all(&orders->marks);
    if (!(g_ordered_buildings_made & 1)) {
        g_ordered_buildings_made |= 1;
        construct_array(&g_ordered_buildings);
        atexit(destruct_ordered_buildings);
    }
    remove_all(&g_ordered_buildings);
    const OrderedVehicleArray *from = &marked_part->player->ordered_vehicles;
    g_ordered_buildings.set_size(from->count, -1, 1);
    copy_ordered(g_ordered_buildings.elements, from->elements, from->count);
    from = &marked_part->player->orders_on_their_way;
    int waiting = g_ordered_buildings.count;
    g_ordered_buildings.set_size(waiting + from->count, -1, 1);
    copy_ordered(&g_ordered_buildings.elements[waiting], from->elements, from->count);
    ordered_building_count = g_ordered_buildings.count;
    int count = g_ordered_buildings.count;
    for (int i = 0; i < count; i++) {
        const OrderedVehicle *ordered = &g_ordered_buildings.elements[i];
        if (ordered->command && ordered->paying_part == marked_part) {
            MADE_MARK(mark);
            set_building_mark(&mark, ordered, waiting <= i);
            add(&orders->marks, &mark);
            mark.destroy();
        }
    }
    remove_all(&g_ordered_buildings);
}

void OrderMarks::mark_unit_orders(CActive *unit, OrderedUnitMarks *orders)
{
    remove_all(&orders->marks);
    orders->source = 1;
    hold(orders->unit, unit);
    UnitCommand *command = 0;
    if (!unit)
        return;
    if (is_of_kind(unit, OBJECT_VEHICLE))
        command = (UnitCommand *)((ScriptedUnit *)unit)->command_in_hand.object;
    else if (is_of_kind(unit, OBJECT_UNIT_LIST))
        command = ((UnitList *)unit)->list_command;
    if (command) {
        MADE_MARK(mark);
        if (mark_command(unit, command, 1, &mark))
            add(&orders->marks, &mark);
        mark.destroy();
    }
    int repeats = unit->command_flags & 1;
    int count = unit->commands.count;
    int i = unit->command_index;
    orders->last_first_order = i;
    orders->last_order_count = count;
    orders->last_repeats = repeats;
    if (i < 0) {
        if (repeats || i == -2)
            i = 0;
    } else if (command)
        i++;
    if (i >= 0)
        for (; i < count; i++) {
            MADE_MARK(mark);
            if (mark_command(unit, (UnitCommand *)unit->commands.elements[i], 0, &mark))
                add(&orders->marks, &mark);
            mark.destroy();
        }
    if (all_orders_shown)
        mark_own_work(unit, orders);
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
        move_bytes(&marks->elements[1], marks->elements, size * sizeof *marks->elements);
        construct_elements(marks->elements, 1);
    }
    marks->elements[0].assign(mark);
}

// The function's own list of what's ordered
extern "C" OrderedVehicleArray g_own_ordered_vehicles;
extern "C" BYTE g_own_ordered_vehicles_made;  // bit 0 once it's made

extern "C" void __cdecl destruct_own_ordered_vehicles()
{
    set_vftable(&g_own_ordered_vehicles, &OrderedVehicleArrayBase::vftable);
    if (g_own_ordered_vehicles.elements) {
        OrderedVehicle *gone = g_own_ordered_vehicles.elements;
        for (int count = g_own_ordered_vehicles.count; count; count--, gone++)
            gone->deleting_destructor(0);
        deallocate(g_own_ordered_vehicles.elements);
        g_own_ordered_vehicles.elements = 0;
    }
    set_vftable(&g_own_ordered_vehicles, &ArrayRoot::vftable);
}

// Whether a mark is of what a command orders: the building, its tile and its
// direction
static __forceinline int is_ordered(const OrderMark *mark, const UnitCommand *command)
{
    return command->entry == (int)mark->building->entry_id
        && command->parameters[0] == mark->tile_x && command->parameters[1] == mark->tile_y
        && command->parameters[2] == mark->tile_layer && command->parameters[3] == mark->direction;
}

BYTE OrderMarks::refresh_ordered_buildings(OrderedUnitMarks *orders)
{
    if (!(g_own_ordered_vehicles_made & 1)) {
        g_own_ordered_vehicles_made |= 1;
        construct_array(&g_own_ordered_vehicles);
        atexit(destruct_own_ordered_vehicles);
    }
    remove_all(&g_own_ordered_vehicles);
    BYTE changed = 0;
    const OrderedVehicleArray *from = &marked_part->player->ordered_vehicles;
    g_own_ordered_vehicles.set_size(from->count, -1, 1);
    copy_ordered(g_own_ordered_vehicles.elements, from->elements, from->count);
    int waiting = g_own_ordered_vehicles.count;
    from = &marked_part->player->orders_on_their_way;
    g_own_ordered_vehicles.set_size(waiting + from->count, -1, 1);
    copy_ordered(&g_own_ordered_vehicles.elements[waiting], from->elements, from->count);
    int count = g_own_ordered_vehicles.count;
    if (count == ordered_building_count) {
        remove_all(&g_own_ordered_vehicles);
        return 0;
    }
    ordered_building_count = count;
    int marks = orders->marks.count;
    for (int n = 0; n < marks;) {
        OrderMark *mark = &orders->marks.elements[n];
        int i;
        for (i = 0; i < count; i++) {
            const OrderedVehicle *ordered = &g_own_ordered_vehicles.elements[i];
            if (ordered->command && ordered->paying_part == marked_part
                && is_ordered(mark, ordered->command))
                break;
        }
        if (i == count) {
            changed |= 2;
            show_mark(mark, 0);
            orders->marks.remove_at(n);
            marks--;
        } else
            n++;
    }
    for (int i = 0; i < count; i++) {
        const OrderedVehicle *ordered = &g_own_ordered_vehicles.elements[i];
        const UnitCommand *command = ordered->command;
        if (!command || ordered->paying_part != marked_part)
            continue;
        int k;
        int known = orders->marks.count;
        for (k = 0; k < known; k++)
            if (is_ordered(&orders->marks.elements[k], command))
                break;
        if (k == known) {
            MADE_MARK(mark);
            set_building_mark(&mark, ordered, waiting <= i);
            add(&orders->marks, &mark);
            changed |= 1;
            mark.destroy();
        }
    }
    remove_all(&g_own_ordered_vehicles);
    return changed;
}

BYTE OrderMarks::refresh_unit_orders(OrderedUnitMarks *orders)
{
    CActive *unit = orders->unit;
    BYTE changed = 0;
    if (!unit)
        return 2;
    UnitCommand *command = 0;
    if (is_of_kind(unit, OBJECT_VEHICLE))
        command = (UnitCommand *)((ScriptedUnit *)unit)->command_in_hand.object;
    else if (is_of_kind(unit, OBJECT_UNIT_LIST))
        command = ((UnitList *)unit)->list_command;
    int count = unit->commands.count;
    int first = unit->command_index;
    int repeats = unit->command_flags & 1;
    int kept = 0;
    int is_new;
    if (orders->marks.count > 0 && orders->marks.elements[0].place_owner == 1) {
        OrderMark *mark = &orders->marks.elements[0];
        if (mark->command == command) {
            int kind = mark->mark_kind;
            int left = 0;
            kept = 1;
            is_new = 0;
            if (kind >= MARKS_BUILDING && kind <= MARKS_TUNNEL) {
                if (is_of_kind(unit, OBJECT_BUILDER))
                    left = drop_done_builder_points((BuilderVehicle *)unit, &orders->marks.elements[0],
                                                    &changed);
            } else if (kind >= MARKS_MINE_TILES && kind <= MARKS_MINE_AREA) {
                if (is_of_kind(unit, OBJECT_MINELAYER))
                    left = drop_done_layer_points((MineLayer *)unit, &orders->marks.elements[0],
                                                  &changed);
            } else
                left = refresh_carrier_mark((Vehicle *)unit, mark, &changed);
            if (!left)
                orders->marks.remove_at(0);
        } else {
            show_mark(mark, 0);
            orders->marks.remove_at(0);
            changed |= 2;
            is_new = command != 0;
        }
    } else
        is_new = command != 0;
    if (all_orders_shown) {
        int marks = orders->marks.count;
        for (int i = kept != 0; i < marks;) {
            OrderMark *mark = &orders->marks.elements[i];
            if (mark->mark_kind >= MARKS_TARGET && !refresh_carrier_mark((Vehicle *)unit, mark, &changed)) {
                mark = &orders->marks.elements[i];
                if (!mark->place_owner) {
                    if (mark->mark_kind == MARKS_TARGET)
                        orders->current_count &= ~1;
                    else if (mark->mark_kind == MARKS_SOURCE_TILE)
                        orders->current_count &= ~2;
                    else
                        orders->current_count &= ~4;
                }
                orders->marks.remove_at(i);
                marks--;
            } else
                i++;
        }
        refresh_own_work(orders, &changed);
    }
    if (orders->last_first_order != first || orders->last_order_count != count || orders->last_repeats
        != repeats) {
        orders->last_first_order = first;
        orders->last_order_count = count;
        orders->last_repeats = repeats;
        if (first < 0) {
            if (repeats || first == -2)
                first = 0;
        } else if (command)
            first++;
        if (first < 0) {
            int marks = orders->marks.count;
            for (int i = 0; i < marks;) {
                OrderMark *mark = &orders->marks.elements[i];
                if (mark->place_owner == 2) {
                    show_mark(mark, 0);
                    orders->marks.remove_at(i);
                    changed |= 2;
                    marks--;
                } else
                    i++;
            }
        } else {
            int i = 0;
            int marks = orders->marks.count;
            if (marks > 0 && orders->marks.elements[0].place_owner == 1)
                i = 1;
            while (i < marks) {
                int k;
                for (k = first; k < count; k++)
                    if (orders->marks.elements[i].command == unit->commands.elements[k])
                        break;
                if (k == count && orders->marks.elements[i].place_owner) {
                    show_mark(&orders->marks.elements[i], 0);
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
                    if (orders->marks.elements[k].command == unit->commands.elements[i])
                        break;
                if (k == marks) {
                    MADE_MARK(mark);
                    if (mark_command(unit, (UnitCommand *)unit->commands.elements[i], 0,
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
            if (orders->marks.elements[i].command == command)
                break;
        if (i < marks) {
            OrderMark *mark = &orders->marks.elements[i];
            int kind = mark->mark_kind;
            mark->place_owner = 1;
            if (kind >= MARKS_MINE_TILES && kind <= MARKS_MINE_AREA && orders->unit
                && is_of_kind(orders->unit, OBJECT_MINELAYER))
                ((MineLayer *)orders->unit)->get_next_tile(&mark->builder_place,
                                                           &mark->builder_direction);
            for (; i > 0; i--) {
                show_mark(&orders->marks.elements[0], 0);
                orders->marks.remove_at(0);
                changed |= 2;
            }
        } else {
            MADE_MARK(mark);
            if (mark_command(unit, command, 1, &mark)) {
                put_first(&orders->marks, &mark);
                changed |= 1;
            }
            mark.destroy();
        }
    }
    return changed;
}

BYTE OrderMarks::refresh_orders()
{
    BYTE changed = 0;
    if (orders_shown && marked_part->player->race == RACE_LC
        && (units.count == 0 || units.elements[0].source != 0)) {
        MADE_ORDERS(made);
        put_first(&units, &made);
        destroy(made);
        mark_ordered_buildings(&units.elements[0]);
        changed = 1;
    }
    int count = units.count;
    for (int i = 0; i < count; i++) {
        BYTE done = 0;
        OrderedUnitMarks *orders = &units.elements[i];
        switch (orders->source) {
        case 0:
            done = refresh_ordered_buildings(orders);
            break;
        case 1:
            done = refresh_unit_orders(orders);
            break;
        case 2:
            done = refresh_gathering_point(orders);
            break;
        }
        changed |= done;
    }
    return changed;
}

// What a unit that carries has of its own, marked where it isn't yet
// (place_owner's bits: 1 its target, 2 where it takes from, 4 where it brings to)
#define CARRIER_MARK(KIND, SHOWN, BIT, WHERE)                                               \
    {                                                                                       \
        MADE_MARK(mark);                                                                    \
        mark.place_owner = 0;                                                               \
        mark.mark_kind = KIND;                                                              \
        mark.mark_possible = SHOWN;                                                         \
        WHERE;                                                                              \
        add(&orders->marks, &mark);                                                         \
        orders->current_count |= BIT;                                                       \
        *found |= 1;                                                                        \
        mark.destroy();                                                                     \
    }

void OrderMarks::refresh_own_work(OrderedUnitMarks *orders, BYTE *found)
{
    CActive *unit = orders->unit;
    if (!unit)
        return;
    if (is_of_kind(unit, OBJECT_CARRIER)) {
        CarrierVehicle *carrier = (CarrierVehicle *)unit;
        if (carrier->own_has_source_building() && !(orders->current_count & 2))
            CARRIER_MARK(MARKS_SOURCE_TILE, 10, 2, carrier->get_source_tile(&mark.last_tile))
        if (carrier->has_target_tile() && !(orders->current_count & 4))
            CARRIER_MARK(MARKS_TARGET_TILE, 10, 4, carrier->get_target_tile(&mark.last_tile))
    } else if (is_of_kind(unit, 0x4c00101)) {
        HarvesterVehicle *carrier = (HarvesterVehicle *)unit;
        if (carrier->has_source_tile() && !(orders->current_count & 2)) {
            MADE_MARK(mark);
            carrier->get_source_tile(&mark.last_tile);
            if (g_resources[mark.last_tile.y][mark.last_tile.x]) {
                mark.place_owner = 0;
                mark.mark_kind = MARKS_SOURCE_TILE;
                mark.mark_possible = 0x1f;
                add(&orders->marks, &mark);
                orders->current_count |= 2;
                *found |= 1;
            }
            mark.destroy();
        }
        if (carrier->has_target_tile() && !(orders->current_count & 4))
            CARRIER_MARK(MARKS_TARGET_TILE, 10, 4, carrier->get_target_tile(&mark.last_tile))
    } else if (is_of_kind(unit, OBJECT_TRANSPORTER)) {
        Transporter *carrier = (Transporter *)unit;
        if (carrier->has_source_tile() && !(orders->current_count & 2))
            CARRIER_MARK(MARKS_SOURCE_TILE, 0x1f, 2, carrier->get_source_tile(&mark.last_tile))
        if (carrier->has_target_tile() && !(orders->current_count & 4))
            CARRIER_MARK(MARKS_TARGET_TILE, 10, 4, carrier->get_target_tile(&mark.last_tile))
        MapObject *target = (MapObject *)carrier->get_followed_object();
        if (target && !(orders->current_count & 1))
            CARRIER_MARK(MARKS_TARGET, 0x1f, 1, hold(mark.target, target))
    } else if (is_of_kind(unit, OBJECT_VEHICLE)) {
        MapObject *target = (MapObject *)((Vehicle *)unit)->get_followed_object();
        if (target && !(orders->current_count & 1))
            CARRIER_MARK(MARKS_TARGET, 0x1e, 1, hold(mark.target, target);
                         if (is_of_kind(unit, OBJECT_SUPPLY_VEHICLE) || is_of_kind(unit, OBJECT_REPAIR_VEHICLE))
                             mark.mark_possible = 0x1f)
    }
}

// --- what a unit's orders mark ------------------------------------------------------------

extern "C" CommandType *__stdcall command_type_of(int type);    // a command's type, or 0

// A command's marks begun: carried out now or waiting
static __forceinline void begin(OrderMark *mark, int what, UnitCommand *command, int now)
{
    mark->mark_kind = what;
    mark->place_owner = now ? 1 : 2;
    hold(mark->command, command);
}

// One that asks for a tile, or a building, of a unit that carries
#define MARK_POINT(what, picture, call, bit)                                    \
    {                                                                           \
        MADE_MARK(mark);                                                        \
        call(&mark.last_tile);                                                  \
        mark.mark_kind = what;                                                  \
        mark.place_owner = 0;                                                   \
        mark.mark_possible = picture;                                           \
        add(&orders->marks, &mark);                                             \
        orders->current_count |= bit;                                           \
        mark.destroy();                                                         \
    }

// Its target's
#define MARK_TARGET(target_, picture)                                           \
    {                                                                           \
        MADE_MARK(mark);                                                        \
        mark.mark_kind = MARKS_TARGET;                                                     \
        mark.place_owner = 0;                                                   \
        hold(mark.target, (MapObject *)target_);                                \
        mark.mark_possible = picture;                                           \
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
void OrderMarks::mark_own_work(CActive *unit, OrderedUnitMarks *orders)
{
    if (is_of_kind(unit, OBJECT_CARRIER)) {
        CarrierVehicle *carrier = (CarrierVehicle *)unit;
        if (carrier->own_has_source_building())
            MARK_POINT(MARKS_SOURCE_TILE, 10, carrier->get_source_tile, 2)
        if (carrier->has_target_tile())
            MARK_POINT(MARKS_TARGET_TILE, 10, carrier->get_target_tile, 4)
    } else if (is_of_kind(unit, 0x4c00101)) {
        HarvesterVehicle *carrier = (HarvesterVehicle *)unit;
        if (carrier->has_source_tile()) {
            MADE_MARK(mark);
            carrier->get_source_tile(&mark.last_tile);
            if (g_resources[mark.last_tile.y][mark.last_tile.x]) {
                mark.mark_kind = MARKS_SOURCE_TILE;
                mark.place_owner = 0;
                mark.mark_possible = 0x1f;
                add(&orders->marks, &mark);
                orders->current_count |= 2;
            }
            mark.destroy();
        }
        if (carrier->has_target_tile())
            MARK_POINT(MARKS_TARGET_TILE, 10, carrier->get_target_tile, 4)
    } else if (is_of_kind(unit, OBJECT_TRANSPORTER)) {
        Transporter *carrier = (Transporter *)unit;
        if (carrier->has_source_tile())
            MARK_POINT(MARKS_SOURCE_TILE, 0x1f, carrier->get_source_tile, 2)
        if (carrier->has_target_tile())
            MARK_POINT(MARKS_TARGET_TILE, 10, carrier->get_target_tile, 4)
        CountedObject *target = carrier->get_followed_object();
        if (can_be_shown(target, this))
            MARK_TARGET(target, 0x1f)
    } else if (is_of_kind(unit, OBJECT_VEHICLE)) {
        CountedObject *target = ((Vehicle *)unit)->get_followed_object();
        if (can_be_shown(target, this))
            MARK_TARGET(target, is_of_kind(unit, OBJECT_SUPPLY_VEHICLE) || is_of_kind(unit, OBJECT_REPAIR_VEHICLE)
                                    ? 0x1f : 0x1e)
    }
}

// A unit's command marked, being carried out or waiting: 0 where it marks nothing
int OrderMarks::mark_command(MapObject *unit, UnitCommand *command, int now,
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
        if (unit && is_of_kind(unit, OBJECT_BUILDER))
            return mark_builder_order((BuilderVehicle *)unit, command, now, mark);
        return 0;
    case COMMAND_MINE:
    case 0x2a:
    case 0x2b:
    case 0x2c:
        if (unit && is_of_kind(unit, OBJECT_MINELAYER))
            return mark_layer_order((MineLayer *)unit, command, now, mark);
        return 0;
    }
    if (!all_orders_shown)
        return 0;
    const CommandType *type = command_type_of(command->type);
    if (!type)
        return 0;
    switch (type->target_kind) {
    case 3:
        if (!command->target_object)
            return 0;
        break;
    case 4:
        break;
    default:
        return 0;
    }
    mark->place_owner = now ? 1 : 2;
    hold(mark->command, command);
    if (type->target_kind == 3) {
        mark->mark_kind = MARKS_TARGET;
        hold(mark->target, (MapObject *)command->target_object);
    } else {
        mark->mark_kind = MARKS_SOURCE_TILE;
        mark->last_tile.x = command->parameters[0];
        mark->last_tile.y = command->parameters[1];
        mark->last_tile.z = command->parameters[2];
    }
    switch (command->type) {
    case COMMAND_MOVE:
    case COMMAND_ENTER:
    case COMMAND_TRANSPORTER_PUT_UNIT_TO_POINT:
    case COMMAND_TRANSPORTER_DROP_UNIT_TO_POINT:
        mark->mark_possible = 10;
        return 1;
    case COMMAND_ATTACK:
    case COMMAND_ATTACK_ON_POINT:
        mark->mark_possible = 0x1e;
        return 1;
    default:
        mark->mark_possible = 0x1f;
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
        if (now && builder->is_building_on_map())
            return 0;
        begin(mark, MARKS_BUILDING, command, now);
        clear(mark->building, make_map_object(command->entry, marked_part, 1));
        mark->tile_x = command->parameters[0];
        mark->tile_y = command->parameters[1];
        mark->tile_layer = command->parameters[2];
        mark->direction = command->parameters[3];
        if (g_unseen_cells[mark->tile_layer][mark->tile_y >> 2][mark->tile_x >> 2]
            & marked_part->player->player_bit) {
            mark->placing_answer = 0;
            return 1;
        }
        Position from(builder->position.tile_x(), builder->position.tile_y(),
                      builder->position.layer());
        Position at(mark->tile_x, mark->tile_y, mark->tile_layer);
        mark->placing_answer = ((Building *)mark->building)
                             ->check_place(&at, mark->direction, 0, 1, &from);
        return 1;
    }
    case COMMAND_DITCH:
    case COMMAND_FLATTEN:
    case COMMAND_WALL:
    case 0x24:
        if (now) {
            if (!builder->copy_points_left(&mark->tiles))
                return 0;
            begin(mark, MARKS_GROUND_WORK, command, 1);
            mark->tile_layer = 0;
            find_command_marks(command->type, &asks, &kinds, &mark->mark_possible, &mark->mark_impossible, 0);
            return 1;
        }
        begin(mark, MARKS_GROUND_WORK, command, 0);
        mark->tile_layer = 0;
        {
            TILES(from, to, command);
            line_tiles(by_value(from), by_value(to), command->type == 0x24 ? 2 : 1,
                       &mark->tiles);
        }
        find_command_marks(command->type, &asks, &kinds, &mark->mark_possible, &mark->mark_impossible, 0);
        keep_possible_tiles(marked_part->get_level()->edges, marked_part->get_level()->border,
                            &mark->tiles, mark->tile_layer, asks, kinds);
        return 1;
    case COMMAND_WIDE_BRIDGE:
    case COMMAND_NARROW_BRIDGE: {
        if (now) {
            if (!builder->copy_points_left(&mark->tiles))
                return 0;
            begin(mark, MARKS_BRIDGE, command, 1);
            mark->tile_layer = 0;
            return 1;
        }
        begin(mark, MARKS_BRIDGE, command, 0);
        mark->tile_layer = 0;
        TILES(from, to, command);
        if (command->type == COMMAND_WIDE_BRIDGE)
            plan_bridge(by_value(from), by_value(to), &mark->tiles, &height);
        else
            plan_narrow_bridge(by_value(from), by_value(to), &mark->tiles, &height);
        return 1;
    }
    case COMMAND_WIDE_TUNNEL:
    case COMMAND_NARROW_TUNNEL: {
        if (now) {
            if (!builder->copy_points_left(&mark->tiles))
                return 0;
            begin(mark, MARKS_TUNNEL, command, 1);
            mark->tile_layer = 1;
            return 1;
        }
        begin(mark, MARKS_TUNNEL, command, 0);
        mark->tile_layer = 1;
        TILES(from, to, command);
        // A bridge's number, which it never is here: every tunnel is marked
        // as one of 0x28's
        if (command->type == COMMAND_WIDE_BRIDGE)
            plan_tunnel(by_value(from), by_value(to), &mark->tiles);
        else
            plan_narrow_tunnel(by_value(from), by_value(to), &mark->tiles);
        return 1;
    }
    }
    return 0;
}

// The same for one that lays: an area's, or a line's
int OrderMarks::mark_layer_order(MineLayer *layer, UnitCommand *command, int now,
                                 OrderMark *mark)
{
    switch (command->type) {
    case COMMAND_MINE:
    case 0x2a:
    case 0x2b:
        mark->line_start.x = command->parameters[0];
        mark->line_start.y = command->parameters[1];
        mark->line_start.z = command->parameters[2];
        mark->second_tile.x = command->parameters[3];
        mark->second_tile.y = command->parameters[4];
        mark->second_tile.z = command->parameters[5];
        if (mark->line_start.x > mark->second_tile.x) {
            WORD swapped = mark->line_start.x;
            mark->line_start.x = mark->second_tile.x;
            mark->second_tile.x = swapped;
        }
        if (mark->line_start.y > mark->second_tile.y) {
            WORD swapped = mark->line_start.y;
            mark->line_start.y = mark->second_tile.y;
            mark->second_tile.y = swapped;
        }
        if (now) {
            if (!layer->get_next_tile(&mark->builder_place, &mark->builder_direction))
                return 0;
            mark->mark_kind = MARKS_MINE_AREA;
            mark->place_owner = 1;
        } else {
            mark->mark_kind = MARKS_MINE_AREA;
            mark->place_owner = 2;
            mark->builder_direction = -1;
        }
        find_command_marks(command->type, &mark->is_area, &mark->ground_kinds, &mark->mark_possible,
                           &mark->mark_impossible, 0);
        return 1;
    case 0x2c:
        if (now) {
            if (!layer->get_tile_list(&mark->tiles))
                return 0;
            begin(mark, MARKS_MINE_TILES, command, 1);
        } else {
            begin(mark, MARKS_MINE_TILES, command, 0);
            TILES(from, to, command);
            line_tiles(by_value(from), by_value(to), 1, &mark->tiles);
        }
        find_command_marks(command->type, &mark->is_area, &mark->ground_kinds, &mark->mark_possible,
                           &mark->mark_impossible, 0);
        return 1;
    }
    return 0;
}
// The arrays, saved and read: how many, the step they grow by, and each element

void PositionArray::destruct()
{
    destroy_array(this, &PositionArrayBase::vftable);
}

void OrderMarkArray::destruct()
{
    destroy_array(this, &OrderMarkArrayBase::vftable);
}

void OrderMarkArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void BuildingReachArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

void OrderedUnitMarksArray::set_size(int size, int grow, int release)
{
    array_set_size_step(this, size, grow, release);
}

int OrderMarkArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    array_set_size_step(this, 0, grow, 1);
    for (int i = 0; i < count; i++) {
        MADE_MARK(mark);
        read_order_mark(stream, &mark);
        int index = this->count;
        set_size(index + 1, -1, 1);
        elements[index].assign(&mark);
        set_vftable(&mark, &OrderMark::vftable);
        let_go(mark.target);
        mark.tiles.destruct();
        let_go(mark.building);
        let_go(mark.command);
    }
    return 1;
}

int OrderMarkArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++)
        write_order_mark(stream, &elements[i]);
    return 1;
}

int BuildingReachArray::read(Stream *stream)
{
    int count = 0;
    int grow = 0;
    read_value(stream, count);
    read_value(stream, grow);
    array_set_size_step(this, 0, grow, 1);
    for (int i = 0; i < count; i++) {
        BuildingReach reach;
        reach.tile.clear();
        read_position(stream, reach.tile);
        read_value(stream, reach.first_reach);
        read_value(stream, reach.second_reach);
        int index = this->count;
        set_size(index + 1, -1, 1);
        elements[index] = reach;
    }
    return 1;
}

int BuildingReachArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        BuildingReach &reach = elements[i];
        write_position(stream, reach.tile);
        write_value(stream, reach.first_reach);
        write_value(stream, reach.second_reach);
    }
    return 1;
}

int OrderedUnitMarksArray::read(Stream *stream)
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
        read_value(stream, orders.last_first_order);
        read_value(stream, orders.last_order_count);
        read_value(stream, orders.last_repeats);
        STREAM_PART(orders.marks, read);
        int index = this->count;
        set_size(index + 1, -1, 1);
        elements[index].assign(&orders);
        set_vftable(&orders, &OrderedUnitMarks::vftable);
        orders.marks.destruct();
        let_go(orders.unit);
    }
    return 1;
}

int OrderedUnitMarksArray::write(Stream *stream)
{
    write_value(stream, count);
    write_value(stream, grow_by);
    for (int i = 0; i < count; i++) {
        OrderedUnitMarks &orders = elements[i];
        write_value(stream, orders.source);
        write_value(stream, orders.current_count);
        stream->write_object(orders.unit);
        write_value(stream, orders.last_first_order);
        write_value(stream, orders.last_order_count);
        write_value(stream, orders.last_repeats);
        STREAM_PART(orders.marks, write);
    }
    return 1;
}
