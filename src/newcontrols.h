// Controls made, their constructors called: 0 without the memory.
#ifndef E2150_NEWCONTROLS_H
#define E2150_NEWCONTROLS_H

#include "widgets.h"

static inline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

static inline ProgressBar *new_bar()
{
    ProgressBar *bar = (ProgressBar *)allocate_cleared(sizeof *bar);
    return bar ? bar->construct() : 0;
}

#endif
