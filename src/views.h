// The game's screen: the three views (src/view.h) on it, the panels below
// them, and the map's list (0x64db00 to 0x65b080).
#ifndef E2150_VIEWS_H
#define E2150_VIEWS_H

#include "widgets.h"

// The screen's state
union Type_00752078 {
    DWORD bits;                         // 0 to 3: how it's made (0x64f0f0's, 0x64f220's); 5: the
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

    Class_0073badc *field_54;           // the image the map's drawn on, or 0 (Class_0073b474)
};

#endif
