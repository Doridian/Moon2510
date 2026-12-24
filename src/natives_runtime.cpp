// The script compiler's own helpers (docs/SCRIPTS.md, "The type helpers"):
// natives it calls on a value of a counted type when it copies one (a
// reference taken) and when it drops one (released). Each counted type has
// its own registrations of the same functions; they take the value alone,
// with no object of the script's, though they're registered with flag 0.
#include <windows.h>
#include "address.h"
#include "counted.h"
#include "stream.h"

extern "C" void __stdcall ScriptHelper_Hold(CountedObject *object)
{
    if (object)
        object->references++;
}

extern "C" void __stdcall ScriptHelper_Release(CountedObject *object)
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
// string with "%s" (00754e48), an integer with "%d" (Lost Souls' 0075eacc)
extern "C" void __cdecl print_console(const char *format, ...);
extern "C" const char DAT_00754e48[];
extern "C" const char LSDAT_0075eacc[];

extern "C" void __stdcall PrintString(const char *text)
{
    print_console(DAT_00754e48, text);
}

extern "C" void __stdcall PrintNumber(int value)
{
    print_console(LSDAT_0075eacc, value);
}

// A script's variable that holds an object: a word
typedef ADDRESS_FIELD(CountedObject) ScriptObject;

// The stream a script's state is saved to or loaded from: 0x6ce550 and
// 0x6ce5e0 set it (0x6d1e20) before the script's variables go through it,
// each type's through its first helper, given the variable
extern "C" Stream *DAT_00a66d1c;

// An integer variable
extern "C" void __stdcall ScriptHelper_SerializeInt(int *variable)
{
    if (DAT_00a66d1c->mode & 1) {
        DAT_00a66d1c->read(variable, 4);
    } else {
        int value = *variable;
        DAT_00a66d1c->write(&value, 4);
    }
}

// A player variable: players aren't counted, so the one read replaces it
#ifdef ADDRESS_HANDLES
extern "C" void __stdcall ScriptHelper_SerializePlayer(ScriptObject *variable)
{
    if (DAT_00a66d1c->mode & 1) {
        CountedObject *object;
        DAT_00a66d1c->read_object(&object);
        *variable = object;
    } else
        DAT_00a66d1c->write_object(*variable);
}
#else
extern "C" void __stdcall ScriptHelper_SerializePlayer(ScriptObject *variable)
{
    if (DAT_00a66d1c->mode & 1)
        DAT_00a66d1c->read_object(variable);
    else
        DAT_00a66d1c->write_object(*variable);
}
#endif

// A variable of a counted type: the object it holds let go of before one is
// read into it
#ifdef ADDRESS_HANDLES
extern "C" void __stdcall ScriptHelper_SerializeCounted(ScriptObject *variable)
{
    if (DAT_00a66d1c->mode & 1) {
        release(*variable);
        variable->word = 0;
    }
    ScriptHelper_SerializePlayer(variable);
}
#else
extern "C" void __stdcall ScriptHelper_SerializeCounted(ScriptObject *variable)
{
    if (DAT_00a66d1c->mode & 1) {
        Stream *stream = DAT_00a66d1c;
        let_go(*variable);
        *variable = 0;
        stream->read_object(variable);
    } else
        DAT_00a66d1c->write_object(*variable);
}
#endif
