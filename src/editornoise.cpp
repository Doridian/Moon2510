// The map editor's ground made by itself: heights whose waves fall off with
// their length by a power, made as a spectrum at random and turned into a
// field by a Fourier transform (0x6b63e0, 0x6b69d0).
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include "editor.h"
#include "string.h"
#include "view.h"

extern "C" const char DAT_0074f6c4[];   // %f,%f

struct Complex {
    float real;
    float imaginary;
};

extern "C" int __stdcall FUN_006b63e0(const char *text, int flat);
extern "C" void __stdcall FUN_006b69d0(Complex *data, const int *sizes, int dimensions, int inverse);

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

// The level's ground made at random. The text has two numbers: how smooth it
// is, and how high. It's added to the ground there is, or without it if flat
extern "C" int __stdcall FUN_006b63e0(const char *text, int flat)
{
    Class_0073a940 *level = DAT_00767abc;
    float smooth, factor;
    if (sscanf(text, DAT_0074f6c4, &smooth, &factor) < 2)
        return 0;
    int wide = level->field_8.right - level->field_8.left > 0x40 ? 0x100 : 0x40;
    int high = level->field_8.bottom - level->field_8.top > 0x40 ? 0x100 : 0x40;
    float power = (float)((smooth + 1.0) * -0.5);
    int half_high = high / 2, half_wide = wide / 2;
    Complex *field = (Complex *)FUN_006f32e0((high + 1) * (wide + 1) * sizeof(Complex));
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
    FUN_006b69d0(field - 1, sizes - 1, 2, 1);

    int width = level->field_8.right - level->field_8.left;
    int height = level->field_8.bottom - level->field_8.top;
    float lowest = 1e10f, highest = -1e10f;
    for (y = 0; y < height; y++)
        for (x = 0; x < width; x++) {
            float value = field[y * wide + x].real;
            if (lowest > value)
                lowest = value;
            if (highest < value)
                highest = value;
        }
    float range = highest - lowest;
    float left = (HIGHEST - LOWEST) - range * factor;
    if (left <= 0) {                    // too high: as high as it can be
        left = 0;
        factor = (HIGHEST - LOWEST) / range;
        DAT_00a66a1c |= 2;
    }
    float base = left * 0.5f - lowest * factor + LOWEST;
    for (y = 0; y < height; y++)
        for (x = 0; x < width; x++) {
            float value = field[y * wide + x].real * factor + base;
            if (!flat)
                value += DAT_0099c8b8[y][x];
            if (value < LOWEST)
                value = LOWEST;
            else if (value > HIGHEST)
                value = HIGHEST;
            set_ground(x, y, (WORD)(int)value);
        }
    for (int i = 0; i < 3; i++) {
        Class_0073c828 *view = view_by_index(i);
        if (view)
            camera(view)->FUN_0065b060(-1, -1, 1);
    }
    FUN_0071e2bc(field);
    return 1;
}

// The Fourier transform of a field of any number of dimensions, in its place.
// Both arrays count from 1; the sizes are powers of 2
extern "C" void __stdcall FUN_006b69d0(Complex *data, const int *sizes, int dimensions, int inverse)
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
