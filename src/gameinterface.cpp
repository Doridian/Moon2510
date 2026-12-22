// The game's screen made and laid out: the bar, the map, the two panels, the
// lines between the views and the views themselves (src/views.h). The
// console's GameInterface.* commands come here. 0x64e820 to 0x654860.
//
// DAT_00752078's low bits say how it's laid out: 0 and 1 the side the map
// and the first panel take (0 the top, 1 the bottom, 2 the left, 3 the
// right); 2 whether the other panel takes the left or the top, not the
// right or the bottom; 3 whether the bar is below.
#include <math.h>
#include <windows.h>
#include "views.h"
#include "controls.h"
#include "view.h"
#include "game.h"
#include "pages.h"
#include "dialog.h"
#include "editor.h"
#include "messages.h"
#include "names.h"
#include "stream.h"
#include "terrain.h"
#include "ai.h"
#include "console.h"

extern "C" int DAT_00745420;            // the game's state: 0 to 2 a game's, 3 the editor's
extern "C" Type_00752078 DAT_00752078;
extern "C" int DAT_00a3ea10;            // bits; 2: it's one of several machines
extern "C" int DAT_009dcd60;            // 1 below state 4
extern "C" int DAT_00a3d238;            // the screen's size
extern "C" int DAT_00a3d23c;
extern "C" int DAT_00a3d21c;            // how the views share it: 4 for the main menu, 5 for none
extern "C" float DAT_00a3d2e0;          // the interface's scale, across
extern "C" float DAT_00a3d2dc;          // and down
extern "C" RECT DAT_00a3d240;           // the current view's right top corner, where 0x66c290 draws
extern "C" int DAT_00a3d1e4;            // what the main menu's question was closed with, -1 for
extern "C" int DAT_00a3d1e8;            // nothing; and the game's
extern "C" int LSDAT_0077104c;          // interface.WideVertPanel: a fifth column in the panel

extern "C" Class_0073b1bc *DAT_00a3d208;    // the main menu's page, held, or 0
extern "C" Class_0073b1bc *DAT_00a3d20c;    // a window of its own, held, or 0
extern "C" Class_0073b1bc *DAT_00a3d210;    // the line between the second and the third view
extern "C" Class_0073b1bc *DAT_00a3d214;    // and the one between those and the first
extern "C" Class_0073b1bc *DAT_00a3d224;    // the messages'
extern "C" Class_0073b1bc *DAT_00a3d228;    // the dialog on the main menu's page, held, or 0
extern "C" Class_0073b1bc *DAT_00a3d250;    // the map's
extern "C" Class_0073b1bc *DAT_00a3d254;    // the bar
extern "C" Class_007343b0 *DAT_00a3d258;    // the panel of what the buildings do
extern "C" Class_0073b1bc *DAT_00a3d25c;    // the panel of what's selected
extern "C" Class_0073ae70 *DAT_00a3d1bc;    // the cursors' texture
extern "C" HANDLE DAT_00a3d1c0;
extern "C" LSType_00715ff0 DAT_00a3d1e0;  // the last message
static Class_0073b1bc *const DAT_0073c734 = 0;  // the null one

// A rectangle returned
struct Place : public RECT {
    __forceinline const RECT *at() const { return this; }
};

extern "C" int __stdcall FUN_00654da0(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_004f28d0(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_006561a0(Class_0073b1bc *window, unsigned message, int id, int param);
extern "C" void __stdcall FUN_00668b20(Class_0073b1bc *window, Class_0073b1bc *above);
extern "C" void __stdcall FUN_00668cd0(Class_0073c8d0 *window, Class_0073c8d0 *other);
extern "C" int __stdcall FUN_005fbd40(int view, int shown);     // told a view's shown or not
extern "C" int __stdcall FUN_005fba90(int view);                // the current one
extern "C" void __stdcall FUN_005fb960(int view, int *place, int camera);   // its place told
extern "C" void __stdcall FUN_005fb9b0(int camera, int level, int x, int y, int layer, int at_once);
extern "C" void __stdcall FUN_0066c290(int first, int level);
extern "C" int __stdcall FUN_0056ace0(Class_0073a940 *level);   // the map is of this level
extern "C" int FUN_00569c90();                                  // drawn anew
extern "C" int __stdcall FUN_005729d0();                        // the levels there are, a bit each
extern "C" void FUN_006545c0();
extern "C" int __stdcall FUN_005f9bc0(Class_0073d078 *stream);  // the cameras' records read
extern "C" int __stdcall FUN_005f9a30(Class_0073d078 *stream);  // and written
extern "C" Place __stdcall FUN_00652310(int *above);
extern "C" int __stdcall FUN_00653370(int across, int first);
extern "C" int __stdcall FUN_006534d0(int first);
extern "C" int FUN_00653c40();
extern "C" void __stdcall FUN_00653ea0(int view);
extern "C" int FUN_006517c0();
extern "C" Class_0073b1bc *DAT_00a3d2c4;    // a window the panels keep, or 0
extern "C" Type_006fe590 LSDAT_00a5e3fc;    // the scheme's name
extern "C" int LSDAT_007710a8;          // 1 until the first screen
extern "C" float LSDAT_00771760;        // the screen's width by LSDAT_0075a160, a 80th
extern "C" const float LSDAT_0075a160;
extern "C" Type_004127b0 DAT_00a3d1c8;  // where the right button was pressed; -2: it isn't
extern "C" Type_004127b0 LSDAT_00a5e3ac;    // the middle one
extern "C" Type_004127b0 DAT_00a3d1d8;  // and the left one
extern "C" int DAT_00a3d530;            // where the mouse is, in eighths of a pixel, and its wheel
extern "C" int DAT_00a3d534;
extern "C" int DAT_00a3d538;
extern "C" void LS_0046b480();
extern "C" int __stdcall FUN_00667dc0(const char *file);    // the looks read
extern "C" int __stdcall FUN_005d8f60(const char *file);    // the cursors' file
extern "C" Class_0073ae70 *__stdcall FUN_005ece90(const char *name);
extern "C" void FUN_0066c120();
extern "C" int __stdcall FUN_0064f300(int page);
extern "C" int FUN_00650240();          // the bar made
extern "C" int FUN_00651a10();
extern "C" int FUN_006515f0();
extern "C" int FUN_00651900();
extern "C" int FUN_00652020();
extern "C" void FUN_006536a0();
extern "C" void __stdcall FUN_006681b0(Class_0073b1bc *window, int a);  // the window with the keys
extern "C" BYTE DAT_00a3d520;           // bits: the mouse's buttons down
extern "C" int DAT_00a3d1c4;            // the cursor: 0x24 for the views'
extern "C" int DAT_00a3d1b8;            // the ticks until the menu's music starts, or 0
extern "C" int DAT_00752080;            // the ticks a message stays
extern "C" float DAT_00752088;          // how fast the mouse at an edge moves a view
extern "C" float LSDAT_00771060;        // how fast the commands' keys do
extern "C" int LSDAT_00771064;          // interface.WheelZoomFactor
extern "C" int DAT_009dcd8c;            // the tile the mouse is over, or -1
extern "C" int DAT_009dcd90;
extern "C" int DAT_009dcd94;
extern "C" Type_004127b0 DAT_00a3d188;  // a static position, its bit and its destructor
extern "C" BYTE DAT_00a3d18e;
extern "C" void __cdecl FUN_006589b0();
extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit
extern "C" int DAT_00a3d2a8;            // whether the window with the keys has the mouse too
extern "C" BYTE DAT_00a3d2a5;           // the key pressed or released, by its place on the keyboard
extern "C" Class_0073c8d0 *__stdcall FUN_00668100(int x, int y);
extern "C" int __stdcall FUN_0066f670(unsigned button, int *x, int *y);
extern "C" int __stdcall FUN_0066ec40(int ticks);   // the mouse and the keyboard read
extern "C" int __stdcall FUN_00668090(int ticks);
extern "C" int FUN_0066b870();
extern "C" void __stdcall FUN_005fa3e0(int view, float across, float down); // a view moved,
extern "C" void __stdcall FUN_005fa610(int view, float by);     // nearer or farther,
extern "C" void __stdcall FUN_005fa670(int view, float by);     // turned,
extern "C" void __stdcall FUN_005fa730(int view, float by);     // and tilted
extern "C" BYTE __stdcall LS_004849b0(int command);     // whether a command's key is down
extern "C" void __stdcall FUN_004b8d40(int race);
extern "C" int FUN_0040b030();
extern "C" void __stdcall FUN_0056c120(int a);
extern "C" void FUN_005ff7e0();         // a picture of the screen saved
extern "C" int __stdcall FUN_006687c0(int key, int keys);
extern "C" int __stdcall FUN_006688a0(int key, int keys);
extern "C" int __stdcall FUN_00668340(int x, int y, int keys);
extern "C" int __stdcall FUN_00668400(int x, int y, int keys);
extern "C" int __stdcall FUN_006684c0(int x, int y, int keys);
extern "C" int __stdcall FUN_00668580(int x, int y, int keys);
extern "C" int __stdcall FUN_00668640(int x, int y, int keys);
extern "C" int __stdcall FUN_00668700(int x, int y, int keys);
extern "C" int __stdcall LS_0067ba20(int x, int y, int keys);
extern "C" int __stdcall LS_0067bad0(int x, int y, int keys);
extern "C" int __stdcall LS_0067bce0(int x, int y, int keys);
extern "C" int __stdcall LS_0067bd90(int x, int y, int keys);
extern "C" int __stdcall LS_0067be40(int x, int y, int keys);
extern "C" int __stdcall LS_0067bef0(int x, int y, int keys);
extern "C" int __stdcall LS_0067b6a0(int x, int y, int turned, int keys);
extern "C" WORD DAT_00a3d190;           // the players a line for the others goes to, a bit each
extern "C" LSType_00715ff0 DAT_00a3d194;    // whom they are, before the line: a static, its bit
extern "C" BYTE DAT_00a3d198;           // and its destructor
extern "C" void __cdecl FUN_00656880();
extern "C" const DWORD LSDAT_00771068[16];  // the colours the players are named in
extern "C" LSType_00715ff0 *__stdcall LS_00716de0(LSType_00715ff0 *out, const LSType_00715ff0 &first,
                                                  const LSType_00715ff0 &second);   // both, joined
extern "C" LSType_00715ff0 *__stdcall LS_00716ea0(LSType_00715ff0 *out, const LSType_00715ff0 &first,
                                                  const WCHAR *second);
// A line sent to these players, and the text of one that can be
extern "C" int __stdcall FUN_00698450(const WCHAR *line, const WCHAR *to, WORD players);
extern "C" LSType_00715ff0 *__stdcall FUN_006985e0(LSType_00715ff0 *out, const WCHAR *text, int a);
extern "C" int DAT_00767a40;
extern "C" int DAT_00a3d1b4;
extern "C" Type_006fe590 DAT_00789db0;  // the name of the player's race's scheme
extern "C" HINSTANCE DAT_00a6a104;      // the texts' module
extern "C" int __stdcall FUN_0064edb0(int width, int height, const char *scheme, int keep);
extern "C" int DAT_00759f2c;            // the tick
extern "C" int LSDAT_007710ac;          // the one the panels last slid in
extern "C" int DAT_00746584;            // whether the controls have tips
extern "C" Class_0073a940 *DAT_009d08c4;    // the map's level
extern "C" int FUN_00667cc0();
extern "C" int FUN_00667d00();

// What the program holds the interface by (4 bytes; vtable 0x75a15c, one slot)
class LSClass_0075a15c {
public:
    virtual LSClass_0075a15c *FUN_0064e820(unsigned flags);     // the deleting destructor

    LSClass_0075a15c *LS_0065e4c0();    // the constructor
    void LS_0065e510();                 // the destructor

    static const Vftable vftable;
};

// A camera of a view's, or the current one below 0
static __forceinline Class_0073c824 *camera_of(Class_0073c828 *view, int index)
{
    if (index < 0)
        index = view->field_1c;
    return view->field_20[index];
}

// A view's level
static __forceinline Class_0073a940 *view_level(Class_0073c828 *view)
{
    return DAT_00767aac[DAT_009dc7e0.field_4[camera_of(view, -1)->field_8].field_88];
}

static __forceinline int upright()      // whether the panel is at the top or the bottom
{
    return (DAT_00752078.bits & 3) == 0 || (DAT_00752078.bits & 3) == 1;
}

static __forceinline int map_size()
{
    return DAT_00a3d2e0 >= 2.0f ? 256 : 128;
}



template <class T>
static __forceinline void take_window(T *&slot, T *window)
{
    if (slot && --slot->field_4 == 0)
        slot->FUN_006ffca0(1);
    slot = window;
}

static __forceinline Class_0073b1bc *new_window(unsigned style, const RECT *rect,
                                                Class_0073c898 *look)
{
    Class_0073b1bc *made = (Class_0073b1bc *)FUN_006f32e0(sizeof *made);
    return made ? made->FUN_00626e10(style, rect, look) : 0;
}

static __forceinline Class_0073b264 *new_button()
{
    Class_0073b264 *button = (Class_0073b264 *)FUN_006f32e0(sizeof *button);
    return button ? button->FUN_0062c570() : 0;
}

static __forceinline Class_0073bcb0 *new_line()
{
    Class_0073bcb0 *line = (Class_0073bcb0 *)FUN_006f32e0(sizeof *line);
    return line ? line->FUN_0062bdb0() : 0;
}

// A piece of a look's first state
static __forceinline const RECT &let_go_piece(Class_0073c898 *look, int index)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.find(0, found);
    const RECT &piece = found.field_0->field_10[index];
    found.let_go();
    return piece;
}

// The font of a look's first state, its number read inline, or 0
static __forceinline Type_0065de70 *first_font(Class_0073c898 *look)
{
    Type_006cde90 found;
    found.field_0 = 0;
    look->field_10.FUN_004961e0(0, &found.field_0);
    int font = found.field_0->field_8.first();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    Type_0065de70 *made = DAT_00a3d304[font];
    found.FUN_006cde90();
    return made;
}

// The map's window: a square, as large as the panel's width needs; how it
// slides goes to the last three
extern "C" Place __stdcall FUN_00652e20(int shown, int *upright_slide, int *to, int *from)
{
    Place rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = DAT_00a3d238;
    rect.bottom = DAT_00a3d23c;
    if (DAT_00752078.bits & 8)
        rect.bottom = DAT_00a3d254->field_20.top;
    else
        rect.top = DAT_00a3d254->field_20.bottom;
    int across = map_size() - DAT_00a3d2ec[35]->field_8;
    int down = map_size() - DAT_00a3d2ec[35]->field_c;
    int panel = FUN_00653370(!upright(), 1);
    if (upright() && down < panel)
        down = panel;
    if (!upright() && across < panel)
        across = panel;
    int size = across < down ? down : across;
    switch (DAT_00752078.bits & 3) {
    case 0:
        rect.bottom = rect.top + size;
        break;
    case 1:
        rect.top = rect.bottom - size;
        break;
    case 2:
        rect.right = rect.left + size;
        break;
    case 3:
        rect.left = rect.right - size;
        break;
    }
    if (upright()) {
        *upright_slide = 0;
        if (DAT_00752078.bits & 4) {
            *to = rect.right - size;
            *from = rect.right;
        } else {
            *to = rect.left;
            *from = rect.left - size;
        }
        rect.left = shown ? *to : *from;
        rect.right = rect.left + size;
    } else {
        *upright_slide = 1;
        if (DAT_00752078.bits & 4) {
            *to = rect.bottom - size;
            *from = rect.bottom;
        } else {
            *to = rect.top;
            *from = rect.top - size;
        }
        rect.top = shown ? *to : *from;
        rect.bottom = rect.top + size;
    }
    return rect;
}

// The first panel's, beside the map if by_map
extern "C" Place __stdcall FUN_00653000(int shown, int by_map, int *upright_slide, int *to, int *from)
{
    Place rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = DAT_00a3d238;
    rect.bottom = DAT_00a3d23c;
    int size = FUN_00653370(!upright(), 1);
    if (DAT_00752078.bits & 8)
        rect.bottom = DAT_00a3d254->field_20.top;
    else
        rect.top = DAT_00a3d254->field_20.bottom;
    switch (DAT_00752078.bits & 3) {
    case 0:
        rect.bottom = rect.top + size;
        *from = rect.top - size;
        break;
    case 1:
        rect.top = rect.bottom - size;
        *from = rect.bottom;
        break;
    case 2:
        rect.right = rect.left + size;
        *from = rect.left - size;
        break;
    case 3:
        rect.left = rect.right - size;
        *from = rect.right;
        break;
    }
    if (upright()) {
        *upright_slide = 1;
        if (by_map) {
            if (DAT_00752078.bits & 4)
                rect.right -= width(DAT_00a3d250->field_20);
            else
                rect.left += width(DAT_00a3d250->field_20);
        }
        *to = rect.top;
        if (!shown)
            OffsetRect(&rect, 0, *from - rect.top);
    } else {
        *upright_slide = 0;
        if (by_map) {
            if (DAT_00752078.bits & 4)
                rect.bottom -= height(DAT_00a3d250->field_20);
            else
                rect.top += height(DAT_00a3d250->field_20);
        }
        *to = rect.left;
        if (!shown)
            OffsetRect(&rect, *from - rect.left, 0);
    }
    return rect;
}

// And the other's, beside the first if by_panel
extern "C" Place __stdcall FUN_006531b0(int shown, int by_panel, int *upright_slide, int *to,
                                       int *from)
{
    Place rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = DAT_00a3d238;
    rect.bottom = DAT_00a3d23c;
    int size = FUN_00653370(upright(), 0);
    if (DAT_00752078.bits & 8)
        rect.bottom = DAT_00a3d254->field_20.top;
    else
        rect.top = DAT_00a3d254->field_20.bottom;
    if (upright()) {
        *upright_slide = 0;
        if (DAT_00752078.bits & 4) {
            rect.right = rect.left + size;
            *from = rect.left - size;
        } else {
            rect.left = rect.right - size;
            *from = rect.right;
        }
        *to = rect.left;
        if (!shown)
            OffsetRect(&rect, *from - rect.left, 0);
        if (by_panel) {
            if ((DAT_00752078.bits & 3) == 0)
                rect.top += height(DAT_00a3d25c->field_20);
            else
                rect.bottom -= height(DAT_00a3d25c->field_20);
        }
    } else {
        *upright_slide = 1;
        if (DAT_00752078.bits & 4) {
            rect.bottom = rect.top + size;
            *from = rect.top - size;
        } else {
            rect.top = rect.bottom - size;
            *from = rect.bottom;
        }
        *to = rect.top;
        if (!shown)
            OffsetRect(&rect, 0, *from - rect.top);
        if (by_panel) {
            if ((DAT_00752078.bits & 3) == 2)
                rect.left += width(DAT_00a3d25c->field_20);
            else
                rect.right -= width(DAT_00a3d25c->field_20);
        }
    }
    return rect;
}

// How wide a panel is, or how tall without upright: what 80 units leave
// when its frames and its tabs are taken off
extern "C" int __stdcall FUN_00653370(int across, int first)
{
    Class_0073c898 **looks = DAT_00a3d2ec;
    Class_0073c898 *window = looks[35];
    if (across) {
        Class_0073c898 *button = looks[21];
        int room = (int)(DAT_00a3d2e0 * 80.0f) - button->field_8 - looks[8]->field_8
                   - window->field_8;
        int least = FUN_006534d0(first);
        return room < least ? least : room;
    }
    Class_0073c898 *tabs = looks[8];
    int frame = window->field_c;
    int tab = tabs->field_c;
    const int *parts = tabs->held_values(0, 2);
    Class_0073c898 *page = DAT_00a3d2ec[*parts];
    int inside = page->field_c;
    const RECT &piece = let_go_piece(page, 2);
    Class_0073c898 *button = DAT_00a3d2ec[21];
    return (int)(DAT_00a3d2dc * 80.0f) - button->field_c - piece.bottom + piece.top - tab - frame
           + inside;
}

// What the panel's columns of texts take: four, or five
extern "C" int __stdcall FUN_006534d0(int first)
{
    const int *parts = DAT_00a3d2ec[8]->held_values(0, 2);
    Class_0073c898 *look = DAT_00a3d2ec[*parts];
    SIZE size = LS_00678500(L"W", 0, look->found_font_first(0), -1, 0);
    const RECT &left = look->freed_piece(0, 3);
    const RECT &right = look->freed_piece(0, 4);
    int columns = 4;
    if (LSDAT_0077104c && first)
        columns = 5;
    return columns * (size.cx + right.right - right.left + left.right - left.left)
           - DAT_00a3d2ec[21]->field_8 - DAT_00a3d2ec[8]->field_8 - look->field_8;
}

// The lines between the views put in the middle of what the panels leave,
// and their buttons where they meet
extern "C" void FUN_006536a0()
{
    if (!DAT_00a3d214 || !DAT_00a3d210)
        return;
    RECT room;
    room.left = 0;
    room.top = 0;
    room.right = DAT_00a3d238;
    room.bottom = DAT_00a3d23c;
    int up = upright();
    if (DAT_00752078.bits & 8)
        room.bottom -= height(DAT_00a3d254->field_20);
    else
        room.top += height(DAT_00a3d254->field_20);
    switch (DAT_00752078.bits & 3) {
    case 0:
        room.top = DAT_00a3d25c->field_20.bottom;
        break;
    case 1:
        room.bottom = DAT_00a3d25c->field_20.top;
        break;
    case 2:
        room.left = DAT_00a3d25c->field_20.right;
        break;
    case 3:
        room.right = DAT_00a3d25c->field_20.left;
        break;
    }
    RECT first;                         // the first line, and the other
    RECT second;
    if (up) {
        int middle = (room.bottom + room.top) / 2;
        first.top = middle - height(DAT_00a3d214->field_20) / 2;
        second.top = middle - height(DAT_00a3d210->field_20) / 2;
        second.bottom = height(DAT_00a3d210->field_20) + second.top;
        first.bottom = first.top - room.top + second.top;
        if (DAT_00752078.bits & 4) {
            room.left = DAT_00a3d258->field_20.right;
            first.left = (room.right - room.left) / 3 - width(DAT_00a3d214->field_20) / 2 + room.left;
            second.left = first.left - width(DAT_00a3d210->field_20);
            second.right = second.left - room.left + first.left;
        } else {
            second.right = DAT_00a3d258->field_20.left;
            first.left = (second.right - room.left) * 2 / 3 - width(DAT_00a3d214->field_20) / 2
                         + room.left;
            second.left = width(DAT_00a3d214->field_20) + first.left;
        }
        first.right = width(DAT_00a3d214->field_20) + first.left;
    } else {
        int middle = (room.left + room.right) / 2;
        first.left = middle - width(DAT_00a3d214->field_20) / 2;
        second.left = middle - width(DAT_00a3d210->field_20) / 2;
        second.right = width(DAT_00a3d210->field_20) + second.left;
        first.right = second.left - room.left + first.left;
        if (DAT_00752078.bits & 4) {
            room.top = DAT_00a3d258->field_20.bottom;
            first.top = (room.bottom - room.top) / 3 - height(DAT_00a3d214->field_20) / 2 + room.top;
            second.top = first.top - height(DAT_00a3d210->field_20);
            second.bottom = first.top - room.top + second.top;
        } else {
            second.bottom = DAT_00a3d258->field_20.top;
            first.top = (second.bottom - room.top) * 2 / 3 - height(DAT_00a3d214->field_20) / 2
                        + room.top;
            second.top = height(DAT_00a3d214->field_20) + first.top;
        }
        first.bottom = height(DAT_00a3d214->field_20) + first.top;
    }
    DAT_00a3d214->FUN_00629d30(first.left, first.top, -1);
    DAT_00a3d210->FUN_00629d30(second.left, second.top, -1);

    // The second line's button in its middle
    Class_0073c8d0 *button = DAT_00a3d210->FUN_0062a140(0x2108);
    RECT place = button->rect();
    button = DAT_00a3d210->FUN_0062a140(0x2108);
    button->FUN_00667b20(
        (second.right - place.right - second.left + place.left) / 2 - button->field_20.left
            + second.left,
        (second.bottom - second.top - place.bottom + place.top) / 2 - button->field_20.top
            + second.top);

    // The first's two on either side of the second
    button = DAT_00a3d214->FUN_0062a140(0x2109);
    place = button->rect();
    int x, y;
    if (up) {
        button = DAT_00a3d214->FUN_0062a140(0x2109);
        x = (first.right - place.right - first.left + place.left) / 2;
        button->FUN_00667b20(x - button->field_20.left + first.left,
                             second.top - (first.bottom - first.top - place.top + place.bottom) / 2
                                 - button->field_20.top);
        button = DAT_00a3d214->FUN_0062a140(0x210a);
        y = (first.bottom - first.top - place.bottom + place.top) / 2 - button->field_20.top
            + second.bottom;
        x = x - button->field_20.left + first.left;
    } else {
        button = DAT_00a3d214->FUN_0062a140(0x2109);
        y = (first.bottom - first.top - place.bottom + place.top) / 2;
        x = (first.right - place.right - first.left + place.left) / 2;
        button->FUN_00667b20(second.left - button->field_20.left - x,
                             first.top - button->field_20.top + y);
        button = DAT_00a3d214->FUN_0062a140(0x210a);
        y = first.top - button->field_20.top + y;
        x = x - button->field_20.left + second.left;
    }
    button->FUN_00667b20(x, y);
    DAT_00a3d214->FUN_0065f2c0();
    DAT_00a3d210->FUN_0065f2c0();
}

// The oldest message gone, and the others moved up
extern "C" void FUN_00653ba0()
{
    if (!DAT_00a3d1f0.field_8)
        return;
    if (DAT_00a3d1f0.field_4[0])
        DAT_00a3d1f0.field_4[0]->FUN_0062b190();
    DAT_00a3d1f0.remove_at_freed(0);
    for (int i = 0; i < DAT_00a3d1f0.field_8; i++) {
        Class_0073bcb0 *line = DAT_00a3d1f0.field_4[i];
        if (line)
            line->FUN_00667b20(0, line->field_20.top - line->field_20.bottom);
    }
}

static __forceinline void place_view(Class_0073c828 *view, const RECT &rect)
{
    *(RECT *)&view->field_8 = rect;
    FUN_005fb960(view->field_4, &view->field_8, -1);
}

// The views' places: the first alone, or with the two others by it
extern "C" int FUN_00653c40()
{
    if (!DAT_00a3d254 || !DAT_00a3d25c || !DAT_00a3d258 || !DAT_00a3d214 || !DAT_00a3d210)
        return 0;
    RECT first;
    first.left = 0;
    first.top = 0;
    first.right = DAT_00a3d238;
    first.bottom = DAT_00a3d23c;
    if (DAT_00752078.bits & 8)
        first.bottom = DAT_00a3d254->field_20.top;
    else
        first.top = DAT_00a3d254->field_20.bottom;
    switch (DAT_00752078.bits & 3) {
    case 0:
        if (first.top < DAT_00a3d25c->field_20.bottom)
            first.top = DAT_00a3d25c->field_20.bottom;
        break;
    case 1:
        if (first.bottom > DAT_00a3d25c->field_20.top)
            first.bottom = DAT_00a3d25c->field_20.top;
        break;
    case 2:
        if (first.left < DAT_00a3d25c->field_20.right)
            first.left = DAT_00a3d25c->field_20.right;
        break;
    case 3:
        if (first.right > DAT_00a3d25c->field_20.left)
            first.right = DAT_00a3d25c->field_20.left;
        break;
    }
    if (upright()) {
        if (DAT_00752078.bits & 4)
            first.left = DAT_00a3d258->field_20.right;
        else
            first.right = DAT_00a3d258->field_20.left;
    } else {
        if (DAT_00752078.bits & 4)
            first.top = DAT_00a3d258->field_20.bottom;
        else
            first.bottom = DAT_00a3d258->field_20.top;
    }
    RECT second = first;
    RECT third = first;
    if (DAT_00752078.bits & 0x80) {
        if (upright()) {
            if (DAT_00752078.bits & 4) {
                third.right = second.right = DAT_00a3d214->field_20.left;
                first.left = DAT_00a3d214->field_20.right;
            } else {
                third.left = second.left = DAT_00a3d214->field_20.right;
                first.right = DAT_00a3d214->field_20.left;
            }
            second.bottom = DAT_00a3d210->field_20.top;
            third.top = DAT_00a3d210->field_20.bottom;
        } else {
            if (DAT_00752078.bits & 4) {
                third.bottom = second.bottom = DAT_00a3d214->field_20.top;
                first.top = DAT_00a3d214->field_20.bottom;
            } else {
                third.top = second.top = DAT_00a3d214->field_20.bottom;
                first.bottom = DAT_00a3d214->field_20.top;
            }
            second.right = DAT_00a3d210->field_20.left;
            third.left = DAT_00a3d210->field_20.right;
        }
    }
    place_view(DAT_00a3d22c[0], first);
    place_view(DAT_00a3d22c[1], second);
    place_view(DAT_00a3d22c[2], third);
    FUN_00653ea0(DAT_009dc90c);
    return 1;
}

// The square in a view's corner, a sixth of its size, moved off the map
extern "C" void __stdcall FUN_00653ea0(int index)
{
    if (index < 0 || index >= 3)
        return;
    Class_0073c828 *view = DAT_00a3d22c[index];
    int size = (int)sqrt((double)((view->field_14 - view->field_c)
                                  * (view->field_10 - view->field_8))) / 6;
    DAT_00a3d240.top = view->field_c;
    DAT_00a3d240.left = view->field_10 - size;
    DAT_00a3d240.right = DAT_00a3d240.left + size;
    DAT_00a3d240.bottom = size + DAT_00a3d240.top;
    if (DAT_00752078.bits & 0x40) {
        RECT map = DAT_00a3d250->rect();
        POINT corner;
        corner.x = DAT_00a3d240.left;
        corner.y = DAT_00a3d240.top;
        POINT other;
        other.x = DAT_00a3d240.right;
        other.y = DAT_00a3d240.top;
        if (PtInRect(&map, corner) || PtInRect(&map, other)) {
            int tall = height(DAT_00a3d240);
            int wide = width(DAT_00a3d240);
            if (DAT_00745420 < 4) {
                switch (DAT_00752078.bits & 3) {
                case 0:
                    DAT_00a3d240.top = map.bottom;
                    DAT_00a3d240.bottom = map.bottom + tall;
                    break;
                case 1:
                    DAT_00a3d240.bottom = map.top;
                    DAT_00a3d240.top = map.top - tall;
                    break;
                case 2:
                    DAT_00a3d240.left = map.right;
                    DAT_00a3d240.right = map.right + wide;
                    break;
                case 3:
                    DAT_00a3d240.right = map.left;
                    DAT_00a3d240.left = map.left - wide;
                    break;
                }
            }
        }
    }
    Class_0073c828 *shown = view_by_index(index);
    FUN_0066c290(index == 0,
                 DAT_009dc7e0.field_4[shown->field_20[shown->field_1c]->field_8].field_88);
}

// The map's window, and the map in the middle of it
extern "C" int FUN_006515f0()
{
    RECT rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = 0;
    rect.bottom = 0;
    int upright_slide, to, from;
    Class_0073b1bc *window = (Class_0073b1bc *)FUN_006f32e0(sizeof *window);
    if (window) {
        Class_0073c898 *look = DAT_00a3d2ec[35];
        window = window->FUN_00626e10(
            (DAT_00752078.bits & 0x40) << 22 | 0x400001,
            FUN_00652e20(DAT_00752078.bits & 0x40, &upright_slide, &to, &from).at(), look);
    } else
        window = 0;
    take_called(DAT_00a3d250, window);
    DAT_00a3d250->FUN_00629e30(upright_slide, to, from);
    DAT_00a3d250->FUN_00629420(FUN_00654da0, 0, 0, 0);
    const RECT &inside = DAT_00a3d250->FUN_006676d0();
    rect.left = inside.left + (inside.right - map_size() - inside.left) / 2;
    rect.right = map_size() + rect.left;
    rect.top = inside.top + (inside.bottom - map_size() - inside.top) / 2;
    rect.bottom = map_size() + rect.top;
    Class_0073c760 *map = (Class_0073c760 *)FUN_006f32e0(sizeof *map);
    if (map) {
        map->FUN_00630e60();
        map->field_78 = 0;
        set_vftable(map, &Class_0073c760::vftable);
    }
    map->FUN_0065a9a0(&rect, DAT_00a3d250);
    FUN_00668b20(DAT_00a3d250, DAT_00a3d210);
    return 1;
}

// The panel of what's selected, with its tabs
extern "C" int FUN_006517c0()
{
    if (DAT_00a3d25c)
        DAT_00a3d25c->FUN_006278e0(-1);
    int upright_slide, to, from;
    Class_007342f8 *panel = (Class_007342f8 *)FUN_006f32e0(sizeof *panel);
    if (panel) {
        Class_0073c898 *look = DAT_00a3d2ec[35];
        panel = panel->FUN_004f2400(
            (DAT_00752078.bits & 0x10) << 24 | 0x400001,
            FUN_00653000(DAT_00752078.bits & 0x10, DAT_00752078.bits & 0x10000, &upright_slide, &to,
                          &from).at(),
            look);
    } else
        panel = 0;
    take_window(DAT_00a3d25c, (Class_0073b1bc *)panel);
    DAT_00a3d25c->FUN_00629e30(upright_slide, to, from);
    DAT_00a3d25c->FUN_00629420(FUN_00654da0, 0, 0, 0);
    Class_0073b520 *tabs = (Class_0073b520 *)FUN_006f32e0(sizeof *tabs);
    tabs = tabs ? tabs->FUN_00639410() : 0;
    tabs->FUN_00639560(0x90000000, &DAT_00a3d25c->FUN_006676d0(), DAT_00a3d25c, 0x210d, 0);
    FUN_00668cd0(DAT_00a3d25c, DAT_00a3d254);
    return FUN_00654da0(DAT_00a3d25c, 0x110, 0, 1);
}

// The panel of what the buildings do
extern "C" int FUN_00651900()
{
    if (DAT_00a3d258)
        DAT_00a3d258->FUN_006278e0(-1);
    Class_007343b0 *panel = (Class_007343b0 *)FUN_006f32e0(sizeof *panel);
    take_window(DAT_00a3d258, panel ? panel->FUN_004f26f0() : 0);
    int upright_slide, to, from;
    Class_0073c898 *look = DAT_00a3d2ec[35];
    DAT_00a3d258->FUN_00626f20((DAT_00752078.bits & 0x20) << 23 | 0x400001,
                               FUN_006531b0(DAT_00752078.bits & 0x20, DAT_00752078.bits & 0x20000,
                                             &upright_slide, &to, &from).at(),
                               look);
    DAT_00a3d258->FUN_00629e30(upright_slide, to, from);
    DAT_00a3d258->FUN_00629420(FUN_004f28d0, 0, 0, 0);
    FUN_00668b20(DAT_00a3d258, DAT_00a3d210);
    return FUN_00654da0(DAT_00a3d258, 0x110, 0, 2);
}

// The lines between the views, with the buttons that swap two of them
extern "C" int FUN_00651a10()
{
    RECT between;
    between.left = 0;
    between.top = 0;
    between.right = DAT_00a3d238;
    between.bottom = DAT_00a3d23c;
    RECT line;
    RECT other;
    line.left = other.left = 0;
    line.top = other.top = 0;
    Class_0073c898 *look, *other_look, *swap, *across;
    Class_0073c898 *grip = DAT_00a3d2ec[34];
    if (upright()) {
        look = DAT_00a3d2ec[33];
        other_look = DAT_00a3d2ec[32];
        swap = DAT_00a3d2ec[30];
        across = DAT_00a3d2ec[31];
        line.right = look->field_8;
        line.bottom = DAT_00a3d23c;
        other.right = DAT_00a3d238 / 3;
        other.bottom = other_look->field_c;
    } else {
        look = DAT_00a3d2ec[32];
        other_look = DAT_00a3d2ec[33];
        swap = DAT_00a3d2ec[31];
        across = DAT_00a3d2ec[30];
        line.right = DAT_00a3d238;
        line.bottom = look->field_c;
        other.right = other_look->field_8;
        other.bottom = DAT_00a3d23c / 3;
    }
    take_window(DAT_00a3d214, new_window((DAT_00752078.bits & 0x80) << 21 | 0x400001, &line, look));
    DAT_00a3d214->FUN_00629420(FUN_00654da0, 0, 0, 0);
    take_window(DAT_00a3d210, new_window((DAT_00752078.bits & 0x80) << 21 | 0x400001, &other, other_look));
    DAT_00a3d210->FUN_00629420(FUN_00654da0, 0, 0, 0);
    line.left += (line.right - line.left - grip->field_8) / 2;
    line.right = grip->field_8 + line.left;
    line.top += (line.bottom - line.top - grip->field_c) / 2;
    line.bottom = grip->field_c + line.top;
    Class_0073bcb0 *image = new_line();
    image->LS_00638770(DAT_00759e7c, 0x90000001, &line, DAT_00a3d214, -1, grip);
    line.right = swap->field_8 + line.left;
    line.bottom = swap->field_c + line.top;
    new_button()->LS_00639730(DAT_00759e7c, 0x90000000, &line, DAT_00a3d214, 0x2109, swap);
    new_button()->LS_00639730(DAT_00759e7c, 0x90000000, &line, DAT_00a3d214, 0x210a, swap);
    other.right = across->field_8 + other.left;
    other.bottom = across->field_c + other.top;
    new_button()->LS_00639730(DAT_00759e7c, 0x90000000, &between, DAT_00a3d210, 0x2108, across);
    return 1;
}

// The messages' window: its place, and whether it's above them
extern "C" Place __stdcall FUN_00652310(int *above)
{
    Place rect;
    int top;
    int left;
    int wide;
    if (!upright()) {
        wide = DAT_00a3d25c->field_20.left - DAT_00a3d25c->field_20.right + DAT_00a3d238;
        if (DAT_00752078.bits & 8) {
            *above = 1;
            if (DAT_00752078.bits & 4 && DAT_00752078.bits & 0x20)
                top = height(DAT_00a3d258->field_20);
            else
                top = 0;
        } else {
            *above = 0;
            if (!(DAT_00752078.bits & 4) && DAT_00752078.bits & 0x20)
                top = DAT_00a3d258->field_20.top - DAT_00a3d2ec[50]->called_font_first(0)->line()
                      - DAT_00a3d258->field_20.bottom + DAT_00a3d23c;
            else
                top = DAT_00a3d23c - DAT_00a3d2ec[50]->called_font_first(0)->line();
        }
        left = 0;
        if ((DAT_00752078.bits & 3) == 2) {
            if (DAT_00752078.bits & 0x40
                && !(DAT_00752078.bits & 8) != !(DAT_00752078.bits & 4))
                left = width(DAT_00a3d250->field_20);
            if (DAT_00752078.bits & 0x10 && width(DAT_00a3d25c->field_20) > left)
                left = width(DAT_00a3d25c->field_20);
        }
    } else {
        wide = DAT_00a3d258->field_20.left - DAT_00a3d258->field_20.right + DAT_00a3d238;
        if ((DAT_00752078.bits & 3) == 0) {
            *above = 0;
            if (DAT_00752078.bits & 8)
                top = DAT_00a3d254->field_20.top - first_font(DAT_00a3d2ec[50])->line()
                      - DAT_00a3d254->field_20.bottom + DAT_00a3d23c;
            else
                top = DAT_00a3d23c - first_font(DAT_00a3d2ec[50])->line();
        } else {
            *above = 1;
            if (DAT_00752078.bits & 8)
                top = 0;
            else
                top = height(DAT_00a3d254->field_20);
        }
        left = 0;
        if (DAT_00752078.bits & 4 && DAT_00752078.bits & 0x20)
            left = width(DAT_00a3d258->field_20);
    }
    int tall = DAT_00a3d2ec[50]->found_font_freed(0)->line();
    rect.left = left;
    rect.top = top;
    rect.right = wide + left;
    rect.bottom = tall + top;
    return rect;
}

// The messages' window made, with the texts of the weather, the time and
// what the console is given
extern "C" int FUN_00652020()
{
    RECT rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = 0;
    rect.bottom = 0;
    DAT_00a3d1f0.FUN_0063b4f0(0, -1, 1);
    LSType_00715ff0 none;
    none.init();
    DAT_00a3d1e0.ref(&none);
    none.release();
    Class_0073b1bc *panel;
    if ((DAT_00752078.bits & 3) == 2 || (DAT_00752078.bits & 3) == 3)
        panel = DAT_00a3d25c;
    else
        panel = DAT_00a3d258;
    int wide = panel->field_20.left - panel->field_20.right + DAT_00a3d238;
    int above;
    Class_0073b1bc *window = (Class_0073b1bc *)FUN_006f32e0(sizeof *window);
    if (window) {
        Class_0073c898 *look = DAT_00a3d2ec[2];
        window = window->FUN_00626e10(0x10400001, FUN_00652310(&above).at(), look);
    }
    take_called(DAT_00a3d224, window);
    rect = DAT_00a3d224->field_20;
    rect.bottom = DAT_00a3d2ec[50]->found_font_first(0)->line() + rect.top;
    rect.right = wide / 5 + rect.left;
    Class_0073bcb0 *line = new_line();
    line->LS_00638770(DAT_00759e7c, 0x90800000, &rect, DAT_00a3d224, 0x2110, DAT_00a3d2ec[50]);
    line->field_64 |= 0x400000;
    rect.left = rect.right;
    rect.right += wide / 5;
    line = new_line();
    line->LS_00638770(DAT_00759e7c, 0x90800000, &rect, DAT_00a3d224, 0x2111, DAT_00a3d2ec[50]);
    line->field_64 |= 0x400000;
    rect.left = rect.right;
    rect.right += wide * 3 / 5;
    line = new_line();
    line->LS_00638770(DAT_00759e7c, 0x90800000, &rect, DAT_00a3d224, 0x2112, DAT_00a3d2ec[50]);
    line->field_64 |= 0x400000;
    DAT_00a3d224->FUN_00629420(FUN_00654da0, 0, 1, 0);
    if (DAT_00767a68)
        DAT_00767a68->FUN_00490d60();
    return 1;
}

// A button of the bar pressed or not, as what it shows is there or not
static __forceinline void press(int id, int pressed)
{
    if ((((Class_0073b264 *)DAT_00a3d254->FUN_0062a140(id))->FUN_0062d460() != 0) != (pressed != 0))
        ((Class_0073b264 *)DAT_00a3d254->FUN_0062a140(id))->FUN_0062d470(pressed);
}

// The map shown or not. The panels slide one after the other: what's in the
// way goes first (0x654860 goes on)
extern "C" void __stdcall FUN_00652810(int shown)
{
    if (DAT_00752078.bits & 0x40 && shown)
        return;
    if (!(DAT_00752078.bits & 0x40) && !shown)
        return;
    if (DAT_00a3d250->field_5c & 0x20 && !(DAT_00a3d25c->field_6c & 0xff000000)
        && (!(DAT_00a3d25c->field_5c & 0x10000000) || !(DAT_00a3d258->field_6c & 0xff000000))) {
        if (DAT_00a3d25c->field_5c & 0x10000000) {
            if (DAT_00a3d258->field_5c & 0x10000000)
                DAT_00a3d258->FUN_00629520(0);
            else
                DAT_00a3d25c->FUN_00629520(0);
        } else
            DAT_00a3d250->FUN_00629520(shown ? 5 : 0);
    }
    if (shown)
        DAT_00752078.bits |= 0x40;
    else
        DAT_00752078.bits &= ~0x40;
    press(0x2100, shown);
}

// The first panel made again beside the map, or without it, if that has
// changed since
static __forceinline void place_panel(int by_map)
{
    if ((by_map && !(DAT_00752078.bits & 0x10000)) || (!by_map && DAT_00752078.bits & 0x10000)) {
        DWORD bits;
        if (by_map)
            bits = DAT_00752078.bits | 0x10000;
        else
            bits = DAT_00752078.bits & ~0x10000;
        DAT_00752078.bits = bits & ~0x10;
        FUN_006517c0();
        DAT_00752078.bits = bits;
    }
}

// The panel, the same way
extern "C" void __stdcall FUN_00652910(int shown)
{
    if (DAT_00752078.bits & 0x10 && shown)
        return;
    if (!(DAT_00752078.bits & 0x10) && !shown)
        return;
    if (DAT_00a3d25c->field_5c & 0x20 && !(DAT_00a3d250->field_6c & 0xff000000)
        && !(DAT_00a3d258->field_6c & 0xff000000)) {
        if (DAT_00a3d258->field_5c & 0x10000000)
            DAT_00a3d258->FUN_00629520(0);
        else {
            if (!(DAT_00a3d25c->field_6c & 0xff000000) && !(DAT_00a3d25c->field_5c & 0x10000000))
                place_panel(DAT_00a3d250->field_5c & 0x10000000);
            DAT_00a3d25c->FUN_00629520(shown ? 5 : 0);
        }
    }
    if (shown)
        DAT_00752078.bits |= 0x10;
    else
        DAT_00752078.bits &= ~0x10;
    press(0x2101, shown);
    if (DAT_00745420 == 3)
        ((Class_0073cd9c *)DAT_00767a68)->FUN_006c5970(shown);
}

static __forceinline void set_shown(Class_0073c828 *view)
{
    int shown = DAT_00752078.bits & 0x80 && !(DAT_00752078.bits & 0xc0000000) ? 1 : 0;
    view->field_18 = shown;
    FUN_005fbd40(view->field_4, shown);
}

// The second and the third view shown or not
extern "C" void __stdcall FUN_00652b50(int shown)
{
    DAT_00752078.bits ^= ((shown ? 0x80 : 0) ^ DAT_00752078.bits) & 0x80;
    int show = shown ? 5 : 0;
    DAT_00a3d214->FUN_00629520(show);
    DAT_00a3d210->FUN_00629520(show);
    FUN_00653c40();
    set_shown(DAT_00a3d22c[1]);
    set_shown(DAT_00a3d22c[2]);
    if (!shown)
        FUN_005fba90(DAT_00a3d22c[0]->field_4);
    FUN_00653ea0(DAT_009dc90c);
    press(0x2102, shown);
    Class_0073a940 *level = current_view_level();
    if (current_view())
        FUN_00654380(level, current_view(), 1);
}

static __forceinline void assign_camera(Class_0073c824 *&slot, Class_0073c824 *camera)
{
    Class_0073c824 *old = slot;
    slot = camera;
    if (camera)
        ++camera->field_4;
    if (old && --old->field_4 == 0)
        old->FUN_006ffca0(1);
}

// A camera on a level, and the room for a view
static __forceinline Class_0073c824 *new_camera(Class_0073a940 *level)
{
    Class_0073c824 *camera = (Class_0073c824 *)FUN_006f32e0(sizeof *camera);
    if (camera) {
        camera->FUN_006ffc90();
        camera->field_c.field_0 = 0;
        camera->field_c.init();
        set_vftable(camera, &Class_0073c824::vftable);
        camera->FUN_0065af10(level, DAT_00759e7c);
    }
    return camera;
}

static __forceinline Class_0073c828 *new_view()
{
    return (Class_0073c828 *)FUN_006f32e0(sizeof(Class_0073c828));
}

// MFC's RemoveAt, inline, on the cameras' array
static __forceinline void remove_camera(int index)
{
    int move = DAT_00a3d1a0.field_8 - (index + 1);
    if (DAT_00a3d1a0.field_4[index])
        DAT_00a3d1a0.field_4[index]->FUN_00462c20();
    if (move)
        memcpy(&DAT_00a3d1a0.field_4[index], &DAT_00a3d1a0.field_4[index + 1],
               move * sizeof *DAT_00a3d1a0.field_4);
    DAT_00a3d1a0.field_8--;
}

// Two views' cameras exchanged
extern "C" void __stdcall FUN_00654070(int a, int b)
{
    if (a < 0 || a >= 3 || b < 0 || b >= 3)
        return;
    int level = level_index(view_level(DAT_00a3d22c[a]));
    int other = level_index(view_level(DAT_00a3d22c[b]));
    Class_0073c824 *held = 0;
    for (int i = 0; i < 4; i++) {
        assign_camera(held, camera_of(DAT_00a3d22c[a], i));
        DAT_00a3d22c[a]->FUN_0065b1f0(camera_of(DAT_00a3d22c[b], i), i == other, -1);
        DAT_00a3d22c[b]->FUN_0065b1f0(held, i == level, -1);
    }
    Class_0073a940 *current = current_view_level();
    if (current_view())
        FUN_00654380(current, current_view(), 1);
    FUN_006545c0();
    if (held)
        held->less();
}

// The current view brought to the next level there is
extern "C" void FUN_00654250()
{
    Class_0073a940 *level = view_level(DAT_00a3d22c[DAT_009dc90c]);
    do {
        int index = level_index(level) + 1;
        for (; index <= level_index(level) + 4; index++)
            if (DAT_00767aac[index % 4])
                break;
        level = DAT_00767aac[index % 4];
    } while (!(FUN_005729d0() & 1 << level_index(level)));
    if (level != view_level(DAT_00a3d22c[DAT_009dc90c]))
        FUN_00654380(level, current_view(), 0);
}

// A view brought to a level: 0 if there's none like it to see
extern "C" int __stdcall FUN_00654380(Class_0073a940 *level, Class_0073c828 *view, int again)
{
    if (!(FUN_005729d0() & 1 << level_index(level)))
        return 0;
    if (view_level(view) == level && !again)
        return 1;
    view->FUN_0065b1f0(camera_of(view, level_index(level)), 1, -1);
    if (view->field_4 == DAT_009dc90c) {
        int index = level_index(level);
        Class_00730a1c *player = DAT_00767a68->FUN_0047e0a0()->field_8;
        DAT_00767a68->FUN_0047d650(player->FUN_0046ded0(index));
        FUN_006545c0();
    }
    return FUN_006544c0(
        DAT_009dc7e0.field_4[camera_of(view, -1)->field_8].field_84 == 0, view, 0);
}

// A view's camera brought to the surface or to the tunnels
extern "C" int __stdcall FUN_006544c0(int surface, Class_0073c828 *view, int)
{
    if (DAT_00745420 == 3)
        ((Class_0073cd9c *)DAT_00767a68)->FUN_006c4b20();
    FUN_005fb9b0(camera_of(view, -1)->field_8, -1, -1, -1, surface == 0, 1);
    if (view->field_4 == DAT_009dc90c) {
        ((Class_0073b264 *)DAT_00a3d254->FUN_0062a140(0x2105))->FUN_0062d470(surface == 0);
        Class_0073a940 *level = view_level(view);
        if (surface)
            level->field_28 = level->field_28 & ~0x45 | 0x2a;
        else
            level->field_28 = level->field_28 & ~0x2a | 0x45;
        if (DAT_009d08c4 == level)
            FUN_00569c90();
    }
    return 1;
}

// The level's name on the bar, in a tip too if there isn't room
extern "C" void FUN_006545c0()
{
    Type_006fe590 name;
    name.init();
    if (DAT_00a3d254) {
        Class_0073a940 *level = view_level(current_view());
        DAT_00757544(&name, level->field_18.field_0->field_c);
        DAT_00a3d254->FUN_0062afc0(0x2104, &name);
        if (((Class_0073badc *)DAT_00a3d254->FUN_0062a140(0x2104))->field_5c) {
            ((Class_0073badc *)DAT_00a3d254->FUN_0062a140(0x2104))->field_5c->FUN_0063aa60();
            ((Class_0073badc *)DAT_00a3d254->FUN_0062a140(0x2104))->FUN_0062b4b0(0);
        }
        Class_0073c898 *look
            = DAT_00a3d254->FUN_0062a140(0x2104)->field_1c;
        SIZE size = FUN_00665980(name.field_0->field_c, 0, first_font(look), -1, 0);
        if (size.cx > width(DAT_00a3d254->FUN_0062a140(0x2104)->FUN_006676d0()) && DAT_00746584) {
            Class_0073c668 *tip = (Class_0073c668 *)FUN_006f32e0(sizeof *tip);
            tip = tip ? tip->FUN_0063a730() : 0;
            tip->FUN_0063a7c0(name.field_0->field_c,
                              (Class_0073badc *)DAT_00a3d254->FUN_0062a140(0x2104), 1, 0, 0);
            ((Class_0073badc *)DAT_00a3d254->FUN_0062a140(0x2104))->FUN_0062b4b0(tip);
            tip->field_70 = DAT_00a3d254;
        }
        FUN_0056ace0(level);
        if (DAT_00767a68 && DAT_00745420 != 3)
            DAT_00767a68->FUN_0048f370();
    }
    name.release();
}

// The views' levels and what's shown, as a saved game has them
extern "C" int __stdcall FUN_0064e860(Class_0073d078 *stream)
{
    FUN_005f9bc0(stream);
    for (int i = 0; i < 3; i++) {
        int level;
        stream->FUN_006f4590(&level, sizeof level);
        if (level != -1 && view_by_index(i) && DAT_00767aac[level])
            FUN_00654380(DAT_00767aac[level], view_by_index(i), 0);
    }
    int panel, map, views, first, second;
    stream->FUN_006f4590(&panel, sizeof panel);
    stream->FUN_006f4590(&map, sizeof map);
    stream->FUN_006f4590(&views, sizeof views);
    stream->FUN_006f4590(&first, sizeof first);
    stream->FUN_006f4590(&second, sizeof second);
    FUN_00652810(map);
    FUN_00652910(panel);
    FUN_00652b50(views);
    if (first)
        DAT_00752078.bits &= ~0x800000;
    else
        DAT_00752078.bits |= 0x800000;
    if (second)
        DAT_00752078.bits &= ~0x1000000;
    else
        DAT_00752078.bits |= 0x1000000;
    return 1;
}

extern "C" int __stdcall FUN_0064e960(Class_0073d078 *stream)
{
    FUN_005f9a30(stream);
    int value;
    for (int i = 0; i < 3; i++) {
        value = -1;
        if (view_by_index(i) && camera_of(view_by_index(i), -1))
            value = DAT_009dc7e0.field_4[camera_of(view_by_index(i), -1)->field_8].field_88;
        stream->FUN_006f4990(&value, sizeof value);
    }
    value = DAT_00752078.bits & 0x10;
    stream->FUN_006f4990(&value, sizeof value);
    value = DAT_00752078.bits & 0x40;
    stream->FUN_006f4990(&value, sizeof value);
    value = DAT_00752078.bits & 0x80;
    stream->FUN_006f4990(&value, sizeof value);
    value = ~DAT_00752078.bits >> 23 & 1;
    stream->FUN_006f4990(&value, sizeof value);
    value = ~DAT_00752078.bits >> 24 & 1;
    stream->FUN_006f4990(&value, sizeof value);
    return 1;
}

static __forceinline void close(Class_0073b1bc *&slot)
{
    slot->FUN_006278e0(-1);
    if (slot)
        slot->FUN_00462c20();
    slot = 0;
}

static __forceinline void close_inline(Class_0073b1bc *&slot)
{
    slot->FUN_006278e0(-1);
    if (slot && --slot->field_4 == 0)
        slot->FUN_006ffca0(1);
    slot = 0;
}

// The screen's windows closed; bit 1 keeps the game's, 0 the main menu's
extern "C" int __stdcall FUN_0064eb40(int keep)
{
    if (!(keep & 2)) {
        if (DAT_00a3d250) {
            DAT_00a3d250->FUN_00629e30(0, 0, 0);
            close(DAT_00a3d250);
        }
        if (DAT_00a3d25c) {
            DAT_00a3d25c->FUN_00629e30(0, 0, 0);
            close(DAT_00a3d25c);
        }
        if (DAT_00a3d258) {
            DAT_00a3d258->FUN_00629e30(0, 0, 0);
            close((Class_0073b1bc *&)DAT_00a3d258);
        }
        if (DAT_00a3d254)
            close(DAT_00a3d254);
        if (DAT_00a3d214)
            close(DAT_00a3d214);
        if (DAT_00a3d210)
            close_inline(DAT_00a3d210);
        if (DAT_00a3d20c)
            close_inline(DAT_00a3d20c);
        if (DAT_00a3d224) {
            close_inline(DAT_00a3d224);
            DAT_00a3d1f0.FUN_0063b4f0(0, -1, 1);
        }
    }
    if (!(keep & 1)) {
        if (DAT_00a3d208)
            close_inline(DAT_00a3d208);
        if (DAT_00a3d228)
            close_inline(DAT_00a3d228);
    }
    return 1;
}

static __forceinline int same_place(const RECT &a, const RECT &b)
{
    return a.left == b.left && a.top == b.top && a.right == b.right && a.bottom == b.bottom;
}

#define SHOWN(window) ((window)->field_5c & 0x10000000)

// What the panels' windows' procedures do first. Message 0x113, a frame
// gone by: they slide, and the views with them. 0x14, one has stopped: the
// next that isn't as it should be goes
extern "C" int __stdcall FUN_00654860(Class_0073b1bc *window, unsigned message, int id, int param)
{
    switch (message) {
    case 0x113:
        if (LSDAT_007710ac != DAT_00759f2c) {
            FUN_00629760(DAT_00a3d250, 0x113, id, param);
            RECT place = DAT_00a3d25c->rect();
            FUN_00629760(DAT_00a3d25c, 0x113, id, param);
            int moved = !same_place(place, DAT_00a3d25c->field_20);
            place = DAT_00a3d258->rect();
            FUN_00629760(DAT_00a3d258, 0x113, id, param);
            if ((moved || !same_place(place, DAT_00a3d258->field_20))
                && !(DAT_00752078.bits & 0xc0000000)) {
                FUN_006536a0();
                FUN_00653c40();
            }
            LSDAT_007710ac = DAT_00759f2c;
        }
        return 1;
    case 0x14:
        break;
    default:
        return 0;
    }
    if (window == DAT_00a3d250) {
        if ((window->field_5c >> 22 & 0x40) != (DAT_00752078.bits & 0x40))
            window->FUN_00629520(DAT_00752078.bits & 0x40 ? 5 : 0);
        else if (!(DAT_00a3d258->field_6c & 0xff000000)) {
            place_panel(SHOWN(DAT_00a3d250));
            if (SHOWN(DAT_00a3d258)) {
                if ((DAT_00a3d25c->field_5c >> 24 & 0x10) != (DAT_00752078.bits & 0x10))
                    DAT_00a3d258->FUN_00629520(0);
            } else if ((DAT_00a3d25c->field_5c >> 24 & 0x10) != (DAT_00752078.bits & 0x10))
                DAT_00a3d25c->FUN_00629520(DAT_00752078.bits & 0x10 ? 5 : 0);
            else
                FUN_00654860(DAT_00a3d25c, 0x14, id, param);
        }
        FUN_00653ea0(DAT_009dc90c);
        if (!(DAT_00752078.bits & 0x40) && DAT_00a3d2c4 == DAT_00a3d250)
            take_called(DAT_00a3d2c4, (Class_0073b1bc *)0);
    }
    if (window == DAT_00a3d25c) {
        if ((DAT_00a3d250->field_5c >> 22 & 0x40) != (DAT_00752078.bits & 0x40)) {
            if (SHOWN(DAT_00a3d25c))
                DAT_00a3d25c->FUN_00629520(0);
            else
                DAT_00a3d250->FUN_00629520(DAT_00752078.bits & 0x40 ? 5 : 0);
        } else if ((window->field_5c >> 24 & 0x10) != (DAT_00752078.bits & 0x10))
            DAT_00a3d25c->FUN_00629520(DAT_00752078.bits & 0x10 ? 5 : 0);
        else {
            int first = SHOWN(DAT_00a3d25c);
            if ((first && !(DAT_00752078.bits & 0x20000))
                || (!first && DAT_00752078.bits & 0x20000)) {
                DWORD bits;
                if (first)
                    bits = DAT_00752078.bits | 0x20000;
                else
                    bits = DAT_00752078.bits & ~0x20000;
                DAT_00752078.bits = bits & ~0x20;
                FUN_00651900();
                DAT_00752078.bits = bits;
            }
            if ((DAT_00a3d258->field_5c >> 23 & 0x20) != (DAT_00752078.bits & 0x20))
                DAT_00a3d258->FUN_00629520(DAT_00752078.bits & 0x20 ? 5 : 0);
            else
                FUN_00654860(DAT_00a3d258, 0x14, id, param);
        }
        if (!(DAT_00752078.bits & 0x10) && DAT_00a3d2c4 == DAT_00a3d25c)
            take_called(DAT_00a3d2c4, (Class_0073b1bc *)0);
    }
    if (window == DAT_00a3d258) {
        if (!(DAT_00a3d250->field_6c & 0xff000000) && SHOWN(DAT_00a3d25c)
            && (DAT_00a3d250->field_5c >> 22 & 0x40) != (DAT_00752078.bits & 0x40)) {
            if (SHOWN(DAT_00a3d258))
                DAT_00a3d258->FUN_00629520(0);
            else
                DAT_00a3d25c->FUN_00629520(0);
        } else if (!(DAT_00a3d250->field_6c & 0xff000000)
                   && (DAT_00a3d25c->field_5c >> 24 & 0x10) != (DAT_00752078.bits & 0x10)) {
            if (SHOWN(DAT_00a3d258))
                DAT_00a3d258->FUN_00629520(0);
            else {
                if (!SHOWN(DAT_00a3d25c))
                    place_panel(DAT_00752078.bits & 0x40);
                DAT_00a3d25c->FUN_00629520(DAT_00752078.bits & 0x10 ? 5 : 0);
            }
        }
        if (!(DAT_00752078.bits & 0x20) && DAT_00a3d2c4 == DAT_00a3d258)
            take_window(DAT_00a3d2c4, (Class_0073b1bc *)0);
    }
    if (DAT_00a3d224) {
        RECT place = FUN_00652310(&param);  // it's no longer needed
        RECT now = DAT_00a3d224->FUN_006676d0();
        if (place.left != now.left || place.top != now.top)
            DAT_00a3d224->FUN_00629d30(place.left, place.top, -1);
    }
    return 0;
}

// A text the console's or the scripts' have, in the messages' window: for good, or
// only until the next with once set
extern "C" int __stdcall FUN_00657c20(const WCHAR *text, int lasting)
{
    LSType_00715ff0 shown;
    shown.init();
    Class_0073badc *line
        = DAT_00a3d224 ? (Class_0073badc *)DAT_00a3d224->FUN_0062a140(0x2112) : 0;
    int change = 1;
    if (!line) {
        shown.release();
        return 0;
    }
    WaitForSingleObject(DAT_00a3d1c0, INFINITE);
    if (lasting) {
        // One of the others' over it stays
        line->FUN_0062b830((Type_006fe590 *)&shown);
        const WCHAR *last = DAT_00a3d1e0.field_0->field_c;
        if (lstrlenW(last) == shown.field_0->field_8 && !wcscmp(shown.field_0->field_c, last))
            shown.assign(text);
        else
            change = 0;
        DAT_00a3d1e0.assign(text);
    } else if (text && wcslen(text))
        shown.assign(text);
    else
        shown.ref(&DAT_00a3d1e0);
    if (change)
        line->FUN_0062b8c0((Type_006fe590 *)&shown);
    ReleaseSemaphore(DAT_00a3d1c0, 1, 0);
    shown.release();
    return 1;
}

// A level's cameras for the views, when it's the first or another there is
extern "C" void __stdcall FUN_006589d0(Class_0073a940 *level)
{
    if (DAT_00745420 >= 4)
        return;
    for (int i = 0; i < 3; i++) {
        if (!DAT_00a3d22c[i]) {
            Class_0073c824 *cameras[3][4];
            memset(cameras, 0, sizeof cameras);
            for (int view = 0; view < 3; view++) {
                Class_0073c824 *camera = new_camera(level);
                cameras[view][level_index(level)] = camera;
            }
            Class_0073c828 *made = new_view();
            DAT_00a3d22c[0]
                = made ? made->FUN_0065b080(0, cameras[0], level_index(level), 1, 1) : 0;
            made = new_view();
            DAT_00a3d22c[1] = made ? made->FUN_0065b080(1, cameras[1], level_index(level),
                                                        DAT_00752078.bits >> 7 & 1, 0)
                                   : 0;
            made = new_view();
            DAT_00a3d22c[2] = made ? made->FUN_0065b080(2, cameras[2], level_index(level),
                                                        DAT_00752078.bits >> 7 & 1, 0)
                                   : 0;
            for (view = 0; view < 3; view++)
                cameras[view][level_index(level)]->less();
        } else {
            Class_0073c824 *camera = new_camera(level);
            DAT_00a3d22c[i]->FUN_0065b1f0(camera, 0, -1);
            camera->less();
        }
    }
    if (DAT_00a3d21c < 4) {
        FUN_00653c40();
        FUN_006545c0();
    }
}

// The cameras of a level that goes: its views show another, or go too
extern "C" void __stdcall FUN_00658c30(Class_0073a940 *level)
{
    for (int i = 0; i < DAT_00a3d1a0.field_8; i++)
        if (DAT_00767aac[DAT_009dc7e0.field_4[DAT_00a3d1a0.field_4[i]->field_8].field_88] == level)
            remove_camera(i);
    for (int view = 0; view < 3; view++) {
        if (DAT_00a3d22c[view] && view_level(DAT_00a3d22c[view]) == level) {
            int other = 0;
            for (; other < 4; other++)
                if (DAT_00767aac[other] && DAT_00767aac[other] != level
                    && FUN_005729d0() & 1 << other)
                    break;
            if (other < 4) {
                if (DAT_00767aac[other] && view >= -1 && view < 3 && view_by_index(view))
                    FUN_00654380(DAT_00767aac[other], view_by_index(view), 0);
                DAT_00a3d22c[view]->FUN_0065b1f0(0, 0, level_index(level));
            } else {
                if (DAT_00a3d22c[view])
                    DAT_00a3d22c[view]->FUN_0065b1a0(1);
                DAT_00a3d22c[view] = 0;
            }
        } else if (DAT_00a3d22c[view])
            DAT_00a3d22c[view]->FUN_0065b1f0(0, 0, level_index(level));
    }
    if (!DAT_00a3d22c[0]) {
        DAT_009dc90c = -1;
        if (DAT_009dcd68.field_4) {
            FUN_0071e2bc(DAT_009dcd68.field_4);
            DAT_009dcd68.field_4 = 0;
        }
        DAT_009dcd68.field_c = 0;
        DAT_009dcd68.field_8 = 0;
    }
}

// Type_006fe590's assign, for a text of a length known
static __forceinline void assign_text(Type_006fe590 &to, const char *text, unsigned length)
{
    if (!to.field_0)
        to.FUN_006fe590(length);
    else if (to.field_0->field_0 > 1 || to.field_0->field_4 < length)
        to.FUN_006fe660(to.field_0->field_8 + length);
    Type_006fe590::Buffer *buffer = to.field_0;
    memcpy(buffer->field_c, text, length);
    buffer->field_8 = length;
    buffer->field_c[length] = 0;
}

static __forceinline void drop_view(Class_0073c828 *&view)
{
    if (view)
        view->FUN_0065b1a0(1);
    view = 0;
}

// The views and the screen for a state of the game: 4 and up the main menu's.
// The three views show what there is: the surface, then the level the player
// has his part in; without a surface, the levels one after the other
extern "C" void __stdcall FUN_00658e90(int state, int make)
{
    Type_006fe590 scheme;
    scheme.init();
    drop_view(DAT_00a3d22c[0]);
    drop_view(DAT_00a3d22c[1]);
    drop_view(DAT_00a3d22c[2]);
    DAT_009dc90c = -1;
    DAT_009dcd68.FUN_0065b380(0, -1, 1);
    DAT_00a3d1e8 = -1;
    if (state < 4) {
        DAT_009dcd60 = 1;
        Class_0073c824 *cameras[3][4];
        memset(cameras, 0, sizeof cameras);
        for (int level = 0; level < 4; level++)
            for (int view = 0; view < 3; view++)
                cameras[view][level] = DAT_00767aac[level] ? new_camera(DAT_00767aac[level]) : 0;
        if (DAT_00767a68 && DAT_00767a68->FUN_0047e0a0()
            && DAT_00767a68->FUN_0047e0a0()->FUN_004c82b0())
            DAT_00767abc = DAT_00767a68->FUN_0047e0a0()->FUN_004c82b0();
        if (DAT_00767aac[0]) {
            Class_0073c828 *view = new_view();
            DAT_00a3d22c[0] = view ? view->FUN_0065b080(0, cameras[0], 0, 1, 1) : 0;
            view = new_view();
            DAT_00a3d22c[1]
                = view ? view->FUN_0065b080(1, cameras[1], 0, DAT_00752078.bits >> 7 & 1, 0) : 0;
            view = new_view();
            DAT_00a3d22c[2] = view ? view->FUN_0065b080(2, cameras[2],
                                                        DAT_00767abc ? level_index(DAT_00767abc) : 0,
                                                        DAT_00752078.bits >> 7 & 1, 0)
                                   : 0;
        } else if (DAT_00767a68) {
            int first = 0;
            if (DAT_00767abc)
                first = level_index(DAT_00767abc);
            else {
                int count = 0;
                for (int i = 0; i < 4; i++)
                    if (DAT_00767aac[i])
                        count++;
                if (!count)
                    goto made;
                for (i = 0; i < 4; i++)
                    if (DAT_00767aac[i]) {
                        first = i;
                        break;
                    }
            }
            int second = first < 3 ? first + 1 : 1;
            int third = first == 1 ? 3 : first == 2 ? 1 : 2;
            Class_0073c828 *view = new_view();
            DAT_00a3d22c[0] = view ? view->FUN_0065b080(0, cameras[0], first, 1, 1) : 0;
            if (DAT_00767aac[second] && FUN_005729d0() & 1 << second) {
                view = new_view();
                DAT_00a3d22c[1] = view ? view->FUN_0065b080(1, cameras[1], second, 1, 1) : 0;
            } else {
                view = new_view();
                DAT_00a3d22c[1] = view ? view->FUN_0065b080(1, cameras[1], first,
                                                            DAT_00752078.bits >> 7 & 1, 0)
                                       : 0;
            }
            if (DAT_00767aac[third] && FUN_005729d0() & 1 << third) {
                view = new_view();
                DAT_00a3d22c[2] = view ? view->FUN_0065b080(2, cameras[2], third, 1, 1) : 0;
            } else {
                view = new_view();
                DAT_00a3d22c[2] = view ? view->FUN_0065b080(2, cameras[2], first,
                                                            DAT_00752078.bits >> 7 & 1, 0)
                                       : 0;
            }
        }
    made:
        for (level = 0; level < 4; level++)
            for (int view = 0; view < 3; view++)
                if (cameras[view][level])
                    cameras[view][level]->less();
        FUN_005fba90(DAT_00a3d22c[0]->field_4);
        // The scheme of the side's
        scheme.assign(DAT_00789db0.field_0->field_c);
    } else {
        ((WindowArray<Class_0073b1bc> &)DAT_00a3d1a0).FUN_0063b4f0(0, -1, 1);
        DAT_009dcd60 = 0;
        char text[256];
        unsigned length = LoadStringA(DAT_00a6a104, 0x160a, text, 255);
        assign_text(scheme, text, length);
        DAT_00752078.bits &= 0x3fffffff;
        if (DAT_00752078.bits >> 8 & 0xff && DAT_00767a40 > 0)
            DAT_00752078.bits |= 0x100000;
        // Back to the page before the race's
        if ((DAT_00752078.bits >> 8 & 0xff) != 0x8f) {
            switch (DAT_00752078.bits >> 13 & 7) {
            case 1:
            case 2:
            case 3:
                DAT_00752078.bits = DAT_00752078.bits & ~0x1d00 | 0x200;
                break;
            case 4:
                DAT_00752078.bits
                    = DAT_00752078.bits & ~0x1b00 | (DAT_00a3ea10 & 0x100000 | 0x80000) >> 9;
                break;
            case 5:
                DAT_00752078.bits = DAT_00752078.bits & ~0x1c00 | 0x300;
                break;
            }
        }
        if (DAT_00a3d21c == 3)
            DAT_00752078.bits &= ~0xff00;
    }
    DAT_00a3d21c = state;
    DAT_00a3d1b4 = 0;
    if (make)
        FUN_0064edb0(DAT_00a3d238, DAT_00a3d23c, scheme.field_0->field_c, 0);
    else
        FUN_0064eb40(0);
    scheme.release();
}

// --- the interface itself ----------------------------------------------------------------

static __forceinline void open_file(Type_006fe590 &path, int kind, const char *name)
{
    FUN_00462c40(&path, kind, DAT_00759e7c, name);
}

// The screen for a size, made again: its cursors, its looks, its buttons and
// its fonts from the files a scheme's file names, unless it's the scheme there is
extern "C" int __stdcall FUN_0064edb0(int width, int height, const char *scheme, int keep)
{
    DAT_00752078.bits &= ~0x1800000;
    DAT_00a3d238 = width;
    DAT_00a3d23c = height;
    if (DAT_00a3d21c > 4)
        return 1;
    FUN_0064eb40(0);
    LS_0046b480();
    if (!LSDAT_00a5e3fc.is(scheme)) {
        LSDAT_00a5e3fc.assign(scheme);
        Class_0073d0b4 file;
        Type_006fe590 path;
        open_file(path, 0x1603, scheme);
        file.FUN_006f5730(path.field_0->field_c, 1);
        path.release();
        char line[260];
        file.FUN_006f4370(line, sizeof line, 4, 0);
        open_file(path, 0x1602, line);
        FUN_00667dc0(path.field_0->field_c);
        path.release();
        file.FUN_006f4370(line, sizeof line, 4, 0);
        open_file(path, 0x1606, line);
        FUN_005d8f60(path.field_0->field_c);
        path.release();
        file.FUN_006f4370(line, sizeof line, 4, 0);
        open_file(path, 0x1606, line);
        Class_0073ae70 *texture = FUN_005ece90(path.field_0->field_c);
        if (DAT_00a3d1bc)
            DAT_00a3d1bc->FUN_005ed2c0();
        DAT_00a3d1bc = texture;
        path.release();
        file.FUN_006f5910();
    }
    // The mouse in the middle, the first time
    if (LSDAT_007710a8) {
        LSDAT_007710a8 = 0;
        DAT_00a3d538 = 0;
        DAT_00a3d530 = DAT_00a3d238 / 2 << 3;
        DAT_00a3d534 = DAT_00a3d23c / 2 << 3;
    }
    LSDAT_00771760 = (float)width * LSDAT_0075a160;
    FUN_0066c120();
    if (keep)
        return 1;
    if (DAT_00a3d21c == 4) {
        if (DAT_00752078.bits & 0x100000)
            return FUN_0064f300(-1);
        if (DAT_00752078.bits & 0x200000)
            return FUN_0064f300(-2);
        return FUN_0064f300(DAT_00752078.bits >> 8 & 0xff);
    }
    FUN_0064eb40(1);
    if (!FUN_00651a10() || !FUN_00650240() || !FUN_006515f0() || !FUN_006517c0() || !FUN_00651900()
        || !FUN_00652020())
        return 0;
    if (DAT_00745420 == 3)
        DAT_00767a68->FUN_006c58d0();
    FUN_006536a0();
    FUN_00653c40();
    Class_0073c828 *view = DAT_00a3d22c[1];
    view->field_18 = DAT_00752078.bits >> 7 & 1;
    FUN_005fbd40(view->field_4, view->field_18);
    view = DAT_00a3d22c[2];
    view->field_18 = DAT_00752078.bits >> 7 & 1;
    FUN_005fbd40(view->field_4, view->field_18);
    FUN_006681b0(0, 0);
    return 1;
}

// All of it as the program starts
static __forceinline void share(Class_0073b1bc *&slot, Class_0073b1bc *window)
{
    Class_0073b1bc *old = slot;
    slot = window;
    if (window)
        ++window->field_4;
    if (old && --old->field_4 == 0)
        old->FUN_006ffca0(1);
}

extern "C" void LS_0065e7e0()
{
    DAT_00a3d1c8.field_4 = 0xfffe;
    LSDAT_00a5e3ac.field_4 = 0xfffe;
    DAT_00a3d1d8.field_4 = 0xfffe;
    DAT_00a3d21c = 5;
    if (DAT_00a3d20c)
        DAT_00a3d20c->FUN_00462c20();
    DAT_00a3d20c = 0;
    Class_0073b1bc *old = DAT_00a3d224;
    DAT_00a3d224 = 0;
    if (old && --old->field_4 == 0)
        old->FUN_006ffca0(1);
    share(DAT_00a3d210, DAT_00a3d224);
    share(DAT_00a3d214, DAT_00a3d210);
    share((Class_0073b1bc *&)DAT_00a3d258, DAT_00a3d214);
    share(DAT_00a3d25c, DAT_00a3d258);
    share(DAT_00a3d250, DAT_00a3d25c);
    share(DAT_00a3d254, DAT_00a3d250);
    DAT_00a3d1e8 = -1;
    DAT_00a3d1e4 = -1;
    if (DAT_00a3d1bc)
        DAT_00a3d1bc->FUN_005ed2c0();
    DAT_00a3d1bc = 0;
    DAT_00a3d1f0.FUN_0063b4f0(0, -1, 1);
    DAT_00752078.bits &= ~0x1800000;
    if (DAT_00a3ea10 & 0x400000)
        DAT_00752078.bits |= 0x8f00;
    DAT_009dcd60 = 0;
    DAT_009dc90c = -1;
    DAT_009dcd68.FUN_0065b380(0, -1, 1);
    DAT_009dc7e0.FUN_005fcc20(0, -1, 1);
    DAT_00a3d1c0 = CreateSemaphoreA(0, 1, 1, 0);
    FUN_00667cc0();
}

// And as it ends
extern "C" void FUN_0064eaa0()
{
    DAT_00752078.bits &= ~0x1800000;
    drop_view(DAT_00a3d22c[0]);
    drop_view(DAT_00a3d22c[1]);
    drop_view(DAT_00a3d22c[2]);
    DAT_009dc90c = -1;
    DAT_009dcd68.FUN_0065b380(0, -1, 1);
    FUN_0064eb40(0);
    if (DAT_00a3d1bc)
        DAT_00a3d1bc->FUN_005ed2c0();
    DAT_00a3d1bc = 0;
    if (DAT_00a3d1c0) {
        HANDLE semaphore = DAT_00a3d1c0;
        DAT_00a3d1c0 = 0;
        CloseHandle(semaphore);
    }
    Type_006fe590 none;
    none.init();
    LSDAT_00a5e3fc.ref(&none);
    none.release();
    FUN_00667d00();
}

// The object the program holds it by (vtable 0x75a15c)
LSClass_0075a15c *LSClass_0075a15c::LS_0065e4c0()
{
    set_vftable(this, &vftable);
    LS_0065e7e0();
    return this;
}

LSClass_0075a15c *LSClass_0075a15c::FUN_0064e820(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0064eaa0();
    if (flags & 1)
        FUN_0071e2bc(this);
    return this;
}

void LSClass_0075a15c::LS_0065e510()
{
    set_vftable(this, &vftable);
    FUN_0064eaa0();
}

// The console's GameInterface.Create and .Ground
extern "C" void __stdcall FUN_0064dbe0(const char *scheme)
{
    FUN_0064edb0(DAT_00a3d238, DAT_00a3d23c, scheme, 0);
}

extern "C" void __stdcall FUN_0064dc00(int surface)
{
    if (current_view())
        FUN_006544c0(surface, current_view(), 0);
}

// --- the mouse and the keys ----------------------------------------------------------------

// The view at a point with no window over it, or -1
static __forceinline int view_at(int x, int y)
{
    int i;
    for (i = 2; i >= 0; i--) {
        if (DAT_00a3d22c[i] && DAT_00a3d22c[i]->field_18) {
            POINT point = { x, y };
            if (PtInRect((const RECT *)&DAT_00a3d22c[i]->field_8, point))
                break;
        }
    }
    if (i >= 0 && FUN_00668100(x, y))
        i = -1;
    return i;
}

// How far into the eighth of the screen by an edge the mouse is: -1 to 1
static __forceinline float at_edge(int &at, int size)
{
    if (at <= 0) {
        at = 0;
        return -1.0f;
    }
    int eighth = size / 8;
    if (at < eighth)
        return (float)(at - eighth) / eighth;
    int far_one = size * 7 / 8;
    if (at < far_one)
        return 0.0f;
    if (at < size - 1)
        return (float)(at - far_one) / eighth;
    at = size - 1;
    return 1.0f;
}

static __forceinline float size_of(float value) { return value < 0.0f ? -value : value; }

// A frame gone by: the mouse and the commands' keys move, turn and zoom the
// views' cameras. The mouse stays where it was while it turns one
extern "C" void __stdcall FUN_00657ec0(int ticks)
{
    FUN_0066ec40(ticks);
    int wheel = DAT_00a3d538;
    BYTE buttons = DAT_00a3d520;
    int x = DAT_00a3d530 / 8;
    int y = DAT_00a3d534 / 8;
    DAT_00a3d1c4 = 0x24;
    if (FUN_0066b870()) {
        int column = DAT_00a3d530 / 8;
        int row = DAT_00a3d534 / 8;
        if (column < 0)
            column = 0;
        if (column >= DAT_00a3d238)
            column = DAT_00a3d238;
        if (row < 0)
            row = 0;
        if (row >= DAT_00a3d23c)
            row = DAT_00a3d23c;
        DAT_00a3d530 = column * 8;
        DAT_00a3d534 = row * 8;
        FUN_00668090(ticks);
        return;
    }
    if (DAT_00a3d21c < 4 && !(DAT_00752078.bits & 0xc0000000) && ~DAT_00752078.bits >> 24 & 1) {
        int from_x, from_y;
        if (FUN_0066f670(2, &from_x, &from_y)) {
            int view = view_at(from_x, from_y);
            if (view >= 0) {
                FUN_005fa670(view, (x - from_x) * (1.0f / 30));
                if (x != from_x) {
                    x = from_x;
                    DAT_00a3d1c4 = 3;
                }
                if (buttons & 1) {
                    FUN_005fa610(view, (y - from_y) * (1.0f / 30));
                    y = from_y;
                    FUN_005fa730(view, 0);
                } else {
                    FUN_005fa610(view, 0);
                    FUN_005fa730(view, (y - from_y) * (1.0f / 30));
                    y = from_y;
                }
            }
        }
        if (FUN_0066f670(0x10, &from_x, &from_y)) {
            int view = view_at(from_x, from_y);
            if (view >= 0) {
                FUN_005fa730(view, 0);
                FUN_005fa610(view, (y - from_y) * (1.0f / 30));
                y = from_y;
            }
        }
    }
    float across = at_edge(x, DAT_00a3d238);
    float down = at_edge(y, DAT_00a3d23c);
    if (DAT_00a3d21c < 4 && !(DAT_00752078.bits & 0xc0000000) && DAT_009dc90c >= 0) {
        if (size_of(across) >= 1.0f || size_of(down) >= 1.0f) {
            if (~DAT_00752078.bits >> 24 & 1) {
                down *= DAT_00752088;
                across *= DAT_00752088;
            } else {
                down = 0;
                across = 0;
            }
        } else if (~DAT_00752078.bits >> 24 & 1) {
            across = LS_004849b0(0x8b) ? -LSDAT_00771060 : LS_004849b0(0x8c) ? LSDAT_00771060 : 0;
            down = LS_004849b0(0x8d) ? -LSDAT_00771060 : LS_004849b0(0x8e) ? LSDAT_00771060 : 0;
        } else {
            across = 0;
            down = 0;
        }
        FUN_005fa3e0(DAT_009dc90c, across, down);
        for (int i = 0; i < 3; i++)
            if (DAT_00a3d22c[i] && DAT_00a3d22c[i]->field_4 != DAT_009dc90c)
                FUN_005fa3e0(i, 0, 0);
        if (~DAT_00752078.bits >> 24 & 1) {
            if (LS_004849b0(0x8f))
                FUN_005fa610(DAT_009dc90c, -LSDAT_00771060);
            else if (LS_004849b0(0x90))
                FUN_005fa610(DAT_009dc90c, LSDAT_00771060);
            else if (LS_004849b0(0x91))
                FUN_005fa730(DAT_009dc90c, -LSDAT_00771060);
            else if (LS_004849b0(0x92))
                FUN_005fa730(DAT_009dc90c, LSDAT_00771060);
            else if (LS_004849b0(0x93))
                FUN_005fa670(DAT_009dc90c, -LSDAT_00771060);
            else if (LS_004849b0(0x94))
                FUN_005fa670(DAT_009dc90c, LSDAT_00771060);
        }
    }
    DAT_00a3d534 = y * 8;
    DAT_00a3d530 = x * 8;
    DAT_00a3d538 = wheel;
    if ((unsigned)DAT_00759f2c % DAT_00752080 == 0)
        FUN_00653ba0();
    if (DAT_00a3d1b8 && --DAT_00a3d1b8 == 0)
        FUN_004b8d40(0);
    if (DAT_00745420 < 4 && FUN_0040b030() && (unsigned)DAT_00759f2c % 11 == 0)
        FUN_0056c120(0);
    FUN_00668090(ticks);
}

// Where the mouse is on the map, made the first time (0xffff over none)
static __forceinline const Type_004127b0 &mouse_tile()
{
    if (!(DAT_00a3d18e & 1)) {
        DAT_00a3d18e |= 1;
        DAT_00a3d188.clear();
        FUN_0071e4c5(FUN_006589b0);
    }
    if (DAT_009dcd8c == -1) {
        DAT_00a3d188.field_4 = 0xffff;
    } else {
        DAT_00a3d188.field_0 = DAT_009dcd8c << 8;
        DAT_00a3d188.field_2 = DAT_009dcd90 << 8;
        DAT_00a3d188.field_4 = DAT_009dcd94 << 13;
    }
    return DAT_00a3d188;
}

// A line for the console, or for the other players, opened over the first view
extern "C" int FUN_00651d20()
{
    RECT messages;
    messages.left = 0;
    messages.top = 0;
    messages.right = 0;
    messages.bottom = 0;
    RECT rect = *(RECT *)&DAT_00a3d22c[0]->field_8;
    Class_0073c8d0 *tabs = DAT_00a3d25c ? DAT_00a3d25c->FUN_0062a140(0x210d) : 0;
    const RECT &inside = tabs->FUN_006676d0();
    int wide = inside.top - DAT_00a3d2ec[35]->field_8 - inside.bottom + DAT_00a3d238;
    int tall = first_font(DAT_00a3d2ec[2])->line();
    rect.bottom -= 5;
    if ((DAT_00752078.bits & 3) == 1 && DAT_00752078.bits & 0x40 && !(DAT_00752078.bits & 4))
        rect.bottom = min(DAT_00a3d250->FUN_00629fb0().top, DAT_00a3d25c->FUN_00629fb0().top) - 5;
    rect.top = rect.bottom - tall;
    rect.right = wide * 2 / 3 - 5 + rect.left;
    rect.left += 5;
    if ((DAT_00752078.bits & 3) == 2 && DAT_00752078.bits & 0x40 && DAT_00752078.bits & 4)
        rect.left = max(DAT_00a3d25c->FUN_00629fb0().right, DAT_00a3d250->FUN_00629fb0().right) + 5;
    if (DAT_00a3d224)
        messages = DAT_00a3d224->field_20;
    // Off the messages
    POINT corner = { rect.left, rect.top };
    POINT second = { rect.right, rect.top };
    POINT third = { rect.right, rect.bottom };
    POINT fourth = { rect.left, rect.bottom };
    if (PtInRect(&messages, corner) || PtInRect(&messages, second) || PtInRect(&messages, third)
        || PtInRect(&messages, fourth)) {
        rect.bottom = rect.top;
        rect.top -= tall;
    }
    Class_0073b1bc *line = new_window(0x10400001, &rect, DAT_00a3d2ec[2]);
    line->FUN_00629420(FUN_006561a0, 0, 1, 0);
    if (--line->field_4 == 0)
        line->FUN_006ffca0(1);
    return 1;
}

// A message of the mouse's or of a key's: to the windows, or to the game when
// it's over a view and none of them keeps it. For a key, its number and the
// character, else the place and what the wheel turned
struct LSType_00667b70 {
    int field_0;
    int field_4;
    int field_8;
};

extern "C" int __stdcall FUN_006570d0(unsigned message, const LSType_00667b70 *event, int keys)
{
    if (!(~DAT_00752078.bits & 0x800000))
        return 0;
    if (DAT_00a3d21c < 4 && current_view()) {
        if (FUN_00403080(-1))
            DAT_00767abc = view_level(FUN_00403080(-1));
        else
            DAT_00767abc = 0;
    }
    Class_0073b1bc *focus = DAT_00a3d2c4;
    int captured = DAT_00a3d2a8;
    if (!focus && DAT_00a3d21c < 4) {
        if (message == 0x100
            && (view_at(DAT_00a3d530 / 8, DAT_00a3d534 / 8) >= 0 || DAT_009dc90c >= 0)) {
            if ((BYTE)event->field_0 == 0x1c) {
                FUN_00651d20();
                return 1;
            }
            if (!(~DAT_00752078.bits >> 24 & 1) || DAT_00767a68->FUN_00483980(event->field_0, keys))
                return 1;
            DAT_00a3d2a5 = event->field_0;
            return FUN_006687c0(event->field_4, keys);
        }
        if (message == 0x101) {
            if ((BYTE)event->field_0 == 0xb7) {
                FUN_005ff7e0();
                return 1;
            }
            if (DAT_00767a68->FUN_00483cc0(event->field_0))
                return 1;
            DAT_00a3d2a5 = event->field_0;
            return FUN_006688a0(event->field_4, keys);
        }
    } else {
        if (message == 0x100) {
            DAT_00a3d2a5 = event->field_0;
            return FUN_006687c0(event->field_4, keys);
        }
        if (message == 0x101) {
            if ((BYTE)event->field_0 == 0xb7) {
                FUN_005ff7e0();
                return 1;
            }
            DAT_00a3d2a5 = event->field_0;
            return FUN_006688a0(event->field_4, keys);
        }
    }
    if (DAT_00a3d21c < 4) {
        int view = view_at(event->field_0, event->field_4);
        // A button pressed on a view is the game's until it's let go
        if (message == 0x202 && DAT_00a3d1d8.field_4 != 0xfffe)
            view = 3;
        else if (message == 0x208 && LSDAT_00a5e3ac.field_4 != 0xfffe)
            view = 3;
        else if (message == 0x205 && DAT_00a3d1c8.field_4 != 0xfffe)
            view = 3;
        if (view >= 0 && (!focus || !captured)) {
            switch (message) {
            case 0x201:
                DAT_00a3d1d8 = mouse_tile();
                return DAT_00767a68->FUN_00487e70(&DAT_00a3d1d8, keys);
            case 0x202:
                DAT_00767a68->FUN_00487f10((int)&mouse_tile(), keys);
                DAT_00a3d1d8.field_4 = 0xfffe;
                return 1;
            case 0x203:
                DAT_00767a68->FUN_004882c0((int)&mouse_tile(), keys);
                return 1;
            case 0x204:
                DAT_00a3d1c8 = mouse_tile();
                DAT_00767a68->FUN_00488410((int)&DAT_00a3d1c8, keys);
                return 1;
            case 0x205:
                DAT_00767a68->FUN_00488420((int)&DAT_00a3d1c8, keys);
                DAT_00a3d1c8.field_4 = 0xfffe;
                return 1;
            case 0x207:
                LSDAT_00a5e3ac = mouse_tile();
                return 1;
            case 0x208:
                LSDAT_00a5e3ac.field_4 = 0xfffe;
                return 1;
            case 0x20a:
                FUN_005fa610(view, (float)event->field_8 / LSDAT_00771064);
                return 1;
            case 0x211:
                if (DAT_00a3d22c[view]->field_4 == DAT_009dc90c)
                    return DAT_00767a68->FUN_00488430((int)&mouse_tile(), keys);
                // Another view the current one, exchanged with the first if AutoFlip is on
                if (DAT_00752078.bits & 0x40000 && view) {
                    FUN_00654070(0, view);
                    view = 0;
                }
                if (DAT_00a3d22c[view]->field_4 != DAT_009dc90c) {
                    FUN_005fba90(DAT_00a3d22c[view]->field_4);
                    FUN_00653ea0(view);
                }
                {
                    Class_0073a940 *level = current_view_level();
                    if (current_view())
                        FUN_00654380(level, current_view(), 1);
                }
                return 1;
            }
            return 1;
        }
    }
    switch (message) {
    case 0x201:
        return FUN_00668340(event->field_0, event->field_4, keys);
    case 0x202:
        return FUN_00668400(event->field_0, event->field_4, keys);
    case 0x203:
        return FUN_00668700(event->field_0, event->field_4, keys);
    case 0x204:
        return FUN_006684c0(event->field_0, event->field_4, keys);
    case 0x205:
        return FUN_00668580(event->field_0, event->field_4, keys);
    case 0x206:
        return LS_0067bd90(event->field_0, event->field_4, keys);
    case 0x207:
        return LS_0067ba20(event->field_0, event->field_4, keys);
    case 0x208:
        return LS_0067bad0(event->field_0, event->field_4, keys);
    case 0x209:
        return LS_0067bef0(event->field_0, event->field_4, keys);
    case 0x20a:
        return LS_0067b6a0(event->field_0, event->field_4, event->field_8, keys);
    case 0x210:
        return FUN_00668640(event->field_0, event->field_4, keys);
    case 0x211:
        return LS_0067bce0(event->field_0, event->field_4, keys);
    case 0x212:
        return LS_0067be40(event->field_0, event->field_4, keys);
    }
    return 1;
}

// --- the line for the console and the other players ----------------------------------------

// Whether a line can go to a player: another one, a person who's still in
static __forceinline int can_be_told(int player, WORD own)
{
    return player != own && DAT_00767a6c[player] && DAT_00767a6c[player]->field_4c != 2
        && DAT_00767a6c[player]->FUN_0046ded0(0)->FUN_004c8ff0()->field_1c4 & 1;
}

// Whom a line goes to, by a number: 0 all, 1 the allies, 2 those not hostile
// either, from 3 one player. Gives their bits, and the game's text for them; 0
// if there's none
static __forceinline const char *told(int choice, WORD *to, Class_00730a1c *own_player, WORD own)
{
    int i;
    *to = 0;
    switch (choice) {
    case 0:
        for (i = 0; i < 16; i++) {
            if (can_be_told(i, own)) {
                *to = 0xffff;
                return "translateChatToAll";
            }
        }
        return 0;
    case 1:
        for (i = 0; i < 16; i++)
            if (1 << i & own_player->field_42 && can_be_told(i, own))
                *to |= 1 << i;
        return *to ? "translateChatToAllies" : 0;
    case 2:
        for (i = 0; i < 16; i++)
            if (1 << i & (own_player->field_46 | own_player->field_42) && can_be_told(i, own))
                *to |= 1 << i;
        return *to ? "translateChatToNeutral" : 0;
    }
    if (choice > 2 && choice < 19 && can_be_told(choice - 3, own)) {
        *to |= 1 << (choice - 3);
        return "translateChatToUser";
    }
    return 0;
}

// The next choice, or the one before, that there is anybody for: its text, and
// its number and players; empty if there's none
extern "C" LSType_00715ff0 *__stdcall FUN_006568b0(LSType_00715ff0 *out, int *choice, WORD *to,
                                                   int forward)
{
    LSType_00715ff0 text;
    text.init();
    Class_00730a1c *own_player = DAT_00767a68->FUN_0047e0a0()->field_8;
    WORD own = own_player->field_34;
    const char *key = 0;
    if (forward) {
        for (++*choice; *choice < 38; ++*choice)
            if ((key = told(*choice % 19, to, own_player, own)) != 0)
                break;
    } else {
        for (*choice += 18; *choice >= 0; --*choice)
            if ((key = told(*choice % 19, to, own_player, own)) != 0)
                break;
    }
    if (!key) {
        *to = 0;
        *choice = 0;
        out->make(L"");
        text.release();
        return out;
    }
    *choice %= 19;
    if (*choice < 3) {
        out->field_0 = 0;
        DAT_00757544((Type_006fe590 *)out, key);
        text.release();
        return out;
    }
    // A player's: the text in the player's colour, and the name
    LSType_00715ff0 user;
    user.field_0 = 0;
    DAT_00757544((Type_006fe590 *)&user, key);
    Class_00730a1c *player = DAT_00767a6c[*choice - 3];
    DWORD colour = LSDAT_00771068[player->field_38];
    LSType_00715ff0 start;
    start.make(L"<0x%08x>");
    LSType_00715ff0 joined;
    LSType_00715ff0 format;
    const LSType_00715ff0::Buffer *whole =
        LS_00716ea0(&format, *LS_00716de0(&joined, start, user), L"<*>")->field_0;
    const WCHAR *name = player->FUN_0046de30();
    FUN_00408c50((Type_006fe590 *)&text, (const char *)whole->field_c, colour, name);
    format.destroy();
    joined.destroy();
    start.destroy();
    user.destroy();
    return text.give(out);
}

// Whom the line goes to chosen again
static __forceinline void choose_told(int forward)
{
    LSType_00715ff0 made;
    DAT_00a3d194.ref(FUN_006568b0(&made, &DAT_00a3d1b4, &DAT_00a3d190, forward));
    made.destroy();
}

// Whom the line goes to, left in the window; and the place that's left
static __forceinline void show_told(Class_0073b1bc *window, RECT &rect)
{
    SIZE size = FUN_00665980((const char *)DAT_00a3d194.field_0->field_c, 0x40,
                             first_font(DAT_00a3d2ec[50]), -1, 0);
    rect = window->FUN_006676d0();
    rect.right = size.cx + rect.left;
    Class_0073bcb0 *label = new_line();
    label->FUN_0062baf0((const char *)DAT_00a3d194.field_0->field_c, 0x9080000c, &rect, window,
                        0x56b, DAT_00a3d2ec[50]);
    rect = window->FUN_006676d0();
    rect.left = label->field_20.right;
}

// And the line to type in, with the keys
static __forceinline void show_typed(Class_0073b1bc *window, const RECT &rect)
{
    Class_0073b97c *line = (Class_0073b97c *)FUN_006f32e0(sizeof *line);
    line = line ? line->FUN_006356c0() : 0;
    line->FUN_006357c0(0x90000080, &rect, window, 0x2120, DAT_00a3d2ec[50]);
    line->FUN_00635b90(1);
    window->FUN_005e4480(window->FUN_0062a140(0x2120), 0);
    window->FUN_0065f2c0();
}

// The line's window: made, the keys that choose whom it goes to in a game with
// others (up, down), and the line typed: sent, or a command of the console's
extern "C" int __stdcall FUN_006561a0(Class_0073b1bc *window, unsigned message, int id, int param)
{
    if (!(DAT_00a3d198 & 1)) {
        DAT_00a3d198 |= 1;
        DAT_00a3d194.init();
        FUN_0071e4c5(FUN_00656880);
    }
    LSType_00715ff0 text;
    text.init();
    int before = DAT_00a3d1b4;
    RECT rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = 0;
    rect.bottom = 0;
    switch (message) {
    case 1:
        rect = window->FUN_006676d0();
        if (DAT_00745420 == 2) {
            DAT_00a3d1b4--;
            choose_told(1);
            if (!DAT_00a3d190) {
                text.release();
                return 0;
            }
            show_told(window, rect);
        }
        show_typed(window, rect);
        break;
    case 0x106:
        if ((BYTE)param == 0x1b) {
            window->FUN_006278e0(-1);
            text.release();
            return 0;
        }
        if (DAT_00745420 == 2) {
            if ((BYTE)param == 0x26)
                choose_told(1);
            else if ((BYTE)param == 0x28)
                choose_told(0);
            if (!DAT_00a3d190) {
                window->FUN_006278e0(-1);
            } else if (before != DAT_00a3d1b4) {
                ((Class_0073badc *)window->FUN_0062a140(0x56b))->FUN_0062b190();
                ((Class_0073badc *)window->FUN_0062a140(0x2120))->FUN_0062b190();
                show_told(window, rect);
                show_typed(window, rect);
            }
        }
        break;
    case 0x501:
        if (id == 0x2120 && param == 1) {
            window->FUN_0062aec0(0x2120, (Type_006fe590 *)&text);
            window->FUN_006278e0(-1);
            if (DAT_00a3d21c == 2) {
                LSType_00715ff0 joined;
                LSType_00715ff0 typed;
                const LSType_00715ff0 *line = LS_00716de0(&joined, DAT_00a3d194, text);
                FUN_00698450(FUN_006985e0(&typed, text.field_0->field_c, 1)->field_0->field_c,
                             line->field_0->field_c, DAT_00a3d190);
                typed.destroy();
                joined.release();
            } else {
                Type_006fe590 bytes;
                text.LS_00717cd0(&bytes);
                Type_006fe590 line;
                line.copy(&bytes);
                DAT_00759fe0.FUN_006f1f00(line.field_0->field_c);
                line.release();
                bytes.release();
            }
        }
        break;
    }
    int result = FUN_00629760(window, message, id, param);
    text.release();
    return result;
}
