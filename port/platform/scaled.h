// The game's picture on a window of another size (the whole screen, or one
// the player has made larger or smaller): as large as fits, in its own shape.
// The original draws on the window itself, whose size is the picture's; it
// still does while the two are the same.
#ifndef MOON_PLATFORM_SCALED_H
#define MOON_PLATFORM_SCALED_H

#include "window.h"

namespace platform {

// For the window's makers, with the context current:
void scaled_start(WindowSize picture);          // once it's made
void scaled_frame(WindowSize picture, WindowSize window);   // before the buffers are swapped,
void scaled_next(WindowSize picture, WindowSize window);    // and after

}

#endif
