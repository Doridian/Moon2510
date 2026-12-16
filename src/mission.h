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
    virtual int FUN_005b55f0(int a);
    virtual int FUN_005b5750(int a);
    virtual Class_0073ac34 *FUN_005b5ae0(unsigned flags);  // the deleting destructor

    // The size; grow, unless -1, the step it grows by; with size 0 and
    // release set, frees the elements (133 callers)
    void FUN_005b5870(int size, int grow, int release);

    struct {
        Type_006fe590 field_0;          // its text: RegisterGoal's
        int field_4;                    // a goal's state: SetGoalState's, 0 to 2
        int field_8;                    // EnableGoal's
    } *field_4;                         // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step: 0 for an eighth of the size, 4 to 1024
};

// The briefings' array (0x14 bytes, embedded; vtable 0x734fac): game
// strings, which FUN_004095a0 resizes
class Class_00734fac {
public:
    virtual void FUN_00404110();
    virtual int FUN_005246a0(int a);
    virtual int FUN_0046a820(int a);
    virtual Class_00734fac *FUN_00520900(unsigned flags);  // the deleting destructor

    // The size; grow, unless -1, the step it grows by; release as the
    // goals' array's
    void FUN_004095a0(int size, int grow, int release);

    Type_006fe590 *field_4;             // the elements
    int field_8;                        // how many
    int field_c;                        // room for how many
    int field_10;                       // the step
};

// A mission (0xb4 bytes; constructors 0x590150 and 0x590300)
class Class_0073ac24 {
public:
    virtual int FUN_0045c9d0();
    virtual int FUN_005904d0(int a);
    virtual int FUN_005905b0(int a);
    virtual Class_0073ac24 *FUN_005901d0(unsigned flags);  // the deleting destructor

    BYTE unknown_04[4];
    Class_00733b90 *field_8[16];        // the players' parts in its level, by number
                                        // (0x5903d0, 0x590430)
    BYTE unknown_48[4];
    Class_0073a940 *field_4c;           // its level
    Class_0073ac34 field_50;            // the goals
    Class_00734fac field_64;            // the briefings: AddBriefing's
    int field_78;                       // EndMission's, EnableEndMissionButton_872's; 1 at first
    unsigned field_7c;                  // bit 0: EnableEndMissionButton's
    BYTE unknown_80[0x94 - 0x80];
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

#endif
