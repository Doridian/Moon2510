// The game's own map editor (state 3 of src/state.h): the game object it
// plays with, MapEditor, and what its files share.
#ifndef E2150_EDITOR_H
#define E2150_EDITOR_H

#include <windows.h>
#include "game.h"
#include "views.h"
#include "menu.h"
#include "dialog.h"
#include "player.h"
#include "levels.h"
#include "array.h"
#include "index.h"
#include "view.h"
#include "unit.h"
#include "command.h"
#include "address.h"
#include "string.h"
#include <stdlib.h>

// The null object its slots are cleared with
static CountedObject *const g_null_object_editor = 0;

// What the editor does with the mouse, in its state's bits (g_editor_bits)
enum {
    EDIT_KEEP = 4,                      // the list of objects isn't to be chosen from
                                        // (MapEditor::show_points)
    EDIT_SMALL = 0x40000,               // the brush's force: 10 and 5,
    EDIT_LARGE = 0x100000,              // 20 and 15,
    EDIT_MIDDLE = 0x800000              // or 15 and 10 (MapEditor::change_brush_force)
};
extern "C" unsigned g_editor_bits;

// The modes, in the state's bits (g_editor_bits)
enum {
    MODE_RESOURCES = 0x40,
    MODE_TUNNELS = 0x80,
    MODE_KINDS = 0x100,                 // the ground's kinds painted
    MODE_HEIGHTS = 0x200,
    MODE_OBJECTS = 0x400,               // an object put,
    MODE_LAID = 0x800,                  // or laid from one tile to another
    MODE_UNITS = 0x1000,
    MODE_SINGLE = 0x2000,               // one of three things put (field_e08's)
    MODE_WATER = 0x4000,                // the water raised and lowered
    MODE_GROUP_A = 0x8000,              // the things chosen of field_b80's put under the brush,
    MODE_GROUP_B = 0x10000,             // or field_8fc's
    MODE_ALL = 0x3ffc0
};

// What the objects' mode puts, when it isn't a race's buildings
enum {
    PUT_POINTS = 1,                     // the players' starting points
    PUT_MARKERS = 4,                    // the level's points
    PUT_ARTEFACTS = 8
};

extern "C" DWORD g_tiles[256][256];
extern "C" CountedObject *g_editor_commands[5];  // the commands to do at the next tick, held
extern "C" Dialog *g_editor_preview;            // the dialog it has open, held, or 0
extern "C" WideTextArray g_map_titles;           // the maps the dialog to open one lists (open_map_dialog):
extern "C" ByteTextArray g_map_files;            // their titles, and their files' names
extern "C" RECT g_flooded_area;                 // the tiles water has run over (find_water)
extern "C" ByteText g_editor_file_name;
extern "C" WideText g_editor_level_name;
extern "C" int g_editor_kinds_set;
extern "C" const GUID g_terrain_file_id;        // the level's tiles, in the index
extern "C" int g_edited_player;
extern "C" WORD g_kept_heights[256][256];       // by tile: heights kept, or the tiles seen
extern "C" int g_paints_blocked_ground;
extern "C" int g_editor_mouse_is_off_map;  // 1: the mouse is on no tile
extern "C" int g_brush_is_corner;
extern "C" int g_editor_singleplayer;           // the console's variable for a single player's map
extern "C" int g_paint_over_kinds[8];           // by terrain kind: whether it's to be painted over
extern "C" int g_brush_size;                    // the brush's size, 0 to 4
extern "C" int g_editor_switch;

extern "C" BYTE g_terrain_kinds[256][256];      // the terrain's kinds, bits 0 to 2
extern "C" DWORD g_cell_tiles[256][256];        // the cells' tiles
extern "C" WORD g_heights_reached[2][256][256];  // the heights of what stands, by layer
extern "C" WORD g_ground_height[256][256];      // and the ground's
extern "C" WORD g_water_height[256][256];       // the water's, bits 0 to 12

extern "C" int __stdcall redraw_map_tile(unsigned what, unsigned x, unsigned y, unsigned layer);

extern "C" int g_resource_load;         // the resources to money: divided by it,
extern "C" int g_money_per_load;        // and multiplied
extern "C" int g_land_random_state;     // the editor's random numbers

extern "C" int __stdcall tiles_for_corners(const int *corners, int second, WORD *tiles, int direction);
extern "C" int __stdcall lay_corner_kind(int kind, int second, int x, int y);

// A point's terrain kind
static __forceinline int kind_at(int x, int y)
{
    return g_terrain_kinds[y][x] & 7;
}

static __forceinline int land_random()
{
    g_land_random_state = g_land_random_state * 0x343fd + 0x269ec3;
    return g_land_random_state >> 16 & 0x7fff;
}

// One of the bits set in a word, by its number, at random: the set ones
// counted round, the first after so many
static __forceinline int random_bit(unsigned bits)
{
    int left = (land_random() & 15) + 1;
    unsigned bit = 1;
    int number = 0;
    for (;;) {
        if (bits & bit && --left == 0)
            return number;
        if (bit == 0x8000) {
            number = 0;
            bit = 1;
        } else {
            bit += bit;
            number++;
        }
    }
}

// The map view told of a tile's change, while it shows the current level
static __forceinline void tell_map(unsigned what, int x, int y, int layer)
{
    if (g_map_level == g_current_level)
        redraw_map_tile(what, x, y, layer);
}

// A view's camera, and whether it shows the surface
static __forceinline Camera *camera(const View *view)
{
    return view->cameras[view->camera_index];
}

static __forceinline int surface(const Camera *camera)
{
    return g_camera_records.elements[camera->record_index].layer == 0;
}

// Whether the current view shows the surface: 0 without one
static __forceinline int shown_surface()
{
    View *view = current_view();
    return view ? surface(camera(view)) : 0;
}

// Whether an object is of a kind (0x101 a unit's or a building's, 0x10101 a
// building's, 0x80101 a starting point's)
static __forceinline int is_kind(CountedObject *object, unsigned kind)
{
    return (object->class_bits() & kind) == kind;
}

const DWORD TUNNEL = 0x80000;           // a tile's bit: a tunnel

static __forceinline void set_kind(int x, int y, int kind)
{
    g_terrain_kinds[y][x] = g_terrain_kinds[y][x] & ~7 | (BYTE)kind;
    tell_map(8, x, y, 0);
}

// A point of the ground at another height, and what stands on it with it
static __forceinline void set_ground(int x, int y, int height)
{
    int old = g_ground_height[y][x];
    g_ground_height[y][x] = height;
    tell_map(2, x, y, 0);
    g_heights_reached[0][y][x] += height - old;
}

const int LOWEST = 0x300;               // the ground's bounds: below, the water's floor,
const int HIGHEST = 0x1a3f;             // and above, what 13 bits leave

// A player's starting point, from the level's edges: -1 without one
static __forceinline int starting_x(Level *level, int player)
{
    const MissionHeader::Start &start = level->header.starting_points[player];
    int x = !(start.start_flags & 1) ? -1 : start.x;
    if (x >= 0)
        x += level->edges.left;
    return x;
}

static __forceinline int starting_y(Level *level, int player)
{
    const MissionHeader::Start &start = level->header.starting_points[player];
    int y = !(start.start_flags & 1) ? -1 : start.y;
    if (y >= 0)
        y += level->edges.top;
    return y;
}

// The level told of a starting point at a tile, or of none by -1
static __forceinline void set_start(Level *level, int player, int x, int y)
{
    if (x >= 0 && y >= 0) {
        x -= level->edges.left;
        y -= level->edges.top;
    }
    level->header.set_start(player, x, y);
}

// What of some tiles is to be worked out again (redraw_tiles)
enum {
    REDRAW_GROUND = 1,                  // what their corners' kinds and heights make of them
    REDRAW_ROOMY = 2,
    REDRAW_WAYS = 4,
    REDRAW_STEEP = 8,
    REDRAW_WATER = 0x10,
    REDRAW_HEIGHTS = 0x20,              // the same as the first: the heights have changed
    REDRAW_LIGHT = 0x40
};

// What the editor's commands are, by their type (a UnitCommand's +0xc);
// one of another type is as the game's
enum {
    COMMAND_BEGIN = 0x1000,             // the level shown first
    COMMAND_NEW_MAP = 0x1001,           // the parameter is a New_map
    COMMAND_OPEN_MAP = 0x1002,          // the parameter: the map's name, allocated
    COMMAND_CHANGED = 0x1003,           // the ground under the brush changed
    COMMAND_KINDS = 0x1004,             // the parameter: which set of the ground's kinds
    COMMAND_PLAYERS = 0x1005,           // the parameter: the players to be removed, by bit
    COMMAND_ADD = 0x16e,                // the kinds' button to add to what there is
    COMMAND_KEEP = 0x16f,               // the next two: switches turned over
    COMMAND_SWITCH = 0x170,
    COMMAND_PAINT_OVER = 0x171,         // the parameter: the kind of ground
    COMMAND_KIND = 0x174,               // the parameter: the kind of ground
    COMMAND_NEXT_KIND = 0x17a,
    COMMAND_KIND_BEFORE = 0x17b,
    COMMAND_LARGER = 0x17c,             // the brush, and its force
    COMMAND_SMALLER = 0x17d,
    COMMAND_STRONGER = 0x17e,
    COMMAND_WEAKER = 0x17f,
    COMMAND_MODE = 0x172,               // the parameter: the mode's bit
    COMMAND_TOOL = 0x173
};

// What the dialog for a new map chose
struct New_map {
    int width;                          // in tiles
    int height;
    int base;                           // the ground's height
    int kind;                           // 0 or 1 water, 2 lava, as the level's header has it
    char tiles[0xc];                    // the ground's textures: teren1 to teren8
};

// The level named as the editor has it, by the language's key or as it is
static __forceinline void name_level()
{
    ByteText bytes, name;
    g_editor_level_name.to_bytes(&bytes);
    name.copy(&bytes);
    Level *level = g_current_level;
    level->name_key.assign(name.buffer->text);
    look_up_text(&level->title, level->name_key.buffer->text);
    name.release();
    bytes.release();
}

// Which of the sets of the ground's textures is in use, by the number at the
// end of its file's name, which tiles is made
static __forceinline int kinds_set_in_use(ByteText &tiles)
{
    g_index.name_of_id(&tiles, &g_terrain_file_id);
    int dot = tiles.find_last('.', -1);
    return atoi(&tiles.own_char(dot - 1)) - 1;
}

static __forceinline UnitCommand *new_command()
{
    UnitCommand *command = (UnitCommand *)allocate_command(ROOM_OF(UnitCommand, 0x28));
    return command ? command->construct_of_type_2() : 0;
}

// Tiles brought within the level's edges
static __forceinline void keep_within(RECT &tiles)
{
    Level *level = g_current_level;
    if (tiles.left <= level->edges.left)
        tiles.left = level->edges.left;
    if (tiles.right >= level->edges.right)
        tiles.right = level->edges.right;
    if (tiles.top <= level->edges.top)
        tiles.top = level->edges.top;
    if (tiles.bottom >= level->edges.bottom)
        tiles.bottom = level->edges.bottom;
}

// A command given over for the next tick: forgotten if five wait already
static __forceinline void queue_command(UnitCommand *command)
{
    int i;
    for (i = 0; i < 5; i++)
        if (!g_editor_commands[i])
            break;
    if (i < 5) {
        clear(g_editor_commands[i], 0);
        g_editor_commands[i] = command;
    }
}

// The names of a button's entries
struct Names {
    char names[10][12];
};

// The game object while the map is edited (0x1504 bytes)
class MapEditor : public GameInterface {
public:
    virtual int make_windows(int width, int height, int random);  // its windows made
    virtual int FUN_006ccd70(int a);

    static const Vftable vftable;

    MapEditor *construct();             // the constructor
    __forceinline void read_entries(class IndexedFile &file);
    __forceinline void take_entry(const char *line);
    __forceinline void take_unit(const char *line, unsigned sort, int race);
    int tick(int unused);               // slot 7: its tick, a command done
    __forceinline void do_command(UnitCommand *command);
    __forceinline void begin_level();
    __forceinline void make_map(struct New_map *map);
    __forceinline void open_map(char *name);
    __forceinline void change_kinds_set(int set);
    __forceinline void remove_players(int removed);
    __forceinline void show_level();
    MenuWindow *own_get_menu_window();  // slot 32: the menu on the bar
    void close_windows();               // slot 5: its windows let go of
    int key_pressed(unsigned key, BYTE state);      // slot 13: a key
    void drop_chosen_and_marks();       // what's held or shown at the mouse given up
    void change_brush_size(int change);  // the brush larger (0), smaller (1) or shown (2)
    void set_mode(int mode);            // another mode
    void change_brush_force(int change);  // the brush's force greater (0), less (1) or shown (2)
    __forceinline void set_force(unsigned bit, int heights, int resources);
    void step_ground_kind(int key);     // the terrain's kind before (0x17b) or after (0x17a)
    void choose_height_shape(int shape);  // the way the heights are changed: 0 to 8, or 9 and 10
    void choose_ground_kind(int kind);  // a terrain's kind to paint with
    void shape_brush();                 // the brush shown
    int own_right_released_on_map(const Position *position, int keys);  // slot 21: what's put with the mouse let go of
    int own_left_dragged(int x, int y, int keys);  // slot 16
    void change_resources(int left, int top, int right, int bottom, int keys);  // the resources in
                                        // the tiles more or less
    RECT change_water(int x, int y, int keys);  // a tile's water raised or lowered: the tiles
                                        // that changed
    void paint_over_all();              // the kinds chosen painted over, all of the level
    void level_left(Level *level, int how);             // slot 9: what it holds given up
    void show_resources();              // the resources beside the mouse's tile counted and shown
    void button_pressed(Dialog *window, int id);        // a button pressed, and
    void combo_chosen(Dialog *window, int id);          // a line of one of its two combo boxes chosen
    void do_button(Dialog *window, int id);             // a button that does something at once
    __forceinline void drop_chosen();
    __forceinline void hide_building();
    __forceinline void settle_ground();
    __forceinline void change_number(Dialog *window, int more);
    void menu_command(int id);          // a command of the menu
    void show_page_called(Dialog *window, int page);        // a page of the panel shown
    int window_message(Dialog *window, unsigned message, int id, int param);
                                        // slot 24: its windows' procedure
    int mouse_over_tile(const Position *position, BYTE keys);      // slot 15: the mouse over a tile
    int make_panel_pages(Dialog **windows);        // the panel's pages made
    __forceinline int make_kinds_page(const RECT &area, int is_wide, WideText &text);
    __forceinline int make_heights_page(const RECT &area, int is_wide, WideText &text);
    __forceinline int make_objects_page(const RECT &area, int is_wide, WideText &text);
    __forceinline int make_special_page(const RECT &area, int is_wide, WideText &text);
    __forceinline int make_tunnels_page(const RECT &area, int is_wide, WideText &text);
    __forceinline int make_generator_page(const RECT &area, int is_wide, WideText &text);
    __forceinline int make_view_page(const RECT &area, int is_wide, WideText &text);
    SIZE make_buttons(Window *window, RECT area, int count, unsigned flags, int own_ids,
                      int first_id, int named, int first, int by_rows, int fewer,
                      const WCHAR *caption, const WCHAR *format, int gap);     // rows of buttons made
    SIZE make_group_buttons(Window *window, RECT area);     // and those of what's put at random
    void fill_panel();                  // and what they show set
    void move_marks(RECT tiles);        // the marks under the brush moved to some tiles
    __forceinline void remove_marks();
    __forceinline void place_footprint(RECT &tiles);
    __forceinline void mark_footprint(const RECT &tiles);
    void change_heights(RECT tiles, int keys);  // the heights changed by the brush
    void sow_things(RECT tiles);        // things put at random under the brush, one kind for another
    void dig_tunnels(RECT tiles, int keys);     // tunnels dug and filled
    __forceinline void put_start(Level *level, Player *player, int number, int x, int y);
    __forceinline void put_start_of_player(Level *const &level, int x, int y);
    __forceinline void count_resources();
    __forceinline void drop_held();
    __forceinline void show_page(int page);
    void settle_objects(RECT *tiles);   // what stands on tiles whose ground has changed put at its height
    void put_point(Position at);               // what an entry is put with, at a tile
    int move_start_to_dry_tile(int player);
    void add_noise(int times, float amount, float factor, int flat);       // heights by noise
    void kinds_by_height(RECT tiles);   // kinds by height, in the whole level
    void roughen_kinds(float smooth);   // the kinds of the ground made uneven, at random
    void level_shown(Level *level);            // slot 8: a level shown
    int check_starting_points(int says_missing);
    int check_objects(int removes);
    void open_preview(int style);
    void show_preview(int show);        // the dialog it has open slid, or its screen made again
    void view_changes();                // told before a view changes its level or its layer
    void destruct();                    // the destructor
    MapEditor *own_deleting_destructor(unsigned flags);  // slot 3: the deleting destructor
    void object_clicked(Held<MapObject> clicked);       // slot 27: the left button on an object
    void remove_player(int player);     // a player and what it has in the level gone
    void remove_building(Building *building);       // a building gone, and those it carries
    int bound_heights(int how);         // the heights brought within their bounds: 2 each
                                        // alone, 1 all of them moved, 0 if any is out
    void paint_kinds(RECT tiles, int keys);     // the ground's kind painted
    void tile_clicked(int x, int y);    // slot 28: the left button on a tile
    int put_chosen(Position tile);      // what's chosen put on a tile: whether it could be
    __forceinline int put_with_text(const Position &tile, ByteText &text);
    __forceinline void add_player(const Position &tile);
    int limit_slopes(RECT tiles, int whole, unsigned mode);
    void refresh_buildings(PlayerPart *part);   // a player's buildings brought up to date
    void show_points();                 // the points of the level shown as objects
    void list_entries(int what, int race);     // the lines of the panel's list made again
    void redraw_tiles(RECT tiles, unsigned what);   // tiles changed: what's drawn of them again
    void mark_at(int x, int y);         // inline: what's held at the mouse marked at a tile
    void show_chosen();                 // what's chosen shown in the window beside the panel
    int make_chosen();                  // what's held to put made again: whether there is such a thing

    int field_870;                      // 1 at first
    int is_marking;                     // whether something is shown at the mouse
    int ground_kind;                    // the terrain's kind to paint
    int brush_tiles;                    // the brush's size in tiles
    int height_step;                    // its force, for the heights
    RECT preview_place;                 // where the dialog it opens goes
    int height_shape;
    int heights_brush_tiles;            // 8 at first
    int noise_force;                    // the brush's force, for the noise and the slopes
    int heights_brush;                  // the brush's size in the heights' mode (0x200)
    int heights_changed;                // 0 at first, and after the heights changed (tile_clicked)
    int kind_button;                    // the terrain's kind whose button is pressed
    int kinds_brush_tiles;              // the brush's size in tiles, of the other modes,
    int kinds_brush;                    // and its index in the kinds' mode (0x100)
    int laid_brush;                     // which of two things is shown at the mouse
    int race;
    int footprint;                      // 0 at first
    int facing;
    int object_line;                    // -1 at first
    int unit_line;                      // -1 at first
    int field_8cc;                      // 0 at first
    BYTE unknown_8d0[8];
    int can_put;                        // whether what's at the mouse may be put there
    BYTE unknown_8dc[4];
    int player;
    int life;                           // the health to put with: 25, 50, 100 or another
    int alive_share;
    CountedObject *chosen;              // held
    int resource_step;                  // the brush's force, for the resources
    int resources;                      // the resources in the level
    int field_8f8;                      // 0 with a new level
    Names group_b_names[5];             // what the mode 0x10000 puts: for each of its five
    int group_b_counts[5];              // buttons the entries' names, how many there are,
    int field_b68[5];
    int group_b_pressed;                // and by bit the buttons pressed
    Names group_a_names[5];             // the same for the mode 0x8000
    int group_a_counts[5];
    int field_dec[5];
    int group_a_pressed;
    CountedObject *last_joined_building;  // held
    Names single_names[3];              // and for the mode 0x2000, but one button at a time:
    int single_counts[3];
    int single;                         // its number
    int tunnel_set;                     // the tunnels' looks: which sixteen,
    unsigned tunnel_looks;              // and which of those, by bit: one of them at random
    int tunnel_size;
    int marks_tunnels;                  // whether the tunnels under the brush are marked
    int shows_tunnels;                  // whether the view shows what's under the ground
    int only_marks_tunnels;             // whether the button 0x52c is pressed
    char laid_entry_names[4][0x20];     // the entries' names of what's laid from tile to tile
    int laid;                           // and which of them is chosen
    CountedObject *held_object;         // the object put with the mouse, held
    ByteTextArray race_1_buildings;     // names: eight lists
    ByteTextArray race_2_buildings;
    ByteTextArray race_3_buildings;
    ByteTextArray race_1_units;
    ByteTextArray race_2_units;
    ByteTextArray race_3_units;
    ByteTextArray neutral_objects;
    ByteTextArray artefacts;
    CountedObject *point_objects[16];   // the starting points' objects, by player, held
    int starting_point_entry;
    int point_entry;                    // the entry of the points' objects
    int marker;
    int last_x;                         // the tile of the last step,
    int last_y;
    int buttons;                        // and the mouse's buttons
    RECT field_1118;                    // tiles, empty at first,
    RECT marked_tiles;                  // those marked under the brush,
    RECT field_1138;
    BYTE brush_shape[30][30];           // the brush's shape (shape_brush), one more each way
    BYTE unknown_14cc[8];
    Dialog *pages[9];                   // its windows, held
    int page;                           // the panel's state
    MenuWindow *menu;                   // the menu on the bar
    int question_answer;
};

#ifdef PORT
// Both files of the current level under a map's name, or neither: 1 if they
// were (src/maps.cpp)
int save_map(const char *name);
#endif

#endif
