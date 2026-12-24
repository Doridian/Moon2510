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
class Class_00739eac;
class Level;
class UnitCommand;

class CountedObject;
class GameInterface;
class Mission;
class MapObject;
class RunningScript;
class Building;
class Class_0072cd00;
class CActive;
class FileStream;
class Transport;

// A player (0x2f0 bytes; constructor 0x46b990, config/classes.tsv)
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
    // sets the number (+0x30), the colour (+0x38), the race (+0x2c) and the name (+0x18), and
    // makes the parts in each level (PlayerPart)
    virtual int FUN_0046ce50(int bit, int colour, int race, int a, int b,
                             const WCHAR *name);
    virtual int FUN_0046df20(int a);
    virtual void FUN_0046df00(int a);
    virtual void FUN_0046d030(Level *level, int base);             // a part made for a level
    virtual void FUN_0046d0d0(Level *level, int a);             // and destroyed with it

    static const Vftable vftable;

    Player *construct();                // the constructor
    void destruct();                    // the destructor

    void FUN_00473380(const char *name, int enabled);   // EnableResearch's
    void FUN_004733d0(int a, const char *name, int enabled);    // EnableBuilding's
    void FUN_00473510(int enabled);     // the military units limit on or off (+0x64)
    void FUN_00473520(int limit);       // the military units limit (+0x68)
    int LS_0054c0a0();                 // whether it's on (+0x64)
    int FUN_006320b0();                 // the military units limit (+0x68)
    PlayerPart *part_in(int level);             // its part in a level, by the level's index
    void FUN_00473630();                // 0x571440's, for every player, as a mission ends
    const WCHAR *FUN_0046de30();         // its name's characters (+0x18's, from +0xc)
    void FUN_0046ddc0(const WCHAR *name);    // its name: SetName's
    void FUN_0046de40(WideText *out);         // its name, shared
    void FUN_0046de70(const Type_0046de70 *from);   // its +0x1c set
    Type_0046de70 FUN_0046dea0();       // and returned
    PlayerResearch *get_research();     // its research and production (+0x58)
    // Its production records: one added (0x52c2f0), one changed (0x52c320),
    // one gone (0x52c9e0), one moved to another's place (0x52cd30), and
    // each of its parts told
    void FUN_0046f830(ProductionRecord *record);
    void FUN_0046f870(ProductionRecord *record);
    void FUN_0046f8c0(int id);
    void FUN_0046f910(int id, int other);
    void LS_0046e880(Level *level, int a);             // its +0x29c without its part's in the level
    void FUN_0046f990(Level *level);            // its bit in every cell of the level,
                                                // in both layers (DAT_00767f70)
    void FUN_0046fbc0(Level *level, int layer);             // its friends' bits out of
                                                // the level's cells in a layer
    void FUN_0046fc70(WORD bits);       // the players by their bits and it made allies
    int FUN_00470340();                 // the first player whose offer it has, or -1
    void FUN_00470360(Building *building);          // its +0x98 set, held
    void FUN_004703b0(Building *building);          // let go of, if it's that one
    void FUN_00472a50(Class_00739eac *parts);   // its parts whose +0x26 is 2 and that
                                        // 0x5729e0 allows, into an array
    int FUN_004729c0(int level);        // whether it has a part in the level that
                                        // 0x5729e0 allows
    PlayerPart *FUN_004729f0();         // its part in the mission, or 0
    PlayerPart *FUN_00472a20();         // its part in the base, or 0
    void FUN_00472e40(Transport *transport);        // its transport (+0x170) set, held
    int FUN_00472f60(MapObject *object);        // whether the transport is on its way
                                        // to or from the object's level
    void FUN_00472ff0(MapObject *object);       // the transport called to the object's
                                        // level (the command 0x112)
    void FUN_00473420(const Position *position);        // a position kept among the
                                        // last three, unless it's the last one
    int FUN_004734c0();                 // what's left of the military units limit
    void FUN_004734d0(int amount);      // more of it used
    void FUN_004734f0(int amount);      // and less
    int FUN_00473090(Building *building);           // whether the transport is
                                        // at it (0x434680's)
    int FUN_00473190(Building *building);           // 0x4346a0's: ticks
    CountedObject *FUN_004735b0(int number);    // GetScriptUnit_467's
    void LS_00475090(int number, CountedObject *object, int a);     // GetScriptUnit_468's
    void LS_00473b60(CActive *vehicle);         // an order for a vehicle, without a command
    // A unit put into its special tab (AddUnitToSpecialTab's), at a place or
    // at the end (-1), or taken out
    void LS_00475560(CountedObject *unit, int added, int place);
    void LS_00475760(int player, PlayerPart *part);         // another player's sight had for
                                        // a minute, for 5000 of the part's money
    void LS_00475810();                 // that sight's ticks
    int FUN_004739b0();                 // GetMoneySentToOrbit_1003's
    Class_0073aa64 *FUN_0046def0();     // its +0x5c
    void FUN_0046f960(Player *other);           // 0x58db40's

    void FUN_0046ce30();                // 0x4c8000 for each of its parts
    void FUN_0046e2f0(Building *lab);           // a lab added (+0x144)
    void FUN_0046e680(Building *lab);           // and removed
    // What its parts pass on (0x4ce220 to 0x4ce330, 0x4cf5a0, 0x4cf5c0)
    void FUN_00470410(Building *building);
    void FUN_004706b0(CActive *a, Building *b, int c);
    void FUN_004709e0(CActive *a);
    void FUN_004710c0();
    void FUN_00471190();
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
    void FUN_00470d00(Building *building);          // a vehicle sent for a building, or the
                                        // building kept waiting
    void FUN_00471660();                // the vehicles waiting, of a tick
    void FUN_0046d000(RunningScript *script);   // for its first part's AI
    int FUN_0046c660(Stream *stream);           // its bits of the cells (DAT_00767f70) read
    int FUN_0046cda0(Stream *stream);           // and written
    void FUN_00472bf0(CActive *a);
    int FUN_00472e90(PlayerPart *from, PlayerPart *to);             // the time from a
                                        // part's level to another's

    // Diplomacy (src/diplomacy.cpp): the players by their bits made its
    // allies, neutrals or enemies, unless they include itself
    void FUN_0046fce0(WORD bits);
    void FUN_0046fd40(WORD bits);
    void FUN_0046fda0(WORD bits);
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
    void FUN_0046ef20();                // the number of labs changed: the rate and times again
    int FUN_0046f0a0(int item);         // the item's entry in the queue, or -1
    int FUN_0046f0d0(int time);         // a time at the player's rate (rate(), out of line)
    __forceinline int rate(int time) { return (int)(time * field_15c); }
    void FUN_0046f0f0();                // the entry chosen (field_140) begun, if it can be
    void FUN_0046f200();                // the research of a tick (the player's tick, 0x46df20)
    int FUN_0046f5c0(int amount, ResearchQueueEntry *entry); // the amount paid for the entry
    SortedNumberArray *FUN_0046eef0();  // its research's field_24
    ResearchQueue *FUN_0046ef00();      // its queue
    int FUN_0046ef10();                 // how many in its queue

    // Whether the entry's item has what it needs
    __forceinline int ready(int i)
    {
        PlayerResearch *research = this->research;
        return research->FUN_0052df60(research_queue.elements[i].field_0);
    }
    // The first entry not held whose item has what it needs, or -1
    __forceinline int first_ready()
    {
        int count = research_queue.count;
        for (int i = 0; i < count; i++) {
            BYTE state = research_queue.elements[i].field_4;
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
            if (research_queue.elements[i].field_4 != 1)
                research_queue.elements[i].field_28 = number++;
            else
                research_queue.elements[i].field_28 = -1;
        }
    }

    BYTE unknown_04[4];
    PlayerPart *parts[4];               // its parts, by level (0x46ce50 makes them)
    WideText field_18;                    // its name: SetName's
    Type_0046de70 field_1c;
    int race;                           // the race: GetRace's
    WORD player_bit;                    // the player's bit (0x46ce50 sets it): GetIFF's
    BYTE unknown_32[2];
    int field_34;                       // its number: its place in g_players
    int colour;                         // its colour's number (0x46ce50's argument): its
                                        // own at first
    // Other players by their bits (+0x30), as diplomacy (src/diplomacy.cpp)
    // keeps them: its allies, its friends (itself and its allies; each of
    // its parts has a copy, +0x24), the rest, its neutrals and its enemies
    // (all but itself at first). 0x58e140 and 0x58e100 test another
    // player's bit against the neutrals and the enemies.
    WORD field_3c;
    WORD field_3e;                      // the players whose view it has for a time (+0x2b0),
    WORD field_40;                      // and the rest: all bits at first
    WORD field_42;
    WORD field_44;
    WORD field_46;
    WORD field_48;
    BYTE unknown_4a[2];
    int field_4c;                       // 2 at first; AddResearch and 0x58db40 update
                                        // +0x5c only while it's 2
    int field_50;                       // 0, and it's destroyed with a level (0x469980)
    int field_54;                       // 1 while the game shows one of its parts (0x4c8230):
                                        // only then its units get a voice (0x40c260)
    PlayerResearch *research;           // its research and production (src/research.h),
                                        // made by the constructor (0x46b990)
    Class_0073aa64 *field_5c;           // made by the constructor (0x46b990), counted
    int field_60;                       // 0x5294e0 is called at the next tick
    int field_64;                       // EnableMilitaryUnitsLimit's
    int field_68;                       // SetMilitaryUnitsLimit's
    int field_6c;                       // how much of the limit is used (0x4734c0)
    WORD field_70;                      // the players it has offered an alliance, by bit
    WORD field_72;                      // the players who have offered it one, by bit,
    NumberArray field_74;               // and by number (0x4702b0)
    int field_88;                       // GetMoneySentToOrbit_440's
    int field_8c;                       // how many times money was sent there,
    int field_90;                       // as it was when 0x471490 last spoke of it,
    int field_94;                       // and how many of its 5 messages were said
    Building *field_98;                 // its building of kind 0x1c, held (0x4cbae0,
                                        // 0x4cbca0)
    ObjectArray *field_9c;              // buildings waiting for a vehicle (0x470d00)
    ObjectArray *field_a0;              // buildings (0x4706b0)
    int field_a4;                       // how many of its vehicles are away for them, 5 at
                                        // most (0x470d00),
    int field_a8[4];                    // and by level
    int field_b8;                       // 1 as one is sent, 0 once it's back (0x471430)
    ObjectArray *field_bc;              // those waiting (0x471660)
    int field_c0;                       // 1 while the building of kind 0x1c has one out
                                        // (0x4710c0)
    Class_00730a58 money_on_its_way;    // money on its way (0x473630)
    Class_00730a68 ordered_vehicles;    // the vehicles ordered (0x472760)
    Class_00730a68 field_ec;            // and those on their way (0x472650)
    Class_00730a68 field_100;           // those on their way up, or lost: the room they
                                        // take until their +0x34 is over (0x4725e0)
    int field_114;                      // how many vehicles it waits for or has out,
    int field_118[4];                   // and by level (0x4725e0)
    int field_128;                      // 0 at first
    ResearchQueue research_queue;       // its research queue: the order 0x116 adds to it
                                        // (FUN_004c96e0's 0x46e880)
    int research_index;                 // the queue's entry being researched, or -1
                                        // (0x46e170)
    ObjectArray *labs;                  // its labs (0x46e2f0)
    int lab_count;                      // its labs: none, and nothing is researched
                                        // (0x46ef20); the rate is 0x7455a4's by it
    int field_14c[4];                   // its labs by level: 0x46f5c0 shares a payment
                                        // among the parts by them, over field_148
    float field_15c;                    // the rate research takes time at (0x46ef20)
    int field_160;                      // the ticks to the next payment, from 20 (0x46f200);
                                        // 0 as an entry is begun (0x46f0f0)
    int field_164;                      // 1 while a payment is short: the entry waits for
                                        // the next (0x46f200)
    int field_168;                      // what's left to pay for the entry being researched
                                        // over the twentieths of its time (0x46ef20; 0x46f0f0
                                        // divides it by the labs too)
    int field_16c;                      // flipped at each payment: 0, the parts pay from
                                        // the last level down, else from the first (0x46f5c0)
    Transport *transport;               // its transport between the base and the
                                        // mission, held (0x4cbae0 makes it with the
                                        // base's first building of kind 0x1d)
    Class_00730aa8 *field_174;          // transports (0x472bf0)
    Position field_178[3];              // the last positions 0x473420 was given
    BYTE unknown_18a[2];
    int field_18c[3];                   // 30 seconds of ticks for each, as it's given
    int field_198;                      // which of the three is next
    int field_19c[20];                  // the scripts' data (GetScriptData, SetScriptData);
                                        // the constructor clears 20, the loader reads 20
    CountedObject *script_units[20];    // the scripts' units (GetScriptUnit_467 and
                                        // _468), held
    int field_23c[20];                  // and whether each may lack bit 1
    int field_28c;                      // 0x58e230 sets it
    int field_290;                      // 0x58e280 sets it
    int field_294;
    int field_298;
    OrderArray field_29c;               // the units in its special tab (AddUnitToSpecialTab's), held
                                        // (0x46df20)
    int field_2b0[16];                  // the ticks each player's view is left (+0x3e)
};

// A level (0x1c4 bytes; constructor 0x55bae0, which 0x468bf0 calls before
// 0x469000 puts it in g_levels)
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

    // The ground's normals (DAT_008380a0) after a change in a rectangle
    // (src/terrain.cpp)
    int FUN_00618500(const RECT *edges, int skip);

    BYTE unknown_04[4];
    RECT edges;                         // its edges, in tiles: a RECT, as
                                        // IsPointLocated_450 hands it to PtInRect
    ByteText field_18;                  // its name: the .lnd's (0x55bf50), a language key
    WideText field_1c;                  // its title
    Mission *mission;                   // its mission (0x590300, given the level), counted
    int field_24;                       // what the map view shows of it (0x569f30)
    unsigned field_28;                  // bits: 8 to 11, whose sight the map view shows:
                                        // the player's own, its allies', neutrals', enemies'
    int field_2c;                       // the .lnd's map base height: the height 0x56a730's
                                        // height colours count from; 0x800 at first
    int field_30;                       // the height per one of those colours; 0x10 at first
    int border;                         // the .lnd's border, in tiles (0x560c60 walls it off)
    int field_38;
    int field_3c;
    int field_40;                       // GetMissionTime's
    int field_44;
    MissionHeader header;               // its .mis's header (the constructor, 0x55bae0,
                                        // copies it)
    int field_ec;                       // between the tile set's pair of words at 0x73a8d0,
                                        // by the world tick's low 14 bits (0x55bf50, 0x568340)
    int field_f0;                       // the wind: x, y and strength (0x4036d0 sets
    int field_f4;                       // them), how far a tick moves the weather
    int field_f8;                       // (0x56ee40), and what it
    int field_fc;                       // turns to
    int field_100;
    int field_104;
    Weather weather;                    // its weather
    Class_0073a978 points;              // its points by number
    Class_0073a968 field_194;           // what 0x568470 has it make later
    Class_0073a958 field_1a8;           // the objects 0x5687b0 gives it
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
    int FUN_00536d00();                 // its border
    int FUN_0055c5d0(int width, int height, int x, int y);  // flat, of a size in tiles
    void FUN_0055d300(Player *player);          // a player made: its mission told
    void FUN_0055d320(Player *player);          // and destroyed
    int FUN_00560c60(int a);
    void FUN_0055e7b0();                // 0x464da0's, once a saved game is read
    int FUN_00561460(unsigned bits);    // a tick (src/level.cpp)
    void FUN_00561440();                // 0x5903d0 for its mission,
    void FUN_00561450();                // and 0x5903b0
    void FUN_00562920(unsigned point, int x, int y, int z, WORD w);     // a point set
    void FUN_00567f40(int a, int b, int c, int d, int e, int f, int g, int h);  // what a
                                        // storm has beside rain, alone
    // Its points one after the other (MFC's GetStartPosition and
    // GetNextAssoc)
    Class_0073a978::Entry *FUN_00562a70();
    Class_0073a978::Entry *FUN_00562a80(Class_0073a978::Entry *position, unsigned *point,
                                        int *x, int *y, unsigned *z, WORD *w);
    void FUN_00568030(int x, int y);
    void FUN_00568090();                // its cells of DAT_0078b09c cleared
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
    void FUN_00568470(int id, int b, int c, int d, int e, int f, int ticks);
    void FUN_005686e0();
    void FUN_005687b0(CountedObject *object);
    int FUN_0055d5b0(const char *file);         // its .lnd's grids read again,
    int FUN_0055d9a0(Stream *stream, const char *name);             // its .lnd's grids read
                                        // (by its name), and what changed in them,
    int FUN_0055e070(Stream *stream, const char *name);             // and written
    int FUN_0055dc00(Stream *stream);           // what isn't in its grid read,
    int FUN_0055e520(Stream *stream);           // and written (src/levelsave.cpp)

    // A point by its number: its x and y (in tiles), its bit 16 and its bits
    // from 17, from the table at +0x178; 0 if there's no such point
    int FUN_00562890(unsigned point, int *x, int *y, unsigned *z, WORD *w);
    void FUN_00567f10(int a, int b, int c, int d, int e, int f, int g);    // Snow's
    void FUN_00567f80(int a, int b, int c, int d, int e, int f, int g, int h, int i);  // Storm's
    void FUN_00567fc0(int a, int b, int c, int d, int e, int f, int g, int h,
                      int i, int j);    // MeteorRain's, the last two -1
    void FUN_00568000(int a, int b, int c, int d, int e);   // Wind's
    void FUN_00568050(int a, int b, int c);   // Lighting's
    void FUN_00568070(int a, int b, int c);   // Meteor's
    int ground_changed(const RECT *tiles, int layer);   // the tiles changed, to be shown
    int FUN_00562dc0(const RECT *tiles, int layer);     // their regions made again
    void FUN_00567ee0(int a, int b, int c, int d, int e, int f, int g);    // Rain's

    // The wind set, and another it turns to, by how it changes: inline in
    // the console's commands (0x4036d0, 0x403780)
    __forceinline void set_wind(int x, int y)
    {
        field_fc = field_f0 = x;
        field_100 = field_f4 = y;
        field_104 = field_f8 = (int)sqrt((double)(x * x + y * y));
    }
    __forceinline void set_wind(int x, int y, int strength)
    {
        field_fc = field_f0 = x;
        field_100 = field_f4 = y;
        field_104 = field_f8 = strength;
    }
    __forceinline void change_wind(int x, int y)
    {
        field_fc = field_f0 + x;
        field_100 = field_f4 + y;
        field_104 = (int)sqrt((double)(field_fc * field_fc + field_100 * field_100));
    }
};

// The levels: the surface and the tunnels (0x469000 fills it)
extern "C" Level *g_levels[4];

// A level's index in g_levels, or -1: inline in GetWorldNum, IsInWorld,
// 0x4c8270, 0x5884b0 and 0x5903d0
static inline int level_index(const Level *level)
{
    for (int i = 0; i < 4; i++)
        if (g_levels[i] == level)
            return i;
    return -1;
}

// Values sorted, for the entries of a parameter group (0x20 bytes; 0x4c77c0
// reads a part's from a saved game)
struct Type_004ce070 {
    unsigned field_0;                   // an entry's id: its group in the high word; -1 at first
    SortedNumberArray field_4;          // the values
    Type_004ce070 *field_1c;            // the next
};

// A player's part in one level (0x2cc bytes; constructor 0x4c73b0)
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
    Level *get_level();                 // its level (+0xc)
    PlayerResearch *FUN_005356d0();     // its player's research
    PartAi *get_ai();                   // +0x12c
    GameInterface *FUN_004c8260();      // +0x14
    WORD FUN_00536ad0();                // 0x537160's
    void FUN_004c90d0(int amount, int reason);   // money in (+0x48)
    void pay(int amount, int reason);            // money out (+0x48), summed by reason
    void say(int message, int a);                // a message, by its number (0x749010's)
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
        return player->field_48 & other->player->player_bit;
    }
    __forceinline int is_neutral(PlayerPart *other)
    {
        if (!other)
            return 0;
        return player->field_46 & other->player->player_bit;
    }
    void FUN_004cd800(int item, int a); // a research item the player now has
    void FUN_004cdb90(int id);          // a production record added
    void FUN_004cda70(int id, int other, int change);   // one gone (0), changed (1, 2) or
                                        // moved to the other's place (3)
    void FUN_004cdbe0(int entry, int enabled);  // a building enabled or not
    void FUN_004cdc00(int item, int enabled);   // a research item enabled or not
    int FUN_004c96e0(UnitCommand *command);     // carries out a player's command, by type
    ObjectArray **buildings_slot();     // its buildings (+0x2c; 0 until the first is added)

    // src/part.cpp's
    void FUN_004c8150(Player *player);          // its player set
    void FUN_004c8230(GameInterface *game);     // shown, or no longer (0)
    void FUN_004c8270(Level *level, BYTE base);             // its level set
    int get_level_index();              // its level's index
    ObjectArray **FUN_004c82d0();       // +0x28
    void FUN_004c82e0(Building *building);          // added to +0x28
    void FUN_004c8520(Building *building);          // and removed
    void FUN_004c8000();                // slot 291 of each unit with a list
    int FUN_004c9000();                 // whether an ally's part here has the AI's bit 0
    void FUN_004c9090(int amount, int reason);  // money in, summed by reason
    void FUN_004c9150(int amount);      // money out, not summed
    int FUN_004c9170(int amount);       // the amount taken of the military units limit:
                                        // 0 if there's less left
    void FUN_004c91c0(int amount);      // and given back to it
    void FUN_004c91f0(int amount);      // AddMoney taken back
    PartStatistics *FUN_004c93a0();     // its record brought up to date
    int FUN_004c9540();                 // the score
    static int __stdcall FUN_004c95d0(int time);    // 0 to 100 by the time of day, 0 to 255
    void FUN_004c9660(Building *lab);           // its player's 0x46e2f0
    void FUN_004c9680(Building *lab);           // its player's 0x46e680
    SortedNumberArray *FUN_004c96a0();  // its player's 0x46eef0
    ResearchQueue *FUN_004c96b0();      // its player's research queue
    int FUN_004c96c0(int time);         // its player's 0x46f0d0
    int FUN_004c9910(UnitCommand *command, OrderArray *objects);            // carries out a
                                        // command given to several objects
    void FUN_004ca340(OrderArray *objects);         // 0x115: a unit with a list made of them
    void FUN_004ca660(int player, OrderArray *objects);         // 0x121: given to an ally
    void FUN_004ca760(int player, int amount);  // 0x122: money given to an ally
    void FUN_004ca820(GUID script, OrderArray *objects);        // 0x123: their script
    void FUN_004cb390(MessageSoundArray *voice, int message, int a);  // a unit's message
    void FUN_004cb3d0(MessageSoundArray *voice, int message, const Position *position,
                      int a);           // the same, its position kept
    void say_at(int message, const Position *position, int a);              // 0x4cb420 with
                                        // a position kept
    ObjectArray **FUN_004cb620();       // +0x30
    ObjectArray **FUN_004cb630();       // +0x34
    ObjectArray **FUN_004cb640();       // +0x280
    Class_00730a68 *FUN_004cb650();     // its player's +0xd4
    void FUN_004cb660();                // the game's 0x489560
    void FUN_004cb670(CActive *vehicle, int kind, CountedObject *building);            // a vehicle added
    void FUN_004cb810(CActive *vehicle, int kind);          // and removed
    void FUN_004cbae0(Building *building);          // a building added
    void FUN_004cbca0(Building *building);          // and removed
    void FUN_004cbf60(Building *carrier, Building *building, int told);
                                        // one carried by another (0x41b990) to +0x30
    void FUN_004cc020(Building *carrier, Building *building);               // and from it
    void FUN_004cc200(CountedObject *object);   // to +0x34
    void FUN_004cc440(CountedObject *object);   // and from it
    void FUN_004cc640(Building *building);          // to +0x280
    void FUN_004cc6f0(Building *building);          // and from it
    void FUN_004cc8e0(int a, int b, int c, int d, int e,
                      CountedObject *f);        // the AI's 0x585140
    void FUN_004cc910(Building *building, int a);           // the game's 0x489510
    UnitListArray **FUN_004cc930();     // +0x38
    VehicleArray **FUN_004cd390();      // +0x40
    // An id and a number for a new unit with a list, by the ones its others
    // have; the second counts those with units in their lists only
    void FUN_004cc940(int *id, int *number);
    void FUN_004cce50(int *id, int *number);
    void FUN_004cd3a0(UnitList *unit);          // a unit with a list added
    void FUN_004cd620(UnitList *unit);          // and removed
    void FUN_004cdbb0(CActive *unit, int a);            // the game's 0x489aa0: with 3 after
                                        // a shield (0x411b30)
    void FUN_004cdbd0();                // the player's labs changed
    void FUN_004ce070(MapObject *object, int value);        // a value out of the sorted words
                                        // of the object's parameter group
    Building *FUN_004cf5e0();           // its building of kind 0x1d (+0x120), made if there's
                                        // none
    int FUN_004cdc20(Building *building);           // a number for a building: its +0xf8
    int FUN_004ce120();                 // the sum of 0x422d30 over +0x28
    // Its player's functions, passed on
    void FUN_004ce220(Building *building);          // a building with money to send
    void LS_004ce970(CActive *vehicle);
    void LS_004c9a60(int amount);       // money found: its own, and its record's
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
    // An object to the building of kind 8 that has it already, or the best
    // (0x4ce6f0), or kept in +0xf4 until there's one
    void FUN_004ce360(CountedObject *object, int a);
    Building *FUN_004ce6f0(CountedObject *object, Building *but);               // the best of
                                        // them, by who it has, how far it is and
                                        // how many wait
    void FUN_004ceff0(Building *, CountedObject *object, int tick);
    int FUN_004cf2d0();                 // how many buildings of kind 0x1d it has
    Building *FUN_004cf3d0();           // +0x120
    int FUN_004cf3e0(Building *building, int chosen); // +0x120 set, or another found
    void FUN_004cf8a0(Building *building);          // the player's transport made
    SortedNumberArray *FUN_004cf900();  // the research's sorted words for its level
    int FUN_004cfa60(BYTE bits);       // whether +0x128 has the bits
    // The units waiting at a building of kind 8, once it is gone: another is found
    // for each (0x4ce6f0)
    void FUN_004cec10(Building *building, Class_0072cd00 *waiting);
    int FUN_004cfa80(BYTE bit, int set);    // a bit of +0x128; clear, the AI is told
    int FUN_004cfb30(BYTE bit, int a);  // the AI told of a bit
    int FUN_004cfba0();                 // the resources left where its player hasn't seen
    int FUN_004cfcc0(int *mines);       // the resources left for its mines, and how many
    int FUN_004cffe0();                 // whether no enemy or neutral has anything here
    int FUN_004d0190();                 // how many of its vehicles have the kind 0x4c00101
    int FUN_004d02c0();                 // and 0x10c00101, their electronics not 0x400
    int FUN_004d03f0();                 // how many of its buildings are kinds 9, 0x1e, 0x1f
    int FUN_004d0520();                 // and 0xb, 0x1f, their +0x110 and +0x114 set
    int FUN_004d0640(int *money);       // whether it has money to send, and how much
    // What a script lets it do (src/partlimits.cpp)
    int LS_004d1090(int x, int y, int); // whether a tile is near a friend's starting place

    static const Vftable vftable;

    PlayerPart *construct();            // the constructor

    int FUN_005367a0();                 // its +0x20
    int FUN_00536830(int x, int y, int z);  // whether its player sees the point's cell
    int FUN_00536b40(PlayerPart *part); // its player's masks +0x44, +0x42 and +0x20
    int FUN_00536bc0(PlayerPart *part); // (its friends) against the other's bit
    int FUN_00536c40(PlayerPart *part);
    void destruct();                    // the destructor
    // Orders for its next tick: a production record added, one changed, and
    // a command given to several objects (the live ones of the list)
    void FUN_004c99a0(const ProductionRecord *record);
    void FUN_004c9d00(const ProductionRecord *record);
    void FUN_004c9fb0(UnitCommand *command, ListSlot *objects);
    int FUN_005371e0();                 // its +0x1c, the player's number (0x5371a0)

    BYTE unknown_04[4];
    Player *player;                     // its player (FUN_004c8150)
    Level *level;                       // its level (FUN_004c8270)
    int level_index;                    // its level's index in g_levels, or -1
                                        // (FUN_004c8270); EnableBuilding passes it on
    GameInterface *game_interface;      // the game (g_interface) while it shows this
                                        // part, else 0 (0x47d650, through 0x4c8230)
    WORD field_18;                      // its player's bit (FUN_004c8150)
    BYTE unknown_1a[2];
    int player_number;                  // the player's number: GetNumber's (FUN_004c8150)
    WORD friends;                       // its player's friends (its +0x3e), which 0x58e0d0
                                        // tests another player's bit against
    WORD field_22;
    BYTE is_base;                       // 1 the base's part, 0 the mission's (0x558ef0
                                        // names them so); 0x46f5c0's message, short
                                        // of money, is 5 for 1, else 4
    BYTE unknown_25[3];
    // Its lists, each made as its first object is added
    ObjectArray *field_28;              // buildings (0x4c82e0) whose 0x422d30s it sums
    ObjectArray *buildings;             // its buildings (0x4cbae0)
    ObjectArray *field_30;              // more buildings (0x4cbf60): research is told to them
    ObjectArray *field_34;              // more objects (0x4cc200)
    UnitListArray *unit_lists;          // the units with lists (0x4cd3a0), sorted by their
                                        // +0x158
    int field_3c;                       // 0 at first
    VehicleArray *vehicles;             // the vehicles (0x4cb670)
    Type_004ce070 *field_44;            // sorted words by a parameter group, linked
    int money;                          // money
    unsigned field_4c;                  // the world's ticks over 64, a byte (0x4c8100)
    Class_00737de4 field_50;            // when each message was last said
    MessageSoundArray *voice;            // what its messages are said with, by the race; 0
                                        // unless its player has a part shown
    unsigned field_dc;                  // the tick a message was last said at
    Class_00733bc4 field_e0;            // the messages waiting to be said
    OrderArray field_f4;                // objects 0x4313d0 gives the first building of kind 8
    int field_108;                      // 1 once an order waits (0x4c99a0)
    Class_00733bb4 pending_orders;      // the orders waiting
    Building *field_120;                // a building of kind 0x1d, held: its +0x2e4 is 1
    int field_124;                      // whether it can send money to base (0x423a00):
                                        // EnableSendingToBase's
    BYTE field_128;                     // bits 1, 2, 4 and 8 (0x4cfa80)
    BYTE unknown_129[3];
    PartAi *ai;                         // made by the constructor
    int field_130;                      // 0x58db20 sets it
    PartStatistics statistics;          // its record: money by reason, counts
    ObjectArray *field_280;             // more buildings (0x4cc640)
    int field_284;                      // whose turn it is (0x413240); 0 at first
    SortedNumberArray disabled_commands;  // the types of the commands disabled
    BYTE field_2a0[0x25];             // what is recycled of a building, by type, in percent:
                                      // 0x32 each at first
    BYTE field_2c5;                   // and of a unit
    BYTE unknown_2c6[2];
    int field_2c8;                    // 0x200 at first: tiles (0x4d1090)
};

// The number of the lowest bit set, or 0 (__stdcall)
extern "C" int __stdcall FUN_004c8120(WORD bits);

// What a unit takes of the military units limit (__stdcall)
extern "C" int __stdcall FUN_004cba20(CActive *unit);
// The same, but 0 for one that isn't counted
extern "C" int __stdcall LS_004cc3f0(CActive *unit);

// The players, by number (FUN_0046fe00 reads their bits, +0x30, and masks)
extern "C" Player *g_players[16];

// Players' bits, whose view is shown: 0x46fbc0 calls 0x46fa20 for the cells
// they had
extern "C" WORD DAT_0078b094;               // the player's bit
extern "C" WORD DAT_0078b096;               // and those whose sight the map view shows
// The level shown and the player whose view it is
extern "C" Level *g_map_level;
extern "C" Player *DAT_009d08c8;

// The players' commands 0x11d to 0x120 (FUN_004c96e0), by the two players'
// numbers (src/diplomacy.cpp)
extern "C" void __stdcall FUN_0046fe00(int number, int other);  // SetEnemy's
extern "C" void __stdcall FUN_0046ff00(int number, int other);  // SetNeutral's
extern "C" void __stdcall FUN_00470000(int number, int other);  // SetAlly's
extern "C" void __stdcall FUN_00470130(int number, int other, int accept);

// How many players there are: the highest number taken, and one; inline in
// 0x572340, a function of its own at 0x5370a0
inline int player_count()
{
    int last = -1;
    for (int i = 0; i < 16; i++)
        if (g_players[i])
            last = i;
    return last + 1;
}

// The names of two of the diplomacy natives, for their errors
extern "C" const char DAT_00749a8c[];   // SetEnemy
extern "C" const char DAT_00749a98[];   // SetNeutral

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
