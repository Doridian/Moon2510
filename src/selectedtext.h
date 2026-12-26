// What the selection's panel is of, and texts broken into lines
// (src/selectedtext.cpp).
#ifndef E2150_SELECTEDTEXT_H
#define E2150_SELECTEDTEXT_H

#include "string.h"

class CountedObject;
class Look;

extern "C" CountedObject *g_selected_object;    // what the panel shows, a reference held

// A text broken with line feeds, between its words, so that no line is wider
// than this in a look's font, in at most so many lines (-1: as many as it
// takes); how many it makes. Its own line feeds stay. marked: what's between
// < and > is a mark (src/text.cpp, TEXT_MARKED), measured as what it stands for
extern "C" int __stdcall wrap_text(WideText *text, int width, Look *look, int most_lines,
                                   int marked);

#endif
