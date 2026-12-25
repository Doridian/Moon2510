// A device the game can draw with, before its backend adds its own.
#include <windows.h>
#include "renderer.h"

GraphicsDevice *GraphicsDevice::construct()
{
    Counted::construct();
    name.buffer = 0;
    name.init();
    modes = 0;
    mode = 0;
    monitor = 0;
    set_vftable(this, &vftable);
    return this;
}

// A device's and a mode's deleting destructors
GraphicsDevice *GraphicsDevice::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (mode)
        mode->less();
    if (modes)
        modes->less();
    name.release();
    name.buffer = 0;
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

GraphicsMode *GraphicsMode::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    if (next)
        next->less();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}
