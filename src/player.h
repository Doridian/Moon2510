// The players. Player is a player for the whole game; for each
// level (g_levels, Level) it makes a PlayerPart, its part
// in that level, which is the object the script natives for players get.
// Only what our code reads is a field; the bytes between are unknown_, by
// offset.
#ifndef E2150_PLAYER_H
#define E2150_PLAYER_H

#include <math.h>
#include "array.h"
#include "research.h"
#include "params.h"
#include "part.h"
#include "ai.h"
#include "level.h"
#include "misheader.h"

class PlayerPart;
class PlayerPartArray;
class Level;
class UnitCommand;

class CountedObject;
class GameInterface;
class Mission;
class MapObject;
class RunningScript;
class Building;
class ObjectWithOrdersArray;
class CActive;
class FileStream;
class Transport;

// A player (0x2f0 bytes)
class Player {
public:
    // The vtable, by the functions in its slots. Their parameters' types
    // aren't known beyond their size; our code calls none of them.
    virtual int own_class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual Player *deleting_destructor(unsigned flags);   // the deleting destructor
    virtual void FUN_006ffb70();
    virtual void FUN_006ffb80();
    // sets the number, the colour, the race and the name, and makes the parts
    // in each level (PlayerPart)
    virtual int set_up(int bits, int colour, int race, int how_controlled, int shown,
                       const WCHAR *name);
    virtual int tick(int a);
    virtual void empty_part(int a);
    virtual void level_added(Level *level, int base);              // a part made for a level
    virtual void level_removed(Level *level, int everything_goes);  // and destroyed with it

    static const Vftable vftable;

    Player *construct();                // the constructor
    void destruct();                    // the destructor

    void enable_research(const char *name, int enabled);  // EnableResearch's
    void enable_building(int a, const char *name, int enabled);  // EnableBuilding's
    void set_has_units_limit(int enabled);  // the military units limit on or off
    void set_units_limit(int limit);    // the military units limit
    int has_units_limit();             // whether it's on
    int get_units_limit();              // the military units limit
    PlayerPart *part_in(int level);             // its part in a level, by the level's index
    void start_sending_money_to_base();  // tick_campaign's, for every player, as a mission ends
    const WCHAR *name_characters();      // its name's characters
    void set_name(const WCHAR *name);        // its name: SetName's
    void copy_name(WideText *out);            // its name, shared
    void set_picture(const PlayerPictureId *from);  // its picture set
    PlayerPictureId get_picture();      // and returned
    PlayerResearch *get_research();     // its research and production
    // Its production records: one added (PlayerResearch::add_or_find_record), one changed
    // (PlayerResearch::change_record), one gone
    // (PlayerResearch::remove_record), one moved to another's place
    // (PlayerResearch::move_record), and each of its parts told
    void add_design(ProductionRecord *record);
    void change_design(ProductionRecord *record);
    void remove_design(int id);
    void move_design(int id, int other);
    void forget_tab_units_in(Level *level, int a);  // its special tab without that
                                                    // level's units
    void hide_level(Level *level);              // its bit in every cell of the level,
                                                // in both layers (g_unseen_cells)
    void uncover_level(Level *level, int layer);            // its friends' bits out of
                                                // the level's cells in a layer
    void ally_with(WORD bits);          // the players by their bits and it made allies
    int first_alliance_offer();         // the first player whose offer it has, or -1
    void set_orbit_building(Building *building);    // orbit_building set, held
    void forget_orbit_building(Building *building);  // let go of, if it's that one
    void list_parts_in_others_bases(PlayerPartArray *parts);  // its parts whose is_base is 2 and
                                        // whose level is_level_taking_part allows, into an array
    int has_part_at(int level);         // whether it has a part in the level that is_level_taking_part
                                        // allows
    PlayerPart *get_mission_part();     // its part in the mission, or 0
    PlayerPart *get_base_part();        // its part in the base, or 0
    void set_transport(Transport *transport);       // its transport set, held
    int can_call_transport_to(MapObject *object);  // whether the transport is on its way
                                        // to or from the object's level
    void call_transport_to(MapObject *object);  // the transport called to the object's
                                        // level (the command 0x112)
    void keep_event_position(const Position *position);  // a position kept among the
                                        // last three, unless it's the last one
    int units_limit_left();             // what's left of the military units limit
    void use_units_limit(int amount);   // more of it used
    void give_back_units_limit(int amount);  // and less
    int is_transport_at(Building *building);        // whether the transport is
                                        // at it (Building::is_transport_here_or_coming's)
    int ticks_until_transport(Building *building);  // Building::seconds_to_transport's: ticks
    CountedObject *get_script_unit(int number);  // GetScriptUnit_467's
    void set_script_unit(int number, CountedObject *object, int may_be_off_map);  // GetScriptUnit_468's
    void add_order_without_command(CActive *vehicle);  // an order for a vehicle, without a command
    // A unit put into its special tab (AddUnitToSpecialTab's), at a place or
    // at the end (-1), or taken out
    void change_special_tab(CountedObject *unit, int added, int place);
    void buy_sight_of(int player, PlayerPart *part);        // another player's sight had for
                                        // a minute, for 5000 of the part's money
    void tick_lent_views();             // that sight's ticks
    int sum_money_on_its_way();         // GetMoneySentToOrbit_1003's
    ResearchAi *get_research_ai();      // what plays a computer's research
    void take_over_research(Player *other);     // native_take_over_research's

    void put_lists_from_save();         // PlayerPart::put_groups_from_save for each of its parts
    void add_lab(Building *lab);                // a lab added
    void remove_lab(Building *lab);             // and removed
    // What its parts pass on (PlayerPart::send_money_from to
    // PlayerPart::order_arrived, PlayerPart::add_transport_from_orbit,
    // PlayerPart::time_between_parts)
    void ask_for_money_transport(Building *building);
    void money_transport_back(CActive *vehicle, Building *building, int money);
    void vehicle_destroyed(CActive *destroyed);
    void send_orbit_transport();
    void send_next_transport();
    void money_transport_ended(CActive *a);
    void money_brought_to_orbit(CActive *a);
    void send_orbit_transport_for(Building *building);
    void carry_out_orbit_order(UnitCommand *command, PlayerPart *part);  // 0x124's, 0x125's
    void take_back_order(int level, int number);  // 0x126's: an order taken back
    void order_from_orbit(CActive *a, int b, int c, int d, int e);
    void free_room_when_up(CActive *a, int count, int speed);
    void order_arrived(int a, int x, int y, int z, int angle, int number,
                       CountedObject *orderer);     // one on its way arrived
    int send_ordered_vehicle(UnitCommand *command, PlayerPart *part, CountedObject *orderer,
                             int a, int b, int c, int d);  // one sent: 0 if it couldn't be
    void tick_orders();                 // the orders of a tick
    void tick_money_on_its_way();
    void send_transport(Building *building);        // a vehicle sent for a building, or the
                                        // building kept waiting
    void tick_money_transports();       // the vehicles waiting, of a tick
    void set_ai_script(RunningScript *script);  // for its first part's AI
    int read_unseen_cells(Stream *stream);      // its bits of the cells (g_unseen_cells) read
    int write_unseen_cells(Stream *stream);     // and written
    void add_transport_from_orbit(CActive *a);
    int time_between_parts(PlayerPart *from, PlayerPart *to);       // the time from a
                                        // part's level to another's

    // Diplomacy (src/diplomacy.cpp): the players by their bits made its
    // allies, neutrals or enemies, unless they include itself
    void make_allies(WORD bits);
    void make_neutrals(WORD bits);
    void make_enemies(WORD bits);
    void set_alliance_offer(int player, int offered); // the player's offer of an alliance
                                                // to it, made or taken back

    // The research queue (src/research.cpp)
    void finish_researching(int item);  // the item researched (AddResearch's): out of the queue
    int queue_with_needed_items(int item, int *refused);  // the item queued, after the ones it needs:
                                        // whether any was; refused: 1 if one it needs is held back
    void research_item(int item);        // the same (0x152)
    void take_out_of_queue(int item);   // the item out of the queue, paid back, and what needs it
    void hold_or_go_on(int item);       // the item held, or let go on
    void take_out_dependent_items(int item);  // the items that need it out of the queue
    void labs_changed();                // the number of labs changed: the rate and times again
    int index_in_queue(int item);       // the item's entry in the queue, or -1
    int time_at_research_rate(int time);  // a time at the player's rate (rate(), out of line)
    __forceinline int rate(int time) { return (int)(time * research_rate); }
    void begin_research_entry();        // the entry chosen (field_140) begun, if it can be
    void tick_research();               // the research of a tick (the player's tick,
                                        // Player::tick)
    int pay_for_research(int amount, ResearchQueueEntry *entry); // the amount paid for the entry
    SortedNumberArray *get_open_items();  // its research's field_24
    ResearchQueue *get_research_queue();  // its queue
    int queued_item_count();            // how many in its queue

    // Whether the entry's item has what it needs
    __forceinline int ready(int i)
    {
        PlayerResearch *research = this->research;
        return research->has_needed_items(research_queue.elements[i].item_index);
    }
    // The first entry not held whose item has what it needs, or -1
    __forceinline int first_ready()
    {
        int count = research_queue.count;
        for (int i = 0; i < count; i++) {
            BYTE state = research_queue.elements[i].queue_state;
            if ((state == 0 || state == 2) && ready(i))
                return i;
        }
        return -1;
    }
    // The entries numbered from 1, the held ones -1
    __forceinline void renumber()
    {
        int count = research_queue.count;
        int number = 1;
        for (int i = 0; i < count; i++) {
            if (research_queue.elements[i].queue_state != 1)
                research_queue.elements[i].queue_number = number++;
            else
                research_queue.elements[i].queue_number = -1;
        }
    }

    BYTE unknown_04[4];
    PlayerPart *parts[4];               // its parts, by level (Player::set_up makes them)
    WideText name_text;                   // its name: SetName's
    PlayerPictureId picture;
    int race;                           // the race: GetRace's
    WORD player_bit;                    // the player's bit (Player::set_up sets it):
                                        // GetIFF's
    BYTE unknown_32[2];
    int number_in_game;                 // its number: its place in g_players
    int colour;                         // its colour's number (Player::set_up's argument):
                                        // its own at first
    // Other players by their bits (player_bit), as diplomacy (src/diplomacy.cpp)
    // keeps them: its allies, its friends (itself and its allies; each of
    // its parts has a copy), the rest, its neutrals and its enemies
    // (all but itself at first). IsNeutral and IsEnemy test another
    // player's bit against the neutrals and the enemies.
    WORD allies;
    WORD lent_views;                    // the players whose view it has for a time
                                        // (lent_view_ticks),
    WORD views_not_lent;                // and the rest: all bits at first
    WORD friends;
    WORD not_friends;
    WORD neutrals;
    WORD enemies;
    BYTE unknown_4a[2];
    int control;                        // src/playercontrol.h; AddResearch and native_take_over_research
                                        // update research_ai only while it's a computer's
    int outlives_level;                 // 0, and it's destroyed with a level (tell_level_destroyed)
    int is_shown;                       // 1 while the game shows one of its parts
                                        // (PlayerPart::set_game_interface): only then its units get a
                                        // voice (CActive::own_set_up)
    PlayerResearch *research;           // its research and production (src/research.h), made by
                                        // the constructor
    ResearchAi *research_ai;            // made by the constructor, counted
    int is_before_first_tick;           // PlayerResearch::FUN_005294e0 is called at the next tick
    int has_units_limit_set;            // EnableMilitaryUnitsLimit's
    int units_limit;                    // SetMilitaryUnitsLimit's
    int units_limit_used;               // how much of the limit is used (units_limit_left)
    WORD alliances_offered;             // the players it has offered an alliance, by bit
    WORD alliances_received;            // the players who have offered it one, by bit,
    NumberArray alliance_offer_numbers;  // and by number (Player::set_alliance_offer)
    int money_sent_to_orbit;            // GetMoneySentToOrbit_440's
    int orbit_send_count;               // how many times money was sent there,
    int orbit_send_count_told;          // as it was when Player::money_brought_to_orbit last spoke of it,
    int orbit_messages_told;            // and how many of its 5 messages were said
    Building *orbit_building;           // its building of kind 0x1c, held
                                        // (PlayerPart::add_building, PlayerPart::remove_building)
    ObjectArray *buildings_waiting_for_transport;  // buildings waiting for a vehicle
                                                   // (send_transport)
    ObjectArray *buildings_being_served;  // buildings (Player::money_transport_back)
    int building_transports_out;        // how many of its vehicles are away for them, 5 at
                                        // most (send_transport),
    int building_transports_by_level[4];  // and by level
    int money_transport_out;            // 1 as one is sent, 0 once it's back
                                        // (Player::money_transport_ended)
    ObjectArray *waiting_money_transports;  // those waiting (Player::tick_money_transports)
    int orbit_transport_out;            // 1 while the building of kind 0x1c has one out
                                        // (Player::send_orbit_transport)
    MoneyTransferArray money_on_its_way;  // money on its way (MoneyTransfer)
    OrderedVehicleArray ordered_vehicles;  // the vehicles ordered (Player::tick_orders)
    OrderedVehicleArray orders_on_their_way;  // and those on their way (Player::order_arrived)
    OrderedVehicleArray orders_on_their_way_up;  // those on their way up, or lost: the room they
                                        // take until their ticks are over (Player::free_room_when_up)
    int vehicles_awaited;               // how many vehicles it waits for or has out,
    int vehicles_awaited_by_level[4];   // and by level (Player::free_room_when_up)
    int field_128;                      // 0 at first
    ResearchQueue research_queue;       // its research queue: the order 0x116 adds to it
                                        // (carry_out_player_command's ResearchQueueEntry)
    int research_index;                 // the queue's entry being researched, or -1
                                        // (Player::finish_researching)
    ObjectArray *labs;                  // its labs (Player::add_lab)
    int lab_count;                      // its labs: none, and nothing is researched
                                        // (labs_changed); the rate is g_research_rates's by it
    int labs_by_level[4];               // its labs by level: Player::pay_for_research shares a payment
                                        // among the parts by them, over field_148
    float research_rate;                // the rate research takes time at (labs_changed)
    int ticks_to_research_payment;      // the ticks to the next payment, from 20
                                        // (Player::tick_research); 0 as an entry is begun
                                        // (begin_research_entry)
    int research_payment_short;         // 1 while a payment is short: the entry waits for the next
                                        // (Player::tick_research)
    int research_payment;               // what's left to pay for the entry being researched over
                                        // the twentieths of its time (labs_changed;
                                        // begin_research_entry divides it by the labs too)
    int pays_from_first_level;          // flipped at each payment: 0, the parts pay from the last
                                        // level down, else from the first (Player::pay_for_research)
    Transport *transport;               // its transport between the base and the mission, held
                                        // (PlayerPart::add_building makes it with the base's first
                                        // building of kind 0x1d)
    TransportArray *transports_from_orbit;  // transports (Player::add_transport_from_orbit)
    Position event_positions[3];        // the last positions keep_event_position was given
    BYTE unknown_18a[2];
    int event_position_ticks[3];        // 30 seconds of ticks for each, as it's given
    int next_event_position;            // which of the three is next
    int script_data[20];                // the scripts' data (GetScriptData, SetScriptData);
                                        // the constructor clears 20, the loader reads 20
    CountedObject *script_units[20];    // the scripts' units (GetScriptUnit_467 and
                                        // _468), held
    int script_unit_may_be_off_map[20];  // and whether each may lack bit 1
    int can_give_units;                 // native_set_can_give_units sets it
    int can_give_money;                 // native_set_can_give_money sets it
    int is_research_paused;
    int is_production_paused;
    OrderArray special_tab_units;       // the units in its special tab (AddUnitToSpecialTab's),
                                        // held (Player::tick)
    int lent_view_ticks[16];            // the ticks each player's view is left (lent_views)
};

// A level (0x1c4 bytes; constructor Level::construct, which load_level_file calls before
// place_level puts it in g_levels)
class Level {
public:
    virtual int own_class_bits();
    virtual int read(Stream *stream);                   // read, and
    virtual int write(Stream *stream);                  // written (src/levelsave.cpp)
    void destruct();                    // the destructor
    virtual Level *own_deleting_destructor(unsigned flags);  // the deleting destructor
    virtual void FUN_006ffb70();
    virtual void empty_grid();

    static const Vftable vftable;

    // The ground's normals (g_ground_normal_scales) after a change in a rectangle
    // (src/terrain.cpp)
    int find_ground_normal_scales(const RECT *edges, int skip);

    BYTE unknown_04[4];
    RECT edges;                         // its edges, in tiles: a RECT, as
                                        // IsPointLocated_450 hands it to PtInRect
    ByteText name_key;                  // its name: the .lnd's, a language key
    WideText title;                     // its title
    Mission *mission;                   // its mission (Mission::construct, given the level),
                                        // counted
    int map_scale;                      // what the map view shows of it (set_map_scale)
    unsigned map_bits;                  // bits: 8 to 11, whose sight the map view shows:
                                        // the player's own, its allies', neutrals', enemies'
    int map_base_height;                // the .lnd's map base height: the height redraw_map_tile's
                                        // height colours count from; 0x800 at first
    int map_colour_height;              // the height per one of those colours; 0x10 at first
    int border;                         // the .lnd's border, in tiles (work_out_tiles walls it
                                        // off)
    int least_passable_cells;
    int roomy_square_size;
    int mission_ticks;                  // GetMissionTime's
    int is_land_unsaved;
    MissionHeader header;               // its .mis's header (the constructor, Level::construct,
                                        // copies it)
    int daylight;                       // between the tile set's pair of words at
                                        // g_light_of_tile_sets, by the world tick's low 14 bits
                                        // (Level::daylight_now)
    int wind_x;                         // the wind: x, y and strength (world_set_wind_command sets
    int wind_y;                         // them), how far a tick moves the weather
    int wind_strength;                  // (Weather::step_rain_or_snow), and what it
    int weather_move_x;                 // turns to
    int weather_move_y;
    int weather_move_strength;
    Weather weather;                    // its weather
    PointTable points;                  // its points by number
    DelayedObjectArray waiting_effects;  // what DelayedObject has it make later
    LevelObjectArray waiting_objects;   // the objects Level::add_waiting_object gives it
    int field_1bc;
    int field_1c0;

    // The constructor: a .mis's header, or 0 for none
    Level *construct(const MissionHeader *header, class RunningScript *script);
    // The .lnd after its magic and size, put at x and y; number is the
    // level's, -1 for a .lnd alone; and written, under a name
    int ReadLnd(Stream *stream, const GUID *id, int width, int height, unsigned version,
                int x, int y, int number);
    int SaveLnd(const char *name, const GUID *id, unsigned version);
    int ReadMisBody(Stream *stream, unsigned version);
    int WriteMisBody(Stream *stream, unsigned version);
    int left_edge();                    // its edges: left, top, right, bottom
    int top_edge();
    int right_edge();
    int bottom_edge();
    int get_border();                   // its border
    int make_flat(int width, int height, int x, int y);     // flat, of a size in tiles
    void player_added(Player *player);          // a player made: its mission told
    void player_removed(Player *player);        // and destroyed
    int work_out_tiles(int a);
    void finish_loading();              // load_game_called's, once a saved game is read
    int tick(unsigned bits);            // a tick (src/level.cpp)
    void find_players_parts();          // Mission::find_parts for its mission,
    void forget_players_parts();        // and Mission::forget_parts
    void set_numbered_point(unsigned point, int x, int y, int z, WORD w);  // a point set
    void add_storm_without_rain(int a, int b, int c, int d, int e, int f, int g, int h);  // what a
                                        // storm has beside rain, alone
    // Its points one after the other (MFC's GetStartPosition and
    // GetNextAssoc)
    PointTable::Entry *first_numbered_point();
    PointTable::Entry *next_numbered_point(PointTable::Entry *position, unsigned *point,
                                           int *x, int *y, unsigned *z, WORD *w);
    void fade_longest_at(int x, int y);
    void clear_cell_darkness();         // its cells of g_cell_darkness cleared
    int is_bad_weather();
    int is_raining();
    int is_snowing();
    int is_tile_in_effect(int x, int y);
    int can_snow();                     // the tile set 0,
    int can_rain();                     // 1 to 3,
    int can_rain_meteors();             // 5 to 7,
    int can_have_wind();
    void set_daylight(int light);       // its light set, its objects told
    int daylight_now();                 // the light for the time of day
    int is_heavy_snow_in_cell(int x, int y, int z);
    int is_heavy_rain_at_tile(int x, int y, int z);
    void place_artefact_later(int id, int tile_x, int tile_y, int layer, int script_number,
                              int message_kind, int ticks);
    void tick_waiting_artefacts();
    void add_waiting_object(CountedObject *object);
    int read_land_grids(const char *file);      // its .lnd's grids read again,
    int read_changed_grids(Stream *stream, const char *name);       // its .lnd's grids read
                                        // (by its name), and what changed in them,
    int write_grid_changes(Stream *stream, const char *name);       // and written
    int read_members(Stream *stream);           // what isn't in its grid read,
    int write_members(Stream *stream);          // and written (src/levelsave.cpp)

    // A point by its number: its x and y (in tiles), its bit 16 and its bits
    // from 17, from the level's points; 0 if there's no such point
    int numbered_point(unsigned point, int *x, int *y, unsigned *z, WORD *w);
    void add_snow(int x, int y, int radius, int grow, int stay, int fade, int strength);      // Snow's
    void add_rain_storm(int a, int b, int c, int d, int e, int f, int g, int h, int i);  // Storm's
    void add_meteor_rain(int a, int b, int c, int d, int e, int f, int g, int h,
                         int i, int j);  // MeteorRain's, the last two -1
    void add_wind(int a, int b, int c, int d, int e);       // Wind's
    void strike_lightning(int a, int b, int c);  // Lighting's
    void drop_meteor(int a, int b, int c);    // Meteor's
    int ground_changed(const RECT *tiles, int layer);   // the tiles changed, to be shown
    int remake_regions(const RECT *tiles, int layer);   // their regions made again
    void add_rain(int x, int y, int radius, int grow, int stay, int fade, int strength);      // Rain's

    // The wind set, and another it turns to, by how it changes: inline in
    // the console's commands (world_set_wind_command, world_add_wind_command)
    __forceinline void set_wind(int x, int y)
    {
        weather_move_x = wind_x = x;
        weather_move_y = wind_y = y;
        weather_move_strength = wind_strength = (int)sqrt((double)(x * x + y * y));
    }
    __forceinline void set_wind(int x, int y, int strength)
    {
        weather_move_x = wind_x = x;
        weather_move_y = wind_y = y;
        weather_move_strength = wind_strength = strength;
    }
    __forceinline void change_wind(int x, int y)
    {
        weather_move_x = wind_x + x;
        weather_move_y = wind_y + y;
        weather_move_strength = (int)sqrt((double)(weather_move_x * weather_move_x + weather_move_y
                                                   * weather_move_y));
    }
};

// The levels: the surface and the tunnels (place_level fills it)
extern "C" Level *g_levels[4];

// A level's index in g_levels, or -1: inline in GetWorldNum, IsInWorld,
// PlayerPart::set_level, native_put_player_camera and Mission::find_parts
static inline int level_index(const Level *level)
{
    for (int i = 0; i < 4; i++)
        if (g_levels[i] == level)
            return i;
    return -1;
}

// Values sorted, for the entries of a parameter group (0x20 bytes; PlayerPart::read
// reads a part's from a saved game)
struct SortedValues {
    unsigned group_id;                  // an entry's id: its group in the high word; -1 at first
    SortedNumberArray values;           // the values
    SortedValues *next;                 // the next
};

// A player's part in one level (0x2cc bytes)
class PlayerPart {
public:
    virtual int own_class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual PlayerPart *deleting_destructor(unsigned flags);  // the deleting destructor
    virtual void set_message_time();
    virtual void FUN_006ffb80();
    virtual int carry_out_waiting_orders(int a);
    virtual void release_all();
    virtual void leave_level(Level *level);

    void add_money(int amount);         // AddMoney's
    void set_money(int amount);         // SetMoney's
    int money_with_held();              // GetMoney's
    void enable_building(const char *name, int enabled);  // EnableBuilding's
    void enable_research(const char *name, int enabled);  // EnableResearch's
    void set_can_send_money(int enabled);  // EnableSendingToBase's
    Level *get_level();                 // its level
    PlayerResearch *get_research();     // its player's research
    PartAi *get_ai();                   // what plays it, if a computer does
    GameInterface *get_game_interface();  // while it's the part that's shown
    WORD get_player_bit();              // ScriptedUnit::own_recycle_percent's
    void refund(int amount, int reason);         // money in
    void pay(int amount, int reason);            // money out, summed by reason
    void say(int message, int a);                // a message, by its number (g_messages_of_hidden_parts's)
    // Whether another part is one of a friend's, of an enemy's, of a neutral
    // player's; 0 for none
    __forceinline int is_friend(PlayerPart *other)
    {
        if (!other)
            return 0;
        return other->player->player_bit & friends;
    }
    __forceinline int is_enemy(PlayerPart *other)
    {
        if (!other)
            return 0;
        return player->enemies & other->player->player_bit;
    }
    __forceinline int is_neutral(PlayerPart *other)
    {
        if (!other)
            return 0;
        return player->neutrals & other->player->player_bit;
    }
    void research_item_done(int item, int a); // a research item the player now has
    void record_added(int id);          // a production record added
    void change_designs(int id, int other, int change);  // one gone (0), changed (1, 2) or
                                        // moved to the other's place (3)
    void building_enabled(int entry, int enabled);  // a building enabled or not
    void tell_interface_research_enabled(int item, int enabled);  // a research item enabled or not
    int carry_out_player_command(UnitCommand *command);  // carries out a player's command, by type
    ObjectArray **buildings_slot();     // its buildings (0 until the first is added)

    // src/part.cpp's
    void set_player(Player *player);            // its player set
    void set_game_interface(GameInterface *game);  // shown, or no longer (0)
    void set_level(Level *level, BYTE base);                // its level set
    int get_level_index();              // its level's index
    ObjectArray **get_sources();
    void add_power_source(Building *building);      // added to the sources
    void remove_power_source(Building *building);   // and removed
    void put_groups_from_save();        // slot 291 of each unit with a list
    int has_ally_with_ai();             // whether an ally's part here has the AI's bit 0
    void receive_money(int amount, int reason);  // money in, summed by reason
    void take_money(int amount);        // money out, not summed
    int take_units_limit(int amount);   // the amount taken of the military units limit:
                                        // 0 if there's less left
    void give_back_units_limit(int amount);  // and given back to it
    void take_back_added_money(int amount);  // AddMoney taken back
    PartStatistics *bring_statistics_up_to_date();  // its record brought up to date
    int score();                        // the score
    static int __stdcall light_of_day(int time);    // 0 to 100 by the time of day, 0 to 255
    void lab_added(Building *lab);              // its player's Player::add_lab
    void lab_removed(Building *lab);            // its player's Player::remove_lab
    SortedNumberArray *get_open_items();  // its player's Player::get_open_items
    ResearchQueue *get_research_queue();  // its player's research queue
    int time_at_research_rate(int time);  // its player's Player::time_at_research_rate
    int carry_out_for_objects(UnitCommand *command, OrderArray *objects);   // carries out a
                                        // command given to several objects
    void make_group(OrderArray *objects);           // 0x115: a unit with a list made of them
    void give_units(int player, OrderArray *objects);           // 0x121: given to an ally
    void send_money(int player, int amount);    // 0x122: money given to an ally
    void give_script(GUID script, OrderArray *objects);         // 0x123: their script
    void say_for_unit(MessageSoundArray *voice, int message, int a);  // a unit's message
    void say_for_unit_at(MessageSoundArray *voice, int message, const Position *position,
                         int a);        // the same, its position kept
    void say_at(int message, const Position *position, int a);              // PlayerPart::say with
                                        // a position kept
    ObjectArray **get_carried_buildings();
    ObjectArray **get_copulas();        // copulas's
    ObjectArray **get_laser_walls();    // laser_walls's
    OrderedVehicleArray *get_ordered_vehicles();  // its player's ordered_vehicles
    void ask_for_third_music();         // the game's GameInterface::ask_for_third_music
    void add_vehicle(CActive *vehicle, int kind, CountedObject *building);  // a vehicle added
    void remove_vehicle(CActive *vehicle, int kind);        // and removed
    void add_building(Building *building);          // a building added
    void remove_building(Building *building);       // and removed
    void add_carried_building(Building *carrier, Building *building, int told);
                                        // one carried by another (Building::add_to_part)
    void remove_carried_building(Building *carrier, Building *building);    // and from it
    void add_copula(CountedObject *object);     // to copulas
    void remove_copula(CountedObject *object);  // and from it
    void add_laser_wall(Building *building);        // to laser_walls
    void remove_laser_wall(Building *building);     // and from it
    void event_for_ai(int a, int b, int c, int d, int e,
                      CountedObject *f);        // the AI's PartAi::order_failed
    void show_reach_change(Building *building, int a);      // the game's
                                                            // GameInterface::show_reach_change
    UnitListArray **groups_slot();      // where its unit lists are
    VehicleArray **vehicles_slot();     // and its vehicles
    // An id and a number for a new unit with a list, by the ones its others
    // have; the second counts those with units in their lists only
    void name_for_new_group(int *id, int *number);
    void name_for_new_group_of_used(int *id, int *number);
    void add_group(UnitList *unit);             // a unit with a list added
    void remove_group(UnitList *unit);          // and removed
    void object_changed(CActive *unit, int a);          // the game's
                                                        // GameInterface::object_changed: with 3
                                                        // after
                                        // a shield (CActive::buy_shield)
    void labs_changed();                // the player's labs changed
    void give_building_number_back(MapObject *object, int value);  // a value out of the sorted words
                                        // of the object's parameter group
    Building *get_or_make_transport_centre();  // its transport centre, one chosen if there's
                                        // none
    int take_building_number(Building *building);   // a number for a building
    int sum_of_sources();               // the sum of Building::power_available over the sources
    // Its player's functions, passed on
    void send_money_from(Building *building);       // a building with money to send
    void add_order_without_command(CActive *vehicle);
    void find_money(int amount);        // money found: its own, and its record's
    void buy_better_shields();          // the better shield bought for each of its buildings that
                                        // hasn't it, once its player can
    void say_waiting_messages();        // the messages waiting, of a tick
    void buy_sight_of(int player);      // another player's sight bought (buy_sight_of)
    void money_transport_back(CActive *a, Building *b, int c);
    void vehicle_destroyed(CActive *a);
    void money_transport_ended(CActive *a);
    void money_brought_to_orbit(CActive *a);
    void send_orbit_transport_for(Building *building);
    void order_from_orbit(CActive *a, int b, int c, int d, int e);
    void free_room_when_up(CActive *a, int count, int speed);
    void enable_command_type(int type, int enabled);  // a command enabled or not
    void order_arrived(int a, int x, int y, int z, int angle, int number,
                       CountedObject *orderer);
    int is_command_disabled(int type);  // whether it's disabled
    int is_command_enabled(int type);   // whether it's enabled
    void set_building_type_recycle_percent(int type, BYTE percent);  // a building type's recycle percent, or
                                                                     // all
    int get_building_type_recycle_percent(int type);
    void set_unit_recycle_percent(BYTE percent);  // its units'
    int get_unit_recycle_percent();
    void add_transport_from_orbit(CActive *a);
    int time_between_parts(PlayerPart *from, PlayerPart *to);
    // An object to the supply center that has it already, or the best
    // (best_supply_building), or kept in objects_to_supply until there's one
    void send_to_supply_building(CountedObject *object, int a);
    Building *best_supply_building(CountedObject *object, Building *but);       // the best of
                                        // them, by who it has, how far it is and
                                        // how many wait
    void supply_unit(Building *, CountedObject *object, int tick);
    int count_transport_centres();      // how many buildings of kind 0x1d it has
    Building *get_transport_centre();
    int choose_transport_centre(Building *building, int chosen); // that set, or another found
    void make_transport(Building *building);        // the player's transport made
    SortedNumberArray *researched_items();  // the research's sorted words for its level
    int has_ai_bits(BYTE bits);        // whether headquarters_tasks has the bits
    // The units waiting at a building of kind 8, once it is gone: another is found
    // for each (best_supply_building)
    void supply_units_again(Building *building, ObjectWithOrdersArray *waiting);
    int set_ai_bit(BYTE bit, int set);      // a bit of headquarters_tasks; clear, the AI is told
    int set_ai_feature(BYTE bit, int a);  // the AI told of a bit
    int unseen_resources();             // the resources left where its player hasn't seen
    int minable_resources(int *mines);  // the resources left for its mines, and how many
    int has_no_enemy_left();            // whether no enemy or neutral has anything here
    int count_harvesters();             // how many of its vehicles have the kind 0x4c00101
    int count_carriers();               // and 0x10c00101, their electronics not 0x400
    int count_working_mines();          // how many of its buildings are kinds 9, 0x1e, 0x1f
    int count_working_transport_bases();  // and 0xb, 0x1f, set to be on and on
    int has_money_to_send(int *money);  // whether it has money to send, and how much
    // What a script lets it do (src/partlimits.cpp)
    int is_near_starting_place(int x, int y, int); // whether a tile is near a friend's starting
                                                   // place

    static const Vftable vftable;

    PlayerPart *construct();            // the constructor

    int get_colour();                   // its friends
    int sees_cell(int x, int y, int z);     // whether its player sees the point's cell
    int is_part_enemy(PlayerPart *part); // its player's enemies, neutrals and
    int is_part_neutral(PlayerPart *part); // friends against the other's bit
    int is_part_friend(PlayerPart *part);
    void destruct();                    // the destructor
    // Orders for its next tick: a production record added, one changed, and
    // a command given to several objects (the live ones of the list)
    void order_record_added(const ProductionRecord *record);
    void order_record_changed(const ProductionRecord *record);
    void order_command(UnitCommand *command, ListSlot *objects);
    int get_player_number();            // its +0x1c, the player's number

    BYTE unknown_04[4];
    Player *player;                     // its player (set_player)
    Level *level;                       // its level (set_level)
    int level_index;                    // its level's index in g_levels, or -1
                                        // (set_level); EnableBuilding passes it on
    GameInterface *game_interface;      // the game (g_interface) while it shows this part, else 0
                                        // (GameInterface::show_part, through
                                        // PlayerPart::set_game_interface)
    WORD player_bit;                    // its player's bit (set_player)
    BYTE unknown_1a[2];
    int player_number;                  // the player's number: GetNumber's (set_player)
    WORD friends;                       // its player's friends, which IsAlly
                                        // tests another player's bit against
    WORD lent_view;
    BYTE is_base;                       // 1 the base's part, 0 the mission's
                                        // (Transport::own_add_script_commands names them so);
                                        // Player::pay_for_research's message, short of money, is 5 for
                                        // 1, else 4
    BYTE unknown_25[3];
    // Its lists, each made as its first object is added
    ObjectArray *sources;               // buildings (PlayerPart::add_power_source) whose
                                        // Building::power_available it sums
    ObjectArray *buildings;             // its buildings (PlayerPart::add_building)
    ObjectArray *carried_buildings;     // more buildings (add_carried_building): research is told
                                        // to them
    ObjectArray *copulas;               // more objects (PlayerPart::add_copula)
    UnitListArray *unit_lists;          // the units with lists (add_group), sorted by their
                                        // +0x158
    int field_3c;                       // 0 at first
    VehicleArray *vehicles;             // the vehicles (add_vehicle)
    SortedValues *sorted_values;        // sorted words by a parameter group, linked
    int money;                          // money
    unsigned message_time;              // the world's ticks over 64, a byte
                                        // (PlayerPart::set_message_time)
    MessageTimes message_times;         // when each message was last said
    MessageSoundArray *voice;            // what its messages are said with, by the race; 0
                                        // unless its player has a part shown
    unsigned last_message_tick;         // the tick a message was last said at
    MessageTimeArray waiting_messages;  // the messages waiting to be said
    OrderArray objects_to_supply;       // objects Building::add_waiting_unit gives the first
                                        // building of kind 8
    int has_waiting_order;              // 1 once an order waits (PendingOrder)
    PendingOrderArray pending_orders;   // the orders waiting
    Building *transport_centre;         // a building of BUILDING_TRANSPORT_CENTER, held; it knows
                                        // it's the one
    int can_send_money;                 // whether it can send money to base
                                        // (Building::is_door_ready): EnableSendingToBase's
    BYTE headquarters_tasks;            // bits 1, 2, 4 and 8 (PlayerPart::set_ai_bit)
    BYTE unknown_129[3];
    PartAi *ai;                         // made by the constructor
    int is_in_statistics;               // native_set_in_statistics sets it
    PartStatistics statistics;          // its record: money by reason, counts
    ObjectArray *laser_walls;           // more buildings (PlayerPart::add_laser_wall)
    int near_building_turn;             // whose turn it is (CActive::next_building_of_kind); 0 at first
    SortedNumberArray disabled_commands;  // the types of the commands disabled
    BYTE building_recycle_percents[0x25];  // what is recycled of a building, by type, in percent:
                                      // 0x32 each at first
    BYTE unit_recycle_percent;        // and of a unit
    BYTE unknown_2c6[2];
    int starting_place_distance;      // 0x200 at first: tiles (is_near_starting_place)
};

// The number of the lowest bit set, or 0 (__stdcall)
extern "C" int __stdcall lowest_bit(WORD bits);

// What a unit takes of the military units limit (__stdcall)
extern "C" int __stdcall unit_cost(CActive *unit);
// The same, but 0 for one that isn't counted
extern "C" int __stdcall counted_unit_cost(CActive *unit);

// The players, by number (make_enemy reads their bits and masks)
extern "C" Player *g_players[16];

// Players' bits, whose view is shown: Player::uncover_level calls redraw_map_cell for the cells
// they had
extern "C" WORD g_sight_shown_bit;          // the player's bit
extern "C" WORD g_map_sight_players;        // and those whose sight the map view shows
// The level shown and the player whose view it is
extern "C" Level *g_map_level;
extern "C" Player *g_shown_player;

// The players' commands 0x11d to 0x120 (carry_out_player_command), by the two players'
// numbers (src/diplomacy.cpp)
extern "C" void __stdcall make_enemy(int number, int other);    // SetEnemy's
extern "C" void __stdcall make_neutral(int number, int other);  // SetNeutral's
extern "C" void __stdcall offer_alliance(int number, int other);  // SetAlly's
extern "C" void __stdcall answer_alliance_offer(int number, int other, int accept);

// How many players there are: the highest number taken, and one; inline in
// native_show_player, a function of its own at count_players
inline int player_count()
{
    int last = -1;
    for (int i = 0; i < 16; i++)
        if (g_players[i])
            last = i;
    return last + 1;
}

// The names of two of the diplomacy natives, for their errors
extern "C" const char g_set_enemy_name[];  // SetEnemy
extern "C" const char g_set_neutral_name[];  // SetNeutral

// A part's player's number
static inline int number_of(const PlayerPart *player)
{
    return player->player_number;
}

// A part's player's bit
static __forceinline WORD bit_of(const PlayerPart *part)
{
    return part->player->player_bit;
}

#endif
