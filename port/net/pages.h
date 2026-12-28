// The menu's pages for a network game (port/net/pages.cpp)
#ifndef MOON_NET_PAGES_H
#define MOON_NET_PAGES_H

// A dialog's template in place of the executable's of that name, or the one given
const void *moon_page_template(const char *name, const void *original, unsigned size);
// A button of ours on the host's page: 1, or 0 if it's none
int moon_host_page_chosen(int id);
// The session is over, and why: 1 if the guest's page has given way to the one for sessions,
// which says it; 0 if there's no page to say it on
int moon_pages_session_over(const char *why);
// The page for sessions, which the guest's is about to give way to, says why (in the game's code page)
void moon_left_because(const char *why);
// Why a session couldn't be made or joined, for a player; what the connection says itself goes
// to the log, without addresses
const char *moon_words_for(const char *error);
// A session made, which others can reach if the page for sessions says so: "" or why there's none
const char *moon_make_session();
// Each frame, on the main thread
void moon_pages_frame();

#endif
