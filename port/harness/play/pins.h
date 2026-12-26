// What a played game has pinned, so that two runs of it draw the same
// pictures (port/harness/play/pins.cpp; docs/REPLAY.md, "Pictures").
#ifndef E2150_PINS_H
#define E2150_PINS_H

void pins_install();            // from the environment, before the game runs
void pins_before_tick();        // on the tick thread, before each world tick
void pins_after_tick();
void clock_step();              // the pinned clock a tick further (port/harness/play/input.cpp: a paused frame too)

#endif
