// The scripts (docs/FORMATS.md, "The compiled scripts"): a loaded script,
// and a running copy of one with its variables.
#ifndef E2150_SCRIPT_H
#define E2150_SCRIPT_H

#include "game.h"

class Class_00733b90;

// A loaded script (0x19c bytes; 0x6cf060 makes one; config/classes.tsv). The
// slots are written by tools/vtable.py (0073ceec 0073d138): none past the
// root's.
class Class_0073cf1c : public Class_0073d138 {
public:
};

class Class_0073cf04 : public Class_0073cf1c {
public:
};

class Class_0073ceec : public Class_0073cf04 {
public:
    void FUN_006cef40();                // done with: 0x58d4c0 calls it once it has a copy
};

// A running copy of a script (0x6ce670 makes it: its owner, a count of
// ticks to wait, the script, then the script's variables). Our code reads
// none of it yet.
class Type_006ce670;

// A script by its path, loaded and linked once (FORMATS.md), or 0
extern "C" Class_0073ceec *__stdcall FUN_006cf060(const char *path);
// A running copy of the script, for its owner
extern "C" Type_006ce670 *__stdcall FUN_006ce670(Class_0073ceec *script, Class_00733b90 *owner);
// One tick of a running copy: its entry called, unless it's still waiting
extern "C" void __stdcall FUN_006ce4f0(Type_006ce670 *copy);
// A running copy's function by its index in the script called, if it has
// one, with four arguments
extern "C" void __stdcall FUN_006ce430(Type_006ce670 *copy, int index, int a, int b, int c, int d);

#endif
