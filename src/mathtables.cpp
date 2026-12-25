// The tables made at the start (src/mathtables.cpp's own static does it):
// sines, cosines and tangents by 256ths of a turn, lengths, the bits of a
// byte, and a table of random bytes that is the same every time.
#include <windows.h>
#include <math.h>
#include <stdlib.h>
#include "terrain.h"

#define TURN 256
#define PI 3.1415926535

extern "C" float g_tangents[TURN];              // the tangents
extern "C" WORD g_lengths[65][65];              // the length of (x, y), rounded down
extern "C" BYTE g_bit_counts[256];              // how many bits a byte has set
extern "C" BYTE g_random_bytes[256];            // the random bytes

class MathTables {
public:
    MathTables *construct();            // the constructor: it holds nothing itself
};

MathTables *MathTables::construct()
{
    int i;
    for (i = 0; i < TURN; i++) {
        double angle = i * (2 * PI / TURN);
        g_sines[i] = (float)sin(angle);
        g_cosines[i] = (float)cos(angle);
        g_tangents[i] = (float)tan(angle);
    }
    for (int y = 0; y < 65; y++)
        for (int x = 0; x <= y; x++)
            g_lengths[x][y] = g_lengths[y][x] = (WORD)sqrt((double)(x * x + y * y));
    for (i = 0; i < 256; i++) {
        BYTE bits = 0;
        for (int bit = 0; bit < 8; bit++)
            if (i & (1 << bit))
                bits++;
        g_bit_counts[i] = bits;
    }
    srand(17);
    for (i = 0; i < 256; i++)
        g_random_bytes[i] = rand() * 255 / RAND_MAX;
    return this;
}

extern "C" MathTables g_math_tables;
extern "C" void make_math_tables()
{
    g_math_tables.construct();
}
