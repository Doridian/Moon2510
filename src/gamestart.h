// What a game's started with, as the menu's page has set it up (0x6405d0): who
// plays in each place, the map and the script of the game's kind.
#ifndef E2150_GAMESTART_H
#define E2150_GAMESTART_H

#include <windows.h>
#include "string.h"

class Type_006ce670;                    // a script's running copy, src/script.h

class Type_0046a2b0 {
public:
    void FUN_0046a2b0(int index, int a, int b, int c, const WCHAR *name, Type_006ce670 *script);
    void FUN_0046a3a0(const GUID *map, Type_006ce670 *script, int b, int c, int d, int e);

    int field_0[16];                    // each place's: a, the player's number, 0x10 a script's or
                                        // 0x11 nobody's; its race from bit 8; bit 5 for c, the
                                        // machine's own player
    Type_006ce670 *field_40[16];        // the running copy that plays in it, or 0
    LSType_00715ff0 field_80[16];       // the player's name
    Type_006ce670 *field_c0;            // the running copy of the script of the game's kind
    unsigned field_c4;                  // bits: 30 for c, 29 for e, 31 for d, and b
    GUID field_c8;                      // the map's id
};

#endif
