// What the menu's pages set up a game with, before it's started: the maps
// there are, who plays in each of the 15 places, and what the script of the
// game's kind says. One object, DAT_00a3ce10. Page 3 of the menu (0x63bc30)
// uses it without a network; pages 6 and 7 (0x63c550), a host's and a guest's,
// use the rest of it too, which sends and answers the machines' messages.
#ifndef E2150_GAMESETUP_H
#define E2150_GAMESETUP_H

#include <windows.h>
#include "string.h"
#include "part.h"
#include "mission.h"
#include "misheader.h"
#include "script.h"
#include "widgets.h"
#include "dialog.h"
#include "collection.h"
#include "gamestart.h"

struct Type_006ffe20;
struct Type_0063b7f0;

// An array of ids let go of
static __forceinline void destruct_ids(Class_007309d0 *ids)
{
    set_vftable(ids, &Class_007309f0::vftable);
    if (ids->field_4) {
        FUN_0071e2bc(ids->field_4);
        ids->field_4 = 0;
    }
    set_vftable(ids, &Class_0072b394::vftable);
}

// A map's header by its id, in the setup's map
struct Type_0064db00 {
    void *FUN_0064db00(unsigned flags);     // the deleting destructor
    void FUN_00645650();                // the destructor
    Type_00568f70 &FUN_0064c730(const Type_00568f70 &other);    // assigned

    Type_00568f70 field_0;
};

// The maps' headers by their ids (MFC's CMap; vtable 0x73c724)
class Class_0073c724 {
public:
    struct Entry {                      // 0xd8 bytes
        Entry *field_0;                 // the next in its bucket, or free
        unsigned field_4;               // the key's hash
        GUID field_8;                   // the map's id
        Type_0064db00 field_18;
    };

    __forceinline void construct()
    {
        set_vftable(this, &vftable);
        field_4 = 0;
        field_8 = 17;
        field_c = 0;
        field_10 = 0;
        field_14 = 0;
        field_18 = 10;
    }
    // A map's header, or 0 (MFC's Lookup)
    __forceinline Type_0064db00 *find(const GUID *id)
    {
        unsigned hash = FUN_00700500(*id) % field_8;
        if (!field_4)
            return 0;
        for (Entry *entry = field_4[hash]; entry; entry = entry->field_0)
            if (!memcmp(&entry->field_8, id, sizeof *id))
                return &entry->field_18;
        return 0;
    }
    __forceinline void destruct_entries();      // MFC's DestructElements, of all of them
    __forceinline void remove_all();            // MFC's RemoveAll
    __forceinline void empty()          // MFC's RemoveAll, its elements destructed out of line
    {
        if (field_4)
            for (unsigned i = 0; i < field_8; i++)
                for (Entry *entry = field_4[i]; entry; entry = entry->field_0)
                    entry->field_18.FUN_0064db00(0);
        if (field_4)
            FUN_0071e2bc(field_4);
        field_4 = 0;
        field_c = 0;
        field_10 = 0;
        field_14->FUN_006ffe50();
        field_14 = 0;
    }
    __forceinline void make_buckets(unsigned count)     // MFC's InitHashTable
    {
        if (field_4) {
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        field_4 = (Entry **)FUN_006f32e0(count * sizeof *field_4);
        memset(field_4, 0, count * sizeof *field_4);
        field_8 = count;
    }
    __forceinline Type_0064db00 *at(const GUID *id);    // the same, made if there's none
    void FUN_0064c320();                // the destructor
    Class_0073c724 *FUN_0064c610(unsigned flags);   // slot 3: the deleting destructor
    Entry *LS_0065da80();               // an entry, from the free ones (MFC's NewAssoc)

    static const Vftable vftable;

    const Vftable *field_0;             // its vtable
    Entry **field_4;                    // the buckets
    unsigned field_8;                   // how many
    int field_c;                        // how many entries
    Entry *field_10;                    // the free ones
    Type_006ffe20 *field_14;            // the blocks they come from
    int field_18;                       // how many a block has
};

// A file that's sent to another machine, or comes from it (0x28 bytes)
struct Type_0064d4c0 {
    GUID field_0;                       // the file's id
    int field_10;                       // the other machine's player
    int field_14;                       // the transfer's number
    DWORD field_18;                     // bit 8: it's sent; bit 9: it comes
    int field_1c;                       // how far it is: 0 asked for, 1 under way, 2 being stopped
    int field_20;
    int field_24;
};

// Those there are (vtable 0x73c714)
class Class_0073c714 {
public:
    typedef Type_0064d4c0 Element;

    Class_0073c714 *FUN_0064c850(unsigned flags);   // slot 3: the deleting destructor
    void FUN_0064d4c0(int size, int grow, int release);     // MFC's SetSize
    // MFC's RemoveAt with a count of one, inline
    __forceinline void remove_at(int index)
    {
        int move = field_8 - index - 1;
        if (move)
            memcpy(&field_4[index], &field_4[index + 1], move * sizeof *field_4);
        field_8--;
    }
    __forceinline void add(const Type_0064d4c0 &transfer)
    {
        int index = field_8;
        FUN_0064d4c0(index + 1, -1, 1);
        field_4[index] = transfer;
    }
    // Whether there's one of a kind (TRANSFER_*)
    __forceinline int any(DWORD kinds)
    {
        int i = 0;
        while (i < field_8 && !(field_4[i].field_18 & kinds))
            i++;
        return i < field_8;
    }

    static const Vftable vftable;

    const Vftable *field_0;             // its vtable
    Type_0064d4c0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The files a player lacks, or has (0x1c bytes)
struct Type_0064db90 {
    __forceinline Type_0064db90()
    {
        set_vftable(&field_8, &Class_007309f0::vftable);
        field_8.field_4 = 0;
        field_8.field_10 = 0;
        field_8.field_c = 0;
        field_8.field_8 = 0;
    }
    __forceinline ~Type_0064db90() { destruct_ids(&field_8); }
    Type_0064db90 *FUN_0064db90(unsigned flags);    // the deleting destructor, out of line

    int field_0;                        // the player
    int field_4;
    Class_007309d0 field_8;             // the files' ids
};

// Those of the players (vtable 0x73c704)
class Class_0073c704 {
public:
    typedef Type_0064db90 Element;

    Class_0073c704 *FUN_0064c890(unsigned flags);   // slot 3: the deleting destructor
    void FUN_0064d630(int size, int grow, int release);     // MFC's SetSize

    static const Vftable vftable;

    const Vftable *field_0;             // its vtable
    Type_0064db90 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A player of the session (0x28 bytes): DAT_00a3e9e8 has them
struct Type_0064c990 {
    __forceinline Type_0064c990()
    {
        field_4.field_0 = 0;
        field_4.init();
    }
    __forceinline ~Type_0064c990()
    {
        field_4.release();
        field_4.field_0 = 0;
    }
    __forceinline Type_0064c990(const Type_0064c990 &other) { LS_0065caf0(other); }
    Type_0064c990 *LS_0065caf0(const Type_0064c990 &other);     // the copy constructor
    Type_0064c990 &LS_0065d8c0(const Type_0064c990 &other);     // assigned

    int field_0;                        // its number
    Type_006fe590 field_4;              // its name
    int field_8;
    __int64 field_10;                   // when it was last heard of
    BYTE field_18;                      // 7: it's ready
    __int64 field_20;
};

// A session that can be joined (0x54 bytes): DAT_00a3e988 has them. What the
// connector says of it, in the shape of DirectPlay's DPSESSIONDESC2, then its
// address
struct Type_0064cee0 {
    struct Session {
        DWORD size;
        DWORD flags;
        GUID instance;
        GUID application;
        DWORD most_players;
        DWORD players;
        WCHAR *name;                    // what it says of itself (FUN_00696ea0)
        WCHAR *password;
        DWORD reserved[2];
        DWORD user[4];
    };

    __forceinline Type_0064cee0()
    {
        field_50.field_0 = 0;
        field_50.init();
    }
    __forceinline ~Type_0064cee0()
    {
        field_50.release();
        field_50.field_0 = 0;
    }
    __forceinline Type_0064cee0(const Session &session, const Type_006fe590 *name)
    {
        field_0 = session;
        field_50.copy(name);
    }
    __forceinline Type_0064cee0(const Type_0064cee0 &other) { LS_00652030(other); }
    Type_0064cee0 *LS_00652030(const Type_0064cee0 &other);     // the copy constructor
    Type_0064cee0 &LS_0065d920(const Type_0064cee0 &other);     // assigned

    Session field_0;
    Type_006fe590 field_50;
};

// The two's arrays; each only resized here
struct PlayersArray {
    typedef Type_0064c990 Element;

    void FUN_0064c990(int size, int grow, int release);     // MFC's SetSize

    const Vftable *field_0;             // its vtable
    Type_0064c990 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

struct SessionsArray {
    typedef Type_0064cee0 Element;

    void FUN_0064cee0(int size, int grow, int release);     // MFC's SetSize
    SessionsArray *FUN_0069ff40(unsigned flags);            // the deleting destructor

    const Vftable *field_0;             // its vtable
    Type_0064cee0 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// And one of 0x14 bytes an element, plain
struct Type_0064d910 {
    struct Element {
        int field_0[5];
    };

    void FUN_0064d910(int size, int grow, int release);     // MFC's SetSize

    const Vftable *field_0;             // its vtable
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// A script held
struct HeldScript {
    __forceinline HeldScript() : field_0(0) {}
    __forceinline ~HeldScript()
    {
        if (field_0)
            field_0->FUN_006cef40();
    }
    __forceinline void take(Class_0073ceec *script)
    {
        if (field_0)
            field_0->FUN_006cef40();
        field_0 = script;
    }
    HeldScript *LS_0065da50(unsigned flags);        // the deleting destructor, out of line

    Class_0073ceec *field_0;
};

// The setup (0x348 bytes)
class Type_00644e90 {
public:
    enum { PLACES = 15 };
    enum { PLAYERS_ID = 0x52d, RACES_ID = 0x53e };      // the places' boxes

    Type_00644e90 *FUN_00644e90();      // the constructor
    void FUN_00644ff0();                // the destructor
    // A map chosen (0x63f480), and who plays on it without a network: the
    // player in the first place, a script in the second
    BYTE FUN_00645350(Class_0073b1bc *page, int a);
    // Who plays in a place, chosen: a player of the machine's is in one place
    void FUN_00645440(Class_0073b1bc *page, int place, int who);
    BYTE LS_00655e30(Class_0073b1bc *page);  // the game started without a network
    // Between machines (src/setupnetwork.cpp). The host's page and a guest's:
    BYTE FUN_006456c0(Class_0073b1bc *page);    // a session's page made
    BYTE FUN_006461c0(Class_0073b1bc *page);    // the lines that came shown; 0 once it's over
    BYTE FUN_00646310(Class_0073b1bc *page);    // a guest's time: 0 once the host is lost
    BYTE FUN_00646460(Class_0073b1bc *page);    // the host's
    BYTE FUN_00646570(Class_0073b1bc *page, int a);     // the host's map changed: all places anew
    BYTE FUN_00646770(Class_0073b1bc *page, int a);     // its script changed
    BYTE FUN_00646850(Class_0073b1bc *page, int a, int b);  // its players' races
    BYTE FUN_00646eb0(Class_0073b1bc *page, int place); // a free place asked for
    BYTE FUN_00647800(Class_0073b1bc *page);    // the races' box turned on or off
    BYTE FUN_00647900(Class_0073b1bc *page, int tell);  // the files that come given up
    void FUN_00649c70(int player);              // what's sent to a player given up
    void FUN_0064a1c0(int player, int transfer);    // a file that was asked for comes
    void FUN_0064a2b0(int player);              // one is sent no more
    // A message to the others (SETUP_*); 0 if the session's lost
    int FUN_0064b080(int message, Class_0073b1bc *page, const void *data);
    BYTE FUN_00645940(Class_0073b1bc *page);     // a session joined: its page's first look
    BYTE FUN_00645dc0(Class_0073b1bc *page);     // that it's open, or joined, told
    BYTE FUN_006469f0(Class_0073b1bc *page, int place, int choice);  // a place's box: the choice
    BYTE FUN_00646fb0(Class_0073b1bc *page);     // the seconds before the start begin
    BYTE FUN_006473b0(Class_0073b1bc *page);     // the session left: 0 if not
    BYTE FUN_00647a20(Class_0073b1bc *page);   // the page left: all of it emptied
    // The messages come read. A guest's: the state the host sends
    int FUN_006431d0(Class_0073b1bc *page);
    int FUN_00649080(const Type_0063b7f0 *game);   // the first: 0 if the programs differ
    int FUN_00647d70(Class_0073b1bc *page, const Type_0063b7f0 *game, int a, int b, int rate);
                                                // the game starts
    void FUN_00647c00(Class_0073b1bc *page, const Type_0063b7f0 *game);     // it's about to
    int FUN_00648050(Class_0073b1bc *page, Class_0073d078 *stream);     // what's said to each
    int FUN_00649500(Class_0073b1bc *page, const Type_0063b7f0 *game, int *missing,
                      unsigned *changed);       // what has changed
    int FUN_00649800(Class_0073b1bc *page);     // a file that's missing asked for
    void FUN_00649b40(Class_0073b1bc *page);    // that it comes, shown
    void FUN_00648d80(Class_0073b1bc *page, int missing);   // the places shown
    void FUN_0063e7f0(Class_0073b1bc *page, const Type_0063b7f0 *game, unsigned changed);
    int FUN_0064b780(Class_0073b1bc *page, int transfer, DWORD bits, const Type_006fe590 *name);
                                                // a file comes: 0 if the session's lost
    // The host's: what the players sent
    int FUN_00643920(Class_0073b1bc *page);
    void FUN_00649d30(Class_0073b1bc *page, int player, int place, int race);   // a choice
    void FUN_00649e60(Class_0073b1bc *page, int player, int index, GUID *id, DWORD bits);
                                                // a file sent to it
    int FUN_0064a320(Class_0073b1bc *page);    // the game started
    // The state sent by the host; what: SEND_*, more: more of its bits
    int FUN_006423d0(Class_0073b1bc *page, DWORD what, int more);
    void FUN_0064a8e0(Type_0063b7f0 *game, Class_0073b1bc *page);   // it, made of the page
    void FUN_0064ae60();                // the files the host lacks asked for
    int FUN_00641d90(Class_0073b1bc *page, int now);   // the places shown
    int FUN_006486f0(int transfer, int player, int over);  // a transfer's news: the host's,
    int FUN_00648950(int transfer, int player, int over);  // and a guest's

    __forceinline int races_open()      // whether the kind of game lets the races be chosen
    {
        return field_e4 && FUN_006ce3a0(field_e4, 9);
    }
    __forceinline void close_transfer()     // its window
    {
        if (field_334) {
            field_334->FUN_006278e0(-1);
            field_334 = 0;
        }
    }
    __forceinline int receive();        // a message come put in field_310: its size, or 0

    // The session's over, and why: 6 it was lost
    __forceinline void lose(int why)
    {
        field_0 = 0x200;
        field_330 = why;
    }
    // The game started with the map, the script and the places; the names are
    // the players'
    int FUN_006405d0(Class_0073b1bc *page, int own, BYTE network, BYTE chosen, const GUID *map,
                     LSClass_0074faa4 *names);
    void FUN_0064bb60(unsigned resource);   // the ids a text file lists put in field_110

    // The game's kinds, the maps and the players' lists read and shown, for a
    // session or without a network: 0 if there's nothing to choose
    int FUN_0063d070(Class_0073b1bc *page, int session);
    void FUN_0063f480(Class_0073b1bc *page, int index);     // a map chosen,
    void FUN_0063f8d0(Class_0073b1bc *page, int kind);      // a kind,
    void FUN_0063fd60(Class_0073b1bc *page, int which, int state);  // one of its choices

    int FUN_0063ff70(const struct Type_0063b7f0 *game, unsigned *found, GUID *missing);
                                        // whether a file the session's game needs isn't here

    __forceinline int ready(Class_0073b1bc *page);
    __forceinline void show_races(Class_0073b1bc *page);
    __forceinline void show_resources(Class_0073b1bc *page, LSType_00715ff0 *text);
    __forceinline void drop_script();
    __forceinline void leave_script();
    __forceinline void empty();

    DWORD field_0;                      // bits: 0 at first; 2 and 3 files are awaited, 4 none
                                        // is, 6 it's closed, 9 the session is lost
    Class_0073c724 field_4;             // the maps seen so far
    Type_00568f70 field_20;             // the map chosen
    HeldScript field_e0;                // the script of the game's kind,
    Type_006ce670 *field_e4;            // and its running copy
    Class_007309d0 field_e8;            // the maps' ids, by the list's lines
    Class_007309d0 field_fc;
    Class_007309d0 field_110;           // the ids a file lists
    Class_007309d0 field_124;
    Class_007309d0 field_138;           // the computer players' scripts
    Type_0046a2b0 field_14c;            // what the game's started with
    LSClass_00751158 field_224;
    GUID field_238;                     // at a guest's, what the host's game is made of: its
    GUID field_248;                     // kind, its map
    GUID field_258;                     // and the map's .lnd
    Class_0073c714 field_268;           // the files under way
    Class_0073c704 field_27c;           // the files each player lacks
    int field_290[PLACES];              // who's in a place: -1 closed, 0 nobody, 1 to field_308 a
                                        // script, then the machine's own; 0x100 and more a player
    int field_2cc[PLACES];              // that player's number
    int field_308;                      // how many scripts there are
    int field_30c;                      // the race a guest has chosen
    BYTE *field_310;                    // where a message that came is put,
    int field_314;                      // and its size
    int field_318;                      // the answer to the message shown, -1 before
    Class_0073b1bc *field_31c;          // a window held
    __int64 field_320;                  // when it was last sent to the others
    __int64 field_328;                  // when the game's start was asked for
    int field_330;                      // what's shown once the session is over
    Class_0073b1bc *field_334;          // the window that shows a transfer, or 0
    int field_338;
    int field_33c;
    int field_340;                      // what a guest lacks, which it tells the host: 0 nothing
    Class_0073b1bc *field_344;          // the session's page
};

// Whether the players' races are given by the map: the box is on and the
// script of the game's kind lets it
__forceinline int Type_00644e90::ready(Class_0073b1bc *page)
{
    return ((Class_0073b264 *)page->FUN_0062a140(0x553))->FUN_0062d460() && field_e4
           && !FUN_006ce3a0(field_e4, 9);
}

extern "C" Type_00644e90 DAT_00a3ce10;

__forceinline void Class_0073c724::remove_all()
{
    if (field_4)
        FUN_0071e2bc(field_4);
    field_4 = 0;
    field_c = 0;
    field_10 = 0;
    field_14->FUN_006ffe50();
    field_14 = 0;
}

#endif
