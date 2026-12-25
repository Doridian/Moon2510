// The game's screen: the three views (src/view.h) on it, the panels below
// them, and the map's list (0x64db00 to 0x65b080).
#ifndef E2150_VIEWS_H
#define E2150_VIEWS_H

#include "menu.h"
#include "widgets.h"

// The screen's state
union ScreenState {
    DWORD bits;                         // 0 to 3: how it's made (0x64f0f0's, 0x64f220's; 3: the
                                        // bar is below); 8 to 15: the main menu's page; 5: the
                                        // panel at g_production_panel is shown, 7: the second and the
                                        // third view are; 17: g_selection_panel takes the width
    struct {
        DWORD field_0 : 21;
        DWORD field_2_21 : 2;           // 0x657bf0's, a bit each
        DWORD field_2_23 : 7;
        DWORD field_3_30 : 2;           // while a page hides the views: the one that was the
                                        // current one, and one
    };
};

// A message on the screen: kind 4 asks for a yes or a no. The answer goes to
// out, 6 for yes, and its owner's procedure gets message 0x113. The looks are
// the window's and its text's, 0 for the usual ones. Its window, or 0
// (src/dialogmade.cpp)
extern "C" Dialog *__stdcall show_message_box(
    const WCHAR *text, unsigned kind,
    int (__stdcall *procedure)(Dialog *window, unsigned message, int id, int param),
    int *out, Look *look, Look *text_look, int slides);

// The level's map, scrolled (0x7c bytes; made by make_map_window): what it shows is
// drawn from 0x569650 to 0x56c120, which it tells where it's scrolled and
// pressed
class MapScroller : public ScrollControl {
public:
    MapScroller *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    int make_map_scroller(const RECT *rect, Dialog *window);        // made
    void set_texture(Texture *texture, int scale);          // another texture on it
    __forceinline void cover(ImageControl *image);
    int own_scroll_across(int value, int last);     // slot 43: scrolled across
    int own_scroll_down(int value, int last);       // slot 44: up or down
    int FUN_0065ac00(int x, int y, int keys);       // slots 17 and 19: a button pressed: it keeps
                                                    // the mouse
    int own_right_released(int x, int y, int keys);  // slot 20: the right one released
    int own_left_released(int x, int y, int keys);  // slot 18: the left one released

    // A button released on it: whether it kept the mouse
    __forceinline int captured();

    static const Vftable vftable;

    ImageControl *map_image;            // the image the map's drawn on, or 0
};

// The background of a page of the main menu, or a full screen's picture: a
// window with an image (0x68 bytes; kind 19)
class BackgroundWindow : public Dialog {
public:
    static const Vftable vftable;

    __forceinline BackgroundWindow *construct();    // the constructor
    BackgroundWindow *construct_called();  // the same, out of line
    BackgroundWindow *own_deleting_destructor(unsigned flags);  // the deleting destructor
    // Made: the image is that of a page's number, or of the other's (-1 for
    // none) without one, or of the first's
    int make_background(const RECT *rect, int page, int other, int a);
    int own_class_bits();               // its kind
};

#endif
