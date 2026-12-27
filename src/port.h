// What the native build (PORT, docs/PORT.md) needs said another way than
// VC6: for VC6 every macro here is the code as it was.
#ifndef E2150_PORT_H
#define E2150_PORT_H

#include <stdarg.h>

// A temporary's address, given to a call that's done with it when it
// returns. VC6 takes it with &, which the standard doesn't allow.
template <class T>
inline T *address_of_temporary(T &&value) { return &value; }
#define TEMPORARY(value) address_of_temporary(value)

// The arguments after a variadic function's last named one, for a call that
// takes them as a va_list: the original's code gives the address after it,
// which only finds them on i386's stack. TAKE_ARGUMENTS is a statement of
// the function's, before the first ARGUMENTS_AFTER.
#define TAKE_ARGUMENTS(last) va_list arguments_after; va_start(arguments_after, last);
#define ARGUMENTS_AFTER(last) arguments_after
#define COPY_ARGUMENTS(to, from) va_list to; va_copy(to, from)

// A file written that failed is given up before it's closed: the layer keeps
// the one there was before (port/platform/files.h). The original writes in
// place, and deletes what failed.
extern "C" void moon_give_up_file(void *file);
#define GIVE_UP_FILE(file) moon_give_up_file(file)

// An object's address as a number that is only shown (the scripts' error
// messages print one with %X): its low 32 bits do.
#include <stdint.h>
#define SHOWN_ADDRESS(pointer) ((unsigned)(uintptr_t)(pointer))

// Whether pictures and windows are to be compared with the original's: no fog, which its
// OpenGL hadn't, and none of what the port adds to the windows: MOON_ORIGINAL_PIXELS is set
extern "C" int original_pixels();
// Whether the landscapes look as the original has them, by its two slips: a light file
// read no further than its first table of four numbers (src/terrainlight.cpp), and the
// light under water (src/terrain.cpp). MOON_ORIGINAL_LOOK is set, or MOON_ORIGINAL_PIXELS
extern "C" int original_look();

// A value VC6's code keeps in memory as a float where the port's compiler would
// go on with all the bits the x87 has for it. Which ones is in the original's
// code, not in the source: only where a difference was found.
inline float in_memory(float value)
{
#if __FLT_EVAL_METHOD__ == 0            // (it rounds each step to its type by itself)
    return value;
#else
    volatile float kept = value;
    return kept;
#endif
}
#define STORED(value) in_memory(value)

// And the other way: a local float that VC6's code keeps on the x87, with all
// its bits. In a float of ours they may be lost or not: clang always rounds what's stored in
// one, gcc on the x87 only where it puts it into memory, which optimising decides. A double has them
typedef double KeptFloat;

// A constant worked out from floats, 1 / 30.0f, is a float to VC6 and gcc and a
// double to clang, as the standard has it. Where that isn't the same number,
// it's written with its type: (float)(1 / 30.0f). VC6 keeps a double, too, where
// one is compared with a double: (double)0.2f + 0.05f in src/missionwindow.cpp

#endif
