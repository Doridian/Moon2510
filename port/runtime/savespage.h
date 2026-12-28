// The page of the network games that were saved, from the one for sessions (savespage.cpp)
#ifndef MOON_SAVESPAGE_H
#define MOON_SAVESPAGE_H

enum {
    SAVES_WINDOW = 0x5c00,              // its resource, which is only the port's

    MENU_SAVES = 0x5f7,                 // the button on the page for sessions
    SAVES_LIST = 0x5c0,
    SAVES_ABOUT,                        // the chosen one's map, players and time
    SAVES_HOST,                         // a session made that goes on with it
    SAVES_DELETE,
    SAVES_SAID                          // why it can't be gone on with
};

// A dialog's template by its number: this page's, or the one given
const void *moon_saves_template(int number, const void *original);

// Opened, once the page for sessions has slid out
void moon_open_saves();

#endif
