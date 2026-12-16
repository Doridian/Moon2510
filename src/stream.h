// The streams' base (vtable 0x73d078; docs/FORMATS.md, "The streams"):
// buffered, through zlib when its mode has a level. Its subclasses fill and
// empty the buffer through the slots it leaves pure.
#ifndef E2150_STREAM_H
#define E2150_STREAM_H

#include "counted.h"

class Class_0073d078 {
public:
    virtual Class_0073d078 *FUN_006f3dd0(unsigned flags);  // the deleting destructor
    virtual int FUN_006f3f60();         // finishes it
    virtual int FUN_0071f1df();         // pure
    virtual int FUN_0071f1df_s3();      // pure
    virtual int FUN_0071f1df_s4();      // pure

    unsigned field_4;                   // the mode: bit 0 read, bit 1 write, 0xf000 a zlib level

    int FUN_006f4590(void *data, unsigned size);        // reads (182 callers)
    int FUN_006f4990(const void *data, unsigned size);  // writes
    int FUN_006ef240(Class_0073d150 **object);  // an object read, into its variable
    int FUN_006ef0b0(Class_0073d150 *object);   // an object written
};

#endif
