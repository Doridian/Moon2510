// What the window's side of X asks of the clipboard's (clipboard.cpp); the
// game's side is window.h's clipboard_text and set_clipboard_text.
#ifndef MOON_X11_CLIPBOARD_H
#define MOON_X11_CLIPBOARD_H

#include "../window.h"

namespace platform {

void serve_clipboard();                 // answers the programs that want what was copied here

}

#endif
