// The game's screen: the three views (src/view.h) on it, the panels below
// them, and the map's list.
#ifndef E2150_VIEWS_H
#define E2150_VIEWS_H

#include "menu.h"
#include "widgets.h"

// The screen's state
union ScreenState {
    DWORD bits;                         // 0 to 3: how it's made (set_panel_places, set_panel_layout; 3: the
                                        // bar is below); 8 to 15: the main menu's page; 5: the
                                        // panel at g_production_panel is shown, 7: the second and the
                                        // third view are; 17: g_selection_panel takes the width
    struct {
        DWORD field_0 : 21;
        DWORD quits_after : 2;          // quit_after_game's, a bit each
        DWORD field_2_23 : 7;
        DWORD field_3_30 : 2;           // while a page hides the views: the one that was the
                                        // current one, and one
    };
};

// A message on the screen: kind 4 asks for a yes or a no. The answer goes to
// out, 6 for yes, and its owner's procedure gets message 0x113. The looks are
// the window's and its text's, 0 for the usual ones. Its window, or 0
// (src/dialogmade.cpp)
extern "C" Dialog *show_message_box(
    const WCHAR *text, unsigned kind,
    int (*procedure)(Dialog *window, unsigned message, int id, int param),
    int *out, Look *look, Look *text_look, int slides);

// The level's map, scrolled (0x7c bytes; made by make_map_window): what it shows is
// src/mapdraw.cpp's, which it tells where it's scrolled and pressed
class MapScroller : public ScrollControl {
public:
    MapScroller *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    int make_map_scroller(const RECT *rect, Dialog *window);        // made
    void set_texture(Texture *texture, int scale);          // another texture on it
    inline void cover(ImageControl *image);
    int own_scroll_across(int value, int last);     // slot 54: scrolled across
    int own_scroll_down(int value, int last);       // slot 55: up or down
    int own_button_pressed(int x, int y, int keys);  // slots 22 and 24: a button pressed: it keeps
                                                    // the mouse
    int own_right_released(int x, int y, int keys);  // slot 25: the right one released
    int own_left_released(int x, int y, int keys);  // slot 23: the left one released

    // A button released on it: whether it kept the mouse
    inline int captured();

    static const Vftable vftable;

    ImageControl *map_image;            // the image the map's drawn on, or 0
};

// Which part of a picture behind a menu is shown: all that's drawn on, and on a wide screen what
// matters in it, by the picture's number
int moon_background_part(int part, const RECT &screen, int picture);    // port/runtime/background.cpp
#define SHOWN_PART(part, where, picture) moon_background_part(part, *(where), (int)(size_t)(picture))
// The game's name shown by itself, where the part of the picture that's shown is without it
void moon_show_name(Window *window, const RECT &screen, int picture);
// A menu's page, by its left edge in the resources, moved to the pole in that picture
void moon_hang_on_pole(int left, RECT *place);

// The background of a page of the main menu, or a full screen's picture: a
// window with an image (0x68 bytes; kind 19)
class BackgroundWindow : public Dialog {
public:
    static const Vftable vftable;

    inline BackgroundWindow *construct();           // the constructor
    BackgroundWindow *construct_called();  // the same, out of line
    BackgroundWindow *own_deleting_destructor(unsigned flags);  // the deleting destructor
    // Made: the image is that of a page's number, or of the other's (-1 for
    // none) without one, or of the first's
    int make_background(const RECT *rect, int page, int other, int hides_views);
    int own_class_bits();               // its kind
};

#endif
