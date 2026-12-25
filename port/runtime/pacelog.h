// What the log says of a network game's course: that it began and ended, and
// where it stuttered. A slow frame is this machine's; turns that stand still
// while the frames go on wait for another player or the network.
#ifndef MOON_PACELOG_H
#define MOON_PACELOG_H

void moon_pace_turn();                  // one has been carried out (the ticks' thread)
void moon_pace_frame();                 // once a frame

#endif
