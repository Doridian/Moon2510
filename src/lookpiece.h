// A piece of a look's picture, for the frames of the credits and the videos.
#ifndef E2150_LOOKPIECE_H
#define E2150_LOOKPIECE_H

#include "window.h"

// One of the pieces of a look's first state, that let go of by a call
static __forceinline const RECT &found_piece(Look *look, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find(0, found);
    const RECT &piece = found.held->pieces[index];
    found.let_go_called();
    return piece;
}

#endif
