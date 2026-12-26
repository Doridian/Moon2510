// More drawn than the original's 20 frames a second. It counts those in many
// places, so they stay, each at its time: the counted frames. The others, at
// the display's rate, show what's between two of them, or between two ticks.
// between.cpp paces them, smooth_objects.cpp puts what's on the map between its
// places, smooth_meshes.cpp the parts of the meshes, smooth_windows.cpp the
// windows that slide. src/ asks for these within #ifdef PORT.
#ifndef MOON_SMOOTH_H
#define MOON_SMOOTH_H

#include <stdint.h>
#include <windows.h>

class CountedObject;
class MapObject;
class Window;

extern int moon_frames;                 // so many frames a second are drawn, by the player's
                                        // setting: 20 the original's only, 0 as many as the display
                                        // shows. It can change while the game runs
extern int moon_frames_between;         // how many there were that aren't counted
extern int moon_ticks_late;             // how many ticks waited for a frame, and for how long in
extern int64_t moon_ticks_waited;       // all, by the clock
extern int moon_numbers_between;        // and how far g_frame_number went in them
extern bool moon_is_between;            // this one isn't counted
// How much of a counted frame's time this one takes, for what the controls and the
// cameras do in each. 1 for the ticks' thread, which moves cameras too
extern thread_local float moon_frame_share;

bool moon_is_smooth();                  // frames are drawn at the display's rate, by the clock
bool moon_shows_between();              // or some are drawn between for a test (MOON_BETWEEN)
int moon_draw_between(int left);        // those until the next counted one: what's left to wait, in ms

// A frame, in this order: the ticks stand still, and the cameras are moved next;
// they have been, and it's drawn next; the views are, but not what's over them;
// all of it is
void moon_frame_begins();
void moon_frame_placed();
void moon_views_drawn();
void moon_frame_over();

// What the frame shows: how far it is from the last tick back to the one before,
// -1 to 0; and how far from the last counted frame to the next, 0 to 1
float moon_tick_part();
float moon_counted_part();
int64_t moon_shown_at();                // the moment, by the clock

// An object put where the frame shows it, until the views are drawn (smooth_objects.cpp)
void moon_place(MapObject *object);
void moon_object_made(const MapObject *object);         // what was at its address is gone
void moon_places_begin();
void moon_places_cameras();             // those on a way that the ticks move them
void moon_places_back();
// The frames of its animations in the tick before, and how far it is from those to
// now's; false: it's now's. And the angle of its rotor
bool moon_frames_before(const MapObject *object, DWORD *frames, float *share);
int moon_rotor(const MapObject *object, int angle);

// A window has gone a step of its slide (smooth_windows.cpp)
void moon_window_slid(Window *window, int x, int y);
void moon_windows_go();                 // the steps that are due by the time the frame shows
void moon_windows_counted();            // the next counted frame's begin
void moon_windows_shift(bool there);    // all where the frame shows them, and back

// The rain and the snow: how many frames there are in 1/20 s, and their own chances
double moon_weather_often(double often);
int moon_weather_rand();

// Where things were drawn in the frame, for MOON_FRAME_LOG (framelog.cpp)
void moon_log_frame();

#endif
