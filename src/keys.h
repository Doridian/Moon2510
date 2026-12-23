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

// The options as their window has them, and as a player's file does (0xa84
// bytes; src/options.cpp fills them and puts them into force): the keys at
// their end
struct Type_00759ea8 {
    DWORD field_0;                      // bits, the graphics: 0 and 1 the terrain's mode 1 or
                                        // 2; 2 to 4, 6 to 8, 12 its settings 9, 7, 8, 10, 0, 1,
                                        // 13; 5 and 10 shadows and spots; 13 the sides'
                                        // textures not lit
    float field_4;                      // the gamma: red,
    float field_8;                      // green
    float field_c;                      // and blue
    float field_10;                     // the light in the tunnels
    int field_14;                       // the least distance drawn
    float field_18;                     // the camera's greatest distance
    DWORD field_1c;                     // bits, the interface: 0 to 5, 7 and 8; 6: the panels are
                                        // placed anew; 16: another scheme; 17: the warning about
                                        // the distance has been given
    int field_20;
    int field_24;                       // where the panel is: 0 to 3
    int field_28;                       // how many messages there can be
    int field_2c;                       // and the ticks one stays
    DWORD field_30;                     // bits: what's shown in the game
    float field_34;                     // how fast the mouse at an edge moves a view
    float field_38;                     // and the keys do
    int field_3c;                       // the game's rate
    DWORD field_40;                     // bits, the sound: 1 music, 2 the renderer's setting 0,
                                        // 3 fewer messages spoken
    int field_44;                       // the volumes: the music's,
    int field_48;
    int field_4c;
    int field_50;
    int field_54;
    int field_58;
    int field_5c;                       // of a game of many: what the commands 0xac
    int field_60;                       // and 0xad set
    float field_64;                     // how fast the wheel zooms
    DWORD field_68;                     // bits 0 and 1 of the talks
    char field_6c[0x3c];                // the interface's scheme
    int field_a8;                       // minutes between the saves of its own
    Type_0075eb70 field_ac[210];        // the keys, by the commands' places
};

extern "C" unsigned LSDAT_009f1b1c;     // what the scripts keep the player from (0x574c50):
                                        // bits 0 to 2 the commands 153, 152 and 154

extern "C" BYTE DAT_00a3d420[256];        // the keyboard's state (DirectInput's: 0x80 down)
extern "C" int FUN_00459290();          // the first of the six keys of DAT_00743028 that's
                                        // down, or 0

#endif
