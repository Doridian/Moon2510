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
    virtual int FUN_0045cb20();
    virtual int FUN_0046bfa0(Stream *stream);           // read from a stream
    virtual int FUN_0046c6e0(Stream *stream);           // written to one
    virtual Player *deleting_destructor(unsigned flags);   // the deleting destructor
    virtual void FUN_006ffb70();
    virtual void FUN_006ffb80();
    // sets the number, the colour, the race and the name, and makes the parts
    // in each level (PlayerPart)
    virtual int FUN_0046ce50(int bits, int colour, int race, int how_controlled, int shown,
                             const WCHAR *name);
    virtual int FUN_0046df20(int a);
    virtual void FUN_0046df00(int a);
    virtual void FUN_0046d030(Level *level, int base);             // a part made for a level
    virtual void FUN_0046d0d0(Level *level, int everything_goes);  // and destroyed with it

    static const Vftable vftable;

    Player *construct();                // the constructor
    void destruct();                    // the destructor

    void FUN_00473380(const char *name, int enabled);   // EnableResearch's
    void FUN_004733d0(int a, const char *name, int enabled);    // EnableBuilding's
    void FUN_00473510(int enabled);     // the military units limit on or off
    void FUN_00473520(int limit);       // the military units limit
    int has_units_limit();             // whether it's on
    int get_units_limit();              // the military units limit
    PlayerPart *part_in(int level);             // its part in a level, by the level's index
    void FUN_00473630();                // FUN_00571440's, for every player, as a mission ends
    const WCHAR *name_characters();      // its name's characters
    void FUN_0046ddc0(const WCHAR *name);    // its name: SetName's
    void copy_name(WideText *out);            // its name, shared
    void FUN_0046de70(const Type_0046de70 *from);   // its field_1c set
    Type_0046de70 FUN_0046dea0();       // and returned
    PlayerResearch *get_research();     // its research and production
    // Its production records: one added (PlayerResearch::add_or_find_record), one changed
    // (PlayerResearch::change_record), one gone
    // (PlayerResearch::remove_record), one moved to another's place
    // (PlayerResearch::move_record), and each of its parts told
    void FUN_0046f830(ProductionRecord *record);
    void FUN_0046f870(ProductionRecord *record);
    void FUN_0046f8c0(int id);
    void FUN_0046f910(int id, int other);
    void LS_0046e880(Level *level, int a);  // its special tab without that
                                                    // level's units
    void FUN_0046f990(Level *level);            // its bit in every cell of the level,
                                                // in both layers (g_unseen_cells)
    void FUN_0046fbc0(Level *level, int layer);             // its friends' bits out of
                                                // the level's cells in a layer
    void FUN_0046fc70(WORD bits);       // the players by their bits and it made allies
    int FUN_00470340();                 // the first player whose offer it has, or -1
    void FUN_00470360(Building *building);          // orbit_building set, held
    void FUN_004703b0(Building *building);          // let go of, if it's that one
    void FUN_00472a50(PlayerPartArray *parts);  // its parts whose is_base is 2 and
                                        // whose level FUN_005729e0 allows, into an array
    int has_part_at(int level);         // whether it has a part in the level that FUN_005729e0
                                        // allows
    PlayerPart *FUN_004729f0();         // its part in the mission, or 0
    PlayerPart *FUN_00472a20();         // its part in the base, or 0
    void set_transport(Transport *transport);       // its transport set, held
    int FUN_00472f60(MapObject *object);        // whether the transport is on its way
                                        // to or from the object's level
    void FUN_00472ff0(MapObject *object);       // the transport called to the object's
                                        // level (the command 0x112)
    void keep_event_position(const Position *position);  // a position kept among the
                                        // last three, unless it's the last one
    int units_limit_left();             // what's left of the military units limit
    void use_units_limit(int amount);   // more of it used
    void give_back_units_limit(int amount);  // and less
    int FUN_00473090(Building *building);           // whether the transport is
                                        // at it (Building::FUN_00434680's)
    int FUN_00473190(Building *building);           // Building::FUN_004346a0's: ticks
    CountedObject *get_script_unit(int number);  // GetScriptUnit_467's
    void LS_00475090(int number, CountedObject *object, int may_be_off_map);  // GetScriptUnit_468's
    void LS_00473b60(CActive *vehicle);         // an order for a vehicle, without a command
    // A unit put into its special tab (AddUnitToSpecialTab's), at a place or
    // at the end (-1), or taken out
    void LS_00475560(CountedObject *unit, int added, int place);
    void LS_00475760(int player, PlayerPart *part);         // another player's sight had for
                                        // a minute, for 5000 of the part's money
    void LS_00475810();                 // that sight's ticks
    int FUN_004739b0();                 // GetMoneySentToOrbit_1003's
    ResearchAi *get_research_ai();      // what plays a computer's research
    void FUN_0046f960(Player *other);           // FUN_0058db40's

    void FUN_0046ce30();                // PlayerPart::FUN_004c8000 for each of its parts
    void FUN_0046e2f0(Building *lab);           // a lab added
    void FUN_0046e680(Building *lab);           // and removed
    // What its parts pass on (PlayerPart::send_money_from to
    // PlayerPart::FUN_004ce330, PlayerPart::FUN_004cf5a0,
    // PlayerPart::FUN_004cf5c0)
    void FUN_00470410(Building *building);
    void FUN_004706b0(CActive *vehicle, Building *building, int money);
    void FUN_004709e0(CActive *destroyed);
    void FUN_004710c0();
    void send_next_transport();
    void FUN_00471430(CActive *a);
    void FUN_00471490(CActive *a);
    void FUN_00471650(Building *building);
    void FUN_00471870(UnitCommand *command, PlayerPart *part);          // 0x124's, 0x125's
    void FUN_00472070(int level, int number);   // 0x126's: an order taken back
    void FUN_00472170(CActive *a, int b, int c, int d, int e);
    void FUN_004725e0(CActive *a, int count, int speed);
    void FUN_00472650(int a, int x, int y, int z, int angle, int number,
                      CountedObject *orderer);      // one on its way arrived
    int FUN_00472340(UnitCommand *command, PlayerPart *part, CountedObject *orderer,
                     int a, int b, int c, int d);   // one sent: 0 if it couldn't be
    void FUN_00472760();                // the orders of a tick
    void FUN_004738c0();
    void send_transport(Building *building);        // a vehicle sent for a building, or the
                                        // building kept waiting
    void FUN_00471660();                // the vehicles waiting, of a tick
    void FUN_0046d000(RunningScript *script);   // for its first part's AI
    int FUN_0046c660(Stream *stream);           // its bits of the cells (g_unseen_cells) read
    int FUN_0046cda0(Stream *stream);           // and written
    void FUN_00472bf0(CActive *a);
    int FUN_00472e90(PlayerPart *from, PlayerPart *to);             // the time from a
                                        // part's level to another's

    // Diplomacy (src/diplomacy.cpp): the players by their bits made its
    // allies, neutrals or enemies, unless they include itself
    void make_allies(WORD bits);
    void make_neutrals(WORD bits);
    void make_enemies(WORD bits);
    void FUN_004702b0(int player, int offered); // the player's offer of an alliance
                                                // to it, made or taken back

    // The research queue (src/research.cpp)
    void FUN_0046e170(int item);        // the item researched (AddResearch's): out of the queue
    int LS_004700b0(int item, int *refused);   // the item queued, after the ones it needs:
                                        // whether any was; refused: 1 if one it needs is held back
    void FUN_0046e880(int item);         // the same (0x152)
    void FUN_0046ea90(int item);        // the item out of the queue, paid back, and what needs it
    void FUN_0046ec50(int item);        // the item held, or let go on
    void FUN_0046ee30(int item);        // the items that need it out of the queue
    void labs_changed();                // the number of labs changed: the rate and times again
    int FUN_0046f0a0(int item);         // the item's entry in the queue, or -1
    int FUN_0046f0d0(int time);         // a time at the player's rate (rate(), out of line)
    __forceinline int rate(int time) { return (int)(time * research_rate); }
    void begin_research_entry();        // the entry chosen (field_140) begun, if it can be
    void FUN_0046f200();                // the research of a tick (the player's tick,
                                        // Player::FUN_0046df20)
    int FUN_0046f5c0(int amount, ResearchQueueEntry *entry); // the amount paid for the entry
    SortedNumberArray *get_open_items();  // its research's field_24
    ResearchQueue *get_research_queue();  // its queue
    int FUN_0046ef10();                 // how many in its queue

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
    PlayerPart *parts[4];               // its parts, by level (Player::FUN_0046ce50 makes them)
    WideText name_text;                   // its name: SetName's
    Type_0046de70 field_1c;
    int race;                           // the race: GetRace's
    WORD player_bit;                    // the player's bit (Player::FUN_0046ce50 sets it):
                                        // GetIFF's
    BYTE unknown_32[2];
    int number_in_game;                 // its number: its place in g_players
    int colour;                         // its colour's number (Player::FUN_0046ce50's argument):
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
    int control;                        // src/playercontrol.h; AddResearch and FUN_0058db40 update
                                        // research_ai only while it's a computer's
    int field_50;                       // 0, and it's destroyed with a level (FUN_00469980)
    int is_shown;                       // 1 while the game shows one of its parts
                                        // (PlayerPart::FUN_004c8230): only then its units get a
                                        // voice (CActive::own_set_up)
    PlayerResearch *research;           // its research and production (src/research.h), made by
                                        // the constructor
    ResearchAi *research_ai;            // made by the constructor, counted
    int field_60;                       // PlayerResearch::FUN_005294e0 is called at the next tick
    int has_units_limit_set;            // EnableMilitaryUnitsLimit's
    int units_limit;                    // SetMilitaryUnitsLimit's
    int units_limit_used;               // how much of the limit is used (units_limit_left)
    WORD alliances_offered;             // the players it has offered an alliance, by bit
    WORD alliances_received;            // the players who have offered it one, by bit,
    NumberArray alliance_offer_numbers;  // and by number (Player::FUN_004702b0)
    int money_sent_to_orbit;            // GetMoneySentToOrbit_440's
    int orbit_send_count;               // how many times money was sent there,
    int orbit_send_count_told;          // as it was when Player::FUN_00471490 last spoke of it,
    int orbit_messages_told;            // and how many of its 5 messages were said
    Building *orbit_building;           // its building of kind 0x1c, held
                                        // (PlayerPart::FUN_004cbae0, PlayerPart::FUN_004cbca0)
    ObjectArray *buildings_waiting_for_transport;  // buildings waiting for a vehicle
                                                   // (send_transport)
    ObjectArray *field_a0;              // buildings (Player::FUN_004706b0)
    int building_transports_out;        // how many of its vehicles are away for them, 5 at
                                        // most (send_transport),
    int building_transports_by_level[4];  // and by level
    int money_transport_out;            // 1 as one is sent, 0 once it's back
                                        // (Player::FUN_00471430)
    ObjectArray *waiting_money_transports;  // those waiting (Player::FUN_00471660)
    int orbit_transport_out;            // 1 while the building of kind 0x1c has one out
                                        // (Player::FUN_004710c0)
    MoneyTransferArray money_on_its_way;  // money on its way (MoneyTransfer)
    OrderedVehicleArray ordered_vehicles;  // the vehicles ordered (Player::FUN_00472760)
    OrderedVehicleArray orders_on_their_way;  // and those on their way (Player::FUN_00472650)
    OrderedVehicleArray orders_on_their_way_up;  // those on their way up, or lost: the room they
                                        // take until their ticks are over (Player::FUN_004725e0)
    int vehicles_awaited;               // how many vehicles it waits for or has out,
    int vehicles_awaited_by_level[4];   // and by level (Player::FUN_004725e0)
    int field_128;                      // 0 at first
    ResearchQueue research_queue;       // its research queue: the order 0x116 adds to it
                                        // (carry_out_player_command's ResearchQueueEntry)
    int research_index;                 // the queue's entry being researched, or -1
                                        // (Player::FUN_0046e170)
    ObjectArray *labs;                  // its labs (Player::FUN_0046e2f0)
    int lab_count;                      // its labs: none, and nothing is researched
                                        // (labs_changed); the rate is DAT_007455a4's by it
    int labs_by_level[4];               // its labs by level: Player::FUN_0046f5c0 shares a payment
                                        // among the parts by them, over field_148
    float research_rate;                // the rate research takes time at (labs_changed)
    int ticks_to_research_payment;      // the ticks to the next payment, from 20
                                        // (Player::FUN_0046f200); 0 as an entry is begun
                                        // (begin_research_entry)
    int research_payment_short;         // 1 while a payment is short: the entry waits for the next
                                        // (Player::FUN_0046f200)
    int research_payment;               // what's left to pay for the entry being researched over
                                        // the twentieths of its time (labs_changed;
                                        // begin_research_entry divides it by the labs too)
    int pays_from_first_level;          // flipped at each payment: 0, the parts pay from the last
                                        // level down, else from the first (Player::FUN_0046f5c0)
    Transport *transport;               // its transport between the base and the mission, held
                                        // (PlayerPart::FUN_004cbae0 makes it with the base's first
                                        // building of kind 0x1d)
    TransportArray *transports_from_orbit;  // transports (Player::FUN_00472bf0)
    Position event_positions[3];        // the last positions keep_event_position was given
    BYTE unknown_18a[2];
    int event_position_ticks[3];        // 30 seconds of ticks for each, as it's given
    int next_event_position;            // which of the three is next
    int script_data[20];                // the scripts' data (GetScriptData, SetScriptData);
                                        // the constructor clears 20, the loader reads 20
    CountedObject *script_units[20];    // the scripts' units (GetScriptUnit_467 and
                                        // _468), held
    int field_23c[20];                  // and whether each may lack bit 1
    int field_28c;                      // FUN_0058e230 sets it
    int field_290;                      // FUN_0058e280 sets it
    int is_research_paused;
    int is_production_paused;
    OrderArray special_tab_units;       // the units in its special tab (AddUnitToSpecialTab's),
                                        // held (Player::FUN_0046df20)
    int lent_view_ticks[16];            // the ticks each player's view is left (lent_views)
};

// A level (0x1c4 bytes; constructor Level::FUN_0055bae0, which FUN_00468bf0 calls before
// FUN_00469000 puts it in g_levels)
class Level {
public:
    virtual int FUN_0045ca40();
    virtual int FUN_0055d340(Stream *stream);           // read, and
    virtual int FUN_0055dde0(Stream *stream);           // written (src/levelsave.cpp)
    void deleting_destructor();         // the destructor
    virtual Level *FUN_0055bdd0(unsigned flags);           // the deleting destructor
    virtual void FUN_006ffb70();
    virtual void FUN_0055cdb0();

    static const Vftable vftable;

    // The ground's normals (g_ground_normal_scales) after a change in a rectangle
    // (src/terrain.cpp)
    int FUN_00618500(const RECT *edges, int skip);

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
    int field_38;
    int field_3c;
    int mission_ticks;                  // GetMissionTime's
    int field_44;
    MissionHeader header;               // its .mis's header (the constructor, Level::FUN_0055bae0,
                                        // copies it)
    int daylight;                       // between the tile set's pair of words at
                                        // g_light_of_tile_sets, by the world tick's low 14 bits
                                        // (Level::FUN_00568340)
    int wind_x;                         // the wind: x, y and strength (world_set_wind_command sets
    int wind_y;                         // them), how far a tick moves the weather
    int wind_strength;                  // (Weather::step_rain_or_snow), and what it
    int weather_move_x;                 // turns to
    int weather_move_y;
    int weather_move_strength;
    Weather weather;                    // its weather
    PointTable points;                  // its points by number
    Class_0073a968 waiting_effects;     // what DelayedObject has it make later
    LevelObjectArray waiting_objects;   // the objects Level::FUN_005687b0 gives it
    int field_1bc;
    int field_1c0;

    // The constructor: a .mis's header, or 0 for none
    Level *FUN_0055bae0(const MissionHeader *header, class RunningScript *script);
    // The .lnd after its magic and size, put at x and y; number is the
    // level's, -1 for a .lnd alone; and written, under a name
    int ReadLnd(Stream *stream, const GUID *id, int width, int height, unsigned version,
                int x, int y, int number);
    int SaveLnd(const char *name, const GUID *id, unsigned version);
    int ReadMisBody(Stream *stream, unsigned version);
    int WriteMisBody(Stream *stream, unsigned version);
    int FUN_00536cf0();                 // its edges: left, top, right, bottom
    int FUN_00536d50();
    int FUN_00536da0();
    int FUN_00536df0();
    int get_border();                   // its border
    int FUN_0055c5d0(int width, int height, int x, int y);  // flat, of a size in tiles
    void FUN_0055d300(Player *player);          // a player made: its mission told
    void FUN_0055d320(Player *player);          // and destroyed
    int work_out_tiles(int a);
    void FUN_0055e7b0();                // load_game_called's, once a saved game is read
    int FUN_00561460(unsigned bits);    // a tick (src/level.cpp)
    void FUN_00561440();                // Mission::FUN_005903d0 for its mission,
    void FUN_00561450();                // and Mission::FUN_005903b0
    void FUN_00562920(unsigned point, int x, int y, int z, WORD w);     // a point set
    void FUN_00567f40(int a, int b, int c, int d, int e, int f, int g, int h);  // what a
                                        // storm has beside rain, alone
    // Its points one after the other (MFC's GetStartPosition and
    // GetNextAssoc)
    PointTable::Entry *FUN_00562a70();
    PointTable::Entry *FUN_00562a80(PointTable::Entry *position, unsigned *point,
                                    int *x, int *y, unsigned *z, WORD *w);
    void FUN_00568030(int x, int y);
    void FUN_00568090();                // its cells of g_cell_darkness cleared
    int FUN_00568100();
    int FUN_00568110();
    int FUN_00568120();
    int FUN_00568130(int x, int y);
    int FUN_00568150();                 // the tile set 0,
    int FUN_00568160();                 // 1 to 3,
    int FUN_00568180();                 // 5 to 7,
    int FUN_005681a0();
    void FUN_005681b0(int light);       // its light set, its objects told
    int FUN_00568340();                 // the light for the time of day
    int FUN_005683e0(int x, int y, int z);
    int FUN_00568420(int x, int y, int z);
    void FUN_00568470(int id, int tile_x, int tile_y, int layer, int script_number,
                      int message_kind, int ticks);
    void FUN_005686e0();
    void FUN_005687b0(CountedObject *object);
    int FUN_0055d5b0(const char *file);         // its .lnd's grids read again,
    int FUN_0055d9a0(Stream *stream, const char *name);             // its .lnd's grids read
                                        // (by its name), and what changed in them,
    int FUN_0055e070(Stream *stream, const char *name);             // and written
    int FUN_0055dc00(Stream *stream);           // what isn't in its grid read,
    int FUN_0055e520(Stream *stream);           // and written (src/levelsave.cpp)

    // A point by its number: its x and y (in tiles), its bit 16 and its bits
    // from 17, from the level's points; 0 if there's no such point
    int numbered_point(unsigned point, int *x, int *y, unsigned *z, WORD *w);
    void FUN_00567f10(int x, int y, int radius, int grow, int stay, int fade, int strength);  // Snow's
    void FUN_00567f80(int a, int b, int c, int d, int e, int f, int g, int h, int i);  // Storm's
    void FUN_00567fc0(int a, int b, int c, int d, int e, int f, int g, int h,
                      int i, int j);    // MeteorRain's, the last two -1
    void FUN_00568000(int a, int b, int c, int d, int e);   // Wind's
    void FUN_00568050(int a, int b, int c);   // Lighting's
    void FUN_00568070(int a, int b, int c);   // Meteor's
    int ground_changed(const RECT *tiles, int layer);   // the tiles changed, to be shown
    int FUN_00562dc0(const RECT *tiles, int layer);     // their regions made again
    void FUN_00567ee0(int x, int y, int radius, int grow, int stay, int fade, int strength);  // Rain's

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

// The levels: the surface and the tunnels (FUN_00469000 fills it)
extern "C" Level *g_levels[4];

// A level's index in g_levels, or -1: inline in GetWorldNum, IsInWorld,
// PlayerPart::set_level, FUN_005884b0 and Mission::FUN_005903d0
static inline int level_index(const Level *level)
{
    for (int i = 0; i < 4; i++)
        if (g_levels[i] == level)
            return i;
    return -1;
}

// Values sorted, for the entries of a parameter group (0x20 bytes; PlayerPart::FUN_004c77c0
// reads a part's from a saved game)
struct SortedValues {
    unsigned group_id;                  // an entry's id: its group in the high word; -1 at first
    SortedNumberArray values;           // the values
    SortedValues *next;                 // the next
};

// A player's part in one level (0x2cc bytes)
class PlayerPart {
public:
    virtual int FUN_0045cc00();
    virtual int FUN_004c77c0(Stream *stream);           // read from a stream
    virtual int FUN_004c7ce0(Stream *stream);           // written to one
    virtual PlayerPart *deleting_destructor(unsigned flags);  // the deleting destructor
    virtual void FUN_004c8100();
    virtual void FUN_006ffb80();
    virtual int FUN_004c86b0(int a);
    virtual void FUN_004ca940();
    virtual void FUN_004caaa0(Level *level);

    void FUN_004c9220(int amount);      // AddMoney's
    void FUN_004c9250(int amount);      // SetMoney's
    int FUN_004c9280();                 // GetMoney's
    void FUN_004cf920(const char *name, int enabled);   // EnableBuilding's
    void FUN_004cf940(const char *name, int enabled);   // EnableResearch's
    void FUN_004cf960(int enabled);     // EnableSendingToBase's
    Level *get_level();                 // its level
    PlayerResearch *FUN_005356d0();     // its player's research
    PartAi *get_ai();                   // what plays it, if a computer does
    GameInterface *get_game_interface();  // while it's the part that's shown
    WORD FUN_00536ad0();                // ScriptedUnit::own_recycle_percent's
    void refund(int amount, int reason);         // money in
    void pay(int amount, int reason);            // money out, summed by reason
    void say(int message, int a);                // a message, by its number (DAT_00749010's)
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
    void FUN_004cd800(int item, int a); // a research item the player now has
    void FUN_004cdb90(int id);          // a production record added
    void change_designs(int id, int other, int change);  // one gone (0), changed (1, 2) or
                                        // moved to the other's place (3)
    void FUN_004cdbe0(int entry, int enabled);  // a building enabled or not
    void FUN_004cdc00(int item, int enabled);   // a research item enabled or not
    int carry_out_player_command(UnitCommand *command);  // carries out a player's command, by type
    ObjectArray **buildings_slot();     // its buildings (0 until the first is added)

    // src/part.cpp's
    void set_player(Player *player);            // its player set
    void FUN_004c8230(GameInterface *game);     // shown, or no longer (0)
    void set_level(Level *level, BYTE base);                // its level set
    int get_level_index();              // its level's index
    ObjectArray **get_sources();
    void FUN_004c82e0(Building *building);          // added to the sources
    void FUN_004c8520(Building *building);          // and removed
    void FUN_004c8000();                // slot 291 of each unit with a list
    int FUN_004c9000();                 // whether an ally's part here has the AI's bit 0
    void receive_money(int amount, int reason);  // money in, summed by reason
    void FUN_004c9150(int amount);      // money out, not summed
    int take_units_limit(int amount);   // the amount taken of the military units limit:
                                        // 0 if there's less left
    void give_back_units_limit(int amount);  // and given back to it
    void take_back_added_money(int amount);  // AddMoney taken back
    PartStatistics *FUN_004c93a0();     // its record brought up to date
    int FUN_004c9540();                 // the score
    static int __stdcall light_of_day(int time);    // 0 to 100 by the time of day, 0 to 255
    void FUN_004c9660(Building *lab);           // its player's Player::FUN_0046e2f0
    void FUN_004c9680(Building *lab);           // its player's Player::FUN_0046e680
    SortedNumberArray *FUN_004c96a0();  // its player's Player::get_open_items
    ResearchQueue *get_research_queue();  // its player's research queue
    int time_at_research_rate(int time);  // its player's Player::FUN_0046f0d0
    int FUN_004c9910(UnitCommand *command, OrderArray *objects);            // carries out a
                                        // command given to several objects
    void FUN_004ca340(OrderArray *objects);         // 0x115: a unit with a list made of them
    void FUN_004ca660(int player, OrderArray *objects);         // 0x121: given to an ally
    void FUN_004ca760(int player, int amount);  // 0x122: money given to an ally
    void FUN_004ca820(GUID script, OrderArray *objects);        // 0x123: their script
    void FUN_004cb390(MessageSoundArray *voice, int message, int a);  // a unit's message
    void FUN_004cb3d0(MessageSoundArray *voice, int message, const Position *position,
                      int a);           // the same, its position kept
    void say_at(int message, const Position *position, int a);              // PlayerPart::say with
                                        // a position kept
    ObjectArray **get_carried_buildings();
    ObjectArray **FUN_004cb630();       // field_34's
    ObjectArray **FUN_004cb640();       // field_280's
    OrderedVehicleArray *FUN_004cb650();  // its player's ordered_vehicles
    void FUN_004cb660();                // the game's GameInterface::ask_for_third_music
    void add_vehicle(CActive *vehicle, int kind, CountedObject *building);  // a vehicle added
    void FUN_004cb810(CActive *vehicle, int kind);          // and removed
    void FUN_004cbae0(Building *building);          // a building added
    void FUN_004cbca0(Building *building);          // and removed
    void add_carried_building(Building *carrier, Building *building, int told);
                                        // one carried by another (Building::FUN_0041b990)
    void FUN_004cc020(Building *carrier, Building *building);               // and from it
    void FUN_004cc200(CountedObject *object);   // to field_34
    void FUN_004cc440(CountedObject *object);   // and from it
    void FUN_004cc640(Building *building);          // to field_280
    void FUN_004cc6f0(Building *building);          // and from it
    void FUN_004cc8e0(int a, int b, int c, int d, int e,
                      CountedObject *f);        // the AI's PartAi::FUN_00585140
    void FUN_004cc910(Building *building, int a);           // the game's
                                                            // GameInterface::FUN_00489510
    UnitListArray **groups_slot();      // where its unit lists are
    VehicleArray **vehicles_slot();     // and its vehicles
    // An id and a number for a new unit with a list, by the ones its others
    // have; the second counts those with units in their lists only
    void FUN_004cc940(int *id, int *number);
    void FUN_004cce50(int *id, int *number);
    void add_group(UnitList *unit);             // a unit with a list added
    void remove_group(UnitList *unit);          // and removed
    void FUN_004cdbb0(CActive *unit, int a);            // the game's
                                                        // GameInterface::object_changed: with 3
                                                        // after
                                        // a shield (CActive::FUN_00411b30)
    void labs_changed();                // the player's labs changed
    void FUN_004ce070(MapObject *object, int value);        // a value out of the sorted words
                                        // of the object's parameter group
    Building *FUN_004cf5e0();           // its transport centre, one chosen if there's
                                        // none
    int FUN_004cdc20(Building *building);           // a number for a building
    int FUN_004ce120();                 // the sum of Building::FUN_00422d30 over the sources
    // Its player's functions, passed on
    void send_money_from(Building *building);       // a building with money to send
    void LS_004ce970(CActive *vehicle);
    void find_money(int amount);        // money found: its own, and its record's
    void LS_004c9dd0();                 // the better shield bought for each of its buildings that
                                        // hasn't it, once its player can
    void LS_004cbf20();                 // the messages waiting, of a tick
    void LS_004cff70(int player);       // another player's sight bought (LS_00475760)
    void FUN_004ce240(CActive *a, Building *b, int c);
    void FUN_004ce260(CActive *a);
    void FUN_004ce280(CActive *a);
    void FUN_004ce2a0(CActive *a);
    void FUN_004ce2c0(Building *building);
    void FUN_004ce2e0(CActive *a, int b, int c, int d, int e);
    void FUN_004ce310(CActive *a, int count, int speed);
    void enable_command_type(int type, int enabled);  // a command enabled or not
    void FUN_004ce330(int a, int x, int y, int z, int angle, int number,
                      CountedObject *orderer);
    int LS_004d0ed0(int type);          // whether it's disabled
    int LS_004d0f60(int type);          // whether it's enabled
    void LS_004d0ff0(int type, BYTE percent);   // a building type's recycle percent, or all
    int LS_004d1040(int type);
    void LS_004d1070(BYTE percent);     // its units'
    int LS_004d1080();
    void FUN_004cf5a0(CActive *a);
    int FUN_004cf5c0(PlayerPart *from, PlayerPart *to);
    // An object to the supply center that has it already, or the best
    // (best_supply_building), or kept in objects_to_supply until there's one
    void send_to_supply_building(CountedObject *object, int a);
    Building *best_supply_building(CountedObject *object, Building *but);       // the best of
                                        // them, by who it has, how far it is and
                                        // how many wait
    void FUN_004ceff0(Building *, CountedObject *object, int tick);
    int FUN_004cf2d0();                 // how many buildings of kind 0x1d it has
    Building *get_transport_centre();
    int FUN_004cf3e0(Building *building, int chosen); // that set, or another found
    void FUN_004cf8a0(Building *building);          // the player's transport made
    SortedNumberArray *researched_items();  // the research's sorted words for its level
    int FUN_004cfa60(BYTE bits);       // whether field_128 has the bits
    // The units waiting at a building of kind 8, once it is gone: another is found
    // for each (best_supply_building)
    void FUN_004cec10(Building *building, ObjectWithOrdersArray *waiting);
    int FUN_004cfa80(BYTE bit, int set);    // a bit of field_128; clear, the AI is told
    int FUN_004cfb30(BYTE bit, int a);  // the AI told of a bit
    int FUN_004cfba0();                 // the resources left where its player hasn't seen
    int FUN_004cfcc0(int *mines);       // the resources left for its mines, and how many
    int FUN_004cffe0();                 // whether no enemy or neutral has anything here
    int FUN_004d0190();                 // how many of its vehicles have the kind 0x4c00101
    int FUN_004d02c0();                 // and 0x10c00101, their electronics not 0x400
    int FUN_004d03f0();                 // how many of its buildings are kinds 9, 0x1e, 0x1f
    int FUN_004d0520();                 // and 0xb, 0x1f, set to be on and on
    int FUN_004d0640(int *money);       // whether it has money to send, and how much
    // What a script lets it do (src/partlimits.cpp)
    int is_near_starting_place(int x, int y, int); // whether a tile is near a friend's starting
                                                   // place

    static const Vftable vftable;

    PlayerPart *construct();            // the constructor

    int FUN_005367a0();                 // its friends
    int sees_cell(int x, int y, int z);     // whether its player sees the point's cell
    int FUN_00536b40(PlayerPart *part); // its player's enemies, neutrals and
    int FUN_00536bc0(PlayerPart *part); // friends against the other's bit
    int FUN_00536c40(PlayerPart *part);
    void destruct();                    // the destructor
    // Orders for its next tick: a production record added, one changed, and
    // a command given to several objects (the live ones of the list)
    void FUN_004c99a0(const ProductionRecord *record);
    void FUN_004c9d00(const ProductionRecord *record);
    void FUN_004c9fb0(UnitCommand *command, ListSlot *objects);
    int FUN_005371e0();                 // its +0x1c, the player's number

    BYTE unknown_04[4];
    Player *player;                     // its player (set_player)
    Level *level;                       // its level (set_level)
    int level_index;                    // its level's index in g_levels, or -1
                                        // (set_level); EnableBuilding passes it on
    GameInterface *game_interface;      // the game (g_interface) while it shows this part, else 0
                                        // (GameInterface::show_part, through
                                        // PlayerPart::FUN_004c8230)
    WORD player_bit;                    // its player's bit (set_player)
    BYTE unknown_1a[2];
    int player_number;                  // the player's number: GetNumber's (set_player)
    WORD friends;                       // its player's friends, which IsAlly
                                        // tests another player's bit against
    WORD lent_view;
    BYTE is_base;                       // 1 the base's part, 0 the mission's
                                        // (Transport::own_add_script_commands names them so);
                                        // Player::FUN_0046f5c0's message, short of money, is 5 for
                                        // 1, else 4
    BYTE unknown_25[3];
    // Its lists, each made as its first object is added
    ObjectArray *sources;               // buildings (PlayerPart::FUN_004c82e0) whose
                                        // Building::FUN_00422d30 it sums
    ObjectArray *buildings;             // its buildings (PlayerPart::FUN_004cbae0)
    ObjectArray *carried_buildings;     // more buildings (add_carried_building): research is told
                                        // to them
    ObjectArray *field_34;              // more objects (PlayerPart::FUN_004cc200)
    UnitListArray *unit_lists;          // the units with lists (add_group), sorted by their
                                        // +0x158
    int field_3c;                       // 0 at first
    VehicleArray *vehicles;             // the vehicles (add_vehicle)
    SortedValues *sorted_values;        // sorted words by a parameter group, linked
    int money;                          // money
    unsigned message_time;              // the world's ticks over 64, a byte
                                        // (PlayerPart::FUN_004c8100)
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
                                        // (Building::FUN_00423a00): EnableSendingToBase's
    BYTE field_128;                     // bits 1, 2, 4 and 8 (PlayerPart::FUN_004cfa80)
    BYTE unknown_129[3];
    PartAi *ai;                         // made by the constructor
    int field_130;                      // FUN_0058db20 sets it
    PartStatistics statistics;          // its record: money by reason, counts
    ObjectArray *field_280;             // more buildings (PlayerPart::FUN_004cc640)
    int field_284;                      // whose turn it is (CActive::FUN_00413240); 0 at first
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
extern "C" int __stdcall FUN_004cba20(CActive *unit);
// The same, but 0 for one that isn't counted
extern "C" int __stdcall counted_unit_cost(CActive *unit);

// The players, by number (FUN_0046fe00 reads their bits and masks)
extern "C" Player *g_players[16];

// Players' bits, whose view is shown: Player::FUN_0046fbc0 calls redraw_map_cell for the cells
// they had
extern "C" WORD g_sight_shown_bit;          // the player's bit
extern "C" WORD g_map_sight_players;        // and those whose sight the map view shows
// The level shown and the player whose view it is
extern "C" Level *g_map_level;
extern "C" Player *g_shown_player;

// The players' commands 0x11d to 0x120 (carry_out_player_command), by the two players'
// numbers (src/diplomacy.cpp)
extern "C" void __stdcall FUN_0046fe00(int number, int other);  // SetEnemy's
extern "C" void __stdcall FUN_0046ff00(int number, int other);  // SetNeutral's
extern "C" void __stdcall FUN_00470000(int number, int other);  // SetAlly's
extern "C" void __stdcall FUN_00470130(int number, int other, int accept);

// How many players there are: the highest number taken, and one; inline in
// FUN_00572340, a function of its own at FUN_005370a0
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
