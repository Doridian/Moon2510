// The game's screen (src/views.h): its size and state, the views' place on
// it, the game's speed, and the level's map.
#include <windows.h>
#include "renderer.h"
#include "pages.h"
#include "game.h"
#include "view.h"
#include "views.h"
#include "dialogflags.h"

extern "C" int g_game_state;            // the game's state: 3 and up: no game is shown
extern "C" int g_ticks_a_second;        // ticks a second

extern "C" ScreenState g_panels_shown;
extern "C" int g_screen_width;          // the screen's size
extern "C" int g_screen_height;
extern "C" int g_view_layout;           // how the views share it: 4 for one that leaves the panels
                                        // room
extern "C" Dialog *g_focus_window;          // the window that has the keys, or 0
static Dialog *const g_null_object_interface = 0;  // the null one
extern "C" int g_message_answer;        // what a message's window was closed with: 6 for yes

extern "C" void __stdcall remove_shown_window(Window *window);      // taken off the screen
extern "C" void __stdcall set_tick_rate(int rate);  // the ticks a second set
extern "C" int __stdcall set_game_paused(int pause);  // the game stopped, or on again
extern "C" int __stdcall pause_network_game(int pause);  // the same in a network game
extern "C" int __stdcall set_view_shown(int view, int shown);   // told a view's shown or not
extern "C" int __stdcall use_view(int view);        // the current one
extern "C" void place_view_lines();     // the views' and the panels' places
extern "C" void place_views();
extern "C" int make_top_bar();          // the panels made
extern "C" int make_production_panel();
extern "C" int make_view_lines();
extern "C" int make_map_window();
extern "C" int make_selection_panel();
extern "C" int make_message_window();
extern "C" int __stdcall close_screen_windows(int keep);
extern "C" void __stdcall give_keys_to(Dialog *window, int mouse);      // the window with the keys

// The level's map
extern "C" int __stdcall clear_map_scroller(MapScroller *map);  // it's gone



#include "mapview.h"
#include "port.h"
#include "gamestate.h"
extern "C" int __stdcall right_clicked_on_small_map(int x, int y, int keys);

// A camera's record filled: the level, where it looks, the layer, and
// whether at once; -1 for what stays
extern "C" void __stdcall move_camera(int camera, int level, int x, int y, int layer, int at_once);

extern "C" void __stdcall set_screen_size(int width, int height)
{
    g_panels_shown.quits_after = 0;
    g_panels_shown.field_3_30 = 0;
    g_screen_width = width;
    g_screen_height = height;
}

// A view shown or not
static __forceinline void show_view(View *view, int shown)
{
    view->is_shown = shown;
    set_view_shown(view->view_number, shown);
}

// The screen made, for the bits below 4
static __forceinline int make_screen()
{
    if (!make_view_lines() || !make_top_bar() || !make_map_window() || !make_selection_panel()
        || !make_production_panel()
        || !make_message_window())
        return 0;
    if (g_game_state == GAME_EDITOR)
        g_interface->screen_size_changed();
    place_view_lines();
    place_views();
    show_view(g_views[1], g_panels_shown.bits >> 7 & 1);
    show_view(g_views[2], g_panels_shown.bits >> 7 & 1);
    give_keys_to(0, 0);
    return 1;
}

extern "C" void __stdcall set_panel_places(int bar_is_below, DWORD bits, int map_at_far_end)
{
    if (g_game_state < GAME_NONE) {
        g_panels_shown.bits ^= (((bar_is_below ? 8 : 0) | (map_at_far_end ? 4 : 0) | bits)
                                ^ g_panels_shown.bits) & 0xf;
        close_screen_windows(1);
        make_screen();
    } else
        g_panels_shown.bits ^= (((bar_is_below ? 8 : 0) | (map_at_far_end ? 4 : 0) | bits)
                                ^ g_panels_shown.bits) & 0xf;
}

extern "C" int __stdcall set_panel_layout(DWORD bits)
{
    g_panels_shown.bits ^= (g_panels_shown.bits ^ bits) & 0xf;
    close_screen_windows(1);
    return make_screen();
}

// The money's panel made again
extern "C" int make_top_bar_again()
{
    if (g_top_bar) {
        g_top_bar->close(-1);
        Dialog *none = 0;
        if (g_top_bar)
            g_top_bar->give_up();
        g_top_bar = none;
    }
    int made = make_top_bar();
    if (g_interface)
        g_interface->forget_shown_money();
    return made;
}

extern "C" void close_text_line_window()
{
    Dialog *window = g_focus_window;
    if (window && window->is_dialog() && window->control(0x2120))
        remove_shown_window(window);
}

extern "C" void __stdcall show_production_panel(int show)
{
    if (g_panels_shown.bits & 0x20 && show)
        return;
    if (!(g_panels_shown.bits & 0x20) && !show)
        return;
    if (g_production_panel->style & 0x20 && !(g_selection_panel->dialog_flags & DIALOG_SLIDING)) {
        // The panels placed for the one that takes the width, if it has changed
        if (!(g_production_panel->dialog_flags & DIALOG_SLIDING) && !(g_production_panel->style & WS_VISIBLE)) {
            if ((g_selection_panel->style & WS_VISIBLE && !(g_panels_shown.bits & 0x20000))
                || (!(g_selection_panel->style & WS_VISIBLE) && g_panels_shown.bits & 0x20000)) {
                DWORD bits;
                if (g_selection_panel->style & WS_VISIBLE)
                    bits = g_panels_shown.bits | 0x20000;
                else
                    bits = g_panels_shown.bits & ~0x20000;
                g_panels_shown.bits = bits & ~0x20;
                make_production_panel();
                g_panels_shown.bits = bits;
            }
        }
        g_production_panel->set_shown(show ? 5 : 0);
    }
    if (show)
        g_panels_shown.bits |= 0x20;
    else
        g_panels_shown.bits &= ~0x20;
}

// The views hidden, for a page of the whole screen, or shown again
extern "C" void __stdcall hide_views(int hide)
{
    if ((hide && g_panels_shown.bits & 0xc0000000) || (!hide && !(g_panels_shown.bits & 0xc0000000)))
        return;
    if (hide)
        g_panels_shown.bits |= (g_view_index + 1) << 30;
    show_view(g_views[0], !hide);
    show_view(g_views[1], g_panels_shown.bits & 0x80 && !hide ? 1 : 0);
    show_view(g_views[2], g_panels_shown.bits & 0x80 && !hide ? 1 : 0);
    if (!hide) {
        use_view(g_views[(g_panels_shown.bits >> 30) - 1]->view_number);
        g_panels_shown.bits &= 0x3fffffff;
        place_view_lines();
        place_views();
    }
}

extern "C" void __stdcall pause_game(int pause)
{
    if (g_game_state == GAME_CAMPAIGN || g_game_state == 1) {
        set_game_paused(pause);
        if (g_interface)
            g_interface->show_pause(pause, 0);
    }
}

extern "C" void __stdcall pause_and_show(int pause)
{
    pause_network_game(pause);
    if (g_interface)
        g_interface->show_pause(pause, 0);
}

// The middle of the view, or of the screen
extern "C" RECT __stdcall centred_in_view(const SIZE *size, int screen)
{
    RECT rect;
    if (!screen && g_view_layout == 4) {
        rect.left = (g_views[0]->right + g_views[0]->left - size->cx) / 2;
        rect.top = (g_views[0]->bottom + g_views[0]->top - size->cy) / 2;
    } else {
        rect.left = (g_screen_width - size->cx) / 2;
        rect.top = (g_screen_height - size->cy) / 2;
    }
    rect.right = size->cx + rect.left;
    rect.bottom = size->cy + rect.top;
    return rect;
}

extern "C" int __stdcall end_game_with_text(const WCHAR *text)
{
    if (!text) {
        g_message_answer = 6;
        return 1;
    }
    if (g_interface) {
        if (g_interface->is_defeated)
            return 1;
        g_interface->is_defeated = 1;
    }
    show_message_box(text, 0, 0, &g_message_answer, 0, g_looks[61], 0);
    return 1;
}

extern "C" void __stdcall quit_after_game(int second)
{
    if (!second)
        g_panels_shown.bits |= 0x200000;
    else
        g_panels_shown.bits |= 0x400000;
}

// --- the speed --------------------------------------------------------------------------------

// Up by 5 ticks a second, to 50; down to 5; and as it was at first, 20. The
// first four do nothing in a network game's client (state 2), the others
// are the network's
static __forceinline int faster()
{
    DWORD rate = g_ticks_a_second + 5;
    if (rate > 50)
        rate = 50;
    set_tick_rate(rate);
    return g_ticks_a_second;
}

static __forceinline int slower()
{
    DWORD rate = g_ticks_a_second - 5;
    if (rate < 5)
        rate = 5;
    set_tick_rate(rate);
    return g_ticks_a_second;
}

extern "C" int speed_own_game_up()
{
    if (g_game_state != 2)
        return faster();
    return g_ticks_a_second;
}

extern "C" int slow_own_game_down()
{
    if (g_game_state != 2)
        return slower();
    return g_ticks_a_second;
}

extern "C" int set_own_first_speed()
{
    if (g_game_state != 2)
        set_tick_rate(20);
    return g_ticks_a_second;
}

extern "C" int __stdcall set_speed_unless_network(int rate)
{
    if (g_game_state != 2)
        set_tick_rate(rate);
    return g_ticks_a_second;
}

extern "C" int speed_up_called()
{
    return faster();
}

extern "C" int slow_down_called()
{
    return slower();
}

extern "C" int set_first_speed()
{
    set_tick_rate(20);
    return g_ticks_a_second;
}

// --- the level's map ----------------------------------------------------------------------------

MapScroller *MapScroller::own_deleting_destructor(unsigned flags)
{
    set_vftable(this, &vftable);
    clear_map_scroller(this);
    if (map_image)
        map_image->give_up();
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The image made over all of it
__forceinline void MapScroller::cover(ImageControl *image)
{
    image->make_image_by_name(g_empty_wide_text, 0x90080000, 0, TEMPORARY(inner_place()), parent(), -1);
}

// Made, and the image on it: another reference to it is the window's, which has
// it among its children
int MapScroller::make_map_scroller(const RECT *rect, Dialog *window)
{
    Look *look = g_looks[63];
    if (!make_scroll_control(0x90000000, rect, look, window, 0x210f, 0x10))
        return 0;
    ImageControl *image = (ImageControl *)allocate_cleared(sizeof(ImageControl));
    set_window(map_image, image ? image->construct() : 0);
    cover(map_image);
    ++map_image->references;
    make_map_surfaces(this);
    redraw_map_area(-1, -1, -1, -1, -1, 1);
    return 1;
}

// Its image made again, to show a texture scale times as big
void MapScroller::set_texture(Texture *texture, int scale)
{
    ImageParts parts = { scale, scale, 2 };
    ShownPart part = { 0, 0, 0, 0 };
    ++map_image->references;
    ImageControl *old = map_image;
    ((Dialog *)parent())->remove_child(old);
    cover(map_image);
    ImageControl *image = map_image;
#ifdef PORT
    if (moon_minimap_is_live()) {
        ImageParts one = { 1, 1, 1 };
        ShownPart whole = { 0, 1, 0, 1 };
        image->change_image(moon_minimap_texture(image->screen_place.right - image->screen_place.left),
                            &whole, &one);
        return;
    }
#endif
    part.right = (float)(image->screen_place.right - image->screen_place.left)
                     / (texture->texture_images.elements->width * scale);
    part.bottom = (float)(image->screen_place.bottom - image->screen_place.top)
                     / (texture->texture_images.elements[texture->image(0, 0, 0)].height * scale);
    image->change_image(texture, &part, &parts);
}

int MapScroller::own_scroll_across(int value, int last)
{
    if (last)
        return scroll_map_to(value, bar_upright ? bar_upright->value : 0);
    return 0;
}

int MapScroller::own_scroll_down(int value, int last)
{
    if (last)
        return scroll_map_to(bar_across ? bar_across->value : 0, value);
    return 0;
}

int MapScroller::own_button_pressed(int x, int y, int keys)
{
    if (!map_image)
        return 0;
    parent()->set_focus_child(this, 1);
    return 1;
}

__forceinline int MapScroller::captured()
{
    int kept;
    return parent()->focus_child(&kept) == this && kept;
}

int MapScroller::own_right_released(int x, int y, int keys)
{
    if (captured()) {
        if (focus) {
            Control::own_right_released(x, y, keys);
            parent()->set_focus_child(0, 0);
            return 1;
        }
        parent()->set_focus_child(0, 0);
        if (map_image && contains(x, y))
            return bring_camera_to_map_point(x - map_image->screen_place.left, y
                                             - map_image->screen_place.top, keys);
    }
    return 0;
}

int MapScroller::own_left_released(int x, int y, int keys)
{
    if (captured()) {
        if (focus) {
            ScrollControl::own_left_released(x, y, keys);
            parent()->set_focus_child(0, 0);
            return 1;
        }
        parent()->set_focus_child(0, 0);
        if (map_image && contains(x, y))
            return right_clicked_on_small_map(x - map_image->screen_place.left, y
                                              - map_image->screen_place.top, keys);
    }
    return 0;
}

// --- the cameras ----------------------------------------------------------------------------------

void Camera::look_at_level_middle(Level *level)
{
    int left = level->edges.left;
    int top = level->edges.top;
    int right = level->edges.right;
    int bottom = level->edges.bottom;
    move_camera(record_index, level_index(level), (left + right) / 2, (top + bottom) / 2, -1, 1);
}

void Camera::look_at(int x, int y, int at_once)
{
    move_camera(record_index, -1, x, y, -1, at_once);
}
