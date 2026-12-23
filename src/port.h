// What the native build (PORT, docs/PORT.md) needs said another way than
// VC6: for VC6 every macro here is the code as it was.
#ifndef E2150_PORT_H
#define E2150_PORT_H

#include <stdarg.h>

// A temporary's address, given to a call that's done with it when it
// returns. VC6 takes it with &, which the standard doesn't allow.
#ifdef PORT
template <class T>
inline T *address_of_temporary(T &&value) { return &value; }
#define TEMPORARY(value) address_of_temporary(value)
#else
#define TEMPORARY(value) (&value)
#endif

// The arguments after a variadic function's last named one, for a call that
// takes them as a va_list: the original's code gives the address after it,
// which only finds them on i386's stack. TAKE_ARGUMENTS is a statement of
// the function's, before the first ARGUMENTS_AFTER.
#ifdef PORT
#define TAKE_ARGUMENTS(last) va_list arguments_after; va_start(arguments_after, last);
#define ARGUMENTS_AFTER(last) arguments_after
#define COPY_ARGUMENTS(to, from) va_list to; va_copy(to, from)
#else
#define TAKE_ARGUMENTS(last)
#define ARGUMENTS_AFTER(last) ((va_list)(&last + 1))
#define COPY_ARGUMENTS(to, from) va_list to = from
#endif

// An object's address as a number that is only shown (the scripts' error
// messages print one with %X): its low 32 bits do.
#ifdef PORT
#include <stdint.h>
#define SHOWN_ADDRESS(pointer) ((unsigned)(uintptr_t)(pointer))
#else
#define SHOWN_ADDRESS(pointer) ((unsigned)pointer)
#endif

// How large an object of a class is: here for the original, whose size it is;
// a pointer to a member function is larger elsewhere, and in 64 bits every
// pointer.
#ifdef PORT
#define SIZE_OF(Class, size) sizeof(Class)
#else
#define SIZE_OF(Class, size) size
#endif

// A value VC6's code keeps in memory as a float where the port's compiler would
// go on with all the bits the x87 has for it. Which ones is in the original's
// code, not in the source: only where a difference was found.
#ifdef PORT
inline float in_memory(float value)
{
    volatile float kept = value;
    return kept;
}
#define STORED(value) in_memory(value)
#else
#define STORED(value) (value)
#endif

#endif
