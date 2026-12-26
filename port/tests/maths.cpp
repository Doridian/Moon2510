// Whether the game's logic could tell one C library's sines from another's (docs/PORT.md,
// "For Windows"). They differ in a double's last digit, a part in 10^16, and the logic takes
// them in two places only: the tables of src/mathtables.cpp, rounded to floats, and a slope's
// angle in src/unitroot.cpp's tilt_of, cut to a whole number. So a difference only counts where
// a value lies next to where the rounding changes. This looks at every value there can be and
// says how near the nearest comes; exit code 0 if that's far beyond any library's error.
#include <initializer_list>
#include <math.h>
#include <stdio.h>

static const double ENOUGH = 1e-13;     // of the value: hundreds of times what a library may be wrong by
static const double UNITS = 40.74486710170301;          // tilt_of's
static const int LONGEST = 65535;       // a mesh's extent is 16 bits, and so is how much higher the ground is

static double nearest_table_value()
{
    double nearest = 1;
    for (int i = 0; i < 256; i++) {
        volatile double angle = i * (2 * 3.1415926535 / 256);   // (or the compiler works the sines out)
        for (double value : {sin(angle), cos(angle), tan(angle)}) {
            float rounded = (float)value;
            if (value == rounded)       // the sine of 0 and the cosine of it, which are exact
                continue;
            for (float next : {nextafterf(rounded, -INFINITY), nextafterf(rounded, INFINITY)}) {
                double edge = ((double)rounded + next) / 2;
                nearest = fmin(nearest, fabs((value - edge) / value));
            }
        }
    }
    return nearest;
}

// By how far the ground is higher; lower is the same with the other sign. 0 is an angle of 0 everywhere
static double nearest_tilt()
{
    double nearest = 1;
    for (int rise = 1; rise <= LONGEST; rise++) {
        volatile double high = rise;
        for (int tilt = 1; tilt <= (int)(1.5707963267948966 * UNITS); tilt++) {
            // The longer, the flatter: next to where the angle becomes a whole one are two lengths
            int length = (int)(rise / tan(tilt / UNITS));
            for (int one = length - 1; one <= length + 2; one++)
                if (one >= 0 && one <= LONGEST)
                    nearest = fmin(nearest, fabs(atan2(high, one) * UNITS / tilt - 1));
        }
        nearest = fmin(nearest, fabs(atan2(high, 0) * UNITS / 64 - 1));
    }
    return nearest;
}

int main()
{
    double table = nearest_table_value(), tilt = nearest_tilt();
    printf("maths: the tables' values are %.1e of themselves from being rounded otherwise, "
           "the slopes' angles %.1e\n", table, tilt);
    return table > ENOUGH && tilt > ENOUGH ? 0 : 1;
}
