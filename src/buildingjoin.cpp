// More of the buildings (Building, src/building.h): the lines of tiles
// between those that are joined, the points before their doors, their
// production's queue changed, and what their source's others need.
#include <windows.h>
#include "building.h"
#include "buildingstate.h"
#include "lists.h"
#include "vehicle.h"
#include "weapon.h"
#include "effects.h"
#include "objects.h"
#include "mapfind.h"
#include "player.h"
#include "points.h"
#include "buildingkind.h"
#include "objectkindmore.h"
#include "buildingpoints.h"
#include "footprint.h"

extern "C" void *__stdcall allocate_link_beam(unsigned size);
extern "C" int g_ticks_a_second;            // ticks a second (20)
extern "C" const CursorTable::Values g_no_cursors;

// The ticks until a weapon has all the ammunition it waits for
static __forceinline int ticks_to_load(const Weapon *weapon)
{
    if (weapon->ammunition >= weapon->ammunition_to_wait_for)
        return weapon->loading_ticks;
    int lacking = weapon->ammunition_to_wait_for - weapon->ammunition;
    if (lacking == 1)
        return weapon->shot_ticks;
    return ((const WeaponValues *)weapon->entry_values)->shot_ticks * (lacking - 1) + weapon->shot_ticks;
}

// An array of positions a function keeps from one call to the next: made at
// its first call, given back as the program ends
struct KeptPositions : public Room<PositionArray> {
    __forceinline KeptPositions()
    {
        PositionArray *array = operator->();
        array->elements = 0;
        array->grow_by = 0;
        array->room = 0;
        array->count = 0;
        set_vftable(array, &PositionArray::vftable);
    }
    __forceinline ~KeptPositions()
    {
        PositionArray *array = operator->();
        set_vftable(array, &PositionArrayBase::vftable);
        if (array->elements) {
            deallocate(array->elements);
            array->elements = 0;
        }
        set_vftable(array, &ArrayRoot::vftable);
    }
    __forceinline void empty()
    {
        if (operator->()->count > 0)
            operator->()->count = 0;
    }
};

// The buildings of a list that are on and wait for a source, within its reach:
// what they need, summed
static __forceinline int waiting_need(Building *source, ObjectArray **buildings, int need)
{
    int i = -1;
    while (List<ByDestructor>::next_live(*buildings, i)) {
        Building *building = (Building *)(*buildings)->elements[i];
        if (building->seeks_source && building->is_to_be_on && !(building->flags & 8)
            && source->reaches_consumer_at(&building->position))
            need += building->values()->power_needed;
    }
    return need;
}

// --- the tiles between two --------------------------------------------------

// The tiles on the line between two, each once
extern "C" void __stdcall tiles_on_line(PositionArray *tiles, PositionArgument from, PositionArgument to)
{
    int first = 1;
    if (tiles->count > 0)
        tiles->count = 0;
    WORD tile_x = from.x;
    WORD tile_y = from.y;
    WORD x = from.x * 256 + 128;
    WORD y = from.y * 256 + 128;
    WORD end_x = to.x * 256 + 128;
    WORD end_y = to.y * 256 + 128;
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
            int index = tiles->count;
            tiles->set_size(index + 1);
            tiles->elements[index].copy(Position(tile_x, tile_y, 0));
            first = 0;
        }
        x += step_x;
        y += step_y;
    } while (!last);
}

// Which of two tiles is the further down, or along: the line starts there
#define TILE_KEY(x, y) (((y) << 16) + (x))

int Building::is_off_line_to(const Position *point, int x, int y)
{
    static KeptPositions tiles;
    tiles.empty();
    Position from(Position::unset);
    Position to(Position::unset);
    if (TILE_KEY(position.x, position.y)
        > TILE_KEY(point->x, point->y) * 256 + 0x800080) {
        from.x = position.tile_x();
        from.y = position.tile_y();
        from.z = 0;
        to.copy(*point);
    } else {
        from.copy(*point);
        to.x = position.tile_x();
        to.y = position.tile_y();
        to.z = 0;
    }
    tiles_on_line((PositionArray *)tiles.words, by_value(from), by_value(to));
    for (int i = tiles->count - 1; i >= 0; i--)
        if (x == tiles->elements[i].x && y == tiles->elements[i].y) {
            tiles.empty();
            return 0;
        }
    tiles.empty();
    return 1;
}

int Building::join_crosses_door_tile(Building *other)
{
    static KeptPositions tiles;
    Position from(0, 0, 0);
    tiles.empty();
    if (!other)
        return 0;
    RECT edges = player_part()->get_level()->edges;
    int layer = position.layer();
    Position to(0, 0, 0);
    if (TILE_KEY(position.x, position.y)
        > TILE_KEY(other->position.x, other->position.y)) {
        from.x = position.tile_x();
        from.y = position.tile_y();
        to.x = other->position.tile_x();
        to.y = other->position.tile_y();
    } else {
        from.x = other->position.tile_x();
        from.y = other->position.tile_y();
        to.x = position.tile_x();
        to.y = position.tile_y();
    }
    tiles_on_line((PositionArray *)tiles.words, by_value(from), by_value(to));
    int last = tiles->count - 1;
    for (int i = 1; i < last; i++)
        if (is_access_tile_of_any(tiles->elements[i].x, tiles->elements[i].y, layer, &edges)) {
            tiles.empty();
            return 1;
        }
    tiles.empty();
    return 0;
}

// A line from the further down of two buildings' tiles to the other
static __forceinline void line_between(KeptPositions &tiles, Building *building,
                                       Building *other, Position &from,
                                       Position &to)
{
    if (TILE_KEY(building->position.x, building->position.y)
        > TILE_KEY(other->position.x, other->position.y)) {
        from.x = building->position.tile_x();
        from.y = building->position.tile_y();
        to.x = other->position.tile_x();
        to.y = other->position.tile_y();
    } else {
        from.x = other->position.tile_x();
        from.y = other->position.tile_y();
        to.x = building->position.tile_x();
        to.y = building->position.tile_y();
    }
    tiles_on_line((PositionArray *)tiles.words, by_value(from), by_value(to));
}

static __forceinline void line_between(KeptPositions &tiles, Building *building,
                                       Building *other)
{
    Position from(0, 0, 0);
    Position to(0, 0, 0);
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
    g_tiles[row][column] &= ~(1 << ((side / 4 + layer * 2 + 2) * 2 + side % 2));
}

// The corner that the line crosses from a tile to the one before
static __forceinline void open_corner(KeptPositions &tiles, int i, int layer)
{
    const Position *tile = &tiles->elements[i];
    if (tile[0].x == tile[-1].x || tile[0].y == tile[-1].y)
        return;
    int side;
    if (tile[-1].x < tile[0].x)
        side = tile[-1].y <= tile[0].y ? 7 : 4;
    else
        side = tile[-1].y <= tile[0].y ? 6 : 5;
    open_side(tile[0].x, tile[-1].y, layer, side);
}

void Building::open_joined_lines()
{
    static KeptPositions tiles;
    checks_joins = 1;
    for (int n = 0; n < 2; n++) {
        if (!joined_buildings[n] || !joins_on[n] || !joined_objects[n] || joined_objects[n]->count <= 0)
            continue;
        tiles.empty();
        int layer = position.layer();
        line_between(tiles, this, joined_buildings[n]);
        int last = tiles->count - 1;
        int i;
        for (i = 1; i < last; i++) {
            int x = tiles->elements[i].x;
            int y = tiles->elements[i].y;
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
        if (tiles->count > 1)
            open_corner(tiles, i, layer);
        tiles.empty();
    }
}

// A tile of the line, read again each time as the original does
#define TILE(i) tiles->elements[i].x, tiles->elements[i].y

// A vehicle beside a tile that steps to it, held
static __forceinline void find_coming(Held<CountedObject> &found, Held<Vehicle> &coming,
                                      KeptPositions &tiles, int i, int layer)
{
    const Position *tile = &tiles->elements[i];
    int left = tile->x - 1;
    int right = tile->x + 1;
    int bottom = tile->y + 1;
    for (int y = tile->y - 1; y <= bottom && !coming.object; y++)
        for (int x = left; x <= right; x++) {
            standing_vehicle_on(x, y, layer, &found.object);
            if (found.object && IS_A(found.object, OBJECT_VEHICLE)
                && ((Vehicle *)found.object)->steps_to(TILE(i), layer)) {
                start(coming.object, found.object);
                break;
            }
        }
}

// What is on a cell for the pathfinder, by layer: 1 a vehicle on its way
static __forceinline int standing(int layer, int x, int y)
{
    return g_tiles[y][x] >> (layer * 3 + 12) & 7;
}

int Building::hit_what_stands_in_join(int index)
{
    static KeptPositions tiles;
    Held<CActive> object(0, 0);
    int hit = 0;
    tiles.empty();
    if (!joined_buildings[index] || !joins_on[index])
        return 0;
    int layer = position.layer();
    line_between(tiles, this, joined_buildings[index]);
    int last = tiles->count - 1;
    for (int i = 1; i < last; i++) {
        hittable_object_at(TILE(i), layer, (CountedObject **)&object.object);
        if (object.object) {
            if (IS_A(object.object, OBJECT_BUILDING)
                && ((Building *)object.object)->building_kind == BUILDING_LASER_WALL
                && shares_with(object.object))
                continue;
            if (object.object->flags & 2) {
                if (object.object->take_plain_hit(1))
                    open_joined_lines();
                hit = 1;
            }
        } else if (standing(layer, TILE(i)) == 1) {
            Held<CountedObject> found(0, 0);
            Held<Vehicle> vehicle(0, 0);
            find_coming(found, vehicle, tiles, i, layer);
            if (vehicle.object) {
                if (vehicle.object->take_plain_hit(1))
                    open_joined_lines();
                hit = 1;
            }
        }
    }
    tiles.empty();
    return hit;
}

// Whether an object on the line between two keeps them from being joined
__forceinline int Building::keeps_apart(CActive *object)
{
    if (IS_A(object, OBJECT_BUILDING)
        && ((Building *)object)->building_kind != BUILDING_WALL
        && (((Building *)object)->building_kind != BUILDING_LASER_WALL || !shares_with(object)))
        return 1;
    return IS_A(object, OBJECT_SCENERY)
        && ((object->entry_values[0x54 / 4] & 6)
            || ((object->entry_values[0x54 / 4] & 0x80)
                && !IS_A(object, OBJECT_WATCHING_SCENERY)));
}

int Building::is_join_blocked(Building *other)
{
    static KeptPositions tiles;
    tiles.empty();
    if (!other)
        return 0;
    line_between(tiles, this, other);
    int last = tiles->count - 1;
    for (int i = 1; i < last; i++) {
        if ((g_tiles[tiles->elements[i].y][tiles->elements[i].x] & 0x7000) == 0x4000) {
            Held<CActive> object(0, 0);
            first_object_on(TILE(i), 0, (CountedObject **)&object.object);
            if (object.object && keeps_apart(object.object))
                return 1;
        }
    }
    tiles.empty();
    return 0;
}

// The beams between it and another gone
static __forceinline void end_beams(BuildingArray *&list)
{
    int i = -1;
    while (List<Inline>::next_live(list, i)) {
        Held<LinkBeam> beam((LinkBeam *)list->elements[i]);
        beam.object->end_if_live();
    }
    if (list && list->count > 0) {
        destruct_held((CountedObject **)list->elements, list->count, (Inline *)0);
        list->count = 0;
    }
}

extern "C" BYTE g_join_tiles_statics;   // whether the tiles' array has been made

// The tiles between two buildings being joined
POINTS(g_join_tiles, destruct_join_tiles)

void Building::switch_join(Building *other, int on, int flags_only)
{
    NEED(g_join_tiles, g_join_tiles_statics, 1, destruct_join_tiles)
    KeptPositions &tiles = *(KeptPositions *)&g_join_tiles;
    Held<CActive> object(0, 0);
    tiles.empty();
    int place;
    for (place = 0; place < 2; place++)
        if (joined_buildings[place] == other)
            break;
    if (place >= 2) {
        tiles.empty();
        return;
    }
    joins_on[place] = on;
    int theirs;
    for (theirs = 0; theirs < 2; theirs++)
        if (other->joined_buildings[theirs] == this)
            break;
    if (theirs < 2) {
        other->joins_on[theirs] = on;
        int layer = position.layer();
        Position from(0, 0, 0);
        Position to(0, 0, 0);
        line_between(tiles, this, other, from, to);
        if (!flags_only) {
            int last = tiles->count - 1;
            if (on) {
                int held_up = 0;
                for (int i = 1; i < last; i++) {
                    hittable_object_at(TILE(i), layer, (CountedObject **)&object.object);
                    if (object.object) {
                        if (keeps_apart(object.object))
                            goto changed;
                        if (!IS_A(object.object, OBJECT_BUILDING)
                            || ((Building *)object.object)->building_kind != BUILDING_LASER_WALL
                            || !shares_with(object.object))
                            held_up = 1;
                    } else if (standing(layer, TILE(i)) == 1) {
                        Held<CountedObject> found(0, 0);
                        Held<Vehicle> vehicle(0, 0);
                        find_coming(found, vehicle, tiles, i, layer);
                        if (vehicle.object)
                            held_up = 1;
                    }
                }
                if (held_up) {
                    state = STATE_JOIN_WAITS;
                    held_up_joins |= 1 << place;
                }
                for (int n = 0; n < 2; n++) {
                    LinkBeam *made = (LinkBeam *)allocate_link_beam(sizeof(LinkBeam));
                    made = made ? made->construct() : 0;
                    made->make_from_entry(values()->join_beam_entry);
                    made->link_buildings(this, other, n);
                    made->give_up();
                }
            } else {
                held_up_joins &= ~(1 << place);
                if (!held_up_joins)
                    state = STATE_IDLE;
                other->held_up_joins &= ~(1 << theirs);
                if (!other->held_up_joins)
                    other->state = STATE_IDLE;
                end_beams(joined_objects[place]);
                end_beams(other->joined_objects[theirs]);
            }
        changed:
            RECT edges;
            if (from.x < to.x) {
                edges.left = from.x - 1;
                edges.right = to.x + 1;
            } else {
                edges.left = to.x - 1;
                edges.right = from.x + 1;
            }
            if (from.y < to.y) {
                edges.top = from.y - 1;
                edges.bottom = to.y + 1;
            } else {
                edges.top = to.y - 1;
                edges.bottom = from.y + 1;
            }
            Level *level = player_part()->get_level();
            if (edges.right - edges.left < 4)
                edges.right = edges.left + 4;
            if (edges.bottom - edges.top < 5)
                edges.bottom = edges.top + 4;
            if (edges.left < level->edges.left)
                edges.left = level->edges.left;
            if (edges.top < level->edges.top)
                edges.top = level->edges.top;
            if (edges.right >= level->edges.right)
                edges.right = level->edges.right - 1;
            if (edges.bottom >= level->edges.bottom)
                edges.bottom = level->edges.bottom - 1;
            level->ground_changed(&edges, layer);
        }
    }
    tiles.empty();
}

// The cells of the grid that a tile is in, and is beside
extern "C" int __stdcall is_access_tile_of_any(int x, int y, int layer, const RECT *edges)
{
    static KeptPositions cells;
    Held<MapObject> object(0, 0);
    cells.empty();
    PositionArray *list = (PositionArray *)cells.words;
    Position cell(x >> 2, y >> 2, layer);
    int at = list->count;
    list->set_size_called(at + 1, -1, 1);
    list->elements[at].assign(&cell);
    if ((x & 3) == 0) {
        if (x - 1 >= edges->left) {
            Position beside(cell.x - 1, cell.y, layer);
            at = list->count;
            list->set_size_called(at + 1, -1, 1);
            list->elements[at].assign(&beside);
        }
    } else if ((x & 3) == 3 && x + 1 < edges->right) {
        at = list->count;
        list->set_size_called(at + 1, -1, 1);
        list->elements[at].copy(Position(cell.x + 1, cell.y, layer));
    }
    int step = 0;
    if ((y & 3) == 0) {
        if (y - 1 >= edges->top)
            step = -1;
    } else if ((y & 3) == 3 && y + 1 < edges->bottom) {
        step = 1;
    }
    if (step) {
        at = list->count;
        list->set_size_called(at + 1, -1, 1);
        list->elements[at].copy(Position(cell.x, cell.y + step, layer));
    }
    for (int i = 0; i < list->count; i++) {
        CellArray *&objects =
            g_cells[list->elements[i].y * GRID_WIDTH + list->elements[i].x];
        int n = -1;
        while (List<ByDestructor>::next_live(objects, n)) {
            hold(object.object,
                 (MapObject *)((MapObject *)objects->elements[n])->vehicle());
            if (IS_A(object.object, OBJECT_BUILDING)
                && ((Building *)object.object)->has_access_tile_at(x, y, layer)) {
                cells.empty();
                return 1;
            }
        }
    }
    cells.empty();
    return 0;
}

// A unit added to those of the building joined to it
void Building::keep_join_beam(CountedObject *object, Building *other)
{
    for (int i = 0; i < 2; i++)
        if (joined_buildings[i] == other) {
            if (!joined_objects[i])
                joined_objects[i] = new_array((BuildingArray *)0);
            add_inline((ObjectArray *)joined_objects[i], object);   // the same shape
            return;
        }
}

// --- the points before its doors --------------------------------------------

// The buildings that have points before their doors, by kind
static __forceinline int has_doors(const BuildingValues *values)
{
    int kind = values->kind;
    if (kind == BUILDING_FACTORY || kind == BUILDING_FACTORY_LC || kind == BUILDING_BASE
        || kind == BUILDING_TELEPORT || kind == BUILDING_TUNNEL_ENTRANCE
        || kind == BUILDING_RECYCLE_CENTER || kind == BUILDING_TRANSPORT_CENTER)
        return 1;
    if ((kind == BUILDING_MINE || kind == BUILDING_MINE_LC || kind == BUILDING_MINE_TRANSPORT_LC
        || kind == BUILDING_REFINERY || kind == BUILDING_RESOURCE_TRANSPORT_BASE)
        && (values->field_f4 & 0x31))
        return 1;
    return 0;
}

int Building::has_access_tile_at(int x, int y, int layer)
{
    if (layer != position.layer())
        return 0;
    if (has_doors(values()))
        return is_access_tile(x, y, layer, &position, heading);
    if (building_kind == BUILDING_COPULA && raised_building && !(raised_building->flags & 4)
        && IS_A(raised_building, OBJECT_BUILDING)) {
        Building *building = (Building *)raised_building;
        if (has_doors(building->values()))
            return building->is_access_tile(x, y, layer, &position, heading);
    }
    return 0;
}

// Whether a tile is one of those points', the building being at a position
int Building::is_access_tile(int x, int y, int layer, const Position *position,
                             int direction)
{
    Position offset(0, 0, 0);
    int kind = values()->kind;
    int slot;
    if (kind == BUILDING_FACTORY || kind == BUILDING_FACTORY_LC || kind == BUILDING_BASE
        || kind == BUILDING_TELEPORT || kind == BUILDING_RECYCLE_CENTER
        || kind == BUILDING_TUNNEL_ENTRANCE)
        slot = POINT_BEFORE_DOOR;
    else if (kind == BUILDING_TRANSPORT_CENTER)
        slot = POINT_LANDING;
    else {
        mesh->point_of_slot(POINT_LOADING, direction, &offset);
        if (offset.x != 0x8000) {
            Position point(position);
            point.add(offset);
            if (x == point.x >> 8 && y == point.y >> 8)
                return 1;
        }
        slot = POINT_LOADING_2;
    }
    mesh->point_of_slot(slot, direction, &offset);
    if (offset.x == 0x8000)
        return 0;
    Position point(position);
    point.add(offset);
    if (x == point.x >> 8 && y == point.y >> 8)
        return 1;
    return 0;
}

void Building::next_exit_point(Position *point, int *direction, int slot)
{
    Position offset(0, 0, 0);
    if (slot == -1) {
        slot = next_exit_slot;
        next_exit_slot = next_exit_slot == 0;
    }
    mesh->point_of_slot(slot + POINT_LOADING, heading, &offset);
    point->copy(position);
    point->add(offset);
    *direction = mesh->mesh_slots[slot + POINT_LOADING].direction;
    *direction += heading;
    if (slot != 2) {
        DWORD tile = g_tiles[point->tile_y()][point->tile_x()];
        int layer = point->layer();
        if ((tile >> (layer * 3 + 12) & 7) == 4
            || !(1 << ground(tile, layer) & (WORD)g_ground_kinds_to_stand)) {
            // The other one (POINT_LOADING; named, VC6 compiles it otherwise)
            mesh->point_of_slot((slot == 0) + 0x14, heading, &offset);
            if (offset.x != 0x8000) {
                point->copy(position);
                point->add(offset);
                *direction = mesh->mesh_slots[(slot == 0) + 0x14].direction;
                *direction += heading;
            }
        }
    }
    if ((*direction & 0x1f) < 0xf)
        *direction = (BYTE)*direction & 0xe0;
    else
        *direction = (BYTE)(((BYTE)*direction & 0xe0) + 0x20);
}

// --- what it makes ----------------------------------------------------------

static __forceinline int last_of(const NumberArray *ids, int id)
{
    if (ids->count <= 0)
        return -1;
    for (int i = ids->count - 1; i >= 0; i--)
        if (ids->elements[i] == id)
            return i;
    return -1;
}

// A record put in its queue; or the last of it taken out, and the money given
// back for the one it's making
void Building::change_production_queue(int id, int on)
{
    if (on) {
        production_queue.add_sized(id);
        if (state == STATE_IDLE) {
            state = STATE_NEXT_RECORD;
            production_index = 0;
        }
        return;
    }
    int i = last_of(&production_queue, id);
    if (i == -1)
        return;
    if (state != STATE_IDLE) {
        say_message(0xb, 0);
        if (state == STATE_WORKING && i == production_index) {
            production_queue.remove_at(i);
            production_index--;
            if (production_mode && last_of(&production_queue, id) != -1)
                return;
            player_part()->refund(money_so_far, 6);
            if (needs_units_limit && production_money > 0) {
                player_part()->give_back_units_limit(production_money);
                production_money = 0;
            }
            state = STATE_NEXT_RECORD;
            production_index++;
            return;
        }
        if (i < production_index) {
            production_queue.remove_at(i);
            production_index--;
            return;
        }
    }
    production_queue.remove_at(i);
}

// An object it's to work on, held
void Building::begin_taking_down(MapObject *object)
{
    hold(raised_building, object);
    raising_ticks = -1;
    levels_ground = 0;
    if (!(values()->sides.bits_0 & 3)) {
        begin_sounds(0x20);
        state_ticks = 40;
        state = STATE_TAKES_DOWN;
        return;
    }
    state = STATE_COPULA_OPENS;
    if (values()->sides.bits_0 & 2) {
        set_frame(2, mesh->frames(2) - 1);
        set_frame(1, 0);
    } else
        set_frame(2, 0);
    make_sounds_once(2);
}

// --- what its source gives --------------------------------------------------

// What's taken of its source, with what those waiting for it need
int Building::network_power_wanted()
{
    if (!is_source) {
        if (supplier && supplier != this)
            return supplier->network_power_wanted();
        return 0;
    }
    int need = source_stock_taken + source_power_taken;
    need = waiting_need(this, player_part()->buildings_slot(), need);
    need = waiting_need(this, player_part()->get_carried_buildings(), need);
    return need;
}

// --- whether it can shoot: an SDI defence, a silo, a plasma cannon -----------

// An SDI defence's weapon is loaded; the others are ready, or a silo has its next
// shot put in
int Building::is_ready_to_shoot()
{
    if (building_kind == BUILDING_SDI_DEFENCE) {
        if (children[0]) {
            return ticks_to_load((Weapon *)children[0]) < 1;
        }
    } else if (state == STATE_READY_TO_SHOOT || building_kind == BUILDING_SILO
        && state == STATE_SILO_LOADS)
        return 1;
    return 0;
}

// The seconds until that
int Building::seconds_to_ready()
{
    if (building_kind != BUILDING_SDI_DEFENCE) {
        if (state == STATE_CANNON_CHARGES)
            return state_ticks / g_ticks_a_second;
        return values()->recharge_ticks / g_ticks_a_second;
    }
    if (children[0])
        return ticks_to_load((Weapon *)children[0]) / g_ticks_a_second;
    return 0;
}

// An object the target of its weapon of the kind 2, unless that has one
void Building::shoot_at_shot(Shot *shot)
{
    for (int i = 0; i < 4; i++) {
        if (children[i]
            && IS_A(children[i], OBJECT_WEAPON)
            && ((Weapon *)children[i])->fires_as_kind_2()) {
            ((Weapon *)children[i])->take_target_unless_there((CountedObject *)shot);
            return;
        }
    }
}

// Its armour against each of the kinds, as g_no_cursors has them; other numbers
// for those with a weapon taken down, teleports and laser walls
void Building::own_set_cursors(CursorTable *values)
{
    values->cursors = g_no_cursors;
    int *value = values->cursors.cursor_by_target;
    if (has_weapon_to_aim()) {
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
    if (building_kind == BUILDING_TELEPORT) {
        value[28] = 31;
        value[29] = 31;
        value[30] = 31;
        value[31] = 31;
    }
    if (building_kind == BUILDING_LASER_WALL) {
        value[53] = 41;
        value[54] = 41;
    }
}
