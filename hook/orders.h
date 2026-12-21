// Orders by tick (hook/orders.cpp).
#ifndef E2150_ORDERS_H
#define E2150_ORDERS_H

#include <windows.h>

struct OrderFileHeader {
    char magic[4];      // "E2OR"
    DWORD version;
};

// A unit by its place in the grid at that tick boundary.
struct UnitRef {
    WORD cell;          // y * 64 + x; NO_CELL: none
    WORD rank;          // among the cell's live objects
};

const WORD NO_CELL = 0xFFFF;
// Not a unit but a player: rank is its number (DAT_00767a6c). Its order is
// carried out by its part in the current level, as the diplomacy natives'
// are (FUN_004c96e0): research (0x116) and the other player commands.
const WORD PLAYER_CELL = 0xFFFE;

// Not a command but the harness's own: the campaign's mission to go to, its
// number in the params' first word, left for the campaign's next tick as
// the globe's dialog leaves it when it closes (0x572320, from 0x66be30).
// The click comes at no particular tick; this one comes at its order's.
const WORD MISSION_ORDER = 0xFFFF;

struct OrderRecord {
    DWORD tick;         // the world tick counter when it's given, before that tick runs
    WORD type;          // the command's type
    WORD units;         // how many UnitRefs follow
    BYTE params[0x14];  // the command's parameters: world.h, PARAMS
    UnitRef target;     // its target (an attack's unit, ...), or NO_CELL
};

#define ORDERS_VERSION 2

const char *orders_install();   // from E2150_ORDERS_OUT or _IN; a line for hook.log, or NULL
void orders_before_tick();      // on the tick thread, before each world tick
// What orders of the harness's own (hook/records.h) read back, hashed into
// every tick's hash after it
void orders_answer(const void *data, DWORD size);
DWORD orders_hash();
void orders_close();

#endif
