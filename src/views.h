// The game's screen: the three views (src/view.h) on it, the panels below
// them, and the map's list (0x64db00 to 0x65b080).
#ifndef E2150_VIEWS_H
#define E2150_VIEWS_H

#include "menu.h"
#include "widgets.h"

// The screen's state
union Type_00752078 {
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

// The level's map, scrolled (0x7c bytes; made by 0x6515f0): what it shows is
// drawn from 0x569650 to 0x56c120, which it tells where it's scrolled and
// pressed
class MapScroller : public ScrollControl {
public:
    MapScroller *FUN_0065a950(unsigned flags);      // slot 0: the deleting destructor
    int FUN_0065a9a0(const RECT *rect, Dialog *window);             // made
    void FUN_0065aa70(Texture *texture, int scale);         // another texture on it
    __forceinline void cover(ImageControl *image);
    int FUN_0065ab80(int value, int last);          // slot 43: scrolled across
    int FUN_0065abc0(int value, int last);          // slot 44: up or down
    int FUN_0065ac00(int x, int y, int keys);       // slots 17 and 19: a button pressed: it keeps
                                                    // the mouse
    int FUN_0065ac30(int x, int y, int keys);       // slot 20: the right one released
    int FUN_0065acf0(int x, int y, int keys);       // slot 18: the left one released

    // A button released on it: whether it kept the mouse
    __forceinline int captured();

    static const Vftable vftable;

    ImageControl *field_78;             // the image the map's drawn on, or 0
};

// The background of a page of the main menu, or a full screen's picture: a
// window with an image (0x68 bytes; kind 19)
class BackgroundWindow : public Dialog {
public:
    static const Vftable vftable;

    __forceinline BackgroundWindow *construct();    // the constructor
    BackgroundWindow *FUN_00519df0();   // the same, out of line
    BackgroundWindow *FUN_00519e10(unsigned flags);  // the deleting destructor
    // Made: the image is that of a page's number, or of the other's (-1 for
    // none) without one, or of the first's
    int FUN_00519e40(const RECT *rect, int page, int other, int a);
    int FUN_0051a010();                 // its kind
};

#endif
