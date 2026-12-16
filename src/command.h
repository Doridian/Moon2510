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
    BYTE field_10[6];                   // the parameters, as the type has them: a move's x, y
                                        // and z; the diplomacy natives' two players' numbers
    BYTE field_16[2];                   // not set by the constructor
    DWORD field_18;                     // 0 at first
    int field_1c;                       // -1 at first
    int field_20;                       // -1 at first
    Class_0073d150 *field_24;           // the target, held (an attack's, an escort's, ...);
                                        // the destructor 0x455af0 releases it
};

// A counted reference stored: the new one held, the old one released, as
// the game has it inline (0x455b50, the Command* natives with a target).
inline void hold(Class_0073d150 *&slot, Class_0073d150 *object)
{
    Class_0073d150 *old = slot;
    slot = object;
    if (object)
        ++object->field_8;
    release(old);
}

// A block from the commands' pool (0x4614b0; __stdcall, ret 4)
extern "C" void *__stdcall FUN_004614b0(unsigned size);

// A new command of the type, as the game makes one inline
inline Class_0072dd94 *make_command(WORD type)
{
    Class_0072dd94 *command = (Class_0072dd94 *)FUN_004614b0(sizeof(Class_0072dd94));
    return command ? command->FUN_00455b50(type) : 0;
}

#endif
