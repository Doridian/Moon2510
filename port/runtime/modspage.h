// The page for the player's mods, from the main menu (modspage.cpp)
#ifndef MOON_MODSPAGE_H
#define MOON_MODSPAGE_H

enum {
    MODS_WINDOW = 0x5e00,               // its resource, which is only the port's

    MENU_MODS = 0x5e0,                  // the main menu's button
    MODS_LIST,
    MODS_SWITCH,                        // the chosen one on or off,
    MODS_UP,                            // and its place in the order
    MODS_DOWN,
    MODS_SAID,                          // what it changes
    MODS_PLACE                          // where mods are put
};

// Where the main menu is: this page is in its place
extern int moon_menu_left, moon_menu_top;

// A dialog's template by its number: this page's, or the one given
const void *moon_mods_template(int number, const void *original);

// The main menu's button for it used: 1 if it was this one (optionpages.cpp asks)
int moon_mods_button(int id);

#endif
