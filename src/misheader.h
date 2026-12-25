// A .mis file's header (docs/FORMATS.md, ".mis"): a level has one (+0x44,
// src/player.h), and so has what lists the maps to play on.
#ifndef E2150_MISHEADER_H
#define E2150_MISHEADER_H

#include <windows.h>
#include "string.h"

class Stream;

// 0xa4 bytes; constructor 0x568a30
class MissionHeader {
public:
    // A player's starting point
    struct Start {
        BYTE x;                         // x, from the left edge: GetStartingPointX's
        BYTE y;                         // y, from the top edge: GetStartingPointY's
        BYTE unknown_02[2];
        DWORD start_flags;              // bit 0: the point is set and there's a player;
                                        // bits 2-3: its race (0x468060)
    };

    MissionHeader *construct_called();  // the constructor
    MissionHeader *copy_construct(const MissionHeader *other);  // the copy constructor
    __forceinline void construct();     // the same, inline in what holds one
    // The assignment
    __forceinline void copy(const MissionHeader *other)
    {
        mission_name.ref(&other->mission_name);
        land_id = other->land_id;
        liquid = other->liquid;
        resources_left = other->resources_left;
        land_width = other->land_width;
        land_height = other->land_height;
        header_flags = other->header_flags;
        for (int i = 0; i < 16; i++)
            starting_points[i] = other->starting_points[i];
    }
    void set_start(int number, int x, int y);       // a starting point set, or none for -1
    int count_starts();                 // how many are set
    int ReadMisHeader(Stream *stream, unsigned version);
    int WriteMisHeader(Stream *stream, unsigned version);

    ByteText mission_name;              // the .mis's name
    GUID land_id;                       // the .lnd's id in the index (0x55bf50 checks it)
    BYTE liquid;                        // 0 or 1 water, 2 lava: what 0x612f30 and 0x615a90
                                        // draw the water grid as
    BYTE unknown_15[3];
    int resources_left;                 // the resources left: ResourcesLeftInMoney scales it.
                                        // The resources grid's sum at first (0x55eb20), less
                                        // what's mined (HarvesterVehicle::own_carry_out_action)
    WORD land_width;                    // the .lnd's width and height (0x55bf50 checks them)
    WORD land_height;
    DWORD header_flags;                 // bit 0: those and the id are known (0x55bf50 sets it)
    Start starting_points[16];          // the players' starting points, by number
};

extern "C" const char g_empty_text[];   // no text
extern "C" const GUID g_no_guid;        // no id

__forceinline void MissionHeader::construct()
{
    mission_name.buffer = 0;
    mission_name.init();
    header_flags = 0;
    land_id = g_no_guid;
    mission_name.assign(g_empty_text);
    for (int i = 0; i < 16; i++)
        starting_points[i].start_flags = 0;
}

// With what its .lnd and its tile set say (0xc0 bytes; constructor 0x568f70)
class FullMissionHeader {
public:
    FullMissionHeader *construct();     // the constructor

    MissionHeader header;
    ByteText land_name;                 // the .lnd's name
    GUID tile_set_id;                   // its tile set's id in the index (read_map_header fills these),
    ByteText tile_set_file;             // its file,
    BYTE tile_set_first_byte;           // and the first byte of it
};

#endif
