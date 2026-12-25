// The replay harness's trace (docs/HOOK.md, "Probes").
#ifndef E2150_TRACE_H
#define E2150_TRACE_H

#include <windows.h>

// Appends to the trace file; nothing when tracing is off.
void trace_write(const void *data, DWORD size);
void trace_install();   // the probes' settings from the environment
bool trace_short();     // E2150_TRACE_TICKS=short: each tick's TickRecord alone
void calls_tick();      // each world tick: the call counts written now and then (hook.cpp)

// reach.cpp's: which of ours ran, whoever called them
bool reach_install();
bool reach(DWORD hook);

// hook.cpp's: a line for hook.log, and five bytes of code made a jump (0xE9)
// or a call (0xE8) to ours
void say(const char *text);
bool patch(DWORD at, void *to, BYTE opcode = 0xE9);

// The file starts with TraceHeader, then for each world tick a TickRecord,
// its PlayerRecords and its ObjectRecords. All little-endian, packed as
// declared (every field on its own size's boundary).
struct TraceHeader {
    char magic[4];      // "E2TR"
    DWORD version;
    DWORD recordSize;   // sizeof(TickRecord)
    DWORD playerSize;   // sizeof(PlayerRecord)
    DWORD objectSize;   // sizeof(ObjectRecord); both 0 in a short trace, which has neither
};

struct TickRecord {
    DWORD worldTicks;   // g_world_tick: counted by the world tick in the game proper
    DWORD otherTicks;   // g_menu_ticks: counted instead when the state is above 2
    int state;          // g_game_state
    DWORD random[3];    // g_random_state, g_second_random_state, g_land_random_state: the generators' states
    DWORD players;      // the PlayerRecords that follow
    DWORD objects;      // the ObjectRecords after them: the live objects in every
                        // level's cells (grid_cells), cell by cell, in each cell's order
    DWORD hash;         // FNV-1a over those records
    BYTE races[16];     // the game's setup: each player's race, by number (g_players);
                        // 0xFF where there's no player
    BYTE cells[4];      // and the current level's cells: x0, y0, x1, y1 (grid_bounds)
};

// A player's part in a level (PlayerPart, src/player.h), read from its
// fields: GetMoney's PlayerPart::money_with_held would drop dead buildings from the part's list.
struct PlayerRecord {
    BYTE number;        // the player's (g_players)
    BYTE level;         // the level's index (g_levels)
    WORD unused;
    int money;          // +0x48
    int collected;      // +0x134: GetMoneyCollectedByNow's
    int field_13c;      // +0x13c: AddMoney and SetMoney add to it
    int sentToBase;     // +0x16c: GetMoneySentToBase's
    // and its player's research and production (Player +0x54,
    // src/research.h), and its research queue (+0x114), the same in each
    // of the player's parts
    WORD researched;    // the research items it has (field_c's count)
    WORD records;       // its production records, in all four arrays
    WORD queued;        // the items in its research queue
    short current;      // the queue's entry being researched (+0x128), or -1
    DWORD research;     // FNV-1a over the queue and its current entry, every
                        // sorted array's words and each record's id, entry
                        // and bits (records hold pointers); then the player's
                        // diplomacy (+0x3c to +0x44, its offers +0x6c to +0x84,
                        // src/diplomacy.cpp) and this part's copy (+0x24)
};

// An object in the grid (MapObject, src/unit.h). The fields after
// `unit` are a unit's or a building's (CActive), 0 for the others.
struct ObjectRecord {
    DWORD vtable;       // its class
    WORD cell;          // y * 64 + x
    WORD position[3];   // +0x28: x and y in 256ths of a tile, z's top 3 bits the layer
    BYTE field_2e;      // +0x2e to +0x30
    BYTE field_2f;
    BYTE field_30;
    BYTE unit;          // 1: a unit or a building (slot 0's bits 0x101)
    WORD hp;            // slot 48: GetHP's
    WORD shield;        // slot 50: GetShield's
    WORD temperature;   // slot 54: GetTemperature's
    WORD electronics;   // slot 56: GetElectronics'
    WORD ammo;          // slot 58: GetAmmo's
    WORD command;       // the type of the command it's carrying out (+0xd4), 0xFFFF none
    WORD commands;      // the commands it has in turn (+0xdc's count)
    WORD unused;
    DWORD commandBits;  // +0xd8
    int commandAt;      // +0xf0: the one of them it's carrying out
    int money;          // a building's +0x218, in the kinds that hold money (0xb, 0x1f)
};

#define TRACE_VERSION 8

// config/hooks.tsv, by tools/hook.py
struct Hook {
    DWORD original;     // the function's address in the executable
    void *ours;
    const char *name;
};

extern "C" const Hook g_hooks[];
extern "C" const DWORD g_hookCount;

#endif
