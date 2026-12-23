// What the native build (PORT, docs/PORT.md) needs said another way than
// VC6: for VC6 every macro here is the code as it was.
#ifndef E2150_PORT_H
#define E2150_PORT_H

// A temporary's address, given to a call that's done with it when it
// returns. VC6 takes it with &, which the standard doesn't allow.
#ifdef PORT
template <class T>
inline T *address_of_temporary(T &&value) { return &value; }
#define TEMPORARY(value) address_of_temporary(value)
#else
#define TEMPORARY(value) (&value)
#endif

#endif
