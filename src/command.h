// The commands: what a unit or a player is told to do, by type (the
// Command* script natives, the interface, the diplomacy natives).
#ifndef E2150_COMMAND_H
#define E2150_COMMAND_H

#include "counted.h"

// A command (0x28 bytes, from the pool FUN_004614b0 allocates from;
// constructed by FUN_00455b50, given its type)
class Class_0072dd94 : public Class_0073d150 {
public:
    Class_0072dd94 *FUN_00455b50(WORD type);    // the constructor: the parameters cleared

    WORD field_c;                       // the type: 7 a move, 0x11d SetEnemy's, ...
    WORD unknown_e;
    BYTE field_10[0x18];                // the parameters, as the type has them: a move's x, y
                                        // and z bytes; the diplomacy natives' two players'
                                        // numbers; words at +0x18 to +0x24 for others
};

// A block from the commands' pool (0x4614b0; __stdcall, ret 4)
extern "C" void *__stdcall FUN_004614b0(unsigned size);

#endif
