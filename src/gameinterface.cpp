// The game's screen made and laid out: the bar, the map, the two panels, the
// lines between the views and the views themselves (src/views.h). The
// console's GameInterface.* commands come here.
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
#include "playercontrol.h"
#ifdef PORT
#include "../port/runtime/smooth.h"
#endif

extern "C" int g_game_state;            // the game's state: 0 to 2 a game's, 3 the editor's
extern "C" ScreenState g_panels_shown;
extern "C" int g_turn_flags;            // bits; 2: it's one of several machines
extern "C" int g_cameras_move;          // 1 below state 4
extern "C" int g_screen_width;          // the screen's size
extern "C" int g_screen_height;
extern "C" int g_view_layout;           // how the views share it: 4 for the main menu, 5 for none
extern "C" float g_screen_scale;        // the interface's scale, across
extern "C" float g_dialog_unit_scale;   // and down
extern "C" RECT g_compass_place;        // the compass' place: the current view's right top corner
                                        // (move_mission_button)
extern "C" int g_menu_question_answer;  // what the main menu's question was closed with, -1 for
extern "C" int g_message_answer;        // nothing; and the game's
extern "C" int DAT_0077104c;          // interface.WideVertPanel: a fifth column in the panel

extern "C" Dialog *g_main_menu_window;      // the main menu's page, held, or 0
extern "C" Dialog *DAT_00a5e3e4;            // a window of its own, held, or 0
extern "C" Dialog *g_second_view_line;      // the line between the second and the third view
extern "C" Dialog *g_first_view_line;       // and the one between those and the first
extern "C" Dialog *g_text_panel;            // the messages'
extern "C" Dialog *g_main_menu_dialog;      // the dialog on the main menu's page, held, or 0
extern "C" Dialog *g_map_window;            // the map's
#ifdef PORT
bool moon_minimap_is_live();            // whether the map view's picture is the port's (mapview.h)
#endif
extern "C" Dialog *g_top_bar;               // the bar
extern "C" ProductionPanel *g_production_panel;  // the panel of what the buildings do
extern "C" Dialog *g_selection_panel;       // the panel of what's selected
extern "C" Texture *g_compass_texture;      // the compass' texture
extern "C" HANDLE g_messages_semaphore;
extern "C" WideText g_last_message;       // the last message
static Dialog *const g_null_object_interface = 0;  // the null one

// A rectangle returned
struct Place : public RECT {
    __forceinline const RECT *at() const { return this; }
};

extern "C" int __stdcall menu_page_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall production_panel_message(Dialog *window, unsigned message, int id, int param);
extern "C" int __stdcall console_line_procedure(Dialog *window, unsigned message, int id, int param);
extern "C" void __stdcall put_window_above(Dialog *window, Dialog *above);
extern "C" void __stdcall put_below(Window *window, Window *other);
extern "C" int __stdcall set_view_shown(int view, int shown);   // told a view's shown or not
extern "C" int __stdcall use_view(int view);                    // the current one
extern "C" void __stdcall place_view_called(int view, int *place, int camera);  // its place told
extern "C" void __stdcall move_camera(int camera, int level, int x, int y, int layer, int at_once);
extern "C" void __stdcall move_mission_button(int first, int level);
extern "C" int __stdcall show_level_on_map(Level *level);       // the map is of this level
extern "C" int redraw_whole_map();                              // drawn anew
extern "C" int __stdcall open_level_bits();                     // the levels there are, a bit each
extern "C" void show_level_name();
extern "C" int __stdcall read_camera_records(Stream *stream);   // the cameras' records read
extern "C" int __stdcall write_camera_records(Stream *stream);  // and written
extern "C" Place __stdcall message_window_place(int *above);
extern "C" int __stdcall panel_width(int across, int first);
extern "C" int __stdcall panel_text_columns_width(int first);
extern "C" int place_views();
extern "C" void __stdcall place_view_corner(int view);
extern "C" int make_selection_panel();
extern "C" Dialog *g_focus_window;          // the window that has the keys, or 0
extern "C" ByteText g_scheme_name;          // the scheme's name
extern "C" int g_is_first_screen;       // 1 until the first screen
extern "C" float g_mouse_scale;         // the screen's width by DAT_0075a160, a 80th
extern "C" const float DAT_0075a160;
extern "C" Position g_right_pressed_tile;  // where the right button was pressed; -2: it isn't
extern "C" Position g_middle_pressed_tile;  // the middle one
extern "C" Position g_left_pressed_tile;  // and the left one
extern "C" int g_mouse_position;        // where the mouse is, in eighths of a pixel, and its wheel
extern "C" int g_mouse_position_y;
extern "C" int g_mouse_wheel;
extern "C" void hide_progress_out_of_line();
extern "C" int __stdcall open_looks_file(const char *file);  // the looks read
extern "C" int __stdcall load_cursors(const char *file);    // the cursors' file
extern "C" Texture *__stdcall find_texture(const char *name);
extern "C" void close_mission_window_state();
extern "C" int __stdcall show_menu_page(int page);
extern "C" int make_top_bar();          // the bar made
extern "C" int make_view_lines();
extern "C" int make_map_window();
extern "C" int make_production_panel();
extern "C" int make_message_window();
extern "C" void place_view_lines();
extern "C" void __stdcall give_keys_to(Dialog *window, int a);          // the window with the keys
extern "C" BYTE g_mouse_buttons;        // bits: the mouse's buttons down
extern "C" int g_view_cursor;           // the cursor: 0x24 for the views'
extern "C" int g_menu_music_ticks;      // the ticks until the menu's music starts, or 0
extern "C" int g_message_ticks;         // the ticks a message stays
extern "C" float g_edge_scroll_speed;   // how fast the mouse at an edge moves a view
extern "C" float g_key_scroll_speed;    // how fast the commands' keys do
extern "C" int g_interface_wheel_zoom_factor;  // interface.WheelZoomFactor
extern "C" int g_tile_under_mouse_x;    // the tile the mouse is over, or -1
extern "C" int g_tile_under_mouse_y;
extern "C" int g_tile_under_mouse_layer;
extern "C" Position g_mouse_tile;       // a static position, its bit and its destructor
extern "C" BYTE g_mouse_tile_guard;
extern "C" void __cdecl end_mouse_tiles();
extern "C" int __cdecl register_exit(void (__cdecl *function)());  // the C runtime's atexit
extern "C" int g_focus_has_mouse;       // whether the window with the keys has the mouse too
extern "C" BYTE g_window_key;           // the key pressed or released, by its place on the keyboard
extern "C" Window *__stdcall window_at(int x, int y);
extern "C" int __stdcall mouse_dragged(unsigned button, int *x, int *y);
extern "C" int __stdcall tick_input(int ticks);     // the mouse and the keyboard read
extern "C" int __stdcall tick_windows(int ticks);
extern "C" int tick_mission_window();
extern "C" void __stdcall scroll_view(int view, float across, float down); // a view moved,
extern "C" void __stdcall change_view_distance(int view, float by);  // nearer or farther,
extern "C" void __stdcall turn_view(int view, float by);        // turned,
extern "C" void __stdcall tilt_view(int view, float by);        // and tilted
extern "C" BYTE __stdcall is_command_key_down(int command);  // whether a command's key is down
extern "C" void __stdcall play_race_music(int race);
extern "C" int is_paused();
extern "C" void __stdcall update_map(int a);
extern "C" void save_screen_picture();  // a picture of the screen saved
extern "C" int __stdcall press_window_key(int key, BYTE keys);
extern "C" int __stdcall release_window_key(int key, BYTE keys);
extern "C" int __stdcall send_left_press(int x, int y, BYTE keys);
extern "C" int __stdcall send_left_release(int x, int y, BYTE keys);
extern "C" int __stdcall send_right_press(int x, int y, BYTE keys);
extern "C" int __stdcall send_right_release(int x, int y, BYTE keys);
extern "C" int __stdcall send_press_anywhere(int x, int y, BYTE keys);
extern "C" int __stdcall send_double_click(int x, int y, BYTE keys);
extern "C" int __stdcall send_middle_press(int x, int y, BYTE keys);
extern "C" int __stdcall send_middle_release(int x, int y, BYTE keys);
extern "C" int __stdcall send_right_press_anywhere(int x, int y, BYTE keys);
extern "C" int __stdcall send_right_double_click(int x, int y, BYTE keys);
extern "C" int __stdcall send_middle_press_anywhere(int x, int y, BYTE keys);
extern "C" int __stdcall send_middle_double_click(int x, int y, BYTE keys);
extern "C" int __stdcall wheel_turned_at(int x, int y, int turned, BYTE keys);
extern "C" WORD g_told_players;         // the players a line for the others goes to, a bit each
extern "C" WideText g_told_name;            // whom they are, before the line: a static, its bit
extern "C" BYTE g_told_name_static;     // and its destructor
extern "C" void __cdecl free_told();
extern "C" const DWORD g_player_name_colours[16];  // the colours the players are named in
// A line sent to these players, and the text of one that can be
extern "C" int __stdcall send_line_to_players(const WCHAR *line, const WCHAR *to, WORD players);
extern "C" WideText *__stdcall format_said_line(WideText *out, const WCHAR *text, int a);
extern "C" int g_ended_player_count;
extern "C" int g_told_index;
extern "C" ByteText g_look_scheme;      // the name of the player's race's scheme
extern "C" HINSTANCE g_instance;        // the texts' module
extern "C" int __stdcall make_game_screen(int width, int height, const char *scheme, int keep);
extern "C" int g_frame_count;           // the tick
extern "C" int g_last_slide_frame;      // the one the panels last slid in
extern "C" int g_controls_have_tips;    // whether the controls have tips
extern "C" Level *g_map_level;              // the map's level
extern "C" int clear_focus_window();
extern "C" int close_all_windows();

// What the program holds the interface by (4 bytes; vtable InterfaceHolder, one slot)
class InterfaceHolder {
public:
    virtual InterfaceHolder *deleting_destructor(unsigned flags);   // the deleting destructor

    InterfaceHolder *construct();       // the constructor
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
    return g_levels[g_camera_records.elements[camera_of(view, -1)->record_index].level_index];
}

static __forceinline int upright()      // whether the panel is at the top or the bottom
{
    return (g_panels_shown.bits & 3) == 0 || (g_panels_shown.bits & 3) == 1;
}

static __forceinline int map_size()
{
    return g_screen_scale >= 2.0f ? 256 : 128;
}

// The map's in its window: the port's is as large as there's room for
static __forceinline int map_size_in(const RECT &inside)
{
#ifdef PORT
    if (moon_minimap_is_live())
        return max(map_size(), min(inside.right - inside.left, inside.bottom - inside.top));
#endif
    return map_size();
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
    return made ? made->construct_made(style, rect, look) : 0;
}

// One of the bars between the views: slid in as the panels shown say
static __forceinline Dialog *new_bar(const RECT *rect, Look *look)
{
    Dialog *made = (Dialog *)allocate_cleared(sizeof *made);
    return made ? made->construct_made((g_panels_shown.bits & 0x80) << 21 | 0x400001, rect, look) : 0;
}

static __forceinline Button *new_button()
{
    Button *button = (Button *)allocate_cleared(sizeof *button);
    return button ? button->construct() : 0;
}

static __forceinline MessageText *new_line()
{
    MessageText *line = (MessageText *)allocate_cleared(sizeof *line);
    return line ? line->construct() : 0;
}

// A piece of a look's first state
static __forceinline const RECT &let_go_piece(Look *look, int index)
{
    HeldReference found;
    found.held = 0;
    look->states.find(0, found);
    const RECT &piece = found.held->pieces[index];
    found.let_go();
    return piece;
}

// The font of a look's first state, its number read inline, or 0
static __forceinline GameFont *first_font(Look *look)
{
    HeldReference found;
    found.held = 0;
    look->states.find_state(0, &found.held);
    int font = found.held->values.first();
    if (font < 0) {
        found.let_go_called();
        return 0;
    }
    GameFont *made = g_font_list[font];
    found.let_go_called();
    return made;
}

// The map's window: a square, as large as the panel's width needs; how it
// slides goes to the last three
extern "C" Place __stdcall map_window_place(int shown, int *upright_slide, int *to, int *from)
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
    int panel = panel_width(!upright(), 1);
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
extern "C" Place __stdcall selection_panel_place(int shown, int by_map, int *upright_slide, int *to,
                                                 int *from)
{
    Place rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = g_screen_width;
    rect.bottom = g_screen_height;
    int size = panel_width(!upright(), 1);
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
                rect.right -= width(g_map_window->screen_place);
            else
                rect.left += width(g_map_window->screen_place);
        }
        *to = rect.top;
        if (!shown)
            OffsetRect(&rect, 0, *from - rect.top);
    } else {
        *upright_slide = 0;
        if (by_map) {
            if (g_panels_shown.bits & 4)
                rect.bottom -= height(g_map_window->screen_place);
            else
                rect.top += height(g_map_window->screen_place);
        }
        *to = rect.left;
        if (!shown)
            OffsetRect(&rect, *from - rect.left, 0);
    }
    return rect;
}

// And the other's, beside the first if by_panel
extern "C" Place __stdcall production_panel_place(int shown, int by_panel, int *upright_slide, int *to,
                                       int *from)
{
    Place rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = g_screen_width;
    rect.bottom = g_screen_height;
    int size = panel_width(upright(), 0);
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
extern "C" int __stdcall panel_width(int across, int first)
{
    Look **looks = g_looks;
    Look *window = looks[35];
    if (across) {
        Look *button = looks[21];
        int room = (int)(g_screen_scale * 80.0f) - button->width - looks[8]->width
                   - window->width;
        int least = panel_text_columns_width(first);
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
    return (int)(g_dialog_unit_scale * 80.0f) - button->height - piece.bottom + piece.top - tab - frame
           + inside;
}

// What the panel's columns of texts take: four, or five
extern "C" int __stdcall panel_text_columns_width(int first)
{
    const int *parts = g_looks[8]->held_values(0, 2);
    Look *look = g_looks[*parts];
    SIZE size = measure_byte_text("W", 0, look->found_font_first(0), -1, 0);
    const RECT &left = look->freed_piece(0, 3);
    const RECT &right = look->freed_piece(0, 4);
    int columns = 4;
    if (DAT_0077104c && first)
        columns = 5;
    return columns * (size.cx + right.right - right.left + left.right - left.left)
           - g_looks[21]->width - g_looks[8]->width - look->width;
}

// The lines between the views put in the middle of what the panels leave,
// and their buttons where they meet
extern "C" void place_view_lines()
{
    if (!g_first_view_line || !g_second_view_line)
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
        first.top = middle - height(g_first_view_line->screen_place) / 2;
        second.top = middle - height(g_second_view_line->screen_place) / 2;
        second.bottom = height(g_second_view_line->screen_place) + second.top;
        first.bottom = first.top - room.top + second.top;
        if (g_panels_shown.bits & 4) {
            room.left = g_production_panel->screen_place.right;
            first.left = (room.right - room.left) / 3 - width(g_first_view_line->screen_place) / 2
                + room.left;
            second.left = first.left - width(g_second_view_line->screen_place);
            second.right = second.left - room.left + first.left;
        } else {
            second.right = g_production_panel->screen_place.left;
            first.left = (second.right - room.left) * 2 / 3 - width(g_first_view_line->screen_place) / 2
                         + room.left;
            second.left = width(g_first_view_line->screen_place) + first.left;
        }
        first.right = width(g_first_view_line->screen_place) + first.left;
    } else {
        int middle = (room.left + room.right) / 2;
        first.left = middle - width(g_first_view_line->screen_place) / 2;
        second.left = middle - width(g_second_view_line->screen_place) / 2;
        second.right = width(g_second_view_line->screen_place) + second.left;
        first.right = second.left - room.left + first.left;
        if (g_panels_shown.bits & 4) {
            room.top = g_production_panel->screen_place.bottom;
            first.top = (room.bottom - room.top) / 3 - height(g_first_view_line->screen_place) / 2 + room.top;
            second.top = first.top - height(g_second_view_line->screen_place);
            second.bottom = first.top - room.top + second.top;
        } else {
            second.bottom = g_production_panel->screen_place.top;
            first.top = (second.bottom - room.top) * 2 / 3 - height(g_first_view_line->screen_place) / 2
                        + room.top;
            second.top = height(g_first_view_line->screen_place) + first.top;
        }
        first.bottom = height(g_first_view_line->screen_place) + first.top;
    }
    g_first_view_line->move_to(first.left, first.top, -1);
    g_second_view_line->move_to(second.left, second.top, -1);

    // The second line's button in its middle
    Window *button = g_second_view_line->control(0x2108);
    RECT place = button->rect();
    button = g_second_view_line->control(0x2108);
    button->move_by(
        (second.right - place.right - second.left + place.left) / 2 - button->screen_place.left
            + second.left,
        (second.bottom - second.top - place.bottom + place.top) / 2 - button->screen_place.top
            + second.top);

    // The first's two on either side of the second
    button = g_first_view_line->control(0x2109);
    place = button->rect();
    int x, y;
    if (up) {
        button = g_first_view_line->control(0x2109);
        x = (first.right - place.right - first.left + place.left) / 2;
        button->move_by(x - button->screen_place.left + first.left,
                        second.top - (first.bottom - first.top - place.top + place.bottom) / 2
                                 - button->screen_place.top);
        button = g_first_view_line->control(0x210a);
        y = (first.bottom - first.top - place.bottom + place.top) / 2 - button->screen_place.top
            + second.bottom;
        x = x - button->screen_place.left + first.left;
    } else {
        button = g_first_view_line->control(0x2109);
        y = (first.bottom - first.top - place.bottom + place.top) / 2;
        x = (first.right - place.right - first.left + place.left) / 2;
        button->move_by(second.left - button->screen_place.left - x,
                        first.top - button->screen_place.top + y);
        button = g_first_view_line->control(0x210a);
        y = first.top - button->screen_place.top + y;
        x = x - button->screen_place.left + second.left;
    }
    button->move_by(x, y);
    g_first_view_line->update();
    g_second_view_line->update();
}

// The oldest message gone, and the others moved up
extern "C" void drop_oldest_message()
{
    if (!g_message_texts.count)
        return;
    if (g_message_texts.elements[0])
        g_message_texts.elements[0]->close();
    g_message_texts.remove_at_freed(0);
    for (int i = 0; i < g_message_texts.count; i++) {
        MessageText *line = g_message_texts.elements[i];
        if (line)
            line->move_by(0, line->screen_place.top - line->screen_place.bottom);
    }
}

static __forceinline void place_view(View *view, const RECT &rect)
{
    *(RECT *)&view->left = rect;
    place_view_called(view->view_number, &view->left, -1);
}

// The views' places: the first alone, or with the two others by it
extern "C" int place_views()
{
    if (!g_top_bar || !g_selection_panel || !g_production_panel || !g_first_view_line || !g_second_view_line)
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
                third.right = second.right = g_first_view_line->screen_place.left;
                first.left = g_first_view_line->screen_place.right;
            } else {
                third.left = second.left = g_first_view_line->screen_place.right;
                first.right = g_first_view_line->screen_place.left;
            }
            second.bottom = g_second_view_line->screen_place.top;
            third.top = g_second_view_line->screen_place.bottom;
        } else {
            if (g_panels_shown.bits & 4) {
                third.bottom = second.bottom = g_first_view_line->screen_place.top;
                first.top = g_first_view_line->screen_place.bottom;
            } else {
                third.top = second.top = g_first_view_line->screen_place.bottom;
                first.bottom = g_first_view_line->screen_place.top;
            }
            second.right = g_second_view_line->screen_place.left;
            third.left = g_second_view_line->screen_place.right;
        }
    }
    place_view(g_views[0], first);
    place_view(g_views[1], second);
    place_view(g_views[2], third);
    place_view_corner(g_view_index);
    return 1;
}

// The square in a view's corner, a sixth of its size, moved off the map
extern "C" void __stdcall place_view_corner(int index)
{
    if (index < 0 || index >= 3)
        return;
    View *view = g_views[index];
    int size = (int)sqrt((double)((view->bottom - view->top)
                                  * (view->right - view->left))) / 6;
    g_compass_place.top = view->top;
    g_compass_place.left = view->right - size;
    g_compass_place.right = g_compass_place.left + size;
    g_compass_place.bottom = size + g_compass_place.top;
    if (g_panels_shown.bits & 0x40) {
        RECT map = g_map_window->rect();
        POINT corner;
        corner.x = g_compass_place.left;
        corner.y = g_compass_place.top;
        POINT other;
        other.x = g_compass_place.right;
        other.y = g_compass_place.top;
        if (PtInRect(&map, corner) || PtInRect(&map, other)) {
            int tall = height(g_compass_place);
            int wide = width(g_compass_place);
            if (g_game_state < GAME_NONE) {
                switch (g_panels_shown.bits & 3) {
                case 0:
                    g_compass_place.top = map.bottom;
                    g_compass_place.bottom = map.bottom + tall;
                    break;
                case 1:
                    g_compass_place.bottom = map.top;
                    g_compass_place.top = map.top - tall;
                    break;
                case 2:
                    g_compass_place.left = map.right;
                    g_compass_place.right = map.right + wide;
                    break;
                case 3:
                    g_compass_place.right = map.left;
                    g_compass_place.left = map.left - wide;
                    break;
                }
            }
        }
    }
    View *shown = view_by_index(index);
    move_mission_button(index == 0,
                        g_camera_records.elements[shown->cameras[shown->camera_index]->record_index].level_index);
}

// The map's window, and the map in the middle of it
extern "C" int make_map_window()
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
        window = window->construct_made(
            (g_panels_shown.bits & 0x40) << 22 | 0x400001,
            map_window_place(g_panels_shown.bits & 0x40, &upright_slide, &to, &from).at(), look);
    } else
        window = 0;
    take_called(g_map_window, window);
    g_map_window->set_slide(upright_slide, to, from);
    g_map_window->set_procedure(menu_page_procedure, 0, 0, 0);
    const RECT &inside = g_map_window->inner_place();
    rect.left = inside.left + (inside.right - map_size_in(inside) - inside.left) / 2;
    rect.right = map_size_in(inside) + rect.left;
    rect.top = inside.top + (inside.bottom - map_size_in(inside) - inside.top) / 2;
    rect.bottom = map_size_in(inside) + rect.top;
    MapScroller *map = (MapScroller *)allocate_cleared(sizeof *map);
    if (map) {
        map->construct();
        map->map_image = 0;
        set_vftable(map, &MapScroller::vftable);
    }
    map->make_map_scroller(&rect, g_map_window);
    put_window_above(g_map_window, g_second_view_line);
    return 1;
}

// The panel of what's selected, with its tabs
extern "C" int make_selection_panel()
{
    if (g_selection_panel)
        g_selection_panel->close(-1);
    int upright_slide, to, from;
    SelectionPanel *panel = (SelectionPanel *)allocate_cleared(sizeof *panel);
    if (panel) {
        Look *look = g_looks[35];
        panel = panel->construct(
            (g_panels_shown.bits & 0x10) << 24 | 0x400001,
            selection_panel_place(g_panels_shown.bits & 0x10, g_panels_shown.bits & 0x10000, &upright_slide,
                                  &to,
                          &from).at(),
            look);
    } else
        panel = 0;
    take_window(g_selection_panel, (Dialog *)panel);
    g_selection_panel->set_slide(upright_slide, to, from);
    g_selection_panel->set_procedure(menu_page_procedure, 0, 0, 0);
    TabControl *tabs = (TabControl *)allocate_cleared(sizeof *tabs);
    tabs = tabs ? tabs->construct() : 0;
    tabs->make_tabs(0x90000000, TEMPORARY(g_selection_panel->inner_place()), g_selection_panel, 0x210d, 0);
    put_below(g_selection_panel, g_top_bar);
    return menu_page_procedure(g_selection_panel, 0x110, 0, 1);
}

// The panel of what the buildings do
extern "C" int make_production_panel()
{
    if (g_production_panel)
        g_production_panel->close(-1);
    ProductionPanel *panel = (ProductionPanel *)allocate_cleared(sizeof *panel);
    take_window(g_production_panel, panel ? panel->construct() : 0);
    int upright_slide, to, from;
    Look *look = g_looks[35];
    g_production_panel->make_dialog((g_panels_shown.bits & 0x20) << 23 | 0x400001,
                                    production_panel_place(g_panels_shown.bits & 0x20, g_panels_shown.bits
                                                           & 0x20000,
                                             &upright_slide, &to, &from).at(),
                                    look);
    g_production_panel->set_slide(upright_slide, to, from);
    g_production_panel->set_procedure(production_panel_message, 0, 0, 0);
    put_window_above(g_production_panel, g_second_view_line);
    return menu_page_procedure(g_production_panel, 0x110, 0, 2);
}

// The lines between the views, with the buttons that swap two of them
extern "C" int make_view_lines()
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
    take_window(g_first_view_line, new_bar(&line, look));
    g_first_view_line->set_procedure(menu_page_procedure, 0, 0, 0);
    take_window(g_second_view_line, new_bar(&other, other_look));
    g_second_view_line->set_procedure(menu_page_procedure, 0, 0, 0);
    line.left += (line.right - line.left - grip->width) / 2;
    line.right = grip->width + line.left;
    line.top += (line.bottom - line.top - grip->height) / 2;
    line.bottom = grip->height + line.top;
    MessageText *image = new_line();
    image->make_byte_text(g_empty_text, 0x90000001, &line, g_first_view_line, -1, grip);
    line.right = swap->width + line.left;
    line.bottom = swap->height + line.top;
    new_button()->make_button(g_empty_text, 0x90000000, &line, g_first_view_line, 0x2109, swap);
    new_button()->make_button(g_empty_text, 0x90000000, &line, g_first_view_line, 0x210a, swap);
    other.right = across->width + other.left;
    other.bottom = across->height + other.top;
    new_button()->make_button(g_empty_text, 0x90000000, &between, g_second_view_line, 0x2108, across);
    return 1;
}

// The messages' window: its place, and whether it's above them
extern "C" Place __stdcall message_window_place(int *above)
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
                left = width(g_map_window->screen_place);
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
extern "C" int make_message_window()
{
    RECT rect;
    rect.left = 0;
    rect.top = 0;
    rect.right = 0;
    rect.bottom = 0;
    g_message_texts.set_size_called(0, -1, 1);
    WideText none;
    none.init();
    g_last_message.ref(&none);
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
        window = window->construct_made(0x10400001, message_window_place(&above).at(), look);
    }
    take_called(g_text_panel, window);
    rect = g_text_panel->screen_place;
    rect.bottom = g_looks[50]->found_font_first(0)->line() + rect.top;
    rect.right = wide / 5 + rect.left;
    MessageText *line = new_line();
    line->make_byte_text(g_empty_text, 0x90800000, &rect, g_text_panel, 0x2110, g_looks[50]);
    line->control_flags |= 0x400000;
    rect.left = rect.right;
    rect.right += wide / 5;
    line = new_line();
    line->make_byte_text(g_empty_text, 0x90800000, &rect, g_text_panel, 0x2111, g_looks[50]);
    line->control_flags |= 0x400000;
    rect.left = rect.right;
    rect.right += wide * 3 / 5;
    line = new_line();
    line->make_byte_text(g_empty_text, 0x90800000, &rect, g_text_panel, 0x2112, g_looks[50]);
    line->control_flags |= 0x400000;
    g_text_panel->set_procedure(menu_page_procedure, 0, 1, 0);
    if (g_interface)
        g_interface->forget_shown_status();
    return 1;
}

// A button of the bar pressed or not, as what it shows is there or not
static __forceinline void press(int id, int pressed)
{
    if ((((Button *)g_top_bar->control(id))->is_checked() != 0) != (pressed != 0))
        ((Button *)g_top_bar->control(id))->set_checked(pressed);
}

// The map shown or not. The panels slide one after the other: what's in the
// way goes first (panel_message goes on)
extern "C" void __stdcall show_map(int shown)
{
    if (g_panels_shown.bits & 0x40 && shown)
        return;
    if (!(g_panels_shown.bits & 0x40) && !shown)
        return;
    if (g_map_window->style & 0x20 && !(g_selection_panel->dialog_flags & 0xff000000)
        && (!(g_selection_panel->style & 0x10000000) || !(g_production_panel->dialog_flags & 0xff000000))) {
        if (g_selection_panel->style & 0x10000000) {
            if (g_production_panel->style & 0x10000000)
                g_production_panel->set_shown(0);
            else
                g_selection_panel->set_shown(0);
        } else
            g_map_window->set_shown(shown ? 5 : 0);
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
        make_selection_panel();
        g_panels_shown.bits = bits;
    }
}

// The panel, the same way
extern "C" void __stdcall show_selection_panel(int shown)
{
    if (g_panels_shown.bits & 0x10 && shown)
        return;
    if (!(g_panels_shown.bits & 0x10) && !shown)
        return;
    if (g_selection_panel->style & 0x20 && !(g_map_window->dialog_flags & 0xff000000)
        && !(g_production_panel->dialog_flags & 0xff000000)) {
        if (g_production_panel->style & 0x10000000)
            g_production_panel->set_shown(0);
        else {
            if (!(g_selection_panel->dialog_flags & 0xff000000) && !(g_selection_panel->style & 0x10000000))
                place_panel(g_map_window->style & 0x10000000);
            g_selection_panel->set_shown(shown ? 5 : 0);
        }
    }
    if (shown)
        g_panels_shown.bits |= 0x10;
    else
        g_panels_shown.bits &= ~0x10;
    press(0x2101, shown);
    if (g_game_state == GAME_EDITOR)
        ((MapEditor *)g_interface)->show_preview(shown);
}

static __forceinline void set_shown(View *view)
{
    int shown = g_panels_shown.bits & 0x80 && !(g_panels_shown.bits & 0xc0000000) ? 1 : 0;
    view->is_shown = shown;
    set_view_shown(view->view_number, shown);
}

// The second and the third view shown or not
extern "C" void __stdcall show_other_views(int shown)
{
    g_panels_shown.bits ^= ((shown ? 0x80 : 0) ^ g_panels_shown.bits) & 0x80;
    int show = shown ? 5 : 0;
    g_first_view_line->set_shown(show);
    g_second_view_line->set_shown(show);
    place_views();
    set_shown(g_views[1]);
    set_shown(g_views[2]);
    if (!shown)
        use_view(g_views[0]->view_number);
    place_view_corner(g_view_index);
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
        camera->name.buffer = 0;
        camera->name.init();
        set_vftable(camera, &Camera::vftable);
        camera->set_up(shown, g_empty_text);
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
    int move = g_cameras.count - (index + 1);
    if (g_cameras.elements[index])
        g_cameras.elements[index]->release_reference();
    if (move)
        memcpy(&g_cameras.elements[index], &g_cameras.elements[index + 1],
               move * sizeof *g_cameras.elements);
    g_cameras.count--;
}

// Two views' cameras exchanged
extern "C" void __stdcall swap_views(int one, int other_view)
{
    if (one < 0 || one >= 3 || other_view < 0 || other_view >= 3)
        return;
    int level = level_index(view_level(g_views[one]));
    int other = level_index(view_level(g_views[other_view]));
    Camera *held = 0;
    for (int i = 0; i < 4; i++) {
        assign_camera(held, camera_of(g_views[one], i));
        g_views[one]->set_camera(camera_of(g_views[other_view], i), i == other, -1);
        g_views[other_view]->set_camera(held, i == level, -1);
    }
    Level *current = current_view_level();
    if (current_view())
        bring_view_to(current, current_view(), 1);
    show_level_name();
    if (held)
        held->less();
}

// The current view brought to the next level there is
extern "C" void show_next_level()
{
    Level *level = view_level(g_views[g_view_index]);
    do {
        int index = level_index(level) + 1;
        for (; index <= level_index(level) + 4; index++)
            if (g_levels[index % 4])
                break;
        level = g_levels[index % 4];
    } while (!(open_level_bits() & 1 << level_index(level)));
    if (level != view_level(g_views[g_view_index]))
        bring_view_to(level, current_view(), 0);
}

// A view brought to a level: 0 if there's none like it to see
extern "C" int __stdcall bring_view_to(Level *level, View *view, int again)
{
    if (!(open_level_bits() & 1 << level_index(level)))
        return 0;
    if (view_level(view) == level && !again)
        return 1;
    view->set_camera(camera_of(view, level_index(level)), 1, -1);
    if (view->view_number == g_view_index) {
        int index = level_index(level);
        Player *player = g_interface->get_part()->player;
        g_interface->show_part(player->part_in(index));
        show_level_name();
    }
    return show_surface_or_tunnels(
        g_camera_records.elements[camera_of(view, -1)->record_index].layer == 0, view, 0);
}

// A view's camera brought to the surface or to the tunnels
extern "C" int __stdcall show_surface_or_tunnels(int surface, View *view, int)
{
    if (g_game_state == GAME_EDITOR)
        ((MapEditor *)g_interface)->view_changes();
    move_camera(camera_of(view, -1)->record_index, -1, -1, -1, surface == 0, 1);
    if (view->view_number == g_view_index) {
        ((Button *)g_top_bar->control(0x2105))->set_checked(surface == 0);
        Level *level = view_level(view);
        if (surface)
            level->map_bits = level->map_bits & ~0x45 | 0x2a;
        else
            level->map_bits = level->map_bits & ~0x2a | 0x45;
        if (g_map_level == level)
            redraw_whole_map();
    }
    return 1;
}

// The level's name on the bar, in a tip too if there isn't room
extern "C" void show_level_name()
{
    WideText name;
    name.init();
    if (g_top_bar) {
        Level *level = view_level(current_view());
        look_up_text(&name, level->name_key.buffer->text);
        g_top_bar->set_wide_text(0x2104, &name);
        if (((Control *)g_top_bar->control(0x2104))->tip) {
            ((Control *)g_top_bar->control(0x2104))->tip->close_tip();
            ((Control *)g_top_bar->control(0x2104))->set_tip(0);
        }
        Look *look
            = g_top_bar->control(0x2104)->look;
        SIZE size = measure_text(name.buffer->text, 0, first_font(look), -1, 0);
        if (size.cx > width(g_top_bar->control(0x2104)->inner_place()) && g_controls_have_tips) {
            ControlTip *tip = (ControlTip *)allocate_cleared(sizeof *tip);
            tip = tip ? tip->construct() : 0;
            tip->make_for_control(name.buffer->text,
                                  (Control *)g_top_bar->control(0x2104), 1, 0, 0);
            ((Control *)g_top_bar->control(0x2104))->set_tip(tip);
            tip->control = g_top_bar;
        }
        show_level_on_map(level);
        if (g_interface && g_game_state != GAME_EDITOR)
            g_interface->refresh_money();
    }
    name.release();
}

// The views' levels and what's shown, as a saved game has them
extern "C" int __stdcall read_views(Stream *stream)
{
    read_camera_records(stream);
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
    show_map(map);
    show_selection_panel(panel);
    show_other_views(views);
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

extern "C" int __stdcall write_views(Stream *stream)
{
    write_camera_records(stream);
    int value;
    for (int i = 0; i < 3; i++) {
        value = -1;
        if (view_by_index(i) && camera_of(view_by_index(i), -1))
            value = g_camera_records.elements[camera_of(view_by_index(i), -1)->record_index].level_index;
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
extern "C" int __stdcall close_screen_windows(int keep)
{
    if (!(keep & 2)) {
        if (g_map_window) {
            g_map_window->set_slide(0, 0, 0);
            close(g_map_window);
        }
        if (g_selection_panel) {
            g_selection_panel->set_slide(0, 0, 0);
            close(g_selection_panel);
        }
        if (g_production_panel) {
            g_production_panel->set_slide(0, 0, 0);
            close((Dialog *&)g_production_panel);
        }
        if (g_top_bar)
            close(g_top_bar);
        if (g_first_view_line)
            close(g_first_view_line);
        if (g_second_view_line)
            close_inline(g_second_view_line);
        if (DAT_00a5e3e4)
            close_inline(DAT_00a5e3e4);
        if (g_text_panel) {
            close_inline(g_text_panel);
            g_message_texts.set_size_called(0, -1, 1);
        }
    }
    if (!(keep & 1)) {
        if (g_main_menu_window)
            close_inline(g_main_menu_window);
        if (g_main_menu_dialog)
            close_inline(g_main_menu_dialog);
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
extern "C" int __stdcall panel_message(Dialog *window, unsigned message, int id, int param)
{
    switch (message) {
    case 0x113:
        if (g_last_slide_frame != g_frame_count) {
            default_dialog_procedure(g_map_window, 0x113, id, param);
            RECT place = g_selection_panel->rect();
            default_dialog_procedure(g_selection_panel, 0x113, id, param);
            int moved = !same_place(place, g_selection_panel->screen_place);
            place = g_production_panel->rect();
            default_dialog_procedure(g_production_panel, 0x113, id, param);
            if ((moved || !same_place(place, g_production_panel->screen_place))
                && !(g_panels_shown.bits & 0xc0000000)) {
                place_view_lines();
                place_views();
            }
            g_last_slide_frame = g_frame_count;
        }
        return 1;
    case 0x14:
        break;
    default:
        return 0;
    }
    if (window == g_map_window) {
        if ((window->style >> 22 & 0x40) != (g_panels_shown.bits & 0x40))
            window->set_shown(g_panels_shown.bits & 0x40 ? 5 : 0);
        else if (!(g_production_panel->dialog_flags & 0xff000000)) {
            place_panel(SHOWN(g_map_window));
            if (SHOWN(g_production_panel)) {
                if ((g_selection_panel->style >> 24 & 0x10) != (g_panels_shown.bits & 0x10))
                    g_production_panel->set_shown(0);
            } else if ((g_selection_panel->style >> 24 & 0x10) != (g_panels_shown.bits & 0x10))
                g_selection_panel->set_shown(g_panels_shown.bits & 0x10 ? 5 : 0);
            else
                panel_message(g_selection_panel, 0x14, id, param);
        }
        place_view_corner(g_view_index);
        if (!(g_panels_shown.bits & 0x40) && g_focus_window == g_map_window)
            take_called(g_focus_window, (Dialog *)0);
    }
    if (window == g_selection_panel) {
        if ((g_map_window->style >> 22 & 0x40) != (g_panels_shown.bits & 0x40)) {
            if (SHOWN(g_selection_panel))
                g_selection_panel->set_shown(0);
            else
                g_map_window->set_shown(g_panels_shown.bits & 0x40 ? 5 : 0);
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
                make_production_panel();
                g_panels_shown.bits = bits;
            }
            if ((g_production_panel->style >> 23 & 0x20) != (g_panels_shown.bits & 0x20))
                g_production_panel->set_shown(g_panels_shown.bits & 0x20 ? 5 : 0);
            else
                panel_message(g_production_panel, 0x14, id, param);
        }
        if (!(g_panels_shown.bits & 0x10) && g_focus_window == g_selection_panel)
            take_called(g_focus_window, (Dialog *)0);
    }
    if (window == g_production_panel) {
        if (!(g_map_window->dialog_flags & 0xff000000) && SHOWN(g_selection_panel)
            && (g_map_window->style >> 22 & 0x40) != (g_panels_shown.bits & 0x40)) {
            if (SHOWN(g_production_panel))
                g_production_panel->set_shown(0);
            else
                g_selection_panel->set_shown(0);
        } else if (!(g_map_window->dialog_flags & 0xff000000)
                   && (g_selection_panel->style >> 24 & 0x10) != (g_panels_shown.bits & 0x10)) {
            if (SHOWN(g_production_panel))
                g_production_panel->set_shown(0);
            else {
                if (!SHOWN(g_selection_panel))
                    place_panel(g_panels_shown.bits & 0x40);
                g_selection_panel->set_shown(g_panels_shown.bits & 0x10 ? 5 : 0);
            }
        }
        if (!(g_panels_shown.bits & 0x20) && g_focus_window == g_production_panel)
            take_window(g_focus_window, (Dialog *)0);
    }
    if (g_text_panel) {
        RECT place = message_window_place(&param);  // it's no longer needed
        RECT now = g_text_panel->inner_place();
        if (place.left != now.left || place.top != now.top)
            g_text_panel->move_to(place.left, place.top, -1);
    }
    return 0;
}

// A text the console's or the scripts' have, in the messages' window: for good, or
// only until the next with once set
extern "C" int __stdcall show_lasting_text(const WCHAR *text, int lasting)
{
    WideText shown;
    shown.init();
    Control *line
        = g_text_panel ? (Control *)g_text_panel->control(0x2112) : 0;
    int change = 1;
    if (!line) {
        shown.release();
        return 0;
    }
    WaitForSingleObject(g_messages_semaphore, INFINITE);
    if (lasting) {
        // One of the others' over it stays
        line->get_text(&shown);
        const WCHAR *last = g_last_message.buffer->text;
        if (lstrlenW(last) == shown.buffer->length && !wcscmp(shown.buffer->text, last))
            shown.assign(text);
        else
            change = 0;
        g_last_message.assign(text);
    } else if (text && wcslen(text))
        shown.assign(text);
    else
        shown.ref(&g_last_message);
    if (change)
        line->set_text(&shown);
    ReleaseSemaphore(g_messages_semaphore, 1, 0);
    shown.release();
    return 1;
}

// A level's cameras for the views, when it's the first or another there is
extern "C" void __stdcall make_level_cameras(Level *level)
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
            g_views[i]->set_camera(camera, 0, -1);
            camera->less();
        }
    }
    if (g_view_layout < 4) {
        place_views();
        show_level_name();
    }
}

// The cameras of a level that goes: its views show another, or go too
extern "C" void __stdcall level_closed_in_views(Level *level)
{
    for (int i = 0; i < g_cameras.count; i++)
        if (g_levels[g_camera_records.elements[g_cameras.elements[i]->record_index].level_index] == level)
            remove_camera(i);
    for (int view = 0; view < 3; view++) {
        if (g_views[view] && view_level(g_views[view]) == level) {
            int other = 0;
            for (; other < 4; other++)
                if (g_levels[other] && g_levels[other] != level
                    && open_level_bits() & 1 << other)
                    break;
            if (other < 4) {
                if (g_levels[other] && view >= -1 && view < 3 && view_by_index(view))
                    bring_view_to(g_levels[other], view_by_index(view), 0);
                g_views[view]->set_camera(0, 0, level_index(level));
            } else {
                if (g_views[view])
                    g_views[view]->deleting_destructor(1);
                g_views[view] = 0;
            }
        } else if (g_views[view])
            g_views[view]->set_camera(0, 0, level_index(level));
    }
    if (!g_views[0]) {
        g_view_index = -1;
        if (g_drawn_views.elements) {
            deallocate(g_drawn_views.elements);
            g_drawn_views.elements = 0;
        }
        g_drawn_views.room = 0;
        g_drawn_views.count = 0;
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
extern "C" void __stdcall set_up_views(int state, int make)
{
    ByteText scheme;
    scheme.init();
    drop_view(g_views[0]);
    drop_view(g_views[1]);
    drop_view(g_views[2]);
    g_view_index = -1;
    g_drawn_views.set_size(0, -1, 1);
    g_message_answer = -1;
    if (state < 4) {
        g_cameras_move = 1;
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
            if (g_levels[second] && open_level_bits() & 1 << second) {
                view = new_view();
                g_views[1] = view ? view->construct(1, cameras[1], second, 1, 1) : 0;
            } else {
                view = new_view();
                g_views[1] = view ? view->construct(1, cameras[1], first,
                                                    g_panels_shown.bits >> 7 & 1, 0)
                                       : 0;
            }
            if (g_levels[third] && open_level_bits() & 1 << third) {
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
        use_view(g_views[0]->view_number);
        // The scheme of the side's
        scheme.assign(g_look_scheme.buffer->text);
    } else {
        ((WindowArray<Dialog> &)g_cameras).set_size_called(0, -1, 1);
        g_cameras_move = 0;
        char text[256];
        unsigned length = LoadStringA(g_instance, 0x160a, text, 255);
        assign_text(scheme, text, length);
        g_panels_shown.bits &= 0x3fffffff;
        if (g_panels_shown.bits >> 8 & 0xff && g_ended_player_count > 0)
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
        if (g_view_layout == 3)
            g_panels_shown.bits &= ~0xff00;
    }
    g_view_layout = state;
    g_told_index = 0;
    if (make)
        make_game_screen(g_screen_width, g_screen_height, scheme.buffer->text, 0);
    else
        close_screen_windows(0);
    scheme.release();
}

// --- the interface itself ----------------------------------------------------------------

static __forceinline void open_file(ByteText &path, int kind, const char *name)
{
    resource_name(&path, kind, g_empty_text, name);
}

// The screen for a size, made again: its cursors, its looks, its buttons and
// its fonts from the files a scheme's file names, unless it's the scheme there is
extern "C" int __stdcall make_game_screen(int width, int height, const char *scheme, int keep)
{
    g_panels_shown.bits &= ~0x1800000;
    g_screen_width = width;
    g_screen_height = height;
    if (g_view_layout > 4)
        return 1;
    close_screen_windows(0);
    hide_progress_out_of_line();
    if (!g_scheme_name.is(scheme)) {
        g_scheme_name.assign(scheme);
        IndexedFile file;
        ByteText path;
        open_file(path, 0x1603, scheme);
        file.construct_opened(path.buffer->text, 1);
        path.release();
        char line[260];
        file.read_source_line(line, sizeof line, 4, 0);
        open_file(path, 0x1602, line);
        open_looks_file(path.buffer->text);
        path.release();
        file.read_source_line(line, sizeof line, 4, 0);
        open_file(path, 0x1606, line);
        load_cursors(path.buffer->text);
        path.release();
        file.read_source_line(line, sizeof line, 4, 0);
        open_file(path, 0x1606, line);
        Texture *texture = find_texture(path.buffer->text);
        if (g_compass_texture)
            g_compass_texture->release_reference();
        g_compass_texture = texture;
        path.release();
        file.destruct_called();
    }
    // The mouse in the middle, the first time
    if (g_is_first_screen) {
        g_is_first_screen = 0;
        g_mouse_wheel = 0;
        g_mouse_position = g_screen_width / 2 << 3;
        g_mouse_position_y = g_screen_height / 2 << 3;
    }
    g_mouse_scale = (float)width * DAT_0075a160;
    close_mission_window_state();
    if (keep)
        return 1;
    if (g_view_layout == 4) {
        if (g_panels_shown.bits & 0x100000)
            return show_menu_page(-1);
        if (g_panels_shown.bits & 0x200000)
            return show_menu_page(-2);
        return show_menu_page(g_panels_shown.bits >> 8 & 0xff);
    }
    close_screen_windows(1);
    if (!make_view_lines() || !make_top_bar() || !make_map_window() || !make_selection_panel()
        || !make_production_panel()
        || !make_message_window())
        return 0;
    if (g_game_state == GAME_EDITOR)
        g_interface->screen_size_changed();
    place_view_lines();
    place_views();
    View *view = g_views[1];
    view->is_shown = g_panels_shown.bits >> 7 & 1;
    set_view_shown(view->view_number, view->is_shown);
    view = g_views[2];
    view->is_shown = g_panels_shown.bits >> 7 & 1;
    set_view_shown(view->view_number, view->is_shown);
    give_keys_to(0, 0);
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

extern "C" void forget_game_screen()
{
    g_right_pressed_tile.z = 0xfffe;
    g_middle_pressed_tile.z = 0xfffe;
    g_left_pressed_tile.z = 0xfffe;
    g_view_layout = 5;
    if (DAT_00a5e3e4)
        DAT_00a5e3e4->release_reference();
    DAT_00a5e3e4 = 0;
    Dialog *old = g_text_panel;
    g_text_panel = 0;
    if (old && --old->references == 0)
        old->deleting_destructor(1);
    share(g_second_view_line, g_text_panel);
    share(g_first_view_line, g_second_view_line);
    share((Dialog *&)g_production_panel, g_first_view_line);
    share(g_selection_panel, g_production_panel);
    share(g_map_window, g_selection_panel);
    share(g_top_bar, g_map_window);
    g_message_answer = -1;
    g_menu_question_answer = -1;
    if (g_compass_texture)
        g_compass_texture->release_reference();
    g_compass_texture = 0;
    g_message_texts.set_size_called(0, -1, 1);
    g_panels_shown.bits &= ~0x1800000;
    if (g_turn_flags & 0x400000)
        g_panels_shown.bits |= 0x8f00;
    g_cameras_move = 0;
    g_view_index = -1;
    g_drawn_views.set_size(0, -1, 1);
    g_camera_records.set_size(0, -1, 1);
    g_messages_semaphore = CreateSemaphoreA(0, 1, 1, 0);
    clear_focus_window();
}

// And as it ends
extern "C" void end_interface()
{
    g_panels_shown.bits &= ~0x1800000;
    drop_view(g_views[0]);
    drop_view(g_views[1]);
    drop_view(g_views[2]);
    g_view_index = -1;
    g_drawn_views.set_size(0, -1, 1);
    close_screen_windows(0);
    if (g_compass_texture)
        g_compass_texture->release_reference();
    g_compass_texture = 0;
    if (g_messages_semaphore) {
        HANDLE semaphore = g_messages_semaphore;
        g_messages_semaphore = 0;
        CloseHandle(semaphore);
    }
    ByteText none;
    none.init();
    g_scheme_name.ref(&none);
    none.release();
    close_all_windows();
}

// The object the program holds it by (vtable InterfaceHolder)
InterfaceHolder *InterfaceHolder::construct()
{
    set_vftable(this, &vftable);
    forget_game_screen();
    return this;
}

InterfaceHolder *InterfaceHolder::deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    end_interface();
    if (flags & 1)
        deallocate(this);
    return this;
}

void InterfaceHolder::destruct()
{
    set_vftable(this, &vftable);
    end_interface();
}

// The console's GameInterface.Create and .Ground
extern "C" void __stdcall create_game_screen(const char *scheme)
{
    make_game_screen(g_screen_width, g_screen_height, scheme, 0);
}

extern "C" void __stdcall show_surface(int surface)
{
    if (current_view())
        show_surface_or_tunnels(surface, current_view(), 0);
}

// --- the mouse and the keys ----------------------------------------------------------------

// The view at a point with no window over it, or -1
static __forceinline int view_at(int x, int y)
{
    int i;
    for (i = 2; i >= 0; i--) {
        if (g_views[i] && g_views[i]->is_shown) {
            POINT point = { x, y };
            if (PtInRect((const RECT *)&g_views[i]->left, point))
                break;
        }
    }
    if (i >= 0 && window_at(x, y))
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

// What a key turns, tilts and zooms a view by in a frame; and what isn't done
// in one that isn't counted
#ifdef PORT
bool moon_mission_window_ticks();       // src/missionwindow.cpp
#define KEY_STEP (g_key_scroll_speed * moon_frame_share)
#define IF_COUNTED(call) (!moon_is_between && call)

static void keep_mouse_on_screen()
{
    g_mouse_position = max(0, min(g_mouse_position, g_screen_width * 8));
    g_mouse_position_y = max(0, min(g_mouse_position_y, g_screen_height * 8));
}
#else
#define KEY_STEP g_key_scroll_speed
#define IF_COUNTED(call) call
#endif

// A frame gone by: the mouse and the commands' keys move, turn and zoom the
// views' cameras. The mouse stays where it was while it turns one
extern "C" void __stdcall tick_view_controls(int ticks)
{
#ifdef PORT
    if (moon_is_between && moon_mission_window_ticks()) {
        // (what turns the globe is taken off the mouse's way in the counted ones)
        if (!(g_mouse_buttons & MK_RBUTTON))
            tick_input(ticks);
        keep_mouse_on_screen();
        return;
    }
#endif
    tick_input(ticks);
    int wheel = g_mouse_wheel;
    BYTE buttons = g_mouse_buttons;
    int x = g_mouse_position / 8;
    int y = g_mouse_position_y / 8;
    g_view_cursor = 0x24;
    if (IF_COUNTED(tick_mission_window())) {
#ifdef PORT
        if (moon_is_smooth()) {
            keep_mouse_on_screen();
            tick_windows(ticks);
            return;
        }
#endif
        int column = g_mouse_position / 8;
        int row = g_mouse_position_y / 8;
        if (column < 0)
            column = 0;
        if (column >= g_screen_width)
            column = g_screen_width;
        if (row < 0)
            row = 0;
        if (row >= g_screen_height)
            row = g_screen_height;
        g_mouse_position = column * 8;
        g_mouse_position_y = row * 8;
        tick_windows(ticks);
        return;
    }
    if (g_view_layout < 4 && !(g_panels_shown.bits & 0xc0000000) && ~g_panels_shown.bits >> 24 & 1) {
        int from_x, from_y;
        if (mouse_dragged(2, &from_x, &from_y)) {
            int view = view_at(from_x, from_y);
            if (view >= 0) {
                turn_view(view, (x - from_x) * (1.0f / 30));
                if (x != from_x) {
                    x = from_x;
                    g_view_cursor = 3;
                }
                if (buttons & 1) {
                    change_view_distance(view, (y - from_y) * (1.0f / 30));
                    y = from_y;
                    tilt_view(view, 0);
                } else {
                    change_view_distance(view, 0);
                    tilt_view(view, (y - from_y) * (1.0f / 30));
                    y = from_y;
                }
            }
        }
        if (mouse_dragged(0x10, &from_x, &from_y)) {
            int view = view_at(from_x, from_y);
            if (view >= 0) {
                tilt_view(view, 0);
                change_view_distance(view, (y - from_y) * (1.0f / 30));
                y = from_y;
            }
        }
    }
    KeptFloat across = at_edge(x, g_screen_width);
    KeptFloat down = at_edge(y, g_screen_height);
    if (g_view_layout < 4 && !(g_panels_shown.bits & 0xc0000000) && g_view_index >= 0) {
        if (size_of(across) >= 1.0f || size_of(down) >= 1.0f) {
            if (~g_panels_shown.bits >> 24 & 1) {
                down *= g_edge_scroll_speed;
                across *= g_edge_scroll_speed;
            } else {
                down = 0;
                across = 0;
            }
        } else if (~g_panels_shown.bits >> 24 & 1) {
            across = is_command_key_down(0x8b) ? -g_key_scroll_speed : is_command_key_down(0x8c)
                ? g_key_scroll_speed : 0;
            down = is_command_key_down(0x8d) ? -g_key_scroll_speed : is_command_key_down(0x8e)
                ? g_key_scroll_speed : 0;
        } else {
            across = 0;
            down = 0;
        }
        scroll_view(g_view_index, across, down);
        for (int i = 0; i < 3; i++)
            if (g_views[i] && g_views[i]->view_number != g_view_index)
                scroll_view(i, 0, 0);
        if (~g_panels_shown.bits >> 24 & 1) {
            if (is_command_key_down(0x8f))
                change_view_distance(g_view_index, -KEY_STEP);
            else if (is_command_key_down(0x90))
                change_view_distance(g_view_index, KEY_STEP);
            else if (is_command_key_down(0x91))
                tilt_view(g_view_index, -KEY_STEP);
            else if (is_command_key_down(0x92))
                tilt_view(g_view_index, KEY_STEP);
            else if (is_command_key_down(0x93))
                turn_view(g_view_index, -KEY_STEP);
            else if (is_command_key_down(0x94))
                turn_view(g_view_index, KEY_STEP);
        }
    }
#ifdef PORT
    // Eighths of a pixel are kept: the more often the mouse is read, the more
    // of its way they are
    if (!moon_is_smooth() || y != g_mouse_position_y / 8)
        g_mouse_position_y = y * 8;
    if (!moon_is_smooth() || x != g_mouse_position / 8)
        g_mouse_position = x * 8;
    g_mouse_wheel = wheel;
    if (moon_is_between)
        return;                         // what follows goes by the counted frames
#else
    g_mouse_position_y = y * 8;
    g_mouse_position = x * 8;
    g_mouse_wheel = wheel;
#endif
    if ((unsigned)g_frame_count % g_message_ticks == 0)
        drop_oldest_message();
    if (g_menu_music_ticks && --g_menu_music_ticks == 0)
        play_race_music(0);
    if (g_game_state < GAME_NONE && is_paused() && (unsigned)g_frame_count % 11 == 0)
        update_map(0);
    tick_windows(ticks);
}

// Where the mouse is on the map, made the first time (0xffff over none)
static __forceinline const Position &mouse_tile()
{
    if (!(g_mouse_tile_guard & 1)) {
        g_mouse_tile_guard |= 1;
        g_mouse_tile.clear();
        register_exit(end_mouse_tiles);
    }
    if (g_tile_under_mouse_x == -1) {
        g_mouse_tile.z = 0xffff;
    } else {
        g_mouse_tile.x = g_tile_under_mouse_x << 8;
        g_mouse_tile.y = g_tile_under_mouse_y << 8;
        g_mouse_tile.z = g_tile_under_mouse_layer << 13;
    }
    return g_mouse_tile;
}

// A line for the console, or for the other players, opened over the first view
extern "C" int open_console_line()
{
    RECT messages;
    messages.left = 0;
    messages.top = 0;
    messages.right = 0;
    messages.bottom = 0;
    RECT rect = *(RECT *)&g_views[0]->left;
    Window *tabs = g_selection_panel ? g_selection_panel->control(0x210d) : 0;
    const RECT &inside = tabs->inner_place();
    int wide = inside.top - g_looks[35]->width - inside.bottom + g_screen_width;
    int tall = first_font(g_looks[2])->line();
    rect.bottom -= 5;
    if ((g_panels_shown.bits & 3) == 1 && g_panels_shown.bits & 0x40 && !(g_panels_shown.bits & 4)) {
        const RECT &first = g_selection_panel->shown_place_called();
        rect.bottom = (g_map_window->shown_place_called().top > first.top
                       ? g_selection_panel->shown_place_called().top
                       : g_map_window->shown_place_called().top) - 5;
    }
    rect.top = rect.bottom - tall;
    rect.right = wide * 2 / 3 - 5 + rect.left;
    rect.left += 5;
    if ((g_panels_shown.bits & 3) == 2 && g_panels_shown.bits & 0x40 && g_panels_shown.bits & 4) {
        const RECT &first = g_selection_panel->shown_place_called();
        rect.left = (g_map_window->shown_place_called().right > first.right
                     ? g_map_window->shown_place_called().right
                     : g_selection_panel->shown_place_called().right) + 5;
    }
    if (g_text_panel)
        messages = g_text_panel->screen_place;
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
    line = line ? line->construct_made(0x10400001, &rect, g_looks[2]) : 0;
    line->set_procedure(console_line_procedure, 0, 1, 0);
    if (--line->references == 0)
        line->deleting_destructor(1);
    return 1;
}

// A message of the mouse's or of a key's: to the windows, or to the game when
// it's over a view and none of them keeps it. For a key, its number and the
// character, else the place and what the wheel turned
struct InputMessage {
    int key_or_x;
    int characters_or_y;
    int repeat_time_or_wheel;
};

extern "C" int __stdcall mouse_message(unsigned message, const InputMessage *event, BYTE keys)
{
    if (!(~g_panels_shown.bits & 0x800000))
        return 0;
    if (g_view_layout < 4 && current_view()) {
        if (get_view(-1))
            g_current_level = view_level(get_view(-1));
        else
            g_current_level = 0;
    }
    Dialog *focus = g_focus_window;
    int captured = g_focus_has_mouse;
    if (!focus && g_view_layout < 4) {
        if (message == 0x100
            && (view_at(g_mouse_position / 8, g_mouse_position_y / 8) >= 0 || g_view_index >= 0)) {
            if ((BYTE)event->key_or_x == 0x1c) {
                open_console_line();
                return 1;
            }
            if (!(~g_panels_shown.bits >> 24 & 1)
                || g_interface->interface_key_pressed(event->key_or_x, keys))
                return 1;
            g_window_key = event->key_or_x;
            return press_window_key(event->characters_or_y, keys);
        }
        if (message == 0x101) {
            if ((BYTE)event->key_or_x == 0xb7) {
                save_screen_picture();
                return 1;
            }
            if (g_interface->interface_key_released(event->key_or_x))
                return 1;
            g_window_key = event->key_or_x;
            return release_window_key(event->characters_or_y, keys);
        }
    } else {
        if (message == 0x100) {
            g_window_key = event->key_or_x;
            return press_window_key(event->characters_or_y, keys);
        }
        if (message == 0x101) {
            if ((BYTE)event->key_or_x == 0xb7) {
                save_screen_picture();
                return 1;
            }
            g_window_key = event->key_or_x;
            return release_window_key(event->characters_or_y, keys);
        }
    }
    if (g_view_layout < 4) {
        int view = view_at(event->key_or_x, event->characters_or_y);
        // A button pressed on a view is the game's until it's let go
        if (message == 0x202 && g_left_pressed_tile.z != 0xfffe)
            view = 3;
        else if (message == 0x208 && g_middle_pressed_tile.z != 0xfffe)
            view = 3;
        else if (message == 0x205 && g_right_pressed_tile.z != 0xfffe)
            view = 3;
        if (view >= 0 && (!focus || !captured)) {
            switch (message) {
            case 0x201:
                g_left_pressed_tile = mouse_tile();
                return g_interface->left_pressed_on_map(&g_left_pressed_tile, keys);
            case 0x202:
                g_interface->left_released_on_map(&mouse_tile(), keys);
                g_left_pressed_tile.z = 0xfffe;
                return 1;
            case 0x203:
                g_interface->double_clicked_on_map(&mouse_tile(), keys);
                return 1;
            case 0x204:
                g_right_pressed_tile = mouse_tile();
                g_interface->right_pressed_on_map(&g_right_pressed_tile, keys);
                return 1;
            case 0x205:
                g_interface->right_let_go_on_map(&g_right_pressed_tile, keys);
                g_right_pressed_tile.z = 0xfffe;
                return 1;
            case 0x207:
                g_middle_pressed_tile = mouse_tile();
                return 1;
            case 0x208:
                g_middle_pressed_tile.z = 0xfffe;
                return 1;
            case 0x20a:
                change_view_distance(view, (float)event->repeat_time_or_wheel
                                     / g_interface_wheel_zoom_factor);
                return 1;
            case 0x211:
                if (g_views[view]->view_number == g_view_index)
                    return g_interface->right_released_on_map(&mouse_tile(), keys);
                // Another view the current one, exchanged with the first if AutoFlip is on
                if (g_panels_shown.bits & 0x40000 && view) {
                    swap_views(0, view);
                    view = 0;
                }
                if (g_views[view]->view_number != g_view_index) {
                    use_view(g_views[view]->view_number);
                    place_view_corner(view);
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
        return send_left_press(event->key_or_x, event->characters_or_y, keys);
    case 0x202:
        return send_left_release(event->key_or_x, event->characters_or_y, keys);
    case 0x203:
        return send_double_click(event->key_or_x, event->characters_or_y, keys);
    case 0x204:
        return send_right_press(event->key_or_x, event->characters_or_y, keys);
    case 0x205:
        return send_right_release(event->key_or_x, event->characters_or_y, keys);
    case 0x206:
        return send_right_double_click(event->key_or_x, event->characters_or_y, keys);
    case 0x207:
        return send_middle_press(event->key_or_x, event->characters_or_y, keys);
    case 0x208:
        return send_middle_release(event->key_or_x, event->characters_or_y, keys);
    case 0x209:
        return send_middle_double_click(event->key_or_x, event->characters_or_y, keys);
    case 0x20a:
        return wheel_turned_at(event->key_or_x, event->characters_or_y, event->repeat_time_or_wheel, keys);
    case 0x210:
        return send_press_anywhere(event->key_or_x, event->characters_or_y, keys);
    case 0x211:
        return send_right_press_anywhere(event->key_or_x, event->characters_or_y, keys);
    case 0x212:
        return send_middle_press_anywhere(event->key_or_x, event->characters_or_y, keys);
    }
    return 1;
}

// --- the line for the console and the other players ----------------------------------------

// Whether a line can go to a player: another one, a person who's still in
static __forceinline int can_be_told(int player, WORD own)
{
    return player != own && g_players[player] && g_players[player]->control != PLAYER_COMPUTER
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
            if (1 << i & own_player->friends && can_be_told(i, own))
                *to |= 1 << i;
        return *to ? "translateChatToAllies" : 0;
    case 2:
        for (i = 0; i < 16; i++)
            if (1 << i & (own_player->neutrals | own_player->friends) && can_be_told(i, own))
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
extern "C" WideText *__stdcall choose_next_told(WideText *out, int *choice, WORD *to,
                                                int forward)
{
    WideText text;
    text.init();
    Player *own_player = g_interface->get_part()->player;
    WORD own = own_player->number_in_game;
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
    DWORD colour = g_player_name_colours[player->colour];
    WideText start;
    start.make(L"<0x%08x>");
    WideText joined;
    WideText format;
    const WideText::Buffer *whole =
        join_wide_text_and_characters(&format, join_wide_texts(&joined, &start, &user), L"<*>")->buffer;
    const WCHAR *name = player->name_characters();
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
    g_told_name.ref(choose_next_told(&made, &g_told_index, &g_told_players, forward));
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
    MessageText *label = new_line();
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
    line->make_edit(0x90000080, &rect, window, 0x2120, g_looks[50]);
    line->set_wrapped(1);
    window->set_focus_child(window->control(0x2120), 0);
    window->update();
}

// The line's window: made, the keys that choose whom it goes to in a game with
// others (up, down), and the line typed: sent, or a command of the console's
extern "C" int __stdcall console_line_procedure(Dialog *window, unsigned message, int id, int param)
{
    if (!(g_told_name_static & 1)) {
        g_told_name_static |= 1;
        g_told_name.init();
        register_exit(free_told);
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
            window->get_wide_text(0x2120, &text);
            window->close(-1);
            if (g_view_layout == 2) {
                WideText joined;
                WideText typed;
                const WideText *line = join_wide_texts(&joined, &g_told_name, &text);
                send_line_to_players(format_said_line(&typed, text.buffer->text, 1)->buffer->text,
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
