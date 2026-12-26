// The bits of a mission (Mission::mission_flags) and of an entry of the table
// of the campaign's missions (MissionTableEntry::state_bits), src/mission.h.
// Not in src/mission.h, which nearly every file has: one more enum there, and
// VC6 gives some functions other code.
#ifndef E2150_MISSIONFLAGS_H
#define E2150_MISSIONFLAGS_H

// Mission::mission_flags
enum MissionFlag {
    MISSION_END_BUTTON = 1,             // the button that ends it is there:
                                        // EnableEndMissionButton's
    MISSION_GOALS_BUTTON = 2,           // and that of its goals
    MISSION_QUIET_UNITS = 4,            // the messages of its units aren't said
    MISSION_QUIET_BUILDINGS = 8         // nor those of its buildings (PlayerPart::say)
};

// MissionTableEntry::state_bits. One with an outcome isn't chosen again; the
// window of the missions offers those with both of the others.
enum MissionState {
    MISSION_OUTCOME = 0xf,              // how it ended: 0 not yet, 1 won, 2 lost
    MISSION_IS_OPEN = 0x10,             // its stage of the campaign has come,
    MISSION_IS_OFFERED = 0x20           // and the campaign's script offers it
};

#endif
