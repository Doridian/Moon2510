// The console's variables 0x4d9ad0 and the drawing functions after it read,
// each registered as the program starts.
#include <windows.h>
#include "console.h"

#define VARIABLE(function, done, record, name, type, variable)                  \
    extern "C" int done;                                                        \
    extern "C" const char name[];                                               \
    extern "C" type variable;                                                   \
    extern "C" void function()                                                  \
    {                                                                           \
        done = Command().record(name, variable)->FUN_006f1480();                \
    }

VARIABLE(FUN_004d2ba0, DAT_00781438, FUN_006f0090, DAT_00746960, int, DAT_0078143c)
VARIABLE(FUN_004d2c10, DAT_00781434, FUN_006f0430, DAT_00746978, float, DAT_00746554)
VARIABLE(FUN_004d2c80, DAT_00781430, FUN_006f0430, DAT_00746988, float, DAT_00746558)
VARIABLE(FUN_004d2cf0, DAT_0078142c, FUN_006f0430, DAT_00746998, float, DAT_0074655c)
VARIABLE(FUN_004d2d60, DAT_00781428, FUN_006f0430, DAT_007469a8, float, DAT_00781440)
VARIABLE(FUN_004d2dd0, DAT_00781424, FUN_006f0430, DAT_007469bc, float, DAT_00746560)
VARIABLE(FUN_004d2e40, DAT_00781420, FUN_006f0430, DAT_007469cc, float, DAT_00746564)
VARIABLE(FUN_004d2eb0, DAT_0078141c, FUN_006f0430, DAT_007469e4, float, DAT_00781444)
VARIABLE(FUN_004d2f20, DAT_00781418, FUN_006f0430, DAT_007469fc, float, DAT_00781448)

// The interface's settings
VARIABLE(FUN_0047b280, DAT_0076cbac, FUN_006f0090, DAT_00745724, int, DAT_00745714)
VARIABLE(FUN_0047b2f0, DAT_0076cba8, FUN_006f0090, DAT_00745740, int, DAT_00745718)
VARIABLE(FUN_0047b360, DAT_0076cba4, FUN_006f0090, DAT_0074575c, int, DAT_0074571c)
VARIABLE(FUN_0047b3d0, DAT_0076cba0, FUN_006f0090, DAT_00745784, int, DAT_0074570c)
VARIABLE(FUN_0047b440, DAT_0076cb9c, FUN_006f0090, DAT_007457a8, int, DAT_00745710)
