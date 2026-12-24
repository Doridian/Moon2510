// A level's own functions (Level): its points by number, its
// light, its weather, the heights at a position, and its tick.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "mission.h"
#include "lists.h"

// By grid cell, how much it rains or snows there (src/weather.cpp)
extern "C" BYTE DAT_0078b09c[GRID_WIDTH][GRID_WIDTH];

// The tile set, in the low byte
extern "C" DWORD DAT_0078b098;

// By tile set, the light at night and what it is by day
extern "C" int DAT_0073a8d0[8][2];

// Makes what's in one of the level's +0x190 records (the last argument -1)
extern "C" int __stdcall FUN_00416680(int id, int b, int c, int d, int e, int f, int g);

void Level::FUN_0055d300(Player *player)
{
    mission->FUN_00590430(player);
}

void Level::FUN_0055d320(Player *player)
{
    mission->FUN_00590480(player);
}

void Level::FUN_00561440()
{
    mission->FUN_005903d0();
}

void Level::FUN_00561450()
{
    mission->FUN_005903b0();
}

// The position put on the ground, at the height between the four corners of
// its tile; the tunnels' floor is at 0x800. The height, without the layer's bits
extern "C" int __stdcall FUN_00561e90(Position *position)
{
    int x = position->x, y = position->y;
    WORD z = position->z;
    int tile_x = position->tile_x(), tile_y = position->tile_y(), layer = position->layer();
    int a, b, c, d;
    if (layer == 0) {
        a = g_ground_height[tile_y][tile_x];
        b = g_ground_height[tile_y][tile_x + 1];
        c = g_ground_height[tile_y + 1][tile_x + 1];
        d = g_ground_height[tile_y + 1][tile_x];
    } else {
        a = 0x800;
        b = 0x800;
        c = 0x800;
        d = 0x800;
    }
    int dx = x & 0xff, dy = y & 0xff;
    int top = a * (0x100 - dx) + b * dx;
    int bottom = d * (0x100 - dx) + c * dx;
    int height = (top * (0x100 - dy) + bottom * dy) / 0x10000;
    position->z = (z & 0xe000) | height;
    return height;
}

// And on the water
extern "C" int __stdcall FUN_00561f70(Position *position)
{
    unsigned x = position->x, y = position->y;
    unsigned tile_x = x >> 8, tile_y = y >> 8;
    int heights[4];
    heights[0] = g_water_height[tile_y][tile_x] & 0x1fff;
    heights[1] = g_water_height[tile_y][tile_x + 1] & 0x1fff;
    heights[2] = g_water_height[tile_y + 1][tile_x + 1] & 0x1fff;
    heights[3] = g_water_height[tile_y + 1][tile_x] & 0x1fff;
    int dx = x & 0xff, dy = y & 0xff;
    int top = heights[0] * (0x100 - dx) + heights[1] * dx;
    int bottom = heights[3] * (0x100 - dx) + heights[2] * dx;
    int height = (top * (0x100 - dy) + bottom * dy) / 0x10000;
    position->z = height;
    return height;
}

// Objects destroyed, the last first
extern "C" void __stdcall FUN_00562860(CountedObject **objects, int count)
{
    while (--count >= 0) {
        if (objects[count])
            objects[count]->deleting_destructor(1);
    }
}

int Level::FUN_00562890(unsigned point, int *x, int *y, unsigned *z, WORD *w)
{
    unsigned value;
    if (!points.lookup(point, value))
        return 0;
    *x = (value & 0xff) + edges.left;
    *y = (value >> 8 & 0xff) + edges.top;
    *z = value >> 16 & 1;
    *w = value >> 17 & 0x8fff;
    return 1;
}

void Level::FUN_00562920(unsigned point, int x, int y, int z, WORD w)
{
    unsigned value = (x - edges.left) | (y - edges.top) << 8 | (z ? 0x10000 : 0) | w << 17;
    points.at(point) = value;
}

Class_0073a978::Entry *Level::FUN_00562a70()
{
    return points.field_c == 0 ? 0 : (Class_0073a978::Entry *)-1;
}

Class_0073a978::Entry *Level::FUN_00562a80(Class_0073a978::Entry *position,
                                           unsigned *point, int *x, int *y, unsigned *z,
                                           WORD *w)
{
    unsigned value;
    position = points.next(position, *point, value);
    *x = (value & 0xff) + edges.left;
    *y = (value >> 8 & 0xff) + edges.top;
    *z = value >> 16 & 1;
    *w = value >> 17 & 0x8fff;
    return position;
}

void Level::FUN_00567ee0(int x, int y, int radius, int grow, int stay, int fade, int g)
{
    weather.FUN_0056e270(x, y, radius, grow, stay, fade, g, -1);
}

void Level::FUN_00567f10(int x, int y, int radius, int grow, int stay, int fade, int g)
{
    weather.FUN_0056e3f0(x, y, radius, grow, stay, fade, g);
}

void Level::FUN_00567f40(int x, int y, int radius, int grow, int stay, int fade, int g,
                         int h)
{
    weather.FUN_0056e550(x, y, radius, grow, stay, fade, g, h, -1);
}

void Level::FUN_00567f80(int x, int y, int radius, int grow, int stay, int fade, int g,
                         int h, int i)
{
    weather.FUN_0056e6a0(x, y, radius, grow, stay, fade, g, h, i);
}

void Level::FUN_00567fc0(int x, int y, int radius, int grow, int stay, int fade, int g,
                         int h, int i, int j)
{
    weather.FUN_0056e710(x, y, radius, grow, stay, fade, g, h, i, j);
}

void Level::FUN_00568000(int grow, int stay, int fade, int strength, int direction)
{
    weather.FUN_0056e910(grow, stay, fade, strength, direction);
}

void Level::FUN_00568030(int x, int y)
{
    weather.FUN_0056ea30(x, y);
}

void Level::FUN_00568050(int x, int y, int strength)
{
    weather.FUN_0056ec00(x, y, strength);
}

void Level::FUN_00568070(int x, int y, int strength)
{
    weather.FUN_0056ec80(x, y, strength);
}

void Level::FUN_00568090()
{
    int left = edges.left >> 2, right = (edges.right - 1) >> 2;
    int bottom = (edges.bottom - 1) >> 2;
    int width = right - left + 1;
    for (int y = edges.top >> 2; y <= bottom; y++)
        memset(&DAT_0078b09c[y][left], 0, width);
}

int Level::FUN_00568100()
{
    return weather.FUN_0056ed40();
}

int Level::FUN_00568110()
{
    return weather.FUN_0056ed60();
}

int Level::FUN_00568120()
{
    return weather.FUN_0056ed70();
}

int Level::FUN_00568130(int x, int y)
{
    return weather.FUN_0056ed80(x, y);
}

int Level::FUN_00568150()
{
    return (BYTE)DAT_0078b098 == 0;
}

int Level::FUN_00568160()
{
    return (BYTE)DAT_0078b098 > 0 && (BYTE)DAT_0078b098 <= 3;
}

int Level::FUN_00568180()
{
    return (BYTE)DAT_0078b098 >= 5 && (BYTE)DAT_0078b098 <= 7;
}

int Level::FUN_005681a0()
{
    return (BYTE)DAT_0078b098 != 7;
}

void Level::FUN_005681b0(int light)
{
    field_ec = light;
    for (int y = edges.top >> 2; y < edges.bottom >> 2; y++) {
        for (int x = edges.left >> 2; x < edges.right >> 2; x++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            int i = -1;
            while (List<Inline>::next_live(*cell, i)) {
                PlacedObject *object = (PlacedObject *)(*cell)->elements[i];
                if (!object->parent)
                    object->FUN_00547ac0_s325(field_ec);
            }
        }
    }
}

// The world tick's low 14 bits as 256 parts of a day: night until 70, day
// from 95 to 180, night again from 210, and in between by how far it is
int Level::FUN_00568340()
{
    int time = g_world_tick >> 6 & 0xff;
    int night = DAT_0073a8d0[(BYTE)DAT_0078b098][0], day = DAT_0073a8d0[(BYTE)DAT_0078b098][1];
    int light;
    if (time > 70 && time <= 95)
        light = (day - night) * (time - 70) / 25 + night;
    else if (time > 180 && time <= 210)
        light = (day - night) * (210 - time) / 30 + night;
    else if (time > 95 && time <= 180)
        light = day;
    else
        light = night;
    return light;
}

int Level::FUN_005683e0(int x, int y, int z)
{
    return weather.FUN_0056ed70() && DAT_0078b09c[y][x] >= 0xcc && !z;
}

int Level::FUN_00568420(int x, int y, int z)
{
    return weather.FUN_0056ed60() && DAT_0078b09c[y >> 2][x >> 2] >= 0xcc && !z;
}

void Level::FUN_00568470(int id, int b, int c, int d, int e, int f, int ticks)
{
    Type_00568470 record(id, b, c, d, e, f, ticks);
    int index = field_194.count;
    if (index >= field_194.count)
        array_set_size(&field_194, index + 1);
    field_194.elements[index] = record;
}

void Level::FUN_005686e0()
{
    int count = field_194.count;
    for (int i = 0; i < count; ) {
        if (field_194.elements[i].field_18-- <= 0) {
            Type_00568470 *record = field_194.elements;
            record += i;
            FUN_00416680(record->field_0, record->field_4, record->field_8, record->field_c,
                         record->field_10, record->field_14, -1);
            field_194.remove_at(i);
            count--;
        } else
            i++;
    }
}

void Level::FUN_005687b0(CountedObject *object)
{
    add_inline(&field_1a8, object, (Inline *)0);
}

// An object added to a grid cell's array: the cell given, or by its
// position
extern "C" int __stdcall FUN_00561850(MapObject *object, int x, int y)
{
    if (x == -1 || y == -1) {
        x = object->position.x >> 10;
        y = object->position.y >> 10;
    }
    CellArray **cell = &g_cells[y * GRID_WIDTH + x];
    if (!*cell) {
        CellArray *made = (CellArray *)allocate_cleared(sizeof(CellArray));
        *cell = made ? made->construct() : 0;
    }
    add_inline(*cell, object);
    return 1;
}

// A tick: the mission's script, then every object on the map that isn't
// part of another, by cell; the weather, what's due, and the objects given
// to the level, let go of when they're done. Bit 1 of the argument asks for
// slot 303 first, with whether bit 2 is set
int Level::FUN_00561460(unsigned bits)
{
    field_40++;
    mission->FUN_005906a0(bits);
    int slow = (bits & 0xff) >> 2 & 1;
    bits &= ~4;
    if (bits & 2) {
        for (int y = edges.top >> 2; y < edges.bottom >> 2; y++) {
            for (int x = edges.left >> 2; x < edges.right >> 2; x++) {
                CellArray **cell = &g_cells[y * GRID_WIDTH + x];
                int i = -1;
                while (List<ByDestructor>::next_live(*cell, i)) {
                    PlacedObject *object = (PlacedObject *)(*cell)->elements[i];
                    if (!object->parent)
                        object->FUN_00547ac0_s303(slow);
                }
            }
        }
    }
    for (int y = edges.top >> 2; y < edges.bottom >> 2; y++) {
        for (int x = edges.left >> 2; x < edges.right >> 2; x++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            int i = -1;
            while (List<Inline>::next_live(*cell, i)) {
                MapObject *object = (MapObject *)(*cell)->elements[i];
                if (!object->parent)
                    object->FUN_004776d0(bits);
            }
        }
    }
    weather.FUN_0056dd40(bits);
    FUN_005686e0();
    int count = field_1a8.count;
    for (int n = 0; n < count; ) {
        if (((Class_00732c88 *)field_1a8.elements[n])->FUN_004b7f40(this))
            n++;
        else {
            List<Inline>::remove_at(&field_1a8, n);
            count--;
        }
    }
    return 0;
}

// One of a cell's objects let go of, and the cell's array once it's empty
// (0x56cbf0, inline)
static __forceinline void remove_from_cell(CellArray **cell, int index)
{
    List<ByDeleting>::remove_at(*cell, index);
    if ((*cell)->count == 0 && *cell) {
        (*cell)->deleting_destructor(1);
        *cell = 0;
    }
}

// An object taken out of its cell, or if it isn't in that one, of one of
// those up to two cells away: whether it was in any
extern "C" int __stdcall FUN_00561ad0(MapObject *object, int x, int y)
{
    if (x == -1 || y == -1) {
        x = object->position.x >> 10;
        y = object->position.y >> 10;
    }
    CellArray **own = &g_cells[y * GRID_WIDTH + x];
    int i = -1;
    while (List<ByDeleting>::next_live_at(*own, i)) {
        CountedObject *held = (*own)->elements[i];
        if (held)
            held->references++;
        if (held == object) {
            ((ListSlot *)own)->FUN_0056cbf0(i);
            release(held);
            return 1;
        }
        if (held)
            release(held);
    }
    int left = x - 2 > 0 ? x - 2 : 0;
    int right = x + 2 <= GRID_WIDTH ? x + 2 : GRID_WIDTH;
    int top = y - 2 > 0 ? y - 2 : 0;
    int bottom = y + 2 <= GRID_WIDTH ? y + 2 : GRID_WIDTH;
    // (the original's: 64 too, the next row's first cell)
    for (y = top; y <= bottom; y++)
        for (x = left; x <= right; x++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            i = -1;
            while (List<Inline>::next_live(*cell, i)) {
                CountedObject *held = (*cell)->elements[i];
                if (held)
                    held->references++;
                if (held == object) {
                    remove_from_cell(&g_cells[y * GRID_WIDTH + x], i);
                    release(held);
                    return 1;
                }
                if (held)
                    release(held);
            }
        }
    return 0;
}
