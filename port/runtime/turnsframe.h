// What the thread that receives a network game's messages leaves to the main one
// (src/turnqueue.cpp; docs/NETPLAY.md, "What the port does otherwise"). The original shows
// texts and gives an order there itself, while the main thread lays out others with the
// same buffers (Window::make_text_images), and gives its own.
#ifndef MOON_TURNSFRAME_H
#define MOON_TURNSFRAME_H

#include <windows.h>

enum {
    SHOWS_WAITED_FOR = 1,               // show_waiting_for
    SHOWS_PAUSE = 2,                    // GameInterface::show_pause_if_paused
    SHOWS_GOES_ON = 4,                  // GameInterface::resume_or_refresh
    SHOWS_TEXT = 8                      // g_turn_end_text, which ends the game
};

// On that thread: noted for the next frame, and true. On another: false, it's to be done now
bool moon_leave_to_frame(int what);
bool moon_leave_gone_to_frame(BYTE machine);    // the order that a player has left

// Each frame, on the main thread: what's been left to it. Nothing without a game
void moon_turns_frame();

#endif
