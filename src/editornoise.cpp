// The map editor's ground made by itself: heights whose waves fall off with
// their length by a power, made as a spectrum at random and turned into a
// field by a Fourier transform (add_fractal_ground, fourier_transform, MapEditor::roughen_kinds).
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include "editor.h"
#include "string.h"
#include "view.h"
#include "port.h"

extern "C" const char g_two_floats_format[];  // %f,%f
extern "C" const char g_margins_format[];  // %d,%f,%f

struct Complex {
    float real;
    float imaginary;
};

extern "C" int __stdcall add_fractal_ground(const char *text, int flat);
extern "C" void __stdcall fourier_transform(Complex *data, const int *sizes, int dimensions, int inverse);
extern "C" void __stdcall find_water(int left, int top, int right, int bottom);

const int DRAWS = 4;                    // the numbers added up for one of about a normal spread

// A number at random whose spread is about normal
static __forceinline double normal_random()
{
    double sum = 0;
    for (int i = 0; i < DRAWS; i++)
        sum += land_random() * (1 / 32767.0);
    double middle = sqrt(3.0 * DRAWS);
    return 2 * middle * sum * (1.0 / DRAWS) - middle;
}

// One wave of the spectrum, by its number across and down
static __forceinline void random_wave(Complex &wave, int across, int down, float power)
{
    float phase = (float)(land_random() * (6.283185005187988 / 32767.0));
    double size;
    if (across == 0 && down == 0)
        size = 0;
    else
        size = pow(down * down + across * across, power) * normal_random();
    wave.real = (float)(cos(phase) * size);
    wave.imaginary = (float)(sin(phase) * size);
}

// A field at random over a level, as wide and as high as a power of 2: how
// smooth it is, 1 a little and 3 much
static __forceinline Complex *random_field(const Level *level, float smooth, int &wide, int &high)
{
    wide = level->edges.right - level->edges.left > 0x40 ? 0x100 : 0x40;
    high = level->edges.bottom - level->edges.top > 0x40 ? 0x100 : 0x40;
    float power = (float)((smooth + 1.0) * -0.5);
    int half_high = high / 2, half_wide = wide / 2;
    Complex *field = (Complex *)allocate_cleared((high + 1) * (wide + 1) * sizeof(Complex));
    int x, y;
    // Each wave and its mirror's: the field is real
    for (x = 0; x <= half_wide; x++) {
        int mirror_x = x ? wide - x : 0;
        for (y = 0; y <= half_high; y++) {
            int mirror_y = y ? high - y : 0;
            Complex wave;
            random_wave(wave, x, y, power);
            field[y * wide + x] = wave;
            field[mirror_y * wide + mirror_x].real = wave.real;
            field[mirror_y * wide + mirror_x].imaginary = -wave.imaginary;
        }
    }
    field[half_wide].imaginary = 0;
    field[half_high * wide].imaginary = 0;
    field[half_high * wide + half_wide].imaginary = 0;
    for (x = 1; x < half_wide; x++)
        for (y = 1; y < half_high; y++) {
            Complex wave;
            random_wave(wave, x, y, power);
            field[(high - y) * wide + x] = wave;
            field[y * wide + wide - x].real = wave.real;
            field[y * wide + wide - x].imaginary = -wave.imaginary;
        }
    int sizes[2] = {wide, high};
    fourier_transform(field - 1, sizes - 1, 2, 1);
    return field;
}

// The level's ground made at random. The text has two numbers: how smooth it
// is, and how high. It's added to the ground there is, or without it if flat
extern "C" int __stdcall add_fractal_ground(const char *text, int flat)
{
    Level *level = g_current_level;
    float smooth, factor;
    if (sscanf(text, g_two_floats_format, &smooth, &factor) < 2)
        return 0;
    int wide, high;
    Complex *field = random_field(level, smooth, wide, high);
    int x, y;
    int width = level->edges.right - level->edges.left;
    int height = level->edges.bottom - level->edges.top;
    float lowest = 1e10f, highest = -1e10f;
    for (y = 0; y < height; y++)
        for (x = 0; x < width; x++) {
            float value = field[y * wide + x].real;
            if (lowest > value)
                lowest = value;
            if (highest < value)
                highest = value;
        }
    KeptFloat range = highest - lowest;
    KeptFloat left = (HIGHEST - LOWEST) - range * factor;
    if (left <= 0) {                    // too high: as high as it can be
        left = 0;
        factor = (HIGHEST - LOWEST) / (float)range;    // (this one it rounds)
        g_editor_bits |= 2;
    }
    float base = left * 0.5f - lowest * factor + LOWEST;
    for (y = 0; y < height; y++)
        for (x = 0; x < width; x++) {
            KeptFloat value = field[y * wide + x].real * factor + base;
            if (!flat)
                value += g_ground_height[y][x];
            if (value < LOWEST)
                value = LOWEST;
            else if (value > HIGHEST)
                value = HIGHEST;
            set_ground(x, y, (WORD)(int)value);
        }
    for (int i = 0; i < 3; i++) {
        View *view = view_by_index(i);
        if (view)
            camera(view)->look_at(-1, -1, 1);
    }
    deallocate(field);
    return 1;
}

// The Fourier transform of a field of any number of dimensions, in its place.
// Both arrays count from 1; the sizes are powers of 2
extern "C" void __stdcall fourier_transform(Complex *data, const int *sizes, int dimensions, int inverse)
{
    int total = 1;
    int sign = (inverse == 0) * 2 - 1;
    int before = 1;                     // the numbers in the dimensions done
    int i;
    for (i = 1; i <= dimensions; i++)
        total *= sizes[i];
    for (int dimension = dimensions; dimension >= 1; dimension--) {
        int through = sizes[dimension] * before;
        int last = total / through * through;
        int first, at, to;
        // The numbers put in the order of their indexes' bits turned round
        int turned = 1;
        for (at = 1; at <= through; at += before) {
            if (at < turned)
                for (first = at; first <= at + before - 1; first++)
                    for (to = first; to <= last; to += through) {
                        Complex kept = data[to];
                        data[to] = data[turned + to - at];
                        data[turned + to - at] = kept;
                    }
            int bit = through;
            while (bit >= before * 2 && turned * 2 > bit) {
                turned -= bit / 2;
                bit >>= 1;
            }
            turned += bit / 2;
        }
        // Pairs, pairs of pairs and so on brought together
        for (int apart = before; apart < through;) {
            int step = apart * 2;
            double angle = sign * 6.283185005187988 / (step / before);
            double half = sin(angle * 0.5);
            float less = (float)(half * half * -2.0f);
            float turn = (float)sin(angle);
            double real = 1.0f, imaginary = 0.0f;
            for (int group = 1; group <= apart; group += before) {
                for (first = group; first <= group + before - 1; first++)
                    for (at = first; at <= last; at += step) {
                        double a = real * data[at + apart].real - imaginary * data[at + apart].imaginary;
                        double b = real * data[at + apart].imaginary + imaginary * data[at + apart].real;
                        data[at + apart].real = (float)(data[at].real - a);
                        data[at + apart].imaginary = (float)(data[at].imaginary - b);
                        data[at].real = (float)(data[at].real + a);
                        data[at].imaginary = (float)(data[at].imaginary + b);
                    }
                double old = real;
                real += real * less - imaginary * turn;
                imaginary = imaginary * (less + 1.0f) + old * turn;
            }
            apart = step;
        }
        before = through;
    }
}

// The kinds of the ground made uneven: where a field at random is high the
// kind 5 turns to 6, where it's low the kind 4 to 7. Then a point in each
// eight tiles by eight gets the bit 8, and no other
void MapEditor::roughen_kinds(float smooth)
{
    Level *level = g_current_level;
    float lowest = 1e10f, highest = -1e10f;
    int wide, high;
    Complex *field = random_field(level, smooth, wide, high);
    int width = level->edges.right - level->edges.left;
    int height = level->edges.bottom - level->edges.top;
    int x, y;
    for (x = 0; x < width; x++)
        for (y = 0; y < height; y++) {
            float value = field[y * wide + x].real;
            if (value < lowest)
                lowest = value;
            if (value > highest)
                highest = value;
        }
    float middle = (highest - lowest) * 0.5f + lowest;
    for (x = 0; x < width; x++)
        for (y = 0; y < height; y++) {
            if (kind_at(x, y) == 5) {
                if (field[y * wide + x].real > middle)
                    set_kind(x, y, 6);
            } else if (kind_at(x, y) == 4) {
                if (field[y * wide + x].real < middle)
                    set_kind(x, y, 7);
            }
        }
    for (y = level->edges.top; y < level->edges.bottom - 1; y++)
        for (x = level->edges.left; x < level->edges.right - 1; x++)
            g_terrain_kinds[y][x] &= ~8;
    for (y = level->edges.top; y < level->edges.bottom - 1; y += 8)
        for (x = level->edges.left; x < level->edges.right - 1; x += 8) {
            int at_x = x + (int)(land_random() * (float)(8 / 32767.0f));
            int at_y = y + (int)(land_random() * (float)(8 / 32767.0f));
            if (at_x < level->edges.right - 1 && at_y < level->edges.bottom - 1)
                g_terrain_kinds[at_y][at_x] |= 8;
        }
    deallocate(field);
}

// --- the level's border -----------------------------------------------------

// Which of the level's sides a tile is near, by bit
enum {
    WEST = 1,
    EAST = 2,
    NORTH = 4,
    SOUTH = 8
};

// How much of a tile's ground is the random one's: all of it at the level's
// edge, none so many tiles from it. The original's north-east corner takes the
// level's height for its width
static __forceinline float edge_share(const RECT &edges, int sides, int x, int y, int deep)
{
    float share;
    switch (sides) {
    case WEST:
        share = (float)(deep - x) / (deep - 1);
        break;
    case EAST:
        share = (float)(deep - edges.right + x) / (deep - 1);
        break;
    case NORTH:
        share = (float)(deep - y) / (deep - 1);
        break;
    case SOUTH:
        share = (float)(deep - edges.bottom + y) / (deep - 1);
        break;
    case NORTH | WEST:
        if (y < deep - x)
            return 1.0f;
        share = 2.0f - (float)x / deep - (float)y / deep;
        break;
    case NORTH | EAST:
        if (y < deep - edges.bottom + x)
            return 1.0f;
        share = (float)(x - edges.right) / deep + 2.0f - (float)y / deep;
        break;
    case SOUTH | WEST:
        if (y > edges.bottom - deep + x)
            return 1.0f;
        share = 2.0f - (float)x / deep + (float)(y - edges.bottom) / deep;
        break;
    case SOUTH | EAST:
        if (y > (edges.bottom - deep / 2) * 2 - x)
            return 1.0f;
        share = (float)(x - edges.right) / deep + (float)(y - edges.bottom) / deep + 2.0f;
        break;
    default:
        return 0;
    }
    return share < 0 ? 0 : share;
}

// The tiles near the level's edges made as the nearest ones further in: the
// kind and the height
static __forceinline void copy_outwards(const Level *level, const int &border)
{
    for (int y = level->edges.top; y < level->edges.bottom; y++)
        for (int x = level->edges.left; x < level->edges.right; x++) {
            int from_x, from_y;
            int sides = 0;
            if (x < border)
                sides = WEST;
            else if (x > level->edges.right - border - 1)
                sides = EAST;
            if (y < border)
                sides |= NORTH;
            else if (y > level->edges.bottom - border - 1)
                sides |= SOUTH;
            switch (sides) {
            case WEST:
                from_x = border;
                from_y = y;
                break;
            case EAST:
                from_x = level->edges.right - border - 1;
                from_y = y;
                break;
            case NORTH:
                from_x = x;
                from_y = border;
                break;
            case SOUTH:
                from_x = x;
                from_y = level->edges.bottom - border - 1;
                break;
            case NORTH | WEST:
                from_x = border;
                from_y = border;
                break;
            case NORTH | EAST:
                from_x = level->edges.right - border - 1;
                from_y = border;
                break;
            case SOUTH | WEST:
                from_x = border;
                from_y = level->edges.bottom - border - 1;
                break;
            case SOUTH | EAST:
                from_x = level->edges.right - border - 1;
                from_y = level->edges.bottom - border - 1;
                break;
            default:
                continue;
            }
            set_kind(x, y, kind_at(from_x, from_y));
            set_ground(x, y, g_ground_height[from_y][from_x]);
        }
}

const float MIDDLE_HEIGHT = 2048.0f;    // what the random ground goes up and down from,
const float TOP_HEIGHT = 12800.0f;      // and the highest there can be

// The console's command of g_editor_create_margins_name: the level's border made as the ground
// inside it. The text has its width in tiles and, if the ground is to be made
// rough there, how smooth and how high: then random ground is mixed in, twice
// as far from the edges
extern "C" void __stdcall editor_create_margins_command(const char *text)
{
    int border = 2;
    float smooth = -1.0f, factor = -1.0f;
    Level *level = g_current_level;
    if (sscanf(text, g_margins_format, &border, &smooth, &factor) < 1)
        return;
    copy_outwards(level, border);
    if (smooth < 0 || factor < 0) {
        level->ground_changed(&level->edges, 0);
        return;
    }
    int wide, high;
    Complex *field = random_field(level, smooth, wide, high);
    int width = level->edges.right - level->edges.left;
    int height = level->edges.bottom - level->edges.top;
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++) {
            int deep = border * 2;
            int sides = 0;
            if (x < deep)
                sides = WEST;
            else if (x > level->edges.right - deep)
                sides = EAST;
            if (y < deep)
                sides |= NORTH;
            else if (y > level->edges.bottom - deep)
                sides |= SOUTH;
            float share = edge_share(level->edges, sides, x, y, deep);
            float value = (1.0f - share) * g_ground_height[y][x]
                          + (field[y * wide + x].real * factor + MIDDLE_HEIGHT) * share;
            if (value < 0)
                value = 0;
            else if (value > TOP_HEIGHT)
                value = TOP_HEIGHT;
            set_ground(x, y, (WORD)(int)value);
        }
    find_water(level->edges.left, level->edges.top, level->edges.right, level->edges.bottom);
    deallocate(field);
    level->ground_changed(&level->edges, 0);
}
