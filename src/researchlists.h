// What the numbers of a player's research and production stand for: its lists of
// entries and of records, a record's kinds, and how far a queued item is
// (src/research.h, src/production.h).
#pragma once

// PlayerResearch::best_entries: the best entry it has of each group, by what the group is
// for (PlayerResearch::open_group_entries sorts them)
enum BestEntries {
    BEST_VEHICLES,
    BEST_SHIPS,
    BEST_FLIERS,
    BEST_WEAPONS,
    BEST_EQUIPMENT,
    BEST_AMMUNITION,
    BEST_SHIELDS,
};

// PlayerResearch::records, by where they're made (the kind_flags of each)
enum RecordLists {
    RECORDS_ARMED,      // vehicles and fliers with a weapon, or that lay mines
    RECORDS_UNARMED,    // the other vehicles and fliers
    RECORDS_SHIPS,
    RECORDS_GONE,       // taken out of the others, for what's still being made by them
};

// ProductionRecord::kind_flags (PlayerResearch::list_flags_of_record)
enum RecordKindFlags {
    RECORD_VEHICLE = 1,
    RECORD_SHIP = 2,
    RECORD_FLIER = 4,
    RECORD_ARMED = 0x10,
    RECORD_UNARMED = 0x20,
};

// ResearchQueueEntry::queue_state
enum ResearchQueueState {
    RESEARCH_WAITS,
    RESEARCH_IS_HELD,   // by the player, until let go on
    RESEARCH_GOES_ON,
};
