// The menu's pages for a network game (port/net/pages.cpp)
#ifndef MOON_NET_PAGES_H
#define MOON_NET_PAGES_H

// A dialog's template in place of the executable's of that name, or the one given
const void *moon_page_template(const char *name, const void *original, unsigned size);
// A button of ours on the host's page: 1, or 0 if it's none
int moon_host_page_chosen(int id);
// Each frame, on the main thread
void moon_pages_frame();

#endif
