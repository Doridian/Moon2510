// The means kept of a level's work, and the limits on it from tick to tick
// (src/levelstatics.cpp; the ways looked for: src/vehicleway.cpp)
#ifndef E2150_MEAN_H
#define E2150_MEAN_H

#include "array.h"

// A mean of the last numbers given (0x24 bytes): made with the two bounds at
// their highest and no numbers
struct Mean {
    int field_0;
    int field_4;
    int field_8;
    NumberArray numbers;        // the numbers
    int field_20;
};

extern "C" Mean g_flight_means[2];  // 0x4b5430 sets their bounds

#endif
