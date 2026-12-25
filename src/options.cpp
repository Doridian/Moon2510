// The options: what the game is set to taken into a block (take_options), put
// into force (apply_options), written with a player and read again, and the
// window that shows them, a page for each kind (options_message). The page of keys
// is src/optionkeys.cpp's.
#include <windows.h>
#include "widgets.h"
#include "string.h"
#include "collection.h"
#include "index.h"
#include "landfile.h"
#include "stream.h"
#include "keys.h"
#include "array.h"
#include "mesh.h"
#include "terrain.h"
#include "renderer.h"
#include "globals.h"
#include "state.h"
#include "game.h"
#include "view.h"
#include "views.h"
#include "dialog.h"
#include "messages.h"
#include "pages.h"
#include "pagetools.h"
#include "interface.h"
#include "port.h"
#include "address.h"
#include "gamestate.h"

// An array of strings again, with a vtable of its own
class SchemeNameList : public ByteTextList {
public:
    static const Vftable vftable;

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        elements = 0;
        grow_by = 0;
        room = 0;
        count = 0;
    }
    __forceinline void destruct()
    {
        set_vftable(this, &vftable);
        if (elements) {
            destruct_strings(elements, count);
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }
    SchemeNameList *own_deleting_destructor(unsigned flags);  // slot 3: the deleting destructor
    __forceinline void add(const ByteText &text)        // MFC's Add, of one given by value
    {
        ByteText given;
        given.copy(&text);
        int index = count;
        if (index >= count)
            set_size(index + 1, -1, 1);
        elements[index].ref(&given);
        given.release();
    }
};

SchemeNameList *SchemeNameList::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

// The slider between the saves of its own: a press on it tells the options'
// window where
class SaveIntervalSlider : public ScrollBar {
public:
    __forceinline SaveIntervalSlider() { construct(); }
    __forceinline void construct();
    SaveIntervalSlider *own_deleting_destructor(unsigned flags);  // slot 0: the deleting destructor
    int own_left_released(int x, int y, int keys);  // slot 21: a press

    static const Vftable vftable;
};

extern "C" void __stdcall take_options(Options *options);
extern "C" void __stdcall apply_options(Options *options);
extern "C" int __stdcall options_message(Dialog *window, unsigned message, int id, int param);
extern "C" void __cdecl format_language_text(WideText *out, const char *key, ...);
extern "C" void __stdcall FUN_00408150(Dialog *page, SchemeNameList *schemes);
extern "C" void __stdcall fill_key_lists(Dialog *window, Options *options);
extern "C" void __stdcall FUN_004088b0(Dialog *window, Options *options);
extern "C" void __stdcall assign_pressed_key(Dialog *window, Options *options, int key);
extern "C" void __stdcall wait_for_key_of_line(ListControl *names, ListControl *keys, int line);
extern "C" void __stdcall write_keys_line(ListControl *names, ListControl *keys,
                                          Options *options, int place, int line);

// --- the settings -----------------------------------------------------------

extern "C" int g_draws_lamp_spots;      // the lamps' spots are drawn (Graph.Mesh.Spots)
extern "C" int g_shadows_on;
extern "C" int DAT_007501c8;
extern "C" int g_shows_temperature_bar;  // which bars a unit has when it's selected: this, armour,
extern "C" int g_shows_experience_bar;
extern "C" int g_shows_ammunition_bar;  // ammunition,
extern "C" int g_shows_electronics_bar;
extern "C" int g_shows_shield_bar;
extern "C" int g_shows_hit_points_bar;  // hit points
extern "C" int g_shows_damaged_selection;  // and one of Lost Souls' own
extern "C" int g_side_colours_unlit;    // the sides' colours aren't lit:
extern "C" Texture *g_second_side_texture;  // the second texture of them,
extern "C" Texture *g_first_side_texture;   // and the first
extern "C" float g_gamma_blue;          // the gamma: blue,
extern "C" float g_gamma_green;         // green,
extern "C" float g_gamma_red;           // red
extern "C" float g_least_view_distance;  // the least distance drawn
extern "C" float g_greatest_camera_distance;  // the camera's greatest distance
extern "C" float g_distance_share;      // and how it follows the slope
extern "C" float g_slope_share;
extern "C" float g_distance_slope_limit;
extern "C" int g_distance_follows_slope;
extern "C" ScreenState g_panels_shown;
extern "C" int g_message_ticks;         // the ticks a message stays
extern "C" float g_edge_scroll_speed;   // how fast the mouse at an edge moves a view
extern "C" float g_key_scroll_speed;    // how fast the commands' keys do
extern "C" float g_wheel_zoom_speed;    // how fast the wheel zooms
extern "C" int g_mouse_reversed;        // the mouse is turned round (interface.ReverseMouse)
extern "C" int g_command_tips_shown;    // the commands' tips are shown
extern "C" int g_saves_itself;          // whether the game saves itself, and
extern "C" int g_minutes_between_saves;  // after how many minutes
extern "C" int g_track_volume;          // the volumes: the music's
extern "C" int g_playing_track_volume;  // (and a quarter of it),
extern "C" int g_unit_volume;
extern "C" int g_speech_volume;
extern "C" int g_effects_volume;
extern "C" int g_interface_volume;
extern "C" int g_weather_volume;
extern "C" int g_has_music;             // whether there's music
extern "C" int g_speaks_fewer_messages;  // while set, the messages 9 to 11 aren't spoken
extern "C" int LSDAT_00a60fb4;
extern "C" int g_ticks_a_turn;          // what the command 0xac sets,
extern "C" int g_ticks_between_messages;  // and 0xad
extern "C" DWORD g_talk_options;        // the talks' bits
extern "C" int g_screen_width;          // the screen's width
extern "C" int g_screen_height;         // and height
extern "C" ByteText g_look_scheme;      // the name of the player's race's scheme
extern "C" const char g_interface_name[];  // the schemes' names: the old one,
extern "C" const char g_interface_ucs_name[];  // and what takes its place
extern "C" HINSTANCE g_instance;        // the texts' module

extern "C" void __stdcall FUN_004911d0(int value);
extern "C" int drag_follows_camera();
extern "C" void __stdcall show_temperature(int value);
extern "C" int FUN_004912b0();
extern "C" void __stdcall show_time(int value);
extern "C" int FUN_00491380();
extern "C" void __stdcall FUN_00491390(int value);
extern "C" int FUN_004913a0();
extern "C" void __stdcall FUN_004913b0(int value);
extern "C" int FUN_004913c0();
extern "C" void __stdcall FUN_004913d0(int value);
extern "C" int FUN_004913e0();
extern "C" void __stdcall FUN_004913f0(int value);
extern "C" int FUN_00491400();
extern "C" void __stdcall play_music_command(int value);  // the music's
extern "C" int __stdcall FUN_005fb620(int setting);     // a renderer's setting: whether it's on,
extern "C" void __stdcall FUN_005fb650(int setting);    // on
extern "C" void __stdcall FUN_005fb680(int setting);    // and off
extern "C" void __stdcall FUN_0064f0f0(int a, DWORD bits, int b);
extern "C" int __stdcall make_game_screen(int width, int height, const char *scheme, int keep);
extern "C" int __stdcall FUN_0065a8e0(int rate);
extern "C" void __stdcall set_ticks_a_turn(int a);      // the command 0xac's
extern "C" int FUN_006501e0();
extern "C" void __stdcall move_mission_button(int first, int level);
extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);

// What the settings are, taken
extern "C" void __stdcall take_options(Options *options)
{
    memset(options, 0, sizeof *options);
    options->graphics_bits = 0;
    if (graph_setting(7))
        options->graphics_bits |= 8;
    if (graph_setting(8))
        options->graphics_bits |= 0x10;
    if (graph_setting(0))
        options->graphics_bits |= 0x80;
    if (graph_setting(1))
        options->graphics_bits |= 0x100;
    if (graph_setting(9))
        options->graphics_bits |= 4;
    if (graph_setting(10))
        options->graphics_bits |= 0x40;
    if (graph_setting(13))
        options->graphics_bits |= 0x1000;
    if (g_side_colours_unlit)
        options->graphics_bits |= 0x2000;
    if (g_shadows_on)
        options->graphics_bits |= 0x20;
    if (g_draws_lamp_spots)
        options->graphics_bits |= 0x400;
    if (g_fog_mode == 1)
        options->graphics_bits |= 1;
    else if (g_fog_mode == 2)
        options->graphics_bits |= 2;
    options->gamma_red = g_gamma_red;
    options->gamma_green = g_gamma_green;
    options->gamma_blue = g_gamma_blue;
    options->tunnel_light = g_tunnel_ambient.parts[0];
    options->least_view_distance = (int)g_least_view_distance;
    options->greatest_camera_distance = g_greatest_camera_distance;
    options->interface_bits = 0;
    strcpy(options->scheme_name, g_look_scheme.chars());
    if (!(g_panels_shown.bits & 8))
        options->interface_bits |= 0x10;
    if (g_panels_shown.bits & 4)
        options->interface_bits |= 0x20;
    options->panel_place = g_panels_shown.bits & 3;
    if (g_panels_shown.bits & 0x40000)
        options->interface_bits |= 4;
    if (g_panels_shown.bits & 0x80000)
        options->interface_bits |= 1;
    if (g_orders_shown)
        options->interface_bits |= 0x80;
    if (g_distance_follows_slope)
        options->interface_bits |= 2;
    options->most_messages = g_most_messages;
    options->message_ticks = g_message_ticks;
    options->shown_in_game = 0;
    if (g_shows_hit_points_bar)
        options->shown_in_game |= 1;
    if (g_shows_shield_bar)
        options->shown_in_game |= 2;
    if (g_shows_electronics_bar)
        options->shown_in_game |= 4;
    if (g_shows_ammunition_bar)
        options->shown_in_game |= 8;
    if (g_shows_experience_bar)
        options->shown_in_game |= 0x10;
    if (g_shows_temperature_bar)
        options->shown_in_game |= 0x20;
    if (g_shows_damaged_selection)
        options->shown_in_game |= 0x800000;
    if (drag_follows_camera() == 1)
        options->shown_in_game |= 0x100;
    if (DAT_007501c8)
        options->shown_in_game |= 0x40;
    if (g_command_tips_shown)
        options->shown_in_game |= 0x200;
    if (g_research_tips_shown)
        options->shown_in_game |= 0x400;
    if (g_hide_unusable_arrows)
        options->shown_in_game |= 0x800;
    if (g_items_have_tips)
        options->shown_in_game |= 0x1000;
    if (FUN_004912b0())
        options->shown_in_game |= 0x40000;
    else if (FUN_00491380())
        options->shown_in_game |= 0x20000;
    else
        options->shown_in_game &= ~0x60000;
    if (FUN_004913a0())
        options->shown_in_game |= 0x4000;
    if (FUN_004913c0())
        options->shown_in_game |= 0x8000;
    if (FUN_004913e0())
        options->shown_in_game |= 0x10000;
    if (g_saves_itself)
        options->shown_in_game |= 0x80000;
    options->minutes_between_saves = g_minutes_between_saves;
    if (g_hit_point_bars_shown)
        options->shown_in_game |= 0x100000;
    if (g_shield_bars_shown)
        options->shown_in_game |= 0x200000;
    if (FUN_00491400())
        options->shown_in_game |= 0x400000;
    options->edge_scroll_speed = g_edge_scroll_speed;
    options->key_scroll_speed = g_key_scroll_speed;
    options->game_rate = g_ticks_a_second;
    options->wheel_zoom_speed = g_wheel_zoom_speed;
    if (g_mouse_reversed)
        options->interface_bits |= 0x100;
    options->sound_bits = 0;
    options->music_volume = g_track_volume;
    options->unit_volume = g_unit_volume;
    options->speech_volume = g_speech_volume;
    options->effects_volume = g_effects_volume;
    options->interface_volume = g_interface_volume;
    options->weather_volume = g_weather_volume;
    if (g_has_music)
        options->sound_bits |= 2;
    if (FUN_005fb620(0))
        options->sound_bits |= 4;
    if (g_speaks_fewer_messages)
        options->sound_bits |= 8;
    options->ticks_a_turn = g_ticks_a_turn;
    options->field_60 = g_ticks_between_messages;
    options->talk_bits = g_talk_options & 3;
    for (int i = 0; i < 210; i++) {
        options->keys[i].command_number = 1;
        if (!g_command_keys[i].command_number) {
            options->keys[i].key = g_command_table[i].field_c;
            options->keys[i].held_key = g_command_table[i].field_10;
        } else {
            options->keys[i].key = g_command_keys[i].key;
            options->keys[i].held_key = g_command_keys[i].held_key;
        }
    }
}

// A setting of the terrain on or off
static __forceinline void set_terrain(int setting, unsigned on)
{
    if (on)
        switch_graph_on(setting);
    else
        switch_graph_off(setting);
}

// The gamma set, and given to the renderer if it takes one
static __forceinline void set_gamma(float red, float green, float blue)
{
    g_gamma_blue = blue;
    g_gamma_green = green;
    g_gamma_red = red;
    if (g_can_set_gamma)
        g_set_gamma(g_gamma_red, g_gamma_green, g_gamma_blue);
}

static __forceinline void set_options_gamma(Options *options)
{
    if (options->gamma_red >= 0.1f && options->gamma_green >= 0.1f && options->gamma_blue >= 0.1f)
        set_gamma(options->gamma_red, options->gamma_green, options->gamma_blue);
}

static __forceinline void set_tunnels(float light)
{
    g_tunnel_ambient.parts[0] = light;
    g_tunnel_ambient.parts[1] = light;
    g_tunnel_ambient.parts[2] = light;
}

static __forceinline void set_music(int volume)
{
    g_track_volume = volume;
    g_playing_track_volume = g_track_volume / 4;
}

// Options put into force
extern "C" void __stdcall apply_options(Options *options)
{
    if (options->graphics_bits & 1)
        set_fog_mode(1);
    else if (options->graphics_bits & 2)
        set_fog_mode(2);
    set_terrain(7, options->graphics_bits & 8);
    set_terrain(8, options->graphics_bits & 0x10);
    set_terrain(0, options->graphics_bits & 0x80);
    set_terrain(1, options->graphics_bits & 0x100);
    set_terrain(9, options->graphics_bits & 4);
    set_terrain(13, options->graphics_bits & 0x1000);
    g_side_colours_unlit = options->graphics_bits & 0x2000;
    if (g_side_colours_unlit) {
        g_first_side_texture->texture_flags |= 0x40;
        g_second_side_texture->texture_flags |= 0x40;
    } else {
        g_first_side_texture->texture_flags &= ~0x40;
        g_second_side_texture->texture_flags &= ~0x40;
    }
    set_terrain(10, options->graphics_bits & 0x40);
    g_shadows_on = (options->graphics_bits & 0x20) != 0;
    g_draws_lamp_spots = (options->graphics_bits & 0x400) != 0;
    set_options_gamma(options);
    set_tunnels(options->tunnel_light);
    g_draw_distance = 0.5f;
    g_least_view_distance = (float)options->least_view_distance;
    g_greatest_camera_distance = options->greatest_camera_distance;
    if (g_game_state != GAME_EDITOR && options->interface_bits & 0x40) {
        FUN_0064f0f0(!(options->interface_bits & 0x10), options->panel_place, options->interface_bits & 0x20);
        options->interface_bits &= ~0x40;
    }
    g_most_messages = options->most_messages;
    g_message_ticks = options->message_ticks;
    if (options->interface_bits & 4)
        g_panels_shown.bits |= 0x40000;
    else
        g_panels_shown.bits &= ~0x40000;
    if (options->interface_bits & 1)
        g_panels_shown.bits |= 0x80000;
    else
        g_panels_shown.bits &= ~0x80000;
    g_orders_shown = options->interface_bits & 0x80;
    if (options->interface_bits & 2) {
        g_distance_follows_slope = 1;
        g_distance_share = 1.0f;
        g_slope_share = 20.0f;
        g_distance_slope_limit = 25.0f;
    } else {
        g_distance_follows_slope = 0;
        g_distance_share = 0.0001f;
        g_slope_share = 0.0001f;
        g_distance_slope_limit = 10.0f;
    }
    if (options->interface_bits & 0x10000) {
        g_look_scheme.assign(options->scheme_name);
        if (g_look_scheme.is(g_interface_name) || g_look_scheme.is(g_empty_text))
            g_look_scheme.assign(g_interface_ucs_name);
        if (g_game_state < GAME_NONE)
            make_game_screen(g_screen_width, g_screen_height, g_look_scheme.chars(), 0);
        options->interface_bits &= ~0x10000;
    }
    g_shows_hit_points_bar = options->shown_in_game & 1;
    g_shows_shield_bar = options->shown_in_game & 2;
    g_shows_electronics_bar = options->shown_in_game & 4;
    g_shows_ammunition_bar = options->shown_in_game & 8;
    g_shows_experience_bar = options->shown_in_game & 0x10;
    g_shows_temperature_bar = options->shown_in_game & 0x20;
    g_shows_damaged_selection = options->shown_in_game & 0x800000;
    FUN_004911d0((options->shown_in_game & 0x100) != 0);
    DAT_007501c8 = (options->shown_in_game & 0x40) != 0;
    g_command_tips_shown = options->shown_in_game & 0x200;
    g_research_tips_shown = options->shown_in_game & 0x400;
    g_hide_unusable_arrows = options->shown_in_game & 0x800;
    g_items_have_tips = options->shown_in_game & 0x1000;
    FUN_00491390(options->shown_in_game & 0x4000);
    FUN_004913b0(options->shown_in_game & 0x8000);
    FUN_004913d0(options->shown_in_game & 0x10000);
    if (options->shown_in_game & 0x40000) {
        show_temperature(1);
        show_time(0);
    } else if (options->shown_in_game & 0x20000) {
        show_temperature(0);
        show_time(1);
    } else {
        show_temperature(0);
        show_time(0);
    }
    g_saves_itself = options->shown_in_game & 0x80000;
    g_minutes_between_saves = options->minutes_between_saves;
    if (g_minutes_between_saves <= 0)
        g_minutes_between_saves = 5;
    g_hit_point_bars_shown = options->shown_in_game & 0x100000;
    g_shield_bars_shown = options->shown_in_game & 0x200000;
    FUN_004913f0(options->shown_in_game & 0x400000);
    FUN_0065a8e0(options->game_rate);
    g_edge_scroll_speed = options->edge_scroll_speed;
    g_key_scroll_speed = options->key_scroll_speed;
    g_wheel_zoom_speed = options->wheel_zoom_speed;
    g_mouse_reversed = options->interface_bits & 0x100;
    set_music(options->music_volume);
    g_unit_volume = options->unit_volume;
    g_speech_volume = options->speech_volume;
    g_effects_volume = options->effects_volume;
    g_interface_volume = options->interface_volume;
    g_weather_volume = options->weather_volume;
    LSDAT_00a60fb4 = (options->sound_bits & 0x40) != 0;
    play_music_command(options->sound_bits & 2);
    if (options->sound_bits & 4)
        FUN_005fb650(0);
    else
        FUN_005fb680(0);
    g_speaks_fewer_messages = options->sound_bits & 8;
    if (g_ticks_a_turn != options->ticks_a_turn) {
        if (g_game_state < GAME_NONE && g_interface)
            g_interface->FUN_004865d0(options->ticks_a_turn);
        else
            set_ticks_a_turn(options->ticks_a_turn);
    }
    if (g_ticks_between_messages != options->field_60) {
        if (g_game_state < GAME_NONE && g_interface)
            g_interface->FUN_00486640(options->field_60);
        else
            g_ticks_between_messages = options->field_60;
    }
    g_talk_options = options->talk_bits;
    for (int i = 0; i < 210; i++)
        g_command_keys[i] = options->keys[i];
}

// Read with a player, and put into force: the panels are placed anew and the
// scheme is loaded
extern "C" void __stdcall FUN_004080b0(Stream *stream)
{
    Options options;
    stream->read(&options, sizeof options);
    if (stream->good()) {
        options.interface_bits |= 0x10040;
        if (options.ticks_a_turn > 50)
            options.ticks_a_turn = 50;
        apply_options(&options);
    }
}

// Written with one
extern "C" void __stdcall write_options(Stream *stream)
{
    Options options;
    take_options(&options);
    stream->write(&options, sizeof options);
}

// --- the window -------------------------------------------------------------

extern "C" const char g_settings_tab_network_key[];  // the pages' names: network,
extern "C" const char g_settings_tab_sound_key[];  // sound,
extern "C" const char g_settings_tab_speed_key[];  // speed,
extern "C" const char g_settings_tab_keyboard_key[];  // keys,
extern "C" const char g_settings_tab_selection_key[];  // selection,
extern "C" const char g_settings_tab_interface_key[];  // interface,
extern "C" const char g_settings_tab_graphics_key[];  // graphics
extern "C" const char g_options_autosave_format_key[];  // the minutes between the saves
extern "C" const char g_max_zoom_out_warning_key[]; // the warning about the camera's distance

extern "C" int g_blue_slider;           // the gamma's sliders: blue,
extern "C" int g_green_slider;          // green,
extern "C" int g_red_slider;            // red
extern "C" Options *g_options; // the options the window has
extern "C" SchemeNameList g_scheme_names; // the interface's schemes, by the box's lines
extern "C" BYTE DAT_00759ec4;           // whether it has been made
extern "C" int g_options_paused_game;   // the window has paused the game
extern "C" int g_options_accepted;      // it was closed by its button to accept
extern "C" int g_gamma_moved;           // the gamma has been moved
extern "C" int g_waiting_for_key;       // a line's key is waited for
extern "C" int g_keys_changed;          // the keys have been changed
extern "C" NumberArray g_shown_commands; // the keys' page's commands
extern "C" int g_key_command_place;     // the place of the command it's for, or -1
extern "C" int g_key_command_line;      // and its line
extern "C" int LSDAT_0075eae0;          // 0: the warning is to be given

// The outermost window of one, by its parents
Window *Window::outermost_called()
{
    Window *window = this;
    while (window->parent())
        window = window->parent();
    return window;
}

// A text of the language table formatted (printf's)
extern "C" void __cdecl format_language_text(WideText *out, const char *key, ...)
{
    TAKE_ARGUMENTS(key)
    WideText format;
    format.init();
    look_up_text(&format, key);
    out->format_list(format.chars(), ARGUMENTS_AFTER(key));
    format.destroy();
}

extern "C" void __cdecl FUN_00408030()
{
    g_scheme_names.destruct();
}

__forceinline void SaveIntervalSlider::construct()
{
    ScrollBar::construct();
    set_vftable(this, &vftable);
}

SaveIntervalSlider *SaveIntervalSlider::own_deleting_destructor(unsigned flags)
{
    destruct();
    if (flags & 1)
        deallocate(this);
    return this;
}

int SaveIntervalSlider::own_left_released(int x, int y, int)
{
    return options_message((Dialog *)parent(), WM_LBUTTONUP, get_id(),
                           MAKELONG(x, y));
}

// The window opened
extern "C" void FUN_004054b0()
{
    Dialog *window = (Dialog *)allocate_cleared(sizeof(Dialog));
    if (window)
        window = window->construct_from_resource(MAKEINTRESOURCE(0x3ca0), 0);
    Options *options = (Options *)allocate_cleared(sizeof(Options));
    take_options(options);
    window->set_procedure(options_message, ADDRESS_WORD(options), 1, 0);
    window->give_up();
}

// The controls of a page by their ids. Macros: what a control's given is
// worked out before the page is asked for it, as the original has it
#define button(page, id) ((Button *)(page)->control(id))
#define slider(page, id) ((Slider *)(page)->control(id))

static __forceinline ListControl *list(Dialog *page, int id)
{
    return (ListControl *)page->control(id);
}

static __forceinline void hide(Dialog *page, int id)
{
    ((Control *)page->control(id))->set_shown(0);
}

static __forceinline InnerDialog *new_page(int resource)
{
    InnerDialog *page = (InnerDialog *)allocate_cleared(sizeof(InnerDialog));
    if (page)
        page = page->construct_made(resource, 0);
    return page;
}

// Between 5 and 100
static __forceinline void limit(int &value)
{
    if (value < 5)
        value = 5;
    else if (value > 100)
        value = 100;
}

// A slider of the gamma moved: the two others with it, if they're tied
#define MOVED(window, moved, other, other_id, third, third_id)                  \
    if (button(window, 0x4fd)->is_checked()) {                                  \
        other += param - moved;                                                 \
        limit(other);                                                           \
        slider(window, other_id)->set_value(other);                             \
        third += param - moved;                                                 \
        limit(third);                                                           \
        slider(window, third_id)->set_value(third);                             \
    }                                                                           \
    moved = param;                                                              \
    g_gamma_moved = 1;

static __forceinline void stop_waiting()
{
    g_waiting_for_key = 0;
    g_key_command_place = -1;
    g_key_command_line = -1;
}

// A key that's waited for given up: its line as it was
static __forceinline void give_up_key(ListControl *names, ListControl *keys,
                                      Options *options)
{
    if (g_waiting_for_key) {
        write_keys_line(names, keys, options, g_key_command_place, g_key_command_line);
        stop_waiting();
    }
}

// The window's messages
#pragma inline_depth(255)
// The pages' controls as the options are, and further down the options as the
// controls are
static __forceinline void fill_graphics_page(Dialog *page)
{
    button(page, 0x2418)->set_checked(g_options->graphics_bits & 0x80);
    button(page, 0x2419)->set_checked(g_options->graphics_bits & 0x100);
    button(page, 0x2414)->set_checked(g_options->graphics_bits & 8);
    button(page, 0x4ec)->set_checked(g_options->graphics_bits & 0x10);
    button(page, 0x4ed)->set_checked(g_options->graphics_bits & 1);
    button(page, 0x4ee)->set_checked(g_options->graphics_bits & 2);
    button(page, 0x4eb)->set_checked(g_options->graphics_bits & 4);
    button(page, 0x2417)->set_checked(g_options->graphics_bits & 0x400);
    button(page, 0x2415)->set_checked(g_options->graphics_bits & 0x20);
    button(page, 0x2416)->set_checked(g_options->graphics_bits & 0x40);
    button(page, 0x241b)->set_checked(g_options->graphics_bits & 0x1000);
    button(page, 0x241a)->set_checked(g_options->graphics_bits & 0x2000);
    slider(page, 0x4fa)->set_range(0, 255, 0);
    slider(page, 0x4fa)->set_value(g_options->least_view_distance > 255 ? 255
                                                                   : g_options->least_view_distance);
    slider(page, 0x4fe)->set_range(10, 30, 0);
    slider(page, 0x4fe)->set_value((int)g_options->greatest_camera_distance);
    slider(page, 0x4fb)->set_range(0, 100, 0);
    slider(page, 0x4fb)->set_value((int)(g_options->tunnel_light * 100.0f));
}

// The gamma's three sliders, tied to begin with; hidden if the renderer has none
static __forceinline void fill_gamma(Dialog *window, Dialog *page)
{
    if (g_can_set_gamma) {
        button(window, 0x4fd)->set_checked(1);
        slider(page, 0x4fc)->set_range(5, 100, 0);
        slider(page, 0x4fc)->set_value((int)(g_options->gamma_red * 25.0f));
        slider(page, 0x495)->set_range(5, 100, 0);
        slider(page, 0x495)->set_value((int)(g_options->gamma_green * 25.0f));
        slider(page, 0x496)->set_range(5, 100, 0);
        slider(page, 0x496)->set_value((int)(g_options->gamma_blue * 25.0f));
        g_red_slider = (int)(g_options->gamma_red * 25.0f);
        g_green_slider = (int)(g_options->gamma_green * 25.0f);
        g_blue_slider = (int)(g_options->gamma_blue * 25.0f);
    } else {
        hide(window, 0x598);
        hide(window, 0x4fc);
        hide(window, 0x495);
        hide(window, 0x496);
        hide(window, 0x4fd);
        hide(window, 0x4ff);
    }
}

static __forceinline void fill_interface_page(Dialog *page)
{
    if (g_options->interface_bits & 0x10)
        button(page, 0x2407)->set_checked(1);
    else
        button(page, 0x2408)->set_checked(1);
    if (g_options->interface_bits & 0x20)
        button(page, 0x2405)->set_checked(1);
    else
        button(page, 0x2406)->set_checked(1);
    switch (g_options->panel_place) {
    case 0:
        button(page, 0x2401)->set_checked(1);
        break;
    case 1:
        button(page, 0x2402)->set_checked(1);
        break;
    case 2:
        button(page, 0x2403)->set_checked(1);
        break;
    case 3:
        button(page, 0x2404)->set_checked(1);
        break;
    }
    if (g_options->interface_bits & 4)
        button(page, 0x241e)->set_checked(1);
    if (g_options->interface_bits & 1)
        button(page, 0x241c)->set_checked(1);
    if (g_options->interface_bits & 2)
        button(page, 0x241d)->set_checked(1);
    slider(page, 0x4ec)->set_range(1, 16, 0);
    slider(page, 0x4ec)->set_value(g_options->most_messages);
    slider(page, 0x4ea)->set_range(1, 600, 0);
    slider(page, 0x4ea)->set_value(g_options->message_ticks);
}

static __forceinline void fill_game_page(Dialog *page)
{
    button(page, 0x240c)->set_checked(g_options->shown_in_game & 1);
    button(page, 0x240d)->set_checked(g_options->shown_in_game & 2);
    button(page, 0x240f)->set_checked(g_options->shown_in_game & 4);
    button(page, 0x2410)->set_checked(g_options->shown_in_game & 8);
    button(page, 0x2411)->set_checked(g_options->shown_in_game & 0x10);
    button(page, 0x240e)->set_checked(g_options->shown_in_game & 0x20);
    button(page, 0x2413)->set_checked(g_options->shown_in_game & 0x40);
    button(page, 0x59a)->set_checked(g_options->shown_in_game & 0x800000);
    if (g_options->shown_in_game & 0x100)
        button(page, 0x2415)->set_checked(1);
    else
        button(page, 0x2409)->set_checked(1);
    button(page, 0x2414)->set_checked(g_options->shown_in_game & 0x200);
    button(page, 0x2416)->set_checked(g_options->shown_in_game & 0x400);
    button(page, 0x2417)->set_checked(g_options->shown_in_game & 0x800);
    if (g_options->interface_bits & 0x80)
        button(page, 0x241f)->set_checked(1);
    if (g_options->shown_in_game & 0x1000)
        button(page, 0x2418)->set_checked(1);
    else
        button(page, 0x240a)->set_checked(1);
    if (g_options->shown_in_game & 0x40000)
        button(page, 0x570)->set_checked(1);
    else if (g_options->shown_in_game & 0x20000)
        button(page, 0x56f)->set_checked(1);
    else
        button(page, 0x56e)->set_checked(1);
    if (g_options->shown_in_game & 0x4000)
        button(page, 0x56d)->set_checked(1);
    if (g_options->shown_in_game & 0x8000)
        button(page, 0x419)->set_checked(1);
    if (g_options->shown_in_game & 0x10000)
        button(page, 0x41a)->set_checked(1);
}

static __forceinline void fill_controls_page(Dialog *page)
{
    slider(page, 0x2409)->set_range(5, 50, 0);
    slider(page, 0x2409)->set_value(g_options->game_rate);
    slider(page, 0x2409)->field_8c = 5;
    slider(page, 0x2409)->field_88 = 5;
    slider(page, 0x240a)->set_range(58, 240, 0);
    slider(page, 0x240a)->set_value((int)(g_options->edge_scroll_speed * 100.0f + 0.5f));
    slider(page, 0x240b)->set_range(1, 16, 0);
    slider(page, 0x240b)->set_value((int)(g_options->key_scroll_speed * 4.0f + 0.5f));
    slider(page, 0x240c)->set_range(1, 100, 0);
    slider(page, 0x240c)->set_value((int)(g_options->wheel_zoom_speed * 26.6f - 5.6f));
    button(page, 0x240d)->set_checked(g_options->interface_bits & 0x100);
}

static __forceinline void fill_sound_page(Dialog *page)
{
    slider(page, 0x4f4)->set_range(0, 255, 0);
    slider(page, 0x4f4)->set_value(g_options->music_volume);
    slider(page, 0x4f5)->set_range(0, 255, 0);
    slider(page, 0x4f5)->set_value(g_options->unit_volume);
    slider(page, 0x4f6)->set_range(0, 255, 0);
    slider(page, 0x4f6)->set_value(g_options->speech_volume);
    slider(page, 0x4f7)->set_range(0, 255, 0);
    slider(page, 0x4f7)->set_value(g_options->effects_volume);
    slider(page, 0x4fa)->set_range(0, 255, 0);
    slider(page, 0x4fa)->set_value(g_options->interface_volume);
    slider(page, 0x4fd)->set_range(0, 255, 0);
    slider(page, 0x4fd)->set_value(g_options->weather_volume);
    button(page, 0x4f9)->set_checked(g_options->sound_bits & 2);
    button(page, 0x4fc)->set_checked(g_options->sound_bits & 4);
    button(page, 0x4fe)->set_checked(g_options->sound_bits & 8);
    button(page, 0x555)->set_checked(g_options->talk_bits & 1);
    button(page, 0x4fb)->set_checked(g_options->talk_bits & 2);
}

static __forceinline void take_graphics_page(Dialog *window, Dialog *page)
{
    g_options->graphics_bits = 0;
    if (button(page, 0x2418)->is_checked())
        g_options->graphics_bits |= 0x80;
    if (button(page, 0x2419)->is_checked())
        g_options->graphics_bits |= 0x100;
    if (button(page, 0x2414)->is_checked())
        g_options->graphics_bits |= 8;
    if (button(page, 0x4ec)->is_checked())
        g_options->graphics_bits |= 0x10;
    if (button(page, 0x4ed)->is_checked())
        g_options->graphics_bits |= 1;
    if (button(page, 0x4ee)->is_checked())
        g_options->graphics_bits |= 2;
    if (button(page, 0x4eb)->is_checked())
        g_options->graphics_bits |= 4;
    if (button(page, 0x2417)->is_checked())
        g_options->graphics_bits |= 0x400;
    if (button(page, 0x2415)->is_checked())
        g_options->graphics_bits |= 0x20;
    if (button(page, 0x2416)->is_checked())
        g_options->graphics_bits |= 0x40;
    if (button(page, 0x241b)->is_checked())
        g_options->graphics_bits |= 0x1000;
    if (button(page, 0x241a)->is_checked())
        g_options->graphics_bits |= 0x2000;
    g_options->least_view_distance = slider(window, 0x4fa)->slider_value;
    g_options->greatest_camera_distance = (float)slider(window, 0x4fe)->slider_value;
    g_options->tunnel_light = slider(window, 0x4fb)->slider_value * 0.01f;
}

static __forceinline void take_controls_page(Dialog *page)
{
    g_options->game_rate = slider(page, 0x2409)->slider_value;
    g_options->edge_scroll_speed = slider(page, 0x240a)->slider_value * 0.01f;
    g_options->key_scroll_speed = slider(page, 0x240b)->slider_value * 0.25f;
    g_options->wheel_zoom_speed = slider(page, 0x240c)->slider_value * 0.0375f + 0.2125f;
    if (button(page, 0x240d)->is_checked())
        g_options->interface_bits |= 0x100;
}

// The options in force; what was shown with the old ones made anew
static __forceinline void put_into_force()
{
    apply_options(g_options);
    if (g_keys_changed && !(g_options->interface_bits & 0x40)
        && !(g_options->interface_bits & 0x10000) && g_game_state < GAME_NONE)
        FUN_006501e0();
    View *view = view_by_index(-1);
    int level = view && view->cameras[view->camera_index]
        ? g_camera_records.elements[view->cameras[view->camera_index]->record_index].level_index
        : 0;
    move_mission_button(view_by_index(-1) == g_views[0], level);
}

static __forceinline void set_first_gamma(Dialog *window)
{
    g_red_slider = g_green_slider = g_blue_slider = 25;
    slider(window, 0x4fc)->set_value(g_red_slider);
    slider(window, 0x495)->set_value(g_green_slider);
    slider(window, 0x496)->set_value(g_blue_slider);
    set_gamma(1.0f, 1.0f, 1.0f);
}

// The interface's scheme chosen
static __forceinline void take_scheme(Dialog *page)
{
    int line = ((ComboBox *)page->control(0x4eb))->list->selection();
    if (line != -1 && line < g_scheme_names.count) {
        strcpy(g_options->scheme_name, g_scheme_names.elements[line].chars());
        if (strcmp(g_options->scheme_name, g_look_scheme.chars()))
            g_options->interface_bits |= 0x10000;
    }
}

// Cancelled: what was set while the window was open as it was
static __forceinline void put_back()
{
    set_options_gamma(g_options);
    g_wheel_zoom_speed = g_options->wheel_zoom_speed;
    set_tunnels(g_options->tunnel_light);
    set_music(g_options->music_volume);
}

// A line selected in one of the keys' lists: the same in the other
static __forceinline void select_same_line(Dialog *window, int id)
{
    if (id == 0x51b) {
        Options *options = g_options;
        ListControl *names = list(window, 0x537);
        ListControl *keys = list(window, 0x51b);
        names->select_line(keys->selection());
        give_up_key(names, keys, options);
    } else if (id == 0x537) {
        Options *options = g_options;
        ListControl *names = list(window, 0x537);
        ListControl *keys = list(window, 0x51b);
        keys->select_line(names->selection());
        give_up_key(names, keys, options);
    }
}

// The sliders' gamma, once in a while
static __forceinline void apply_moved_gamma()
{
    if (g_gamma_moved) {
        set_gamma(g_red_slider * 0.04f, g_green_slider * 0.04f, g_blue_slider * 0.04f);
        g_gamma_moved = 0;
    }
}

// The message for a camera set further away than 16, once
static __forceinline void warn_of_camera()
{
    if (!LSDAT_0075eae0) {
        LSDAT_0075eae0 = -1;
        Text text;
        look_up_text(&text, g_max_zoom_out_warning_key);
        show_message_box(text.chars(), 0, 0, 0, 0, 0, 0);
    }
}

// A command's line: the next key pressed is given to it
static __forceinline void wait_for_key(Dialog *window, int id)
{
    if (id == 0x537 || id == 0x51b) {
        ListControl *names = list(window, 0x537);
        ListControl *keys = list(window, 0x51b);
        int line = names->selection();
        if (line != -1 && !g_waiting_for_key)
            wait_for_key_of_line(names, keys, line);
    }
}

// What was set kept and made to count: the options of each page read
static __forceinline void take_over_options(Dialog *window)
{
    g_options_accepted = 1;
    TabControl *tabs = (TabControl *)window->control(0x4ee);
    Dialog *page = tabs->page(0);
    take_graphics_page(window, page);
    if (g_can_set_gamma) {
        g_options->gamma_red = slider(window, 0x4fc)->slider_value * 0.04f;
        g_options->gamma_green = slider(window, 0x495)->slider_value * 0.04f;
        g_options->gamma_blue = slider(window, 0x496)->slider_value * 0.04f;
    }

    int index = 2;
    page = tabs->page(1);
    DWORD before = g_options->interface_bits;
    g_options->interface_bits = 0;
    if (button(page, 0x2407)->is_checked())
        g_options->interface_bits |= 0x10;
    if (button(page, 0x2405)->is_checked())
        g_options->interface_bits |= 0x20;
    if ((before ^ g_options->interface_bits) & 0x30)
        g_options->interface_bits |= 0x40;
    int place = g_options->panel_place;
    if (button(page, 0x2401)->is_checked())
        g_options->panel_place = 0;
    else if (button(page, 0x2402)->is_checked())
        g_options->panel_place = 1;
    else if (button(page, 0x2403)->is_checked())
        g_options->panel_place = 2;
    else
        g_options->panel_place = 3;
    if (place != g_options->panel_place)
        g_options->interface_bits |= 0x40;
    if (button(page, 0x241e)->is_checked())
        g_options->interface_bits |= 4;
    if (button(page, 0x241c)->is_checked())
        g_options->interface_bits |= 1;
    if (button(page, 0x241d)->is_checked())
        g_options->interface_bits |= 2;
    g_options->most_messages = slider(page, 0x4ec)->slider_value;
    g_options->message_ticks = slider(page, 0x4ea)->slider_value;
    take_scheme(page);

    if (g_game_state != GAME_EDITOR) {
        page = tabs->page(index++);
        g_options->shown_in_game = 0;
        if (button(page, 0x240c)->is_checked())
            g_options->shown_in_game |= 1;
        if (button(page, 0x240d)->is_checked())
            g_options->shown_in_game |= 2;
        if (button(page, 0x240f)->is_checked())
            g_options->shown_in_game |= 4;
        if (button(page, 0x2410)->is_checked())
            g_options->shown_in_game |= 8;
        if (button(page, 0x2411)->is_checked())
            g_options->shown_in_game |= 0x10;
        if (button(page, 0x240e)->is_checked())
            g_options->shown_in_game |= 0x20;
        if (button(page, 0x2413)->is_checked())
            g_options->shown_in_game |= 0x40;
        if (button(page, 0x59a)->is_checked())
            g_options->shown_in_game |= 0x800000;
        if (button(page, 0x2415)->is_checked())
            g_options->shown_in_game |= 0x100;
        if (button(page, 0x2414)->is_checked())
            g_options->shown_in_game |= 0x200;
        if (button(page, 0x2416)->is_checked())
            g_options->shown_in_game |= 0x400;
        if (button(page, 0x2417)->is_checked())
            g_options->shown_in_game |= 0x800;
        if (button(page, 0x2418)->is_checked())
            g_options->shown_in_game |= 0x1000;
        if (button(page, 0x241f)->is_checked())
            g_options->interface_bits |= 0x80;
        if (button(page, 0x570)->is_checked())
            g_options->shown_in_game |= 0x40000;
        else if (button(page, 0x56f)->is_checked())
            g_options->shown_in_game |= 0x20000;
        else
            g_options->shown_in_game &= ~0x60000;
        if (button(page, 0x56d)->is_checked())
            g_options->shown_in_game |= 0x4000;
        if (button(page, 0x419)->is_checked())
            g_options->shown_in_game |= 0x8000;
        if (button(page, 0x41a)->is_checked())
            g_options->shown_in_game |= 0x10000;
        if (button(page, 0x574)->is_checked())
            g_options->shown_in_game |= 0x80000;
        if (button(page, 0x575)->is_checked())
            g_options->shown_in_game |= 0x100000;
        if (button(page, 0x577)->is_checked())
            g_options->shown_in_game |= 0x200000;
        if (button(page, 0x2419)->is_checked())
            g_options->shown_in_game |= 0x400000;
    }

    index++;                    // the page of keys, whose changes are in already
    page = tabs->page(index++);
    take_controls_page(page);

    if (g_game_state != GAME_EDITOR) {
        page = tabs->page(index++);
        g_options->sound_bits = 0;
        g_options->music_volume = slider(page, 0x4f4)->slider_value;
        g_options->unit_volume = slider(page, 0x4f5)->slider_value;
        g_options->speech_volume = slider(page, 0x4f6)->slider_value;
        g_options->effects_volume = slider(page, 0x4f7)->slider_value;
        g_options->interface_volume = slider(page, 0x4fa)->slider_value;
        g_options->weather_volume = slider(page, 0x4fd)->slider_value;
        if (button(page, 0x4f9)->is_checked())
            g_options->sound_bits |= 2;
        if (button(page, 0x4fc)->is_checked())
            g_options->sound_bits |= 4;
        if (button(page, 0x4fe)->is_checked())
            g_options->sound_bits |= 8;
        g_options->talk_bits = 0;
        if (button(page, 0x555)->is_checked())
            g_options->talk_bits |= 1;
        if (button(page, 0x4fb)->is_checked())
            g_options->talk_bits |= 2;
    }
    if (g_game_state == 2) {
        page = tabs->page(index);
        g_options->ticks_a_turn = slider(page, 0x4f9)->slider_value;
    }
    window->close(-1);
}

// The minutes' slider pressed: its halves are a minute less and one more
static __forceinline void press_minutes(Dialog *window, int param)
{
    if (g_game_state == GAME_EDITOR)
        return;
    TabControl *tabs = (TabControl *)window->outermost()->control(0x4ee);
    if (!g_options || !tabs || tabs->page_index != 2)
        return;
    Dialog *page = tabs->page(2);
    Window *minutes = page->control(0x95c);
    if (!minutes)
        return;
    POINT point = { LOWORD(param), HIWORD(param) };
    RECT less = minutes->screen_place;
    RECT more = minutes->screen_place;
    less.top = more.top + (more.bottom - more.top) / 2;
    more.bottom = less.top;
    if (PtInRect(&less, point)) {
        if (g_options->minutes_between_saves > 1)
            g_options->minutes_between_saves--;
    } else if (PtInRect(&more, point)) {
        if (g_options->minutes_between_saves < 20)
            g_options->minutes_between_saves++;
    }
    Button *saves = button(page, 0x574);
    if (saves) {
        Text text;
        format_language_text(&text, g_options_autosave_format_key, g_options->minutes_between_saves);
        saves->set_text(&text);
    }
}

// A slider moved: what it changes at once
static __forceinline void move_slider(Dialog *window, int id, int param)
{
    switch (id) {
    case 0x4fb:
        set_tunnels((unsigned)param * 0.01f);
        break;
    case 0x495:
        MOVED(window, g_green_slider, g_red_slider, 0x4fc, g_blue_slider, 0x496)
        break;
    case 0x496:
        MOVED(window, g_blue_slider, g_red_slider, 0x4fc, g_green_slider, 0x495)
        break;
    case 0x4f4:
        set_music(param);
        break;
    case 0x4fc:
        MOVED(window, g_red_slider, g_green_slider, 0x495, g_blue_slider, 0x496)
        break;
    case 0x240c:
        g_wheel_zoom_speed = (unsigned)param * 0.0375f + 0.2125f;
        break;
    }
}

// Closed: the options let go of
static __forceinline void close_options()
{
    if (g_options_accepted) {
        put_into_force();
    }
    deallocate(g_options);
    write_player_file();
    stop_waiting();
    g_keys_changed = 0;
    if (g_shown_commands.count > 0)
        g_shown_commands.count = 0;
    if (g_options_paused_game) {
        g_options_paused_game = 0;
        pause_game(0);
    }
}

// The dialog made: a page for each kind of options, the game's own only outside
// the editor. 0 if a page can't be put in
static __forceinline int open_options(Dialog *window, int param)
{
    LSDAT_0075eae0 = -1;
    g_options_accepted = 0;
    g_options = WORD_ADDRESS(Options *, param);
    TabControl *tabs = (TabControl *)window->control(0x4ee);
    Text name;
    look_up_text(&name, g_settings_tab_graphics_key);
    InnerDialog *page = new_page(0x454);
    if (!tabs->insert_page(0, page, name.chars(), 0))
        return 0;
    page->give_up();
    fill_graphics_page(page);
    fill_gamma(window, page);

    look_up_text(&name, g_settings_tab_interface_key);
    page = new_page(0x3ca1);
    if (!tabs->insert_page(1, page, name.chars(), 0))
        return 0;
    page->give_up();
    fill_interface_page(page);
    FUN_00408150(page, &g_scheme_names);

    int index = 2;
    if (g_game_state != GAME_EDITOR) {
        look_up_text(&name, g_settings_tab_selection_key);
        page = new_page(0x3c9f);
        index = 3;
        if (!tabs->insert_page(2, page, name.chars(), 0))
            return 0;
        page->give_up();
        fill_game_page(page);
        Button *saves = button(page, 0x574);
        if (saves) {
            if (g_options->shown_in_game & 0x80000)
                saves->set_checked(1);
            Text text;
            format_language_text(&text, g_options_autosave_format_key, g_options->minutes_between_saves);
            saves->set_text(&text);
            // The minutes' slider after the longest text
            format_language_text(&text, g_options_autosave_format_key, 88);
            RECT rect = saves->screen_place;
            SIZE size = measure_text(text.chars(), 0, g_looks[2]->found_font_let_go(0),
                                     -1, 0);
            int wide = abs(g_looks[10]->width);
            int high = abs(g_looks[10]->height);
            rect.left += size.cx + 10;
            rect.right = rect.left + wide;
            rect.top += (rect.bottom - rect.top - high) / 2;
            rect.bottom = rect.top + high;
            SaveIntervalSlider *minutes = (SaveIntervalSlider *)allocate_cleared(sizeof(SaveIntervalSlider));
            if (minutes)
                minutes->construct();
            minutes->make_scroll_bar(0x90000001, &rect, page, 0x95c, 0);
            minutes->enable(0);
        }
        button(page, 0x575)->set_checked(g_options->shown_in_game & 0x100000);
        button(page, 0x577)->set_checked(g_options->shown_in_game & 0x200000);
        button(page, 0x2419)->set_checked(g_options->shown_in_game & 0x400000);
    }

    g_key_command_place = -1;
    g_key_command_line = -1;
    g_waiting_for_key = 0;
    g_keys_changed = 0;
    if (g_shown_commands.count > 0)
        g_shown_commands.count = 0;
    look_up_text(&name, g_settings_tab_keyboard_key);
    page = new_page(0x3ca9);
    if (!tabs->insert_page(index++, page, name.chars(), 0))
        return 0;
    page->give_up();
    fill_key_lists(page, g_options);

    look_up_text(&name, g_settings_tab_speed_key);
    page = new_page(0x3ca2);
    if (!tabs->insert_page(index++, page, name.chars(), 0))
        return 0;
    page->give_up();
    fill_controls_page(page);

    if (g_game_state != GAME_EDITOR) {
        look_up_text(&name, g_settings_tab_sound_key);
        page = new_page(0x3ca4);
        if (!tabs->insert_page(index++, page, name.chars(), 0))
            return 0;
        page->give_up();
        fill_sound_page(page);
    }
    if (g_game_state == 2) {
        look_up_text(&name, g_settings_tab_network_key);
        page = new_page(0x3ca3);
        if (!tabs->insert_page(index++, page, name.chars(), 0))
            return 0;
        page->give_up();
        slider(page, 0x4f9)->set_range(2, 50, 0);
        slider(page, 0x4f9)->set_value(g_options->ticks_a_turn);
        hide(page, 0x414);
    }
    tabs->show_page(0);
    if (!is_paused()) {
        g_options_paused_game = 1;
        pause_game(1);
    } else {
        g_options_paused_game = 0;
    }
    return 1;
}

extern "C" int __stdcall options_message(Dialog *window, unsigned message, int id, int param)
{
    if (!(DAT_00759ec4 & 1)) {
        DAT_00759ec4 |= 1;
        g_scheme_names.construct();
        atexit(FUN_00408030);
    }
    switch (message) {
    case 1:                             // made
        if (!open_options(window, param))
            return 0;
        break;
    case 2:                             // closed
        close_options();
        break;
    case 0:                             // a button
        switch (id) {
        case 0x4ff:                     // the gamma as it was at first
            set_first_gamma(window);
            break;
        case 0x538:
            FUN_004088b0(window, g_options);
            break;
        case IDOK:
            take_over_options(window);
            break;
        case IDCANCEL:                  // what was set while it was open as it was
            g_options_accepted = 0;
            put_back();
            window->close(-1);
            break;
        }
        break;
    case 0x11:                          // a line of the keys' lists selected: the other's too
        select_same_line(window, id);
        break;
    case WM_KEYUP: {
        int page = 3;
        if (g_game_state == GAME_EDITOR)
            page = 2;
        if (((TabControl *)window->outermost()->control(0x4ee))->page_index == page)
            assign_pressed_key(window, g_options, param & 0xff);
        break;
    }
    case WM_TIMER:
        apply_moved_gamma();
        warn_of_camera();
        break;
    case WM_VSCROLL:                    // the keys' lists scrolled: the other too
        if (id == 0x537) {
            Options *options = g_options;
            ListControl *names = list(window, 0x537);
            ListControl *keys = list(window, 0x51b);
            if (names->first_line != -1)
                keys->scroll_to(names->first_line);
            give_up_key(names, keys, options);
            break;
        }
        if (id == 0x51b) {
            Options *options = g_options;
            ListControl *names = list(window, 0x537);
            ListControl *keys = list(window, 0x51b);
            if (keys->first_line != -1)
                names->scroll_to(keys->first_line);
            give_up_key(names, keys, options);
            break;
        }
        if (id == 0x4fe) {
            if (slider(window, 0x4fe)->slider_value > 16 && !(g_options->interface_bits & 0x20000)) {
                g_options->interface_bits |= 0x20000;
                LSDAT_0075eae0 = 0;
            }
            break;
        }
    case WM_HSCROLL:
        move_slider(window, id, param);
        break;
    case WM_LBUTTONUP: {                // the minutes' slider pressed: its halves
        press_minutes(window, param);
        break;
    }
    case WM_LBUTTONDBLCLK:              // a command's line: its key is waited for
        wait_for_key(window, id);
        break;
    }
    return default_dialog_procedure(window, message, id, param);
}

// The name the index has for a file, or 0 without one
static __forceinline const char *title_of(const char *name)
{
    IndexRecord entry;
    entry.construct();
    if (!g_index.find_file(name, &entry)) {
        ((HeldReference &)entry.archive_id).let_go_called();
        entry.entry_name.destroy();
        return 0;
    }
    const char *title = entry.entry_name.chars();
    entry.destruct();
    return title;
}

// The box of the interface's schemes filled, by the files there are; the one
// in use selected
extern "C" void __stdcall FUN_00408150(Dialog *page, SchemeNameList *schemes)
{
    char text[256];
    ByteText file;
    file.init();
    ByteText pattern;
    pattern.init();
    ByteText key;
    key.init();
    ComboBox *box = (ComboBox *)page->control(0x4eb);
    WideText title;
    title.init();
    int current = 0;
    ByteTextArray files;
    files.construct_called();
    unsigned length = LoadStringA(g_instance, 0x160d, text, 255);
    assign_text(pattern, text, length);
    int start = pattern.find('\\', -1) + 1;
    if (schemes->count > 0) {
        destruct_strings(schemes->elements, schemes->count);
        schemes->count = 0;
    }
    int search = g_index.find_first(pattern.chars(), &file);
    if (search < 0) {
        files.destruct_called();
    } else {
        do {
            if (!value_of(file.chars()))
                files.add(file.chars());
        } while (!g_index.find_next(search, &file));
        g_index.find_close(search);
        files.sort(1);
        for (int i = 0; i < files.count; i++) {
            const char *its_title = title_of(files.elements[i].chars());
            key.assign(its_title);
            look_up_text(&title, key.chars());
            box->list->add_last(title.chars());
            ByteText part;
            ByteText *found = &files.elements[i];
            file.ref(found->middle(&part, start, found->find('.', -1) - start));
            part.release();
            ByteText scheme;
            scheme.copy(&file);
            schemes->add(scheme);
            scheme.release();
            if (!strcmp(file.chars(), g_look_scheme.chars()))
                current = i;
        }
        box->select_line(current);
        files.destruct();
    }
    title.destroy();
    key.destroy();
    pattern.destroy();
    file.release();
}
