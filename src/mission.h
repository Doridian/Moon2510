// What the scripts' mission natives get (GetPlayer, SetTimer, EndMission,
// the goals and the points): Mission, one per level. Only what our
// code reads is a field; the bytes between are unknown_, by offset.
#ifndef E2150_MISSION_H
#define E2150_MISSION_H

#include "player.h"
#include "string.h"

// The goals' array (0x14 bytes, embedded): elements of 12 bytes, which
// FUN_005b5870 resizes. Each starts with a counted string (g_shared_empty_text's
// empty one at first); the natives read the two words after it.
class GoalArray {
public:
    virtual void class_bits();
    virtual int FUN_005b55f0(Stream *stream);           // read from a stream
    virtual int FUN_005b5750(Stream *stream);           // written to one
    virtual GoalArray *deleting_destructor(unsigned flags);       // the deleting destructor

    static const Vftable vftable;

    // The size; grow, unless -1, the step it grows by; with size 0 and
    // release set, frees the elements (133 callers)
    void FUN_005b5870(int size, int grow, int release);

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
class Class_0073ac44 { public: static const Vftable vftable; };

// An array of strings of bytes (0x14 bytes, embedded; vtable FileNameArray),
// which FUN_004095a0 resizes: the save dialog's files
class FileNameArray {
public:
    virtual void class_bits();
    virtual int FUN_005246a0(Stream *stream);           // read from a stream
    virtual int FUN_0046a820(Stream *stream);
    virtual FileNameArray *deleting_destructor(unsigned flags);   // the deleting destructor

    // The size; grow, unless -1, the step it grows by; release as the
    // goals' array's
    void FUN_004095a0(int size, int grow, int release);
    ByteText *FUN_004961d0(int index);          // an element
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
// FUN_004095a0 resizes
class WideTextArray {
public:
    virtual void class_bits();
    virtual int LS_00525ff0(Stream *stream);            // read from a stream
    virtual int LS_00526130(Stream *stream);            // written to one
    virtual WideTextArray *deleting_destructor(unsigned flags);  // the deleting destructor

    // The size; grow, unless -1, the step it grows by; release as the
    // goals' array's
    void set_size(int size, int grow, int release);
    WideText *FUN_004961d0(int index);          // an element
    __forceinline WideText &at(int index) { return elements[index]; } // and inline
    // The text's parts between the separators put in at index; how many
    // (ByteTextArray's insert_parts)
    int LS_00718370(int index, const WCHAR *text, WCHAR separator);

    static const Vftable vftable;

    WideTextArray *construct_empty();   // the constructors: empty, and of a text's parts
    WideTextArray *LS_00718690(WideText text, WCHAR separator);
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
    virtual int FUN_0045c9d0();
    virtual int FUN_005904d0(Stream *stream);           // read from a stream
    virtual int FUN_005905b0(Stream *stream);           // written to one
    virtual Mission *deleting_destructor(unsigned flags);  // the deleting destructor

    Mission *construct(Level *level, RunningScript *script); // the constructor

    // Its script's tick (the level's tick, Level::FUN_00561460, calls it): the state's
    // function, then the timers' events (docs/SCRIPTS.md, "Entering a script")
    int FUN_005906a0(int a);
    void FUN_00590430(Player *player);          // a player made
    void FUN_00590480(Player *player);          // and destroyed
    int FUN_0046c620();                 // a reference given up: how many are left,
    __forceinline void give_up()        // and inline (CountedObject's, src/counted.h)
    {
        if (--field_4 == 0 && this)
            deleting_destructor(1);
    }
    static const Vftable vftable;

    Mission *FUN_00590150();            // the constructors: empty, and of a level and
    int FUN_005903d0();                 // the players' parts found again
    int FUN_005903b0();                 // and forgotten
    // Its script's events: 13 (FUN_00571440, as the mission ends), 11 and 12
    // with an object (the player's AI), 10 with a number and a player's part
    void FUN_005b5550();
    void FUN_005b5560(MapObject *vehicle);
    void FUN_005b5580(MapObject *building);
    int FUN_005b54f0(int number, int player);

    WideText *briefing_text(int index);           // a briefing (src/briefing.cpp)
    WideText *FUN_00624ab0(int index);            // and a goal's text

    int field_4;                        // the references
    PlayerPart *parts_by_number[16];    // the players' parts in its level, by number
                                        // (Mission::FUN_005903d0, Mission::FUN_00590430)
    RunningScript *script;              // its script, running: ticked by Mission::FUN_005906a0,
                                        // destroyed with the mission (deleting_destructor)
    Level *level;                       // its level
    GoalArray goals;                    // the goals
    WideTextArray briefings;             // the briefings: AddBriefing's
    int field_78;                       // EndMission's, EnableEndMissionButton_872's; 1 at first
    unsigned mission_flags;             // MissionFlag, src/missionflags.h
    CountedObjectArray field_80;
    int timers[8];                      // the timers: SetTimer's, 0x7fffffff for none
};

// The goals up to this one, the new ones' words cleared: each goal native
// has this inline
inline void grow_goals(Mission *mission, int goal)
{
    int count = mission->goals.count, size = goal + 1;
    mission->goals.FUN_005b5870(count < size ? size : count, -1, 1);
    for (int i = count; i < mission->goals.count; i++) {
        mission->goals.elements[i].state = 0;
        mission->goals.elements[i].is_enabled = 0;
    }
}

// An entry of the table at g_mission_table (0x3c bytes; native_assign sets one, the
// table grown to it by FUN_005715d0). Flag 1 natives set and test its bits.
struct MissionTableEntry {
    const char *FUN_00570e80();         // the title of its script, or 0

    ByteText file_name;
    ByteText field_4;
    WideText text;                      // a text by its key (g_look_up_function's function)
    unsigned state_bits;                // MissionState, src/missionflags.h
    unsigned field_10;                  // the bits the natives match against a mask
    int field_14;
    int field_18;
    int field_1c;
    int travel_times[7];                // from its level to the levels 1 to 3 (time_between,
                                        // src/player.cpp), and from the fourth the missions
                                        // after it, -1 for none
};

// The campaign's script, running, with no owner (FUN_00570c60 loads it from
// the campaigns' directory and keeps it here; FUN_00571440 ticks it)
extern "C" RunningScript *g_campaign_script;
// The mission whose level is the first (FUN_00572280 sets it), which the campaign's
// events 1 and 2 get first
extern "C" int DAT_009d0900;
// The campaign's timers: its events 3 to 10 every so many world ticks
// (FUN_00571f00 sets one; 0x7fffffff for none)
extern "C" int g_campaign_timers[8];
// The world ticks so far (FUN_00469930 sets its low 14 bits)
extern "C" unsigned g_world_tick;
// The first of the simulation's random generators (Random's)
extern "C" int g_random_state;

// The table (an array object, vtable Class_0073aa3c, made at FUN_00570a20): its
// elements and how many
extern "C" MissionTableEntry *g_mission_entries;
extern "C" int g_mission_count;
// The entry of each level but the base's, by the level's index less one
extern "C" int g_mission_of_level[4];

// An element with its constructor (TableEntry::FUN_00573410) and destructor
// (TableEntry::FUN_00573450)
struct TableEntry : public MissionTableEntry {
    __forceinline TableEntry()
    {
        start(file_name);
        start(field_4);
        start(text);
    }
    __forceinline ~TableEntry()
    {
        end(text);
        end(field_4);
        end(file_name);
    }

    TableEntry *FUN_00573410();
    void FUN_00573450();
    TableEntry *deleting_destructor(unsigned flags);  // the deleting destructor
    TableEntry *FUN_00573530(const TableEntry *other);  // operator =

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
class Class_0073aa3c : public MissionTableBase {
public:
    int FUN_00572b90(Stream *stream);           // slot 1: read
    int FUN_00572da0(Stream *stream);           // slot 2: written
    Class_0073aa3c *own_deleting_destructor(unsigned flags);  // slot 3: the deleting destructor

    static const Vftable vftable;
};

// The table itself; its elements above are its fields
extern "C" MissionTableBase g_mission_table;

// The mission's state cleared as the program starts and as a game does: an
// object without fields, WinMain's object calls these on temporaries
struct Type_00570bc0 {
    Type_00570bc0 *FUN_00570bc0();
    void FUN_00570c50();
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
