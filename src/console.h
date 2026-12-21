// The console's commands and variables: a record of one (Type_006f0090),
// which the functions below fill and 0x6f1480 puts in the console's list.
#ifndef E2150_CONSOLE_H
#define E2150_CONSOLE_H

#include <windows.h>
#include "string.h"

struct Type_006f0090 {
    __forceinline ~Type_006f0090()
    {
        field_4.release();
        field_4.field_0 = 0;
        field_0.release();
        field_0.field_0 = 0;
    }

    void FUN_004630c0();                // the destructor, out of line
    int FUN_006f1480();                 // a copy put in the list: 1, or 0 if one of the
                                        // name is there

    Type_006fe590 field_0;              // the name
    Type_006fe590 field_4;              // empty at first
    int field_8;                        // what it is: 0x821 a command without arguments, ...
    int field_c;                        // the least it can be
    int field_10;                       // and the most (0x6f1410 sets them)
    int field_14;
    int field_18;
    void (__stdcall *field_1c)();       // the function, or the variable
    int field_20;
};

// A name without decoration, though it returns a class
#pragma warning(disable : 4190)

// A record of a command, by what its function takes: nothing (0x6f0d00,
// 0x6f0600), a number (0x6f0ec0, 0x6f07c0), or the text after the name
// (0x6f1080). The name is a format, its arguments after the function.
extern "C" Type_006f0090 __cdecl FUN_006f0600(const char *name, void (__stdcall *function)(),
                                              ...);
extern "C" Type_006f0090 __cdecl FUN_006f07c0(const char *name,
                                              void (__stdcall *function)(int value), ...);
extern "C" Type_006f0090 __cdecl FUN_006f0d00(const char *name, int (__stdcall *function)(), ...);
extern "C" Type_006f0090 __cdecl FUN_006f0ec0(const char *name,
                                              int (__stdcall *function)(int value), ...);
extern "C" Type_006f0090 __cdecl FUN_006f1080(const char *name,
                                              int (__stdcall *function)(const char *text), ...);

// A record of a variable
extern "C" Type_006f0090 __cdecl FUN_006f0090(const char *name, int *variable, ...);

#endif
