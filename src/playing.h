// What the sounds' and the music's players do for the rest of the game
// (src/sound.cpp, src/music.cpp). A sound of the game's is played with play_sound
// (src/window.h), a message with src/sound.h's.
#ifndef E2150_PLAYING_H
#define E2150_PLAYING_H

#include "sound.h"

// The sound's mixing and its thread begun, and ended (src/winmain.cpp)
extern "C" int __stdcall start_sound(int speed, int kind, unsigned hardware, unsigned ours);
extern "C" void shut_down_sound();
// A frame's sounds: see there
extern "C" void __stdcall play_frame_sounds(int start);
// A sound played once, as loud as those of a kind are (VOLUME_*, src/sound.cpp)
extern "C" void __stdcall play_sound_of_kind(Sound *sound, int kind);

// A track to be played next, by its file's name, once the one that plays has
// faded: 0 if there's no such file; and the one that plays ended at once
extern "C" int __stdcall play_track_next(const char *file);
extern "C" int __stdcall stop_track_at_once();

// Whether there's music: the console's command Sound.PlayMusic
extern "C" void __stdcall play_music_command(int on);
// The track of a race (1 to 3), or the menus' (0), again and again
extern "C" void __stdcall play_race_music(int race);
// The same with the race's track for a game that's lost, or for one that isn't
extern "C" void __stdcall play_result_music(int race, int lost);

#endif
