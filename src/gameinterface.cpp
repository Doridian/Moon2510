// The game's screen made and laid out: the bar, the map, the two panels, the
// lines between the views and the views themselves (src/views.h). The
// console's GameInterface.* commands come here. 0x64e820 to 0x654860.
//
// g_panels_shown's low bits say how it's laid out: 0 and 1 the side the map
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
#include "port.h"
#include "gamestate.h"

extern "C" int g_game_state;            // the game's state: 0 to 2 a game's, 3 the editor's
extern "C" Type_00752078 g_panels_shown;
extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int DAT_009dcd60;            // 1 below state 4
extern "C" int g_screen_width;          // the screen's size
extern "C" int g_screen_height;
extern "C" int DAT_00a3d21c;            // how the views share it: 4 for the main menu, 5 for none
extern "C" float g_screen_scale;        // the interface's scale, across
extern "C" float DAT_00a3d2dc;          // and down
extern "C" RECT DAT_00a3d240;           // the compass' place: the current view's right top corner
                                        // (0x66c290)
extern "C" int DAT_00a3d1e4;            // what the main menu's question was closed with, -1 for
extern "C" int DAT_00a3d1e8;            // nothing; and the game's
extern "C" int LSDAT_0077104c;          // interface.WideVertPanel: a fifth column in the panel

extern "C" Dialog *DAT_00a3d208;            // the main menu's page, held, or 0
extern "C" Dialog *DAT_00a3d20c;            // a window of its own, held, or 0
extern "C" Dialog *DAT_00a3d210;            // the line between the second and the third view
extern "C" Dialog *DAT_00a3d214;            // and the one between those and the first
extern "C" Dialog *DAT_00a3d224;            // the messages'
extern "C" Dialog *DAT_00a3d228;            // the dialog on the main menu's page, held, or 0
extern "C" Dialog *DAT_00a3d250;            // the map's
extern "C" Dialog *g_top_bar;               // the bar
extern "C" ProductionPanel *g_production_panel;  // the panel of what the buildings do
extern "C" Dialog *g_selection_panel;       // the panel of what's selected
extern "C" Texture *DAT_00a3d1bc;           // the compass' texture
extern "C" HANDLE DAT_00a3d1c0;
extern "C" WideText DAT_00a3d1e0;         // the last message
static Dialog *const DAT_0073c734 = 0;          // the null one

// A rectangle returned
struct Place : public RECT {
    __forceinline const RECT *at() const { return this; }
};

extern "C" int __stdcall FUN_00654da0(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall FUN_004f28d0(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall console_line_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" void __stdcall FUN_00668b20(Dialog *window, Dialog *above);
extern "C" void __stdcall put_below(Window *window, Window *other);
extern "C" int __stdcall FUN_005fbd40(int view, int shown);     // told a view's shown or not
extern "C" int __stdcall FUN_005fba90(int view);                // the current one
extern "C" void __stdcall FUN_005fb960(int view, int *place, int camera);   // its place told
extern "C" void __stdcall FUN_005fb9b0(int camera, int level, int x, int y, int layer, int at_once);
extern "C" void __stdcall FUN_0066c290(int first, int level);
extern "C" int __stdcall FUN_0056ace0(Level *level);            // the map is of this level
extern "C" int FUN_00569c90();                                  // drawn anew
extern "C" int __stdcall FUN_005729d0();                        // the levels there are, a bit each
extern "C" void FUN_006545c0();
extern "C" int __stdcall FUN_005f9bc0(Stream *stream);          // the cameras' records read
extern "C" int __stdcall FUN_005f9a30(Stream *stream);          // and written
extern "C" Place __stdcall FUN_00652310(int *above);
extern "C" int __stdcall FUN_00653370(int across, int first);
extern "C" int __stdcall FUN_006534d0(int first);
extern "C" int FUN_00653c40();
extern "C" void __stdcall FUN_00653ea0(int view);
extern "C" int FUN_006517c0();
extern "C" Dialog *DAT_00a3d2c4;            // the window that has the keys, or 0
extern "C" ByteText LSDAT_00a5e3fc;         // the scheme's name
extern "C" int LSDAT_007710a8;          // 1 until the first screen
extern "C" float LSDAT_00771760;        // the screen's width by LSDAT_0075a160, a 80th
extern "C" const float LSDAT_0075a160;
extern "C" Position DAT_00a3d1c8;       // where the right button was pressed; -2: it isn't
extern "C" Position LSDAT_00a5e3ac;         // the middle one
extern "C" Position DAT_00a3d1d8;       // and the left one
extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel, and its wheel
extern "C" int DAT_00a3d534;
extern "C" int DAT_00a3d538;
extern "C" void LS_0046b480();
extern "C" int __stdcall FUN_00667dc0(const char *file);    // the looks read
extern "C" int __stdcall load_cursors(const char *file);    // the cursors' file
extern "C" Texture *__stdcall FUN_005ece90(const char *name);
extern "C" void FUN_0066c120();
extern "C" int __stdcall FUN_0064f300(int page);
extern "C" int FUN_00650240();          // the bar made
extern "C" int FUN_00651a10();
extern "C" int FUN_006515f0();
extern "C" int FUN_00651900();
extern "C" int FUN_00652020();
extern "C" void FUN_006536a0();
extern "C" void __stdcall FUN_006681b0(Dialog *window, int a);          // the window with the keys
extern "C" BYTE g_mouse_buttons;        // bits: the mouse's buttons down
extern "C" int DAT_00a3d1c4;            // the cursor: 0x24 for the views'
extern "C" int DAT_00a3d1b8;            // the ticks until the menu's music starts, or 0
extern "C" int DAT_00752080;            // the ticks a message stays
extern "C" float DAT_00752088;          // how fast the mouse at an edge moves a view
extern "C" float LSDAT_00771060;        // how fast the commands' keys do
extern "C" int LSDAT_00771064;          // interface.WheelZoomFactor
extern "C" int DAT_009dcd8c;            // the tile the mouse is over, or -1
extern "C" int DAT_009dcd90;
extern "C" int DAT_009dcd94;
extern "C" Position DAT_00a3d188;       // a static position, its bit and its destructor
extern "C" BYTE DAT_00a3d18e;
extern "C" void __cdecl FUN_006589b0();
extern "C" int __cdecl FUN_0071e4c5(void (__cdecl *function)());   // the C runtime's atexit
extern "C" int DAT_00a3d2a8;            // whether the window with the keys has the mouse too
extern "C" BYTE DAT_00a3d2a5;           // the key pressed or released, by its place on the keyboard
extern "C" Window *__stdcall FUN_00668100(int x, int y);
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
extern "C" int is_paused();
extern "C" void __stdcall FUN_0056c120(int a);
extern "C" void FUN_005ff7e0();         // a picture of the screen saved
extern "C" int __stdcall FUN_006687c0(int key, BYTE keys);
extern "C" int __stdcall FUN_006688a0(int key, BYTE keys);
extern "C" int __stdcall FUN_00668340(int x, int y, BYTE keys);
extern "C" int __stdcall FUN_00668400(int x, int y, BYTE keys);
extern "C" int __stdcall FUN_006684c0(int x, int y, BYTE keys);
extern "C" int __stdcall FUN_00668580(int x, int y, BYTE keys);
extern "C" int __stdcall FUN_00668640(int x, int y, BYTE keys);
extern "C" int __stdcall FUN_00668700(int x, int y, BYTE keys);
extern "C" int __stdcall LS_0067ba20(int x, int y, BYTE keys);
extern "C" int __stdcall LS_0067bad0(int x, int y, BYTE keys);
extern "C" int __stdcall LS_0067bce0(int x, int y, BYTE keys);
extern "C" int __stdcall LS_0067bd90(int x, int y, BYTE keys);
extern "C" int __stdcall LS_0067be40(int x, int y, BYTE keys);
extern "C" int __stdcall LS_0067bef0(int x, int y, BYTE keys);
extern "C" int __stdcall LS_0067b6a0(int x, int y, int turned, BYTE keys);
extern "C" WORD g_told_players;         // the players a line for the others goes to, a bit each
extern "C" WideText g_told_name;            // whom they are, before the line: a static, its bit
extern "C" BYTE DAT_00a3d198;           // and its destructor
extern "C" void __cdecl free_told();
extern "C" const DWORD LSDAT_00771068[16];  // the colours the players are named in
// A line sent to these players, and the text of one that can be
extern "C" int __stdcall FUN_00698450(const WCHAR *line, const WCHAR *to, WORD players);
extern "C" WideText *__stdcall FUN_006985e0(WideText *out, const WCHAR *text, int a);
extern "C" int DAT_00767a40;
extern "C" int g_told_index;
extern "C" ByteText DAT_00789db0;       // the name of the player's race's scheme
extern "C" HINSTANCE g_instance;        // the texts' module
extern "C" int __stdcall FUN_0064edb0(int width, int height, const char *scheme, int keep);
extern "C" int g_frame_count;           // the tick
extern "C" int LSDAT_007710ac;          // the one the panels last slid in
extern "C" int DAT_00746584;            // whether the controls have tips
extern "C" Level *g_map_level;              // the map's level
extern "C" int FUN_00667cc0();
extern "C" int FUN_00667d00();

// What the program holds the interface by (4 bytes; vtable 0x75a15c, one slot)
class LSClass_0075a15c {
public:
    virtual LSClass_0075a15c *deleting_destructor(unsigned flags);  // the deleting destructor

    LSClass_0075a15c *construct();      // the constructor
    void destruct();                    // the destructor

    static const Vftable vftable;
};

// A camera of a view's, or the current one below 0
static __forceinline Camera *camera_of(View *view, int index)
{
    if (index < 0)
        index = view->camera_index;
    return view->cameras[index];
}

// A view's level
static __forceinline Level *view_level(View *view)
{
    return g_levels[g_camera_records.elements[camera_of(view, -1)->record_index].field_88];
}

static __forceinline int upright()      // whether the panel is at the top or the bottom
{
    return (g_panels_shown.bits & 3) == 0 || (g_panels_shown.bits & 3) == 1;
}

static __forceinline int map_size()
{
    return g_screen_scale >= 2.0f ? 256 : 128;
}



template <class T>
static __forceinline void take_window(T *&slot, T *window)
{
    if (slot && --slot->references == 0)
        slot->deleting_destructor(1);
    slot = window;
}

static __forceinline Dialog *new_window(unsigned style, const RECT *rect,
                                        Look *look)
{
    Dialog *made = (Dialog *)allocate_cleared(sizeof *made);
    return made ? made->FUN_00626e10(style, rect, look) : 0;
}

// One of the bars between the views: slid in as the panels shown say
static __forceinline Dialog *new_bar(const RECT *rect, Look *look)
{
    Dialog *made = (Dialog *)allocate_cleared(sizeof *made);
    return made ? made->FUN_00626e10((g_panels_shown.bits & 0x80) << 21 | 0x400001, rect, look) : 0;
}

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

static __forceinline Class_0073bcb0 *new_line()
{
    Class_0073bcb0 *line = (Class_0073bcb0 *)allocate_cleared(sizeof *line);
    return line ? line->construct() : 0;
}

// A piece of a look's first state
static __forceinline const RECT &let_go_piece(Look *look, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find(0, found);
    const RECT &piece = found.held->field_10[index];
    found.let_go();
    return piece;
}

// The font of a look's first state, its number read inline, or 0
static __forceinline GameFont *first_font(Look *look)
{
    HeldReference found;
    found.held = 0;
    look->states.FUN_004961e0(0, &found.held);
    int font = found.held->values.first();
    if (font < 0) {
        found.FUN_006cde90();
        return 0;
    }
    GameFont *made = DAT_00a3d304[font];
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
    rect.right = g_screen_width;
    rect.bottom = g_screen_height;
    if (g_panels_shown.bits & 8)
        rect.bottom = g_top_bar->screen_place.top;
    else
        rect.top = g_top_bar->screen_place.bottom;
    int across = map_size() - g_looks[35]->width;
    int down = map_size() - g_looks[35]->height;
    int panel = FUN_00653370(!upright(), 1);
    if (upright() && down < panel)
        down = panel;
    if (!upright() && across < panel)
        across = panel;
    int size = across < down ? down : across;
    switch (g_panels_shown.bits & 3) {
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
        if (g_panels_shown.bits & 4) {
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
        if (g_panels_shown.bits & 4) {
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
    rect.right = g_screen_width;
    rect.bottom = g_screen_height;
    int size = FUN_00653370(!upright(), 1);
    if (g_panels_shown.bits & 8)
        rect.bottom = g_top_bar->screen_place.top;
    else
        rect.top = g_top_bar->screen_place.bottom;
    switch (g_panels_shown.bits & 3) {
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
            if (g_panels_shown.bits & 4)
                rect.right -= width(DAT_00a3d250->screen_place);
            else
                rect.left += width(DAT_00a3d250->screen_place);
        }
        *to = rect.top;
        if (!shown)
            OffsetRect(&rect, 0, *from - rect.top);
    } else {
        *upright_slide = 0;
        if (by_map) {
            if (g_panels_shown.bits & 4)
                rect.bottom -= height(DAT_00a3d250->screen_place);
            else
                rect.top += height(DAT_00a3d250->screen_place);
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
    rect.right = g_screen_width;
    rect.bottom = g_screen_height;
    int size = FUN_00653370(upright(), 0);
    if (g_panels_shown.bits & 8)
        rect.bottom = g_top_bar->screen_place.top;
    else
        rect.top = g_top_bar->screen_place.bottom;
    if (upright()) {
        *upright_slide = 0;
        if (g_panels_shown.bits & 4) {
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
            if ((g_panels_shown.bits & 3) == 0)
                rect.top += height(g_selection_panel->screen_place);
            else
                rect.bottom -= height(g_selection_panel->screen_place);
        }
    } else {
        *upright_slide = 1;
        if (g_panels_shown.bits & 4) {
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
            if ((g_panels_shown.bits & 3) == 2)
                rect.left += width(g_selection_panel->screen_place);
            else
                rect.right -= width(g_selection_panel->screen_place);
        }
    }
    return rect;
}

// How wide a panel is, or how tall without upright: what 80 units leave
// when its frames and its tabs are taken off
extern "C" int __stdcall FUN_00653370(int across, int first)
{
    Look **looks = g_looks;
    Look *window = looks[35];
    if (across) {
        Look *button = looks[21];
        int room = (int)(g_screen_scale * 80.0f) - button->width - looks[8]->width
                   - window->width;
        int least = FUN_006534d0(first);
        return room < least ? least : room;
    }
    Look *tabs = looks[8];
    int frame = window->height;
    int tab = tabs->height;
    const int *parts = tabs->held_values(0, 2);
    Look *page = g_looks[*parts];
    int inside = page->height;
    const RECT &piece = let_go_piece(page, 2);
    Look *button = g_looks[21];
    return (int)(DAT_00a3d2dc * 80.0f) - button->height - piece.bottom + piece.top - tab - frame
           + inside;
}

// What the panel's columns of texts take: four, or five
extern "C" int __stdcall FUN_006534d0(int first)
{
    const int *parts = g_looks[8]->held_values(0, 2);
    Look *look = g_looks[*parts];
    SIZE size = LS_00678500("W", 0, look->found_font_first(0), -1, 0);
    const RECT &left = look->freed_piece(0, 3);
    const RECT &right = look->freed_piece(0, 4);
    int columns = 4;
    if (LSDAT_0077104c && first)
        columns = 5;
    return columns * (size.cx + right.right - right.left + left.right - left.left)
           - g_looks[21]->width - g_looks[8]->width - look->width;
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
    room.right = g_screen_width;
    room.bottom = g_screen_height;
    int up = upright();
    if (g_panels_shown.bits & 8)
        room.bottom -= height(g_top_bar->screen_place);
    else
        room.top += height(g_top_bar->screen_place);
    switch (g_panels_shown.bits & 3) {
    case 0:
        room.top = g_selection_panel->screen_place.bottom;
        break;
    case 1:
        room.bottom = g_selection_panel->screen_place.top;
        break;
    case 2:
        room.left = g_selection_panel->screen_place.right;
        break;
    case 3:
        room.right = g_selection_panel->screen_place.left;
        break;
    }
    RECT first;                         // the first line, and the other
    RECT second;
    if (up) {
        int middle = (room.bottom + room.top) / 2;
        first.top = middle - height(DAT_00a3d214->screen_place) / 2;
        second.top = middle - height(DAT_00a3d210->screen_place) / 2;
        second.bottom = height(DAT_00a3d210->screen_place) + second.top;
        first.bottom = first.top - room.top + second.top;
        if (g_panels_shown.bits & 4) {
            room.left = g_production_panel->screen_place.right;
            first.left = (room.right - room.left) / 3 - width(DAT_00a3d214->screen_place) / 2 + room.left;
            second.left = first.left - width(DAT_00a3d210->screen_place);
            second.right = second.left - room.left + first.left;
        } else {
            second.right = g_production_panel->screen_place.left;
            first.left = (second.right - room.left) * 2 / 3 - width(DAT_00a3d214->screen_place) / 2
                         + room.left;
            second.left = width(DAT_00a3d214->screen_place) + first.left;
        }
        first.right = width(DAT_00a3d214->screen_place) + first.left;
    } else {
        int middle = (room.left + room.right) / 2;
        first.left = middle - width(DAT_00a3d214->screen_place) / 2;
        second.left = middle - width(DAT_00a3d210->screen_place) / 2;
        second.right = width(DAT_00a3d210->screen_place) + second.left;
        first.right = second.left - room.left + first.left;
        if (g_panels_shown.bits & 4) {
            room.top = g_production_panel->screen_place.bottom;
            first.top = (room.bottom - room.top) / 3 - height(DAT_00a3d214->screen_place) / 2 + room.top;
            second.top = first.top - height(DAT_00a3d210->screen_place);
            second.bottom = first.top - room.top + second.top;
        } else {
            second.bottom = g_production_panel->screen_place.top;
            first.top = (second.bottom - room.top) * 2 / 3 - height(DAT_00a3d214->screen_place) / 2
                        + room.top;
            second.top = height(DAT_00a3d214->screen_place) + first.top;
        }
        first.bottom = height(DAT_00a3d214->screen_place) + first.top;
    }
    DAT_00a3d214->FUN_00629d30(first.left, first.top, -1);
    DAT_00a3d210->FUN_00629d30(second.left, second.top, -1);

    // The second line's button in its middle
    Window *button = DAT_00a3d210->control(0x2108);
    RECT place = button->rect();
    button = DAT_00a3d210->control(0x2108);
    button->move_by(
        (second.right - place.right - second.left + place.left) / 2 - button->screen_place.left
            + second.left,
        (second.bottom - second.top - place.bottom + place.top) / 2 - button->screen_place.top
            + second.top);

    // The first's two on either side of the second
    button = DAT_00a3d214->control(0x2109);
    place = button->rect();
    int x, y;
    if (up) {
        button = DAT_00a3d214->control(0x2109);
        x = (first.right - place.right - first.left + place.left) / 2;
        button->move_by(x - button->screen_place.left + first.left,
                        second.top - (first.bottom - first.top - place.top + place.bottom) / 2
                                 - button->screen_place.top);
        button = DAT_00a3d214->control(0x210a);
        y = (first.bottom - first.top - place.bottom + place.top) / 2 - button->screen_place.top
            + second.bottom;
        x = x - button->screen_place.left + first.left;
    } else {
        button = DAT_00a3d214->control(0x2109);
        y = (first.bottom - first.top - place.bottom + place.top) / 2;
        x = (first.right - place.right - first.left + place.left) / 2;
        button->move_by(second.left - button->screen_place.left - x,
                        first.top - button->screen_place.top + y);
        button = DAT_00a3d214->control(0x210a);
        y = first.top - button->screen_place.top + y;
        x = x - button->screen_place.left + second.left;
    }
    button->move_by(x, y);
    DAT_00a3d214->update();
    DAT_00a3d210->update();
}

// The oldest message gone, and the others moved up
extern "C" void FUN_00653ba0()
{
    if (!DAT_00a3d1f0.count)
        return;
    if (DAT_00a3d1f0.elements[0])
        DAT_00a3d1f0.elements[0]->close();
    DAT_00a3d1f0.remove_at_freed(0);
    for (int i = 0; i < DAT_00a3d1f0.count; i++) {
        Class_0073bcb0 *line = DAT_00a3d1f0.elements[i];
        if (line)
            line->move_by(0, line->screen_place.top - line->screen_place.bottom);
    }
}

static __forceinline void place_view(View *view, const RECT &rect)
{
    *(RECT *)&view->field_8 = rect;
    FUN_005fb960(view->field_4, &view->field_8, -1);
}

// The views' places: the first alone, or with the two others by it
extern "C" int FUN_00653c40()
{
    if (!g_top_bar || !g_selection_panel || !g_production_panel || !DAT_00a3d214 || !DAT_00a3d210)
        return 0;
    RECT first;
    first.left = 0;
    first.top = 0;
    first.right = g_screen_width;
    first.bottom = g_screen_height;
    if (g_panels_shown.bits & 8)
        first.bottom = g_top_bar->screen_place.top;
    else
        first.top = g_top_bar->screen_place.bottom;
    switch (g_panels_shown.bits & 3) {
    case 0:
        if (first.top < g_selection_panel->screen_place.bottom)
            first.top = g_selection_panel->screen_place.bottom;
        break;
    case 1:
        if (first.bottom > g_selection_panel->screen_place.top)
            first.bottom = g_selection_panel->screen_place.top;
        break;
    case 2:
        if (first.left < g_selection_panel->screen_place.right)
            first.left = g_selection_panel->screen_place.right;
        break;
    case 3:
        if (first.right > g_selection_panel->screen_place.left)
            first.right = g_selection_panel->screen_place.left;
        break;
    }
    if (upright()) {
        if (g_panels_shown.bits & 4)
            first.left = g_production_panel->screen_place.right;
        else
            first.right = g_production_panel->screen_place.left;
    } else {
        if (g_panels_shown.bits & 4)
            first.top = g_production_panel->screen_place.bottom;
        else
            first.bottom = g_production_panel->screen_place.top;
    }
    RECT second = first;
    RECT third = first;
    if (g_panels_shown.bits & 0x80) {
        if (upright()) {
            if (g_panels_shown.bits & 4) {
                third.right = second.right = DAT_00a3d214->screen_place.left;
                first.left = DAT_00a3d214->screen_place.right;
            } else {
                third.left = second.left = DAT_00a3d214->screen_place.right;
                first.right = DAT_00a3d214->screen_place.left;
            }
            second.bottom = DAT_00a3d210->screen_place.top;
            third.top = DAT_00a3d210->screen_place.bottom;
        } else {
            if (g_panels_shown.bits & 4) {
                third.bottom = second.bottom = DAT_00a3d214->screen_place.top;
                first.top = DAT_00a3d214->screen_place.bottom;
            } else {
                third.top = second.top = DAT_00a3d214->screen_place.bottom;
                first.bottom = DAT_00a3d214->screen_place.top;
            }
            second.right = DAT_00a3d210->screen_place.left;
            third.left = DAT_00a3d210->screen_place.right;
        }
    }
    place_view(g_views[0], first);
    place_view(g_views[1], second);
    place_view(g_views[2], third);
    FUN_00653ea0(g_view_index);
    return 1;
}

// The square in a view's corner, a sixth of its size, moved off the map
extern "C" void __stdcall FUN_00653ea0(int index)
{
    if (index < 0 || index >= 3)
        return;
    View *view = g_views[index];
    int size = (int)sqrt((double)((view->field_14 - view->field_c)
                                  * (view->field_10 - view->field_8))) / 6;
    DAT_00a3d240.top = view->field_c;
    DAT_00a3d240.left = view->field_10 - size;
    DAT_00a3d240.right = DAT_00a3d240.left + size;
    DAT_00a3d240.bottom = size + DAT_00a3d240.top;
    if (g_panels_shown.bits & 0x40) {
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
            if (g_game_state < GAME_NONE) {
                switch (g_panels_shown.bits & 3) {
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
    View *shown = view_by_index(index);
    FUN_0066c290(index == 0,
                 g_camera_records.elements[shown->cameras[shown->camera_index]->record_index].field_88);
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
    Dialog *window = (Dialog *)allocate_cleared(sizeof *window);
    if (window) {
        Look *look = g_looks[35];
        window = window->FUN_00626e10(
            (g_panels_shown.bits & 0x40) << 22 | 0x400001,
            FUN_00652e20(g_panels_shown.bits & 0x40, &upright_slide, &to, &from).at(), look);
    } else
        window = 0;
    take_called(DAT_00a3d250, window);
    DAT_00a3d250->FUN_00629e30(upright_slide, to, from);
    DAT_00a3d250->set_procedure(FUN_00654da0, 0, 0, 0);
    const RECT &inside = DAT_00a3d250->inner_place();
    rect.left = inside.left + (inside.right - map_size() - inside.left) / 2;
    rect.right = map_size() + rect.left;
    rect.top = inside.top + (inside.bottom - map_size() - inside.top) / 2;
    rect.bottom = map_size() + rect.top;
    MapScroller *map = (MapScroller *)allocate_cleared(sizeof *map);
    if (map) {
        map->construct();
        map->field_78 = 0;
        set_vftable(map, &MapScroller::vftable);
    }
    map->FUN_0065a9a0(&rect, DAT_00a3d250);
    FUN_00668b20(DAT_00a3d250, DAT_00a3d210);
    return 1;
}

// The panel of what's selected, with its tabs
extern "C" int FUN_006517c0()
{
    if (g_selection_panel)
        g_selection_panel->close(-1);
    int upright_slide, to, from;
    Class_007342f8 *panel = (Class_007342f8 *)allocate_cleared(sizeof *panel);
    if (panel) {
        Look *look = g_looks[35];
        panel = panel->construct(
            (g_panels_shown.bits & 0x10) << 24 | 0x400001,
            FUN_00653000(g_panels_shown.bits & 0x10, g_panels_shown.bits & 0x10000, &upright_slide, &to,
                          &from).at(),
            look);
    } else
        panel = 0;
    take_window(g_selection_panel, (Dialog *)panel);
    g_selection_panel->FUN_00629e30(upright_slide, to, from);
    g_selection_panel->set_procedure(FUN_00654da0, 0, 0, 0);
    TabControl *tabs = (TabControl *)allocate_cleared(sizeof *tabs);
    tabs = tabs ? tabs->construct() : 0;
    tabs->FUN_00639560(0x90000000, TEMPORARY(g_selection_panel->inner_place()), g_selection_panel, 0x210d, 0);
    put_below(g_selection_panel, g_top_bar);
    return FUN_00654da0(g_selection_panel, 0x110, 0, 1);
}

// The panel of what the buildings do
extern "C" int FUN_00651900()
{
    if (g_production_panel)
        g_production_panel->close(-1);
    ProductionPanel *panel = (ProductionPanel *)allocate_cleared(sizeof *panel);
    take_window(g_production_panel, panel ? panel->construct() : 0);
    int upright_slide, to, from;
    Look *look = g_looks[35];
    g_production_panel->FUN_00626f20((g_panels_shown.bits & 0x20) << 23 | 0x400001,
                                     FUN_006531b0(g_panels_shown.bits & 0x20, g_panels_shown.bits & 0x20000,
                                             &upright_slide, &to, &from).at(),
                                     look);
    g_production_panel->FUN_00629e30(upright_slide, to, from);
    g_production_panel->set_procedure(FUN_004f28d0, 0, 0, 0);
    FUN_00668b20(g_production_panel, DAT_00a3d210);
    return FUN_00654da0(g_production_panel, 0x110, 0, 2);
}

// The lines between the views, with the buttons that swap two of them
extern "C" int FUN_00651a10()
{
    RECT between;
    between.left = 0;
    between.top = 0;
    between.right = g_screen_width;
    between.bottom = g_screen_height;
    RECT line;
    RECT other;
    line.left = other.left = 0;
    line.top = other.top = 0;
    Look *look, *other_look, *swap, *across;
    Look *grip = g_looks[34];
    if (upright()) {
        look = g_looks[33];
        other_look = g_looks[32];
        swap = g_looks[30];
        across = g_looks[31];
        line.right = look->width;
        line.bottom = g_screen_height;
        other.right = g_screen_width / 3;
        other.bottom = other_look->height;
    } else {
        look = g_looks[32];
        other_look = g_looks[33];
        swap = g_looks[31];
        across = g_looks[30];
        line.right = g_screen_width;
        line.bottom = look->height;
        other.right = other_look->width;
        other.bottom = g_screen_height / 3;
    }
    take_window(DAT_00a3d214, new_bar(&line, look));
    DAT_00a3d214->set_procedure(FUN_00654da0, 0, 0, 0);
    take_window(DAT_00a3d210, new_bar(&other, other_look));
    DAT_00a3d210->set_procedure(FUN_00654da0, 0, 0, 0);
    line.left += (line.right - line.left - grip->width) / 2;
    line.right = grip->width + line.left;
    line.top += (line.bottom - line.top - grip->height) / 2;
    line.bottom = grip->height + line.top;
    Class_0073bcb0 *image = new_line();
    image->LS_00638770(g_empty_text, 0x90000001, &line, DAT_00a3d214, -1, grip);
    line.right = swap->width + line.left;
    line.bottom = swap->height + line.top;
    new_button()->make_button(g_empty_text, 0x90000000, &line, DAT_00a3d214, 0x2109, swap);
    new_button()->make_button(g_empty_text, 0x90000000, &line, DAT_00a3d214, 0x210a, swap);
    other.right = across->width + other.left;
    other.bottom = across->height + other.top;
    new_button()->make_button(g_empty_text, 0x90000000, &between, DAT_00a3d210, 0x2108, across);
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
        wide = g_selection_panel->screen_place.left - g_selection_panel->screen_place.right + g_screen_width;
        if (g_panels_shown.bits & 8) {
            *above = 1;
            if (g_panels_shown.bits & 4 && g_panels_shown.bits & 0x20)
                top = height(g_production_panel->screen_place);
            else
                top = 0;
        } else {
            *above = 0;
            if (!(g_panels_shown.bits & 4) && g_panels_shown.bits & 0x20)
                top = g_production_panel->screen_place.top - g_looks[50]->called_font_first(0)->line()
                      - g_production_panel->screen_place.bottom + g_screen_height;
            else
                top = g_screen_height - g_looks[50]->called_font_first(0)->line();
        }
        left = 0;
        if ((g_panels_shown.bits & 3) == 2) {
            if (g_panels_shown.bits & 0x40
                && !(g_panels_shown.bits & 8) != !(g_panels_shown.bits & 4))
                left = width(DAT_00a3d250->screen_place);
            if (g_panels_shown.bits & 0x10 && width(g_selection_panel->screen_place) > left)
                left = width(g_selection_panel->screen_place);
        }
    } else {
        wide = g_production_panel->screen_place.left - g_production_panel->screen_place.right + g_screen_width;
        if ((g_panels_shown.bits & 3) == 0) {
            *above = 0;
            if (g_panels_shown.bits & 8)
                top = g_top_bar->screen_place.top - first_font(g_looks[50])->line()
                      - g_top_bar->screen_place.bottom + g_screen_height;
            else
                top = g_screen_height - first_font(g_looks[50])->line();
        } else {
            *above = 1;
            if (g_panels_shown.bits & 8)
                top = 0;
            else
                top = height(g_top_bar->screen_place);
        }
        left = 0;
        if (g_panels_shown.bits & 4 && g_panels_shown.bits & 0x20)
            left = width(g_production_panel->screen_place);
    }
    int tall = g_looks[50]->found_font_freed(0)->line();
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
    WideText none;
    none.init();
    DAT_00a3d1e0.ref(&none);
    none.release();
    Dialog *panel;
    if ((g_panels_shown.bits & 3) == 2 || (g_panels_shown.bits & 3) == 3)
        panel = g_selection_panel;
    else
        panel = g_production_panel;
    int wide = panel->screen_place.left - panel->screen_place.right + g_screen_width;
    int above;
    Dialog *window = (Dialog *)allocate_cleared(sizeof *window);
    if (window) {
        Look *look = g_looks[2];
        window = window->FUN_00626e10(0x10400001, FUN_00652310(&above).at(), look);
    }
    take_called(DAT_00a3d224, window);
    rect = DAT_00a3d224->screen_place;
    rect.bottom = g_looks[50]->found_font_first(0)->line() + rect.top;
    rect.right = wide / 5 + rect.left;
    Class_0073bcb0 *line = new_line();
    line->LS_00638770(g_empty_text, 0x90800000, &rect, DAT_00a3d224, 0x2110, g_looks[50]);
    line->control_flags |= 0x400000;
    rect.left = rect.right;
    rect.right += wide / 5;
    line = new_line();
    line->LS_00638770(g_empty_text, 0x90800000, &rect, DAT_00a3d224, 0x2111, g_looks[50]);
    line->control_flags |= 0x400000;
    rect.left = rect.right;
    rect.right += wide * 3 / 5;
    line = new_line();
    line->LS_00638770(g_empty_text, 0x90800000, &rect, DAT_00a3d224, 0x2112, g_looks[50]);
    line->control_flags |= 0x400000;
    DAT_00a3d224->set_procedure(FUN_00654da0, 0, 1, 0);
    if (g_interface)
        g_interface->FUN_00490d60();
    return 1;
}

// A button of the bar pressed or not, as what it shows is there or not
static __forceinline void press(int id, int pressed)
{
    if ((((Button *)g_top_bar->control(id))->is_checked() != 0) != (pressed != 0))
        ((Button *)g_top_bar->control(id))->set_checked(pressed);
}

// The map shown or not. The panels slide one after the other: what's in the
// way goes first (0x654860 goes on)
extern "C" void __stdcall FUN_00652810(int shown)
{
    if (g_panels_shown.bits & 0x40 && shown)
        return;
    if (!(g_panels_shown.bits & 0x40) && !shown)
        return;
    if (DAT_00a3d250->style & 0x20 && !(g_selection_panel->dialog_flags & 0xff000000)
        && (!(g_selection_panel->style & 0x10000000) || !(g_production_panel->dialog_flags & 0xff000000))) {
        if (g_selection_panel->style & 0x10000000) {
            if (g_production_panel->style & 0x10000000)
                g_production_panel->set_shown(0);
            else
                g_selection_panel->set_shown(0);
        } else
            DAT_00a3d250->set_shown(shown ? 5 : 0);
    }
    if (shown)
        g_panels_shown.bits |= 0x40;
    else
        g_panels_shown.bits &= ~0x40;
    press(0x2100, shown);
}

// The first panel made again beside the map, or without it, if that has
// changed since
static __forceinline void place_panel(int by_map)
{
    if ((by_map && !(g_panels_shown.bits & 0x10000)) || (!by_map && g_panels_shown.bits & 0x10000)) {
        DWORD bits;
        if (by_map)
            bits = g_panels_shown.bits | 0x10000;
        else
            bits = g_panels_shown.bits & ~0x10000;
        g_panels_shown.bits = bits & ~0x10;
        FUN_006517c0();
        g_panels_shown.bits = bits;
    }
}

// The panel, the same way
extern "C" void __stdcall FUN_00652910(int shown)
{
    if (g_panels_shown.bits & 0x10 && shown)
        return;
    if (!(g_panels_shown.bits & 0x10) && !shown)
        return;
    if (g_selection_panel->style & 0x20 && !(DAT_00a3d250->dialog_flags & 0xff000000)
        && !(g_production_panel->dialog_flags & 0xff000000)) {
        if (g_production_panel->style & 0x10000000)
            g_production_panel->set_shown(0);
        else {
            if (!(g_selection_panel->dialog_flags & 0xff000000) && !(g_selection_panel->style & 0x10000000))
                place_panel(DAT_00a3d250->style & 0x10000000);
            g_selection_panel->set_shown(shown ? 5 : 0);
        }
    }
    if (shown)
        g_panels_shown.bits |= 0x10;
    else
        g_panels_shown.bits &= ~0x10;
    press(0x2101, shown);
    if (g_game_state == GAME_EDITOR)
        ((MapEditor *)g_interface)->FUN_006c5970(shown);
}

static __forceinline void set_shown(View *view)
{
    int shown = g_panels_shown.bits & 0x80 && !(g_panels_shown.bits & 0xc0000000) ? 1 : 0;
    view->field_18 = shown;
    FUN_005fbd40(view->field_4, shown);
}

// The second and the third view shown or not
extern "C" void __stdcall FUN_00652b50(int shown)
{
    g_panels_shown.bits ^= ((shown ? 0x80 : 0) ^ g_panels_shown.bits) & 0x80;
    int show = shown ? 5 : 0;
    DAT_00a3d214->set_shown(show);
    DAT_00a3d210->set_shown(show);
    FUN_00653c40();
    set_shown(g_views[1]);
    set_shown(g_views[2]);
    if (!shown)
        FUN_005fba90(g_views[0]->field_4);
    FUN_00653ea0(g_view_index);
    press(0x2102, shown);
    Level *level = current_view_level();
    if (current_view())
        bring_view_to(level, current_view(), 1);
}

static __forceinline void assign_camera(Camera *&slot, Camera *camera)
{
    Camera *old = slot;
    slot = camera;
    if (camera)
        ++camera->references;
    if (old && --old->references == 0)
        old->deleting_destructor(1);
}

// A camera on a level (looked up once there is room for it), and the room for a view
static __forceinline Camera *new_camera(Level *const &level)
{
    Camera *camera = (Camera *)allocate_cleared(sizeof *camera);
    if (camera) {
        Level *shown = level;
        camera->construct();
        camera->field_c.buffer = 0;
        camera->field_c.init();
        set_vftable(camera, &Camera::vftable);
        camera->FUN_0065af10(shown, g_empty_text);
    }
    return camera;
}

static __forceinline View *new_view()
{
    return (View *)allocate_cleared(sizeof(View));
}

// MFC's RemoveAt, inline, on the cameras' array
static __forceinline void remove_camera(int index)
{
    int move = DAT_00a3d1a0.count - (index + 1);
    if (DAT_00a3d1a0.elements[index])
        DAT_00a3d1a0.elements[index]->release_reference();
    if (move)
        memcpy(&DAT_00a3d1a0.elements[index], &DAT_00a3d1a0.elements[index + 1],
               move * sizeof *DAT_00a3d1a0.elements);
    DAT_00a3d1a0.count--;
}

// Two views' cameras exchanged
extern "C" void __stdcall FUN_00654070(int a, int b)
{
    if (a < 0 || a >= 3 || b < 0 || b >= 3)
        return;
    int level = level_index(view_level(g_views[a]));
    int other = level_index(view_level(g_views[b]));
    Camera *held = 0;
    for (int i = 0; i < 4; i++) {
        assign_camera(held, camera_of(g_views[a], i));
        g_views[a]->FUN_0065b1f0(camera_of(g_views[b], i), i == other, -1);
        g_views[b]->FUN_0065b1f0(held, i == level, -1);
    }
    Level *current = current_view_level();
    if (current_view())
        bring_view_to(current, current_view(), 1);
    FUN_006545c0();
    if (held)
        held->less();
}

// The current view brought to the next level there is
extern "C" void FUN_00654250()
{
    Level *level = view_level(g_views[g_view_index]);
    do {
        int index = level_index(level) + 1;
        for (; index <= level_index(level) + 4; index++)
            if (g_levels[index % 4])
                break;
        level = g_levels[index % 4];
    } while (!(FUN_005729d0() & 1 << level_index(level)));
    if (level != view_level(g_views[g_view_index]))
        bring_view_to(level, current_view(), 0);
}

// A view brought to a level: 0 if there's none like it to see
extern "C" int __stdcall bring_view_to(Level *level, View *view, int again)
{
    if (!(FUN_005729d0() & 1 << level_index(level)))
        return 0;
    if (view_level(view) == level && !again)
        return 1;
    view->FUN_0065b1f0(camera_of(view, level_index(level)), 1, -1);
    if (view->field_4 == g_view_index) {
        int index = level_index(level);
        Player *player = g_interface->get_part()->player;
        g_interface->FUN_0047d650(player->part_in(index));
        FUN_006545c0();
    }
    return FUN_006544c0(
        g_camera_records.elements[camera_of(view, -1)->record_index].field_84 == 0, view, 0);
}

// A view's camera brought to the surface or to the tunnels
extern "C" int __stdcall FUN_006544c0(int surface, View *view, int)
{
    if (g_game_state == GAME_EDITOR)
        ((MapEditor *)g_interface)->view_changes();
    FUN_005fb9b0(camera_of(view, -1)->record_index, -1, -1, -1, surface == 0, 1);
    if (view->field_4 == g_view_index) {
        ((Button *)g_top_bar->control(0x2105))->set_checked(surface == 0);
        Level *level = view_level(view);
        if (surface)
            level->field_28 = level->field_28 & ~0x45 | 0x2a;
        else
            level->field_28 = level->field_28 & ~0x2a | 0x45;
        if (g_map_level == level)
            FUN_00569c90();
    }
    return 1;
}

// The level's name on the bar, in a tip too if there isn't room
extern "C" void FUN_006545c0()
{
    WideText name;
    name.init();
    if (g_top_bar) {
        Level *level = view_level(current_view());
        look_up_text(&name, level->field_18.buffer->text);
        g_top_bar->FUN_0062afc0(0x2104, &name);
        if (((Control *)g_top_bar->control(0x2104))->field_5c) {
            ((Control *)g_top_bar->control(0x2104))->field_5c->FUN_0063aa60();
            ((Control *)g_top_bar->control(0x2104))->FUN_0062b4b0(0);
        }
        Look *look
            = g_top_bar->control(0x2104)->look;
        SIZE size = measure_text(name.buffer->text, 0, first_font(look), -1, 0);
        if (size.cx > width(g_top_bar->control(0x2104)->inner_place()) && DAT_00746584) {
            ControlTip *tip = (ControlTip *)allocate_cleared(sizeof *tip);
            tip = tip ? tip->construct() : 0;
            tip->FUN_0063a7c0(name.buffer->text,
                              (Control *)g_top_bar->control(0x2104), 1, 0, 0);
            ((Control *)g_top_bar->control(0x2104))->FUN_0062b4b0(tip);
            tip->field_70 = g_top_bar;
        }
        FUN_0056ace0(level);
        if (g_interface && g_game_state != GAME_EDITOR)
            g_interface->FUN_0048f370();
    }
    name.release();
}

// The views' levels and what's shown, as a saved game has them
extern "C" int __stdcall FUN_0064e860(Stream *stream)
{
    FUN_005f9bc0(stream);
    for (int i = 0; i < 3; i++) {
        int level;
        stream->read(&level, sizeof level);
        if (level != -1 && view_by_index(i) && g_levels[level])
            bring_view_to(g_levels[level], view_by_index(i), 0);
    }
    int panel, map, views, first, second;
    stream->read(&panel, sizeof panel);
    stream->read(&map, sizeof map);
    stream->read(&views, sizeof views);
    stream->read(&first, sizeof first);
    stream->read(&second, sizeof second);
    FUN_00652810(map);
    FUN_00652910(panel);
    FUN_00652b50(views);
    if (first)
        g_panels_shown.bits &= ~0x800000;
    else
        g_panels_shown.bits |= 0x800000;
    if (second)
        g_panels_shown.bits &= ~0x1000000;
    else
        g_panels_shown.bits |= 0x1000000;
    return 1;
}

extern "C" int __stdcall FUN_0064e960(Stream *stream)
{
    FUN_005f9a30(stream);
    int value;
    for (int i = 0; i < 3; i++) {
        value = -1;
        if (view_by_index(i) && camera_of(view_by_index(i), -1))
            value = g_camera_records.elements[camera_of(view_by_index(i), -1)->record_index].field_88;
        stream->write(&value, sizeof value);
    }
    value = g_panels_shown.bits & 0x10;
    stream->write(&value, sizeof value);
    value = g_panels_shown.bits & 0x40;
    stream->write(&value, sizeof value);
    value = g_panels_shown.bits & 0x80;
    stream->write(&value, sizeof value);
    value = ~g_panels_shown.bits >> 23 & 1;
    stream->write(&value, sizeof value);
    value = ~g_panels_shown.bits >> 24 & 1;
    stream->write(&value, sizeof value);
    return 1;
}

static __forceinline void close(Dialog *&slot)
{
    slot->close(-1);
    if (slot)
        slot->release_reference();
    slot = 0;
}

static __forceinline void close_inline(Dialog *&slot)
{
    slot->close(-1);
    if (slot && --slot->references == 0)
        slot->deleting_destructor(1);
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
        if (g_selection_panel) {
            g_selection_panel->FUN_00629e30(0, 0, 0);
            close(g_selection_panel);
        }
        if (g_production_panel) {
            g_production_panel->FUN_00629e30(0, 0, 0);
            close((Dialog *&)g_production_panel);
        }
        if (g_top_bar)
            close(g_top_bar);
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

#define SHOWN(window) ((window)->style & 0x10000000)

// What the panels' windows' procedures do first. Message 0x113, a frame
// gone by: they slide, and the views with them. 0x14, one has stopped: the
// next that isn't as it should be goes
extern "C" int __stdcall FUN_00654860(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case 0x113:
        if (LSDAT_007710ac != g_frame_count) {
            default_dialog_procedure(DAT_00a3d250, 0x113, id, param);
            RECT place = g_selection_panel->rect();
            default_dialog_procedure(g_selection_panel, 0x113, id, param);
            int moved = !same_place(place, g_selection_panel->screen_place);
            place = g_production_panel->rect();
            default_dialog_procedure(g_production_panel, 0x113, id, param);
            if ((moved || !same_place(place, g_production_panel->screen_place))
                && !(g_panels_shown.bits & 0xc0000000)) {
                FUN_006536a0();
                FUN_00653c40();
            }
            LSDAT_007710ac = g_frame_count;
        }
        return 1;
    case 0x14:
        break;
    default:
        return 0;
    }
    if (window == DAT_00a3d250) {
        if ((window->style >> 22 & 0x40) != (g_panels_shown.bits & 0x40))
            window->set_shown(g_panels_shown.bits & 0x40 ? 5 : 0);
        else if (!(g_production_panel->dialog_flags & 0xff000000)) {
            place_panel(SHOWN(DAT_00a3d250));
            if (SHOWN(g_production_panel)) {
                if ((g_selection_panel->style >> 24 & 0x10) != (g_panels_shown.bits & 0x10))
                    g_production_panel->set_shown(0);
            } else if ((g_selection_panel->style >> 24 & 0x10) != (g_panels_shown.bits & 0x10))
                g_selection_panel->set_shown(g_panels_shown.bits & 0x10 ? 5 : 0);
            else
                FUN_00654860(g_selection_panel, 0x14, id, param);
        }
        FUN_00653ea0(g_view_index);
        if (!(g_panels_shown.bits & 0x40) && DAT_00a3d2c4 == DAT_00a3d250)
            take_called(DAT_00a3d2c4, (Dialog *)0);
    }
    if (window == g_selection_panel) {
        if ((DAT_00a3d250->style >> 22 & 0x40) != (g_panels_shown.bits & 0x40)) {
            if (SHOWN(g_selection_panel))
                g_selection_panel->set_shown(0);
            else
                DAT_00a3d250->set_shown(g_panels_shown.bits & 0x40 ? 5 : 0);
        } else if ((window->style >> 24 & 0x10) != (g_panels_shown.bits & 0x10))
            g_selection_panel->set_shown(g_panels_shown.bits & 0x10 ? 5 : 0);
        else {
            int first = SHOWN(g_selection_panel);
            if ((first && !(g_panels_shown.bits & 0x20000))
                || (!first && g_panels_shown.bits & 0x20000)) {
                DWORD bits;
                if (first)
                    bits = g_panels_shown.bits | 0x20000;
                else
                    bits = g_panels_shown.bits & ~0x20000;
                g_panels_shown.bits = bits & ~0x20;
                FUN_00651900();
                g_panels_shown.bits = bits;
            }
            if ((g_production_panel->style >> 23 & 0x20) != (g_panels_shown.bits & 0x20))
                g_production_panel->set_shown(g_panels_shown.bits & 0x20 ? 5 : 0);
            else
                FUN_00654860(g_production_panel, 0x14, id, param);
        }
        if (!(g_panels_shown.bits & 0x10) && DAT_00a3d2c4 == g_selection_panel)
            take_called(DAT_00a3d2c4, (Dialog *)0);
    }
    if (window == g_production_panel) {
        if (!(DAT_00a3d250->dialog_flags & 0xff000000) && SHOWN(g_selection_panel)
            && (DAT_00a3d250->style >> 22 & 0x40) != (g_panels_shown.bits & 0x40)) {
            if (SHOWN(g_production_panel))
                g_production_panel->set_shown(0);
            else
                g_selection_panel->set_shown(0);
        } else if (!(DAT_00a3d250->dialog_flags & 0xff000000)
                   && (g_selection_panel->style >> 24 & 0x10) != (g_panels_shown.bits & 0x10)) {
            if (SHOWN(g_production_panel))
                g_production_panel->set_shown(0);
            else {
                if (!SHOWN(g_selection_panel))
                    place_panel(g_panels_shown.bits & 0x40);
                g_selection_panel->set_shown(g_panels_shown.bits & 0x10 ? 5 : 0);
            }
        }
        if (!(g_panels_shown.bits & 0x20) && DAT_00a3d2c4 == g_production_panel)
            take_window(DAT_00a3d2c4, (Dialog *)0);
    }
    if (DAT_00a3d224) {
        RECT place = FUN_00652310(&param);  // it's no longer needed
        RECT now = DAT_00a3d224->inner_place();
        if (place.left != now.left || place.top != now.top)
            DAT_00a3d224->FUN_00629d30(place.left, place.top, -1);
    }
    return 0;
}

// A text the console's or the scripts' have, in the messages' window: for good, or
// only until the next with once set
extern "C" int __stdcall FUN_00657c20(const WCHAR *text, int lasting)
{
    WideText shown;
    shown.init();
    Control *line
        = DAT_00a3d224 ? (Control *)DAT_00a3d224->control(0x2112) : 0;
    int change = 1;
    if (!line) {
        shown.release();
        return 0;
    }
    WaitForSingleObject(DAT_00a3d1c0, INFINITE);
    if (lasting) {
        // One of the others' over it stays
        line->get_text(&shown);
        const WCHAR *last = DAT_00a3d1e0.buffer->text;
        if (lstrlenW(last) == shown.buffer->length && !wcscmp(shown.buffer->text, last))
            shown.assign(text);
        else
            change = 0;
        DAT_00a3d1e0.assign(text);
    } else if (text && wcslen(text))
        shown.assign(text);
    else
        shown.ref(&DAT_00a3d1e0);
    if (change)
        line->set_text(&shown);
    ReleaseSemaphore(DAT_00a3d1c0, 1, 0);
    shown.release();
    return 1;
}

// A level's cameras for the views, when it's the first or another there is
extern "C" void __stdcall FUN_006589d0(Level *level)
{
    if (g_game_state >= GAME_NONE)
        return;
    for (int i = 0; i < 3; i++) {
        if (!g_views[i]) {
            Camera *cameras[3][4];
            memset(cameras, 0, sizeof cameras);
            // All three made at once, and i with them: none is left to do after
            for (i = 0; i < 3; i++) {
                Camera *camera = new_camera(level);
                cameras[i][level_index(level)] = camera;
            }
            View *made = new_view();
            g_views[0]
                = made ? made->construct(0, cameras[0], level_index(level), 1, 1) : 0;
            made = new_view();
            g_views[1] = made ? made->construct(1, cameras[1], level_index(level),
                                                g_panels_shown.bits >> 7 & 1, 0)
                                   : 0;
            made = new_view();
            g_views[2] = made ? made->construct(2, cameras[2], level_index(level),
                                                g_panels_shown.bits >> 7 & 1, 0)
                                   : 0;
            for (i = 0; i < 3; i++)
                cameras[i][level_index(level)]->less();
        } else {
            Camera *camera = new_camera(level);
            g_views[i]->FUN_0065b1f0(camera, 0, -1);
            camera->less();
        }
    }
    if (DAT_00a3d21c < 4) {
        FUN_00653c40();
        FUN_006545c0();
    }
}

// The cameras of a level that goes: its views show another, or go too
extern "C" void __stdcall FUN_00658c30(Level *level)
{
    for (int i = 0; i < DAT_00a3d1a0.count; i++)
        if (g_levels[g_camera_records.elements[DAT_00a3d1a0.elements[i]->record_index].field_88] == level)
            remove_camera(i);
    for (int view = 0; view < 3; view++) {
        if (g_views[view] && view_level(g_views[view]) == level) {
            int other = 0;
            for (; other < 4; other++)
                if (g_levels[other] && g_levels[other] != level
                    && FUN_005729d0() & 1 << other)
                    break;
            if (other < 4) {
                if (g_levels[other] && view >= -1 && view < 3 && view_by_index(view))
                    bring_view_to(g_levels[other], view_by_index(view), 0);
                g_views[view]->FUN_0065b1f0(0, 0, level_index(level));
            } else {
                if (g_views[view])
                    g_views[view]->deleting_destructor(1);
                g_views[view] = 0;
            }
        } else if (g_views[view])
            g_views[view]->FUN_0065b1f0(0, 0, level_index(level));
    }
    if (!g_views[0]) {
        g_view_index = -1;
        if (DAT_009dcd68.elements) {
            deallocate(DAT_009dcd68.elements);
            DAT_009dcd68.elements = 0;
        }
        DAT_009dcd68.room = 0;
        DAT_009dcd68.count = 0;
    }
}

static __forceinline void drop_view(View *&view)
{
    if (view)
        view->deleting_destructor(1);
    view = 0;
}

// The views and the screen for a state of the game: 4 and up the main menu's.
// The three views show what there is: the surface, then the level the player
// has his part in; without a surface, the levels one after the other
extern "C" void __stdcall FUN_00658e90(int state, int make)
{
    ByteText scheme;
    scheme.init();
    drop_view(g_views[0]);
    drop_view(g_views[1]);
    drop_view(g_views[2]);
    g_view_index = -1;
    DAT_009dcd68.FUN_0065b380(0, -1, 1);
    DAT_00a3d1e8 = -1;
    if (state < 4) {
        DAT_009dcd60 = 1;
        Camera *cameras[3][4];
        memset(cameras, 0, sizeof cameras);
        int level;
        for (level = 0; level < 4; level++)
            for (int view = 0; view < 3; view++)
                cameras[view][level] = g_levels[level] ? new_camera(g_levels[level]) : 0;
        if (g_interface && g_interface->get_part()
            && g_interface->get_part()->get_level())
            g_current_level = g_interface->get_part()->get_level();
        if (g_levels[0]) {
            View *view = new_view();
            g_views[0] = view ? view->construct(0, cameras[0], 0, 1, 1) : 0;
            view = new_view();
            g_views[1]
                = view ? view->construct(1, cameras[1], 0, g_panels_shown.bits >> 7 & 1, 0) : 0;
            if (g_current_level) {
                view = new_view();
                g_views[2] = view ? view->construct(2, cameras[2], level_index(g_current_level),
                                                    g_panels_shown.bits >> 7 & 1, 0)
                                  : 0;
            } else {
                view = new_view();
                g_views[2]
                    = view ? view->construct(2, cameras[2], 0, g_panels_shown.bits >> 7 & 1, 0) : 0;
            }
        } else if (g_interface) {
            int first = 0;
            if (g_current_level)
                first = level_index(g_current_level);
            else {
                int count = 0;
                int i;
                for (i = 0; i < 4; i++)
                    if (g_levels[i])
                        count++;
                if (!count)
                    goto made;
                for (i = 0; i < 4; i++)
                    if (g_levels[i]) {
                        first = i;
                        break;
                    }
            }
            int second = first < 3 ? first + 1 : 1;
            int third = first == 1 ? 3 : first == 2 ? 1 : 2;
            View *view = new_view();
            g_views[0] = view ? view->construct(0, cameras[0], first, 1, 1) : 0;
            if (g_levels[second] && FUN_005729d0() & 1 << second) {
                view = new_view();
                g_views[1] = view ? view->construct(1, cameras[1], second, 1, 1) : 0;
            } else {
                view = new_view();
                g_views[1] = view ? view->construct(1, cameras[1], first,
                                                    g_panels_shown.bits >> 7 & 1, 0)
                                       : 0;
            }
            if (g_levels[third] && FUN_005729d0() & 1 << third) {
                view = new_view();
                g_views[2] = view ? view->construct(2, cameras[2], third, 1, 1) : 0;
            } else {
                view = new_view();
                g_views[2] = view ? view->construct(2, cameras[2], first,
                                                    g_panels_shown.bits >> 7 & 1, 0)
                                       : 0;
            }
        }
    made:
        for (level = 0; level < 4; level++)
            for (int view = 0; view < 3; view++)
                if (cameras[view][level])
                    cameras[view][level]->less();
        FUN_005fba90(g_views[0]->field_4);
        // The scheme of the side's
        scheme.assign(DAT_00789db0.buffer->text);
    } else {
        ((WindowArray<Dialog> &)DAT_00a3d1a0).FUN_0063b4f0(0, -1, 1);
        DAT_009dcd60 = 0;
        char text[256];
        unsigned length = LoadStringA(g_instance, 0x160a, text, 255);
        assign_text(scheme, text, length);
        g_panels_shown.bits &= 0x3fffffff;
        if (g_panels_shown.bits >> 8 & 0xff && DAT_00767a40 > 0)
            g_panels_shown.bits |= 0x100000;
        // Back to the page before the race's
        if ((g_panels_shown.bits >> 8 & 0xff) != 0x8f) {
            switch (g_panels_shown.bits >> 13 & 7) {
            case 1:
            case 2:
            case 3:
                g_panels_shown.bits = g_panels_shown.bits & ~0x1d00 | 0x200;
                break;
            case 4:
                g_panels_shown.bits
                    = g_panels_shown.bits & ~0x1b00 | (g_turn_flags & 0x100000 | 0x80000) >> 9;
                break;
            case 5:
                g_panels_shown.bits = g_panels_shown.bits & ~0x1c00 | 0x300;
                break;
            }
        }
        if (DAT_00a3d21c == 3)
            g_panels_shown.bits &= ~0xff00;
    }
    DAT_00a3d21c = state;
    g_told_index = 0;
    if (make)
        FUN_0064edb0(g_screen_width, g_screen_height, scheme.buffer->text, 0);
    else
        FUN_0064eb40(0);
    scheme.release();
}

// --- the interface itself ----------------------------------------------------------------

static __forceinline void open_file(ByteText &path, int kind, const char *name)
{
    resource_name(&path, kind, g_empty_text, name);
}

// The screen for a size, made again: its cursors, its looks, its buttons and
// its fonts from the files a scheme's file names, unless it's the scheme there is
extern "C" int __stdcall FUN_0064edb0(int width, int height, const char *scheme, int keep)
{
    g_panels_shown.bits &= ~0x1800000;
    g_screen_width = width;
    g_screen_height = height;
    if (DAT_00a3d21c > 4)
        return 1;
    FUN_0064eb40(0);
    LS_0046b480();
    if (!LSDAT_00a5e3fc.is(scheme)) {
        LSDAT_00a5e3fc.assign(scheme);
        IndexedFile file;
        ByteText path;
        open_file(path, 0x1603, scheme);
        file.FUN_006f5730(path.buffer->text, 1);
        path.release();
        char line[260];
        file.read_source_line(line, sizeof line, 4, 0);
        open_file(path, 0x1602, line);
        FUN_00667dc0(path.buffer->text);
        path.release();
        file.read_source_line(line, sizeof line, 4, 0);
        open_file(path, 0x1606, line);
        load_cursors(path.buffer->text);
        path.release();
        file.read_source_line(line, sizeof line, 4, 0);
        open_file(path, 0x1606, line);
        Texture *texture = FUN_005ece90(path.buffer->text);
        if (DAT_00a3d1bc)
            DAT_00a3d1bc->release_reference();
        DAT_00a3d1bc = texture;
        path.release();
        file.FUN_006f5910();
    }
    // The mouse in the middle, the first time
    if (LSDAT_007710a8) {
        LSDAT_007710a8 = 0;
        DAT_00a3d538 = 0;
        g_mouse_position = g_screen_width / 2 << 3;
        DAT_00a3d534 = g_screen_height / 2 << 3;
    }
    LSDAT_00771760 = (float)width * LSDAT_0075a160;
    FUN_0066c120();
    if (keep)
        return 1;
    if (DAT_00a3d21c == 4) {
        if (g_panels_shown.bits & 0x100000)
            return FUN_0064f300(-1);
        if (g_panels_shown.bits & 0x200000)
            return FUN_0064f300(-2);
        return FUN_0064f300(g_panels_shown.bits >> 8 & 0xff);
    }
    FUN_0064eb40(1);
    if (!FUN_00651a10() || !FUN_00650240() || !FUN_006515f0() || !FUN_006517c0() || !FUN_00651900()
        || !FUN_00652020())
        return 0;
    if (g_game_state == GAME_EDITOR)
        g_interface->FUN_006c58d0();
    FUN_006536a0();
    FUN_00653c40();
    View *view = g_views[1];
    view->field_18 = g_panels_shown.bits >> 7 & 1;
    FUN_005fbd40(view->field_4, view->field_18);
    view = g_views[2];
    view->field_18 = g_panels_shown.bits >> 7 & 1;
    FUN_005fbd40(view->field_4, view->field_18);
    FUN_006681b0(0, 0);
    return 1;
}

// All of it as the program starts
static __forceinline void share(Dialog *&slot, Dialog *window)
{
    Dialog *old = slot;
    slot = window;
    if (window)
        ++window->references;
    if (old && --old->references == 0)
        old->deleting_destructor(1);
}

extern "C" void LS_0065e7e0()
{
    DAT_00a3d1c8.z = 0xfffe;
    LSDAT_00a5e3ac.z = 0xfffe;
    DAT_00a3d1d8.z = 0xfffe;
    DAT_00a3d21c = 5;
    if (DAT_00a3d20c)
        DAT_00a3d20c->release_reference();
    DAT_00a3d20c = 0;
    Dialog *old = DAT_00a3d224;
    DAT_00a3d224 = 0;
    if (old && --old->references == 0)
        old->deleting_destructor(1);
    share(DAT_00a3d210, DAT_00a3d224);
    share(DAT_00a3d214, DAT_00a3d210);
    share((Dialog *&)g_production_panel, DAT_00a3d214);
    share(g_selection_panel, g_production_panel);
    share(DAT_00a3d250, g_selection_panel);
    share(g_top_bar, DAT_00a3d250);
    DAT_00a3d1e8 = -1;
    DAT_00a3d1e4 = -1;
    if (DAT_00a3d1bc)
        DAT_00a3d1bc->release_reference();
    DAT_00a3d1bc = 0;
    DAT_00a3d1f0.FUN_0063b4f0(0, -1, 1);
    g_panels_shown.bits &= ~0x1800000;
    if (g_turn_flags & 0x400000)
        g_panels_shown.bits |= 0x8f00;
    DAT_009dcd60 = 0;
    g_view_index = -1;
    DAT_009dcd68.FUN_0065b380(0, -1, 1);
    g_camera_records.FUN_005fcc20(0, -1, 1);
    DAT_00a3d1c0 = CreateSemaphoreA(0, 1, 1, 0);
    FUN_00667cc0();
}

// And as it ends
extern "C" void FUN_0064eaa0()
{
    g_panels_shown.bits &= ~0x1800000;
    drop_view(g_views[0]);
    drop_view(g_views[1]);
    drop_view(g_views[2]);
    g_view_index = -1;
    DAT_009dcd68.FUN_0065b380(0, -1, 1);
    FUN_0064eb40(0);
    if (DAT_00a3d1bc)
        DAT_00a3d1bc->release_reference();
    DAT_00a3d1bc = 0;
    if (DAT_00a3d1c0) {
        HANDLE semaphore = DAT_00a3d1c0;
        DAT_00a3d1c0 = 0;
        CloseHandle(semaphore);
    }
    ByteText none;
    none.init();
    LSDAT_00a5e3fc.ref(&none);
    none.release();
    FUN_00667d00();
}

// The object the program holds it by (vtable 0x75a15c)
LSClass_0075a15c *LSClass_0075a15c::construct()
{
    set_vftable(this, &vftable);
    LS_0065e7e0();
    return this;
}

LSClass_0075a15c *LSClass_0075a15c::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    FUN_0064eaa0();
    if (flags & 1)
        deallocate(this);
    return this;
}

void LSClass_0075a15c::destruct()
{
    set_vftable(this, &vftable);
    FUN_0064eaa0();
}

// The console's GameInterface.Create and .Ground
extern "C" void __stdcall FUN_0064dbe0(const char *scheme)
{
    FUN_0064edb0(g_screen_width, g_screen_height, scheme, 0);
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
        if (g_views[i] && g_views[i]->field_18) {
            POINT point = { x, y };
            if (PtInRect((const RECT *)&g_views[i]->field_8, point))
                break;
        }
    }
    if (i >= 0 && FUN_00668100(x, y))
        i = -1;
    return i;
}

// How far into the eighth of the screen by an edge the mouse is: -1 to 1
static __forceinline KeptFloat at_edge(int &at, int size)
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

static __forceinline KeptFloat size_of(KeptFloat value) { return value < 0.0f ? -value : value; }

// A frame gone by: the mouse and the commands' keys move, turn and zoom the
// views' cameras. The mouse stays where it was while it turns one
extern "C" void __stdcall FUN_00657ec0(int ticks)
{
    FUN_0066ec40(ticks);
    int wheel = DAT_00a3d538;
    BYTE buttons = g_mouse_buttons;
    int x = g_mouse_position / 8;
    int y = DAT_00a3d534 / 8;
    DAT_00a3d1c4 = 0x24;
    if (FUN_0066b870()) {
        int column = g_mouse_position / 8;
        int row = DAT_00a3d534 / 8;
        if (column < 0)
            column = 0;
        if (column >= g_screen_width)
            column = g_screen_width;
        if (row < 0)
            row = 0;
        if (row >= g_screen_height)
            row = g_screen_height;
        g_mouse_position = column * 8;
        DAT_00a3d534 = row * 8;
        FUN_00668090(ticks);
        return;
    }
    if (DAT_00a3d21c < 4 && !(g_panels_shown.bits & 0xc0000000) && ~g_panels_shown.bits >> 24 & 1) {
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
    KeptFloat across = at_edge(x, g_screen_width);
    KeptFloat down = at_edge(y, g_screen_height);
    if (DAT_00a3d21c < 4 && !(g_panels_shown.bits & 0xc0000000) && g_view_index >= 0) {
        if (size_of(across) >= 1.0f || size_of(down) >= 1.0f) {
            if (~g_panels_shown.bits >> 24 & 1) {
                down *= DAT_00752088;
                across *= DAT_00752088;
            } else {
                down = 0;
                across = 0;
            }
        } else if (~g_panels_shown.bits >> 24 & 1) {
            across = LS_004849b0(0x8b) ? -LSDAT_00771060 : LS_004849b0(0x8c) ? LSDAT_00771060 : 0;
            down = LS_004849b0(0x8d) ? -LSDAT_00771060 : LS_004849b0(0x8e) ? LSDAT_00771060 : 0;
        } else {
            across = 0;
            down = 0;
        }
        FUN_005fa3e0(g_view_index, across, down);
        for (int i = 0; i < 3; i++)
            if (g_views[i] && g_views[i]->field_4 != g_view_index)
                FUN_005fa3e0(i, 0, 0);
        if (~g_panels_shown.bits >> 24 & 1) {
            if (LS_004849b0(0x8f))
                FUN_005fa610(g_view_index, -LSDAT_00771060);
            else if (LS_004849b0(0x90))
                FUN_005fa610(g_view_index, LSDAT_00771060);
            else if (LS_004849b0(0x91))
                FUN_005fa730(g_view_index, -LSDAT_00771060);
            else if (LS_004849b0(0x92))
                FUN_005fa730(g_view_index, LSDAT_00771060);
            else if (LS_004849b0(0x93))
                FUN_005fa670(g_view_index, -LSDAT_00771060);
            else if (LS_004849b0(0x94))
                FUN_005fa670(g_view_index, LSDAT_00771060);
        }
    }
    DAT_00a3d534 = y * 8;
    g_mouse_position = x * 8;
    DAT_00a3d538 = wheel;
    if ((unsigned)g_frame_count % DAT_00752080 == 0)
        FUN_00653ba0();
    if (DAT_00a3d1b8 && --DAT_00a3d1b8 == 0)
        FUN_004b8d40(0);
    if (g_game_state < GAME_NONE && is_paused() && (unsigned)g_frame_count % 11 == 0)
        FUN_0056c120(0);
    FUN_00668090(ticks);
}

// Where the mouse is on the map, made the first time (0xffff over none)
static __forceinline const Position &mouse_tile()
{
    if (!(DAT_00a3d18e & 1)) {
        DAT_00a3d18e |= 1;
        DAT_00a3d188.clear();
        FUN_0071e4c5(FUN_006589b0);
    }
    if (DAT_009dcd8c == -1) {
        DAT_00a3d188.z = 0xffff;
    } else {
        DAT_00a3d188.x = DAT_009dcd8c << 8;
        DAT_00a3d188.y = DAT_009dcd90 << 8;
        DAT_00a3d188.z = DAT_009dcd94 << 13;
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
    RECT rect = *(RECT *)&g_views[0]->field_8;
    Window *tabs = g_selection_panel ? g_selection_panel->control(0x210d) : 0;
    const RECT &inside = tabs->inner_place();
    int wide = inside.top - g_looks[35]->width - inside.bottom + g_screen_width;
    int tall = first_font(g_looks[2])->line();
    rect.bottom -= 5;
    if ((g_panels_shown.bits & 3) == 1 && g_panels_shown.bits & 0x40 && !(g_panels_shown.bits & 4)) {
        const RECT &first = g_selection_panel->FUN_00629fb0();
        rect.bottom = (DAT_00a3d250->FUN_00629fb0().top > first.top ? g_selection_panel->FUN_00629fb0().top
                       : DAT_00a3d250->FUN_00629fb0().top) - 5;
    }
    rect.top = rect.bottom - tall;
    rect.right = wide * 2 / 3 - 5 + rect.left;
    rect.left += 5;
    if ((g_panels_shown.bits & 3) == 2 && g_panels_shown.bits & 0x40 && g_panels_shown.bits & 4) {
        const RECT &first = g_selection_panel->FUN_00629fb0();
        rect.left = (DAT_00a3d250->FUN_00629fb0().right > first.right ? DAT_00a3d250->FUN_00629fb0().right
                     : g_selection_panel->FUN_00629fb0().right) + 5;
    }
    if (DAT_00a3d224)
        messages = DAT_00a3d224->screen_place;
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
    Dialog *line = (Dialog *)allocate_cleared(sizeof *line);
    line = line ? line->FUN_00626e10(0x10400001, &rect, g_looks[2]) : 0;
    line->set_procedure(console_line_procedure, 0, 1, 0);
    if (--line->references == 0)
        line->deleting_destructor(1);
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

extern "C" int __stdcall FUN_006570d0(unsigned message, const LSType_00667b70 *event, BYTE keys)
{
    if (!(~g_panels_shown.bits & 0x800000))
        return 0;
    if (DAT_00a3d21c < 4 && current_view()) {
        if (get_view(-1))
            g_current_level = view_level(get_view(-1));
        else
            g_current_level = 0;
    }
    Dialog *focus = DAT_00a3d2c4;
    int captured = DAT_00a3d2a8;
    if (!focus && DAT_00a3d21c < 4) {
        if (message == 0x100
            && (view_at(g_mouse_position / 8, DAT_00a3d534 / 8) >= 0 || g_view_index >= 0)) {
            if ((BYTE)event->field_0 == 0x1c) {
                FUN_00651d20();
                return 1;
            }
            if (!(~g_panels_shown.bits >> 24 & 1) || g_interface->FUN_00483980(event->field_0, keys))
                return 1;
            DAT_00a3d2a5 = event->field_0;
            return FUN_006687c0(event->field_4, keys);
        }
        if (message == 0x101) {
            if ((BYTE)event->field_0 == 0xb7) {
                FUN_005ff7e0();
                return 1;
            }
            if (g_interface->FUN_00483cc0(event->field_0))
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
        if (message == 0x202 && DAT_00a3d1d8.z != 0xfffe)
            view = 3;
        else if (message == 0x208 && LSDAT_00a5e3ac.z != 0xfffe)
            view = 3;
        else if (message == 0x205 && DAT_00a3d1c8.z != 0xfffe)
            view = 3;
        if (view >= 0 && (!focus || !captured)) {
            switch (message) {
            case 0x201:
                DAT_00a3d1d8 = mouse_tile();
                return g_interface->FUN_00487e70(&DAT_00a3d1d8, keys);
            case 0x202:
                g_interface->FUN_00487f10(&mouse_tile(), keys);
                DAT_00a3d1d8.z = 0xfffe;
                return 1;
            case 0x203:
                g_interface->FUN_004882c0(&mouse_tile(), keys);
                return 1;
            case 0x204:
                DAT_00a3d1c8 = mouse_tile();
                g_interface->FUN_00488410(&DAT_00a3d1c8, keys);
                return 1;
            case 0x205:
                g_interface->FUN_00488420(&DAT_00a3d1c8, keys);
                DAT_00a3d1c8.z = 0xfffe;
                return 1;
            case 0x207:
                LSDAT_00a5e3ac = mouse_tile();
                return 1;
            case 0x208:
                LSDAT_00a5e3ac.z = 0xfffe;
                return 1;
            case 0x20a:
                FUN_005fa610(view, (float)event->field_8 / LSDAT_00771064);
                return 1;
            case 0x211:
                if (g_views[view]->field_4 == g_view_index)
                    return g_interface->FUN_00488430(&mouse_tile(), keys);
                // Another view the current one, exchanged with the first if AutoFlip is on
                if (g_panels_shown.bits & 0x40000 && view) {
                    FUN_00654070(0, view);
                    view = 0;
                }
                if (g_views[view]->field_4 != g_view_index) {
                    FUN_005fba90(g_views[view]->field_4);
                    FUN_00653ea0(view);
                }
                {
                    Level *level = current_view_level();
                    if (current_view())
                        bring_view_to(level, current_view(), 1);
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
    return player != own && g_players[player] && g_players[player]->field_4c != 2
        && g_players[player]->part_in(0)->get_ai()->features & 1;
}

// Whom a line goes to, by a number: 0 all, 1 the allies, 2 those not hostile
// either, from 3 one player. Gives their bits, and the game's text for them; 0
// if there's none
static __forceinline const char *told(int choice, WORD *to, Player *own_player, WORD own)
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
extern "C" WideText *__stdcall FUN_006568b0(WideText *out, int *choice, WORD *to,
                                            int forward)
{
    WideText text;
    text.init();
    Player *own_player = g_interface->get_part()->player;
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
        out->buffer = 0;
        look_up_text(out, key);
        text.release();
        return out;
    }
    // A player's: the text in the player's colour, and the name
    WideText user;
    user.buffer = 0;
    look_up_text(&user, key);
    Player *player = g_players[*choice - 3];
    DWORD colour = LSDAT_00771068[player->colour];
    WideText start;
    start.make(L"<0x%08x>");
    WideText joined;
    WideText format;
    const WideText::Buffer *whole =
        LS_00716ea0(&format, LS_00716de0(&joined, &start, &user), L"<*>")->buffer;
    const WCHAR *name = player->FUN_0046de30();
    format_wide(&text, whole->text, colour, name);
    format.destroy();
    joined.destroy();
    start.destroy();
    user.destroy();
    return text.give(out);
}

// Whom the line goes to chosen again
static __forceinline void choose_told(int forward)
{
    WideText made;
    g_told_name.ref(FUN_006568b0(&made, &g_told_index, &g_told_players, forward));
    made.destroy();
}

// Whom the line goes to, left in the window; and the place that's left,
// in rect. ask: rect isn't the window's own yet
static __forceinline void show_told(Dialog *window, RECT &rect, int ask)
{
    SIZE size = measure_text(g_told_name.buffer->text, 0x40,
                             first_font(g_looks[50]), -1, 0);
    if (ask)
        rect = window->inner_place();
    rect.right = size.cx + rect.left;
    Class_0073bcb0 *label = new_line();
    label->make_text(g_told_name.buffer->text, 0x9080000c, &rect, window,
                     0x56b, g_looks[50]);
    rect = window->inner_place();
    rect.left = label->screen_place.right;
}

// And the line to type in, with the keys
static __forceinline void show_typed(Dialog *window, const RECT &rect)
{
    EditControl *line = (EditControl *)allocate_cleared(sizeof *line);
    line = line ? line->construct() : 0;
    line->FUN_006357c0(0x90000080, &rect, window, 0x2120, g_looks[50]);
    line->FUN_00635b90(1);
    window->FUN_005e4480(window->control(0x2120), 0);
    window->update();
}

// The line's window: made, the keys that choose whom it goes to in a game with
// others (up, down), and the line typed: sent, or a command of the console's
extern "C" int __stdcall console_line_procedure(Dialog *window, unsigned message, int id, int param)
{
    if (!(DAT_00a3d198 & 1)) {
        DAT_00a3d198 |= 1;
        g_told_name.init();
        FUN_0071e4c5(free_told);
    }
    WideText text;
    text.init();
    int before = g_told_index;
    RECT rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = 0;
    rect.bottom = 0;
    switch (message) {
    case 1:
        rect = window->inner_place();
        if (g_game_state == 2) {
            g_told_index--;
            choose_told(1);
            if (!g_told_players) {
                text.release();
                return 0;
            }
            show_told(window, rect, 0);
        }
        show_typed(window, rect);
        break;
    case 0x106:
        if ((BYTE)param == 0x1b) {
            window->close(-1);
            text.release();
            return 0;
        }
        if (g_game_state == 2) {
            if ((BYTE)param == 0x26)
                choose_told(1);
            else if ((BYTE)param == 0x28)
                choose_told(0);
            if (!g_told_players) {
                window->close(-1);
            } else if (before != g_told_index) {
                ((Control *)window->control(0x56b))->close();
                ((Control *)window->control(0x2120))->close();
                show_told(window, rect, 1);
                show_typed(window, rect);
            }
        }
        break;
    case 0x501:
        if (id == 0x2120 && param == 1) {
            window->LS_006374c0(0x2120, &text);
            window->close(-1);
            if (DAT_00a3d21c == 2) {
                WideText joined;
                WideText typed;
                const WideText *line = LS_00716de0(&joined, &g_told_name, &text);
                FUN_00698450(FUN_006985e0(&typed, text.buffer->text, 1)->buffer->text,
                             line->buffer->text, g_told_players);
                typed.destroy();
                joined.release();
            } else {
                ByteText bytes;
                text.to_bytes(&bytes);
                ByteText line;
                line.copy(&bytes);
                g_console.run_line(line.buffer->text);
                line.release();
                bytes.release();
            }
        }
        break;
    }
    int result = default_dialog_procedure(window, message, id, param);
    text.release();
    return result;
}

extern "C" void __cdecl free_told()
{
    g_told_name.destroy();
}
