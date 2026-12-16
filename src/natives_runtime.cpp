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
