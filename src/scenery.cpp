// What stands on the map without being a unit (Scenery, kind 0x201,
// src/effects.h): walls, bridges and the rest, told apart by the bits of
// their entry's value 0x54; the artefacts and the mines derive from it.
// How it's put on its tiles and taken off them, and how walls join.
#include <windows.h>
#include "effects.h"
#include "vehicle.h"
#include "building.h"
#include "lists.h"
#include "params.h"
#include "player.h"
#include "serial.h"
#include "objectkind.h"

// Of the entry's value 0x54; the rest of it says what it's shown as
enum {
    WALL = 2,                           // joins those beside it
    LEAVES_PUFFS = 0x80,
    BRIDGE = 0x100,
    BROKEN_BRIDGE = 0x200,
    NOT_THERE = 0x8000                  // its tiles stay free
};

extern "C" Level *g_current_level;              // the current level
extern "C" DWORD g_tiles[256][256];             // by tile, y first: what's there
extern "C" WORD g_ground_height[256][256];      // the ground's height,
extern "C" WORD DAT_0095c8b8[2][256][256];      // by layer that of what's on it,
extern "C" WORD g_water_height[256][256];       // and the water's in the low 13 bits
extern "C" BYTE DAT_00a672fc[256];              // random numbers
extern "C" WORD DAT_0073a894;                   // the kinds of ground with water, by bit

extern "C" int __stdcall FUN_0056a730(unsigned a, unsigned x, unsigned y, unsigned layer);
extern "C" int __stdcall FUN_00561e90(Position *position);
extern "C" void __stdcall FUN_005499b0(int x, int y, int layer, CountedObject **out);
extern "C" void *__stdcall allocate_effect(unsigned size);

// The cells of a footprint, turned, and the rectangle around them, of a
// place (src/unitroot.cpp)
extern "C" void __stdcall FUN_0054a2d0(unsigned bits, unsigned __int64 *rows);
extern "C" void __stdcall edges_of_bits(unsigned __int64 bits, int x, int y, RECT *edges);

// --- made, saved ------------------------------------------------------------

Scenery *Scenery::construct()
{
    PlacedObject::construct();
    set_vftable(this, &vftable);
    field_68 = 0xff;
    return this;
}

Scenery *Scenery::FUN_004bdb00(unsigned flags)
{
    set_vftable(this, &vftable);
    PlacedObject::destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

void Scenery::destruct()
{
    set_vftable(this, &vftable);
    PlacedObject::destruct();
}

int Scenery::FUN_004bdb40(Stream *stream)
{
    if (!FUN_005469b0(stream))
        return 0;
    read_value(stream, field_68);
    return 1;
}

int Scenery::FUN_004bdb80(Stream *stream)
{
    if (!FUN_00546ac0(stream))
        return 0;
    write_value(stream, field_68);
    return 1;
}

void Scenery::FUN_004bdbc0()
{
    PlacedObject::FUN_00546bc0();
    if (flags & 4) {
        FUN_00547380(4, -1, -1, -1, -1);
        FUN_005474c0();
    }
}

// Whether its footprint is one tile, by the bit it is; and who sees it: no
// one yet of some kinds
int Scenery::FUN_004bdbf0(unsigned entry)
{
    if (!PlacedObject::FUN_00546620(entry))
        return 0;
    int one;
    switch (mesh->turned_footprints[0] & 0xffff) {
    case 1:
    case 2:
    case 4:
    case 8:
    case 0x10:
    case 0x20:
    case 0x40:
    case 0x80:
    case 0x100:
    case 0x200:
    case 0x400:
    case 0x800:
    case 0x1000:
    case 0x2000:
    case 0x4000:
    case 0x8000:
        one = 1;
        break;
    default:
        one = 0;
        break;
    }
    field_54 = one;
    switch (entry_values[0x54 / 4] & ~NOT_THERE) {
    case 2:
    case 4:
    case 0x20:
    case 0x80:
    case 0x800:
        seen_by = 0;
        break;
    case 1:
    case 8:
    case 0x10:
    case 0x40:
    case 0x100:
    case 0x200:
    case 0x400:
    case 0x402:
        seen_by = 0xffff;
        break;
    default:
        seen_by = 0xffff;
        break;
    }
    return 1;
}

void Scenery::FUN_004bdd90()
{
    PlacedObject::FUN_00546730();
}

// --- small ones -------------------------------------------------------------

int Scenery::FUN_004be020()
{
    return !(entry_values[0x54 / 4] & NOT_THERE);
}

static __forceinline int shown_as(const DWORD *values)
{
    switch (values[0x54 / 4] & ~NOT_THERE) {
    case 2:
    case 4:
    case 0x402:
        return 0x80;
    case 8:
        return 0x70;
    case 0x10:
        return 0x60;
    case 1:
    case 0x20:
    case 0x80:
    case 0x100:
    case 0x200:
    case 0x400:
    case 0x800:
        return 0x50;
    default:
        return 0x50;
    }
}

int Scenery::FUN_004be030()
{
    return shown_as(entry_values);
}

int PlacedObject::FUN_004be0c0(int a)
{
    return 1;
}

int Scenery::FUN_004be4b0(int x, int y, int layer, int facing)
{
    FUN_00547380(0, -1, -1, -1, -1);
    FUN_0049bd80(x, y, layer, facing, 3);
    return 1;
}

void Scenery::FUN_004be4f0()
{
    if (!(entry_values[0x54 / 4] & BRIDGE)) {
        if (!(entry_values[0x54 / 4] & NOT_THERE))
            PlacedObject::FUN_00547570();
    } else
        FUN_004c0710();
}

// A bridge's part put at a tile, so high
int Scenery::FUN_004be510(int x, int y, int facing, WORD height, BYTE kind)
{
    field_68 = kind;
    FUN_005466c0(x, y, 0, facing, 1);
    position.z = height;
    FUN_004be560(4, x, y, facing);
    FUN_004c0400();
    return 1;
}

// --- put on the map and taken off -------------------------------------------

// A number from the table for a pair, and for a third
static __forceinline BYTE RANDOM(int a, int b) { return DAT_00a672fc[(a * b + a + b) % 256]; }
static __forceinline BYTE RANDOM_3(int a, int b, int c)
{
    return DAT_00a672fc[(a * b * c + a * b + a * c + b * c + a + b + c) % 255];
}

// At a tile. What differs from one to the next is chosen by the tile, the
// same each time, as its entry's value 0x50 says: 1 tilted as the ground, 4 how
// it's turned, 0x30 lower by up to a part of its height, 0x300 off the
// tile's middle
int Scenery::put_on_map(int x, int y, unsigned layer, int facing, int a)
{
    FUN_005466c0(x, y, layer, facing, a);
    position.z = (layer << 13) + (layer == 0 ? g_ground_height[y][x] : 0x800);
    if (a & 1)
        FUN_00547380(4, -1, -1, -1, -1);
    if (entry_values[0x54 / 4] & WALL)
        FUN_004bf850();
    if (entry_values[0x50 / 4] & 4)
        heading = RANDOM(x, y);
    unsigned bits = entry_values[0x50 / 4] & 0x300;
    if (bits) {
        int most;
        switch (bits) {
        case 0x100:
            most = 0x10;
            break;
        case 0x200:
            most = 0x20;
            break;
        case 0x300:
            most = 0x40;
            break;
        }
        position.x += RANDOM(x, y) * most * 2 / 255 - most;
        position.y += RANDOM_3(x, y, position.x & 0xff) * most * 2 / 255 - most;
    }
    FUN_00561e90(&position);
    bits = entry_values[0x50 / 4] & 0x30;
    if (bits) {
        int most = (WORD)mesh->footprint_heights[0];
        switch (bits) {
        case 0x10:
            most /= 10;
            break;
        case 0x20:
            most /= 3;
            break;
        case 0x30:
            most /= 2;
            break;
        }
        int height = position.z - RANDOM_3(x, y, position.z & 0xff) * most / 255;
        if (height >= 0)
            position.z = height;
    }
    if (entry_values[0x50 / 4] == 1)
        settle_on_ground(&position, &heading, 1, 0);
    if ((entry_values[0x54 / 4] & LEAVES_PUFFS) && entry_values[0x24 / 4] != -1) {
        Position position(this->position.x, this->position.y, this->position.z);
        Position slot(0, 0, 0);
        mesh->FUN_005f0030(0x1c, heading, &slot);
        position.add(slot);
        PuffSource *puffs = (PuffSource *)allocate_effect(sizeof *puffs);
        puffs = puffs ? puffs->construct() : 0;
        puffs->make_from_entry(entry_values[0x24 / 4]);
        puffs->set_seen_by(FUN_00477df0());
        puffs->place_at(&position, &heading, 1);
        let_go(puffs);
    }
    return 1;
}

// The kind of ground a vehicle is on: 15 a tunnel, 0 a dug one
static __forceinline int ground_at(int x, int y, unsigned layer)
{
    const DWORD &tile = g_tiles[y][x];
    if (layer)
        return tile >> (layer + 0x12) & 1 ? 0 : 15;
    return tile & 0xf;
}

// Taken away: with a bridge goes the vehicle on it, or stepping to it, unless
// it swims
void Scenery::FUN_004bdda0(int a)
{
    references++;
    int on = 0;
    if (flags & 4)
        on = 1;
    PlacedObject::FUN_005467b0(a);
    if (on)
        FUN_00547380(0, -1, -1, -1, -1);
    if (entry_values[0x54 / 4] & BRIDGE) {
        CActive *found = 0;
        unsigned layer = position.z >> 13;
        int y = high_byte(position.y);
        int x = high_byte(position.x);
        FUN_005499b0(x, y, layer, (CountedObject **)&found);
        if (!found) {
            CActive *other = found;
            for (int row = y - 1; row <= y + 1; row++) {
                if (found)
                    break;
                for (int column = x - 1; column <= x + 1; column++) {
                    FUN_005499b0(column, row, layer, (CountedObject **)&other);
                    if (other && (other->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE
                        && ((Vehicle *)other)->FUN_004b2c10(x, y, layer)) {
                        hold(found, other);
                        break;
                    }
                }
            }
            let_go(other);
        }
        if (found) {
            if ((found->class_bits() & OBJECT_VEHICLE) == OBJECT_VEHICLE
                && !((found->entry_values[0x98 / 4] >> 3 & 7) == 1
                     && (DAT_0073a894 & 1 << ground_at(x, y, layer))))
                found->FUN_0054a1c0(&position, 0, 0x7fff, 3);
            let_go(found);
        }
    }
    give_up();
}

// A tile's height as the bridges have it, the ground's or the water's
static __forceinline int surface(int x, int y)
{
    int water = g_water_height[y][x] & 0x1fff;
    int ground = g_ground_height[y][x];
    return ground >= water ? ground : water;
}

// The rectangle around a tile, to be shown again
static __forceinline void show_around(int x, int y)
{
    RECT around;
    around.left = x - 1;
    around.top = y - 1;
    around.right = x + 2;
    around.bottom = y + 2;
    g_current_level->ground_changed(&around, 0);
}

void Scenery::FUN_004be560(int what, int x, int y, int facing)
{
    if (what == 0) {
        WORD water = g_water_height[y][x] & 0x1fff;
        DWORD &tile = g_tiles[y][x];
        if (water > g_ground_height[y][x]) {
            g_tiles[y][x] = tile & ~7 | 8;
            if (g_map_level == g_current_level)
                FUN_0056a730(1, x, y, 0);
        } else {
            g_tiles[y][x] = tile & ~0xf;
            if (g_map_level == g_current_level)
                FUN_0056a730(1, x, y, 0);
        }
        DAT_0095c8b8[0][y][x] = g_ground_height[y][x];
        FUN_0054be60(0, x, y, position.z - surface(x, y));
        FUN_00547ad0(shown_as(entry_values), x, y, 0, 0);
    } else {
        g_tiles[y][x] = g_tiles[y][x] & ~0xa | 5;
        if (g_map_level == g_current_level)
            FUN_0056a730(1, x, y, 0);
        DAT_0095c8b8[0][y][x] = position.z;
        FUN_0054be60(1, x, y, position.z - surface(x, y));
        FUN_00547ad0(shown_as(entry_values), x, y, 0, 1);
    }
    show_around(x, y);
}

void Scenery::FUN_004be810(int what, int x, int y, int facing)
{
    PlacedObject::FUN_00547380(what, x, y, 0, facing);
    if (what == 0) {
        DAT_0095c8b8[0][y][x] = g_ground_height[y][x];
        FUN_00547ad0(shown_as(entry_values), x, y, 0, 0);
    } else {
        DAT_0095c8b8[0][y][x] = position.z;
        FUN_00547ad0(shown_as(entry_values), x, y, 0, 1);
    }
    show_around(x, y);
}

// The height of a cell of a mesh's footprint, turned
static __forceinline WORD cell_height(const Mesh *mesh, int turned, int column, int row)
{
    switch (turned) {
    default:
        return mesh->footprint_heights[15 - row * 4 - column];
    case 2:
        return mesh->footprint_heights[12 - column * 4 + row];
    case 1:
        return mesh->footprint_heights[row * 4 + column];
    case 0:
        return mesh->footprint_heights[column * 4 + 3 - row];
    }
}

void Scenery::occupy_tiles(int what, int x, int y, int layer, int facing)
{
    if (entry_values[0x54 / 4] & BRIDGE) {
        if (layer == -1 || y == -1 || x == -1) {
            x = high_byte(position.x);
            y = high_byte(position.y);
        }
        if (facing == -1)
            facing = heading;
        FUN_004be560(what, x, y, facing);
        return;
    }
    if (entry_values[0x54 / 4] & BROKEN_BRIDGE) {
        if (layer == -1 || y == -1 || x == -1) {
            x = high_byte(position.x);
            y = high_byte(position.y);
        }
        if (facing == -1)
            facing = heading;
        FUN_004be810(what, x, y, facing);
        return;
    }
    if (layer == -1 || y == -1 || x == -1) {
        x = high_byte(position.x);
        y = high_byte(position.y);
        layer = position.z >> 13;
    }
    if (facing == -1)
        facing = heading;
    DWORD footprint = FUN_00546c20(facing);
    int left = footprint >> 30;
    int top = footprint >> 28 & 3;
    footprint &= 0xffff;
    int shown = shown_as(entry_values);
    if (field_54) {
        if (!(entry_values[0x54 / 4] & NOT_THERE))
            FUN_0054bcf0(what, x, y, layer, (WORD)mesh->footprint_heights[0]);
        FUN_00547ad0(shown, x, y, layer, what != 0);
    } else {
        int cell = 0x8000;
        if (what == 0) {
            for (int row = 0; row < 4; row++)
                for (int column = 0; column < 4; column++) {
                    if (footprint & cell) {
                        if (!(entry_values[0x54 / 4] & NOT_THERE))
                            FUN_0054bcf0(0, column - left + x, row - top + y, layer,
                                         cell_height(mesh, facing >> 6, column, row));
                        FUN_00547ad0(shown, column - left + x, row - top + y, layer, 0);
                    }
                    cell >>= 1;
                }
        } else {
            for (int row = 0; row < 4; row++)
                for (int column = 0; column < 4; column++) {
                    if (footprint & cell) {
                        if (!(entry_values[0x54 / 4] & NOT_THERE))
                            FUN_0054bcf0(what, column - left + x, row - top + y, layer,
                                         cell_height(mesh, facing >> 6, column, row));
                        FUN_00547ad0(shown, column - left + x, row - top + y, layer, 1);
                    }
                    cell >>= 1;
                }
        }
    }
    if (!(entry_values[0x54 / 4] & NOT_THERE)) {
        unsigned __int64 rows;
        RECT edges;
        edges.left = 0;
        edges.top = 0;
        edges.right = 0;
        edges.bottom = 0;
        FUN_0054a2d0(footprint, &rows);
        edges_of_bits(rows, x - left - 1, y - top - 1, &edges);
        edges.left--;
        edges.top--;
        edges.right++;
        edges.bottom++;
        g_current_level->ground_changed(&edges, layer);
    }
}

void Scenery::FUN_004bee90(int a)
{
    int x = high_byte(position.x);
    int y = high_byte(position.y);
    int layer = position.z >> 13;
    int shown = shown_as(entry_values);
    if (field_54) {
        FUN_00547ad0(shown, x, y, layer, a);
        return;
    }
    DWORD footprint = FUN_00546c20(heading);
    int left = footprint >> 30;
    int top = footprint >> 28 & 3;
    footprint &= 0xffff;
    unsigned cell = 0x8000;
    for (int row = 0; row < 4; row++)
        for (int column = 0; column < 4; column++) {
            if (cell & footprint)
                FUN_00547ad0(shown, column - left + x, row - top + y, layer, a);
            cell >>= 1;
        }
}

// What its entry says it leaves where it was: a bridge leaves a broken one,
// whatever stands under it is hit as well
MapObject *Scenery::FUN_004bf000(int amount, int kinds)
{
    const DWORD *values = entry_values;
    if (!(values[0x54 / 4] & (BRIDGE | BROKEN_BRIDGE)))
        return MapObject::FUN_00477b80(amount, kinds);
    if (values[0x34 / 4] != -1) {
        MapObject *left = make_map_object(values[0x34 / 4], player_part(), 1);
        ((PlacedObject *)left)->set_seen_by(FUN_00477df0());
        if ((left->class_bits() & OBJECT_SCENERY) == OBJECT_SCENERY) {
            Scenery *broken = (Scenery *)left;
            int height = position.z;
            int facing = heading;
            int y = high_byte(position.y);
            int x = high_byte(position.x);
            broken->PlacedObject::FUN_005466c0(x, y, 0, facing, 1);
            broken->position.z = height;
            broken->FUN_004be810(4, x, y, facing);
            if (amount > 0)
                broken->FUN_0054a1c0(&position, 0, amount, kinds);
        } else if ((left->class_bits() & 0x40401) == 0x40401)
            ((Class_00730438 *)left)->FUN_00462650(&position, (const Angles *)&heading);
        else
            left->place_at(&position, &heading, 1);
        let_go(left);
        return left;
    }
    return 0;
}

// --- its mesh's slots -------------------------------------------------------

static __forceinline int size(int value) { return value < 0 ? -value : value; }

// How far, the shorter side counted half
static __forceinline int distance(int across, int down)
{
    return across < down ? across / 2 + down : down / 2 + across;
}

int Scenery::FUN_004bf160(const Position *from, Position *out)
{
    Position slot(0, 0, 0);
    int found = 0;
    int nearest = 0x7fffffff;
    for (int i = 0; i < 4; i++) {
        mesh->FUN_005f0030(i + 0x18, heading, &slot);
        if (slot.x == 0x8000)
            continue;
        Position position(this->position.x, this->position.y, this->position.z);
        position.add(slot);
        int down = size(from->y - position.y);
        int across = size(from->x - position.x);
        int far_ = distance(across, down);
        if (far_ < nearest) {
            nearest = far_;
            found = i;
            out->copy(position);
        }
    }
    return found;
}

int Scenery::FUN_004bf260(const Position *from, Position *out)
{
    Position slot(0, 0, 0);
    int found = 0;
    int nearest = 0x7fffffff;
    for (int i = 0; i < 4; i++) {
        mesh->FUN_005f0030(i + 0x1c, heading, &slot);
        Position position(this->position.x, this->position.y, this->position.z);
        position.add(slot);
        int down = size(from->y - position.y);
        int across = size(from->x - position.x);
        int far_ = distance(across, down);
        if (far_ < nearest) {
            nearest = far_;
            found = i;
            out->copy(position);
        }
    }
    return found;
}

// --- walls ------------------------------------------------------------------

// The wall's piece and how it's turned, in quarters, by the sides it joins at:
// 1 the one above, 2 on the right, 4 below, 8 on the left
extern "C" const int DAT_00732d60[16];
extern "C" const int DAT_00732da0[16];
// The sides a piece joins at, by how it's turned
extern "C" const BYTE DAT_007464dc[4][6];

// The cells of the grid, 4 tiles wide, a tile and those beside it are in
static __forceinline void cells_around(int tile, int first, int end, int &from, int &to)
{
    if ((tile & 3) == 0) {
        from = (tile >> 2) - 1;
        if (from < first >> 2)
            from++;
        to = tile >> 2;
    } else if ((tile & 3) == 3) {
        from = tile >> 2;
        to = (tile >> 2) + 1;
        if (to >= end >> 2)
            to--;
    } else
        from = to = tile >> 2;
}

// The tile an object is on
struct Tile {
    WORD x, y;

    __forceinline Tile(const Position &position)
    {
        x = position.x;
        y = position.y;
        x = x >> 8;
        y = y >> 8;
    }
};

// The sides there are walls at beside a tile
extern "C" BYTE __stdcall FUN_004bf360(int x, int y)
{
    MapObject *object = 0;
    BYTE sides = 0;
    int left, right, top, bottom;
    RECT edges = g_current_level->edges;
    cells_around(x, edges.left, edges.right, left, right);
    cells_around(y, edges.top, edges.bottom, top, bottom);
    for (int row = top; row <= bottom; row++)
        for (int column = left; column <= right; column++) {
            CellArray *&cell = g_cells[row * GRID_WIDTH + column];
            int i = -1;
            while (List<Inline>::next_live(cell, i)) {
                MapObject *last = object;
                object = (MapObject *)((MapObject *)
                    cell->elements[i])->vehicle();
                if (object)
                    object->references++;
                let_go(last);
                if ((object->class_bits() & OBJECT_SCENERY) == OBJECT_SCENERY
                    && (object->entry_values[0x54 / 4] & WALL)) {
                    Tile tile(object->position);
                    int across = x - tile.x;
                    if (across == 0) {
                        if (y - tile.y == 1)
                            sides |= 1;
                        else if (y - tile.y == -1)
                            sides |= 4;
                    }
                    if (y - tile.y == 0) {
                        if (x - tile.x == 1)
                            sides |= 8;
                        else if (x - tile.x == -1)
                            sides |= 2;
                    }
                }
            }
        }
    let_go(object);
    return sides;
}

// For one about to be built: the piece a wall is at a tile, joining the walls
// beside it and the next one (-1 for none), and how it's turned
extern "C" void __stdcall FUN_004bf670(int entry, int x, int y, int next_x, int next_y,
                                       int *piece, int *facing)
{
    if (!(entry_values(entry)[0x54 / 4].word & WALL)) {
        *piece = 0;
        *facing = 0;
        return;
    }
    BYTE sides = FUN_004bf360(x, y);
    if (next_x != -1 && next_y != -1) {
        if (x - next_x == 0) {
            if (y - next_y == 1)
                sides |= 1;
            else if (y - next_y == -1)
                sides |= 4;
        }
        if (y - next_y == 0) {
            if (x - next_x == 1)
                sides |= 8;
            else if (x - next_x == -1)
                sides |= 2;
        }
    }
    *piece = DAT_00732d60[sides];
    *facing = DAT_00732da0[sides] << 6;
}

void Scenery::FUN_004bf750()
{
    int turned = 0;
    int x = high_byte(position.x);
    int y = high_byte(position.y);
    BYTE now = DAT_007464dc[heading >> 6][entry_id & 0xffff];
    BYTE sides = FUN_004bf360(x, y) | now;
    if (sides == now)
        return;
    int piece = DAT_00732d60[sides];
    int facing = DAT_00732da0[sides] << 6;
    if (facing != heading) {
        heading = facing;
        turned = 1;
    }
    if (piece != (int)(entry_id & 0xffff)) {
        int entry = (entry_id & 0xffff0000) + piece;
        ParameterValue *values = ::entry_values(entry);
        if (!values)
            return;
        entry_id = entry;
        entry_values = (DWORD *)values;
        Mesh *mesh = load_mesh(values[1].text);
        if (!mesh)
            return;
        if (this->mesh)
            this->mesh->release_reference();
        this->mesh = mesh;
        FUN_004bf850();
    } else if (turned)
        FUN_004bf850();
}

void Scenery::FUN_004bf850()
{
    MapObject *object = 0;
    int x = high_byte(position.x);
    int y = high_byte(position.y);
    int left, right, top, bottom;
    RECT edges = g_current_level->edges;
    cells_around(x, edges.left, edges.right, left, right);
    cells_around(y, edges.top, edges.bottom, top, bottom);
    for (int row = top; row <= bottom; row++)
        for (int column = left; column <= right; column++) {
            CellArray *&cell = g_cells[row * GRID_WIDTH + column];
            int i = -1;
            while (List<ByDestructor>::next_live(cell, i)) {
                MapObject *last = object;
                object = (MapObject *)((MapObject *)
                    cell->elements[i])->vehicle();
                if (object)
                    object->references++;
                let_go(last);
                if ((object->class_bits() & OBJECT_SCENERY) == OBJECT_SCENERY
                    && object != this && (object->entry_values[0x54 / 4] & WALL)) {
                    Tile tile(object->position);
                    int across = x - tile.x;
                    if ((across == 0 && (y - tile.y == 1 || y - tile.y == -1))
                        || (y - tile.y == 0 && (x - tile.x == 1 || x - tile.x == -1)))
                        ((Scenery *)object)->FUN_004bf750();
                }
            }
        }
    let_go(object);
}

// --- where a vehicle docks --------------------------------------------------

// Whether a place is where one docks: on it, and then how high it is there, or
// beside it, at either end, and which way it's to turn
int Scenery::FUN_004bfe60(const Position *place, int on, int *facing, int *height)
{
    if (on) {
        if (!((place->x ^ position.x) & ~0xff)
            && !((place->y ^ position.y) & ~0xff)
            && !((place->z ^ position.z) & 0xe000)) {
            *facing = heading;
            *height = DAT_0095c8b8[position.z >> 13][high_byte(position.y)]
                                  [high_byte(position.x)] + 0x20;
            return 1;
        }
    } else {
        switch (heading >> 6) {
        case 0:
        case 2:
            if (!((position.x ^ place->x) & ~0xff)
                && size((high_byte(place->y)) - (high_byte(position.y))) == 1
                && !((place->z ^ position.z) & 0xe000)) {
                *facing = (place->y & ~0xff) < (position.y & ~0xff) ? 0 : 0x80;
                return 1;
            }
            break;
        case 1:
        case 3:
            if (size((high_byte(place->x)) - (high_byte(position.x))) == 1
                && !((place->y ^ position.y) & ~0xff)
                && !((place->z ^ position.z) & 0xe000)) {
                *facing = (place->x & ~0xff) < (position.x & ~0xff) ? 0xc0 : 0x40;
                return 1;
            }
            break;
        }
    }
    return 0;
}

// The place at a tile, put together
static __forceinline void place_at(Position *place, int x, int y, const WORD &height)
{
    place->x = x << 8;
    place->y = y << 8;
    place->z = height;
}

// Where a vehicle is to go to dock, and which way it's to turn there: on it,
// or beside it, the end in front if it's free and can be stood on, or else the
// one behind, or one there's only a vehicle on; 0 if neither will do
int Scenery::FUN_004bfb40(Position *place, int on, int *facing)
{
    if (on) {
        *facing = heading;
        place->copy(position);
        return 1;
    }
    int x = high_byte(position.x);
    int y = high_byte(position.y);
    int layer = position.z >> 13;
    int front_x = 0, front_y = 0, back_x = 0, back_y = 0;
    switch (heading >> 6) {
    case 0:
        front_x = x;
        front_y = y - 1;
        back_x = x;
        back_y = y + 1;
        break;
    case 2:
        front_x = x;
        front_y = y + 1;
        back_x = x;
        back_y = y - 1;
        break;
    case 1:
        front_x = x + 1;
        front_y = y;
        back_x = x - 1;
        back_y = y;
        break;
    case 3:
        front_x = x - 1;
        front_y = y;
        back_x = x + 1;
        back_y = y;
        break;
    }
    if (occupant(front_x, front_y, layer) == 0
        && ((WORD)DAT_0073a890 & 1 << ground(g_tiles[front_y][front_x], layer))) {
        ::place_at(place, front_x, front_y, position.z);
        *facing = heading & ~0x1f;
        return 1;
    }
    if (occupant(back_x, back_y, layer) == 0
        && ((WORD)DAT_0073a890 & 1 << ground(g_tiles[back_y][back_x], layer))) {
        ::place_at(place, back_x, back_y, position.z);
        {
        BYTE turned = heading + 0x80;
        *facing = turned & ~0x1f;
    }
        return 1;
    }
    if (occupant(front_x, front_y, layer) != 4
        && ((WORD)DAT_0073a890 & 1 << ground(g_tiles[front_y][front_x], layer))) {
        ::place_at(place, front_x, front_y, position.z);
        *facing = heading & ~0x1f;
        return 1;
    }
    if (occupant(back_x, back_y, layer) != 4
        && ((WORD)DAT_0073a890 & 1 << ground(g_tiles[back_y][back_x], layer))) {
        ::place_at(place, back_x, back_y, position.z);
        {
        BYTE turned = heading + 0x80;
        *facing = turned & ~0x1f;
    }
        return 1;
    }
    ::place_at(place, back_x, back_y, position.z);
    {
        BYTE turned = heading + 0x80;
        *facing = turned & ~0x1f;
    }
    return 0;
}
