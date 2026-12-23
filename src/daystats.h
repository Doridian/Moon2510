// The array of what the parts have made of their days
// (src/statistics.cpp, src/setup.cpp)
#ifndef E2150_DAYSTATS_H
#define E2150_DAYSTATS_H

#include "part.h"

class Class_0073d078;                // src/stream.h

// What the parts have made of their days, an array (0x14 bytes)
class Class_00730980 {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(Class_0073d078 *stream);
    virtual int FUN_00404120_s2(Class_0073d078 *stream);
    virtual Class_00730980 *FUN_00524aa0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_0046abb0(int size, int grow, int release);     // MFC's SetSize

    Type_004c93a0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

#endif
