// The players. Class_00730a1c is a player for the whole game; for each
// level (DAT_00767aac, Class_0073a940) it makes a Class_00733b90, its part
// in that level, which is the object the script natives for players get.
// Only what our code reads is a field; the bytes between are unknown_, by
// offset.
#ifndef E2150_PLAYER_H
#define E2150_PLAYER_H

#include "array.h"
#include "research.h"
#include "params.h"

class Class_00733b90;
class Class_0073a940;

// What a player makes at +0x58 (0xd8 bytes; constructor 0x573920, given
// the player): counted, references at +4. AddResearch and 0x58db40 call
// 0x576e90 on it after a change.
class Class_0073aa64 {
public:
    virtual int FUN_0045cab0();
    virtual int FUN_00574360(int a);
    virtual int FUN_00574460(int a);
    virtual Class_0073aa64 *FUN_005736e0(unsigned flags);  // the deleting destructor
    virtual int FUN_00573a20(int a);

    void FUN_00576e90();                // 0x5759f0 for each of its 14
    void FUN_00576eb0(int item);        // a research item the player now has
    int FUN_0046c620();                 // a reference given up: how many are left
    void FUN_005759c0(int id);          // a production record gone: its 14 at +0x10
                                        // that name it set to -1
    int FUN_00576ee0(int player);       // whether it takes the player's offer of an
                                        // alliance (0x470000, SetAlly's)

    int field_4;                        // the references
    BYTE unknown_08[0xd8 - 8];
};

class Class_0073d150;
class Class_00730f90;
class Class_0073ac24;
class Class_00730aec;
class Type_006ce670;
class Class_0072c744;
class Class_007398f0;

// Four words a player keeps at +0x1c, copied whole (0x46de70, 0x46dea0)
struct Type_0046de70 {
    int field_0[4];
};

// A player (0x22c bytes; constructor 0x46b990, config/classes.tsv)
class Class_00730a1c {
public:
    // The vtable, by the functions in its slots. Their parameters' types
    // aren't known beyond their size; our code calls none of them.
    virtual int FUN_0045cb20();
    virtual int FUN_0046bfa0(int a);
    virtual int FUN_0046c6e0(int a);
    virtual Class_00730a1c *FUN_0046bc90(unsigned flags);  // the deleting destructor
    virtual void FUN_006ffb70();
    virtual void FUN_006ffb80();
    // sets the number (+0x30), the race (+0x2c) and the name (+0x18), and
    // makes the parts in each level (Class_00733b90)
    virtual int FUN_0046ce50(int number, int race, int a, int b, const char *name);
    virtual int FUN_0046df20(int a);
    virtual void FUN_0046df00(int a);
    virtual void FUN_0046d030(int a, int b);
    virtual void FUN_0046d0d0(int a, int b);

    void FUN_00473380(const char *name, int enabled);   // EnableResearch's
    void FUN_004733d0(int a, const char *name, int enabled);    // EnableBuilding's
    void FUN_00473510(int enabled);     // the military units limit on or off (+0x60)
    void FUN_00473520(int limit);       // the military units limit (+0x64)
    int FUN_006320b0();                 // the military units limit (+0x64)
    Class_00733b90 *FUN_0046ded0(int level);    // its part in a level, by the level's index
    void FUN_00473630();                // 0x571440's, for every player, as a mission ends
    const char *FUN_0046de30();         // its name's characters (+0x18's, from +0xc)
    void FUN_0046ddc0(const char *name);    // its name: SetName's
    void FUN_0046de40(Type_006fe590 *out);  // its name, shared
    void FUN_0046de70(const Type_0046de70 *from);   // its +0x1c set
    Type_0046de70 FUN_0046dea0();       // and returned
    Class_00735134 *FUN_0046dee0();     // its research and production (+0x54)
    // Its production records: one added (0x52c2f0), one changed (0x52c320),
    // one gone (0x52c9e0), one moved to another's place (0x52cd30), and
    // each of its parts told
    void FUN_0046f830(Type_0052d3a0 *record);
    void FUN_0046f870(Type_0052d3a0 *record);
    void FUN_0046f8c0(int id);
    void FUN_0046f910(int id, int other);
    void FUN_0046f990(Class_0073a940 *level);   // its bit in every cell of the level,
                                                // in both layers (DAT_00767f70)
    void FUN_0046fbc0(Class_0073a940 *level, int layer);    // its friends' bits out of
                                                // the level's cells in a layer
    void FUN_0046fc70(WORD bits);       // the players by their bits and it made allies
    int FUN_00470340();                 // the first player whose offer it has, or -1
    void FUN_00470360(Class_0072c744 *building);    // its +0x94 set, held
    void FUN_004703b0(Class_0072c744 *building);    // let go of, if it's that one
    int FUN_004729c0(int level);        // whether it has a part in the level that
                                        // 0x5729e0 allows
    Class_00733b90 *FUN_004729f0();     // its part in the mission, or 0
    Class_00733b90 *FUN_00472a20();     // its part in the base, or 0
    void FUN_00472e40(Class_007398f0 *transport);   // its transport (+0x158) set, held
    int FUN_00472f60(Class_00730aec *object);   // whether the transport is on its way
                                        // to or from the object's level
    void FUN_00472ff0(Class_00730aec *object);  // the transport called to the object's
                                        // level (the command 0x112)
    void FUN_00473420(const Type_004127b0 *position);   // a position kept among the
                                        // last three, unless it's the last one
    int FUN_004734c0();                 // what's left of the military units limit
    void FUN_004734d0(int amount);      // more of it used
    void FUN_004734f0(int amount);      // and less
    int FUN_0062f630();                 // its +0x60
    int FUN_00473090(Class_0072c744 *building);     // 0x434680's
    int FUN_00473190(Class_0072c744 *building);     // 0x4346a0's: ticks
    Class_0073d150 *FUN_004735b0(int number);   // GetScriptUnit_467's
    void FUN_00473530(int number, Class_0073d150 *object);  // GetScriptUnit_468's
    int FUN_004739b0();                 // GetMoneySentToOrbit_1003's
    Class_0073aa64 *FUN_0046def0();     // its +0x58
    void FUN_0046f960(Class_00730a1c *other);   // 0x58db40's

    // Diplomacy (src/diplomacy.cpp): the players by their bits made its
    // allies, neutrals or enemies, unless they include itself
    void FUN_0046fce0(WORD bits);
    void FUN_0046fd40(WORD bits);
    void FUN_0046fda0(WORD bits);
    void FUN_004702b0(int player, int offered); // the player's offer of an alliance
                                                // to it, made or taken back

    // The research queue (src/research.cpp)
    void FUN_0046e170(int item);        // the item researched (AddResearch's): out of the queue
    void FUN_0046e880(int item);        // the item queued, after the ones it needs (0x116)
    void FUN_0046ea90(int item);        // the item out of the queue, paid back, and what needs it
    void FUN_0046ec50(int item);        // the item held, or let go on
    void FUN_0046ee30(int item);        // the items that need it out of the queue
    void FUN_0046ef20();                // the number of labs changed: the rate and times again
    int FUN_0046f0a0(int item);         // the item's entry in the queue, or -1
    int FUN_0046f0d0(int time);         // a time at the player's rate (rate(), out of line)
    __forceinline int rate(int time) { return (int)(time * field_144); }
    void FUN_0046f0f0();                // the entry chosen (field_128) begun, if it can be
    void FUN_0046f200();                // the research of a tick (the player's tick, 0x46df20)
    int FUN_0046f5c0(int amount, Type_0046e880 *entry); // the amount paid for the entry
    Class_0072cd70 *FUN_0046eef0();     // its research's field_24
    Class_00730a48 *FUN_0046ef00();     // its queue
    int FUN_0046ef10();                 // how many in its queue

    // Whether the entry's item has what it needs
    __forceinline int ready(int i)
    {
        Class_00735134 *research = field_54;
        return research->FUN_0052df60(field_114.field_4[i].field_0);
    }
    // The first entry not held whose item has what it needs, or -1
    __forceinline int first_ready()
    {
        int count = field_114.field_8;
        for (int i = 0; i < count; i++) {
            BYTE state = field_114.field_4[i].field_4;
            if ((state == 0 || state == 2) && ready(i))
                return i;
        }
        return -1;
    }
    // The entries numbered from 1, the held ones -1
    __forceinline void renumber()
    {
        int count = field_114.field_8;
        int number = 1;
        for (int i = 0; i < count; i++) {
            if (field_114.field_4[i].field_4 != 1)
                field_114.field_4[i].field_28 = number++;
            else
                field_114.field_4[i].field_28 = -1;
        }
    }

    BYTE unknown_04[4];
    Class_00733b90 *field_8[4];         // its parts, by level (0x46ce50 makes them)
    Type_006fe590 field_18;             // its name: SetName's
    Type_0046de70 field_1c;
    int field_2c;                       // the race: GetRace's
    WORD field_30;                      // the player's bit (0x46ce50 sets it): GetIFF's
    BYTE unknown_32[0x3c - 0x32];
    // Other players by their bits (+0x30), as diplomacy (src/diplomacy.cpp)
    // keeps them: its allies, its friends (itself and its allies; each of
    // its parts has a copy, +0x24), the rest, its neutrals and its enemies
    // (all but itself at first). 0x58e140 and 0x58e100 test another
    // player's bit against the neutrals and the enemies.
    WORD field_3c;
    WORD field_3e;
    WORD field_40;
    WORD field_42;
    WORD field_44;
    BYTE unknown_46[2];
    int field_48;                       // 2 at first; AddResearch and 0x58db40 update
                                        // +0x58 only while it's 2
    BYTE unknown_4c[0x54 - 0x4c];
    Class_00735134 *field_54;           // its research and production (src/research.h),
                                        // made by the constructor (0x46b990)
    Class_0073aa64 *field_58;           // made by the constructor (0x46b990), counted
    BYTE unknown_5c[4];
    int field_60;                       // EnableMilitaryUnitsLimit's
    int field_64;                       // SetMilitaryUnitsLimit's
    int field_68;                       // how much of the limit is used (0x4734c0)
    WORD field_6c;                      // the players it has offered an alliance, by bit
    WORD field_6e;                      // the players who have offered it one, by bit,
    Class_0072b6a0 field_70;            // and by number (0x4702b0)
    int field_84;                       // GetMoneySentToOrbit_440's
    BYTE unknown_88[0x94 - 0x88];
    Class_0072c744 *field_94;           // its building of kind 0x1c, held (0x4cbae0,
                                        // 0x4cbca0)
    BYTE unknown_98[0x114 - 0x98];
    Class_00730a48 field_114;           // its research queue: the order 0x116 adds to it
                                        // (FUN_004c96e0's 0x46e880)
    int field_128;                      // the queue's entry being researched, or -1
                                        // (0x46e170)
    BYTE unknown_12c[4];
    int field_130;                      // its labs: none, and nothing is researched
                                        // (0x46ef20); the rate is 0x7455a4's by it
    int field_134[4];                   // its labs by level: 0x46f5c0 shares a payment
                                        // among the parts by them, over field_130
    float field_144;                    // the rate research takes time at (0x46ef20)
    int field_148;                      // the ticks to the next payment, from 20 (0x46f200);
                                        // 0 as an entry is begun (0x46f0f0)
    int field_14c;                      // 1 while a payment is short: the entry waits for
                                        // the next (0x46f200)
    int field_150;                      // what's left to pay for the entry being researched
                                        // over the twentieths of its time (0x46ef20; 0x46f0f0
                                        // divides it by the labs too)
    int field_154;                      // flipped at each payment: 0, the parts pay from
                                        // the last level down, else from the first (0x46f5c0)
    Class_007398f0 *field_158;          // its transport between the base and the
                                        // mission, held (0x4cbae0 makes it with the
                                        // base's first building of kind 0x1d)
    BYTE unknown_15c[4];
    Type_004127b0 field_160[3];         // the last positions 0x473420 was given
    BYTE unknown_172[2];
    int field_174[3];                   // 30 seconds of ticks for each, as it's given
    int field_180;                      // which of the three is next
    int field_184[20];                  // the scripts' data (GetScriptData, SetScriptData);
                                        // the constructor clears 20, the loader reads 20
    Class_0073d150 *field_1d4[20];      // the scripts' units (GetScriptUnit_467 and
                                        // _468), held
    int field_224;                      // 0x58e230 sets it
    int field_228;                      // 0x58e280 sets it
};

// A level (0x1c0 bytes; constructor 0x55bae0, which 0x468bf0 calls before
// 0x469000 puts it in DAT_00767aac)
class Class_0073a940 {
public:
    virtual int FUN_0045ca40();
    virtual int FUN_0055d340(int a);
    virtual int FUN_0055dde0(int a);
    virtual Class_0073a940 *FUN_0055bdd0(unsigned flags);  // the deleting destructor
    virtual void FUN_006ffb70();
    virtual void FUN_0055cdb0();

    BYTE unknown_04[4];
    RECT field_8;                       // its edges, in tiles: a RECT, as
                                        // IsPointLocated_450 hands it to PtInRect
    Type_006fe590 field_18;             // its name: the .lnd's (0x55bf50), a language key
    Class_0073ac24 *field_1c;           // its mission (0x590300, given the level), counted
    BYTE unknown_20[0x28 - 0x20];
    int field_28;                       // the .lnd's map base height: the height 0x56a730's
                                        // height colours count from; 0x800 at first
    int field_2c;                       // the height per one of those colours; 0x10 at first
    int field_30;                       // the .lnd's border, in tiles (0x560c60 walls it off)
    BYTE unknown_34[0x3c - 0x34];
    int field_3c;                       // GetMissionTime's
    BYTE unknown_40[4];
    // From here to +0xe8, the .mis header as 0x568b70 reads it (the
    // constructor, 0x55bae0, copies it; docs/FORMATS.md)
    Type_006fe590 field_44;             // the .mis's name
    DWORD field_48[4];                  // the .lnd's id in the index (0x55bf50 checks it)
    BYTE field_58;                      // 0 or 1 water, 2 lava: what 0x612f30 and 0x615a90
                                        // draw the water grid as
    BYTE unknown_59[3];
    int field_5c;                       // the resources left: ResourcesLeftInMoney scales it.
                                        // The resources grid's sum at first (0x55eb20), less
                                        // what's mined (0x4993f0)
    WORD field_60;                      // the .lnd's width and height (0x55bf50 checks them)
    WORD field_62;
    DWORD field_64;                     // bit 0: those and +0x48 are known (0x55bf50 sets it)
    struct {
        BYTE field_0;                   // x, from the left edge: GetStartingPointX's
        BYTE field_1;                   // y, from the top edge: GetStartingPointY's
        BYTE unknown_2[2];
        BYTE field_4;                   // bit 0: the point is set and there's a player;
                                        // bits 2-3: its race (0x468060)
        BYTE unknown_5[3];
    } field_68[16];                     // the players' starting points, by number
    int field_e8;                       // between the tile set's pair of words at 0x73a8d0,
                                        // by the world tick's low 14 bits (0x55bf50, 0x568340)
    BYTE unknown_ec[0x1c0 - 0xec];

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
    void FUN_00567ee0(int a, int b, int c, int d, int e, int f, int g);    // Rain's
};

// The levels: the surface and the tunnels (0x469000 fills it)
extern "C" Class_0073a940 *DAT_00767aac[4];

// A level's index in DAT_00767aac, or -1: inline in GetWorldNum, IsInWorld,
// 0x4c8270, 0x5884b0 and 0x5903d0
static inline int level_index(const Class_0073a940 *level)
{
    for (int i = 0; i < 4; i++)
        if (DAT_00767aac[i] == level)
            return i;
    return -1;
}

// What a player's part in a level makes at +0x12c (0x2cc bytes;
// constructor 0x579570, given the part)
class Class_0073ab3c {
public:
    virtual int FUN_0045cb90();
    virtual int FUN_0057a710(int a);
    virtual int FUN_0057aa60(int a);
    virtual Class_0073ab3c *FUN_00578e90(unsigned flags);  // the deleting destructor
    virtual int FUN_0057a430();

    void FUN_00579230(Class_00733c60 *array, int index);
    // The object put on the map at a point, for the AI's player; 0 if it
    // couldn't be (0x588630 tries twice)
    int FUN_00583620(Class_0073d150 *object, int a, int x, int y, int *b, int *c);

    BYTE unknown_04[0x44 - 4];
    Class_00733b90 *field_44;           // its part (the constructor's argument)
    BYTE unknown_48[0xec - 0x48];
    int field_ec;                       // a player's number, ChooseEnemy's; -1 at first
    Class_0072cd10 field_f0;            // SetPointToAssemble's points
    Class_0072cd10 field_104;           // SetPointToGuard's
    Class_0072cd10 field_118;           // SetPointToQuarter's
    Class_0072cd10 field_12c;           // SetPointToAvoid's
    int field_140;                      // 0 to 31: 0x58d2b0 sets it
    int field_144;                      // 0 to 31: 0x58d2e0 sets it
    int field_148;                      // 0 to 31: 0x58d310 sets it
    Class_00733c60 field_14c;           // 0x58d340 hands one to 0x579230
    Class_00733c60 field_160;           // 0x58d3c0's
    Class_00733c60 field_174;           // 0x58d380's
    Class_00733c60 field_188;           // 0x58d400 hands one to 0x579230
    Class_00733c60 field_19c;           // 0x58d480's
    Class_00733c60 field_1b0;           // 0x58d440's
    unsigned field_1c4;                 // features: AIEnableFeatures sets and clears its bits
                                        // but 0, 2 and 3
    unsigned field_1c8;                 // bit 31: Defeat clears it, and calls 0x6958c0
    BYTE unknown_1cc[0x20c - 0x1cc];
    Class_0073ab50 field_20c;           // 0x58d8f0 empties it
    BYTE unknown_220[0x2a4 - 0x220];
    int field_2a4;                      // 0x58dfc0 sets it, above 200 only
    BYTE unknown_2a8[0x2b0 - 0x2a8];
    Class_0072b6a0 field_2b0;           // 0x58d980 adds to it, 0x58dad0 empties it
    BYTE unknown_2c4[4];
    Type_006ce670 *field_2c8;           // its script, running: 0x58d4c0 sets it
};

class Class_0072dd94;

// A player's part in one level (0x288 bytes; constructor 0x4c73b0)
class Class_00733b90 {
public:
    virtual int FUN_0045cc00();
    virtual int FUN_004c77c0(int a);
    virtual int FUN_004c7ce0(int a);
    virtual Class_00733b90 *FUN_004c7500(unsigned flags);  // the deleting destructor
    virtual void FUN_004c8100();
    virtual void FUN_006ffb80();
    virtual int FUN_004c86b0(int a);
    virtual void FUN_004ca940();
    virtual void FUN_004caaa0(int a);

    void FUN_004c9220(int amount);      // AddMoney's
    void FUN_004c9250(int amount);      // SetMoney's
    int FUN_004c9280();                 // GetMoney's
    void FUN_004cf920(const char *name, int enabled);   // EnableBuilding's
    void FUN_004cf940(const char *name, int enabled);   // EnableResearch's
    void FUN_004cf960(int enabled);     // EnableSendingToBase's
    Class_0073a940 *FUN_004c82b0();     // its level (+0xc)
    Class_0073ab3c *FUN_004c8ff0();     // +0x12c
    Class_00730f90 *FUN_004c8260();     // +0x14
    WORD FUN_00536ad0();                // 0x537160's
    void FUN_004c90d0(int amount, int reason);   // money in (+0x48)
    void FUN_004c9110(int amount, int reason);   // money out (+0x48), summed by reason
    void FUN_004cb420(int message, int a);       // a message, by its number (0x749010's)
    void FUN_004cd800(int item, int a); // a research item the player now has
    void FUN_004cdb90(int id);          // a production record added
    void FUN_004cda70(int id, int other, int change);   // one gone (0), changed (1, 2) or
                                        // moved to the other's place (3)
    void FUN_004cdbe0(int entry, int enabled);  // a building enabled or not
    void FUN_004cdc00(int item, int enabled);   // a research item enabled or not
    int FUN_004c96e0(Class_0072dd94 *command);  // carries out a player's command, by type
    Class_0072bcd4 **FUN_004cb610();    // its buildings (+0x2c; 0 until the first is added)

    void FUN_004c91c0(int amount);      // 0x42ed20's: money back
    // A building added and removed, by its kind (0x41b990, 0x41baa0)
    int FUN_004cdc20(Class_0072c744 *building);     // a number for it
    void FUN_004ce070(Class_0072c744 *building, int number);
    void FUN_004cbae0(Class_0072c744 *building);
    void FUN_004cbca0(Class_0072c744 *building);
    void FUN_004cbf60(Class_0072c744 *carrier, Class_0072c744 *building, int a);
    void FUN_004cc020(Class_0072c744 *carrier, Class_0072c744 *building);
    void FUN_004cc640(Class_0072c744 *building);
    void FUN_004cc6f0(Class_0072c744 *building);
    void FUN_004ce220(Class_0072c744 *building);    // a building with money to send
    int FUN_004ce360(Class_0073d150 *object, int a);    // 0x434b10's
    int FUN_004cfa60(int number);       // 0x434a60's
    int FUN_004cfa80(BYTE number, int a);
    void FUN_004cfb30(int number, int a);
    Class_0072bcd4 **FUN_004c82d0();    // its sources (+0x28)

    int FUN_005371e0();                 // its +0x1c, the player's number (0x5371a0)

    BYTE unknown_04[4];
    Class_00730a1c *field_8;            // its player (FUN_004c8150)
    Class_0073a940 *field_c;            // its level (FUN_004c8270)
    int field_10;                       // its level's index in DAT_00767aac, or -1
                                        // (FUN_004c8270); EnableBuilding passes it on
    Class_00730f90 *field_14;           // the game (DAT_00767a68) while it shows this
                                        // part, else 0 (0x47d650, through 0x4c8230)
    BYTE unknown_18[4];
    int field_1c;                       // the player's number: GetNumber's (FUN_004c8150)
    BYTE unknown_20[4];
    WORD field_24;                      // its player's friends (its +0x3e), which 0x58e0d0
                                        // tests another player's bit against
    BYTE field_26;                      // 1 the base's part, 0 the mission's (0x558ef0
                                        // names them so); 0x46f5c0's message, short
                                        // of money, is 5 for 1, else 4
    BYTE unknown_27[0x48 - 0x27];
    int field_48;                       // money
    BYTE unknown_4c[0x124 - 0x4c];
    int field_124;                      // whether it can send money to base (0x423a00)
    BYTE unknown_128[4];
    Class_0073ab3c *field_12c;          // made by the constructor
    int field_130;                      // 0x58db20 sets it
    int field_134;                      // money collected by now
    BYTE unknown_138[4];
    int field_13c;                      // money: AddMoney and SetMoney both add to it
    BYTE unknown_140[4];
    int field_144;                      // money sent to base, as +0x16c (0x423bc0)
    BYTE unknown_148[0x16c - 0x148];
    int field_16c;                      // money sent to base
    BYTE unknown_170[0x288 - 0x170];
};

// The players, by number (FUN_0046fe00 reads their bits, +0x30, and masks)
extern "C" Class_00730a1c *DAT_00767a6c[16];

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
        if (DAT_00767a6c[i])
            last = i;
    return last + 1;
}

#endif
