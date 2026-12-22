// The keys and the commands they give: the table of what can be given a key
// and what's given now (src/command.cpp fills them; the interface, src/
// interface.cpp, reads them).
#ifndef E2150_KEYS_H
#define E2150_KEYS_H

#include <windows.h>

// The commands a key can be given, and each one's place among them by its
// number
struct Type_007422a8 {
    int field_0;                        // its number
    DWORD field_4;                      // bits; 0: given as the key's pressed, 1: as it's
                                        // let go of; 3: whatever else is held down; 4: it has
                                        // keys
    const char *field_8;                // its name's key in the language table
    int field_c;                        // the keys it has at first
    int field_10;
};
extern "C" const Type_007422a8 DAT_007422a8[210];
extern "C" int DAT_0075e3c8[0x196];     // the places by number, or -1

// The keys given now, by the commands' places
struct Type_0075eb70 {
    int field_0;                        // 0: 0x459320 finds none
    int field_4;                        // the key, or 0
    int field_8;                        // the one held with it, or 0
};
extern "C" Type_0075eb70 DAT_0075eb70[210];

// The options as their window has them (0xa84 bytes; 0x405650 fills it): the
// keys at its end
struct Type_00759ea8 {
    BYTE unknown_00[0xa8];
    int field_a8;                       // minutes between the saves of its own
    Type_0075eb70 field_ac[210];        // the keys, by the commands' places
};

extern "C" unsigned LSDAT_009f1b1c;     // what the scripts keep the player from (0x574c50):
                                        // bits 0 to 2 the commands 153, 152 and 154

extern "C" BYTE DAT_00a3d420[];         // the keyboard's state (DirectInput's: 0x80 down)
extern "C" int FUN_00459290();          // the first of the six keys of DAT_00743028 that's
                                        // down, or 0

#endif
