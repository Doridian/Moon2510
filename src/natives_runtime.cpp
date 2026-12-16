// The script compiler's own helpers (docs/SCRIPTS.md, "The type helpers"):
// natives it calls on a value of a counted type when it copies one (a
// reference taken) and when it drops one (released). Each counted type has
// its own registrations of the same functions; they take the value alone,
// with no object of the script's, though they're registered with flag 0.
#include <windows.h>
#include "counted.h"

extern "C" void __stdcall FUN_006d1e00(Class_0073d150 *object)
{
    if (object)
        object->field_8++;
}

extern "C" void __stdcall FUN_006d1dd0(Class_0073d150 *object)
{
    release(object);
}

// The helper for the types that need none, which ignores its value; it's
// also the default of 37 of the units' slots (src/unit.h), which have the
// same code
extern "C" void __stdcall FUN_00547ac0(int)
{
}

// Their argument handed to 0x619740 as text, which formats its arguments
// into 256 bytes and walks the characters (other natives call it too): a
// string with "%s" (00754e48), an integer with "%d" (00740cb0)
extern "C" int __cdecl FUN_00619740(const char *format, ...);
extern "C" const char DAT_00754e48[];
extern "C" const char DAT_00740cb0[];

extern "C" int __stdcall FUN_006d1d90(const char *text)
{
    return FUN_00619740(DAT_00754e48, text);
}

extern "C" int __stdcall FUN_006d1db0(int value)
{
    return FUN_00619740(DAT_00740cb0, value);
}
