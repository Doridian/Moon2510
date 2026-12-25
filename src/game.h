// The object at g_interface (GameInterface, 0x81c bytes; made as a game
// starts and destroyed as it ends). Only what our code calls or reads is declared.
#ifndef E2150_GAME_H
#define E2150_GAME_H

#include <windows.h>
#include "string.h"
#include "position.h"
#include "interface.h"
#include "objects.h"

class Level;
class PlayerPart;
class UnitList;
class CountedObject;
class Stream;
class Position;
class CActive;
class CountedObject;
class Building;
class MapObject;
class UnitCommand;
class Dialog;
class BuildingTip;
class SelectionPage;
class BuildPage;
class BuildingsPage;
class PlatoonsPage;
class VehiclesPage;
class Stream;
struct Vftable;
template <class T> class Held;          // src/building.h

// Its base: the vtable and one word (constructor SavedObject::construct). The counted
// base, CountedObject, shares four of its six slots.
class SavedObject {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read from a stream: field_4
    virtual int write(Stream *stream);                  // written to one
    virtual SavedObject *deleting_destructor(unsigned flags);  // the deleting destructor
    virtual void FUN_006ffb70();
    virtual void FUN_006ffb80();

    static const Vftable vftable;

    SavedObject *construct();           // the constructor

    DWORD field_4;                      // 0 at first
};

// The music of a level (0x44 bytes; the game's field_288;
// src/music.cpp): the race's tracks, played one after another by what goes on
class LevelMusic : public SavedObject {
public:
    static const Vftable vftable;

    LevelMusic *construct();            // the constructor
    void destruct();                    // the destructor
    LevelMusic *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written

    void set_race(int race);            // another race's: from the start
    void count_tracks();                // its tracks counted
    void ask_for_third_kind();          // kind 3 asked for, at this tick
    void tick_music();                  // a tick: every 61, another if none plays
    void play_next_of_kind(int kind);   // the next of a kind played

    int race;                           // the race, 1 to 3
    int track;                          // which track of its kind plays, or -1
    int last_kind;                      // the last one's kind
    int last_of_first_kind;             // the last of each kind: 1,
    int last_of_second_kind;            // 2,
    int last_of_third_kind;             // and 3, or -1
    int times_in_row;                   // how often in a row the last of kind 3 was
    int third_kind_asked;               // kind 3 asked for,
    int asked_tick;                     // and at which tick, or -1
    int ticks_to_look;                  // the ticks to the next look
    const struct MusicValues *tracks;       // its tracks
    int first_kind_count;               // how many of kind 1,
    int second_kind_count;              // 2,
    int third_kind_count;               // and 3
    int playing_kind;                   // the kind playing, or 0
};

// The slots are written by tools/vtable.py (00730f90 0073d138)
class GameInterface : public SavedObject {
public:
    virtual void begin_game();          // a game begins
    virtual int update_interface(int a);
    virtual void show_level_if_none(Level *level);     // a level shown first: its part's
    virtual void level_destroyed(Level *level, int b);        // and one destroyed
    virtual int cursor_over_object(MapObject *object);  // the cursor's number
                                                // over an object, and over a tile
    virtual int cursor_over_tile(int x, int y);
    virtual int ticks_since_click();
    virtual int interface_key_pressed(unsigned key, BYTE state);  // a key pressed
    virtual int interface_key_released(BYTE key);  // and let go
    virtual int mouse_moved_over_map(const Position *position, BYTE keys);
    virtual int left_dragged(const Position *from, const Position *position, BYTE keys);
    virtual int left_pressed_on_map(const Position *position, int a);
    virtual int left_released_on_map(const Position *position, int b);
    virtual int right_pressed_on_map(const Position *position, int b);
    virtual int right_let_go_on_map(const Position *position, int b);
    virtual int right_released_on_map(const Position *position, int b);
    virtual int right_clicked_on_map(const Position *position, int a);
    virtual int double_clicked_on_map(const Position *position, int b);
    virtual int interface_message(Dialog *window, unsigned message, int id, int param);
                                        // the procedure of the game's windows
                                        // (menu_page_procedure)
    virtual void choose_cursors();      // the cursors, by what's selected
    // What's shown and selected of a level, by index, or -1 for all, forgotten;
    // pages: the panel's pages emptied too
    virtual void forget_level(int index, int pages);
    virtual void left_clicked_object(Held<MapObject> object);  // the left button on an object
    virtual void tile_right_clicked(int x, int y);  // and on a tile
    virtual void give_up_level();
    virtual int cursor_of_object(MapObject *object);
    virtual int cursor_of_tile(int x, int y);
    virtual class MenuWindow *get_menu_window();      // the menu on the bar

    static const Vftable vftable;

    GameInterface *construct();         // the constructor
    void destruct();                    // the destructor
    GameInterface *own_deleting_destructor(unsigned flags);  // slot 3: the deleting destructor
    void game_loaded();                 // a game loaded: its menu, and the files forgotten
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    CActive *single_selected_vehicle();  // the one vehicle selected, or 0
    void make_selection_tabs();         // the panel brought up to date
    void show_tile(int x, int y, int layer);        // the view brought to a tile

    // Text to the console in a level: SetConsoleText2's, and with a colour,
    // SetConsoleTextCol2's
    void show_mission_end();            // tick_campaign's, as a mission ends
    // The interface told of a change in diplomacy between two players, by
    // number: 0 allied, 1 neutral, 2 enemies, 3 an alliance offered, 4 one
    // refused (as src/diplomacy.cpp passes them)
    void diplomacy_changed(int number, int other, int change);
    void set_console_text(Level *level, const WCHAR *text);
    void set_coloured_console_text(Level *level, int colour, const WCHAR *text);
    void get_end_question(WideText *out);         // the question whether the mission ends
    PlayerPart *get_part();             // the player's part that's shown: native_put_player_camera acts for
                                        // it alone
    void show_text(const ByteText &text);           // native_show_film's
    void set_console_wide_text(Level *level, const WideText &text); // SetConsoleText's
    void set_coloured_console_wide_text(Level *level, int colour, const WideText &text);
        // SetConsoleTextCol's
    void unit_list_changed(UnitList *unit, CountedObject *object);     // native_take_unit's
    int select_too(CountedObject *object);          // native_select_unit's, with its flag set
    int select_alone(CountedObject *object);        // native_select_unit's, with it clear

    // What a player's part (src/part.cpp) tells it while it's shown
    void building_added(Building *building);        // a building added
    void building_removed(Building *building);      // and removed
    void object_added(CountedObject *object);       // a carried building or one of the part's
                                                    // field_280 added
    void object_removed(CountedObject *object);     // and removed
    void show_reach_change(Building *building, int a);
    void ask_for_third_music();
    void unit_list_added(UnitList *unit);           // a unit with a list added
    void unit_list_removed(CountedObject *unit);    // and removed
    void vehicle_added(CActive *vehicle, int kind, CountedObject *building);  // a vehicle added
    void vehicle_removed(CActive *vehicle);         // and removed
    void research_item_done(int item, int a);       // a research item done
    void record_changed(int id, int other, BYTE change);  // a production record changed
    void record_added(int id);                      // and added
    void object_changed(CActive *unit, int a);
    void labs_changed();                            // the player's labs changed
    void building_enabled(int entry, int enabled);  // a building enabled or not
    void FUN_005e4480(int item, int enabled);       // a research item: it does nothing
    void show_part(PlayerPart *part);               // another part shown, or none with 0

    // What's selected
    ListSlot *selected_here();          // the level's
    int unselect(CActive *unit);                // one no longer, or with 0 none
    int select(CActive *object, int told, int level);                  // an object selected
    int select_only(CountedObject *object, int a);
    int has_painting_vehicle();         // whether one is the player's, of the kind 0x20c00000,
                                        // with its slot 232 set
    int select_like(BYTE by, BYTE how, MapObject *like);          // the objects a click
                                        // or a drag finds selected
    int has_mixed_vehicles();           // whether there's one of a kind 0x20000 after the
                                        // first, the first a vehicle of the player's
    void find_commands();               // the commands it can be given found
    // The objects in a rectangle selected (how 0 or 1; 0: the others no longer) or not,
    // and those the rectangle covers as the camera shows it
    int select_in_rectangle(int x1, int y1, int x2, int y2, int layer, BYTE how);
    int select_in_camera_rectangle(int x1, int y1, int x2, int y2, int layer, int camera, BYTE how);
    void left_clicked();                // the left button on an object or a tile, by what the
                                        // mouse is doing
    int more();                         // whether another is held after it, inline
    void order_building_put();          // the building being put ordered
    void commands_changed();            // the commands what's selected can be given, again
    void drop_gone_selected();          // what the tick's update does each 15 ticks:
    void drop_gone_from_groups();
    void refresh_status_line();
    void refresh_levels();              // the levels in levels_to_refresh brought up to date
    void send_player_files();           // the player's files sent to the other machines
    void interface_shown();             // the game shown: a player's files given to it
    int cursor(int index);              // inline: a cursor,
    CountedObject *only();              // and the one selected, 0 for none or several
    CActive *own_building();            // the building of its own that is, or 0
    int can_order_selected();           // whether the first is the player's and takes orders
    void give_up_mouse_action(int a);
    void show_selection_again(int a, int b, int c);  // what the interface shows of it, again
    SelectionCommandArray *get_commands();  // the commands it can be given
    void mark_level_of(MapObject *object);      // the object's level's bit in changed_levels set

    // An item of a page pressed (src/pages.cpp)
    void press_page_object(CountedObject *object, int a, int ctrl, int shift,
                           int anothers);  // selected; another player's too, if it's seen
    void look_at_object(CountedObject *object, int anothers);   // looked at
    void press_unit_list(int index, int a, int ctrl);  // a unit with a list, by its place
    void look_at_unit_list(int index);
    void choose_building(int id);       // a building chosen to be put somewhere
    void choose_builder_building(int id);
    void press_menu_command(MenuCommand *command, int index);
    void select_one_of_selected(int place);  // one of those selected, by its place, alone
    void look_at_selected(int place);   // it's looked at,
    void look_at_first_selected();      // and the first one
    void look_at_order(int order);      // where an order of the first one's queue goes
    int is_alone(CountedObject *object);    // inline: whether it's all that's selected
    void leave_order();                 // and what hide_mouse_marks does, without what follows

    // The interface's windows and panels
    void close_window();                // as close_building_tip, inline (src/interface.cpp)
    void close_building_tip();          // the building's tip closed, while it's shown
    void show_first_tab();              // the first tab chosen, while the panel's shown
    void show_tab(int tab);             // a tab chosen
    void hide_mouse_marks();            // the drag or the order's place no longer shown
    void format_time(int hour, int minute, WideText *out);            // a time, as text
    void format_wind(int strength, int x, int y, WideText *out);             // and a wind
    void forget_shown_money();          // the money shown again: it's unknown,
    void refresh_money();               // and now
    void resume_or_refresh(int resumed);  // the game let go on, or a dialog brought up to date
    void show_pause(int paused, int a);     // the pause shown in the console's place
    void show_pause_if_paused(int a);   // the same while it's paused
    void forget_shown_status();         // what the panel shows of the weather and the time again
    void find_voices();                 // the voices found
    int set_group_for_made(int group);  // the group a building's vehicles of the kind the mouse
                                        // is over go to: 0 without one
    void screen_size_changed();         // the screen made in the state 3 (set_panel_places)
    int press_command_key(int key, int pressed);  // a key's command, given
    void do_interface_command(int command, int pressed, int a);
    void show_next_tab();               // the next tab,
    void show_next_production_tab();    // and the labs' panel's
    void choose_order_cursor(int keys);
    BuildingGroupsArray *get_building_groups();
    int index_in_building_groups(CountedObject *building);  // a building's place in it, or -1
    int index_of_group_button(int group, BuildingGroups *building);  // a group's, for one building
    Level *get_shown_level();           // the level of the part it shows
    int is_later_record(const ProductionRecord *record);  // is_record_kept's, by the player's race
    void switch_later_record_of_race(const ProductionRecord *record);  // and switch_later_record's
    void put_in_building_group(CActive *vehicle, Building *building);
    // The tiles the mouse is over or drags over, within the level's edges;
    // and in the grid's cells
    void get_shown_tiles(RECT *out);
    void get_shown_cells(RECT *out);

    void cancel_mouse_action();         // what the mouse is doing given up: escape, the right
                                        // button
    int dialog_key_pressed(int key, int *paused);  // a key while a dialog's shown: whether it's
                                        // one of the four commands' it opens and closes
    void switch_construction_dialog();  // the three dialogs' commands
    void switch_research_dialog(int a);
    void switch_upgrade_dialog();
    void switch_alliances_dialog();     // the allies' dialog, in a game of one level
    void give_money_to_owner_allies();  // money given: with 0 to those selected's owner's allies,
    void show_give_money();             // and with 1
    // Where the view goes
    void look_at_production_target();   // where the building selected sends what it makes
    void look_at_last_event();          // the last places something happened, one after another
    void switch_following();            // the unit selected followed, or no longer
    void show_object_called(CountedObject *object);  // to an object,
    void keep_view(int number);         // where the view is, kept,
    void go_back_to_view(int number);   // and gone back to
    void select_next_unit();            // the player's next unit
    void look_at_transport_source();    // where the first transporter selected takes things from,
    void look_at_transport_target();    // and where it puts them
    // The groups, by number: made of what's selected, and selected
    void make_group(int group);
    void select_group(int group);
    // A building of a kind (find_building_entry's) chosen to be put somewhere
    void choose_building_of_kind(int kind, int second);

    // The commands (src/orders.cpp): one given to what's selected, or sent
    // to the machines of a game of several, with the objects it's for (0:
    // what's selected)
    void give_command(UnitCommand *command, OrderArray *objects);
    // Commands given to what's selected
    void pause_research(BYTE paused);        // 0x163: the research paused or not, and nothing chosen
    void pause_production(BYTE paused);      // 0x164: the production, the same way
    void buy_better_shields();          // 0x165: better shields for all buildings
    void record_orders(int on);         // the orders recorded from now on, or no longer
    void record_orders_quickly(int on);  // the same for the quick recording
    void show_buildings_tab();          // the buildings' tab chosen, if it has a page
    void show_platoons_tab();           // the units with lists',
    void show_vehicles_tab();           // the vehicles'
    int encode_command(BYTE **out, UnitCommand *command, OrderArray *objects);          // encoded:
                                        // how many bytes
    BYTE compare_with_last_command(NumberBlock *last, NumberBlock *changed);  // what's selected
                                        // against the last command's: 1 the same, 2 more
                                        // after them, 3 some gone, 0 neither (changed: all)
    // Several commands given at once, from a dialog: those that differ by
    // their targets alone are sent as one, for the targets
    void give_commands(CommandArray *commands);
    void send_record_added(const ProductionRecord *record);  // a production record added,
    void send_record_changed(const ProductionRecord *record);  // and one changed: sent too
    int encode_record(BYTE **out, const ProductionRecord *record);  // encoded: how many bytes
    // A message from a machine, by its first byte
    void message_received(const BYTE *message, int size, int player);
    void command_received(const BYTE *message, int size, int player);  // a command's
    void carry_out_command(PlayerPart *part, UnitCommand *command, ListSlot *objects,
                           int player);  // carried out
    void read_record_message(const BYTE *message, int size, ProductionRecord *record);  // a record
                                        // read
    void player_files_received(const BYTE *message, int size, int player);  // a player's files'
                                        // ids
    // The ids two dialogs show and what they're called: in a game of several
    // machines something was to be done with them, and nothing is
    void ignore_script_names(IdArray *ids, class WideTextArrayInUse *names);
    void list_script_files(IdArray *ids, class ByteTextArrayInUse *names, class NumberArray *kinds);
    // The second in Lost Souls, whose linker made one of all the empty
    // functions of three arguments
    void FUN_004c62b0(IdArray *ids, class WideTextArrayInUse *names, class NumberArray *kinds);
    void split_numbers(int split, int *numbers, int count);    // the numbers' low words put
                                        // before their high ones, or back
    // Those an order or a click makes, by the command's type
    void give_record_command();         // COMMAND_BEGIN_RECORD
    void give_record_end_command();     // COMMAND_END_RECORD
    void give_quick_record_command();   // COMMAND_BEGIN_QUICK_RECORD
    void give_quick_record_end_command();  // COMMAND_END_QUICK_RECORD
    void give_repeat_command();         // COMMAND_REPEAT_RECORD_EXECUTION
    void give_carry_out_command();      // COMMAND_EXECUTE_RECORD
    void repeat_recorded_orders();      // the same, while there's a recording
    void carry_out_recorded_orders();   // the same, and then there's none
    void give_research_command(int item);  // COMMAND_RESEARCH_ITEM: a research item queued
    void give_research_out_command(int item);  // 0x153: taken out of the queue
    void give_research_hold_command(int item);  // 0x154: held back, or no longer
    void give_produce_command(int a, BYTE b);  // COMMAND_PRODUCE
    void give_player_command(int a);   // 0x19, with a player's number
    void offer_alliance(int other);    // 0x15b: an alliance with the player offered
    void make_neutral(int other);      // 0x15a: the player made neutral
    void make_enemy(int other);        // 0x159: and an enemy
    void answer_alliance_offer(int other, int accept);  // 0x15c: the player's offer answered
    void give_units_to(int a);         // 0x15d: the selected vehicles given to an ally
    void give_money_to(int a, int b);  // 0x15e: money given to an ally
    void give_script_to_units(TransportOrder a); // 0x15f: another script for the selected units
    void take_back_order(int a);        // 0x162: an order from orbit taken back
    void move_design(int a, int b);     // 0x156: a design moved in the list
    void remove_design(int a);          // 0x155: a design taken off the list
    void send_ticks_a_turn(int a);      // 0xac: how many ticks a turn has
    void send_ticks_between_messages(int a);  // 0xad: how many between two messages
    void send_machine_gone(BYTE a);     // 0xae: a machine that's gone
    void make_game_faster();            // COMMAND_INCREASE_SPEED
    void make_game_slower();            // COMMAND_DECREASE_SPEED
    void make_game_normal_speed();      // COMMAND_DEFAULT_SPEED
    void switch_pause();                // COMMAND_PAUSE: paused, or let go on

    PlayerPart *part;                   // the player's part it shows
    ListSlot selected[4];               // what's selected, by level
    int level_index;                    // the level shown: its index
    int is_first_update;                // 1 at first
    UnitGroupArray groups;              // the groups
    int chosen_group;                   // -1 at first: the group chosen, in its high word
    OrderMarks order_marks;
    BuildingGroupsArray building_groups;  // buildings and the groups their vehicles go to
    CursorTable cursors;                // the cursors: a number for each of what's under the mouse
    unsigned clicked_frame;             // a tick: 10000 before the start at first
    int clicked_cursor;
    BYTE mouse_state;                   // what the mouse is doing: 0 nothing, 1 to 4
    BYTE drag_keys;
    BYTE unknown_206[2];
    int usual_cursor;
    int order_cursor_shown;
    BYTE click_place_kind;
    BYTE unknown_211[3];
    int click_command;                  // the command a click gives; 2 at first
    int is_putting_building;
    int has_building_to_order;
    int building_to_order;              // -1 at first
    int pressed_x;                      // a tile, or -1
    int pressed_y;
    Position drag_from;                 // where a drag began
    Position drag_to;                   // and where it is
    int drag_camera_direction;
    int right_button_down;
    SelectionCommandArray selection_commands;  // the commands what's selected can be given
    KeptViewArray kept_views;
    int next_unit_indices[4];         // -1 at first
    int ticks_to_refresh_pages;
    int offer_ticks_left;
    int ticks_to_refresh_commands;      // 15 at first
    int field_288;
    BYTE recording_state;               // the vehicles held (1) or their orders kept (2): the
                                        // orders COMMAND_BEGIN_RECORD and
                                        // COMMAND_BEGIN_QUICK_RECORD; 0 neither
    BYTE unknown_28d[3];
    int shown_tab;
    int vehicles_sort;
    Position last_event_place;          // its third word 0xffff at first
    BYTE unknown_29e[2];
    int last_event;                     // -1 at first
    LaterOrders later_orders;
    WideText console_texts[4];          // the console's text, by level
    LevelMusic level_music;
    CountedObject *tip_building;        // held
    unsigned levels_to_refresh;         // levels, by bit
    int changed_levels;
    int reach_ticks_left;               // -1 at first
    int changed_reaches;
    int is_defeated;                    // while set, Defeat says nothing of other players
    int ticks_to_first_refresh;         // -1 at first
    Dialog *dialog;                     // the dialog shown, held
    class MenuWindow *menu_window;      // the menu on the bar, or 0
    SelectionPage *selection_page;      // the panel's pages, held: of what's selected,
    BuildPage *build_page;              // of what can be built,
    BuildingsPage *buildings_page;      // of the buildings,
    PlatoonsPage *platoons_page;        // of the units with lists,
    VehiclesPage *vehicles_page;        // of the vehicles
    int page_tabs[5];                   // and their tabs, by index
    int shown_money;                    // the money shown, -1 for none
    int shown_source_power;
    unsigned shown_temperature;         // the weather shown, 0x80000000 for none
    unsigned shown_wind_x;
    unsigned shown_wind_y;
    WideText shown_console_text;
    BYTE shown_hour;                    // the time shown, 0xff for none
    BYTE shown_minute;
    BYTE unknown_386[2];
    BuildingTip *building_tip;          // a building's tip, held
    int tip_mouse_x;
    int tip_mouse_y;
    int building_tip_shown;             // above 0 while the tip is shown
    VoiceArray voices;                  // the voices of what's on the map
                                        // (GameInterface::find_voices)
    int own_pause_count;
    int paused_by_own;
    NumberBlock last_sent_numbers;      // what the last command sent named (encode_command),
    NumberBlock changed_numbers;
    NumberBlock last_own_numbers;       // and what this machine's last did
    BYTE *waiting_bytes;                // commands waiting to be sent,
    int waiting_size;                   // and how many bytes
    BYTE *encoded;                      // a command encoded,
    int encoded_room;                   // and how many bytes there's room for
    NumberBlock last_objects_by_player[16];  // the objects its last command was for, by player
    ListSlot message_objects;           // and those a message's is for
    FilesOfPlayer files_by_player[16];  // and the players' files, by player
    int sends_commands;                 // while set, a command given goes to the others in a
                                        // game of several machines
};

extern "C" GameInterface *g_interface;

#endif
