// The means kept of a level's work, and the limits on it from tick to tick
// (src/levelstatics.cpp; the ways looked for: src/vehicleway.cpp)
#ifndef E2150_MEAN_H
#define E2150_MEAN_H

#include "array.h"

// A mean of the last numbers given (0x24 bytes): made with the two bounds at
// their highest and no numbers
struct Mean {
    int least;
    int mean;
    int number_count;
    NumberArray numbers;        // the numbers
    int sum;
};

extern "C" Mean g_flight_means[2];

#endif
