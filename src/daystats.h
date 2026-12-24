// The array of what the parts have made of their days
// (src/statistics.cpp, src/setup.cpp)
#ifndef E2150_DAYSTATS_H
#define E2150_DAYSTATS_H

#include "part.h"

class Stream;                        // src/stream.h

// What the parts have made of their days, an array (0x14 bytes)
class Class_00730980 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(Stream *stream);
    virtual int FUN_00404120_s2(Stream *stream);
    virtual Class_00730980 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_0046abb0(int size, int grow, int release);     // MFC's SetSize

    PartStatistics *elements;           // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

#endif
