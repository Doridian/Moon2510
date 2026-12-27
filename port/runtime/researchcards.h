// The research tree in a window as small as it can be (researchcards.cpp), in place of the
// original's, which src/researchmade.cpp has.
#ifndef MOON_RESEARCHCARDS_H
#define MOON_RESEARCHCARDS_H

class ResearchTree;

// Whether the original's is shown: MOON_ORIGINAL_RESEARCH is set, or MOON_ORIGINAL_PIXELS
bool moon_shows_original_research();
// Opened, as ResearchTree::open_tree does it
int moon_open_research(ResearchTree *tree, int paused, int page, int item);

#endif
