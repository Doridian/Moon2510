// The game's screen: the three views (src/view.h) on it, the panels below
// them, and the map's list (0x64db00 to 0x65b080).
#ifndef E2150_VIEWS_H
#define E2150_VIEWS_H

#include "widgets.h"

// The screen's state
union Type_00752078 {
    DWORD bits;                         // 0 to 3: how it's made (0x64f0f0's, 0x64f220's; 3: the
                                        // bar is below); 8 to 15: the main menu's page; 5: the
                                        // panel at DAT_00a3d258 is shown, 7: the second and the
                                        // third view are; 17: DAT_00a3d25c takes the width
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
extern "C" Class_0073b1bc *__stdcall FUN_006279d0(const char *text, unsigned kind, int a, int *out,
                                                  Class_0073c898 *look, Class_0073c898 *text_look,
                                                  int b);

// The level's map, scrolled (0x58 bytes; made by 0x6515f0): what it shows is
// drawn from 0x569650 to 0x56c120, which it tells where it's scrolled and
// pressed
class Class_0073c760 : public Class_0073c134 {
public:
    Class_0073c760 *FUN_0065a950(unsigned flags);   // slot 0: the deleting destructor
    int FUN_0065ab80(int value, int last);          // slot 43: scrolled across
    int FUN_0065abc0(int value, int last);          // slot 44: up or down
    int FUN_0065ac00(int x, int y, int keys);       // slots 17 and 19: a button pressed: it keeps
                                                    // the mouse
    int FUN_0065ac30(int x, int y, int keys);       // slot 20: the right one released
    int FUN_0065acf0(int x, int y, int keys);       // slot 18: the left one released

    // A button released on it: whether it kept the mouse
    __forceinline int captured();

    static const Vftable vftable;

    Class_0073b474 *field_54;           // the image the map's drawn on, or 0
};

// The background of a page of the main menu, or a full screen's picture: a
// window with an image (0x68 bytes; kind 19)
class Class_00734d1c : public Class_0073b1bc {
public:
    static const Vftable vftable;

    Class_00734d1c *FUN_00519df0();     // the constructor
    Class_00734d1c *FUN_00519e10(unsigned flags);   // the deleting destructor
    // Made: the image is that of a page's number, or of the other's (-1 for
    // none) without one, or of the first's
    int FUN_00519e40(const RECT *rect, int page, int other, int a);
    int FUN_0051a010();                 // its kind
};

// The menu on the game's bar (0x64 bytes; made from a menu of the program's
// resources)
class Class_0073ca8c : public Class_0073c9f8 {
public:
    // Shown: its place, set to what it takes, and who's told of what's chosen
    int FUN_0066aa70(RECT *rect, int (__stdcall *procedure)(Class_0073b1bc *window,
                                                            unsigned message, int id, int param),
                     unsigned flags, int a);
};

#endif
