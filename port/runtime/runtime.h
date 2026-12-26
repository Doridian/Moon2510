// What the port has under the game's code beside the platform layer
// (docs/PORT.md): the start, the original's data, VC6's C runtime.
#ifndef MOON_RUNTIME_H
#define MOON_RUNTIME_H

#include <stddef.h>
#include <stdint.h>

// Where the player's install is: the directory LostSouls.exe was read from
extern const char *moon_install;

// Says that something the port hasn't got was called, and by whom, and stops.
// The stubs tools/port_link.py makes call it. With MOON_GO_ON in the
// environment it says so once and goes on, as if the function gave 0: to
// find what else is missing.
extern "C" void moon_missing(const char *name);
extern bool moon_go_on;                 // whether it's said once and the game goes on without
                                        // (MOON_GO_ON=0 or 1 instead), as for a player

// Whether a file is the executable that the port was made for, by its sha1
bool moon_is_known(const char *executable);

// The original's globals filled from the player's executable, once its sha1
// is the known one's; or a message and 0
int moon_load_data(const char *executable);

// The executable's name, and the whole of it kept for its resources (executable.cpp)
extern "C" const char moon_executable[];
void moon_keep_executable(const void *file, size_t size);
// What the globals start with, from it (places.cpp); it has to stay. 0: not all is there
int moon_fill_globals(const unsigned char *file, size_t size);

// The functions the original's C runtime calls before WinMain
void moon_run_starts();

// From here on a fault says in the log where it was and what was done before
// it, and ends the program as it would have
void moon_watch_faults();

// Frames drawn between two of the original's (between.cpp): what's left of the
// time until its next, in milliseconds
int moon_draw_between(int left);
extern int moon_frames;                 // how many a second there are to be with them
extern int moon_frames_between;         // how many there have been
// A line of how many there are, every few seconds (pace.cpp)
void moon_tell_pace(int mouse_x, int mouse_y);
void moon_tell_minimap();               // how long the minimap took since (minimap.cpp)
// A save that failed or a script that did, told where the player sees it (givenup.cpp)
void moon_tell_given_up();
// The next script that has stopped at a fault and that the player hasn't been told
// of: its file's name, until the next call, or 0 (scripts.cpp)
const char *moon_take_stopped_script();
// The same chances as in the original's last frame, for one that's drawn again (crt.cpp)
void moon_random_again(bool on);
// The pointer where the mouse is by what hasn't been told yet, and back (game_input.cpp)
void moon_point_ahead(bool on);

// The FPU as Windows starts each thread with it: 53 bits, nearest. The
// threads made after that have it from the one that makes them.
void moon_start_fpu();

// The hash of a block, as 40 digits and an end
void moon_sha1(const void *data, size_t size, char *digits);

#endif
