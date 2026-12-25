// The texts written with an input method of Windows' (class InputMethodText,
// src/window.h): the keys it has no use for.
#include <windows.h>
#include "globals.h"
#include "window.h"

extern "C" int LSDAT_00771434;          // keys are kept for the method first; 0 while one is
                                        // handed on to its control
extern "C" int LSDAT_00771438;          // the method has had the last key kept; 0 until then

int InputMethodText::tell_key(int key, BYTE keys)
{
    if (LSDAT_00771434 && g_input_method_open) {
        last_key = key;
        last_keys = keys;
        LSDAT_00771438 = 0;
        return 1;
    }
    return 0;
}
