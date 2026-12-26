// A level's own functions (Level): its points by number, its
// light, its weather, the heights at a position, and its tick.
#include <windows.h>
#include <string.h>
#include "player.h"
#include "unit.h"
#include "mission.h"
#include "lists.h"

// By grid cell, how much it rains or snows there (src/weather.cpp)
extern "C" BYTE g_cell_darkness[GRID_WIDTH][GRID_WIDTH];

// The tile set, in the low byte
extern "C" DWORD g_terrain_type;

// By tile set, the light at night and what it is by day
extern "C" int g_light_of_tile_sets[8][2];

// Makes what's in one of the level's waiting_effects (the last argument -1)
extern "C" int __stdcall make_delayed_object(int id, int b, int c, int d, int e, int f, int g);

void Level::player_added(Player *player)
{
    mission->add_player_part(player);
}

void Level::player_removed(Player *player)
{
    mission->remove_player_part(player);
}

void Level::find_players_parts()
{
    mission->find_parts();
}

void Level::forget_players_parts()
{
    mission->forget_parts();
}

// The position put on the ground, at the height between the four corners of
// its tile; the tunnels' floor is at 0x800. The height, without the layer's bits
extern "C" int __stdcall put_on_ground(Position *position)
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
extern "C" int __stdcall put_on_water(Position *position)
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
extern "C" void __stdcall destroy_objects(CountedObject **objects, int count)
{
    while (--count >= 0) {
        if (objects[count])
            objects[count]->deleting_destructor(1);
    }
}

int Level::numbered_point(unsigned point, int *x, int *y, unsigned *z, WORD *w)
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

void Level::set_numbered_point(unsigned point, int x, int y, int z, WORD w)
{
    unsigned value = (x - edges.left) | (y - edges.top) << 8 | (z ? 0x10000 : 0) | w << 17;
    points.at(point) = value;
}

PointTable::Entry *Level::first_numbered_point()
{
    return points.count == 0 ? 0 : (PointTable::Entry *)-1;
}

PointTable::Entry *Level::next_numbered_point(PointTable::Entry *position,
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

void Level::add_rain(int x, int y, int radius, int grow, int stay, int fade, int strength)
{
    weather.add_rain(x, y, radius, grow, stay, fade, strength, -1);
}

void Level::add_snow(int x, int y, int radius, int grow, int stay, int fade, int strength)
{
    weather.add_snow(x, y, radius, grow, stay, fade, strength);
}

void Level::add_storm_without_rain(int x, int y, int radius, int grow, int stay, int fade, int g,
                                   int h)
{
    weather.add_storm(x, y, radius, grow, stay, fade, g, h, -1);
}

void Level::add_rain_storm(int x, int y, int radius, int grow, int stay, int fade, int g,
                           int h, int i)
{
    weather.add_rain_storm(x, y, radius, grow, stay, fade, g, h, i);
}

void Level::add_meteor_rain(int x, int y, int radius, int grow, int stay, int fade, int g,
                            int h, int i, int j)
{
    weather.add_meteor_rain(x, y, radius, grow, stay, fade, g, h, i, j);
}

void Level::add_wind(int grow, int stay, int fade, int strength, int direction)
{
    weather.add_wind(grow, stay, fade, strength, direction);
}

void Level::fade_longest_at(int x, int y)
{
    weather.fade_longest_at(x, y);
}

void Level::strike_lightning(int x, int y, int strength)
{
    weather.strike_lightning(x, y, strength);
}

void Level::drop_meteor(int x, int y, int strength)
{
    weather.drop_meteor(x, y, strength);
}

void Level::clear_cell_darkness()
{
    int left = edges.left >> 2, right = (edges.right - 1) >> 2;
    int bottom = (edges.bottom - 1) >> 2;
    int width = right - left + 1;
    for (int y = edges.top >> 2; y <= bottom; y++)
        memset(&g_cell_darkness[y][left], 0, width);
}

int Level::is_bad_weather()
{
    return weather.is_bad_weather();
}

int Level::is_raining()
{
    return weather.is_raining();
}

int Level::is_snowing()
{
    return weather.is_snowing();
}

int Level::is_tile_in_effect(int x, int y)
{
    return weather.is_tile_in_effect(x, y);
}

int Level::can_snow()
{
    return (BYTE)g_terrain_type == 0;
}

int Level::can_rain()
{
    return (BYTE)g_terrain_type > 0 && (BYTE)g_terrain_type <= 3;
}

int Level::can_rain_meteors()
{
    return (BYTE)g_terrain_type >= 5 && (BYTE)g_terrain_type <= 7;
}

int Level::can_have_wind()
{
    return (BYTE)g_terrain_type != 7;
}

void Level::set_daylight(int light)
{
    daylight = light;
    for (int y = edges.top >> 2; y < edges.bottom >> 2; y++) {
        for (int x = edges.left >> 2; x < edges.right >> 2; x++) {
            CellArray **cell = &g_cells[y * GRID_WIDTH + x];
            int i = -1;
            while (List<Inline>::next_live(*cell, i)) {
                PlacedObject *object = (PlacedObject *)(*cell)->elements[i];
                if (!object->parent)
                    object->daylight_changed(daylight);
            }
        }
    }
}

// The world tick's low 14 bits as 256 parts of a day: night until 70, day
// from 95 to 180, night again from 210, and in between by how far it is
int Level::daylight_now()
{
    int time = g_world_tick >> 6 & 0xff;
    int night = g_light_of_tile_sets[(BYTE)g_terrain_type][0],
        day = g_light_of_tile_sets[(BYTE)g_terrain_type][1];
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

int Level::is_heavy_snow_in_cell(int x, int y, int z)
{
    return weather.is_snowing() && g_cell_darkness[y][x] >= 0xcc && !z;
}

int Level::is_heavy_rain_at_tile(int x, int y, int z)
{
    return weather.is_raining() && g_cell_darkness[y >> 2][x >> 2] >= 0xcc && !z;
}

void Level::place_artefact_later(int id, int tile_x, int tile_y, int layer, int script_number,
                                 int message_kind, int ticks)
{
    DelayedObject record(id, tile_x, tile_y, layer, script_number, message_kind, ticks);
    int index = waiting_effects.count;
    if (index >= waiting_effects.count)
        array_set_size(&waiting_effects, index + 1);
    waiting_effects.elements[index] = record;
}

void Level::tick_waiting_artefacts()
{
    int count = waiting_effects.count;
    for (int i = 0; i < count; ) {
        if (waiting_effects.elements[i].ticks_left-- <= 0) {
            DelayedObject *record = waiting_effects.elements;
            record += i;
            make_delayed_object(record->entry_id, record->tile_x, record->tile_y, record->layer,
                                record->script_number, record->message_kind, -1);
            waiting_effects.remove_at(i);
            count--;
        } else
            i++;
    }
}

void Level::add_waiting_object(CountedObject *object)
{
    add_inline(&waiting_objects, object, (Inline *)0);
}

// An object added to a grid cell's array: the cell given, or by its
// position
extern "C" int __stdcall put_in_grid(MapObject *object, int x, int y)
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
// set_seen_by_player first, with whether bit 2 is set
int Level::tick(unsigned bits)
{
    mission_ticks++;
    mission->tick(bits);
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
                        object->set_seen_by_player(slow);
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
                    object->tick(bits);
            }
        }
    }
    weather.tick(bits);
    tick_waiting_artefacts();
    int count = waiting_objects.count;
    for (int n = 0; n < count; ) {
        if (((TimedSteps *)waiting_objects.elements[n])->tick(this))
            n++;
        else {
            List<Inline>::remove_at(&waiting_objects, n);
            count--;
        }
    }
    return 0;
}

// One of a cell's objects let go of, and the cell's array once it's empty
// (ListSlot::let_go_at, inline)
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
extern "C" int __stdcall take_from_grid(MapObject *object, int x, int y)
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
            ((ListSlot *)own)->let_go_at(i);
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
#ifdef PORT                                 // and 64 rows down, past the last cell
            if ((unsigned)(y * GRID_WIDTH + x) >= (unsigned)(GRID_WIDTH * GRID_WIDTH))
                break;
#endif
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
