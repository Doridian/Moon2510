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
// kind has no use for before it copies all of them (Weather::add_rain to Weather::add_wind):
// those hold what the stack had, as ours do.
class __declspec(novtable) WeatherEffect {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read, and
    virtual int write(Stream *stream);                  // written: 1
    virtual WeatherEffect *deleting_destructor(unsigned flags);  // the deleting destructor

    WeatherEffect *assign(const WeatherEffect &other);          // copied: itself

    BYTE kind;                          // the kind
    int number;                         // its number, one more for each made
    int centre_x;                       // where: x
    int centre_y;                       // and y
    int radius;                         // its radius
    int growing_ticks;                  // the ticks it grows for,
    int staying_ticks;                  // stays,
    int fading_ticks;                   // and fades
    int full_strength;                  // its strength in full
    int second_strength;                // the second one (storm, meteor rain)
    int direction;                      // a direction, 0 to 255 (meteor rain, wind)
    int fall_angle;                     // an angle, 0x30 to 0x40 (meteor rain)
    int fade_tick;                      // the tick it starts to fade,
    int end_tick;                       // and ends
    BYTE phase;                         // 0 growing, 1 staying, 2 fading
    int last_step_ticks;                // the ticks it had at the last step,
    int ticks_so_far;                   // its age, in ticks
    int next_step_tick;                 // the tick of the next step
    int strength_now;                   // its strength now
    int does_overlap;                   // whether it overlaps another
    int drift_x;                        // how far the wind moved it, in 1024ths: x
    int drift_y;                        // and y
};

// The effects (0x14 bytes; vtable WeatherEffectArray)
class WeatherEffectArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read, and
    virtual int write(Stream *stream);                  // written: 1
    virtual WeatherEffectArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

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
        set_size(index + 1, -1, 1);
        elements[index] = effect;
    }

    WeatherEffect *elements;
    int count;
    int room;
    int grow_by;
};

// A level's weather (0x70 bytes; constructor Weather::construct)
class Weather : public SavedObject {
public:
    int own_read(Stream *stream);               // slot 1: read, and
    int own_write(Stream *stream);              // slot 2: written: 1
    Weather *own_deleting_destructor(unsigned flags);  // slot 3: the deleting destructor

    static const Vftable vftable;

    Weather *construct();               // the constructor
    void destruct();                    // the destructor

    void make_cells_again();            // the cells' amounts made again
    void set_level(Level *level);
    int tick(int a);                    // its tick (Level::tick calls it): 1
    void add_rain(int x, int y, int radius, int grow, int stay, int fade,
                  int strength, int number);        // rain; -1 for a new number
    void add_snow(int x, int y, int radius, int grow, int stay, int fade,
                  int strength);        // snow
    void add_storm(int x, int y, int radius, int grow, int stay, int fade,
                   int strength, int second, int number);       // what storms add to rain
    void add_rain_storm(int x, int y, int radius, int grow, int stay, int fade,
                        int rain, int strength, int second);    // a storm: the two
    void add_meteor_rain(int x, int y, int radius, int grow, int stay, int fade,
                         int strength, int second, int direction, int angle);  // meteor rain
    void add_wind(int grow, int stay, int fade, int strength, int direction);       // wind
    void fade_longest_at(int x, int y);  // of the effects over a tile, the one with
                                        // the longest to go made to fade
    void strike_lightning(int x, int y, int strength);  // a lightning at a tile
    void drop_meteor(int x, int y, int strength);   // a meteor
    int is_bad_weather();               // whether it rains, snows or storms,
    int is_raining();                   // rains,
    int is_snowing();                   // snows
    int is_tile_in_effect(int x, int y);  // whether a tile is in one of those
    void step_rain_or_snow(WeatherEffect *effect, int again);  // rain's or snow's step
    void end_effect(WeatherEffect *effect);         // one ended
    int find_overlaps();                // the overlaps found again: whether there are any
    void add_to_cells(int x, int y, int radius, int strength);  // added to the cells
    void put_in_cells(int x, int y, int radius, int strength);
    int cover_units_with_snow();        // the snow on the units in its cells: whether any
                                        // has some
    void strike_storm_lightning(WeatherEffect *effect);  // a lightning of a storm's
    void drop_rain_meteor(WeatherEffect *effect);   // a meteor of a rain's
    void find_highest_tile_near(int *x, int *y, int *height, const RECT *edges);  // the highest tile
                                        // around one, and its height
    void change_own_wind();             // the wind turned a little
    void make_lightning_shot(Position *position, int entry);
    void make_meteor_shot(Position *from, Position *to, int entry);

    Level *level;
    WeatherEffectArray effects;         // the effects
    int next_number;                    // the next one's number
    int rain_count;                     // how many of each kind: rain,
    int snow_count;                     // snow,
    int storm_count;                    // storm,
    int meteor_rain_count;              // meteor rain,
    int wind_count;                     // and wind
    int has_overlaps;                   // whether rains or snows overlap (find_overlaps)
    int cells_to_be_made;               // set as they stop: the cells are to be made again
    int cell_ticks_left;                // the ticks until they're made again
    int had_snow;                       // whether a unit had snow on it last time
    int cell_check_ticks;               // the ticks until Weather::cover_units_with_snow is asked again
                                        // (60),
    int wind_ticks_left;                // the winds are put together (90)
    int own_wind_x;                     // how far from its own the wind is, -4 to 4: x,
    int own_wind_y;                     // and y
    int wind_change_ticks;              // the ticks until that changes (20)
    int last_light_time;                // the time of day the light was last looked at for,
                                        // 0 to 255; -1 at first
    int lightning_entries;              // the parameters' group 0x11
                                        // (ParameterDatabase::special_entry_id): the lightnings
    int lightning_entry_count;          // how many are in it
    int meteor_entries;                 // the group 0x12: the meteors
    int meteor_count;
};

// The templates' own classes, under those that add reading and writing to
// them: only their vtables are known
struct PointTableBase { static const Vftable vftable; };    // of PointTable
struct DelayedObjectArrayBase { static const Vftable vftable; };  // of DelayedObjectArray
struct LevelObjectArrayBase { static const Vftable vftable; };  // of LevelObjectArray

// A level's points by number (0x1c bytes; vtable PointTableBase, then the
// level's own PointTable): the shape of MFC's CMap. A point is its x and y
// from the level's edges in the low two bytes, bit 16, and a word from 17.
class PointTable {
public:
    struct Entry {
        Entry *next;                    // the next in its bucket, or on the free list
        unsigned bucket;                // its bucket
        unsigned key;                   // the number
        unsigned value;                 // the point
    };

    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read, and
    virtual int write(Stream *stream);                  // written: 1
    virtual PointTable *deleting_destructor(unsigned flags);      // the deleting destructor

    static const Vftable vftable;

    PointTable *construct(int block);
    Entry *new_entry_called();          // MFC's NewAssoc

    // MFC's GetAssocAt, inline
    Entry *find(unsigned key, unsigned &hash)
    {
        hash = (key >> 4) % bucket_count;
        if (!buckets)
            return 0;
        for (Entry *entry = buckets[hash]; entry; entry = entry->next)
            if (entry->key == key)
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
        value = entry->value;
        return 1;
    }

    // MFC's operator [], inline: the point by the number, made if there's none
    __forceinline unsigned &at(unsigned key)
    {
        unsigned hash;
        Entry *entry;
        if ((entry = find(key, hash)) == 0) {
            if (!buckets)
                make_buckets(bucket_count);
            entry = new_entry();
            entry->bucket = hash;
            entry->key = key;
            entry->next = buckets[hash];
            buckets[hash] = entry;
        }
        return entry->value;
    }

    // MFC's InitHashTable, inline
    __forceinline void make_buckets(unsigned count)
    {
        buckets = (Entry **)allocate_cleared(count * sizeof(Entry *));
        memset(buckets, 0, count * sizeof(Entry *));
        bucket_count = count;
    }

    // MFC's NewAssoc, inline
    __forceinline Entry *new_entry()
    {
        if (!free_entries) {
            BlockLink *block = add_pool_block(&blocks, block_entries, sizeof(Entry));
            Entry *entry = (Entry *)(block + 1);
            entry += block_entries - 1;
            for (int i = block_entries - 1; i >= 0; i--, entry--) {
                entry->next = free_entries;
                free_entries = entry;
            }
        }
        Entry *entry = free_entries;
        free_entries = entry->next;
        count++;
        construct_elements(&entry->key, 1);
        construct_elements(&entry->value, 1);
        return entry;
    }

    // MFC's GetNextAssoc, inline: -1 stands for the first entry
    __forceinline Entry *next(Entry *position, unsigned &key, unsigned &value)
    {
        Entry *entry = position;
        if (entry == (Entry *)-1)
            for (unsigned i = 0; i < bucket_count; i++)
                if ((entry = buckets[i]) != 0)
                    break;
        Entry *after;
        if ((after = entry->next) == 0)
            for (unsigned i = entry->bucket + 1; i < bucket_count; i++)
                if ((after = buckets[i]) != 0)
                    break;
        key = entry->key;
        value = entry->value;
        return after;
    }

    Entry **buckets;                    // the buckets, 0 until the first is added
    unsigned bucket_count;              // how many
    int count;                          // how many entries
    Entry *free_entries;                // the free ones
    BlockLink *blocks;                  // the blocks they come from
    int block_entries;                  // how many a block has
};

// Something a level makes after a while (0x1c bytes): make_delayed_object makes it
struct DelayedObject {
    DelayedObject() : entry_id(-1) {}
    DelayedObject(int id, int b, int c, int d, int e, int f, int ticks)
        : entry_id(id), tile_x(b), tile_y(c), layer(d), script_number(e), message_kind(f),
          ticks_left(ticks) {}

    int entry_id;                       // the entry's id, -1 at first
    int tile_x;                         // where: make_delayed_object hands these three to its slot
                                        // 13
    int tile_y;
    int layer;
    int script_number;                  // these it's given then: its script's number,
    int message_kind;                   // and its message's kind
    int ticks_left;                     // the ticks left
};

class DelayedObjectArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read, and
    virtual int write(Stream *stream);                  // written: 1
    virtual DelayedObjectArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef DelayedObject Element;
    void set_size(int size, int grow, int release);         // MFC's SetSize

    void remove_at(int index)
    {
        int move = count - (index + 1);
        destruct_elements(&elements[index], 1);
        if (move)
            memcpy(&elements[index], &elements[index + 1], move * sizeof *elements);
        count--;
    }

    // MFC's Add, inline
    void add(const DelayedObject &element)
    {
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index] = element;
    }

    DelayedObject *elements;
    int count;
    int room;
    int grow_by;
};

// One of the steps of a parameters' entry of kind 0x10004, from its
// value 18
struct TimedStep {
    int entry_id;                       // the entry of what's made, -1 after the last
    int tick;                           // when, in ticks
    int direction;                      // where: the direction from the middle, 0 to 255,
    int distance;                       // and how far, in quarters of a tile
    int field_10;
};

struct TimedStepsValues {
    BYTE unknown_00[0x48];
    TimedStep steps[8];
};

// What the level's waiting_objects holds (0x2c bytes):
// steps at a place, each with its own time, from one of the parameters'
// entries (TimedSteps::begin sets it going)
class TimedSteps : public CountedObject {
public:
    static const Vftable vftable;

    TimedSteps *construct_called();     // the constructor
    TimedSteps *construct();            // the same, inline in TimedSteps::make_step_effect
    TimedSteps *own_deleting_destructor(unsigned flags);  // slot 3, the deleting destructor
    // Set going in a level, the current one if it's 0: added to those it asks
    void begin(int entry, Level *level, const Position *position,
               const Angles *facing, WORD bits);
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    int tick(Level *level);                     // a tick: 0 when it's done
    // What a step makes, made
    void make_step_effect(Level *level, int entry, int direction, int distance);
    // Where: from the middle, unless that's outside the level
    void step_position(Level *level, BYTE direction, int distance,
                       Position *position);

    unsigned entry_id;                  // the entry's id
    TimedStepsValues *entry_values;     // the entry's values
    WORD player_bits;                   // the bits of the player whose it is
    Position place;                     // where
    Angles facing;                      // its facing
    int ticks;                          // the ticks so far
    int next_step_tick;                 // when the next step is
    int step;                           // which step
};

// Objects held (0x14 bytes): the level's waiting_objects, each asked every tick
// by TimedSteps::tick whether it's still needed
class LevelObjectArray {
public:
    virtual unsigned class_bits();
    virtual int FUN_004d2650(Stream *stream);
    virtual int write(Stream *stream);
    virtual LevelObjectArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    CountedObject **elements;
    int count;
    int room;
    int grow_by;
};

// A cell of the grid (g_cells): its objects, 0 for none
struct CellSlot {
    int read(Stream *stream);                   // read: 1

    CellArray *array;
};

// Numbers of two bytes (0x14 bytes; vtable ShortArray)
class ShortArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);                   // read, and
    virtual int write(Stream *stream);                  // written: 1
    virtual ShortArray *deleting_destructor(unsigned flags);      // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    WORD *elements;
    int count;
    int room;
    int grow_by;
};

// Pointers to pixels (0x14 bytes; vtable PixelPointerArray): the map view's surfaces',
// g_map_surface_points
class PixelPointerArray {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual PixelPointerArray *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    typedef DWORD *Element;
    DWORD **elements;                   // each surface's pixels, in the map view's
    int count;
    int room;
    int grow_by;
};

// Those by a number of two bytes (0x1c bytes; vtable TileTable), the shape of
// MFC's CMap: the terrain's tiles by the kinds of their corners, as its file
// has them (LoadTerrainDat), at g_tile_table
class TileTable {
public:
    struct Entry {
        Entry *next;                    // the next in its bucket, or on the free list
        unsigned bucket;                // its bucket
        WORD key;                       // the number
        ShortArray *numbers;            // the numbers
    };

    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual TileTable *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // MFC's Lookup, inline: whether there are numbers by the key
    __forceinline int lookup(WORD key, ShortArray *&value)
    {
        Entry *entry = 0;
        if (buckets)
            for (entry = buckets[(key >> 4) % bucket_count]; entry; entry = entry->next)
                if (entry->key == key)
                    break;
        if (!entry)
            return 0;
        value = entry->numbers;
        return 1;
    }

    Entry *new_entry();                 // MFC's NewAssoc

    Entry **buckets;                    // the buckets, 0 until the first is added
    unsigned bucket_count;              // how many
    int count;                          // how many entries
    Entry *free_entries;                // the free ones
    BlockLink *blocks;                  // the blocks they come from
    int block_size;                     // how many a block has
};

// By tile: the ground's height, and the water's with the bits above it
extern "C" WORD g_ground_height[256][256];
extern "C" WORD g_water_height[256][256];

// An object put in a grid cell's array and taken out of it: the cell given,
// or by its position
extern "C" int __stdcall put_in_grid(MapObject *object, int x, int y);
extern "C" int __stdcall take_from_grid(MapObject *object, int x, int y);

#endif
