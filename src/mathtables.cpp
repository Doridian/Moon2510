// The tables made at the start (src/mathtables.cpp's own static does it):
// sines, cosines and tangents by 256ths of a turn, lengths, the bits of a
// byte, and a table of random bytes that is the same every time.
#include <windows.h>
#include <math.h>
#include <stdlib.h>
#include "terrain.h"

#define TURN 256
#define PI 3.1415926535

extern "C" float DAT_00a69500[TURN];            // the tangents
extern "C" WORD DAT_00a673fc[65][65];           // the length of (x, y), rounded down
extern "C" BYTE DAT_00a671fc[256];              // how many bits a byte has set
extern "C" BYTE DAT_00a672fc[256];              // the random bytes

class Type_006fe330 {
public:
    Type_006fe330 *FUN_006fe330();      // the constructor: it holds nothing itself
};

Type_006fe330 *Type_006fe330::FUN_006fe330()
{
    int i;
    for (i = 0; i < TURN; i++) {
        double angle = i * (2 * PI / TURN);
        DAT_00a69d00[i] = (float)sin(angle);
        DAT_00a69900[i] = (float)cos(angle);
        DAT_00a69500[i] = (float)tan(angle);
    }
    for (int y = 0; y < 65; y++)
        for (int x = 0; x <= y; x++)
            DAT_00a673fc[x][y] = DAT_00a673fc[y][x] = (WORD)sqrt((double)(x * x + y * y));
    for (i = 0; i < 256; i++) {
        BYTE bits = 0;
        for (int bit = 0; bit < 8; bit++)
            if (i & (1 << bit))
                bits++;
        DAT_00a671fc[i] = bits;
    }
    srand(17);
    for (i = 0; i < 256; i++)
        DAT_00a672fc[i] = rand() * 255 / RAND_MAX;
    return this;
}

extern "C" Type_006fe330 DAT_00a6a100;
extern "C" void FUN_006fe320()
{
    DAT_00a6a100.FUN_006fe330();
}
