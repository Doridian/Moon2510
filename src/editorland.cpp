// What the map editor does to the ground (0x6ab5f0 to 0x6c4b20): the kinds of
// its corners, its heights, its water, its resources and its tunnels. Three
// of these the game uses too: whether a building's place is flat enough
// (0x6ae180, 0x6af180), and a field's resources counted (0x6be830).
#include <windows.h>
#include <math.h>
#include "editor.h"
#include "lists.h"
#include "string.h"
#include "view.h"

// --- the kinds of the ground ------------------------------------------------

// Which ground a cell is, by its corners' kinds: the kind most of them have,
// the second kind if that's two and two. 1 rough, 11 all of the kind 1, or 0
extern "C" int __stdcall FUN_006abbd0(const int *corners)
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

extern "C" int DAT_00749418;            // how much a building's edge may rise in a tile,
extern "C" int DAT_00749420;            // how much a tile may bend,
extern "C" int DAT_00749424;            // and how much it may rise

static __forceinline int lower(int a, int b) { return a < b ? a : b; }
static __forceinline int higher(int a, int b) { return a >= b ? a : b; }

// Whether a tile of these four corners' heights is flat enough: the slope
// too, along the diagonal its lowest and highest corners say
extern "C" int __stdcall FUN_006af180(const int *heights)
{
    int lowest = min(min(heights[0], heights[1]), min(heights[2], heights[3]));
    int highest = max(max(heights[0], heights[1]), max(heights[2], heights[3]));
    if (highest - lowest > DAT_00749424)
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
    if (abs(bend) > DAT_00749420)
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
            int least = higher(near_one - DAT_00749418,                         \
                               near_one * 2 - DAT_00749418 - far_one);          \
            int most = lower(near_one + DAT_00749418,                           \
                             near_one * 2 - far_one + DAT_00749418);            \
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
extern "C" int __stdcall FUN_006ae180(RECT tiles, const RECT *edges, int *height,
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
    SIDE(tiles.left, tiles.right, &DAT_0099c8b8[tiles.top - 2][tiles.left], 0x100, 0, 1,
         north_low, north_high, north)
    SIDE(tiles.left, tiles.right, &DAT_0099c8b8[tiles.bottom + 2][tiles.left], 0, 0x100, 1,
         south_low, south_high, south)
    SIDE(tiles.top, tiles.bottom, &DAT_0099c8b8[tiles.top][tiles.left - 2], 1, 0, 0x100, west_low, west_high, west)
    SIDE(tiles.top, tiles.bottom, &DAT_0099c8b8[tiles.top][tiles.right + 2], 0, 1, 0x100,
         east_low, east_high, east)
    if (!north && !south && !west && !east)
        return 0;
    int sum = 0, count = 0;
    for (int y = tiles.top; y <= tiles.bottom; y++)
        for (int x = tiles.left; x <= tiles.right; x++) {
            sum += DAT_0099c8b8[y][x];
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

extern "C" int DAT_0074119c;
extern "C" int DAT_007411a0;
extern "C" const WCHAR DAT_007536a8[];   // %d

// A number shown in the resources' window, as the money it's worth
static __forceinline void show_worth(Class_0073b1bc *const &window, int id, int resources)
{
    LSType_00715ff0 text;
    text.init();
    LS_00408f00(&text, DAT_007536a8, (unsigned)(resources * DAT_007411a0) / DAT_0074119c);
    window->FUN_0062af90(id, text.field_0->field_c);
    text.release();
}

void Class_0073cd9c::FUN_006b0480(int left, int top, int right, int bottom, int keys)
{
    if (keys & 1) {
        for (int y = top; y < bottom; y++)
            for (int x = left; x < right; x++) {
                int now = DAT_009bc8b8[y][x] + field_8f0;
                if (now > 255)
                    now = 255;
                field_8f4 += now - DAT_009bc8b8[y][x];
                DAT_009bc8b8[y][x] = now;
                tell_map(4, x, y, 0);
            }
    } else if (keys & 2) {
        for (int y = top; y < bottom; y++)
            for (int x = left; x < right; x++) {
                int now = DAT_009bc8b8[y][x] - field_8f0;
                if (now <= 0)
                    now = 0;
                field_8f4 += now - DAT_009bc8b8[y][x];
                DAT_009bc8b8[y][x] = now;
                tell_map(4, x, y, 0);
            }
    }
    if (keys)
        show_worth(field_14d4[3], 0x52d, field_8f4);
}

extern "C" DWORD DAT_00a40294[];        // the way back, 2 bits a step, 16 steps in each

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
extern "C" int __stdcall FUN_006be830(int x, int y, const RECT *edges)
{
    DWORD *way = DAT_00a40294;
    int shift = 30;
    for (int row = edges->top; row < edges->bottom; row++)
        memset(&DAT_00a469ec[row][edges->left], 0, (edges->right - edges->left) * sizeof(WORD));
    if (x < edges->left || x >= edges->right || y < edges->top || y >= edges->bottom)
        return 0;
    int sum = DAT_009bc8b8[y][x];
    DAT_00a469ec[y][x] = 1;
    unsigned direction = 0;
    for (;;) {
        while (direction < 4) {
            walk(direction, x, y);
            if (x > edges->left && x < edges->right && y > edges->top && y < edges->bottom
                && DAT_00a469ec[y][x] == 0 && DAT_009bc8b8[y][x] > 0) {
                DAT_00a469ec[y][x] = 1;
                sum += DAT_009bc8b8[y][x];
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
        if (way < DAT_00a40294)
            return sum;
        direction = *way >> shift & 3;
        *way &= ~3 << shift;
        walk_back(direction, x, y);     // the same direction again: its tile is seen now
    }
}

extern "C" int DAT_009dcd8c;            // the tile the mouse is over
extern "C" int DAT_009dcd90;

void Class_0073cd9c::FUN_006be6f0()
{
    Class_0073a940 *level = DAT_00767abc;
    int x, y;
    for (y = level->field_8.top; y < level->field_8.bottom; y++)
        for (x = level->field_8.left; x < level->field_8.right; x++)
            DAT_00a469ec[y][x] = 0;
    int column = DAT_009dcd8c, row = DAT_009dcd90, resources;
    if (column >= 0 && row >= 0 && DAT_009bc8b8[row][column] > 0)
        resources = FUN_006be830(column, row, &level->field_8);
    else
        resources = 0;
    LSType_00715ff0 text;
    text.init();
    LS_00408f00(&text, DAT_007536a8, (unsigned)(DAT_007411a0 * resources) / DAT_0074119c);
    field_14d4[3]->FUN_0062af90(0x52e, text.field_0->field_c);
    text.release();
}

// --- the heights ------------------------------------------------------------

// A point of the ground at another height, and what stands on it with it
static __forceinline void set_ground(int x, int y, int height)
{
    int old = DAT_0099c8b8[y][x];
    DAT_0099c8b8[y][x] = height;
    tell_map(2, x, y, 0);
    DAT_0095c8b8[0][y][x] += height - old;
}

const int LOWEST = 0x300;               // the ground's bounds: below, the water's floor,
const int HIGHEST = 0x1a3f;             // and above, what 13 bits leave

extern "C" int __stdcall FUN_0056b430(int left, int top, int right, int bottom, int layer, int now);

int Class_0073cd9c::FUN_006ab5f0(int how)
{
    Class_0073a940 *level = DAT_00767abc;
    int lowest = HIGHEST, highest = LOWEST;
    int x, y;
    if (how == 2) {
        for (y = level->field_8.top; y < level->field_8.bottom; y++)
            for (x = level->field_8.left; x < level->field_8.right; x++) {
                if (DAT_0099c8b8[y][x] < LOWEST)
                    set_ground(x, y, LOWEST);
                else if (DAT_0099c8b8[y][x] > HIGHEST)
                    set_ground(x, y, HIGHEST);
            }
        return 1;
    }
    for (y = level->field_8.top; y < level->field_8.bottom; y++)
        for (x = level->field_8.left; x < level->field_8.right; x++) {
            int height = DAT_0099c8b8[y][x];
            if (highest < height)
                highest = height;
            else if (lowest > height)
                lowest = height;
        }
    if (how != 1 && highest <= HIGHEST && lowest >= LOWEST)
        return 0;
    DAT_00a66a1c &= ~2;
    int room = lowest - highest + (HIGHEST - LOWEST);
    if (room <= 0) {
        room = 0;
        DAT_00a66a1c |= 2;
    }
    int rise = room / 2 - lowest + LOWEST;
    for (y = level->field_8.top; y < level->field_8.bottom; y++)
        for (x = level->field_8.left; x < level->field_8.right; x++) {
            int height = DAT_0099c8b8[y][x] + rise;
            if (height < LOWEST)
                height = LOWEST;
            else if (height > HIGHEST)
                height = HIGHEST;
            set_ground(x, y, height);
            int water = DAT_008180a0[y][x] & 0x1fff;
            if (water) {
                water += rise;
                if (water < 0)
                    water = 0;
                else if (water > HIGHEST)
                    water = HIGHEST;
                DAT_008180a0[y][x] = DAT_008180a0[y][x] & 0xe000 | water;
                tell_map(2, x, y, 0);
            }
        }
    for (int i = 0; i < 3; i++) {
        Class_0073c828 *view = view_by_index(i);
        if (view)
            camera(view)->FUN_0065b060(-1, -1, 1);
    }
    if (rise == 0)
        return 0;
    int middle = (highest - lowest) / 2 + rise + lowest;
    if (middle > HIGHEST)
        middle = HIGHEST;
    level->field_2c = middle;
    if (DAT_009d08c4 == level)
        FUN_0056b430(-1, -1, -1, -1, -1, 1);
    for (y = level->field_8.top >> 2; y < level->field_8.bottom >> 2; y++)
        for (x = level->field_8.left >> 2; x < level->field_8.right >> 2; x++) {
            Class_00733c70 *&cell = DAT_009cc8b8[y * GRID_WIDTH + x];
            int index = -1;
            while (List<Inline>::next_live(cell, index)) {
                Class_00730aec *object = (Class_00730aec *)cell->field_4[index];
                Type_004127b0 position(0, 0, 0);
                position.copy(object->field_24);
                if (position.layer() != 0)
                    continue;
                BYTE directions[3];
                directions[0] = object->field_2a;
                directions[1] = object->field_2b;
                directions[2] = object->field_2c;
                // One that floats or stands in the water is at its height
                unsigned stands;
                if (is_kind(object, 0xc00101)
                    && ((stands = object->field_10[38] >> 3 & 7) == 2 || stands == 1))
                    position.field_4
                        = DAT_008180a0[position.tile_y()][position.tile_x()] & 0x1fff;
                else {
                    int height = position.field_4 + rise;
                    if (height >= HIGHEST)
                        height = HIGHEST;
                    else if (height < 0)
                        height = 0;
                    position.field_4 = height;
                }
                object->FUN_00477700(&position, directions, 0);
            }
        }
    return 1;
}

// The ground upside down, its lowest point 0x300 high
extern "C" int FUN_006b6280()
{
    Class_0073a940 *level = DAT_00767abc;
    int highest = 0;
    int x, y;
    for (y = level->field_8.top; y < level->field_8.bottom; y++)
        for (x = level->field_8.left; x < level->field_8.right; x++)
            if (DAT_0099c8b8[y][x] > highest)
                highest = DAT_0099c8b8[y][x];
    for (y = level->field_8.top; y < level->field_8.bottom; y++)
        for (x = level->field_8.left; x < level->field_8.right; x++)
            set_ground(x, y, highest - DAT_0099c8b8[y][x] + 0x300);
    level->FUN_00561180(&level->field_8, 0);
    for (int i = 0; i < 3; i++) {
        Class_0073c828 *view = view_by_index(i);
        if (view)
            camera(view)->FUN_0065b060(-1, -1, 1);
    }
    return 1;
}

// The ground made rough: each point up or down by a little (its argument
// isn't used)
extern "C" void __stdcall FUN_006bd520(int)
{
    Class_0073a940 *level = DAT_00767abc;
    for (int y = level->field_8.top; y < level->field_8.bottom; y++)
        for (int x = level->field_8.left; x < level->field_8.right; x++) {
            int random = land_random();
            if (random < 0x4000)
                set_ground(x, y, DAT_0099c8b8[y][x] - (random & 0x31));
            else
                set_ground(x, y, (random & 0x31) + DAT_0099c8b8[y][x]);
        }
    level->FUN_00561180(&level->field_8, 0);
}

// A height kept within a step of its two neighbours in a triangle's three,
// and between them where it can't be
extern "C" int __stdcall FUN_006c4a80(int *heights, int corner, int step)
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
    int turned = DAT_008780a0[y + beside[1]][x + beside[0]] & 0x80;
    return direction & 2 ? !turned : turned;
}

static __forceinline void set_water(int x, int y, int height)
{
    DAT_008180a0[y][x] = DAT_008180a0[y][x] & 0xe000 | height;
    tell_map(2, x, y, 0);
}

// The water at a height from a point on, over every point next to it whose
// water is lower (rising) or higher, to the shore: the points from the first
// to the last it came to, or four times -1 if the way back is too long. The
// way back has 3 bits a step, ten steps in each number
static __forceinline RECT fill_water(int x, int y, int height, int rising, int room)
{
    Class_0073a940 *level = DAT_00767abc;
    int shift = 27, place = 0, direction = 0;
    RECT filled;
    filled.left = filled.right = x;
    filled.top = filled.bottom = y;
    DAT_00a40294[0] = 0;
    set_water(x, y, height);
    for (;;) {
        while (direction < 8) {
            int next_x = x + step_x(direction), next_y = y + step_y(direction);
            int goes = 0;
            if (next_x > level->field_8.left && next_x < level->field_8.right
                && next_y > level->field_8.top && next_y < level->field_8.bottom) {
                int water = DAT_008180a0[next_y][next_x] & 0x1fff;
                if (rising ? water < height : water > height) {
                    int ground = DAT_0099c8b8[next_y][next_x];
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
            DAT_00a40294[place] |= direction << shift;
            direction = 0;
            shift -= 3;
            if (shift < 0) {
                if (++place >= room) {
                    RECT none = {-1, -1, -1, -1};
                    return none;
                }
                shift = 27;
                DAT_00a40294[place] = 0;
            }
        }
        shift += 3;
        if (shift > 27) {
            shift = 0;
            place--;
        }
        if (place < 0)
            return filled;
        direction = DAT_00a40294[place] >> shift & 7;
        DAT_00a40294[place] &= ~7 << shift;
        x -= step_x(direction);         // the same direction again: its water is right now
        y -= step_y(direction);
    }
}

extern "C" RECT __stdcall FUN_006b08a0(int x, int y, int height)    // raised,
{
    return fill_water(x, y, height, 1, 6604);
}

extern "C" RECT __stdcall FUN_006b0cd0(int x, int y, int height)    // or lowered
{
    const RECT &edges = DAT_00767abc->field_8;
    return fill_water(x, y, height, 0,
                      (edges.bottom - edges.top + 1) * (edges.right - edges.left + 1));
}

RECT Class_0073cd9c::FUN_006b0710(int x, int y, int keys)
{
    Class_0073a940 *level = DAT_00767abc;
    int raised = keys & 1;
    if (raised && !(field_1114 & 1)) {
        for (int row = level->field_8.top; row < level->field_8.bottom; row++)
            for (int column = level->field_8.left; column < level->field_8.right; column++)
                DAT_00a469ec[row][column] = DAT_008180a0[row][column] & 0x1fff;
    }
    int ground = lower(DAT_0099c8b8[y][x], DAT_0099c8b8[y][x + 1]);
    ground = lower(ground, DAT_0099c8b8[y + 1][x]);
    ground = lower(ground, DAT_0099c8b8[y + 1][x + 1]);
    int water = DAT_008180a0[y][x] & 0x1fff;
    if (raised)
        return FUN_006b08a0(x, y, max(water, ground) + 5);
    if (keys & 2) {
        if (water - ground > -5)
            water -= 5;
        return FUN_006b0cd0(x, y, water);
    }
    return DAT_00a469c8;
}

// The water of the tiles that have any run over what's around them:
// DAT_00a469c8 grows by the tiles it covers
extern "C" void __stdcall FUN_006b1160(int left, int top, int right, int bottom)
{
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++) {
            int water = DAT_008180a0[y][x] & 0x1fff;
            if (water > DAT_0099c8b8[y][x]) {
                RECT run = FUN_006b08a0(x, y, water);
                if (run.right > run.left && run.bottom > run.top) {
                    if (DAT_00a469c8.left >= run.left)
                        DAT_00a469c8.left = run.left;
                    if (DAT_00a469c8.top >= run.top)
                        DAT_00a469c8.top = run.top;
                    if (DAT_00a469c8.right <= run.right)
                        DAT_00a469c8.right = run.right;
                    if (DAT_00a469c8.bottom <= run.bottom)
                        DAT_00a469c8.bottom = run.bottom;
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
    left = higher(left, DAT_00767abc->field_8.left + 1);
    top = higher(top, DAT_00767abc->field_8.top + 1);
    right = lower(right, DAT_00767abc->field_8.right - 1);
    bottom = lower(bottom, DAT_00767abc->field_8.bottom - 1);
    for (int y = top; y <= bottom; y++)
        for (int x = left; x <= right; x++) {
            DWORD *tile = &DAT_008dc8a0[y][x];
            if (!(tile[0] & 0x10) && !(tile[1] & 0x20) && !(DAT_008dc8a0[y + 1][x] & 0x10)
                && !(tile[0] & 0xe0) && !(DAT_008dc8a0[y + 1][x + 1] & 0x40)
                && !(DAT_008dc8a0[y + 1][x - 1] & 0x80))
                return 0;
        }
    return 1;
}

// --- the objects and the tunnels --------------------------------------------

// The first object of the kind 0x1020201 or 0x201 on a tile: its slot 16
extern "C" void __stdcall FUN_006b1500(int x, int y)
{
    Class_00733c70 *&cell = DAT_009cc8b8[(y >> 2) * GRID_WIDTH + (x >> 2)];
    int index = -1;
    while (List<Inline>::next_live(cell, index)) {
        Class_00730aec *object = (Class_00730aec *)cell->field_4[index];
        if ((object->FUN_00404110() & 0x1020201) == 0x1020201
            || (object->FUN_00404110() & 0x201) == 0x201) {
            Type_004127b0 position = object->field_24;
            if (position.tile_x() == x && position.tile_y() == y) {
                object->FUN_00476a20(0);
                return;
            }
        }
    }
}

// The tunnels' walls again, by which of the tiles around have a tunnel
extern "C" int __stdcall FUN_006b9ac0(int left, int top, int right, int bottom)
{
    for (int y = top; y < bottom; y++)
        for (int x = left; x < right; x++) {
            DWORD *tile = &DAT_008dc8a0[y][x];
            if (tile[0] & TUNNEL) {
                if (tile[1] & TUNNEL)
                    tile[1] |= 0x200;
                else
                    tile[1] &= ~0x200;
                if (DAT_008dc8a0[y - 1][x] & TUNNEL) {
                    tile[0] |= 0x100;
                    if (tile[1] & TUNNEL && DAT_008dc8a0[y - 1][x + 1] & TUNNEL)
                        tile[0] |= 0x800;
                    else
                        tile[0] &= ~0x800;
                    if (tile[-1] & TUNNEL && DAT_008dc8a0[y - 1][x - 1] & TUNNEL)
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
    if (FUN_00403080(-1))
        return surface(camera(FUN_00403080(-1)));
    return 0;
}

// The tunnels' tiles marked (seen from the surface) or no longer
extern "C" void __stdcall FUN_006b99b0(int shown)
{
    Class_0073a940 *level = DAT_00767abc;
    if (shown) {
        if (view_surface()) {
            for (int y = level->field_8.top; y < level->field_8.bottom; y++)
                for (int x = level->field_8.left; x < level->field_8.right; x++)
                    if (DAT_008dc8a0[y][x] & TUNNEL)
                        DAT_008dc8a0[y][x] = DAT_008dc8a0[y][x] & ~0x7000000 | 0xc00000;
        }
    } else {
        for (int y = level->field_8.top; y < level->field_8.bottom; y++)
            for (int x = level->field_8.left; x < level->field_8.right; x++)
                if (DAT_008dc8a0[y][x] & TUNNEL)
                    DAT_008dc8a0[y][x] &= ~0x7c00000;
    }
}

extern "C" BYTE DAT_007b00a0[256][256];

// The console's command of 0x7543b4: every tunnel within the border filled
extern "C" void __stdcall FUN_006baf00()
{
    Class_0073a940 *level = DAT_00767abc;
    int border = level->field_34;
    const RECT &edges = level->field_8;
    for (int y = edges.top + border; y < edges.bottom - border; y++)
        for (int x = edges.left + border; x < edges.right - border; x++) {
            DAT_008dc8a0[y][x] &= ~TUNNEL;
            tell_map(1, x, y, 1);
            tell_map(1, x, y, 1);
            DAT_0095c8b8[1][y][x] += 0x200;
            DAT_007b00a0[y][x] = 0x40;
            DAT_008dc8a0[y][x] &= ~0xd00;
            DAT_008dc8a0[y][x + 1] &= ~0x200;
        }
}

// --- the slopes' noise ------------------------------------------------------

extern "C" int DAT_00a3fa4c[0x202];     // the numbers 0 to 255 shuffled, twice and two more
extern "C" float DAT_00a3ea3c[0x202][2];    // and a direction for each

// The noise's numbers made
extern "C" void FUN_006b6130()
{
    int i;
    for (i = 0; i < 256; i++) {
        DAT_00a3fa4c[i] = i;
        for (int j = 0; j < 2; j++)
            DAT_00a3ea3c[i][j] = (land_random() % 512 - 256) * (1.0f / 256);
        // (Lost Souls multiplies by the reciprocal, the first game divided twice: other last bits)
        float shorter = 1.0f / (float)sqrt(DAT_00a3ea3c[i][0] * DAT_00a3ea3c[i][0]
                                           + DAT_00a3ea3c[i][1] * DAT_00a3ea3c[i][1]);
        DAT_00a3ea3c[i][0] = shorter * DAT_00a3ea3c[i][0];
        DAT_00a3ea3c[i][1] = shorter * DAT_00a3ea3c[i][1];
    }
    while (--i) {
        int number = DAT_00a3fa4c[i];
        int other = land_random() & 0xff;
        DAT_00a3fa4c[i] = DAT_00a3fa4c[other];
        DAT_00a3fa4c[other] = number;
    }
    for (i = 0; i < 256 + 2; i++) {
        DAT_00a3fa4c[256 + i] = DAT_00a3fa4c[i];
        for (int j = 0; j < 2; j++)
            DAT_00a3ea3c[256 + i][j] = DAT_00a3ea3c[i][j];
    }
}

// The noise at a point: between the directions of the four corners of its
// square (Perlin's, with 3 t t - 2 t t t)
static __forceinline float along(int number, float x, float y)
{
    return y * DAT_00a3ea3c[number][1] + x * DAT_00a3ea3c[number][0];
}

extern "C" float __stdcall FUN_006b5ff0(const float *point)
{
    float x = point[0] + 4096.0f;
    int column = (int)x & 255, next_column = column + 1 & 255;
    float right = x - (int)x, left = right - 1.0f;
    float y = point[1] + 4096.0f;
    int row = (int)y & 255, next_row = row + 1 & 255;
    float below = y - (int)y, above = below - 1.0f;
    int first = DAT_00a3fa4c[column], second = DAT_00a3fa4c[next_column];
    float across = (3.0f - (right + right)) * right * right;
    float a = along(DAT_00a3fa4c[first + row], right, below);
    float b = along(DAT_00a3fa4c[second + row], left, below);
    float upper = (b - a) * across + a;
    a = along(DAT_00a3fa4c[first + next_row], right, above);
    b = along(DAT_00a3fa4c[second + next_row], left, above);
    float lower = (b - a) * across + a;
    return (lower - upper) * ((3.0f - (below + below)) * below * below) + upper;
}

// --- a ground made up -------------------------------------------------------

// The level's heights made up: noise added ever finer, its amount changed by
// a factor each time, then the whole raised or lowered to where the lowest is
// 0x800. With flat they all start from there
void Class_0073cd9c::FUN_006b5ca0(int times, float amount, float factor, int flat)
{
    Class_0073a940 *level = DAT_00767abc;
    float lowest = 1e10f;
    int x, y;
    if (flat)
        for (y = level->field_8.top; y < level->field_8.bottom; y++)
            for (x = level->field_8.left; x < level->field_8.right; x++)
                set_ground(x, y, 0x800);
    for (int size = 3; times > 0; times--, size += 3) {
        float across = (float)size / (level->field_8.right - level->field_8.left);
        float down = (float)size / (level->field_8.bottom - level->field_8.top);
        float point[2];
        FUN_006b6130();
        point[1] = 0;
        for (y = level->field_8.top; y < level->field_8.bottom; y++) {
            point[0] = 0;
            for (x = level->field_8.left; x < level->field_8.right; x++) {
                int height = DAT_0099c8b8[y][x];
                set_ground(x, y, (WORD)(int)(FUN_006b5ff0(point) * amount + height));
                point[0] += across;
            }
            point[1] += down;
        }
        amount *= factor;
    }
    for (y = level->field_8.top; y < level->field_8.bottom; y++)
        for (x = level->field_8.left; x < level->field_8.right; x++)
            if (DAT_0099c8b8[y][x] < lowest)
                lowest = DAT_0099c8b8[y][x];
    float raised = 2048.0f - lowest;
    for (y = level->field_8.top; y < level->field_8.bottom; y++)
        for (x = level->field_8.left; x < level->field_8.right; x++)
            set_ground(x, y, (WORD)(int)(DAT_0099c8b8[y][x] + raised));
    for (int i = 0; i < 3; i++) {
        Class_0073c828 *view = view_by_index(i);
        if (view)
            camera(view)->FUN_0065b060(-1, -1, 1);
    }
}

// Kinds by height, a fifth of what's between the lowest and the highest
// each: 5, both by chance, 4, both by chance, 0. Then a point none of its
// neighbours is like gets the kind of the one above it to the left
void Class_0073cd9c::FUN_006ba4c0(RECT)
{
    Class_0073a940 *level = DAT_00767abc;
    int highest = -1, lowest = 0x3300;
    int x, y;
    for (y = level->field_8.top + 1; y < level->field_8.bottom; y++)
        for (x = level->field_8.left + 1; x < level->field_8.right; x++) {
            int height = DAT_0099c8b8[y][x];
            if (height > highest)
                highest = height;
            if (height < lowest)
                lowest = height;
        }
    int limits[4];
    int fifth = (highest - lowest) / 5;
    for (int i = 0; i < 4; i++)
        limits[i] = lowest + fifth * (i + 1);
    for (y = level->field_8.top; y < level->field_8.bottom; y++)
        for (x = level->field_8.left; x < level->field_8.right; x++) {
            int height = DAT_0099c8b8[y][x];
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
    FUN_006ba8f0(0.2f);
    for (y = level->field_8.top + 1; y < level->field_8.bottom - 1; y++)
        for (x = level->field_8.left + 1; x < level->field_8.right - 1; x++) {
            int kind = kind_at(x, y);
            if (kind != kind_at(x - 1, y - 1) && kind != kind_at(x, y - 1) && kind != kind_at(x + 1, y - 1)
                && kind != kind_at(x + 1, y) && kind != kind_at(x + 1, y + 1) && kind != kind_at(x, y + 1)
                && kind != kind_at(x - 1, y + 1) && kind != kind_at(x - 1, y))
                set_kind(x, y, kind_at(x - 1, y - 1));
        }
    int kept = DAT_00a66a20;
    DAT_00a66a20 = 1;
    level->FUN_00561180(&level->field_8, 0);
    DAT_00a66a20 = kept;
}
