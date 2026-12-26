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
#include "options.h"

// The options' bits (Options, src/keys.h), by what take_options asks and
// apply_options sets.
// Options::graphics_bits
enum {
    OPTION_BLACK_FOG_OF_WAR = 0x1,
    OPTION_FOGGY_FOG_OF_WAR = 0x2,
    OPTION_FOG = 0x4,
    OPTION_TUNNEL_WALLS = 0x8,
    OPTION_TRANSPARENT_WALLS = 0x10,
    OPTION_MESH_SHADOWS = 0x20,
    OPTION_SHADOWS = 0x40,
    OPTION_RAIN = 0x80,
    OPTION_SNOW = 0x100,
    OPTION_LAMP_SPOTS = 0x400,
    OPTION_MIP_MAPS = 0x1000,
    OPTION_SIDES_UNLIT = 0x2000
};
// Options::interface_bits; the panels' places as src/itempages.cpp has them
enum {
    OPTION_COMPASS = 0x1,
    OPTION_DISTANCE_BY_SLOPE = 0x2,
    OPTION_AUTO_FLIP = 0x4,
    OPTION_BAR_ABOVE = 0x10,
    OPTION_ITEMS_LEFT_OR_ABOVE = 0x20,
    OPTION_PANELS_MOVED = 0x40,
    OPTION_ORDERS_SHOWN = 0x80,
    OPTION_MOUSE_REVERSED = 0x100,
    OPTION_SCHEME_CHANGED = 0x10000,
    OPTION_DISTANCE_WARNED = 0x20000
};
// Options::shown_in_game
enum {
    SHOWN_HIT_POINTS = 0x1,
    SHOWN_SHIELD = 0x2,
    SHOWN_ELECTRONICS = 0x4,
    SHOWN_AMMUNITION = 0x8,
    SHOWN_EXPERIENCE = 0x10,
    SHOWN_TEMPERATURE = 0x20,
    SHOWN_BARS_UNDER_MOUSE = 0x40,
    SHOWN_DRAG_FOLLOWS_CAMERA = 0x100,
    SHOWN_COMMAND_TIPS = 0x200,
    SHOWN_RESEARCH_TIPS = 0x400,
    SHOWN_ONLY_USABLE_ARROWS = 0x800,
    SHOWN_ITEM_TIPS = 0x1000,
    SHOWN_PAUSE_IN_CONSTRUCTION = 0x4000,
    SHOWN_PAUSE_IN_RESEARCH = 0x8000,
    SHOWN_PAUSE_IN_UPGRADE = 0x10000,
    SHOWN_CLOCK = 0x20000,
    SHOWN_OUTSIDE_TEMPERATURE = 0x40000,
    SHOWN_SAVES_ITSELF = 0x80000,
    SHOWN_PANEL_HIT_POINTS = 0x100000,
    SHOWN_PANEL_SHIELD = 0x200000,
    SHOWN_BUILDING_TIPS = 0x400000,
    SHOWN_DAMAGED_SELECTION = 0x800000
};
// Options::sound_bits
enum {
    OPTION_MUSIC = 0x2,
    OPTION_SPEAKERS_STRAIGHT = 0x4,
    OPTION_FEWER_MESSAGES = 0x8
};
// Options::talk_bits, as src/videopage.cpp has them
enum {
    TALKS_LARGE = 0x1,
    TALKS_WITH_TEXT = 0x2
};

// The controls' ids, by the page: many are used on several. By what each sets
enum { OPTIONS_TABS = 0x4ee };
// The graphics'
enum {
    RAIN_BOX = 0x2418,
    SNOW_BOX = 0x2419,
    WALLS_BOX = 0x2414,
    TRANSPARENT_WALLS_BOX = 0x4ec,
    BLACK_FOG_OF_WAR_BUTTON = 0x4ed,
    FOGGY_FOG_OF_WAR_BUTTON = 0x4ee,
    FOG_BOX = 0x4eb,
    LAMP_SPOTS_BOX = 0x2417,
    MESH_SHADOWS_BOX = 0x2415,
    SHADOWS_BOX = 0x2416,
    MIP_MAPS_BOX = 0x241b,
    SIDES_UNLIT_BOX = 0x241a,
    VIEW_DISTANCE_SLIDER = 0x4fa,
    CAMERA_DISTANCE_SLIDER = 0x4fe,
    TUNNEL_LIGHT_SLIDER = 0x4fb
};
// The gamma's, in the window itself or on the graphics' page
enum {
    GAMMA_TIED_BOX = 0x4fd,
    RED_SLIDER = 0x4fc,
    GREEN_SLIDER = 0x495,
    BLUE_SLIDER = 0x496,
    FIRST_GAMMA_BUTTON = 0x4ff,
    GAMMA_FRAME = 0x598
};
// The interface's
enum {
    BAR_ABOVE_BUTTON = 0x2407,
    BAR_BELOW_BUTTON = 0x2408,
    ITEMS_LEFT_OR_ABOVE_BUTTON = 0x2405,
    ITEMS_RIGHT_OR_BELOW_BUTTON = 0x2406,
    PANEL_ABOVE_BUTTON = 0x2401,
    PANEL_BELOW_BUTTON = 0x2402,
    PANEL_LEFT_BUTTON = 0x2403,
    PANEL_RIGHT_BUTTON = 0x2404,
    AUTO_FLIP_BOX = 0x241e,
    COMPASS_BOX = 0x241c,
    DISTANCE_BY_SLOPE_BOX = 0x241d,
    MOST_MESSAGES_SLIDER = 0x4ec,
    MESSAGE_TICKS_SLIDER = 0x4ea,
    SCHEMES_BOX = 0x4eb
};
// What's shown in the game
enum {
    HIT_POINTS_BOX = 0x240c,
    SHIELD_BOX = 0x240d,
    ELECTRONICS_BOX = 0x240f,
    AMMUNITION_BOX = 0x2410,
    EXPERIENCE_BOX = 0x2411,
    TEMPERATURE_BOX = 0x240e,
    BARS_UNDER_MOUSE_BOX = 0x2413,
    DAMAGED_SELECTION_BOX = 0x59a,
    DRAG_FOLLOWS_BUTTON = 0x2415,
    DRAG_STAYS_BUTTON = 0x2409,
    COMMAND_TIPS_BOX = 0x2414,
    RESEARCH_TIPS_BOX = 0x2416,
    ONLY_USABLE_ARROWS_BOX = 0x2417,
    ORDERS_SHOWN_BOX = 0x241f,
    ITEM_TIPS_BUTTON = 0x2418,
    NO_ITEM_TIPS_BUTTON = 0x240a,
    OUTSIDE_TEMPERATURE_BUTTON = 0x570,
    CLOCK_BUTTON = 0x56f,
    NO_CLOCK_BUTTON = 0x56e,
    PAUSE_IN_CONSTRUCTION_BOX = 0x56d,
    PAUSE_IN_RESEARCH_BOX = 0x419,
    PAUSE_IN_UPGRADE_BOX = 0x41a,
    SAVES_ITSELF_BOX = 0x574,
    PANEL_HIT_POINTS_BOX = 0x575,
    PANEL_SHIELD_BOX = 0x577,
    BUILDING_TIPS_BOX = 0x2419,
    SAVE_INTERVAL_SLIDER = 0x95c
};
// The keys'
enum {
    KEY_NAMES_LIST = 0x537,
    KEYS_LIST = 0x51b,
    FIRST_KEYS_BUTTON = 0x538
};
// The speeds' and the mouse's
enum {
    GAME_RATE_SLIDER = 0x2409,
    EDGE_SCROLL_SLIDER = 0x240a,
    KEY_SCROLL_SLIDER = 0x240b,
    WHEEL_ZOOM_SLIDER = 0x240c,
    MOUSE_REVERSED_BOX = 0x240d
};
// The sound's
enum {
    MUSIC_SLIDER = 0x4f4,
    UNITS_SLIDER = 0x4f5,
    SPEECH_SLIDER = 0x4f6,
    EFFECTS_SLIDER = 0x4f7,
    INTERFACE_SLIDER = 0x4fa,
    WEATHER_SLIDER = 0x4fd,
    MUSIC_BOX = 0x4f9,
    SPEAKERS_STRAIGHT_BOX = 0x4fc,
    FEWER_MESSAGES_BOX = 0x4fe,
    TALKS_LARGE_BOX = 0x555,
    TALKS_WITH_TEXT_BOX = 0x4fb
};
// A network game's
enum {
    TICKS_A_TURN_SLIDER = 0x4f9
};
// The pages themselves, dialogs of the texts' module, and the window
enum {
    OPTIONS_WINDOW = 0x3ca0,
    GRAPHICS_PAGE = 0x454,
    INTERFACE_PAGE = 0x3ca1,
    GAME_PAGE = 0x3c9f,
    KEYS_PAGE = 0x3ca9,
    CONTROLS_PAGE = 0x3ca2,
    SOUND_PAGE = 0x3ca4,
    NETWORK_PAGE = 0x3ca3
};
// ScreenState's bits that are options (src/views.h)
enum {
    SCREEN_BAR_BELOW = 8,
    SCREEN_ITEMS_LEFT_OR_ABOVE = 4,
    SCREEN_AUTO_FLIP = 0x40000,
    SCREEN_COMPASS = 0x80000
};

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
extern "C" void __stdcall fill_scheme_box(Dialog *page, SchemeNameList *schemes);
extern "C" void __stdcall fill_key_lists(Dialog *window, Options *options);
extern "C" void __stdcall restore_default_keys(Dialog *window, Options *options);
extern "C" void __stdcall assign_pressed_key(Dialog *window, Options *options, int key);
extern "C" void __stdcall wait_for_key_of_line(ListControl *names, ListControl *keys, int line);
extern "C" void __stdcall write_keys_line(ListControl *names, ListControl *keys,
                                          Options *options, int place, int line);

// --- the settings -----------------------------------------------------------

extern "C" int g_draws_lamp_spots;      // the lamps' spots are drawn (Graph.Mesh.Spots)
extern "C" int g_shadows_on;
extern "C" int g_shows_bars_under_mouse;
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

extern "C" void __stdcall set_drag_follows_camera(int value);
extern "C" int drag_follows_camera();
extern "C" void __stdcall show_temperature(int value);
extern "C" int get_shows_temperature();
extern "C" void __stdcall show_time(int value);
extern "C" int get_shows_time();
extern "C" void __stdcall set_pauses_in_construction(int value);
extern "C" int get_pauses_in_construction();
extern "C" void __stdcall set_pauses_in_research(int value);
extern "C" int get_pauses_in_research();
extern "C" void __stdcall set_pauses_in_building_upgrade(int value);
extern "C" int get_pauses_in_building_upgrade();
extern "C" void __stdcall set_building_tips_shown(int value);
extern "C" int get_building_tips_shown();
extern "C" void __stdcall play_music_command(int value);  // the music's
extern "C" int __stdcall are_speakers_straight(int setting);  // a renderer's setting: whether it's on,
extern "C" void __stdcall set_speakers_straight(int setting);  // on
extern "C" void __stdcall set_speakers_swapped(int setting);  // and off
extern "C" void __stdcall set_panel_places(int bar_below, DWORD panel_place, int items_left);
extern "C" int __stdcall make_game_screen(int width, int height, const char *scheme, int keep);
extern "C" int __stdcall set_speed_unless_network(int rate);
extern "C" void __stdcall set_ticks_a_turn(int ticks);      // the command 0xac's
extern "C" int make_top_bar_again();
extern "C" void __stdcall move_mission_button(int first, int level);
extern "C" int is_paused();             // whether the game is paused
extern "C" void __stdcall pause_game(int paused);

// What the settings are, taken
extern "C" void __stdcall take_options(Options *options)
{
    memset(options, 0, sizeof *options);
    options->graphics_bits = 0;
    if (graph_setting(GRAPH_WALL))
        options->graphics_bits |= OPTION_TUNNEL_WALLS;
    if (graph_setting(GRAPH_WALL_TRANSPARENT))
        options->graphics_bits |= OPTION_TRANSPARENT_WALLS;
    if (graph_setting(GRAPH_RAIN))
        options->graphics_bits |= OPTION_RAIN;
    if (graph_setting(GRAPH_SNOW))
        options->graphics_bits |= OPTION_SNOW;
    if (graph_setting(GRAPH_FOG))
        options->graphics_bits |= OPTION_FOG;
    if (graph_setting(GRAPH_SHADOWS))
        options->graphics_bits |= OPTION_SHADOWS;
    if (graph_setting(GRAPH_MIPMAP_LEVEL))
        options->graphics_bits |= OPTION_MIP_MAPS;
    if (g_side_colours_unlit)
        options->graphics_bits |= OPTION_SIDES_UNLIT;
    if (g_shadows_on)
        options->graphics_bits |= OPTION_MESH_SHADOWS;
    if (g_draws_lamp_spots)
        options->graphics_bits |= OPTION_LAMP_SPOTS;
    if (g_fog_mode == 1)
        options->graphics_bits |= OPTION_BLACK_FOG_OF_WAR;
    else if (g_fog_mode == 2)
        options->graphics_bits |= OPTION_FOGGY_FOG_OF_WAR;
    options->gamma_red = g_gamma_red;
    options->gamma_green = g_gamma_green;
    options->gamma_blue = g_gamma_blue;
    options->tunnel_light = g_tunnel_ambient.parts[0];
    options->least_view_distance = (int)g_least_view_distance;
    options->greatest_camera_distance = g_greatest_camera_distance;
    options->interface_bits = 0;
    strcpy(options->scheme_name, g_look_scheme.chars());
    if (!(g_panels_shown.bits & SCREEN_BAR_BELOW))
        options->interface_bits |= OPTION_BAR_ABOVE;
    if (g_panels_shown.bits & SCREEN_ITEMS_LEFT_OR_ABOVE)
        options->interface_bits |= OPTION_ITEMS_LEFT_OR_ABOVE;
    options->panel_place = g_panels_shown.bits & 3;
    if (g_panels_shown.bits & SCREEN_AUTO_FLIP)
        options->interface_bits |= OPTION_AUTO_FLIP;
    if (g_panels_shown.bits & SCREEN_COMPASS)
        options->interface_bits |= OPTION_COMPASS;
    if (g_orders_shown)
        options->interface_bits |= OPTION_ORDERS_SHOWN;
    if (g_distance_follows_slope)
        options->interface_bits |= OPTION_DISTANCE_BY_SLOPE;
    options->most_messages = g_most_messages;
    options->message_ticks = g_message_ticks;
    options->shown_in_game = 0;
    if (g_shows_hit_points_bar)
        options->shown_in_game |= SHOWN_HIT_POINTS;
    if (g_shows_shield_bar)
        options->shown_in_game |= SHOWN_SHIELD;
    if (g_shows_electronics_bar)
        options->shown_in_game |= SHOWN_ELECTRONICS;
    if (g_shows_ammunition_bar)
        options->shown_in_game |= SHOWN_AMMUNITION;
    if (g_shows_experience_bar)
        options->shown_in_game |= SHOWN_EXPERIENCE;
    if (g_shows_temperature_bar)
        options->shown_in_game |= SHOWN_TEMPERATURE;
    if (g_shows_damaged_selection)
        options->shown_in_game |= SHOWN_DAMAGED_SELECTION;
    if (drag_follows_camera() == 1)
        options->shown_in_game |= SHOWN_DRAG_FOLLOWS_CAMERA;
    if (g_shows_bars_under_mouse)
        options->shown_in_game |= SHOWN_BARS_UNDER_MOUSE;
    if (g_command_tips_shown)
        options->shown_in_game |= SHOWN_COMMAND_TIPS;
    if (g_research_tips_shown)
        options->shown_in_game |= SHOWN_RESEARCH_TIPS;
    if (g_hide_unusable_arrows)
        options->shown_in_game |= SHOWN_ONLY_USABLE_ARROWS;
    if (g_items_have_tips)
        options->shown_in_game |= SHOWN_ITEM_TIPS;
    if (get_shows_temperature())
        options->shown_in_game |= SHOWN_OUTSIDE_TEMPERATURE;
    else if (get_shows_time())
        options->shown_in_game |= SHOWN_CLOCK;
    else
        options->shown_in_game &= ~(SHOWN_CLOCK | SHOWN_OUTSIDE_TEMPERATURE);
    if (get_pauses_in_construction())
        options->shown_in_game |= SHOWN_PAUSE_IN_CONSTRUCTION;
    if (get_pauses_in_research())
        options->shown_in_game |= SHOWN_PAUSE_IN_RESEARCH;
    if (get_pauses_in_building_upgrade())
        options->shown_in_game |= SHOWN_PAUSE_IN_UPGRADE;
    if (g_saves_itself)
        options->shown_in_game |= SHOWN_SAVES_ITSELF;
    options->minutes_between_saves = g_minutes_between_saves;
    if (g_hit_point_bars_shown)
        options->shown_in_game |= SHOWN_PANEL_HIT_POINTS;
    if (g_shield_bars_shown)
        options->shown_in_game |= SHOWN_PANEL_SHIELD;
    if (get_building_tips_shown())
        options->shown_in_game |= SHOWN_BUILDING_TIPS;
    options->edge_scroll_speed = g_edge_scroll_speed;
    options->key_scroll_speed = g_key_scroll_speed;
    options->game_rate = g_ticks_a_second;
    options->wheel_zoom_speed = g_wheel_zoom_speed;
    if (g_mouse_reversed)
        options->interface_bits |= OPTION_MOUSE_REVERSED;
    options->sound_bits = 0;
    options->music_volume = g_track_volume;
    options->unit_volume = g_unit_volume;
    options->speech_volume = g_speech_volume;
    options->effects_volume = g_effects_volume;
    options->interface_volume = g_interface_volume;
    options->weather_volume = g_weather_volume;
    if (g_has_music)
        options->sound_bits |= OPTION_MUSIC;
    if (are_speakers_straight(0))
        options->sound_bits |= OPTION_SPEAKERS_STRAIGHT;
    if (g_speaks_fewer_messages)
        options->sound_bits |= OPTION_FEWER_MESSAGES;
    options->ticks_a_turn = g_ticks_a_turn;
    options->ticks_between_messages = g_ticks_between_messages;
    options->talk_bits = g_talk_options & 3;
    for (int i = 0; i < 210; i++) {
        options->keys[i].command_number = 1;
        if (!g_command_keys[i].command_number) {
            options->keys[i].key = g_command_table[i].first_key;
            options->keys[i].held_key = g_command_table[i].first_held_key;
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
    if (options->graphics_bits & OPTION_BLACK_FOG_OF_WAR)
        set_fog_mode(1);
    else if (options->graphics_bits & OPTION_FOGGY_FOG_OF_WAR)
        set_fog_mode(2);
    set_terrain(GRAPH_WALL, options->graphics_bits & OPTION_TUNNEL_WALLS);
    set_terrain(GRAPH_WALL_TRANSPARENT, options->graphics_bits & OPTION_TRANSPARENT_WALLS);
    set_terrain(GRAPH_RAIN, options->graphics_bits & OPTION_RAIN);
    set_terrain(GRAPH_SNOW, options->graphics_bits & OPTION_SNOW);
    set_terrain(GRAPH_FOG, options->graphics_bits & OPTION_FOG);
    set_terrain(GRAPH_MIPMAP_LEVEL, options->graphics_bits & OPTION_MIP_MAPS);
    g_side_colours_unlit = options->graphics_bits & OPTION_SIDES_UNLIT;
    if (g_side_colours_unlit) {
        g_first_side_texture->texture_flags |= 0x40;
        g_second_side_texture->texture_flags |= 0x40;
    } else {
        g_first_side_texture->texture_flags &= ~0x40;
        g_second_side_texture->texture_flags &= ~0x40;
    }
    set_terrain(GRAPH_SHADOWS, options->graphics_bits & OPTION_SHADOWS);
    g_shadows_on = (options->graphics_bits & OPTION_MESH_SHADOWS) != 0;
    g_draws_lamp_spots = (options->graphics_bits & OPTION_LAMP_SPOTS) != 0;
    set_options_gamma(options);
    set_tunnels(options->tunnel_light);
    g_draw_distance = 0.5f;
    g_least_view_distance = (float)options->least_view_distance;
    g_greatest_camera_distance = options->greatest_camera_distance;
    if (g_game_state != GAME_EDITOR && options->interface_bits & OPTION_PANELS_MOVED) {
        set_panel_places(!(options->interface_bits & OPTION_BAR_ABOVE), options->panel_place,
                         options->interface_bits & OPTION_ITEMS_LEFT_OR_ABOVE);
        options->interface_bits &= ~OPTION_PANELS_MOVED;
    }
    g_most_messages = options->most_messages;
    g_message_ticks = options->message_ticks;
    if (options->interface_bits & OPTION_AUTO_FLIP)
        g_panels_shown.bits |= SCREEN_AUTO_FLIP;
    else
        g_panels_shown.bits &= ~SCREEN_AUTO_FLIP;
    if (options->interface_bits & OPTION_COMPASS)
        g_panels_shown.bits |= SCREEN_COMPASS;
    else
        g_panels_shown.bits &= ~SCREEN_COMPASS;
    g_orders_shown = options->interface_bits & OPTION_ORDERS_SHOWN;
    if (options->interface_bits & OPTION_DISTANCE_BY_SLOPE) {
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
    if (options->interface_bits & OPTION_SCHEME_CHANGED) {
        g_look_scheme.assign(options->scheme_name);
        if (g_look_scheme.is(g_interface_name) || g_look_scheme.is(g_empty_text))
            g_look_scheme.assign(g_interface_ucs_name);
        if (g_game_state < GAME_NONE)
            make_game_screen(g_screen_width, g_screen_height, g_look_scheme.chars(), 0);
        options->interface_bits &= ~OPTION_SCHEME_CHANGED;
    }
    g_shows_hit_points_bar = options->shown_in_game & SHOWN_HIT_POINTS;
    g_shows_shield_bar = options->shown_in_game & SHOWN_SHIELD;
    g_shows_electronics_bar = options->shown_in_game & SHOWN_ELECTRONICS;
    g_shows_ammunition_bar = options->shown_in_game & SHOWN_AMMUNITION;
    g_shows_experience_bar = options->shown_in_game & SHOWN_EXPERIENCE;
    g_shows_temperature_bar = options->shown_in_game & SHOWN_TEMPERATURE;
    g_shows_damaged_selection = options->shown_in_game & SHOWN_DAMAGED_SELECTION;
    set_drag_follows_camera((options->shown_in_game & SHOWN_DRAG_FOLLOWS_CAMERA) != 0);
    g_shows_bars_under_mouse = (options->shown_in_game & SHOWN_BARS_UNDER_MOUSE) != 0;
    g_command_tips_shown = options->shown_in_game & SHOWN_COMMAND_TIPS;
    g_research_tips_shown = options->shown_in_game & SHOWN_RESEARCH_TIPS;
    g_hide_unusable_arrows = options->shown_in_game & SHOWN_ONLY_USABLE_ARROWS;
    g_items_have_tips = options->shown_in_game & SHOWN_ITEM_TIPS;
    set_pauses_in_construction(options->shown_in_game & SHOWN_PAUSE_IN_CONSTRUCTION);
    set_pauses_in_research(options->shown_in_game & SHOWN_PAUSE_IN_RESEARCH);
    set_pauses_in_building_upgrade(options->shown_in_game & SHOWN_PAUSE_IN_UPGRADE);
    if (options->shown_in_game & SHOWN_OUTSIDE_TEMPERATURE) {
        show_temperature(1);
        show_time(0);
    } else if (options->shown_in_game & SHOWN_CLOCK) {
        show_temperature(0);
        show_time(1);
    } else {
        show_temperature(0);
        show_time(0);
    }
    g_saves_itself = options->shown_in_game & SHOWN_SAVES_ITSELF;
    g_minutes_between_saves = options->minutes_between_saves;
    if (g_minutes_between_saves <= 0)
        g_minutes_between_saves = 5;
    g_hit_point_bars_shown = options->shown_in_game & SHOWN_PANEL_HIT_POINTS;
    g_shield_bars_shown = options->shown_in_game & SHOWN_PANEL_SHIELD;
    set_building_tips_shown(options->shown_in_game & SHOWN_BUILDING_TIPS);
    set_speed_unless_network(options->game_rate);
    g_edge_scroll_speed = options->edge_scroll_speed;
    g_key_scroll_speed = options->key_scroll_speed;
    g_wheel_zoom_speed = options->wheel_zoom_speed;
    g_mouse_reversed = options->interface_bits & OPTION_MOUSE_REVERSED;
    set_music(options->music_volume);
    g_unit_volume = options->unit_volume;
    g_speech_volume = options->speech_volume;
    g_effects_volume = options->effects_volume;
    g_interface_volume = options->interface_volume;
    g_weather_volume = options->weather_volume;
    LSDAT_00a60fb4 = (options->sound_bits & 0x40) != 0;
    play_music_command(options->sound_bits & OPTION_MUSIC);
    if (options->sound_bits & OPTION_SPEAKERS_STRAIGHT)
        set_speakers_straight(0);
    else
        set_speakers_swapped(0);
    g_speaks_fewer_messages = options->sound_bits & OPTION_FEWER_MESSAGES;
    if (g_ticks_a_turn != options->ticks_a_turn) {
        if (g_game_state < GAME_NONE && g_interface)
            g_interface->send_ticks_a_turn(options->ticks_a_turn);
        else
            set_ticks_a_turn(options->ticks_a_turn);
    }
    if (g_ticks_between_messages != options->ticks_between_messages) {
        if (g_game_state < GAME_NONE && g_interface)
            g_interface->send_ticks_between_messages(options->ticks_between_messages);
        else
            g_ticks_between_messages = options->ticks_between_messages;
    }
    g_talk_options = options->talk_bits;
    for (int i = 0; i < 210; i++)
        g_command_keys[i] = options->keys[i];
}

// Read with a player, and put into force: the panels are placed anew and the
// scheme is loaded
extern "C" void __stdcall read_player_options(Stream *stream)
{
    Options options;
    stream->read(&options, sizeof options);
    if (stream->good()) {
        options.interface_bits |= OPTION_SCHEME_CHANGED | OPTION_PANELS_MOVED;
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
extern "C" BYTE g_options_message_statics;  // whether it has been made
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

extern "C" void __cdecl destruct_scheme_names()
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
extern "C" void open_options_window()
{
    Dialog *window = (Dialog *)allocate_cleared(sizeof(Dialog));
    if (window)
        window = window->construct_from_resource(MAKEINTRESOURCE(OPTIONS_WINDOW), 0);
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
    if (button(window, GAMMA_TIED_BOX)->is_checked()) {                                  \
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
    button(page, RAIN_BOX)->set_checked(g_options->graphics_bits & OPTION_RAIN);
    button(page, SNOW_BOX)->set_checked(g_options->graphics_bits & OPTION_SNOW);
    button(page, WALLS_BOX)->set_checked(g_options->graphics_bits & OPTION_TUNNEL_WALLS);
    button(page, TRANSPARENT_WALLS_BOX)->set_checked(g_options->graphics_bits & OPTION_TRANSPARENT_WALLS);
    button(page, BLACK_FOG_OF_WAR_BUTTON)->set_checked(g_options->graphics_bits & OPTION_BLACK_FOG_OF_WAR);
    button(page, FOGGY_FOG_OF_WAR_BUTTON)->set_checked(g_options->graphics_bits & OPTION_FOGGY_FOG_OF_WAR);
    button(page, FOG_BOX)->set_checked(g_options->graphics_bits & OPTION_FOG);
    button(page, LAMP_SPOTS_BOX)->set_checked(g_options->graphics_bits & OPTION_LAMP_SPOTS);
    button(page, MESH_SHADOWS_BOX)->set_checked(g_options->graphics_bits & OPTION_MESH_SHADOWS);
    button(page, SHADOWS_BOX)->set_checked(g_options->graphics_bits & OPTION_SHADOWS);
    button(page, MIP_MAPS_BOX)->set_checked(g_options->graphics_bits & OPTION_MIP_MAPS);
    button(page, SIDES_UNLIT_BOX)->set_checked(g_options->graphics_bits & OPTION_SIDES_UNLIT);
    slider(page, VIEW_DISTANCE_SLIDER)->set_range(0, 255, 0);
    slider(page, VIEW_DISTANCE_SLIDER)->set_value(g_options->least_view_distance > 255 ? 255
                                                                   : g_options->least_view_distance);
    slider(page, CAMERA_DISTANCE_SLIDER)->set_range(10, 30, 0);
    slider(page, CAMERA_DISTANCE_SLIDER)->set_value((int)g_options->greatest_camera_distance);
    slider(page, TUNNEL_LIGHT_SLIDER)->set_range(0, 100, 0);
    slider(page, TUNNEL_LIGHT_SLIDER)->set_value((int)(g_options->tunnel_light * 100.0f));
}

// The gamma's three sliders, tied to begin with; hidden if the renderer has none
static __forceinline void fill_gamma(Dialog *window, Dialog *page)
{
    if (g_can_set_gamma) {
        button(window, GAMMA_TIED_BOX)->set_checked(1);
        slider(page, RED_SLIDER)->set_range(5, 100, 0);
        slider(page, RED_SLIDER)->set_value((int)(g_options->gamma_red * 25.0f));
        slider(page, GREEN_SLIDER)->set_range(5, 100, 0);
        slider(page, GREEN_SLIDER)->set_value((int)(g_options->gamma_green * 25.0f));
        slider(page, BLUE_SLIDER)->set_range(5, 100, 0);
        slider(page, BLUE_SLIDER)->set_value((int)(g_options->gamma_blue * 25.0f));
        g_red_slider = (int)(g_options->gamma_red * 25.0f);
        g_green_slider = (int)(g_options->gamma_green * 25.0f);
        g_blue_slider = (int)(g_options->gamma_blue * 25.0f);
    } else {
        hide(window, GAMMA_FRAME);
        hide(window, RED_SLIDER);
        hide(window, GREEN_SLIDER);
        hide(window, BLUE_SLIDER);
        hide(window, GAMMA_TIED_BOX);
        hide(window, FIRST_GAMMA_BUTTON);
    }
}

static __forceinline void fill_interface_page(Dialog *page)
{
    if (g_options->interface_bits & OPTION_BAR_ABOVE)
        button(page, BAR_ABOVE_BUTTON)->set_checked(1);
    else
        button(page, BAR_BELOW_BUTTON)->set_checked(1);
    if (g_options->interface_bits & OPTION_ITEMS_LEFT_OR_ABOVE)
        button(page, ITEMS_LEFT_OR_ABOVE_BUTTON)->set_checked(1);
    else
        button(page, ITEMS_RIGHT_OR_BELOW_BUTTON)->set_checked(1);
    switch (g_options->panel_place) {
    case 0:
        button(page, PANEL_ABOVE_BUTTON)->set_checked(1);
        break;
    case 1:
        button(page, PANEL_BELOW_BUTTON)->set_checked(1);
        break;
    case 2:
        button(page, PANEL_LEFT_BUTTON)->set_checked(1);
        break;
    case 3:
        button(page, PANEL_RIGHT_BUTTON)->set_checked(1);
        break;
    }
    if (g_options->interface_bits & OPTION_AUTO_FLIP)
        button(page, AUTO_FLIP_BOX)->set_checked(1);
    if (g_options->interface_bits & OPTION_COMPASS)
        button(page, COMPASS_BOX)->set_checked(1);
    if (g_options->interface_bits & OPTION_DISTANCE_BY_SLOPE)
        button(page, DISTANCE_BY_SLOPE_BOX)->set_checked(1);
    slider(page, MOST_MESSAGES_SLIDER)->set_range(1, 16, 0);
    slider(page, MOST_MESSAGES_SLIDER)->set_value(g_options->most_messages);
    slider(page, MESSAGE_TICKS_SLIDER)->set_range(1, 600, 0);
    slider(page, MESSAGE_TICKS_SLIDER)->set_value(g_options->message_ticks);
}

static __forceinline void fill_game_page(Dialog *page)
{
    button(page, HIT_POINTS_BOX)->set_checked(g_options->shown_in_game & SHOWN_HIT_POINTS);
    button(page, SHIELD_BOX)->set_checked(g_options->shown_in_game & SHOWN_SHIELD);
    button(page, ELECTRONICS_BOX)->set_checked(g_options->shown_in_game & SHOWN_ELECTRONICS);
    button(page, AMMUNITION_BOX)->set_checked(g_options->shown_in_game & SHOWN_AMMUNITION);
    button(page, EXPERIENCE_BOX)->set_checked(g_options->shown_in_game & SHOWN_EXPERIENCE);
    button(page, TEMPERATURE_BOX)->set_checked(g_options->shown_in_game & SHOWN_TEMPERATURE);
    button(page, BARS_UNDER_MOUSE_BOX)->set_checked(g_options->shown_in_game & SHOWN_BARS_UNDER_MOUSE);
    button(page, DAMAGED_SELECTION_BOX)->set_checked(g_options->shown_in_game & SHOWN_DAMAGED_SELECTION);
    if (g_options->shown_in_game & SHOWN_DRAG_FOLLOWS_CAMERA)
        button(page, DRAG_FOLLOWS_BUTTON)->set_checked(1);
    else
        button(page, DRAG_STAYS_BUTTON)->set_checked(1);
    button(page, COMMAND_TIPS_BOX)->set_checked(g_options->shown_in_game & SHOWN_COMMAND_TIPS);
    button(page, RESEARCH_TIPS_BOX)->set_checked(g_options->shown_in_game & SHOWN_RESEARCH_TIPS);
    button(page, ONLY_USABLE_ARROWS_BOX)->set_checked(g_options->shown_in_game & SHOWN_ONLY_USABLE_ARROWS);
    if (g_options->interface_bits & OPTION_ORDERS_SHOWN)
        button(page, ORDERS_SHOWN_BOX)->set_checked(1);
    if (g_options->shown_in_game & SHOWN_ITEM_TIPS)
        button(page, ITEM_TIPS_BUTTON)->set_checked(1);
    else
        button(page, NO_ITEM_TIPS_BUTTON)->set_checked(1);
    if (g_options->shown_in_game & SHOWN_OUTSIDE_TEMPERATURE)
        button(page, OUTSIDE_TEMPERATURE_BUTTON)->set_checked(1);
    else if (g_options->shown_in_game & SHOWN_CLOCK)
        button(page, CLOCK_BUTTON)->set_checked(1);
    else
        button(page, NO_CLOCK_BUTTON)->set_checked(1);
    if (g_options->shown_in_game & SHOWN_PAUSE_IN_CONSTRUCTION)
        button(page, PAUSE_IN_CONSTRUCTION_BOX)->set_checked(1);
    if (g_options->shown_in_game & SHOWN_PAUSE_IN_RESEARCH)
        button(page, PAUSE_IN_RESEARCH_BOX)->set_checked(1);
    if (g_options->shown_in_game & SHOWN_PAUSE_IN_UPGRADE)
        button(page, PAUSE_IN_UPGRADE_BOX)->set_checked(1);
}

static __forceinline void fill_controls_page(Dialog *page)
{
    slider(page, GAME_RATE_SLIDER)->set_range(5, 50, 0);
    slider(page, GAME_RATE_SLIDER)->set_value(g_options->game_rate);
    slider(page, GAME_RATE_SLIDER)->field_8c = 5;
    slider(page, GAME_RATE_SLIDER)->field_88 = 5;
    slider(page, EDGE_SCROLL_SLIDER)->set_range(58, 240, 0);
    slider(page, EDGE_SCROLL_SLIDER)->set_value((int)(g_options->edge_scroll_speed * 100.0f + 0.5f));
    slider(page, KEY_SCROLL_SLIDER)->set_range(1, 16, 0);
    slider(page, KEY_SCROLL_SLIDER)->set_value((int)(g_options->key_scroll_speed * 4.0f + 0.5f));
    slider(page, WHEEL_ZOOM_SLIDER)->set_range(1, 100, 0);
    slider(page, WHEEL_ZOOM_SLIDER)->set_value((int)(g_options->wheel_zoom_speed * 26.6f - 5.6f));
    button(page, MOUSE_REVERSED_BOX)->set_checked(g_options->interface_bits & OPTION_MOUSE_REVERSED);
}

static __forceinline void fill_sound_page(Dialog *page)
{
    slider(page, MUSIC_SLIDER)->set_range(0, 255, 0);
    slider(page, MUSIC_SLIDER)->set_value(g_options->music_volume);
    slider(page, UNITS_SLIDER)->set_range(0, 255, 0);
    slider(page, UNITS_SLIDER)->set_value(g_options->unit_volume);
    slider(page, SPEECH_SLIDER)->set_range(0, 255, 0);
    slider(page, SPEECH_SLIDER)->set_value(g_options->speech_volume);
    slider(page, EFFECTS_SLIDER)->set_range(0, 255, 0);
    slider(page, EFFECTS_SLIDER)->set_value(g_options->effects_volume);
    slider(page, INTERFACE_SLIDER)->set_range(0, 255, 0);
    slider(page, INTERFACE_SLIDER)->set_value(g_options->interface_volume);
    slider(page, WEATHER_SLIDER)->set_range(0, 255, 0);
    slider(page, WEATHER_SLIDER)->set_value(g_options->weather_volume);
    button(page, MUSIC_BOX)->set_checked(g_options->sound_bits & OPTION_MUSIC);
    button(page, SPEAKERS_STRAIGHT_BOX)->set_checked(g_options->sound_bits & OPTION_SPEAKERS_STRAIGHT);
    button(page, FEWER_MESSAGES_BOX)->set_checked(g_options->sound_bits & OPTION_FEWER_MESSAGES);
    button(page, TALKS_LARGE_BOX)->set_checked(g_options->talk_bits & TALKS_LARGE);
    button(page, TALKS_WITH_TEXT_BOX)->set_checked(g_options->talk_bits & TALKS_WITH_TEXT);
}

static __forceinline void take_graphics_page(Dialog *window, Dialog *page)
{
    g_options->graphics_bits = 0;
    if (button(page, RAIN_BOX)->is_checked())
        g_options->graphics_bits |= OPTION_RAIN;
    if (button(page, SNOW_BOX)->is_checked())
        g_options->graphics_bits |= OPTION_SNOW;
    if (button(page, WALLS_BOX)->is_checked())
        g_options->graphics_bits |= OPTION_TUNNEL_WALLS;
    if (button(page, TRANSPARENT_WALLS_BOX)->is_checked())
        g_options->graphics_bits |= OPTION_TRANSPARENT_WALLS;
    if (button(page, BLACK_FOG_OF_WAR_BUTTON)->is_checked())
        g_options->graphics_bits |= OPTION_BLACK_FOG_OF_WAR;
    if (button(page, FOGGY_FOG_OF_WAR_BUTTON)->is_checked())
        g_options->graphics_bits |= OPTION_FOGGY_FOG_OF_WAR;
    if (button(page, FOG_BOX)->is_checked())
        g_options->graphics_bits |= OPTION_FOG;
    if (button(page, LAMP_SPOTS_BOX)->is_checked())
        g_options->graphics_bits |= OPTION_LAMP_SPOTS;
    if (button(page, MESH_SHADOWS_BOX)->is_checked())
        g_options->graphics_bits |= OPTION_MESH_SHADOWS;
    if (button(page, SHADOWS_BOX)->is_checked())
        g_options->graphics_bits |= OPTION_SHADOWS;
    if (button(page, MIP_MAPS_BOX)->is_checked())
        g_options->graphics_bits |= OPTION_MIP_MAPS;
    if (button(page, SIDES_UNLIT_BOX)->is_checked())
        g_options->graphics_bits |= OPTION_SIDES_UNLIT;
    g_options->least_view_distance = slider(window, VIEW_DISTANCE_SLIDER)->slider_value;
    g_options->greatest_camera_distance = (float)slider(window, CAMERA_DISTANCE_SLIDER)->slider_value;
    g_options->tunnel_light = slider(window, TUNNEL_LIGHT_SLIDER)->slider_value * 0.01f;
}

static __forceinline void take_controls_page(Dialog *page)
{
    g_options->game_rate = slider(page, GAME_RATE_SLIDER)->slider_value;
    g_options->edge_scroll_speed = slider(page, EDGE_SCROLL_SLIDER)->slider_value * 0.01f;
    g_options->key_scroll_speed = slider(page, KEY_SCROLL_SLIDER)->slider_value * 0.25f;
    g_options->wheel_zoom_speed = slider(page, WHEEL_ZOOM_SLIDER)->slider_value * 0.0375f + 0.2125f;
    if (button(page, MOUSE_REVERSED_BOX)->is_checked())
        g_options->interface_bits |= OPTION_MOUSE_REVERSED;
}

// The options in force; what was shown with the old ones made anew
static __forceinline void put_into_force()
{
    apply_options(g_options);
    if (g_keys_changed && !(g_options->interface_bits & OPTION_PANELS_MOVED)
        && !(g_options->interface_bits & OPTION_SCHEME_CHANGED) && g_game_state < GAME_NONE)
        make_top_bar_again();
    View *view = view_by_index(-1);
    int level = view && view->cameras[view->camera_index]
        ? g_camera_records.elements[view->cameras[view->camera_index]->record_index].level_index
        : 0;
    move_mission_button(view_by_index(-1) == g_views[0], level);
}

static __forceinline void set_first_gamma(Dialog *window)
{
    g_red_slider = g_green_slider = g_blue_slider = 25;
    slider(window, RED_SLIDER)->set_value(g_red_slider);
    slider(window, GREEN_SLIDER)->set_value(g_green_slider);
    slider(window, BLUE_SLIDER)->set_value(g_blue_slider);
    set_gamma(1.0f, 1.0f, 1.0f);
}

// The interface's scheme chosen
static __forceinline void take_scheme(Dialog *page)
{
    int line = ((ComboBox *)page->control(SCHEMES_BOX))->list->selection();
    if (line != -1 && line < g_scheme_names.count) {
        strcpy(g_options->scheme_name, g_scheme_names.elements[line].chars());
        if (strcmp(g_options->scheme_name, g_look_scheme.chars()))
            g_options->interface_bits |= OPTION_SCHEME_CHANGED;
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
    if (id == KEYS_LIST) {
        Options *options = g_options;
        ListControl *names = list(window, KEY_NAMES_LIST);
        ListControl *keys = list(window, KEYS_LIST);
        names->select_line(keys->selection());
        give_up_key(names, keys, options);
    } else if (id == KEY_NAMES_LIST) {
        Options *options = g_options;
        ListControl *names = list(window, KEY_NAMES_LIST);
        ListControl *keys = list(window, KEYS_LIST);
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
    if (id == KEY_NAMES_LIST || id == KEYS_LIST) {
        ListControl *names = list(window, KEY_NAMES_LIST);
        ListControl *keys = list(window, KEYS_LIST);
        int line = names->selection();
        if (line != -1 && !g_waiting_for_key)
            wait_for_key_of_line(names, keys, line);
    }
}

// What was set kept and made to count: the options of each page read
static __forceinline void take_over_options(Dialog *window)
{
    g_options_accepted = 1;
    TabControl *tabs = (TabControl *)window->control(OPTIONS_TABS);
    Dialog *page = tabs->page(0);
    take_graphics_page(window, page);
    if (g_can_set_gamma) {
        g_options->gamma_red = slider(window, RED_SLIDER)->slider_value * 0.04f;
        g_options->gamma_green = slider(window, GREEN_SLIDER)->slider_value * 0.04f;
        g_options->gamma_blue = slider(window, BLUE_SLIDER)->slider_value * 0.04f;
    }

    int index = 2;
    page = tabs->page(1);
    DWORD before = g_options->interface_bits;
    g_options->interface_bits = 0;
    if (button(page, BAR_ABOVE_BUTTON)->is_checked())
        g_options->interface_bits |= OPTION_BAR_ABOVE;
    if (button(page, ITEMS_LEFT_OR_ABOVE_BUTTON)->is_checked())
        g_options->interface_bits |= OPTION_ITEMS_LEFT_OR_ABOVE;
    if ((before ^ g_options->interface_bits) & (OPTION_BAR_ABOVE | OPTION_ITEMS_LEFT_OR_ABOVE))
        g_options->interface_bits |= OPTION_PANELS_MOVED;
    int place = g_options->panel_place;
    if (button(page, PANEL_ABOVE_BUTTON)->is_checked())
        g_options->panel_place = 0;
    else if (button(page, PANEL_BELOW_BUTTON)->is_checked())
        g_options->panel_place = 1;
    else if (button(page, PANEL_LEFT_BUTTON)->is_checked())
        g_options->panel_place = 2;
    else
        g_options->panel_place = 3;
    if (place != g_options->panel_place)
        g_options->interface_bits |= OPTION_PANELS_MOVED;
    if (button(page, AUTO_FLIP_BOX)->is_checked())
        g_options->interface_bits |= OPTION_AUTO_FLIP;
    if (button(page, COMPASS_BOX)->is_checked())
        g_options->interface_bits |= OPTION_COMPASS;
    if (button(page, DISTANCE_BY_SLOPE_BOX)->is_checked())
        g_options->interface_bits |= OPTION_DISTANCE_BY_SLOPE;
    g_options->most_messages = slider(page, MOST_MESSAGES_SLIDER)->slider_value;
    g_options->message_ticks = slider(page, MESSAGE_TICKS_SLIDER)->slider_value;
    take_scheme(page);

    if (g_game_state != GAME_EDITOR) {
        page = tabs->page(index++);
        g_options->shown_in_game = 0;
        if (button(page, HIT_POINTS_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_HIT_POINTS;
        if (button(page, SHIELD_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_SHIELD;
        if (button(page, ELECTRONICS_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_ELECTRONICS;
        if (button(page, AMMUNITION_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_AMMUNITION;
        if (button(page, EXPERIENCE_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_EXPERIENCE;
        if (button(page, TEMPERATURE_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_TEMPERATURE;
        if (button(page, BARS_UNDER_MOUSE_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_BARS_UNDER_MOUSE;
        if (button(page, DAMAGED_SELECTION_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_DAMAGED_SELECTION;
        if (button(page, DRAG_FOLLOWS_BUTTON)->is_checked())
            g_options->shown_in_game |= SHOWN_DRAG_FOLLOWS_CAMERA;
        if (button(page, COMMAND_TIPS_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_COMMAND_TIPS;
        if (button(page, RESEARCH_TIPS_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_RESEARCH_TIPS;
        if (button(page, ONLY_USABLE_ARROWS_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_ONLY_USABLE_ARROWS;
        if (button(page, ITEM_TIPS_BUTTON)->is_checked())
            g_options->shown_in_game |= SHOWN_ITEM_TIPS;
        if (button(page, ORDERS_SHOWN_BOX)->is_checked())
            g_options->interface_bits |= OPTION_ORDERS_SHOWN;
        if (button(page, OUTSIDE_TEMPERATURE_BUTTON)->is_checked())
            g_options->shown_in_game |= SHOWN_OUTSIDE_TEMPERATURE;
        else if (button(page, CLOCK_BUTTON)->is_checked())
            g_options->shown_in_game |= SHOWN_CLOCK;
        else
            g_options->shown_in_game &= ~(SHOWN_CLOCK | SHOWN_OUTSIDE_TEMPERATURE);
        if (button(page, PAUSE_IN_CONSTRUCTION_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_PAUSE_IN_CONSTRUCTION;
        if (button(page, PAUSE_IN_RESEARCH_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_PAUSE_IN_RESEARCH;
        if (button(page, PAUSE_IN_UPGRADE_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_PAUSE_IN_UPGRADE;
        if (button(page, SAVES_ITSELF_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_SAVES_ITSELF;
        if (button(page, PANEL_HIT_POINTS_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_PANEL_HIT_POINTS;
        if (button(page, PANEL_SHIELD_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_PANEL_SHIELD;
        if (button(page, BUILDING_TIPS_BOX)->is_checked())
            g_options->shown_in_game |= SHOWN_BUILDING_TIPS;
    }

    index++;                    // the page of keys, whose changes are in already
    page = tabs->page(index++);
    take_controls_page(page);

    if (g_game_state != GAME_EDITOR) {
        page = tabs->page(index++);
        g_options->sound_bits = 0;
        g_options->music_volume = slider(page, MUSIC_SLIDER)->slider_value;
        g_options->unit_volume = slider(page, UNITS_SLIDER)->slider_value;
        g_options->speech_volume = slider(page, SPEECH_SLIDER)->slider_value;
        g_options->effects_volume = slider(page, EFFECTS_SLIDER)->slider_value;
        g_options->interface_volume = slider(page, INTERFACE_SLIDER)->slider_value;
        g_options->weather_volume = slider(page, WEATHER_SLIDER)->slider_value;
        if (button(page, MUSIC_BOX)->is_checked())
            g_options->sound_bits |= OPTION_MUSIC;
        if (button(page, SPEAKERS_STRAIGHT_BOX)->is_checked())
            g_options->sound_bits |= OPTION_SPEAKERS_STRAIGHT;
        if (button(page, FEWER_MESSAGES_BOX)->is_checked())
            g_options->sound_bits |= OPTION_FEWER_MESSAGES;
        g_options->talk_bits = 0;
        if (button(page, TALKS_LARGE_BOX)->is_checked())
            g_options->talk_bits |= TALKS_LARGE;
        if (button(page, TALKS_WITH_TEXT_BOX)->is_checked())
            g_options->talk_bits |= TALKS_WITH_TEXT;
    }
    if (g_game_state == 2) {
        page = tabs->page(index);
        g_options->ticks_a_turn = slider(page, TICKS_A_TURN_SLIDER)->slider_value;
    }
    window->close(-1);
}

// The minutes' slider pressed: its halves are a minute less and one more
static __forceinline void press_minutes(Dialog *window, int param)
{
    if (g_game_state == GAME_EDITOR)
        return;
    TabControl *tabs = (TabControl *)window->outermost()->control(OPTIONS_TABS);
    if (!g_options || !tabs || tabs->page_index != 2)
        return;
    Dialog *page = tabs->page(2);
    Window *minutes = page->control(SAVE_INTERVAL_SLIDER);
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
    Button *saves = button(page, SAVES_ITSELF_BOX);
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
    case TUNNEL_LIGHT_SLIDER:
        set_tunnels((unsigned)param * 0.01f);
        break;
    case GREEN_SLIDER:
        MOVED(window, g_green_slider, g_red_slider, RED_SLIDER, g_blue_slider, BLUE_SLIDER)
        break;
    case BLUE_SLIDER:
        MOVED(window, g_blue_slider, g_red_slider, RED_SLIDER, g_green_slider, GREEN_SLIDER)
        break;
    case MUSIC_SLIDER:
        set_music(param);
        break;
    case RED_SLIDER:
        MOVED(window, g_red_slider, g_green_slider, GREEN_SLIDER, g_blue_slider, BLUE_SLIDER)
        break;
    case WHEEL_ZOOM_SLIDER:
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
    TabControl *tabs = (TabControl *)window->control(OPTIONS_TABS);
    Text name;
    look_up_text(&name, g_settings_tab_graphics_key);
    InnerDialog *page = new_page(GRAPHICS_PAGE);
    if (!tabs->insert_page(0, page, name.chars(), 0))
        return 0;
    page->give_up();
    fill_graphics_page(page);
    fill_gamma(window, page);

    look_up_text(&name, g_settings_tab_interface_key);
    page = new_page(INTERFACE_PAGE);
    if (!tabs->insert_page(1, page, name.chars(), 0))
        return 0;
    page->give_up();
    fill_interface_page(page);
    fill_scheme_box(page, &g_scheme_names);

    int index = 2;
    if (g_game_state != GAME_EDITOR) {
        look_up_text(&name, g_settings_tab_selection_key);
        page = new_page(GAME_PAGE);
        index = 3;
        if (!tabs->insert_page(2, page, name.chars(), 0))
            return 0;
        page->give_up();
        fill_game_page(page);
        Button *saves = button(page, SAVES_ITSELF_BOX);
        if (saves) {
            if (g_options->shown_in_game & SHOWN_SAVES_ITSELF)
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
            minutes->make_scroll_bar(0x90000001, &rect, page, SAVE_INTERVAL_SLIDER, 0);
            minutes->enable(0);
        }
        button(page, PANEL_HIT_POINTS_BOX)->set_checked(g_options->shown_in_game & SHOWN_PANEL_HIT_POINTS);
        button(page, PANEL_SHIELD_BOX)->set_checked(g_options->shown_in_game & SHOWN_PANEL_SHIELD);
        button(page, BUILDING_TIPS_BOX)->set_checked(g_options->shown_in_game & SHOWN_BUILDING_TIPS);
    }

    g_key_command_place = -1;
    g_key_command_line = -1;
    g_waiting_for_key = 0;
    g_keys_changed = 0;
    if (g_shown_commands.count > 0)
        g_shown_commands.count = 0;
    look_up_text(&name, g_settings_tab_keyboard_key);
    page = new_page(KEYS_PAGE);
    if (!tabs->insert_page(index++, page, name.chars(), 0))
        return 0;
    page->give_up();
    fill_key_lists(page, g_options);

    look_up_text(&name, g_settings_tab_speed_key);
    page = new_page(CONTROLS_PAGE);
    if (!tabs->insert_page(index++, page, name.chars(), 0))
        return 0;
    page->give_up();
    fill_controls_page(page);

    if (g_game_state != GAME_EDITOR) {
        look_up_text(&name, g_settings_tab_sound_key);
        page = new_page(SOUND_PAGE);
        if (!tabs->insert_page(index++, page, name.chars(), 0))
            return 0;
        page->give_up();
        fill_sound_page(page);
    }
    if (g_game_state == 2) {
        look_up_text(&name, g_settings_tab_network_key);
        page = new_page(NETWORK_PAGE);
        if (!tabs->insert_page(index++, page, name.chars(), 0))
            return 0;
        page->give_up();
        slider(page, TICKS_A_TURN_SLIDER)->set_range(2, 50, 0);
        slider(page, TICKS_A_TURN_SLIDER)->set_value(g_options->ticks_a_turn);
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

#ifdef PORT
// The port's page and its search among the keys (port/runtime/optionpages.cpp,
// keysearch.cpp): 1 if there's nothing left to do here
int moon_options_message(Dialog *window, unsigned message, int id, int param);
void moon_options_opened(Dialog *window);
#endif

extern "C" int __stdcall options_message(Dialog *window, unsigned message, int id, int param)
{
#ifdef PORT
    if (moon_options_message(window, message, id, param))
        return default_dialog_procedure(window, message, id, param);
#endif
    if (!(g_options_message_statics & 1)) {
        g_options_message_statics |= 1;
        g_scheme_names.construct();
        atexit(destruct_scheme_names);
    }
    switch (message) {
    case 1:                             // made
        if (!open_options(window, param))
            return 0;
#ifdef PORT
        moon_options_opened(window);
#endif
        break;
    case 2:                             // closed
        close_options();
        break;
    case 0:                             // a button
        switch (id) {
        case FIRST_GAMMA_BUTTON:                     // the gamma as it was at first
            set_first_gamma(window);
            break;
        case FIRST_KEYS_BUTTON:
            restore_default_keys(window, g_options);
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
        if (((TabControl *)window->outermost()->control(OPTIONS_TABS))->page_index == page)
            assign_pressed_key(window, g_options, param & 0xff);
        break;
    }
    case WM_TIMER:
        apply_moved_gamma();
        warn_of_camera();
        break;
    case WM_VSCROLL:                    // the keys' lists scrolled: the other too
        if (id == KEY_NAMES_LIST) {
            Options *options = g_options;
            ListControl *names = list(window, KEY_NAMES_LIST);
            ListControl *keys = list(window, KEYS_LIST);
            if (names->first_line != -1)
                keys->scroll_to(names->first_line);
            give_up_key(names, keys, options);
            break;
        }
        if (id == KEYS_LIST) {
            Options *options = g_options;
            ListControl *names = list(window, KEY_NAMES_LIST);
            ListControl *keys = list(window, KEYS_LIST);
            if (keys->first_line != -1)
                names->scroll_to(keys->first_line);
            give_up_key(names, keys, options);
            break;
        }
        if (id == CAMERA_DISTANCE_SLIDER) {
            if (slider(window, CAMERA_DISTANCE_SLIDER)->slider_value > 16
                && !(g_options->interface_bits & OPTION_DISTANCE_WARNED)) {
                g_options->interface_bits |= OPTION_DISTANCE_WARNED;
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
extern "C" void __stdcall fill_scheme_box(Dialog *page, SchemeNameList *schemes)
{
    char text[256];
    ByteText file;
    file.init();
    ByteText pattern;
    pattern.init();
    ByteText key;
    key.init();
    ComboBox *box = (ComboBox *)page->control(SCHEMES_BOX);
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
