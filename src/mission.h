// What the scripts' mission natives get (GetPlayer, SetTimer, EndMission,
// the goals and the points): Class_0073ac24, one per level. Only what our
// code reads is a field; the bytes between are unknown_, by offset.
#ifndef E2150_MISSION_H
#define E2150_MISSION_H

#include "player.h"
#include "string.h"

// The goals' array (0x14 bytes, embedded): elements of 12 bytes, which
// FUN_005b5870 resizes. Each starts with a counted string (0x75a028's
// empty one at first); the natives read the two words after it.
class Class_0073ac34 {
public:
    virtual void FUN_00404110();
    virtual int FUN_005b55f0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_005b5750(Class_0073d078 *stream);   // written to one
    virtual Class_0073ac34 *FUN_005b5ae0(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    // The size; grow, unless -1, the step it grows by; with size 0 and
    // release set, frees the elements (133 callers)
    void FUN_005b5870(int size, int grow, int release);

    struct Element {
        LSType_00715ff0 field_0;        // its text: RegisterGoal's
        int field_4;                    // a goal's state: SetGoalState's, 0 to 2
        int field_8;                    // EnableGoal's
    } *field_4;                         // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step: 0 for an eighth of the size, 4 to 1024
};

// The base of the goals' array, by its vtable, which the destructors store
class Class_0073ac44 { public: static const Vftable vftable; };

// An array of strings of bytes (0x14 bytes, embedded; vtable 0x734fac),
// which FUN_004095a0 resizes: the save dialog's files
class Class_00734fac {
public:
    virtual void FUN_00404110();
    virtual int FUN_005246a0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_0046a820(int a);
    virtual Class_00734fac *FUN_00520900(unsigned flags);  // the deleting destructor

    // The size; grow, unless -1, the step it grows by; release as the
    // goals' array's
    void FUN_004095a0(int size, int grow, int release);
    Type_006fe590 *FUN_004961d0(int index);     // an element
    __forceinline Type_006fe590 &at(int index) { return field_4[index]; }   // and inline

    static const Vftable vftable;

    Type_006fe590 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step
};

// The bases of the arrays of UTF-16 strings, as their destructors leave them
class LSClass_0074fc38 {
public:
    static const Vftable vftable;

    void LS_005265f0();                 // the destructor

    const Vftable *field_0;             // the vtable
    LSType_00715ff0 *field_4;           // the elements
    int field_8;                        // how many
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
class LSClass_00751158 {
public:
    virtual void FUN_00404110();
    virtual int LS_00525ff0(Class_0073d078 *stream);    // read from a stream
    virtual int LS_00526130(Class_0073d078 *stream);    // written to one
    virtual LSClass_00751158 *LS_00526e90(unsigned flags);  // the deleting destructor

    // The size; grow, unless -1, the step it grows by; release as the
    // goals' array's
    void FUN_004095a0(int size, int grow, int release);
    LSType_00715ff0 *FUN_004961d0(int index);   // an element
    __forceinline LSType_00715ff0 &at(int index) { return field_4[index]; } // and inline
    // The text's parts between the separators put in at index; how many
    // (Class_0073d17c's FUN_00700030)
    int LS_00718370(int index, const WCHAR *text, WCHAR separator);

    static const Vftable vftable;

    LSClass_00751158 *LS_00718670();    // the constructors: empty, and of a text's parts
    LSClass_00751158 *LS_00718690(LSType_00715ff0 text, WCHAR separator);
    __forceinline void destruct()       // the destructor, inline
    {
        set_vftable(this, &LSClass_0074fc38::vftable);
        if (field_4) {
            FUN_006ffd10(field_4, field_8);
            FUN_0071e2bc(field_4);
            field_4 = 0;
        }
        set_vftable(this, &Class_0072b394::vftable);
    }

    // MFC's Add, of a string made of the text
    __forceinline void add(const WCHAR *text)
    {
        int index = field_8;
        FUN_004095a0(index + 1, -1, 1);
        field_4[index].assign(text);
    }

    // MFC's InsertAt, of a string made of the text for each
    __forceinline void insert_at(int index, const WCHAR *text, int count)
    {
        if (index >= field_8) {
            FUN_004095a0(index + count, -1, 1);
        } else {
            int size = field_8;
            FUN_004095a0(size + count, -1, 1);
            FUN_006ffd10(&field_4[size], count);
            FUN_0071eb10(&field_4[index + count], &field_4[index], (size - index) * sizeof *field_4);
            FUN_006ffcf0(&field_4[index], count);
        }
        for (; count; count--)
            field_4[index++].assign(text);
    }

    LSType_00715ff0 *field_4;           // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step
};

// A mission (0xb4 bytes; constructors 0x590150 and 0x590300)
class Class_0073ac24 {
public:
    virtual int FUN_0045c9d0();
    virtual int FUN_005904d0(Class_0073d078 *stream);   // read from a stream
    virtual int FUN_005905b0(Class_0073d078 *stream);   // written to one
    virtual Class_0073ac24 *FUN_005901d0(unsigned flags);  // the deleting destructor

    Class_0073ac24 *FUN_00590300(Class_0073a940 *level, Type_006ce670 *script); // the constructor

    // Its script's tick (the level's tick, 0x561460, calls it): the state's
    // function, then the timers' events (docs/SCRIPTS.md, "Entering a script")
    int FUN_005906a0(int a);
    void FUN_00590430(Class_00730a1c *player);  // a player made
    void FUN_00590480(Class_00730a1c *player);  // and destroyed
    int FUN_0046c620();                 // a reference given up: how many are left,
    __forceinline void give_up()        // and inline (Class_0073d150's, src/counted.h)
    {
        if (--field_4 == 0 && this)
            FUN_005901d0(1);
    }
    static const Vftable vftable;

    Class_0073ac24 *FUN_00590150();     // the constructors: empty, and of a level and
    Class_0073ac24 *FUN_00590300(Class_0073a940 *level, Type_006ce670 *script); // a script
    int FUN_005903d0();                 // the players' parts found again
    int FUN_005903b0();                 // and forgotten
    // Its script's events: 13 (0x571440, as the mission ends), 11 and 12
    // with an object (the player's AI), 10 with a number and a player's part
    void FUN_005b5550();
    void FUN_005b5560(Class_00730aec *a);
    void FUN_005b5580(Class_00730aec *a);
    int FUN_005b54f0(int a, int player);

    LSType_00715ff0 *FUN_00624580(int index);     // a briefing (src/briefing.cpp)
    LSType_00715ff0 *FUN_00624ab0(int index);     // and a goal's text

    int field_4;                        // the references
    Class_00733b90 *field_8[16];        // the players' parts in its level, by number
                                        // (0x5903d0, 0x590430)
    Type_006ce670 *field_48;            // its script, running: ticked by 0x5906a0,
                                        // destroyed with the mission (0x5901d0)
    Class_0073a940 *field_4c;           // its level
    Class_0073ac34 field_50;            // the goals
    LSClass_00751158 field_64;           // the briefings: AddBriefing's
    int field_78;                       // EndMission's, EnableEndMissionButton_872's; 1 at first
    unsigned field_7c;                  // bit 0: EnableEndMissionButton's
    Class_0073ab50 field_80;
    int field_94[8];                    // the timers: SetTimer's, 0x7fffffff for none
};

// The goals up to this one, the new ones' words cleared: each goal native
// has this inline
inline void grow_goals(Class_0073ac24 *mission, int goal)
{
    int count = mission->field_50.field_8, size = goal + 1;
    mission->field_50.FUN_005b5870(count < size ? size : count, -1, 1);
    for (int i = count; i < mission->field_50.field_8; i++) {
        mission->field_50.field_4[i].field_4 = 0;
        mission->field_50.field_4[i].field_8 = 0;
    }
}

// An entry of the table at 0x9d0918 (0x3c bytes; 0x5718c0 sets one, the
// table grown to it by 0x5715d0). Flag 1 natives set and test its bits.
struct Type_005718c0 {
    const char *FUN_00570e80();         // the title of its script, or 0

    Type_006fe590 field_0;
    Type_006fe590 field_4;
    LSType_00715ff0 field_8;            // a text by its key (0x757544's function)
    unsigned field_c;                   // bits 0 to 3 (0x572a90's), 4 and 5
    unsigned field_10;                  // the bits the natives match against a mask
    int field_14;
    int field_18;
    int field_1c;
    int field_20[7];                    // times from its level to another, and from the
                                        // fourth 0x571ec0's (0x472e90 indexes them as one)
};

// The campaign's script, running, with no owner (0x570c60 loads it from
// the campaigns' directory and keeps it here; 0x571440 ticks it)
extern "C" Type_006ce670 *DAT_009d0944;
// A number 0x572280 sets from its b when its a is 0, which the campaign's
// events 1 and 2 get first
extern "C" int DAT_009d0900;
// The campaign's timers: its events 3 to 10 every so many world ticks
// (0x571f00 sets one; 0x7fffffff for none)
extern "C" int DAT_009d08e0[8];
// The world ticks so far (0x469930 sets its low 14 bits)
extern "C" unsigned DAT_00767a50;
// The first of the simulation's random generators (Random's)
extern "C" int DAT_00757134;

// The table (an array object, vtable 0x73aa3c, made at 0x570a20): its
// elements and how many
extern "C" Type_005718c0 *DAT_009d091c;
extern "C" int DAT_009d0920;
// The entry of each level but the base's, by the level's index less one
extern "C" int DAT_009d0930[4];

// An element with its constructor (0x573410) and destructor (0x573450)
struct TableEntry : public Type_005718c0 {
    __forceinline TableEntry()
    {
        start(field_0);
        start(field_4);
        start(field_8);
    }
    __forceinline ~TableEntry()
    {
        end(field_8);
        end(field_4);
        end(field_0);
    }

    TableEntry *FUN_00573410();
    void FUN_00573450();
    TableEntry *FUN_005734b0(unsigned flags);   // the deleting destructor
    TableEntry *FUN_00573530(const TableEntry *other);  // operator =

    static __forceinline void start(LSType_00715ff0 &string)
    {
        string.field_0 = 0;
        string.init();
    }
    static __forceinline void end(LSType_00715ff0 &string)
    {
        string.release();
        string.field_0 = 0;
    }
    static __forceinline void start(Type_006fe590 &string)
    {
        string.field_0 = 0;
        string.init();
    }
    static __forceinline void end(Type_006fe590 &string)
    {
        string.release();
        string.field_0 = 0;
    }
};

static inline void destruct_elements(TableEntry *elements, int count)
{
    for (; count; count--, elements++)
        elements->~TableEntry();
}

// The table's class's base (0x14 bytes; vtable 0x73aa4c; the shape of MFC's
// CArray)
class Class_0073aa4c {
public:
    virtual unsigned FUN_00404110();
    virtual int FUN_00404120(Class_0073d078 *stream);
    virtual int FUN_00404120_s2(Class_0073d078 *stream);
    virtual Class_0073aa4c *FUN_00573360(unsigned flags);  // the deleting destructor

    static const Vftable vftable;

    void FUN_00573000(int size, int grow, int release);     // MFC's SetSize

    typedef TableEntry Element;
    Element *field_4;                   // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step it grows by
};

// The table's class: read and written with a game
class Class_0073aa3c : public Class_0073aa4c {
public:
    int FUN_00572b90(Class_0073d078 *stream);   // slot 1: read
    int FUN_00572da0(Class_0073d078 *stream);   // slot 2: written
    Class_0073aa3c *FUN_00570b10(unsigned flags);   // slot 3: the deleting destructor

    static const Vftable vftable;
};

// The table itself; its elements above are its fields
extern "C" Class_0073aa4c DAT_009d0918;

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
    if (index < DAT_009d0920) {
        if (set)
            DAT_009d091c[index].field_c |= bits;
        else
            DAT_009d091c[index].field_c &= ~bits;
    }
}

#endif
