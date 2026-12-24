// What a level (Level, src/player.h) keeps in itself: its weather,
// its points by number and two arrays.
#ifndef E2150_LEVEL_H
#define E2150_LEVEL_H

#include <windows.h>
#include <string.h>
#include "counted.h"
#include "array.h"
#include "collection.h"
#include "game.h"

class Level;
class Stream;

// A weather effect (0x5c bytes; constructor inline). Its kind says who made
// it, as the levels' natives call them: 0 Rain, 1 Snow, 2 and 0 together
// Storm, 3 MeteorRain, 4 Wind. Rain and snow are in grid cells, the others
// in tiles. novtable: the ones made on the stack are only ever copied, and
// the game stores no vtable in those either. Nor does it set the fields a
// kind has no use for before it copies all of them (0x56e270 to 0x56e910):
// those hold what the stack had, as ours do.
class __declspec(novtable) WeatherEffect {
public:
    virtual unsigned class_bits();
    virtual int FUN_0056d4a0(Stream *stream);           // read, and
    virtual int FUN_0056d620(Stream *stream);           // written: 1
    virtual WeatherEffect *deleting_destructor(unsigned flags);  // the deleting destructor

    WeatherEffect *FUN_00570790(const WeatherEffect &other);    // copied: itself

    BYTE field_4;                       // the kind
    int field_8;                        // its number, one more for each made
    int field_c;                        // where: x
    int field_10;                       // and y
    int field_14;                       // its radius
    int field_18;                       // the ticks it grows for,
    int field_1c;                       // stays,
    int field_20;                       // and fades
    int field_24;                       // its strength in full
    int field_28;                       // the second one (storm, meteor rain)
    int field_2c;                       // a direction, 0 to 255 (meteor rain, wind)
    int field_30;                       // an angle, 0x30 to 0x40 (meteor rain)
    int field_34;                       // the tick it starts to fade,
    int field_38;                       // and ends
    BYTE field_3c;                      // 0 growing, 1 staying, 2 fading
    int field_40;                       // the ticks it had at the last step,
    int field_44;                       // its age, in ticks
    int field_48;                       // the tick of the next step
    int field_4c;                       // its strength now
    int field_50;                       // whether it overlaps another
    int field_54;                       // how far the wind moved it, in 1024ths: x
    int field_58;                       // and y
};

// The effects (0x14 bytes; vtable 0x73aa14)
class Class_0073aa14 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00570350(Stream *stream);           // read, and
    virtual int FUN_00570440(Stream *stream);           // written: 1
    virtual Class_0073aa14 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_005704c0(int size, int grow, int release);     // MFC's SetSize

    // MFC's RemoveAt with a count of one, inline
    void remove_at(int index)
    {
        int move = count - (index + 1);
        WeatherEffect *gone = &elements[index];
        for (int count = 1; count; count--, gone++)
            gone->deleting_destructor(0);
        if (move)
            memcpy((void *)&elements[index], &elements[index + 1], move * sizeof *elements);
        this->count--;
    }

    // MFC's Add, inline
    void add(const WeatherEffect &effect)
    {
        int index = count;
        FUN_005704c0(index + 1, -1, 1);
        elements[index] = effect;
    }

    WeatherEffect *elements;
    int count;
    int room;
    int grow_by;
};

// A level's weather (0x70 bytes; constructor 0x56d820)
class Weather : public SavedObject {
public:
    int FUN_0056d9b0(Stream *stream);           // slot 1: read, and
    int FUN_0056db40(Stream *stream);           // slot 2: written: 1
    Weather *FUN_0056d8d0(unsigned flags);          // slot 3: the deleting destructor

    static const Vftable vftable;

    Weather *construct();               // the constructor
    void destruct();                    // the destructor

    void FUN_0056dcf0();                // the cells' amounts made again
    void FUN_0056dd30(Level *level);
    int FUN_0056dd40(int a);            // its tick (0x561460 calls it): 1
    void FUN_0056e270(int x, int y, int radius, int grow, int stay, int fade,
                      int strength, int number);    // rain; -1 for a new number
    void FUN_0056e3f0(int x, int y, int radius, int grow, int stay, int fade,
                      int strength);    // snow
    void FUN_0056e550(int x, int y, int radius, int grow, int stay, int fade,
                      int strength, int second, int number);    // what storms add to rain
    void FUN_0056e6a0(int x, int y, int radius, int grow, int stay, int fade,
                      int rain, int strength, int second);      // a storm: the two
    void FUN_0056e710(int x, int y, int radius, int grow, int stay, int fade,
                      int strength, int second, int direction, int angle);  // meteor rain
    void FUN_0056e910(int grow, int stay, int fade, int strength, int direction);   // wind
    void FUN_0056ea30(int x, int y);    // of the effects over a tile, the one with
                                        // the longest to go made to fade
    void FUN_0056ec00(int x, int y, int strength);  // a lightning at a tile
    void FUN_0056ec80(int x, int y, int strength);  // a meteor
    int FUN_0056ed40();                 // whether it rains, snows or storms,
    int FUN_0056ed60();                 // rains,
    int FUN_0056ed70();                 // snows
    int FUN_0056ed80(int x, int y);     // whether a tile is in one of those
    void FUN_0056ee40(WeatherEffect *effect, int again);    // rain's or snow's step
    void FUN_0056efe0(WeatherEffect *effect);       // one ended
    int FUN_0056f0a0();                 // the overlaps found again: whether there are any
    void FUN_0056f1b0(int x, int y, int radius, int strength);  // added to the cells
    void FUN_0056f3d0(int x, int y, int radius, int strength);
    int FUN_0056f5c0();                 // the snow on the units in its cells: whether any
                                        // has some
    void FUN_0056f8d0(WeatherEffect *effect);       // a lightning of a storm's
    void FUN_0056fab0(WeatherEffect *effect);       // a meteor of a rain's
    void FUN_00570120(int *x, int *y, int *height, const RECT *edges);  // the highest tile
                                        // around one, and its height
    void FUN_00570260();                // the wind turned a little
    void FUN_0056fe20(Position *position, int entry);
    void FUN_0056ff90(Position *from, Position *to, int entry);

    Level *field_8;
    Class_0073aa14 effects;             // the effects
    int field_20;                       // the next one's number
    int field_24;                       // how many of each kind: rain,
    int field_28;                       // snow,
    int field_2c;                       // storm,
    int field_30;                       // meteor rain,
    int field_34;                       // and wind
    int field_38;                       // whether rains or snows overlap (0x56f0a0)
    int field_3c;                       // set as they stop: the cells are to be made again
    int field_40;                       // the ticks until they're made again
    int field_44;                       // whether a unit had snow on it last time
    int field_48;                       // the ticks until 0x56f5c0 is asked again (60),
    int field_4c;                       // the winds are put together (90)
    int field_50;                       // how far from its own the wind is, -4 to 4: x,
    int field_54;                       // and y
    int field_58;                       // the ticks until that changes (20)
    int field_5c;                       // the time of day the light was last looked at for,
                                        // 0 to 255; -1 at first
    int field_60;                       // the parameters' group 0x11 (0x4ba710): the lightnings
    int field_64;                       // how many are in it
    int field_68;                       // the group 0x12: the meteors
    int field_6c;
};

// The templates' own classes, under those that add reading and writing to
// them: only their vtables are known
struct Class_0073a988 { static const Vftable vftable; };    // of 0x73a978
struct Class_0073a998 { static const Vftable vftable; };    // of 0x73a968
struct Class_0073a9a8 { static const Vftable vftable; };    // of 0x73a958

// A level's points by number (0x1c bytes; vtable 0x73a988, then the
// level's own 0x73a978): the shape of MFC's CMap. A point is its x and y
// from the level's edges in the low two bytes, bit 16, and a word from 17.
class Class_0073a978 {
public:
    struct Entry {
        Entry *next;                    // the next in its bucket, or on the free list
        unsigned field_4;               // its bucket
        unsigned field_8;               // the number
        unsigned field_c;               // the point
    };

    virtual unsigned class_bits();
    virtual int FUN_0056c600(Stream *stream);           // read, and
    virtual int FUN_0056c770(Stream *stream);           // written: 1
    virtual Class_0073a978 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    Class_0073a978 *FUN_0056ccb0(int block);
    Entry *FUN_0056d440();              // MFC's NewAssoc

    // MFC's GetAssocAt, inline
    Entry *find(unsigned key, unsigned &hash)
    {
        hash = (key >> 4) % field_8;
        if (!field_4)
            return 0;
        for (Entry *entry = field_4[hash]; entry; entry = entry->next)
            if (entry->field_8 == key)
                return entry;
        return 0;
    }

    // MFC's Lookup, inline: whether there's a point by the number
    __forceinline int lookup(unsigned key, unsigned &value)
    {
        unsigned hash;
        Entry *entry = find(key, hash);
        if (!entry)
            return 0;
        value = entry->field_c;
        return 1;
    }

    // MFC's operator [], inline: the point by the number, made if there's none
    __forceinline unsigned &at(unsigned key)
    {
        unsigned hash;
        Entry *entry;
        if ((entry = find(key, hash)) == 0) {
            if (!field_4)
                make_buckets(field_8);
            entry = new_entry();
            entry->field_4 = hash;
            entry->field_8 = key;
            entry->next = field_4[hash];
            field_4[hash] = entry;
        }
        return entry->field_c;
    }

    // MFC's InitHashTable, inline
    __forceinline void make_buckets(unsigned count)
    {
        field_4 = (Entry **)allocate_cleared(count * sizeof(Entry *));
        memset(field_4, 0, count * sizeof(Entry *));
        field_8 = count;
    }

    // MFC's NewAssoc, inline
    __forceinline Entry *new_entry()
    {
        if (!field_10) {
            BlockLink *block = add_pool_block(&field_14, field_18, sizeof(Entry));
            Entry *entry = (Entry *)(block + 1);
            entry += field_18 - 1;
            for (int i = field_18 - 1; i >= 0; i--, entry--) {
                entry->next = field_10;
                field_10 = entry;
            }
        }
        Entry *entry = field_10;
        field_10 = entry->next;
        field_c++;
        construct_elements(&entry->field_8, 1);
        construct_elements(&entry->field_c, 1);
        return entry;
    }

    // MFC's GetNextAssoc, inline: -1 stands for the first entry
    __forceinline Entry *next(Entry *position, unsigned &key, unsigned &value)
    {
        Entry *entry = position;
        if (entry == (Entry *)-1)
            for (unsigned i = 0; i < field_8; i++)
                if ((entry = field_4[i]) != 0)
                    break;
        Entry *after;
        if ((after = entry->next) == 0)
            for (unsigned i = entry->field_4 + 1; i < field_8; i++)
                if ((after = field_4[i]) != 0)
                    break;
        key = entry->field_8;
        value = entry->field_c;
        return after;
    }

    Entry **field_4;                    // the buckets, 0 until the first is added
    unsigned field_8;                   // how many
    int field_c;                        // how many entries
    Entry *field_10;                    // the free ones
    BlockLink *field_14;                // the blocks they come from
    int field_18;                       // how many a block has
};

// Something a level makes after a while (0x1c bytes): 0x416680 makes it
struct Type_00568470 {
    Type_00568470() : field_0(-1) {}
    Type_00568470(int id, int b, int c, int d, int e, int f, int ticks)
        : field_0(id), field_4(b), field_8(c), field_c(d), field_10(e), field_14(f),
          field_18(ticks) {}

    int field_0;                        // the entry's id, -1 at first
    int field_4;                        // where: 0x416680 hands these three to its slot 13
    int field_8;
    int field_c;
    int field_10;                       // and these to its +0x78 and +0x7c
    int field_14;
    int field_18;                       // the ticks left
};

class Class_0073a968 {
public:
    virtual unsigned class_bits();
    virtual int FUN_0056c800(Stream *stream);           // read, and
    virtual int FUN_0056c950(Stream *stream);           // written: 1
    virtual Class_0073a968 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef Type_00568470 Element;
    void FUN_0056cce0(int size, int grow, int release);     // MFC's SetSize

    void remove_at(int index)
    {
        int move = count - (index + 1);
        destruct_elements(&elements[index], 1);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    // MFC's Add, inline
    void add(const Type_00568470 &element)
    {
        int index = count;
        FUN_0056cce0(index + 1, -1, 1);
        elements[index] = element;
    }

    Type_00568470 *elements;
    int count;
    int room;
    int grow_by;
};

// One of the steps of a parameters' entry of kind 0x10004, from its
// value 18 (+0x48)
struct Type_004b8190 {
    int field_0;                        // the entry of what's made, -1 after the last
    int field_4;                        // when, in ticks
    int field_8;                        // where: the direction from the middle, 0 to 255,
    int field_c;                        // and how far, in quarters of a tile
    int field_10;
};

struct Type_004b7d30 {
    BYTE unknown_00[0x48];
    Type_004b8190 field_48[8];
};

// What the level's array at +0x1a4 holds (0x2c bytes; constructor 0x4b7cd0):
// steps at a place, each with its own time, from one of the parameters'
// entries (0x4b7d30 sets it going)
class Class_00732c88 : public CountedObject {
public:
    static const Vftable vftable;

    Class_00732c88 *FUN_004b7cd0();     // the constructor
    Class_00732c88 *construct();        // the same, inline in 0x4b8190
    Class_00732c88 *FUN_004b7d00(unsigned flags);   // slot 3, the deleting destructor
    // Set going in a level, the current one if it's 0: added to those it asks
    void FUN_004b7d30(int entry, Level *level, const Position *position,
                      const Angles *facing, WORD bits);
    int FUN_004b7de0(Stream *stream);           // slot 1: read
    int FUN_004b7ea0(Stream *stream);           // slot 2: written
    int FUN_004b7f40(Level *level);             // a tick: 0 when it's done
    // What a step makes, made
    void FUN_004b8190(Level *level, int entry, int direction, int distance);
    // Where: from the middle, unless that's outside the level
    void FUN_004b8470(Level *level, BYTE direction, int distance,
                      Position *position);

    unsigned field_c;                   // the entry's id
    Type_004b7d30 *field_10;            // the entry's values
    WORD field_14;                      // the bits of the player whose it is
    Position field_16;                  // where
    Angles field_1c;                    // its facing
    int field_20;                       // the ticks so far
    int field_24;                       // when the next step is
    int field_28;                       // which step
};

// Objects held (0x14 bytes): the level's at +0x1a4, each asked every tick
// by 0x4b7f40 whether it's still needed
class Class_0073a958 {
public:
    virtual unsigned class_bits();
    virtual int FUN_004159c0(Stream *stream);
    virtual int FUN_00474150(Stream *stream);
    virtual Class_0073a958 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    CountedObject **elements;
    int count;
    int room;
    int grow_by;
};

// A cell of the grid (g_cells): its objects, 0 for none
struct Type_0056d370 {
    int FUN_0056d370(Stream *stream);           // read: 1

    CellArray *field_0;
};

// Numbers of two bytes (0x14 bytes; vtable 0x73a9b8)
class Class_0073a9b8 {
public:
    virtual unsigned class_bits();
    virtual int FUN_0056ca70(Stream *stream);           // read, and
    virtual int FUN_0056cb30(Stream *stream);           // written: 1
    virtual Class_0073a9b8 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00525b90(int size, int grow, int release);     // MFC's SetSize

    WORD *elements;
    int count;
    int room;
    int grow_by;
};

// Pointers to pixels (0x14 bytes; vtable 0x73a920): the map view's surfaces',
// 0x78a058
class Class_0073a920 {
public:
    virtual unsigned class_bits();
    virtual int FUN_00404120(Stream *stream);
    virtual int FUN_00404120_s2(Stream *stream);
    virtual Class_0073a920 *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef DWORD *Element;
    DWORD **elements;                   // each surface's pixels, in the map view's
    int count;
    int room;
    int grow_by;
};

// Those by a number of two bytes (0x1c bytes; vtable 0x73a910), the shape of
// MFC's CMap: the terrain's tiles by the kinds of their corners, as its file
// has them (LoadTerrainDat, 0x562030), at 0x78a070
class TileTable {
public:
    struct Entry {
        Entry *next;                    // the next in its bucket, or on the free list
        unsigned bucket;                // its bucket
        WORD key;                       // the number
        Class_0073a9b8 *field_c;        // the numbers
    };

    virtual unsigned class_bits();
    virtual int FUN_00404120(Stream *stream);
    virtual int FUN_00404120_s2(Stream *stream);
    virtual TileTable *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // MFC's Lookup, inline: whether there are numbers by the key
    __forceinline int lookup(WORD key, Class_0073a9b8 *&value)
    {
        Entry *entry = 0;
        if (field_4)
            for (entry = field_4[(key >> 4) % field_8]; entry; entry = entry->next)
                if (entry->key == key)
                    break;
        if (!entry)
            return 0;
        value = entry->field_c;
        return 1;
    }

    Entry *FUN_0056d3e0();              // MFC's NewAssoc

    Entry **field_4;                    // the buckets, 0 until the first is added
    unsigned field_8;                   // how many
    int field_c;                        // how many entries
    Entry *field_10;                    // the free ones
    BlockLink *field_14;                // the blocks they come from
    int field_18;                       // how many a block has
};

// By tile: the ground's height, and the water's with the bits above it
extern "C" WORD g_ground_height[256][256];
extern "C" WORD g_water_height[256][256];

// An object put in a grid cell's array and taken out of it: the cell given,
// or by its position
extern "C" int __stdcall FUN_00561850(MapObject *object, int x, int y);
extern "C" int __stdcall FUN_00561ad0(MapObject *object, int x, int y);

#endif
