// The interface on a screen wider than 4:3. Not the original's: off unless
// asked for (run.py start --hook --wide), always on in the port.
//
// The looks' file gives the interface a scale across and one down, for the
// screen it was made for (4:3), and read_looks_file multiplies them by the
// screen's width and height. The windows measure heights by the scale across
// too: the design window's strips, its rows and its gaps. On a 4:3 screen the
// two are the same. On a wider one those heights outgrow the screen, and what's
// left for the strip between is too little for the scripts' box to get its list
// (16:9), or less than nothing (21:9): the original crashes on both.
//
// So the looks are read as if for a 4:3 screen of the same height. A window
// that fills the screen still does, as those take the screen's own size.
#ifndef WIDE_H
#define WIDE_H

__forceinline float interface_width(float width, float height)
{
    float most = height * 4.0f / 3.0f;
    return width > most ? most : width;
}

#endif
