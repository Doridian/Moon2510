// What the scripts' mission natives get (GetPlayer, SetTimer, EndMission,
// the goals and the points): Mission, one per level. Only what our
// code reads is a field; the bytes between are unknown_, by offset.
#ifndef E2150_MISSION_H
#define E2150_MISSION_H

#include "player.h"
#include "string.h"

// The goals' array (0x14 bytes, embedded): elements of 12 bytes, which
// set_size resizes. Each starts with a counted string (g_shared_empty_text's
// empty one at first); the natives read the two words after it.
class GoalArray {
public:
    virtual void class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual GoalArray *deleting_destructor(unsigned flags);       // the deleting destructor

    static const Vftable vftable;

    // The size; grow, unless -1, the step it grows by; with size 0 and
    // release set, frees the elements (133 callers)
    void set_size(int size, int grow, int release);

    struct Element {
        WideText goal_text;             // its text: RegisterGoal's
        int state;                      // a goal's state: SetGoalState's, 0 to 2
        int is_enabled;                 // EnableGoal's
    } *elements;                        // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step: 0 for an eighth of the size, 4 to 1024
};

// The base of the goals' array, by its vtable, which the destructors store
class GoalArrayBase { public: static const Vftable vftable; };

// An array of strings of bytes (0x14 bytes, embedded; vtable FileNameArray),
// which set_size resizes: the save dialog's files
class FileNameArray {
public:
    virtual void class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);
    virtual FileNameArray *deleting_destructor(unsigned flags);   // the deleting destructor

    // The size; grow, unless -1, the step it grows by; release as the
    // goals' array's
    void set_size(int size, int grow, int release);
    ByteText *at_called(int index);             // an element
    __forceinline ByteText &at(int index) { return elements[index]; }       // and inline

    static const Vftable vftable;

    ByteText *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};

// The bases of the arrays of UTF-16 strings, as their destructors leave them
class WideTextArrayBase {
public:
    static const Vftable vftable;

    void destruct();                    // the destructor

    const Vftable *field_0;             // the vtable
    WideText *elements;                 // the elements
    int count;                          // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The arrays of UTF-16 strings that are made of a text's parts: their vtable
class LSClass_0075ac44 {
public:
    static const Vftable vftable;
};

// The briefings' array (0x14 bytes, embedded): UTF-16 strings, which
// set_size resizes
class WideTextArray {
public:
    virtual void class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int LS_00526130(Stream *stream);            // written to one
    virtual WideTextArray *deleting_destructor(unsigned flags);  // the deleting destructor

    // The size; grow, unless -1, the step it grows by; release as the
    // goals' array's
    void set_size(int size, int grow, int release);
    WideText *at_called(int index);             // an element
    __forceinline WideText &at(int index) { return elements[index]; } // and inline
    // The text's parts between the separators put in at index; how many
    // (ByteTextArray's insert_parts)
    int insert_split(int index, const WCHAR *text, WCHAR separator);

    static const Vftable vftable;

    WideTextArray *construct_empty();   // the constructors: empty, and of a text's parts
    WideTextArray *construct_split(WideText text, WCHAR separator);
    __forceinline void destruct()       // the destructor, inline
    {
        set_vftable(this, &WideTextArrayBase::vftable);
        if (elements) {
            destruct_strings(elements, count);
            deallocate(elements);
            elements = 0;
        }
        set_vftable(this, &ArrayRoot::vftable);
    }

    // MFC's Add, of a string made of the text
    __forceinline void add(const WCHAR *text)
    {
        int index = count;
        set_size(index + 1, -1, 1);
        elements[index].assign(text);
    }

    // MFC's InsertAt, of a string made of the text for each
    __forceinline void insert_at(int index, const WCHAR *text, int count)
    {
        if (index >= this->count) {
            set_size(index + count, -1, 1);
        } else {
            int size = this->count;
            set_size(size + count, -1, 1);
            destruct_strings(&elements[size], count);
            move_bytes(&elements[index + count], &elements[index], (size - index) * sizeof *elements);
            construct_strings(&elements[index], count);
        }
        for (; count; count--)
            elements[index++].assign(text);
    }

    WideText *elements;                 // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step
};

// A mission (0xb4 bytes; constructor Mission::construct)
class Mission {
public:
    virtual int own_class_bits();
    virtual int read(Stream *stream);                   // read from a stream
    virtual int write(Stream *stream);                  // written to one
    virtual Mission *deleting_destructor(unsigned flags);  // the deleting destructor

    Mission *construct(Level *level, RunningScript *script); // the constructor

    // Its script's tick (the level's tick, Level::tick, calls it): the state's
    // function, then the timers' events (docs/SCRIPTS.md, "Entering a script")
    int tick(int a);
    void add_player_part(Player *player);       // a player made
    void remove_player_part(Player *player);    // and destroyed
    int release_reference();            // a reference given up: how many are left,
    __forceinline void give_up()        // and inline (CountedObject's, src/counted.h)
    {
        if (--references == 0 && this)
            deleting_destructor(1);
    }
    static const Vftable vftable;

    Mission *construct_empty();         // the constructors: empty, and of a level and
    int find_parts();                   // the players' parts found again
    int forget_parts();                 // and forgotten
    // Its script's events: 13 (tick_campaign, as the mission ends), 11 and 12
    // with an object (the player's AI), 10 with a number and a player's part
    void call_end_event();
    void call_vehicle_lost_event(MapObject *vehicle);
    void call_building_lost_event(MapObject *building);
    int call_artefact_event(int number, int player);

    WideText *briefing_text(int index);           // a briefing (src/briefing.cpp)
    WideText *goal_text_of(int index);            // and a goal's text

    int references;                     // the references
    PlayerPart *parts_by_number[16];    // the players' parts in its level, by number
                                        // (Mission::find_parts, Mission::add_player_part)
    RunningScript *script;              // its script, running: ticked by Mission::tick,
                                        // destroyed with the mission (deleting_destructor)
    Level *level;                       // its level
    GoalArray goals;                    // the goals
    WideTextArray briefings;             // the briefings: AddBriefing's
    int result;                         // EndMission's, EnableEndMissionButton_872's; 1 at first
    unsigned mission_flags;             // MissionFlag, src/missionflags.h
    CountedObjectArray field_80;
    int timers[8];                      // the timers: SetTimer's, 0x7fffffff for none
};

// The goals up to this one, the new ones' words cleared: each goal native
// has this inline
inline void grow_goals(Mission *mission, int goal)
{
    int count = mission->goals.count, size = goal + 1;
    mission->goals.set_size(count < size ? size : count, -1, 1);
    for (int i = count; i < mission->goals.count; i++) {
        mission->goals.elements[i].state = 0;
        mission->goals.elements[i].is_enabled = 0;
    }
}

// An entry of the table at g_mission_table (0x3c bytes; native_assign sets one, the
// table grown to it by grow_mission_table). Flag 1 natives set and test its bits.
struct MissionTableEntry {
    const char *script_title();         // the title of its script, or 0

    ByteText script_name;
    ByteText mission_name;
    WideText text;                      // a text by its key (g_look_up_function's function)
    unsigned state_bits;                // MissionState, src/missionflags.h
    unsigned group_bits;                // the bits the natives match against a mask
    int longitude;
    int latitude;
    int field_1c;
    int travel_times[7];                // from its level to the levels 1 to 3 (time_between,
                                        // src/player.cpp), and from the fourth the missions
                                        // after it, -1 for none
};

// The campaign's script, running, with no owner (start_campaign loads it from
// the campaigns' directory and keeps it here; tick_campaign ticks it)
extern "C" RunningScript *g_campaign_script;
// The mission whose level is the first (native_load_mission_for_player sets it), which the campaign's
// events 1 and 2 get first
extern "C" int g_first_level_mission;
// The campaign's timers: its events 3 to 10 every so many world ticks
// (native_set_campaign_timer sets one; 0x7fffffff for none)
extern "C" int g_campaign_timers[8];
// The world ticks so far (set_time_of_day sets its low 14 bits)
extern "C" unsigned g_world_tick;
// The first of the simulation's random generators (Random's)
extern "C" int g_random_state;

// The table (an array object, vtable MissionTable, made at construct_mission_table): its
// elements and how many
extern "C" MissionTableEntry *g_mission_entries;
extern "C" int g_mission_count;
// The entry of each level but the base's, by the level's index less one
extern "C" int g_mission_of_level[4];

// An element with its constructor (TableEntry::construct) and destructor
// (TableEntry::destruct)
struct TableEntry : public MissionTableEntry {
    __forceinline TableEntry()
    {
        start(script_name);
        start(mission_name);
        start(text);
    }
    __forceinline ~TableEntry()
    {
        end(text);
        end(mission_name);
        end(script_name);
    }

    TableEntry *construct();
    void destruct();
    TableEntry *deleting_destructor(unsigned flags);  // the deleting destructor
    TableEntry *assign(const TableEntry *other);        // operator =

    static __forceinline void start(WideText &string)
    {
        string.buffer = 0;
        string.init();
    }
    static __forceinline void end(WideText &string)
    {
        string.release();
        string.buffer = 0;
    }
    static __forceinline void start(ByteText &string)
    {
        string.buffer = 0;
        string.init();
    }
    static __forceinline void end(ByteText &string)
    {
        string.release();
        string.buffer = 0;
    }
};

static inline void destruct_elements(TableEntry *elements, int count)
{
    for (; count; count--, elements++)
        elements->~TableEntry();
}

// The table's class's base (0x14 bytes; vtable MissionTableBase; the shape of MFC's
// CArray)
class MissionTableBase {
public:
    virtual unsigned class_bits();
    virtual int read(Stream *stream);
    virtual int write(Stream *stream);
    virtual MissionTableBase *deleting_destructor(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void set_size(int size, int grow, int release);         // MFC's SetSize

    typedef TableEntry Element;
    Element *elements;                  // the elements
    int count;                          // how many
    int room;                           // room for how many
    int grow_by;                        // the step it grows by
};

// The table's class: read and written with a game
class MissionTable : public MissionTableBase {
public:
    int own_read(Stream *stream);               // slot 1: read
    int own_write(Stream *stream);              // slot 2: written
    MissionTable *own_deleting_destructor(unsigned flags);    // slot 3: the deleting destructor

    static const Vftable vftable;
};

// The table itself; its elements above are its fields
extern "C" MissionTableBase g_mission_table;

// The mission's state cleared as the program starts and as a game does: an
// object without fields, WinMain's object calls these on temporaries
struct CampaignState {
    CampaignState *clear();
    void clear_choices();
};

// Bits of an entry set or cleared, if there's one at the index: inline in
// the flag 1 natives
inline void set_entry_bits(int index, unsigned bits, int set)
{
    if (index < g_mission_count) {
        if (set)
            g_mission_entries[index].state_bits |= bits;
        else
            g_mission_entries[index].state_bits &= ~bits;
    }
}

#endif
