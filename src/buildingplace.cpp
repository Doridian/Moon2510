// The buildings (Building, src/building.h) put in their places: a
// building hung from a transport and set down, the walls and marks at its
// edges, the tiles one that carries others can put them on, and an artefact
// put on a tile.
#include <windows.h>
#include "building.h"
#include "lists.h"
#include "params.h"
#include "effects.h"
#include "buildingkind.h"
#include "objectkind.h"

// The null object the game stores in a slot it clears: 0, in .rdata
static CountedObject *const g_null_object_building = 0;

extern "C" WORD g_ground_height[256][256];  // the ground's height, by tile
extern "C" WORD g_heights_taken[256][256];  // by tile, bit 15 where a wall stands

extern "C" void __stdcall turned_footprint_rows(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall edges_of_bits(unsigned __int64 bits, int x, int y, RECT *edges);
extern "C" int __stdcall can_be_levelled(RECT tiles, const RECT *edges, int *height, float *volume);
// Whether a building is near a tile, in a rectangle
extern "C" int __stdcall FUN_0042a240(int x, int y, int layer, const RECT *edges);

// Whether two tiles are beside each other, on one of the four sides
static __forceinline int beside(int x, int y, int other_x, int other_y)
{
    return size_of(x - other_x) == 0 && size_of(y - other_y) == 1
        || size_of(x - other_x) == 1 && size_of(y - other_y) == 0;
}

struct Edges : public RECT {
    __forceinline Edges(int left_, int top_, int right_, int bottom_)
    {
        left = left_;
        top = top_;
        right = right_;
        bottom = bottom_;
    }
};

Type_0041dee0 *Type_0041dee0::FUN_0041dee0(int left_, int top_, int right_, int bottom_)
{
    left = left_;
    top = top_;
    right = right_;
    bottom = bottom_;
    return this;
}

// --- hung from a transport, and set down ------------------------------------

int Building::FUN_0041a4f0(int x, int y, int direction)
{
    Edges edges(0, 0, 0, 0);
    unsigned cells = footprint_at(direction);
    unsigned left = cells >> 30;
    unsigned up = cells >> 28 & 3;
    unsigned __int64 rows;
    turned_footprint_rows(cells & 0xffff, &rows);
    edges_of_bits(rows, x - left - 1, y - up - 1, &edges);
    int height = g_ground_height[y][x];
    float volume;
    Level *level = player_part()->get_level();
    can_be_levelled(edges, &level->edges, &height, &volume);
    return height;
}

void Building::FUN_0041a5c0(const Position *position, const BYTE *angles, int height)
{
    levelled_height = height;
    building_kind = 0x24;
    choose_tick_function();
    set_changed();
    flags &= ~0x10;
    max_hit_points = 50;
    hit_points = 50;
    int x = position->tile_x();
    int y = position->tile_y();
    set_tile_bits(1, x, y, angles[0]);
    {
        int x = position->tile_x();
        int y = position->tile_y();
        unsigned cells = footprint_at(angles[0]);
        unsigned left = cells >> 30;
        unsigned up = cells >> 28 & 3;
        cells &= 0xffff;
        int cell = 0x8000;
        for (int down = 0; down < 4; down++)
            for (int along = 0; along < 4; along++) {
                if (cell & cells)
                    g_heights_taken[down - up + y][along - left + x] |= 0x8000;
                cell >>= 1;
            }
    }
    place_at(position, angles, 1);
    join_numbered_objects();
    Edges edges(0, 0, 0, 0);
    unsigned cells = footprint_at(angles[0]);
    unsigned left = cells >> 30;
    unsigned up = cells >> 28 & 3;
    unsigned __int64 rows;
    turned_footprint_rows(cells & 0xffff, &rows);
    edges_of_bits(rows, x - left - 1, y - up - 1, &edges);
    edges.left -= 2;
    edges.top -= 2;
    edges.right += 3;
    edges.bottom += 3;
    player_part()->get_level()->ground_changed(&edges, 0);
}

void Building::FUN_0041ad80(int x, int y, int direction)
{
    set_tile_bits(0, x, y, direction);
    unsigned cells = footprint_at(direction);
    unsigned left = cells >> 30;
    unsigned up = cells >> 28 & 3;
    cells &= 0xffff;
    int cell = 0x8000;
    for (int down = 0; down < 4; down++)
        for (int along = 0; along < 4; along++) {
            if (cell & cells)
                g_heights_taken[down - up + y][along - left + x] &= 0x7fff;
            cell >>= 1;
        }
    references++;
    building_kind = values()->kind;
    if (flags & 0x20)
        flags |= 0x10;
    WORD most = max_hit_points;
    WORD now = (WORD)entry_values[14];
    max_hit_points = now;
    if (hit_points >= most || most == 0)
        hit_points = now;
    else
        hit_points = hit_points * now / most;
    choose_tick_function();
    set_changed();
    set_timed_flags(8);
    place_at(&position, &heading, 2);
    put_at_tile(x, y, 0, direction, 1);
    if (values()->kind == BUILDING_TUNNEL_ENTRANCE) {
        int layer;
        int entry;
        if (position.layer() == 0) {
            layer = 1;
            entry = (entry_id & 0xffff0000) + 1;
        } else {
            layer = 0;
            entry = entry_id & 0xffff0000;
        }
        Building *other = (Building *)make_map_object(entry, player_part(), 1);
        hold(linked_building, other);
        hold(other->linked_building, this);
        other->put_at_tile(x, y, layer, direction, 1);
        other->give_up();
    }
    give_up();
}

// --- what lies along its edges ----------------------------------------------

void Building::FUN_0041a7d0(int x, int y, int layer, int direction)
{
    int entry = values()->field_130;
    if (entry == -1)
        return;
    unsigned cells = mesh->turned_footprints[direction >> 6];
    unsigned left = cells >> 30;
    unsigned up = cells >> 28 & 3;
    unsigned __int64 rows;
    turned_footprint_rows(cells & 0xffff, &rows);
    x = x - left - 1;
    y = y - up - 1;
    for (int row = 0; row < 6; row++)
        for (int column = 0; column < 6; column++) {
            if (!(((unsigned __int64)1 << (45 - row * 8 - column)) & rows))
                continue;
            if (!(((unsigned __int64)1 << (53 - row * 8 - column)) & rows))
                make_side_panel(x + column, y + row, layer, 0, entry);
            if (!(((unsigned __int64)1 << (44 - row * 8 - column)) & rows))
                make_side_panel(x + column, y + row, layer, 1, entry);
            if (!(((unsigned __int64)1 << (37 - row * 8 - column)) & rows))
                make_side_panel(x + column, y + row, layer, 2, entry);
            if (!(((unsigned __int64)1 << (46 - row * 8 - column)) & rows))
                make_side_panel(x + column, y + row, layer, 3, entry);
        }
}

// A mark for each tile of its footprint
void Building::FUN_0041a9a0(int x, int y, int layer, int direction)
{
    Position position(0, 0, 0);
    BYTE directions[3] = { 0, 0, 0 };
    Held<GroundMark> mark(0, 0);
    int entry = values()->field_130;
    if (entry == -1)
        return;
    directions[0] = 0;
    unsigned cells = mesh->turned_footprints[direction >> 6];
    unsigned left = cells >> 30;
    unsigned up = cells >> 28 & 3;
    cells &= 0xffff;
    int cell = 0x8000;
    for (int down = 0; down < 4; down++)
        for (int along = 0; along < 4; along++) {
            if (cell & cells) {
                position.x = (along - left + x) * 256 + 128;
                position.y = (down - up + y) * 256 + 128;
                position.z = layer ? 0x800 : g_ground_height[down - up + y][along - left + x];
                position.z += layer << 13;
                GroundMark *made = (GroundMark *)allocate_flash(sizeof(GroundMark));
                made = made ? made->construct() : 0;
                if (mark.object)
                    mark.object->give_up();
                mark.object = made;
                made->make_from_entry(entry);
                made->set_seen_by(players_seeing());
                made->place_at(&position, directions, 1);
                made->mark_cell();
            }
            cell >>= 1;
        }
}

// One at the middle of a tile's side: 0 the top, 1 the right, 2 the bottom,
// 3 the left
void Building::make_side_panel(int x, int y, int layer, int side, int entry)
{
    Position position(Position::unset);
    BYTE directions[3];
    directions[1] = 0;
    directions[2] = 0;
    if (side == 0) {
        position.x = x * 256 + 128;
        position.y = y << 8;
        position.z = layer ? 0x800 : g_ground_height[y][x];
        position.z += layer << 13;
        directions[0] = 0;
    } else if (side == 1) {
        position.x = (x + 1) << 8;
        position.y = y * 256 + 128;
        position.z = layer ? 0x800 : g_ground_height[y][x + 1];
        position.z += layer << 13;
        directions[0] = 0x40;
    } else if (side == 2) {
        position.x = x * 256 + 128;
        position.y = (y + 1) << 8;
        position.z = layer ? 0x800 : g_ground_height[y + 1][x];
        position.z += layer << 13;
        directions[0] = 0x80;
    } else {
        position.x = x << 8;
        position.y = y * 256 + 128;
        position.z = layer ? 0x800 : g_ground_height[y][x];
        position.z += layer << 13;
        directions[0] = 0xc0;
    }
    GroundMark *mark = (GroundMark *)allocate_flash(sizeof(GroundMark));
    mark = mark ? mark->construct() : 0;
    mark->make_from_entry(entry);
    mark->set_seen_by(players_seeing());
    mark->place_at(&position, directions, 1);
    mark->mark_cell();
    mark->give_up();
}

// The door's tile, from the points of its mesh's slots 0x2e and 0x2f: the last
// of its own, that way, in its four by four
void Building::door_tile(int facing, int *x, int *y, unsigned *side)
{
    Position from(0, 0, 0);
    Position to(0, 0, 0);
    unsigned cells = mesh->turned_footprints[facing];
    int left = cells >> 30;
    int up = cells >> 28 & 3;
    mesh->point_of_slot(0x2e, facing << 6, &from);
    mesh->point_of_slot(0x2f, facing << 6, &to);
    from.x += 128;
    from.y += 128;
    to.x += 128;
    to.y += 128;
    int direction = direction_of((short)to.x - (short)from.x,
                                 (short)to.y - (short)from.y);
    *side = direction;
    if (direction > 0xe0 || direction <= 0x20)
        *side = 0;
    else if (direction <= 0x60)
        *side = 1;
    else if (direction <= 0xa0)
        *side = 2;
    else
        *side = 3;
    *x = ((short)from.x >> 8) + left;
    *y = ((short)from.y >> 8) + up;
    switch (*side) {
    case 0:
        while (*y > 0 && cells & 1 << (15 - (*y - 1) * 4 - *x))
            --*y;
        break;
    case 1:
        while (*x < 3 && cells & 1 << (15 - *y * 4 - (*x + 1)))
            ++*x;
        break;
    case 2:
        while (*y < 3 && cells & 1 << (15 - (*y + 1) * 4 - *x))
            ++*y;
        break;
    case 3:
        while (*x > 0 && cells & 1 << (15 - *y * 4 - (*x - 1)))
            --*x;
        break;
    }
}

// Where a wall is cut in two: after which of its tiles
static __forceinline int cut(int first, int last, int side, int later)
{
    int before = side == 3 || side == 0 ? later == 0 : later != 0;
    if (last == first)
        return before ? first - 1 : first;
    if (last - first == 1)
        return first;
    if (last - first == 2)
        return before ? first : first + 1;
    return first + 1;
}

// One of the two halves of the marks round it, by the side it's on
void Building::FUN_0042b0e0(int later, int side)
{
    int entry = values()->field_130;
    if (entry == -1)
        return;
    int x = position.tile_x();
    int y = position.tile_y();
    int layer = position.layer();
    unsigned cells = mesh->turned_footprints[heading >> 6];
    x -= cells >> 30;
    y -= cells >> 28 & 3;
    unsigned __int64 rows;
    turned_footprint_rows(cells & 0xffff, &rows);
    x--;
    y--;
    int left = 0x7fffffff;
    int top = 0x7fffffff;
    int right = -0x7fffffff;
    int bottom = -0x7fffffff;
    int i;
    int j;
    for (j = 0; j < 6; j++)
        for (i = 0; i < 6; i++)
            if (rows & (unsigned __int64)1 << (45 - j * 8 - i)) {
                if (x + i < left)
                    left = x + i;
                if (x + i > right)
                    right = x + i;
                if (y + j < top)
                    top = y + j;
                if (y + j > bottom)
                    bottom = y + j;
            }
    int column = cut(left, right, side, later);
    int row = cut(top, bottom, side, later);
    for (j = 0; j < 6; j++)
        for (i = 0; i < 6; i++) {
            if (!(rows & (unsigned __int64)1 << (45 - j * 8 - i)))
                continue;
            if (!(rows & (unsigned __int64)1 << (45 - (j - 1) * 8 - i))
                && (side == 0 || (side == 1 && x + i > column) || (side == 3 && x + i <= column)))
                make_side_panel(x + i, y + j, layer, 0, entry);
            if (!(rows & (unsigned __int64)1 << (45 - j * 8 - (i + 1)))
                && (side == 1 || (side == 2 && y + j > row) || (side == 0 && y + j <= row)))
                make_side_panel(x + i, y + j, layer, 1, entry);
            if (!(rows & (unsigned __int64)1 << (45 - (j + 1) * 8 - i))
                && (side == 2 || (side == 1 && x + i > column) || (side == 3 && x + i <= column)))
                make_side_panel(x + i, y + j, layer, 2, entry);
            if (!(rows & (unsigned __int64)1 << (45 - j * 8 - (i - 1)))
                && (side == 3 || (side == 2 && y + j > row) || (side == 0 && y + j <= row)))
                make_side_panel(x + i, y + j, layer, 3, entry);
        }
}

// --- the buildings it carries: where they can be ----------------------------

// The next of those it's to carry put on a tile, or for a builder's
// (ParameterEntry's group kind 3) told to be made there
void Building::FUN_0041df00(int x, int y, int direction)
{
    if (g_parameters.groups.elements[(int)entry_id >> 16].side == 3) {
        if (has_room_to_carry()) {
            left_to_carry++;
            int index = places_to_carry.count;
            places_to_carry.set_size_called(index + 1, -1, 1);
            places_to_carry.elements[index].copy(Position((WORD)x, (WORD)y, 0));
            player_part()->FUN_004ce2e0(this, values()->carried_building_entry, x, y, direction);
            set_changed();
        }
        return;
    }
    if (!has_room_to_carry())
        return;
    Building *building =
        (Building *)make_map_object(values()->carried_building_entry, player_part(), 1);
    if (can_carry_at(building, x, y, position.layer(), 0, 0)) {
        hold(building->carrier, this);
        int entry = building->values()->base_entry;
        if (entry != -1) {
            Building *base = (Building *)make_map_object(entry, player_part(), 1);
            if (field_134)
                field_134->give_up();
            field_134 = base;
            base->set_seen_by(players_seeing());
            Position position((WORD)x, (WORD)y, this->position.layer());
            field_134->FUN_0054b720_s322(building, &position, direction << 6, 1, 0);
            BYTE facing = FUN_0041e210(x, y, field_134->values()->sides);
            field_134->put_at_tile(position.x, position.y, position.z, facing, 1);
        } else {
            hold(field_134, building);
            Building *base = field_134;
            base->set_seen_by(players_seeing());
            Position position((WORD)x, (WORD)y, this->position.layer());
            field_134->put_at_tile(position.x, position.y, position.z,
                                   direction << 6, 1);
        }
    } else if (!building)
        return;
    building->give_up();
}

// The way it faces on a tile beside another
static __forceinline int facing_from(int x, int y, int other_x, int other_y, int first)
{
    if (size_of(x - other_x) == 0) {
        if (y - other_y == 1)
            return 0x80 - first;
        return -first;
    }
    if (x - other_x == 1)
        return 0x40 - first;
    return 0xc0 - first;
}

// The direction to give one on a tile, so that the first of its sides that
// joins is to this or to one it carries; 0 beside neither
int Building::FUN_0041e210(int x, int y, Type_0042b000 sides)
{
    if (sides.bits_0 & 2)
        return 0;
    int first;
    if (sides.sides == 15)
        first = 0;
    else if (sides.sides & 1)
        first = 0;
    else if (sides.sides & 2)
        first = 0x40;
    else
        first = sides.sides & 4 ? 0x80 : 0xc0;
    int at_x = position.tile_x();
    int at_y = position.tile_y();
    unsigned cells = mesh->turned_footprints[heading >> 6];
    int left = at_x - (cells >> 30);
    int top = at_y - (cells >> 28 & 3);
    cells &= 0xffff;
    int cell = 0x8000;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++) {
            if ((cell & cells) && beside(x, y, left + column, top + row))
                return facing_from(x, y, left + column, top + row, first);
            cell >>= 1;
        }
    for (int i = 0; i < carried.count; i++) {
        Building *carried = (Building *)this->carried.elements[i];
        Position place(&carried->position);
        int other_x = place.x >> 8;
        int other_y = place.y >> 8;
        if (beside(x, y, other_x, other_y))
            return facing_from(x, y, other_x, other_y, first);
    }
    return 0;
}

// Whether one it's to carry can be on a tile: 0 no; 3 yes; or what supply_reaches
// says of the building's supply. any: not only a tile that none is to be on
// already; occupied: nor only an empty one
BYTE Building::can_carry_at(Building *building, int x, int y, int layer, int any,
                            int occupied)
{
    int own = position.layer();
    if (layer != own)
        return 0;
    if (own == 0) {
        switch (g_tiles[y][x] & 15) {
        case 0:
        case 2:
        case 4:
        case 7:
            break;
        default:
            return 0;
        }
    } else if (!(g_tiles[y][x] >> (own + 18) & 1))
        return 0;
    if (g_resources[y][x] && own != 1)
        return 0;
    Edges edges(0, 0, 0, 0);
    *(RECT *)&edges = player_part()->get_level()->edges;
    if (((g_tiles[y][x] >> (own * 3 + 12) & 7)
         || own == 0 && (g_tiles[y][x] & 15) == 5) && !occupied)
        return 0;
    if (FUN_0042a240(x, y, own, &edges))
        return 0;
    if (!any)
        for (int i = 0; i < places_to_carry.count; i++)
            if (x == places_to_carry.elements[i].x && y == places_to_carry.elements[i].y)
                return 0;
    if (x < edges.left + 2 || x > edges.right - 3 || y < edges.top + 2 || y > edges.bottom - 3)
        return 0;
    int height;
    float volume;
    if (!can_be_levelled(Edges(x - 1, y - 1, x + 1, y + 1), &player_part()->get_level()->edges,
                         &height, &volume))
        return 0;
    if (!FUN_0041e6e0(x, y, own, height))
        return 0;
    if (!building || building->building_kind == BUILDING_SOLAR_BATTERY
        || building->building_kind == BUILDING_GENERATOR)
        return 3;
    Position position((WORD)x, (WORD)y, own);
    return building->supply_reaches(&position, building->values()->power_needed);
}

// Whether a tile is beside it, one it carries or one it's to carry, with no
// other building too high or low around it
int Building::FUN_0041e6e0(int x, int y, int layer, int height)
{
    int i;
    if (distance_to_footprint(x, y, layer) && !FUN_0041e870(x, y, layer, height))
        return 1;
    int count = carried.count;
    for (i = 0; i < count; i++) {
        Building *carried = (Building *)this->carried.elements[i];
        Position place(&carried->position);
        int at_x = place.x >> 8;
        int at_y = place.y >> 8;
        if (beside(x, y, at_x, at_y) && !FUN_0041e870(x, y, layer, height))
            return 1;
    }
    count = places_to_carry.count;
    for (i = 0; i < count; i++) {
        const Position *place = &places_to_carry.elements[i];
        if (beside(x, y, place->x, place->y) && !FUN_0041e870(x, y, layer, height))
            return 1;
    }
    return 0;
}

// Whether a building on one of the eight tiles around stands over 0x30 higher
// or lower
int Building::FUN_0041e870(int x, int y, int layer, int height)
{
    Held<Building> found(0, 0);
    Level *level = player_part()->get_level();
    int left = x - 1 < level->edges.left ? level->edges.left : x - 1;
    int top = y - 1 < level->edges.top ? level->edges.top : y - 1;
    int right = x + 1 < level->edges.right ? x + 1 : level->edges.right - 1;
    int bottom = y + 1 < level->edges.bottom ? y + 1 : level->edges.bottom - 1;
    for (int at_y = top; at_y <= bottom; at_y++)
        for (int at_x = left; at_x <= right; at_x++) {
            if (at_x == x && at_y == y)
                continue;
            if ((BYTE)(g_tiles[at_y][at_x] >> ((BYTE)layer * 3 + 12) & 7) != 4)
                continue;
            first_object_on(at_x, at_y, layer, (CountedObject **)&found.object);
            if (found.object && IS_A(found.object, OBJECT_BUILDING)) {
                int at = found.object->building_kind == BUILDING_WALL ? found.object->levelled_height
                                                         : found.object->position.z;
                if (size_of(at - height) > 0x30)
                    return 1;
            }
        }
    return 0;
}

// --- where it can stand -----------------------------------------------------

BYTE Building::can_stand_at(const Position *position, int direction, int any)
{
    Position point(0, 0, 0);
    return FUN_00428630(position, direction, any, 0, &point);
}

// Whether a source reaches a tile for it: 3 one does (or it needs none), 2
// none has enough left, 1 none does
BYTE Building::supply_reaches(const Position *position, int needed)
{
    int kind = values()->kind;
    if (kind != BUILDING_POWER_PLANT && kind != BUILDING_SOLAR_POWER_PLANT
        && kind != BUILDING_ENERGY_TRANSMITTER && kind != BUILDING_ENERGY_BATTERY
        && kind != BUILDING_GENERATOR) {
        if (kind == BUILDING_SOLAR_BATTERY)
            return 3;
        if (needed == 0)
            return 3;
    } else if (kind == BUILDING_SOLAR_BATTERY || kind == BUILDING_GENERATOR)
        return 3;
    int any = 0;
    int index = -1;
    Position middle(position->x * 256 + 128, position->y * 256 + 128, 0);
    Held<Building> source(0, 0);
    for (;;) {
        source = next_source_reaching(&index, &middle);
        if (!source.object)
            break;
        any = 1;
        if (values()->kind == BUILDING_ENERGY_BATTERY || values()->kind == BUILDING_POWER_PLANT
            || values()->kind == BUILDING_SOLAR_POWER_PLANT
            || source.object->FUN_0041f9e0(needed))
            return 3;
    }
    if (any)
        return 2;
    if (values()->kind == BUILDING_POWER_PLANT || values()->kind == BUILDING_SOLAR_POWER_PLANT) {
        ObjectArray **buildings = player_part()->get_sources();
        int first = -1;
        int none = *buildings == 0;
        if (!none) {
            if (!((ListSlot *)buildings)->next(&first) && *buildings) {
                (*buildings)->deleting_destructor(1);
                *buildings = 0;
            }
            none = *buildings == 0;
        }
        return none ? 3 : 1;
    }
    return 1;
}

int Building::FUN_00419e10(int x, int y, int layer, int direction)
{
    set_footprint_tiles(0, -1, -1, -1, -1);
    PlacedObject::own_put_at_tile(x, y, layer, direction, 3);
    level_ground_at(x, y, layer, direction, 0);
    set_footprint_tiles(4, -1, -1, -1, -1);
    return 1;
}

// The points before its two doors, as tiles: x and y of each, or -1
void Building::door_points(int x, int y, int facing, int *inside_x, int *inside_y,
                           int *outside_x, int *outside_y)
{
    Position offset(0, 0, 0);
    *outside_y = -1;
    *outside_x = -1;
    *inside_y = -1;
    *inside_x = -1;
    Position middle(x * 256 + 128, y * 256 + 128, 0);
    if (building_kind == BUILDING_FACTORY || building_kind == BUILDING_FACTORY_LC
        || building_kind == BUILDING_BASE || building_kind == BUILDING_WATER_BASE
        || building_kind == BUILDING_TELEPORT || building_kind == BUILDING_TUNNEL_ENTRANCE
        || building_kind == BUILDING_RECYCLE_CENTER) {
        mesh->point_of_slot(0x2f, facing, &offset);
        if (offset.x != 0x8000) {
            *inside_x = (WORD)(offset.x + middle.x) >> 8;
            *inside_y = (WORD)(offset.y + middle.y) >> 8;
        }
    } else if (building_kind == BUILDING_TRANSPORT_CENTER) {
        mesh->point_of_slot(0x30, facing, &offset);
        if (offset.x != 0x8000) {
            *inside_x = (WORD)(offset.x + middle.x) >> 8;
            *inside_y = (WORD)(offset.y + middle.y) >> 8;
        }
    } else if (building_kind == BUILDING_MINE || building_kind == BUILDING_MINE_LC
        || building_kind == BUILDING_MINE_TRANSPORT_LC || building_kind == BUILDING_REFINERY
        || building_kind == BUILDING_RESOURCE_TRANSPORT_BASE) {
        if (values()->field_f4 & 0x31) {
            mesh->point_of_slot(0x14, facing, &offset);
            if (offset.x != 0x8000) {
                *inside_x = (WORD)(offset.x + middle.x) >> 8;
                *inside_y = (WORD)(offset.y + middle.y) >> 8;
            }
            mesh->point_of_slot(0x15, facing, &offset);
            if (offset.x != 0x8000) {
                *outside_x = (WORD)(offset.x + middle.x) >> 8;
                *outside_y = (WORD)(offset.y + middle.y) >> 8;
            }
        }
    }
}
