// What the port adds to the game's options: a page for the display
// (optionpages.cpp) and a search among the keys (keysearch.cpp).
#ifndef MOON_OPTIONPAGES_H
#define MOON_OPTIONPAGES_H

struct Template;
class Dialog;

enum {
    DISPLAY_PAGE = 0x5d00,              // the page's resource, which is only the port's
    KEYS_PAGE = 0x3ca9,                 // the original's, laid out anew

    MENU_OPTIONS = 0x5d0,               // the main menu's button
    RESOLUTION,
    WHOLE_SCREEN,
    FRAME_LIMIT,
    ANTI_ALIASING,
    TEXTURE_FILTERING,
    TEXTURE_DETAIL,
    DISPLAY_SAID,                       // what isn't as chosen, and why
    KEY_SEARCH,                         // on the page of keys: what's searched,
    KEYS_SAID,                          // what became of a key,
    KEY_BY_PRESSING,                    // and the button to search one by pressing it
    SHOWS_UNDERGROUND,                  // on the display's page,
    BETTER_WATER                        // and this
};

// A dialog's template by its number: the port's, or the one given
const void *moon_option_template(int number, const void *original, unsigned size);

// The page of keys (keysearch.cpp): made; its search forgotten; and a message of the
// options' window that's about it: 1 if that's all
void moon_make_keys_page(Template &page);
void moon_forget_key_search();
int moon_keys_message(Dialog *window, unsigned message, int id, int param);

#endif
