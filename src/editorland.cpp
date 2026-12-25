// What the map editor does to the ground: the kinds of
// its corners, its heights, its water, its resources and its tunnels. Three
// of these the game uses too: whether a building's place is flat enough
// (can_be_levelled, is_flat_enough), and a field's resources counted (resources_of_field).
#include <windows.h>
#include <math.h>
#include "editor.h"
#include "lists.h"
#include "string.h"
#include "view.h"
#include "objectkind.h"
#include "port.h"

// --- the kinds of the ground ------------------------------------------------

// Which ground a cell is, by its corners' kinds: the kind most of them have,
// the second kind if that's two and two. 1 rough, 11 all of the kind 1, or 0
extern "C" int __stdcall corners_kind(const int *corners)
{
    int count[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int a = corners[0], b = corners[1], c = corners[2], d = corners[3];
    count[a]++;
    count[b]++;
    count[c]++;
    count[d]++;
    int most = 0;
    int i;
    for (i = 1; i < 8; i++)
        if (count[most] < count[i])
            most = i;
    int other = most;
    if (count[most] == 2) {
        other = 0;
        for (i = 1; i < 8; i++)
            if (count[other] <= count[i] && i != most)
                other = i;
    }
    int lesser = most < other ? most : other;
    if (lesser > 2) {
        if (most <= other)
            most = other;
    } else if (most >= other)
        most = other;
    if (most == 1) {
        if (a == b && b == c && c == d && d == 1)
            return 11;
    } else if (most > 4 && most <= 6)
        return 1;
    return 0;
}

// --- whether a place is flat ------------------------------------------------

extern "C" int g_bridge_height_tolerance;  // how much a building's edge may rise in a tile,
extern "C" int g_most_tile_bend;        // how much a tile may bend,
extern "C" int g_most_tile_rise;        // and how much it may rise

static __forceinline int lower(int first, int second) { return first < second ? first : second; }
static __forceinline int higher(int first, int second) { return first >= second ? first : second; }

// Whether a tile of these four corners' heights is flat enough: the slope
// too, along the diagonal its lowest and highest corners say
extern "C" int __stdcall is_flat_enough(const int *heights)
{
    int lowest = min(min(heights[0], heights[1]), min(heights[2], heights[3]));
    int highest = max(max(heights[0], heights[1]), max(heights[2], heights[3]));
    if (highest - lowest > g_most_tile_rise)
        return 0;
    int low = 0;                        // the corners nearer the lowest
    if (abs(heights[0] - lowest) <= abs(heights[0] - highest))
        low = 1;
    if (abs(heights[1] - lowest) <= abs(heights[1] - highest))
        low |= 2;
    if (abs(heights[2] - lowest) <= abs(heights[2] - highest))
        low |= 4;
    if (abs(heights[3] - lowest) <= abs(heights[3] - highest))
        low |= 8;
    int split;
    switch (low) {
    case 5: case 10:
        split = 3;
        break;
    case 1: case 3: case 4: case 6: case 9: case 11: case 12: case 14:
        split = 2;
        break;
    default:
        split = 1;
        break;
    }
    int bend;
    if (split & 2)
        bend = heights[3] - ((heights[2] + heights[0]) >> 1) * 2 + heights[1];
    else
        bend = heights[2] - ((heights[3] + heights[1]) >> 1) * 2 + heights[0];
    if (abs(bend) > g_most_tile_bend)
        return 0;
    return 1;
}

// One side of a place: for each of its tiles the heights it could be levelled
// to that leave the edge and the tile beyond no steeper than allowed; low and
// high keep the tightest, and found is set once two tiles together (or the
// only one) leave any
#define SIDE(from, to, first, inner, outer, step, low, high, found)             \
    {                                                                           \
        int before = 0;                                                         \
        for (int i = from; i <= to; i++) {                                      \
            int near_one = (first)[(i - from) * step + inner];                  \
            int far_one = (first)[(i - from) * step + outer];                   \
            int least = higher(near_one - g_bridge_height_tolerance,            \
                               near_one * 2 - g_bridge_height_tolerance - far_one); \
            int most = lower(near_one + g_bridge_height_tolerance,              \
                             near_one * 2 - far_one + g_bridge_height_tolerance); \
            least = higher(low, least);                                         \
            most = lower(high, most);                                           \
            if (least <= most) {                                                \
                if (before || from == to)                                       \
                    found = 1;                                                  \
                before = 1;                                                     \
                low = least;                                                    \
                high = most;                                                    \
            } else                                                              \
                before = 0;                                                     \
        }                                                                       \
    }

// Whether a place of tiles can be levelled within the level's edges: to which
// height (its corners' mean), if one of its sides allows that. How much ground
// that would move is always given as 0: the original adds it up at the end and
// throws it away
extern "C" int __stdcall can_be_levelled(RECT tiles, const RECT *edges, int *height,
                                         float *volume)
{
    *volume = 0;
    int north = 0, south = 0, west = 0, east = 0;
    int north_low = -0x1fff, north_high = 0x1fff;
    int south_low = -0x1fff, south_high = 0x1fff;
    int west_low = -0x1fff, west_high = 0x1fff;
    int east_low = -0x1fff, east_high = 0x1fff;
    if (tiles.top - 2 < edges->top || tiles.left - 2 < edges->left || tiles.right + 3 >= edges->right
        || tiles.bottom + 3 >= edges->bottom)
        return 0;
    SIDE(tiles.left, tiles.right, &g_ground_height[tiles.top - 2][tiles.left], 0x100, 0, 1,
         north_low, north_high, north)
    SIDE(tiles.left, tiles.right, &g_ground_height[tiles.bottom + 2][tiles.left], 0, 0x100, 1,
         south_low, south_high, south)
    SIDE(tiles.top, tiles.bottom, &g_ground_height[tiles.top][tiles.left - 2], 1, 0, 0x100, west_low, west_high, west)
    SIDE(tiles.top, tiles.bottom, &g_ground_height[tiles.top][tiles.right + 2], 0, 1, 0x100,
         east_low, east_high, east)
    if (!north && !south && !west && !east)
        return 0;
    int sum = 0, count = 0;
    for (int y = tiles.top; y <= tiles.bottom; y++)
        for (int x = tiles.left; x <= tiles.right; x++) {
            sum += g_ground_height[y][x];
            count++;
        }
    int mean = sum / count;
    if (north && mean >= north_low && mean <= north_high)
        *height = mean;
    else if (south && mean >= south_low && mean <= south_high)
        *height = mean;
    else if (west && mean >= west_low && mean <= west_high)
        *height = mean;
    else if (east && mean >= east_low && mean <= east_high)
        *height = mean;
    else
        return 0;
    return 1;
}

// --- the resources ----------------------------------------------------------

extern "C" int g_resource_load;
extern "C" int g_money_per_load;
extern "C" const WCHAR g_wide_number_format[];  // %d

// A number shown in the resources' window, as the money it's worth
static __forceinline void show_worth(Dialog *const &window, int id, int resources)
{
    WideText text;
    text.init();
    format_wide(&text, g_wide_number_format, (unsigned)(resources * g_money_per_load) / g_resource_load);
    window->set_text(id, text.buffer->text);
    text.release();
}

void MapEditor::change_resources(int left, int top, int right, int bottom, int keys)
{
    if (keys & MK_LBUTTON) {
        for (int y = top; y < bottom; y++)
            for (int x = left; x < right; x++) {
                int now = g_resources[y][x] + resource_step;
                if (now > 255)
                    now = 255;
                resources += now - g_resources[y][x];
                g_resources[y][x] = now;
                tell_map(4, x, y, 0);
            }
    } else if (keys & MK_RBUTTON) {
        for (int y = top; y < bottom; y++)
            for (int x = left; x < right; x++) {
                int now = g_resources[y][x] - resource_step;
                if (now <= 0)
                    now = 0;
                resources += now - g_resources[y][x];
                g_resources[y][x] = now;
                tell_map(4, x, y, 0);
            }
    }
    if (keys)
        show_worth(pages[3], 0x52d, resources);
}

extern "C" DWORD g_way_back_steps[0x19cc];    // the way back, 2 bits a step, 16 steps in each

static __forceinline void walk(int direction, int &x, int &y)
{
    switch (direction) {
    case 0: y--; break;
    case 1: x++; break;
    case 2: y++; break;
    case 3: x--; break;
    }
}

static __forceinline void walk_back(int direction, int &x, int &y)
{
    switch (direction) {
    case 0: y++; break;
    case 1: x--; break;
    case 2: y--; break;
    case 3: x++; break;
    }
}

// The resources of the field a tile is in, within the edges (their first
// column and row left out): the tiles next to each other that have any
extern "C" int __stdcall resources_of_field(int x, int y, const RECT *edges)
{
    DWORD *way = g_way_back_steps;
    int shift = 30;
    for (int row = edges->top; row < edges->bottom; row++)
        memset(&g_kept_heights[row][edges->left], 0, (edges->right - edges->left) * sizeof(WORD));
    if (x < edges->left || x >= edges->right || y < edges->top || y >= edges->bottom)
        return 0;
    int sum = g_resources[y][x];
    g_kept_heights[y][x] = 1;
    unsigned direction = 0;
    for (;;) {
        while (direction < 4) {
            walk(direction, x, y);
            if (x > edges->left && x < edges->right && y > edges->top && y < edges->bottom
                && g_kept_heights[y][x] == 0 && g_resources[y][x] > 0) {
                g_kept_heights[y][x] = 1;
                sum += g_resources[y][x];
                *way |= direction << shift;
                shift -= 2;
                direction = 0;
                if (shift < 0) {
                    shift = 30;
                    *++way = 0;
                }
                continue;
            }
            walk_back(direction, x, y);
            direction++;
        }
        shift += 2;
        if (shift > 30) {
            shift = 0;
            way--;
        }
        if (way < g_way_back_steps)
            return sum;
        direction = *way >> shift & 3;
        *way &= ~3 << shift;
        walk_back(direction, x, y);     // the same direction again: its tile is seen now
    }
}

extern "C" int g_tile_under_mouse_x;    // the tile the mouse is over
extern "C" int g_tile_under_mouse_y;

void MapEditor::show_resources()
{
    Level *level = g_current_level;
    int x, y;
    for (y = level->edges.top; y < level->edges.bottom; y++)
        for (x = level->edges.left; x < level->edges.right; x++)
            g_kept_heights[y][x] = 0;
    int column = g_tile_under_mouse_x, row = g_tile_under_mouse_y, resources;
    if (column >= 0 && row >= 0 && g_resources[row][column] > 0)
        resources = resources_of_field(column, row, &level->edges);
    else
        resources = 0;
    WideText text;
    text.init();
    format_wide(&text, g_wide_number_format, (unsigned)(g_money_per_load * resources) / g_resource_load);
    pages[3]->set_text(0x52e, text.buffer->text);
    text.release();
}

// --- the heights ------------------------------------------------------------

extern "C" int __stdcall redraw_map_area(int left, int top, int right, int bottom, int layer, int now);

int MapEditor::bound_heights(int how)
{
    Level *level = g_current_level;
    int lowest = HIGHEST, highest = LOWEST;
    int x, y;
    if (how == 2) {
        for (y = level->edges.top; y < level->edges.bottom; y++)
            for (x = level->edges.left; x < level->edges.right; x++) {
                if (g_ground_height[y][x] < LOWEST)
                    set_ground(x, y, LOWEST);
                else if (g_ground_height[y][x] > HIGHEST)
                    set_ground(x, y, HIGHEST);
            }
        return 1;
    }
    for (y = level->edges.top; y < level->edges.bottom; y++)
        for (x = level->edges.left; x < level->edges.right; x++) {
            int height = g_ground_height[y][x];
            if (highest < height)
                highest = height;
            else if (lowest > height)
                lowest = height;
        }
    if (how != 1 && highest <= HIGHEST && lowest >= LOWEST)
        return 0;
    g_editor_bits &= ~2;
    int room = lowest - highest + (HIGHEST - LOWEST);
    if (room <= 0) {
        room = 0;
        g_editor_bits |= 2;
    }
    int rise = room / 2 - lowest + LOWEST;
    for (y = level->edges.top; y < level->edges.bottom; y++)
        for (x = level->edges.left; x < level->edges.right; x++) {
            int height = g_ground_height[y][x] + rise;
            if (height < LOWEST)
                height = LOWEST;
            else if (height > HIGHEST)
                height = HIGHEST;
            set_ground(x, y, height);
            int water = g_water_height[y][x] & 0x1fff;
            if (water) {
                water += rise;
                if (water < 0)
                    water = 0;
                else if (water > HIGHEST)
                    water = HIGHEST;
                g_water_height[y][x] = g_water_height[y][x] & 0xe000 | water;
                tell_map(2, x, y, 0);
            }
        }
    for (int i = 0; i < 3; i++) {
        View *view = view_by_index(i);
        if (view)
            camera(view)->look_at(-1, -1, 1);
    }
    if (rise == 0)
        return 0;
    int middle = (highest - lowest) / 2 + rise + lowest;
    if (middle > HIGHEST)
        middle = HIGHEST;
    level->map_base_height = middle;
    if (g_map_level == level)
        redraw_map_area(-1, -1, -1, -1, -1, 1);
    for (y = level->edges.top >> 2; y < level->edges.bottom >> 2; y++)
        for (x = level->edges.left >> 2; x < level->edges.right >> 2; x++) {
            CellArray *&cell = g_cells[y * GRID_WIDTH + x];
            int index = -1;
            while (List<Inline>::next_live(cell, index)) {
                MapObject *object = (MapObject *)cell->elements[index];
                Position position(0, 0, 0);
                position.copy(object->position);
                if (position.layer() != 0)
                    continue;
                BYTE directions[3];
                directions[0] = object->heading;
                directions[1] = object->tilt;
                directions[2] = object->roll;
                // One that floats or stands in the water is at its height
                unsigned stands;
                if (is_kind(object, OBJECT_VEHICLE)
                    && ((stands = object->entry_values[38] >> 3 & 7) == 2 || stands == 1))
                    position.z
                        = g_water_height[position.tile_y()][position.tile_x()] & 0x1fff;
                else {
                    int height = position.z + rise;
                    if (height >= HIGHEST)
                        height = HIGHEST;
                    else if (height < 0)
                        height = 0;
                    position.z = height;
                }
                object->place_at(&position, directions, 0);
            }
        }
    return 1;
}

// The ground upside down, its lowest point 0x300 high
extern "C" int FUN_006b6280()
{
    Level *level = g_current_level;
    int highest = 0;
    int x, y;
    for (y = level->edges.top; y < level->edges.bottom; y++)
        for (x = level->edges.left; x < level->edges.right; x++)
            if (g_ground_height[y][x] > highest)
                highest = g_ground_height[y][x];
    for (y = level->edges.top; y < level->edges.bottom; y++)
        for (x = level->edges.left; x < level->edges.right; x++)
            set_ground(x, y, highest - g_ground_height[y][x] + 0x300);
    level->ground_changed(&level->edges, 0);
    for (int i = 0; i < 3; i++) {
        View *view = view_by_index(i);
        if (view)
            camera(view)->look_at(-1, -1, 1);
    }
    return 1;
}

// The ground made rough: each point up or down by a little (its argument
// isn't used)
extern "C" void __stdcall FUN_006bd520(int)
{
    Level *level = g_current_level;
    for (int y = level->edges.top; y < level->edges.bottom; y++)
        for (int x = level->edges.left; x < level->edges.right; x++) {
            int random = land_random();
            if (random < 0x4000)
                set_ground(x, y, g_ground_height[y][x] - (random & 0x31));
            else
                set_ground(x, y, (random & 0x31) + g_ground_height[y][x]);
        }
    level->ground_changed(&level->edges, 0);
}

// A height kept within a step of its two neighbours in a triangle's three,
// and between them where it can't be
extern "C" int __stdcall keep_near(int *heights, int corner, int step)
{
    int before = corner - 1;
    if (before < 0)
        before = 2;
    int after = corner + 1;
    if (after > 2)
        after = 0;
    int least = max(heights[before] - step, heights[after] - step);
    int most = min(heights[before] + step, heights[after] + step);
    if (least > most) {
        heights[corner] = (least + most) / 2;
        return 1;
    }
    if (heights[corner] < least) {
        heights[corner] = least;
        return 1;
    }
    if (heights[corner] > most) {
        heights[corner] = most;
        return 1;
    }
    return 0;
}

// --- the water --------------------------------------------------------------

// The ways from a point of the ground to the eight round it
static __forceinline int step_x(int direction)
{
    static const int x[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    return x[direction];
}

static __forceinline int step_y(int direction)
{
    static const int y[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    return y[direction];
}

// Whether a cell's diagonal lets water from a point go across it
static __forceinline int goes_across(int x, int y, int direction)
{
    static const int cell[4][2] = {{0, -1}, {0, 0}, {-1, 0}, {-1, -1}};
    const int *beside = cell[direction >> 1];
    int turned = g_terrain_kinds[y + beside[1]][x + beside[0]] & 0x80;
    return direction & 2 ? !turned : turned;
}

static __forceinline void set_water(int x, int y, int height)
{
    g_water_height[y][x] = g_water_height[y][x] & 0xe000 | height;
    tell_map(2, x, y, 0);
}

// The water at a height from a point on, over every point next to it whose
// water is lower (rising) or higher, to the shore: the points from the first
// to the last it came to, or four times -1 if the way back is too long. The
// way back has 3 bits a step, ten steps in each number
static __forceinline RECT fill_water(int x, int y, int height, int rising, int room)
{
    Level *level = g_current_level;
    int shift = 27, place = 0, direction = 0;
    RECT filled;
    filled.left = filled.right = x;
    filled.top = filled.bottom = y;
    g_way_back_steps[0] = 0;
    set_water(x, y, height);
    for (;;) {
        while (direction < 8) {
            int next_x = x + step_x(direction), next_y = y + step_y(direction);
            int goes = 0;
            if (next_x > level->edges.left && next_x < level->edges.right
                && next_y > level->edges.top && next_y < level->edges.bottom) {
                int water = g_water_height[next_y][next_x] & 0x1fff;
                if (rising ? water < height : water > height) {
                    int ground = g_ground_height[next_y][next_x];
                    int shore = rising ? ground >= height : ground - height > 5;
                    if (!(direction & 1) || shore) {
                        set_water(next_x, next_y, height);
                        goes = !shore;
                    } else if (goes_across(x, y, direction)) {
                        set_water(next_x, next_y, height);
                        goes = 1;
                    }
                }
            }
            if (!goes) {
                direction++;
                continue;
            }
            x = next_x;
            y = next_y;
            if (filled.left >= x)
                filled.left = x;
            if (filled.right <= x)
                filled.right = x;
            if (filled.top >= y)
                filled.top = y;
            if (filled.bottom <= y)
                filled.bottom = y;
            g_way_back_steps[place] |= direction << shift;
            direction = 0;
            shift -= 3;
            if (shift < 0) {
                if (++place >= room) {
                    RECT none = {-1, -1, -1, -1};
                    return none;
                }
                shift = 27;
                g_way_back_steps[place] = 0;
            }
        }
        shift += 3;
        if (shift > 27) {
            shift = 0;
            place--;
        }
        if (place < 0)
            return filled;
        direction = g_way_back_steps[place] >> shift & 7;
        g_way_back_steps[place] &= ~7 << shift;
        x -= step_x(direction);         // the same direction again: its water is right now
        y -= step_y(direction);
    }
}

extern "C" RECT __stdcall raise_water(int x, int y, int height)     // raised,
{
    return fill_water(x, y, height, 1, 6604);
}

extern "C" RECT __stdcall FUN_006b0cd0(int x, int y, int height)    // or lowered
{
    const RECT &edges = g_current_level->edges;
    return fill_water(x, y, height, 0,
                      (edges.bottom - edges.top + 1) * (edges.right - edges.left + 1));
}

RECT MapEditor::change_water(int x, int y, int keys)
{
    Level *level = g_current_level;
    int raised = keys & MK_LBUTTON;
    if (raised && !(buttons & 1)) {
        for (int row = level->edges.top; row < level->edges.bottom; row++)
            for (int column = level->edges.left; column < level->edges.right; column++)
                g_kept_heights[row][column] = g_water_height[row][column] & 0x1fff;
    }
    int ground = lower(g_ground_height[y][x], g_ground_height[y][x + 1]);
    ground = lower(ground, g_ground_height[y + 1][x]);
    ground = lower(ground, g_ground_height[y + 1][x + 1]);
    int water = g_water_height[y][x] & 0x1fff;
    if (raised)
        return raise_water(x, y, max(water, ground) + 5);
    if (keys & MK_RBUTTON) {
        if (water - ground > -5)
            water -= 5;
        return FUN_006b0cd0(x, y, water);
    }
    return g_flooded_area;
}

// The water of the tiles that have any run over what's around them:
// g_flooded_area grows by the tiles it covers
extern "C" void __stdcall find_water(int left, int top, int right, int bottom)
{
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++) {
            int water = g_water_height[y][x] & 0x1fff;
            if (water > g_ground_height[y][x]) {
                RECT run = raise_water(x, y, water);
                if (run.right > run.left && run.bottom > run.top) {
                    if (g_flooded_area.left >= run.left)
                        g_flooded_area.left = run.left;
                    if (g_flooded_area.top >= run.top)
                        g_flooded_area.top = run.top;
                    if (g_flooded_area.right <= run.right)
                        g_flooded_area.right = run.right;
                    if (g_flooded_area.bottom <= run.bottom)
                        g_flooded_area.bottom = run.bottom;
                }
                if (top >= run.top && left >= run.left && right <= run.right
                    && bottom <= run.bottom)
                    return;
            }
        }
}

// Whether every tile of these, within the level's edges, is under water, or
// a slope that water's beside
extern "C" int __stdcall FUN_006b0630(int left, int top, int right, int bottom)
{
    left = higher(left, g_current_level->edges.left + 1);
    top = higher(top, g_current_level->edges.top + 1);
    right = lower(right, g_current_level->edges.right - 1);
    bottom = lower(bottom, g_current_level->edges.bottom - 1);
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++) {
            DWORD *tile = &g_tiles[y][x];
            if (!(tile[0] & 0x10) && !(tile[1] & 0x20) && !(g_tiles[y + 1][x] & 0x10)
                && !(tile[0] & 0xe0) && !(g_tiles[y + 1][x + 1] & 0x40)
                && !(g_tiles[y + 1][x - 1] & 0x80))
                return 0;
        }
    return 1;
}

// --- the objects and the tunnels --------------------------------------------

// The first object of the kind 0x1020201 or 0x201 on a tile: its slot 16
extern "C" void __stdcall FUN_006b1500(int x, int y)
{
    CellArray *&cell = g_cells[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int index = -1;
    while (List<Inline>::next_live(cell, index)) {
        MapObject *object = (MapObject *)cell->elements[index];
        if ((object->class_bits() & 0x1020201) == 0x1020201
            || IS_A(object, OBJECT_SCENERY)) {
            Position position = object->position;
            if (position.tile_x() == x && position.tile_y() == y) {
                object->leave_map(0);
                return;
            }
        }
    }
}

// The tunnels' walls again, by which of the tiles around have a tunnel
extern "C" int __stdcall make_tunnel_walls(int left, int top, int right, int bottom)
{
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++) {
            DWORD *tile = &g_tiles[y][x];
            if (tile[0] & TUNNEL) {
                if (tile[1] & TUNNEL)
                    tile[1] |= 0x200;
                else
                    tile[1] &= ~0x200;
                if (g_tiles[y - 1][x] & TUNNEL) {
                    tile[0] |= 0x100;
                    if (tile[1] & TUNNEL && g_tiles[y - 1][x + 1] & TUNNEL)
                        tile[0] |= 0x800;
                    else
                        tile[0] &= ~0x800;
                    if (tile[-1] & TUNNEL && g_tiles[y - 1][x - 1] & TUNNEL)
                        tile[0] |= 0x400;
                    else
                        tile[0] &= ~0x400;
                } else
                    tile[0] &= ~0xd00;
            } else {
                tile[0] &= ~0xd00;
                tile[1] &= ~0x200;
            }
        }
    return 1;
}

// Whether the current view shows the surface: 0 without one
static __forceinline int view_surface()
{
    if (get_view(-1))
        return surface(camera(get_view(-1)));
    return 0;
}

// The tunnels' tiles marked (seen from the surface) or no longer
extern "C" void __stdcall show_tunnels(int shown)
{
    Level *level = g_current_level;
    if (shown) {
        if (view_surface()) {
            for (int y = level->edges.top; y < level->edges.bottom; y++)
                for (int x = level->edges.left; x < level->edges.right; x++)
                    if (g_tiles[y][x] & TUNNEL)
                        g_tiles[y][x] = g_tiles[y][x] & ~0x7000000 | 0xc00000;
        }
    } else {
        for (int y = level->edges.top; y < level->edges.bottom; y++)
            for (int x = level->edges.left; x < level->edges.right; x++)
                if (g_tiles[y][x] & TUNNEL)
                    g_tiles[y][x] &= ~0x7c00000;
    }
}

extern "C" BYTE g_tunnel_tile_looks[256][256];

// The console's command of g_editor_clear_tunnels_name: every tunnel within the border filled
extern "C" void __stdcall editor_clear_tunnels_command()
{
    Level *level = g_current_level;
    int border = level->border;
    const RECT &edges = level->edges;
    for (int y = edges.top + border; y < edges.bottom - border; y++)
        for (int x = edges.left + border; x < edges.right - border; x++) {
            g_tiles[y][x] &= ~TUNNEL;
            tell_map(1, x, y, 1);
            tell_map(1, x, y, 1);
            g_heights_reached[1][y][x] += 0x200;
            g_tunnel_tile_looks[y][x] = 0x40;
            g_tiles[y][x] &= ~0xd00;
            g_tiles[y][x + 1] &= ~0x200;
        }
}

// --- the slopes' noise ------------------------------------------------------

extern "C" int g_noise_order[0x202];    // the numbers 0 to 255 shuffled, twice and two more
extern "C" float g_noise_directions[0x202][2];  // and a direction for each

// The noise's numbers made
extern "C" void make_noise_table()
{
    int i;
    for (i = 0; i < 256; i++) {
        g_noise_order[i] = i;
        for (int j = 0; j < 2; j++)
            g_noise_directions[i][j] = (land_random() % 512 - 256) * (1.0f / 256);
        // (Lost Souls multiplies by the reciprocal, the first game divided twice: other last bits)
        float shorter = 1.0f / (float)sqrt(g_noise_directions[i][0] * g_noise_directions[i][0]
                                           + g_noise_directions[i][1] * g_noise_directions[i][1]);
        g_noise_directions[i][0] = shorter * g_noise_directions[i][0];
        g_noise_directions[i][1] = shorter * g_noise_directions[i][1];
    }
    while (--i) {
        int number = g_noise_order[i];
        int other = land_random() & 0xff;
        g_noise_order[i] = g_noise_order[other];
        g_noise_order[other] = number;
    }
    for (i = 0; i < 256 + 2; i++) {
        g_noise_order[256 + i] = g_noise_order[i];
        for (int j = 0; j < 2; j++)
            g_noise_directions[256 + i][j] = g_noise_directions[i][j];
    }
}

// The noise at a point: between the directions of the four corners of its
// square (Perlin's, with 3 t t - 2 t t t)
static __forceinline KeptFloat along(int number, KeptFloat x, KeptFloat y)
{
    return y * g_noise_directions[number][1] + x * g_noise_directions[number][0];
}

extern "C" KeptFloat __stdcall FUN_006b5ff0(const float *point)
{
    KeptFloat x = point[0] + 4096.0f;
    int column = (int)x & 255, next_column = column + 1 & 255;
    KeptFloat right = x - (int)x, left = right - 1.0f;
    KeptFloat y = point[1] + 4096.0f;
    int row = (int)y & 255, next_row = row + 1 & 255;
    KeptFloat below = y - (int)y, above = below - 1.0f;
    int first = g_noise_order[column], second = g_noise_order[next_column];
    float across = (3.0f - (right + right)) * right * right;
    float a = along(g_noise_order[first + row], right, below);
    float b = along(g_noise_order[second + row], left, below);
    float upper = (b - a) * across + a;
    a = along(g_noise_order[first + next_row], right, above);
    b = along(g_noise_order[second + next_row], left, above);
    float lower = (b - a) * across + a;
    return (lower - upper) * ((3.0f - (below + below)) * below * below) + upper;
}

// --- a ground made up -------------------------------------------------------

// The level's heights made up: noise added ever finer, its amount changed by
// a factor each time, then the whole raised or lowered to where the lowest is
// 0x800. With flat they all start from there
void MapEditor::add_noise(int times, float amount, float factor, int flat)
{
    Level *level = g_current_level;
    float lowest = 1e10f;
    int x, y;
    if (flat)
        for (y = level->edges.top; y < level->edges.bottom; y++)
            for (x = level->edges.left; x < level->edges.right; x++)
                set_ground(x, y, 0x800);
    for (int size = 3; times > 0; times--, size += 3) {
        float across = (float)size / (level->edges.right - level->edges.left);
        float down = (float)size / (level->edges.bottom - level->edges.top);
        float point[2];
        make_noise_table();
        point[1] = 0;
        for (y = level->edges.top; y < level->edges.bottom; y++) {
            point[0] = 0;
            for (x = level->edges.left; x < level->edges.right; x++) {
                int height = g_ground_height[y][x];
                set_ground(x, y, (WORD)(int)(FUN_006b5ff0(point) * amount + height));
                point[0] += across;
            }
            point[1] += down;
        }
        amount *= factor;
    }
    for (y = level->edges.top; y < level->edges.bottom; y++)
        for (x = level->edges.left; x < level->edges.right; x++)
            if (g_ground_height[y][x] < lowest)
                lowest = g_ground_height[y][x];
    float raised = 2048.0f - lowest;
    for (y = level->edges.top; y < level->edges.bottom; y++)
        for (x = level->edges.left; x < level->edges.right; x++)
            set_ground(x, y, (WORD)(int)(g_ground_height[y][x] + raised));
    for (int i = 0; i < 3; i++) {
        View *view = view_by_index(i);
        if (view)
            camera(view)->look_at(-1, -1, 1);
    }
}

// Kinds by height, a fifth of what's between the lowest and the highest
// each: 5, both by chance, 4, both by chance, 0. Then a point none of its
// neighbours is like gets the kind of the one above it to the left
void MapEditor::kinds_by_height(RECT)
{
    Level *level = g_current_level;
    int highest = -1, lowest = 0x3300;
    int x, y;
    for (y = level->edges.top + 1; y < level->edges.bottom; y++)
        for (x = level->edges.left + 1; x < level->edges.right; x++) {
            int height = g_ground_height[y][x];
            if (height > highest)
                highest = height;
            if (height < lowest)
                lowest = height;
        }
    int limits[4];
    int fifth = (highest - lowest) / 5;
    for (int i = 0; i < 4; i++)
        limits[i] = lowest + fifth * (i + 1);
    for (y = level->edges.top; y < level->edges.bottom; y++)
        for (x = level->edges.left; x < level->edges.right; x++) {
            int height = g_ground_height[y][x];
            if (height < limits[0])
                set_kind(x, y, 5);
            else if (height < limits[1])
                set_kind(x, y, land_random() < 0x7fff / (limits[1] - limits[0]) * (limits[1] - height) ? 5 : 4);
            else if (height < limits[2])
                set_kind(x, y, 4);
            else if (height < limits[3])
                set_kind(x, y, land_random() < 0x7fff / (limits[3] - limits[2]) * (limits[3] - height) ? 4 : 0);
            else
                set_kind(x, y, 0);
        }
    roughen_kinds(0.2f);
    for (y = level->edges.top + 1; y < level->edges.bottom - 1; y++)
        for (x = level->edges.left + 1; x < level->edges.right - 1; x++) {
            int kind = kind_at(x, y);
            if (kind != kind_at(x - 1, y - 1) && kind != kind_at(x, y - 1) && kind != kind_at(x + 1, y - 1)
                && kind != kind_at(x + 1, y) && kind != kind_at(x + 1, y + 1) && kind != kind_at(x, y + 1)
                && kind != kind_at(x - 1, y + 1) && kind != kind_at(x - 1, y))
                set_kind(x, y, kind_at(x - 1, y - 1));
        }
    int kept = DAT_00a66a20;
    DAT_00a66a20 = 1;
    level->ground_changed(&level->edges, 0);
    DAT_00a66a20 = kept;
}
