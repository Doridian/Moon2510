// The keys and the commands they give: the table of what can be given a key
// and what's given now (src/command.cpp fills them; the interface, src/
// interface.cpp, reads them).
#ifndef E2150_KEYS_H
#define E2150_KEYS_H

#include <windows.h>

// The commands a key can be given, and each one's place among them by its
// number
struct Type_007422a8 {
    int command_number;                 // its number
    DWORD command_bits;                 // bits; 0: given as the key's pressed, 1: as it's
                                        // let go of; 3: whatever else is held down; 4: it has
                                        // keys
    const char *field_8;                // its name's key in the language table
    int field_c;                        // the keys it has at first
    int field_10;
};
extern "C" const Type_007422a8 g_command_table[210];
extern "C" int g_command_places[0x196];  // the places by number, or -1

// The keys given now, by the commands' places
struct Type_0075eb70 {
    int command_number;                 // 0: 0x459320 finds none
    int key;                            // the key, or 0
    int held_key;                       // the one held with it, or 0
};
extern "C" Type_0075eb70 g_command_keys[210];

// The options as their window has them, and as a player's file does (0xa84
// bytes; src/options.cpp fills them and puts them into force): the keys at
// their end
struct Options {
    DWORD graphics_bits;                // bits, the graphics: 0 and 1 the terrain's mode 1 or
                                        // 2; 2 to 4, 6 to 8, 12 its settings 9, 7, 8, 10, 0, 1,
                                        // 13; 5 and 10 shadows and spots; 13 the sides'
                                        // textures not lit
    float gamma_red;                    // the gamma: red,
    float gamma_green;                  // green
    float gamma_blue;                   // and blue
    float tunnel_light;                 // the light in the tunnels
    int least_view_distance;            // the least distance drawn
    float greatest_camera_distance;     // the camera's greatest distance
    DWORD interface_bits;               // bits, the interface: 0 to 5, 7 and 8; 6: the panels are
                                        // placed anew; 16: another scheme; 17: the warning about
                                        // the distance has been given
    int field_20;
    int panel_place;                    // where the panel is: 0 to 3
    int most_messages;                  // how many messages there can be
    int message_ticks;                  // and the ticks one stays
    DWORD shown_in_game;                // bits: what's shown in the game
    float edge_scroll_speed;            // how fast the mouse at an edge moves a view
    float key_scroll_speed;             // and the keys do
    int game_rate;                      // the game's rate
    DWORD sound_bits;                   // bits, the sound: 1 music, 2 the renderer's setting 0,
                                        // 3 fewer messages spoken
    int music_volume;                   // the volumes: the music's,
    int unit_volume;
    int speech_volume;
    int effects_volume;
    int interface_volume;
    int weather_volume;
    int ticks_a_turn;                   // of a game of many: what the commands 0xac
    int field_60;                       // and 0xad set
    float wheel_zoom_speed;             // how fast the wheel zooms
    DWORD talk_bits;                    // bits 0 and 1 of the talks
    char scheme_name[0x3c];             // the interface's scheme
    int minutes_between_saves;          // minutes between the saves of its own
    Type_0075eb70 keys[210];            // the keys, by the commands' places
};

extern "C" unsigned g_forbidden_commands;  // what the scripts keep the player from (0x574c50):
                                        // bits 0 to 2 the commands 153, 152 and 154

extern "C" BYTE g_keyboard[256];          // the keyboard's state (DirectInput's: 0x80 down)
extern "C" int dialog_command_key();    // the first of the six keys of DAT_00743028 that's
                                        // down, or 0

#endif
